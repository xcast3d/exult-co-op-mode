/*
 *  friendshield.cc - A party member's readied shield, drawn on their figure.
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

// The game has no art for a shield being carried, and nothing that says
// where a figure's shield hand is (docs/friend-mode/shield-in-world.md).
// This prototype uses one interior sprite per shield, shared across
// facings and poses, at hand positions tuned by eye on the Avatar. Art
// selection and placement remain tables below:
// tools/friend-mode/shield_composite.py reads these tables to draw the
// same thing offline.

#ifdef HAVE_CONFIG_H
#	include <config.h>
#endif

#include "friendshield.h"

#ifdef FRIEND_TEST_KEYS
#	include "actors.h"
#	include "gamewin.h"
#	include "ibuf8.h"
#	include "ready.h"
#	include "shapeid.h"
#	include "shapeinf.h"
#	include "vgafile.h"

#	include <cmath>
#	include <cstdlib>
#	include <map>
#	include <memory>
#	include <tuple>
#endif

#ifdef FRIEND_TEST_KEYS
namespace {
	// What to draw for each shield (2026-11-30).  Frames are of 'art'; a
	// figure facing east or west uses optional independent side frames,
	// otherwise gets them reflected, as a weapon does.
	// "held" is for standing and walking, "raised" for the strikes.  The
	// north frames are drawn behind the figure (seen from the back), the
	// south ones in front.  At 100 and 100 the art is drawn as it is, its
	// hot spot on the hand.  Otherwise it is resized, its middle on the
	// hand: 'along' along the slant a figure stands on (top left to bottom
	// right), 'across' the other way.  The stand-in: the shields' frames
	// hung on a wall (1: on a north-south wall, along the way the figure
	// walks; 2: on an east-west wall, facing the way the figure faces), at
	// 85% (2026-11-30: the user tried frame 0, face-on, squashed and not,
	// and kept the wall frames, larger than the first 65%).  New art: our own shapes in
	// bg/qotc_shapes.vga, as the keyring's (1100).
	struct Shield_art {
		int shield;      // The shield's shape.
		int art;         // The shape to draw.
		int held_n;      // Frames: held, facing north.
		int held_s;      //   held, facing south.
		int raised_n;    //   raised, facing north.
		int raised_s;    //   raised, facing south.
		int along;       // Percent, along the slant.
		int across;      // Percent, across it.
		int held_w = -1; // Optional independent west/east art; no reflection.
		int held_e = -1;
		int raised_w = -1;
		int raised_e = -1;
		int west_drop = 0; // Native-pixel attachment corrections for upright side art.
		int east_drop = 0;
	};

	// shield-art-table
	constexpr Shield_art shield_art[] = {
			{543, 1102, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 6, 6},    // buckler
			{545, 1102, 1, 1, 1, 1, 100, 100, 1, 1, 1, 1, 6, 6},    // curved heater
			{572, 1102, 2, 2, 2, 2, 100, 100, 2, 2, 2, 2, 6, 6},    // wooden shield
			{578, 1102, 3, 3, 3, 3, 100, 100, 3, 3, 3, 3, 6, 6},    // spiked shield
			{609, 1102, 4, 4, 4, 4, 100, 100, 4, 4, 4, 4, 6, 6},    // kite shield
			{663, 1102, 5, 5, 5, 5, 100, 100, 5, 5, 5, 5, 6, 6},    // magic shield
	};

	// Where the shield's hot spot goes, from the figure's hot spot (its foot,
	// bottom right), for each pose (frame & 15), tuned on the Avatar (721)
	// with the stand-in (2026-11-30; south moved 4 down: it sat on the
	// shoulder, not the hand).  Facing north: on the left of the
	// picture, peeking out from behind the cloak.  Facing south: over the
	// right side of the body.  East and west are these swapped (x for y),
	// as the figure's frames are mirrored.  Poses 10 to 15 (sitting, bowing,
	// kneeling, lying, hands up for a spell) draw none.
	struct Shield_place {
		int  dx;
		int  dy;
		bool raised;
	};

	// Walking poses have distinct fore/aft attachment points, synchronized
	// to the actor frame, rather than the old shared one-pixel bob. These
	// are shield-arm positions; weapon-hand offsets describe the other arm.
	// shield-place-north
	constexpr Shield_place place_north[10] = {
			{-25, -13, false},    // 0 standing
			{-22, -16, false},    // 1 step: shield arm forward
			{-28, -12, false},    // 2 step: shield arm back
			{-25, -14, false},    // 3 ready
			{-25, -17, true},     // 4 one hand: raise
			{-25, -14, true},     // 5   reach
			{-25, -11, true},     // 6   strike
			{-25, -14, true},     // 7 two hands: raise
			{-25, -14, true},     // 8   reach
			{-25, -14, true},     // 9   strike
	};

	// South sways vertically (north/south on screen). Transposing these
	// offsets gives east its horizontal east/west swing.
	// shield-place-south
	constexpr Shield_place place_south[10] = {
			{-24, -12, false},    // 0 standing
			{-24, -10, false},     // 1 step: off arm forward, weapon arm back
			{-24, -16, false},     // 2 step: off arm back, weapon arm forward
			{-24, -12, false},    // 3 ready
			{-24, -15, true},     // 4 one hand: raise
			{-24, -12, true},     // 5   reach
			{-24, -9, true},      // 6   strike
			{-24, -12, true},     // 7 two hands: raise
			{-24, -12, true},     // 8   reach
			{-24, -12, true},     // 9   strike
	};

	// South only: ready is highest; two swings descend, then recover.
	// East keeps the existing transposed south table.
	// shield-place-south-combat
	constexpr Shield_place place_south_combat[4] = {
			{-24, -16, false},    // 3 ready
			{-24, -13, true},     // 4 swing 1
			{-24, -10, true},     // 5 swing 2: lowest
			{-24, -16, true},     // 6 swing 3: recover to ready
	};

	// Side combat tables are in source coordinates, before x/y reflection.
	// shield-place-west-combat
	constexpr Shield_place place_west_combat[4] = {
			{-25, -17, false},    // ready
			{-25, -14, true},     // swing 1
			{-25, -11, true},     // swing 2: furthest east
			{-25, -17, true},     // swing 3: tuck back
	};
	// shield-place-east-combat
	constexpr Shield_place place_east_combat[4] = {
			{-24, -15, false},    // ready: tucked
			{-24, -11, true},     // swing 1: two pixels west of furthest east
			{-24, -9, true},      // swing 2: hold east
			{-24, -15, true},     // swing 3: tuck back
	};

	// Other figures: the places above, scaled by how tall the figure stands
	// (its frame 0 against the Avatar's 24 pixels; Spark is 18), then moved
	// by this, for a figure where that is off.  None needed so far.
	struct Figure_nudge {
		int shape;
		int dx;    // On the north and south frames; mirrored east and west.
		int dy;
	};

	// shield-figure-nudge
	constexpr Figure_nudge figure_nudge[] = {
			{0, 0, 0},    // (none yet)
	};

	constexpr int avatar_height = 24;

	bool wanted() {
		static const bool on = std::getenv("QOTC_TEST_SHIELD") != nullptr || std::getenv("QOTC_TEST_SHIELD_BOX") != nullptr;
		return on;
	}

	// QOTC_TEST_SHIELD=<shield shape> (543, 545, 572, 578, 609, 663): everyone in the
	// party with the shield hand free shows that one, to look at it without
	// handing shields round.  Any other value: only readied shields.
	int forced_shield() {
		static const int shape = [] {
			const char* v = std::getenv("QOTC_TEST_SHIELD");
			return v ? std::atoi(v) : 0;
		}();
		return shape;
	}

	// A frame resized by 'along' percent along the slant (top left to
	// bottom right) and 'across' percent across it, its hot spot in the
	// middle.  Each new pixel takes the nearest old one.
	std::unique_ptr<Shape_frame> Resize(Shape_frame* src, int along, int across) {
		const int w = src->get_width();
		const int h = src->get_height();
		Image_buffer8 full(w, h);
		full.fill8(255);    // Transparent.
		src->paint_rle(&full, src->get_xleft(), src->get_yabove());
		const double a  = along / 100.0;
		const double b  = across / 100.0;
		const double p  = (a + b) / 2;    // Forward: x' = p x + q y, y' = q x + p y.
		const double q  = (a - b) / 2;
		const double ip = (1 / a + 1 / b) / 2;    // And back.
		const double iq = (1 / a - 1 / b) / 2;
		const double cx = (w - 1) / 2.0;
		const double cy = (h - 1) / 2.0;
		const int    nw = static_cast<int>(std::floor(2 * (p * cx + std::abs(q) * cy) + 0.5)) + 1;
		const int    nh = static_cast<int>(std::floor(2 * (std::abs(q) * cx + p * cy) + 0.5)) + 1;
		auto                 pixels = std::make_unique<unsigned char[]>(nw * nh);
		const unsigned char* bits   = full.get_bits();
		const int            line   = full.get_line_width();
		for (int y = 0; y < nh; y++) {
			for (int x = 0; x < nw; x++) {
				const double dx = x - (nw - 1) / 2.0;
				const double dy = y - (nh - 1) / 2.0;
				const int    sx = static_cast<int>(std::floor(ip * dx + iq * dy + cx + 0.5));
				const int    sy = static_cast<int>(std::floor(iq * dx + ip * dy + cy + 0.5));
				pixels[y * nw + x] = sx >= 0 && sx < w && sy >= 0 && sy < h ? bits[sy * line + sx] : 255;
			}
		}
		return std::make_unique<Shape_frame>(std::move(pixels), nw, nh, nw / 2, nh / 2, true);
	}

	// The picture to draw: the art's frame, resized if need be, mirrored for
	// a frame with bit 32.  Shrunk ones are made once and kept.
	Shape_frame* Art_frame(const Shield_art& art, int frame, bool mirrored) {
		if (art.along == 100 && art.across == 100) {
			return ShapeID(art.art, frame | (mirrored ? 32 : 0)).get_shape();
		}
		static std::map<std::tuple<int, int, bool>, std::unique_ptr<Shape_frame>> made;
		auto& slot = made[{art.art, frame, mirrored}];
		if (!slot) {
			Shape_frame* src = ShapeID(art.art, frame).get_shape();
			if (!src || src->is_empty() || !src->is_rle()) {
				return nullptr;
			}
			slot = Resize(src, art.along, art.across);
			if (mirrored) {
				slot = slot->reflect();
			}
		}
		return slot.get();
	}
}    // namespace
#endif

bool Carried_shield_find(Actor* actor, Carried_shield& out) {
#ifdef FRIEND_TEST_KEYS
	if (!wanted() || !actor) {
		return false;
	}
	Game_window* gwin = Game_window::get_instance();
	// The party only (the Avatar and the companions; agreed 2026-11-29).
	if (actor->get_party_id() < 0 && actor != gwin->get_main_actor()) {
		return false;
	}
	if (actor->get_flag(Obj_flags::invisible) || actor->get_casting_mode() == Actor::show_casting_frames) {
		return false;
	}
	const Game_object* shield = actor->get_readied(rhand);
	const Shield_art*  art    = nullptr;
	for (const auto& a : shield_art) {
		if (shield && a.shield == shield->get_shapenum()) {
			art = &a;
		}
	}
	// Not with a two-handed weapon (bows and crossbows are, too): the game
	// would not let a shield be readied with it (2026-11-30).
	if (!art && !shield && !actor->is_two_handed()) {
		for (const auto& a : shield_art) {
			if (a.shield == forced_shield()) {
				art = &a;
			}
		}
	}
	if (!art) {
		return false;    // None, or not a shield (a torch, a second weapon).
	}
	const int  frame    = actor->get_framenum();
	const int  pose     = frame & 15;
	const bool north    = (frame & 16) == 0;    // North, or west mirrored.
	const bool mirrored = (frame & 32) != 0;
	if (pose >= 10) {
		return false;    // Sitting, bowing, kneeling, lying, casting.
	}
	const bool combat_pose = pose >= 3 && pose <= 6;
	const Shield_place* places = north ? place_north : place_south;
	if (combat_pose && mirrored) {
		places = north ? place_west_combat : place_east_combat;
	} else if (combat_pose && !north) {
		places = place_south_combat;
	}
	const Shield_place& place = places[combat_pose && (mirrored || !north) ? pose - 3 : pose];
	// Scaled to the figure: its standing frame, facing north.
	const Shape_frame* stand  = ShapeID(actor->get_shapenum(), 0, actor->get_shapefile()).get_shape();
	const int          height = stand ? stand->get_yabove() : avatar_height;
	int                dx     = (place.dx * height + (place.dx < 0 ? -1 : 1) * avatar_height / 2) / avatar_height;
	int                dy     = (place.dy * height + (place.dy < 0 ? -1 : 1) * avatar_height / 2) / avatar_height;
	// Tuck the unreflected north/south art inward. North's two walking
	// extremes move inward by different amounts to reduce its swing arc.
	// Keep reflected east/west attachments exactly as approved.
	if (!mirrored && pose <= 2) {
		const int tuck = north && pose == 1 ? 2 : (north && pose == 2 ? 4 : 3);
		dx += (tuck * height + avatar_height / 2) / avatar_height;
	}
	for (const auto& n : figure_nudge) {
		if (n.shape == actor->get_shapenum()) {
			dx += n.dx;
			dy += n.dy;
		}
	}
	if (mirrored) {
		std::swap(dx, dy);
	}
	if (combat_pose && mirrored) {
		dy -= 2;
		if (north) {
			dx += 1;
		}
	}
	// Fine-tune the north-facing resting pose only.
	if (north && !mirrored && pose == 0) {
		dx -= 1;
		dy += 1;
	}
	// Reveal a sliver of the west-facing shield at rest; keep walking unchanged.
	if (north && mirrored && pose == 0) {
		dx += 2;
		dy -= 1;
	}
	int art_frame = place.raised ? (north ? art->raised_n : art->raised_s) : (north ? art->held_n : art->held_s);
	const int side_frame = place.raised ? (north ? art->raised_w : art->raised_e) : (north ? art->held_w : art->held_e);
	const bool independent = mirrored && side_frame >= 0;
	if (independent) {
		art_frame = side_frame;
		const int drop = north ? art->west_drop : art->east_drop;
		dy += (drop * height + avatar_height / 2) / avatar_height;
	}
	// Preserve the approved wooden resting-frame selection. All current
	// shield mappings already share one interior across every supported pose.
	const bool shared_standing = art->shield == 572 && pose == 0;
	if (shared_standing) {
		art_frame = art->held_n;
	}
	Shape_frame* pic = Art_frame(*art, art_frame, mirrored && !independent && !shared_standing);
	if (!pic) {
		return false;
	}
	out.frame  = pic;
	out.dx     = dx;
	out.dy     = dy;
	// All four prototype off-hand anchors are on the far side of the body.
	out.behind = true;
	return true;
#else
	(void)actor;
	(void)out;
	return false;
#endif
}
