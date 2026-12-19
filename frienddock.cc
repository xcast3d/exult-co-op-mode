/*
 *  frienddock.cc - Lowering a ship's gangplank brings the ship to the shore.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */

// Black Gate's gangplank script (0x30D, with 0x829 and 0x82C) lowers the
// raised plank (shape 781) to a spot a fixed offset from it, by its frame,
// unless something solid lies in a 4x4 square there ("I think the
// gangplank is blocked").  It never looks at what the plank comes down
// on, so landing meant steering the ship to just the right distance: too
// near and it is blocked, too far and the plank ends over water.
//
// Here, before that script runs: if the plank where it is would be blocked
// or end over water, the ship's spots within a few tiles are tried, nearest
// first, for one the ship can sail to where the script's own test passes
// and the tile past the plank's end can be walked on.  The ship slides
// there a tile at a time, its riders with it, then the script runs as
// usual.  With no such spot, the script runs where the ship is.  Used
// under sail, the plank furls the sails itself when it can land (the
// script would only say to furl them first).
// (2026-12-12, from a co-op playtest.)

#ifdef HAVE_CONFIG_H
#	include <config.h>
#endif

#include "frienddock.h"

#include "barge.h"
#include "chunks.h"
#include "exult.h"
#include "game.h"
#include "gamemap.h"
#include "actors.h"
#include "gamewin.h"
#include "mouse.h"
#include "objiter.h"
#include "shapeinf.h"
#include "ucinternal.h"
#include "ucmachine.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <vector>

using std::cout;
using std::endl;

namespace {
	constexpr int    raised_plank   = 781;
	constexpr int    lowered_plank  = 150;
	constexpr int    plank_ignores  = 680;    // The script's one exception.
	constexpr int    sails_shape    = 251;
	constexpr uint32 slide_step_ms  = 100;    // Between the ship's steps.
	constexpr int    sideways_reach = 12;     // Along the shore.
	// How much further (Candidate::cost) to go for the plank's whole width on
	// land rather than a corner of it: about 8 tiles along the shore.
	constexpr int    full_width_worth = 24;

	// The script's offsets by frame (0x829, its arrays as built, last
	// pushed first): lowered = raised - (dx, dy, 1).
	constexpr int plank_dx[4] = {-3, 0, 1, 0};
	constexpr int plank_dy[4] = {0, -3, 0, 1};

	struct Plank_shape {
		Tile_coord raised;     // Where it is now.
		Tile_coord lowered;    // Where the script puts it.
		Tile_coord checked;    // Corner of the script's 4x4 square.
		int        frame;         // As the script sees it: 0-3, no rotation.
		int        full_frame;    // With the rotation bit, for its size.
	};

	struct Slide {
		Game_object_weak        barge;
		Game_object_weak        plank;
		std::vector<Tile_coord> steps;
		std::size_t             next    = 0;
		uint32                  next_at = 0;
	};

	Game_window* Gwin() {
		return Game_window::get_instance();
	}

	Slide slide;
	bool  slide_active = false;
	bool  running_script = false;    // The script itself, after a slide.
}    // namespace

static bool Plank_geometry(Game_object* plank, Plank_shape& shape) {
	const int frame = plank->get_framenum() & 31;
	if (frame > 3) {
		return false;
	}
	shape.frame      = frame;
	shape.full_frame = plank->get_framenum();
	shape.raised  = plank->get_tile();
	shape.lowered = Tile_coord(shape.raised.tx - plank_dx[frame], shape.raised.ty - plank_dy[frame], shape.raised.tz - 1);
	// Frames 2 and 3 are checked before the move, 0 and 1 after.
	shape.checked = frame >= 2 ? shape.raised : shape.lowered;
	return true;
}

// The script's test (0x82C): anything at lift 2 or below in the 4x4
// square ending at the checked corner, but the plank and shape 680, among
// what find_nearby() finds with mask 0 (no eggs, the ship itself,
// see-through or invisible things).  Its "solid" test reads the plank's
// own flag, not the object's, so grass and signs block too.
static bool Script_counts(const Game_object* obj, const Game_object* plank) {
	const Shape_info&             info   = obj->get_info();
	const Shape_info::Shape_class sclass = info.get_shape_class();
	return obj != plank && obj->get_tile().tz <= 2 && obj->get_shapenum() != plank_ignores
		   && sclass != Shape_info::hatchable && sclass != Shape_info::barge && !info.is_transparent()
		   && !obj->get_flag(Obj_flags::invisible);
}

// What could be in the plank's way anywhere the ship might slide: the
// ship's parts and riders (they go with it) and everything else.
struct Plank_obstacles {
	std::vector<Tile_coord> own;      // On the ship.
	std::vector<Tile_coord> others;
};

static void Gather_obstacles(Game_object* plank, Barge_object* barge, const Plank_shape& shape, int reach, Plank_obstacles& found) {
	Game_object_vector near;
	Game_object::find_nearby(near, shape.checked, c_any_shapenum, reach + 4, 0);
	for (Game_object* obj : near) {
		if (Script_counts(obj, plank)) {
			(barge->is_grouped_member(obj) ? found.own : found.others).push_back(obj->get_tile());
		}
	}
}

// Blocked with the plank's ship moved by (dx, dy)?  With 'own' false,
// what isn't on the ship; with it true, what is (someone on deck by the
// plank blocks it anywhere).
static bool Plank_blocked(const Plank_obstacles& found, const Plank_shape& shape, int dx, int dy, bool own = false) {
	const int maxx = shape.checked.tx + dx;
	const int maxy = shape.checked.ty + dy;
	for (const Tile_coord& t : own ? found.own : found.others) {
		if (t.tx <= maxx && t.tx >= maxx - 3 && t.ty <= maxy && t.ty >= maxy - 3) {
			return true;
		}
	}
	return false;
}

// Is this ground or a pier, with room to step off a plank?  Whoever is there
// doesn't count, for or against: a bird over the sea is solid and one step
// high, and the plank came down on it (2026-12-18); someone on the pier will
// move.  Nor does another boat: it may sail.
bool Friend_dock_is_land(const Tile_coord& tile) {
	auto passing = [](Game_object* obj) {
		return obj->as_actor() || Get_barge(obj);
	};
	Tile_coord t = tile;
	if (!Map_chunk::is_blocked(t, 4, MOVE_WALK, 1, 2)) {
		Game_object* under = t.tz > 0 ? Game_object::find_blocking(Tile_coord(t.tx, t.ty, t.tz - 1)) : nullptr;
		if (!under || !passing(under)) {
			return true;
		}
	}
	// Blocked, or only by standing on someone: what is there without them?
	const Map_chunk* chunk = Gwin()->get_map()->get_chunk_safely(tile.tx / c_tiles_per_chunk, tile.ty / c_tiles_per_chunk);
	if (!chunk) {
		return false;
	}
	bool someone = false;
	int  top     = 0;    // Of what can be stood on.
	for (int z = 0; z < tile.tz + 2 + 4; ++z) {
		Game_object* obj = Game_object::find_blocking(Tile_coord(tile.tx, tile.ty, z));
		if (!obj) {
			continue;
		}
		if (passing(obj)) {
			someone = true;
		} else if (z < tile.tz + 2) {
			top = z + 1;
		} else {
			return false;    // Something overhead or too high.
		}
	}
	if (!someone) {
		return false;
	}
	if (top > 0) {
		return true;
	}
	const ShapeID flat = chunk->get_flat(tile.tx % c_tiles_per_chunk, tile.ty % c_tiles_per_chunk);
	return !flat.is_invalid() && !flat.get_info().is_water() && !flat.get_info().is_solid();
}

// Can someone walk off the lowered plank's far end, with the ship moved
// by (dx, dy)?  The tiles just past the end, across the plank's width:
// those that can be stood on, not water, and not part of the ship as it is
// now.  All of them is best: the plank square on the dock or shore; some is
// enough to walk off (2026-12-18: corner to corner looked odd).
enum class Landing { none, part, full };

static Landing Plank_lands(Barge_object* barge, const Plank_shape& shape, int dx, int dy) {
	const Shape_info& info  = ShapeID::get_info(lowered_plank);
	const int         xt    = info.get_3d_xtiles(shape.full_frame);
	const int         yt    = info.get_3d_ytiles(shape.full_frame);
	const int         px1   = shape.lowered.tx + dx;
	const int         py1   = shape.lowered.ty + dy;
	const int         px0   = px1 - xt + 1;
	const int         py0   = py1 - yt + 1;
	const TileRect    ship  = barge->get_tile_footprint();
	const TileRect    moved(ship.x + dx, ship.y + dy, ship.w, ship.h);
	// The side it sticks out of the ship (moved with it): the far end.
	const int west  = moved.x - px0;
	const int east  = px1 - (moved.x + moved.w - 1);
	const int north = moved.y - py0;
	const int south = py1 - (moved.y + moved.h - 1);
	const int most  = std::max({west, east, north, south});
	if (most <= 0) {
		return Landing::none;    // Doesn't reach past the ship.
	}
	std::vector<Tile_coord> beyond;
	if (most == east || most == west) {
		const int x = most == east ? px1 + 1 : px0 - 1;
		for (int y = py0; y <= py1; ++y) {
			beyond.emplace_back(x, y, shape.lowered.tz);
		}
	} else {
		const int y = most == south ? py1 + 1 : py0 - 1;
		for (int x = px0; x <= px1; ++x) {
			beyond.emplace_back(x, y, shape.lowered.tz);
		}
	}
	std::size_t good = 0;
	for (const Tile_coord& t : beyond) {
		if (ship.has_world_point(t.tx, t.ty)) {
			continue;
		}
		if (Friend_dock_is_land(t)) {
			++good;
		}
	}
	return !good ? Landing::none : good == beyond.size() ? Landing::full : Landing::part;
}

// The tiles the ship steps through to be moved by (dx, dy): along one
// axis, then the other, each step one the ship can take as it sails.
static bool Slide_path(Barge_object* barge, int dx, int dy, bool outward_x, std::vector<Tile_coord>& steps) {
	steps.clear();
	Tile_coord       at      = barge->get_tile();
	const Tile_coord centre  = barge->get_center();
	Map_chunk*       under   = Gwin()->get_map()->get_chunk_safely(centre.tx / c_tiles_per_chunk, centre.ty / c_tiles_per_chunk);
	const ShapeID    flat    = under ? under->get_flat(centre.tx % c_tiles_per_chunk, centre.ty % c_tiles_per_chunk) : ShapeID();
	const bool       at_sea  = !flat.is_invalid() && flat.get_info().is_water();
	const int        moving  = at.tz > 0 ? MOVE_LEVITATE : at_sea ? MOVE_SWIM : MOVE_WALK;
	auto             go      = [&](int sx, int sy, int count) {
        for (int i = 0; i < count; ++i) {
            Tile_coord to(at.tx + sx, at.ty + sy, at.tz);
            if (Map_chunk::is_blocked(barge->get_xtiles(), barge->get_ytiles(), 4, at, to, moving, 0, 0) || to.tz != at.tz) {
                return false;
            }
            steps.push_back(to);
            at = to;
        }
        return true;
	};
	const int sx = dx > 0 ? 1 : -1;
	const int sy = dy > 0 ? 1 : -1;
	if (outward_x) {
		return go(sx, 0, std::abs(dx)) && go(0, sy, std::abs(dy));
	}
	return go(0, sy, std::abs(dy)) && go(sx, 0, std::abs(dx));
}

// What lowering 'plank' would take: Dock_result::here (lands where the
// ship is), slide (the ship moves by 'steps' first), or none (blocked by
// someone on deck, or no spot within reach).
enum class Dock_result { none, here, slide };

static Dock_result Find_dock(Game_object* plank, Barge_object* barge, std::vector<Tile_coord>& steps, bool log) {
	steps.clear();
	Plank_shape shape;
	if (!Plank_geometry(plank, shape)) {
		return Dock_result::none;
	}
	Plank_obstacles obstacles;
	Gather_obstacles(plank, barge, shape, Friend_dock_reach + sideways_reach, obstacles);
	if (Plank_blocked(obstacles, shape, 0, 0, true)) {
		if (log) {
			cout << "Dock: someone or something on the ship is in the plank's way" << endl;
		}
		return Dock_result::none;    // Moving the ship can't help; the script says so.
	}
	const Landing here = Plank_blocked(obstacles, shape, 0, 0) ? Landing::none : Plank_lands(barge, shape, 0, 0);
	if (here == Landing::full) {
		return Dock_result::here;
	}
	// Which way the plank points: shifts that way and back come first,
	// then along the shore.
	const bool outward_x = plank_dx[shape.frame] != 0;
	struct Candidate {
		int dx, dy, cost;
	};
	std::vector<Candidate> candidates;
	for (int out = -Friend_dock_reach; out <= Friend_dock_reach; ++out) {
		for (int side = -sideways_reach; side <= sideways_reach; ++side) {
			if (out == 0 && side == 0) {
				continue;
			}
			const int dx = outward_x ? out : side;
			const int dy = outward_x ? side : out;
			candidates.push_back({dx, dy, 2 * std::abs(out) + 3 * std::abs(side)});
		}
	}
	std::stable_sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) {
		return a.cost < b.cost;
	});
	// The nearest spot with the plank's whole width on land, unless one with
	// part of it (or where the ship is) is a good deal nearer.
	const Candidate* part      = nullptr;
	int              part_cost = here == Landing::part ? 0 : -1;
	for (const Candidate& each : candidates) {
		if (part_cost >= 0 && each.cost > part_cost + full_width_worth) {
			break;
		}
		if (Plank_blocked(obstacles, shape, each.dx, each.dy)) {
			continue;
		}
		const Landing landing = Plank_lands(barge, shape, each.dx, each.dy);
		if (landing == Landing::none || (landing == Landing::part && part_cost >= 0)) {
			continue;
		}
		std::vector<Tile_coord> path;
		if (!Slide_path(barge, each.dx, each.dy, outward_x, path) && !Slide_path(barge, each.dx, each.dy, !outward_x, path)) {
			continue;
		}
		steps = path;
		part  = &each;
		if (landing == Landing::full) {
			if (log) {
				cout << "Dock: sliding the ship " << each.dx << ',' << each.dy << " for its plank" << endl;
			}
			return Dock_result::slide;
		}
		part_cost = each.cost;
	}
	if (here == Landing::part) {
		return Dock_result::here;
	}
	if (part) {
		if (log) {
			cout << "Dock: sliding the ship " << part->dx << ',' << part->dy << " for part of its plank" << endl;
		}
		return Dock_result::slide;
	}
	if (log) {
		cout << "Dock: no spot within " << Friend_dock_reach << " tiles lands the plank" << endl;
	}
	return Dock_result::none;
}

static bool May_dock(Game_object* plank) {
	return !running_script && !slide_active && GAME_BG && plank && plank->get_shapenum() == raised_plank
		   && !Friend_mode_is_guest() && !plank->get_owner();
}

// Furl the sails of 'barge' (under sail) with their own script: true once
// it is no longer the moving barge.
static bool Furl_sails(Barge_object* barge) {
	Game_object_vector sails;
	Game_object::find_nearby(sails, barge->get_center(), sails_shape, 20, 0);
	for (Game_object* each : sails) {
		if (Get_barge(each) == barge) {
			cout << "Dock: furling the sails" << endl;
			each->activate(Usecode_machine::double_click);
			break;
		}
	}
	return barge != Gwin()->get_moving_barge();
}

// Is one of the ship's planks down?  (As the set-sail script looks for
// them.)  A lowered plank lies off the ship, so it isn't
// one of its parts and a slide would leave it behind.
static bool Has_lowered_plank(Barge_object* barge) {
	Game_object_vector found;
	Game_object::find_nearby(found, barge->get_center(), lowered_plank, 12, 0);
	return !found.empty();
}

bool Friend_dock_plank(Game_object* plank) {
	if (!May_dock(plank)) {
		return false;
	}
	Barge_object* barge = Get_barge(plank);
	if (!barge) {
		return false;
	}
	// Under sail, the script only says to furl them first.  With somewhere
	// to land, the plank furls them itself.
	const bool sailing = barge == Gwin()->get_moving_barge();
	if (sailing) {
		// Heave to first: a ship sailing to a clicked spot would go on a
		// tile or two past where the slide is worked out from.
		barge->stop();
	}
	barge->gather();    // Its riders as they stand now.
	std::vector<Tile_coord> steps;
	const Dock_result       found = Find_dock(plank, barge, steps, true);
	if (found == Dock_result::none || (sailing && !Furl_sails(barge))) {
		return false;    // The script, where the ship is.
	}
	if (found == Dock_result::slide && Has_lowered_plank(barge)) {
		// Its other plank is down on the shore and would stay there.
		cout << "Dock: the other plank is down; no slide" << endl;
		return false;
	}
	if (found == Dock_result::here) {
		return false;    // The script lowers it now.
	}
	Friend_mode_barge_nudged(barge);
	slide.barge   = weak_from_obj(barge);
	slide.plank   = weak_from_obj(plank);
	slide.steps   = steps;
	slide.next    = 0;
	slide.next_at = SDL_GetTicks();
	slide_active  = true;
	return true;
}

// The ship the Avatar sails and its raised planks.
static Barge_object* Sailed_ship(std::vector<Game_object*>& planks) {
	planks.clear();
	Barge_object* barge  = Gwin()->get_moving_barge();
	Main_actor*   avatar = Gwin()->get_main_actor();
	if (!GAME_BG || Friend_mode_is_guest() || slide_active || !barge || !avatar || !barge->is_grouped_member(avatar)) {
		return nullptr;
	}
	Game_object_vector found;
	Game_object::find_nearby(found, barge->get_center(), raised_plank, 20, 0);
	for (Game_object* each : found) {
		if (May_dock(each) && Get_barge(each) == barge) {
			planks.push_back(each);
		}
	}
	return planks.empty() ? nullptr : barge;
}

// A plank that can land from here or within reach, looked for a few times
// a second while sailing.
static Game_object_weak dock_ready;
static uint32           dock_checked_at = 0;
static uint32           dock_found_at   = 0;    // Kept a moment, so the button doesn't blink.

Game_object* Friend_dock_ready() {
	std::vector<Game_object*> planks;
	Barge_object*             barge = Sailed_ship(planks);
	if (!barge) {
		dock_ready.reset();
		return nullptr;
	}
	const uint32 now = SDL_GetTicks();
	if (now - dock_checked_at >= 250) {
		dock_checked_at = now;
		std::vector<Tile_coord> steps;
		Game_object_weak        best;
		std::size_t             fewest = ~std::size_t(0);
		for (Game_object* plank : planks) {
			const Dock_result found = Find_dock(plank, barge, steps, false);
			if (found != Dock_result::none && steps.size() < fewest) {
				fewest = steps.size();
				best   = weak_from_obj(plank);
			}
		}
		if (!best.expired()) {
			dock_ready    = best;
			dock_found_at = now;
		} else if (now - dock_found_at >= 500) {
			dock_ready.reset();
		}
	}
	const Game_object_shared plank = dock_ready.lock();
	return plank && Get_barge(plank.get()) == barge ? plank.get() : nullptr;
}

bool Friend_dock_now() {
	Game_object* plank = Friend_dock_ready();
	if (!plank) {
		return false;
	}
	// Kept from a moment ago: it must still land from here.
	std::vector<Tile_coord> steps;
	Barge_object*           barge = Get_barge(plank);
	if (!barge || Find_dock(plank, barge, steps, false) == Dock_result::none) {
		Mouse::mouse()->flash_shape(Mouse::redx);
		return false;
	}
	dock_ready.reset();
	// As if the plank were clicked: the sails furl, the ship slides, and the
	// plank comes down (now, or when the ship arrives).
	plank->activate(Usecode_machine::double_click);
	return true;
}

void Friend_dock_frame() {
	if (!slide_active) {
		return;
	}
	const uint32 now = SDL_GetTicks();
	if (now < slide.next_at) {
		return;
	}
	const Game_object_shared barge_obj = slide.barge.lock();
	Barge_object*            barge     = barge_obj ? barge_obj->as_barge() : nullptr;
	if (barge && slide.next < slide.steps.size()) {
		if (slide.next == 0) {
			barge->gather();    // After the sails furled: its parts and riders now.
		}
		if (barge->step(slide.steps[slide.next])) {
			++slide.next;
			slide.next_at = now + slide_step_ms;
			Main_actor* avatar = Gwin()->get_main_actor();
			if (avatar && barge->is_grouped_member(avatar)) {
				Gwin()->scroll_if_needed(avatar->get_tile());
			}
			Gwin()->set_all_dirty();
			return;
		}
		cout << "Dock: the ship stopped short" << endl;
	}
	slide_active                      = false;
	const Game_object_shared plank    = slide.plank.lock();
	slide.steps.clear();
	if (plank && plank->get_shapenum() == raised_plank) {
		running_script = true;
		plank->activate(Usecode_machine::double_click);
		running_script = false;
	}
}
