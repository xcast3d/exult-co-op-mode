/*
 *  friendammo.cc - Party archers pick up their spent arrows and bolts.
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

// A shot that misses falls to the ground (effects.cc).  Shots fired by the
// party are kept track of here.  Once the fight is over, a member whose
// readied weapon fires that kind of ammunition (bow: arrows, crossbow:
// bolts, by the weapon's ammo family) and who is within a few tiles picks
// it up, and says so.  All on the host, or in single player; guests see
// it through the item and inventory sync.  See
// docs/friend-mode/ammo-pickup.md.  (2026-11-30: from a co-op playtest.)

#ifdef HAVE_CONFIG_H
#	include <config.h>
#endif

#include "friendammo.h"
#include "qotcmsg.h"

#include "actors.h"
#include "chunks.h"
#include "cheat.h"
#include "combat.h"
#include "effects.h"
#include "exult.h"
#include "gamemap.h"
#include "gamewin.h"
#include "paths.h"
#include "ready.h"
#include "tqueue.h"
#include "ucmachine.h"
#include "weaponinf.h"

#include <SDL3/SDL.h>

#include <iostream>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <initializer_list>
#include <map>
#include <string>
#include <vector>

namespace {
	// How often the party looks around (ms).  Cheap, but no need for
	// every frame.
	constexpr uint32 check_ms = 500;
	// One member shows "*picking up arrows*" at most this often (ms).
	constexpr uint32 bark_gap_ms = 8000;
	// Floors are 5 lifts apart: a shot on the floor above or below isn't near.
	constexpr int lift_reach = 4;
	// Shots kept track of at most; the oldest go first.
	constexpr size_t max_spent = 200;

	std::vector<Game_object_weak> spent;           // Shots lying on the map.
	uint32                        next_check = 0;    // Ticks.
	std::map<int, uint32>         barked_at;         // NPC number -> ticks.
	std::map<int, std::string>    family_words;      // Ammo family -> "arrows".

	Game_window* Gwin() {
		return Game_window::get_instance();
	}

	// What the bark calls a family: its shape's plural name ("arrows",
	// "bolts"), from the game's own names.
	const std::string& Family_word(int family) {
		auto found = family_words.find(family);
		if (found != family_words.end()) {
			return found->second;
		}
		std::string                word;
		const Game_object_shared two = Gwin()->get_map()->create_ireg_object(family, 0);
		if (two) {
			two->modify_quantity(1);    // Two of them: the plural.
			word = two->get_name();
		}
		// The name of a stack starts with its count ("2 arrows"): just the
		// word, whatever the number picked up (2026-11-30).
		const size_t digits = word.find_first_not_of("0123456789");
		if (digits != std::string::npos && digits > 0) {
			word.erase(0, word.find_first_not_of(' ', digits));
		}
		if (word.empty()) {
			word = "ammunition";
		}
		word[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(word[0])));
		return family_words[family] = word;
	}

	// The ammo family this member's readied weapon fires (bow: arrows,
	// crossbow: bolts), from the weapon's data, or -1 for none (a sword, a
	// thrown dagger, a wand's charges).
	int Fired_family(Actor* npc) {
		int                points = 0;
		int                shape  = -1;
		Game_object*       obj    = nullptr;
		const Weapon_info* winf   = npc->get_weapon(points, shape, obj);
		if (!winf || !obj) {
			return -1;
		}
		const int family = winf->get_ammo_consumed();
		return family >= 0 ? family : -1;
	}

	// May 'npc' pick up things now?  Awake, free to act, and not played by
	// a guest (a guest's companion only while it follows the Avatar).
	bool May_pick(Actor* npc) {
		return npc && !npc->is_dead() && npc->can_act() && !Friend_mode_guest_plays(npc);
	}

	// Is 'obj' still a loose shot on the map that anyone may take?
	bool Is_loose(Game_object* obj) {
		return obj && obj->get_chunk() && !obj->get_owner() && obj->get_flag(Obj_flags::okay_to_take);
	}

	// Put the shot into npc's inventory: onto the quiver's stack of the same
	// kind, into an empty quiver, or else anywhere in its pack.  As a drag's
	// drop does: no more than one can carry.  Output: true if taken.
	bool Take(Actor* npc, Game_object* obj) {
		if (!cheat.in_hack_mover() && (npc->get_weight() + obj->get_weight()) / 10 > npc->get_max_weight()) {
			return false;    // Too heavy.
		}
		const Game_object_shared keep  = obj->shared_from_this();
		const int                count = obj->get_quantity();
		const Tile_coord         was   = obj->get_tile();
		Game_object*             quiv  = npc->get_readied(quiver);
		Gwin()->add_dirty(obj);
		if (quiv && quiv->get_shapenum() == obj->get_shapenum()) {
			const int left = quiv->modify_quantity(count);    // What didn't fit (a full stack).
			if (left <= 0) {
				obj->remove_this();
				return true;
			}
			if (left < count) {
				obj->modify_quantity(left - count);
			}
		}
		obj->remove_this(nullptr);
		const bool taken = quiv ? npc->add(obj, false, true) : npc->add_readied(obj, quiver);
		if (!taken) {
			obj->move(was);    // No room: it stays where it lay.
			Gwin()->add_dirty(obj);
		}
		return taken;
	}
}    // namespace

bool Friend_ammo_missed_bolt_lands(int ammo_shape) {
	// Bolts are shape 723 in both games, and their own family.  Magic bolts
	// drop by the data already (Black Gate) or not at all (Serpent Isle).
	constexpr int plain_bolt = 723;
	return ammo_shape == plain_bolt && !Friend_mode_is_guest() && std::rand() % 100 < Friend_ammo_bolt_land_percent;
}

void Friend_ammo_note_spent(Game_object* ammo, Game_object* shooter) {
	Actor* by = shooter ? shooter->as_actor() : nullptr;
	if (!ammo || !by || !by->is_in_party() || Friend_mode_is_guest()) {
		return;
	}
	if (spent.size() >= max_spent) {
		spent.erase(spent.begin());
	}
	spent.push_back(ammo->weak_from_this());
}

#ifdef FRIEND_TEST_KEYS
// Test builds: QOTC_TEST_AMMO=1 arms the first two companions (a bow and
// arrows, a crossbow and bolts), and a few seconds in drops three shots
// beside each as if they had missed, plus a stray far away.  The log says
// what was picked up.
static void Friend_ammo_test() {
	static int    stage = 0;
	static uint32 at    = 0;
	Game_window*  gwin  = Gwin();
	if (stage > 2 || !std::getenv("QOTC_TEST_AMMO") || Friend_mode_is_guest() || !gwin->get_main_actor()
		|| !gwin->get_main_actor()->get_chunk()) {
		return;
	}
	const uint32 now = SDL_GetTicks();
	if (!at) {
		at = now + 4000;
	}
	if (now < at) {
		return;
	}
	Actor*    members[9];
	const int count = gwin->get_party(members, 0);
	if (count < 1) {
		return;
	}
	static constexpr int weapons[2] = {597, 598};    // Bow, crossbow.
	static constexpr int ammo[2]    = {722, 723};    // Arrows, bolts.
	if (stage == 2) {    // Three seconds after the drop: what each has now.
		for (int i = 0; i < count && i < 2; i++) {
			const Game_object* q = members[i]->get_readied(quiver);
			std::cout << "Friend Mode: ammo test: " << members[i]->get_name() << " quiver "
					  << (q ? q->get_quantity() : 0) << std::endl;
		}
		std::cout << "Friend Mode: ammo test: " << spent.size() << " shots still lying" << std::endl;
		stage = 3;
		return;
	}
	if (stage == 0) {
		for (int i = 0; i < count && i < 2; i++) {
			Actor* npc = members[i];
			for (const int spot : {lhand, rhand, quiver}) {
				if (Game_object* old = npc->get_readied(spot)) {
					npc->remove(old);
				}
			}
			const Game_object_shared w = gwin->get_map()->create_ireg_object(weapons[i], 0);
			const Game_object_shared a = gwin->get_map()->create_ireg_object(ammo[i], 0);
			a->modify_quantity(9);
			w->set_flag(Obj_flags::okay_to_take);
			a->set_flag(Obj_flags::okay_to_take);
			const bool ok = npc->add_readied(w.get(), lhand) && npc->add_readied(a.get(), quiver);
			std::cout << "Friend Mode: ammo test: " << npc->get_name() << (ok ? " armed" : " not armed")
					  << ", fires family " << Fired_family(npc) << std::endl;
		}
		stage = 1;
		at    = now + 2000;
		return;
	}
	for (int i = 0; i < count && i < 2; i++) {
		Actor* npc = members[i];
		for (int n = 0; n < 3; n++) {
			const Tile_coord spot = Map_chunk::find_spot(npc->get_tile(), 2, ammo[i], 0, 1);
			if (spot.tx < 0) {
				continue;
			}
			const Game_object_shared shot = gwin->get_map()->create_ireg_object(ammo[i], 0);
			shot->set_flag(Obj_flags::okay_to_take);
			shot->move(spot);
			Friend_ammo_note_spent(shot.get(), npc);
		}
		// A stray too far to fetch: it must stay.
		Tile_coord far = npc->get_tile();
		far.tx += 12;
		const Tile_coord spot = Map_chunk::find_spot(far, 2, ammo[i], 0, 1);
		if (spot.tx >= 0) {
			const Game_object_shared shot = gwin->get_map()->create_ireg_object(ammo[i], 0);
			shot->set_flag(Obj_flags::okay_to_take);
			shot->move(spot);
			Friend_ammo_note_spent(shot.get(), npc);
		}
		const Game_object* q = npc->get_readied(quiver);
		std::cout << "Friend Mode: ammo test: dropped shots by " << npc->get_name() << ", quiver "
				  << (q ? q->get_quantity() : 0) << std::endl;
	}
	stage = 2;
	at    = now + 3000;
}
#endif

void Friend_ammo_frame() {
#ifdef FRIEND_TEST_KEYS
	Friend_ammo_test();
#endif
	if (spent.empty() || Friend_mode_is_guest()) {
		return;
	}
	const uint32 now = SDL_GetTicks();
	if (now < next_check) {
		return;
	}
	next_check = now + check_ms;
	// Forget shots that are gone: taken, swept away, or a game loaded.
	spent.erase(
			std::remove_if(
					spent.begin(), spent.end(),
					[](const Game_object_weak& each) {
						const Game_object_shared obj = each.lock();
						return !obj || !Is_loose(obj.get());
					}),
			spent.end());
	Game_window* gwin = Gwin();
	if (spent.empty() || gwin->in_combat() || gwin->is_hostile_nearby() || gwin->get_usecode()->in_usecode()
		|| gwin->get_tqueue()->is_paused()) {
		return;    // Not during a fight, a conversation or a pause.
	}
	Actor*    members[9];
	const int count = gwin->get_party(members, 1);
	for (int i = 0; i < count; i++) {
		Actor* npc = members[i];
		if (!May_pick(npc)) {
			continue;
		}
		const int family = Fired_family(npc);
		if (family < 0) {
			continue;
		}
		const Tile_coord at     = npc->get_tile();
		int              picked = 0;
		for (const Game_object_weak& each : spent) {
			const Game_object_shared obj = each.lock();
			if (!obj || !Is_loose(obj.get()) || !In_ammo_family(obj->get_shapenum(), family)) {
				continue;
			}
			const Tile_coord t = obj->get_tile();
			if (t.distance_2d(at) > Friend_ammo_pickup_tiles || std::abs(t.tz - at.tz) > lift_reach
				|| !Fast_pathfinder_client::is_grabable(npc, obj.get())) {
				continue;
			}
			if (Take(npc, obj.get())) {
				++picked;
			}
			std::cout << "Friend Mode: ammo " << obj->get_shapenum() << " near " << npc->get_name()
					  << (obj->get_owner() || !obj->get_chunk() ? " picked up" : " left (no room)") << std::endl;
		}
		if (picked == 0) {
			continue;
		}
		uint32& said = barked_at[npc->get_npc_num()];
		if (said == 0 || now - said >= bark_gap_ms) {
			said = now;
			// "*picking up %s*" with "arrows" or "bolts": an action, not speech.
			const std::string text = Qotc_msg(qotc_msg_emotes + 3, Family_word(family));
			gwin->get_effects()->remove_text_effect(npc);
			npc->say(text.c_str());
			std::cout << "Friend Mode: " << npc->get_name() << " shows " << text << std::endl;
		}
	}
}
