/*
 *  qotcmsg.h - Quest of the Companions' own messages in exultmsg.txt.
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

#ifndef QOTCMSG_H
#define QOTCMSG_H

#include "items.h"

#include <initializer_list>
#include <string>
#include <vector>

// QotC's text lives in data/exultmsg.txt from 0x1000 on, clear of Exult's
// own (0x400-0xB1A in 1.13), so a translation's <PATCH>/exultmsg.txt can
// replace it like Exult's (docs/friend-mode/localization.md).  Each group
// has a range of its own; a message is its group's base plus an offset.
// New groups go after the last; nothing in the block is ever renumbered.
//
// Keep message numbers, not the text: the text is reloaded when the
// language changes (Game Display), and what an earlier load returned goes
// stale.  Look it up with Qotc_msg() each time it's shown.

constexpr unsigned qotc_msg_first = 0x1000;

// Options pages: Game Display's rows (0x1000-0x100F), the Combat System
// page (0x1010-0x102F).
constexpr unsigned qotc_msg_game_display = 0x1000;
constexpr unsigned qotc_msg_combat       = 0x1010;

// Emotes over heads (0x1100-0x11FF): combat (*block*), the idle lines of
// a party holding still, chat emotes (/wave) with their log sentences,
// what class skills say over the user, and their reactions over foes.
constexpr unsigned qotc_msg_emotes       = 0x1100;
constexpr unsigned qotc_msg_idle         = 0x1110;
constexpr unsigned qotc_msg_chat_emotes  = 0x1120;
constexpr unsigned qotc_msg_skill_words  = 0x1140;
constexpr unsigned qotc_msg_reactions    = 0x1180;

// What the party says when the weather changes (0x1200-0x12FF): a range
// of 16 for each kind, read up to its first empty line.  A translation can
// add lines, or end the list early with an empty one ("0x1202:"); lines it
// leaves out keep the English.
constexpr unsigned qotc_msg_weather_fog      = 0x1200;
constexpr unsigned qotc_msg_weather_rain     = 0x1210;
constexpr unsigned qotc_msg_weather_snow     = 0x1220;
constexpr unsigned qotc_msg_weather_overcast = 0x1230;
constexpr unsigned qotc_msg_weather_sun      = 0x1240;
constexpr unsigned qotc_msg_weather_night    = 0x1250;

// The Target System (0x1300-0x15FF): its words one by one, named, since
// the code picks each by meaning (a group's base and an offset would be
// unreadable here).  The numbers are fixed as written.
namespace qm {
constexpr unsigned talk                 = 0x1300;    // Talk
constexpr unsigned attack               = 0x1301;    // Attack
constexpr unsigned view_character       = 0x1302;    // View Character
constexpr unsigned pause                = 0x1303;    // Pause
constexpr unsigned use                  = 0x1304;    // Use
constexpr unsigned open                 = 0x1305;    // Open
constexpr unsigned read                 = 0x1306;    // Read
constexpr unsigned take                 = 0x1307;    // Take
constexpr unsigned take_all             = 0x1308;    // Take all
constexpr unsigned steal                = 0x1309;    // Steal
constexpr unsigned steal_all            = 0x130A;    // Steal all
constexpr unsigned ready                = 0x130B;    // Ready
constexpr unsigned put_away             = 0x130C;    // Put away
constexpr unsigned put_some_away        = 0x130D;    // Put some away
constexpr unsigned give                 = 0x130E;    // Give
constexpr unsigned give_to              = 0x130F;    // Give to...
constexpr unsigned drop                 = 0x1310;    // Drop
constexpr unsigned drop_some            = 0x1311;    // Drop some
constexpr unsigned split                = 0x1312;    // Split
constexpr unsigned drink                = 0x1313;    // Drink
constexpr unsigned pour_flour           = 0x1314;    // Pour Flour
constexpr unsigned sleep                = 0x1315;    // Sleep
constexpr unsigned play                 = 0x1316;    // Play
constexpr unsigned inspect              = 0x1317;    // Inspect
constexpr unsigned sit                  = 0x1318;    // Sit
constexpr unsigned unlock               = 0x1319;    // Unlock
constexpr unsigned pick_lock            = 0x131A;    // Pick Lock
constexpr unsigned add_keys             = 0x131B;    // Add keys
constexpr unsigned remove_keys          = 0x131C;    // Remove keys
constexpr unsigned add_to_keyring       = 0x131D;    // Add to keyring
constexpr unsigned keep                 = 0x131E;    // Keep
constexpr unsigned drop_here            = 0x131F;    // Drop here
constexpr unsigned drop_all             = 0x1320;    // Drop all (%s)
constexpr unsigned give_all             = 0x1321;    // Give all (%s) to...
constexpr unsigned more                 = 0x1322;    // More
constexpr unsigned raise_gangplank      = 0x1328;    // Raise Gangplank
constexpr unsigned lower_gangplank      = 0x1329;    // Lower Gangplank
constexpr unsigned set_sail             = 0x132A;    // Set Sail
constexpr unsigned furl_sails           = 0x132B;    // Furl Sails
constexpr unsigned drive                = 0x132C;    // Drive
constexpr unsigned stop                 = 0x132D;    // Stop
constexpr unsigned fly                  = 0x132E;    // Fly
constexpr unsigned land                 = 0x132F;    // Land
constexpr unsigned use_pick             = 0x1330;    // Use Pick
constexpr unsigned needs_pick           = 0x1331;    // Needs a Pick
constexpr unsigned use_sword_blank      = 0x1332;    // Use Sword Blank
constexpr unsigned needs_sword_blank    = 0x1333;    // Needs a Sword Blank
constexpr unsigned use_soul_cage        = 0x1334;    // Use Soul Cage
constexpr unsigned needs_soul_cage      = 0x1335;    // Needs a Soul Cage
constexpr unsigned use_wool             = 0x1336;    // Use Bale of Wool
constexpr unsigned needs_wool           = 0x1337;    // Needs a Bale of Wool
constexpr unsigned use_thread           = 0x1338;    // Use Spindle of Thread
constexpr unsigned needs_thread         = 0x1339;    // Needs a Spindle of Thread
constexpr unsigned use_dough            = 0x133A;    // Use Dough
constexpr unsigned needs_dough          = 0x133B;    // Needs some Dough
constexpr unsigned use_shears           = 0x133C;    // Use Shears
constexpr unsigned needs_shears         = 0x133D;    // Needs Shears
constexpr unsigned with_key             = 0x1380;    // %s (%s)
constexpr unsigned at_your_feet         = 0x1381;    // At your feet
constexpr unsigned aim                  = 0x1382;    // Aim (%s)
constexpr unsigned aim_pad              = 0x1383;    // R stick, D-pad
constexpr unsigned aim_keys             = 0x1384;    // E, Q, mouse
constexpr unsigned drop_by              = 0x1385;    // Drop by %s
constexpr unsigned give_to_name         = 0x1386;    // Give to %s
constexpr unsigned put_in               = 0x1387;    // Put in %s
constexpr unsigned drop_on              = 0x1388;    // Drop on %s
constexpr unsigned hold_button          = 0x1389;    // hold %s
constexpr unsigned switch_character     = 0x138A;    // Switch Character (%s)
constexpr unsigned ring_eat             = 0x13C0;    // Eat
constexpr unsigned ring_watch           = 0x13C1;    // Watch
constexpr unsigned ring_map             = 0x13C2;    // Map
constexpr unsigned ring_journal         = 0x13C3;    // Journal
constexpr unsigned ring_lockpick        = 0x13C4;    // Lockpick
constexpr unsigned ring_keys            = 0x13C5;    // Keys
constexpr unsigned ring_abacus          = 0x13C6;    // Abacus
constexpr unsigned ring_party_order     = 0x13C7;    // Party order
constexpr unsigned ring_spellbook       = 0x13C8;    // Spellbook
constexpr unsigned no_food              = 0x13D0;    // No food
constexpr unsigned no_watch             = 0x13D1;    // No watch
constexpr unsigned no_map               = 0x13D2;    // No map
constexpr unsigned no_lockpick          = 0x13D4;    // No lockpick
constexpr unsigned no_keys              = 0x13D5;    // No keys
constexpr unsigned no_abacus            = 0x13D6;    // No abacus
constexpr unsigned no_spellbook         = 0x13D8;    // No spellbook
constexpr unsigned avatar_only          = 0x13D9;    // Avatar only
constexpr unsigned targeting            = 0x1400;    // Targeting %s
constexpr unsigned attacking            = 0x1401;    // Attacking %s
constexpr unsigned no_target            = 0x1402;    // No target
constexpr unsigned no_target_in_range   = 0x1403;    // No target in range
constexpr unsigned pick_first           = 0x1404;    // Pick a thing first
constexpr unsigned select_first         = 0x1405;    // Select a target first
constexpr unsigned choose_spell_first   = 0x1406;    // Choose a spell first
constexpr unsigned cant_see             = 0x1407;    // Can't see %s
constexpr unsigned too_far              = 0x1408;    // Too far away
constexpr unsigned empty                = 0x1409;    // Empty
constexpr unsigned no_container_open    = 0x140A;    // No container open
constexpr unsigned no_backpack          = 0x140B;    // No backpack
constexpr unsigned has_no_backpack      = 0x140C;    // %s has no backpack
constexpr unsigned no_room              = 0x140D;    // No room
constexpr unsigned windows_arranged     = 0x140E;    // Windows arranged
constexpr unsigned attack_again_to      = 0x1410;    // Attack %s? Again to attack
constexpr unsigned attack_again         = 0x1411;    // Attack %s? Again
constexpr unsigned steal_again          = 0x1412;    // Steal? %s again
constexpr unsigned take_all_again       = 0x1413;    // Not all yours: %s again to take all
constexpr unsigned take_all_click       = 0x1414;    // Not all yours: click again to take all
constexpr unsigned took                 = 0x1418;    // Took %s
constexpr unsigned took_one             = 0x1419;    // Took 1 thing
constexpr unsigned took_count           = 0x141A;    // Took %s things
constexpr unsigned nothing_to_take      = 0x141B;    // Nothing to take
constexpr unsigned nothing_taken        = 0x141C;    // Nothing taken
constexpr unsigned cant_take            = 0x141D;    // Can't take that
constexpr unsigned taken                = 0x141E;    // Taken
constexpr unsigned not_yours            = 0x141F;    // Not yours
constexpr unsigned readied              = 0x1420;    // Readied %s
constexpr unsigned put_away_name        = 0x1421;    // Put away %s
constexpr unsigned cant_ready           = 0x1422;    // Can't ready that
constexpr unsigned drop_where           = 0x1424;    // Drop %s where?
constexpr unsigned not_dropped          = 0x1425;    // Not dropped
constexpr unsigned too_far_to_drop      = 0x1426;    // Too far away to drop there
constexpr unsigned cant_drop_there      = 0x1427;    // Can't drop that there
constexpr unsigned dropped              = 0x1428;    // Dropped %s
constexpr unsigned dropped_some         = 0x1429;    // Dropped some; %s didn't fit
constexpr unsigned wont_fit             = 0x142A;    // Won't fit
constexpr unsigned too_heavy            = 0x142B;    // Too heavy
constexpr unsigned couldnt_move         = 0x142C;    // Couldn't move that
constexpr unsigned give_what_to         = 0x1430;    // Give %s to
constexpr unsigned gave                 = 0x1431;    // Gave %1 to %2
constexpr unsigned gave_some            = 0x1432;    // Gave some to %s; the rest didn't fit
constexpr unsigned eat_what             = 0x1434;    // Eat what?
constexpr unsigned auto_hungriest       = 0x1435;    // Auto (hungriest)
constexpr unsigned feed_to              = 0x1436;    // Feed %s to
constexpr unsigned locked               = 0x1438;    // Locked
constexpr unsigned not_locked           = 0x1439;    // Not locked
constexpr unsigned no_key_fits          = 0x143A;    // No key fits
constexpr unsigned added_one_key        = 0x143B;    // Added 1 key
constexpr unsigned added_keys           = 0x143C;    // Added %s keys
constexpr unsigned no_keys_to_add       = 0x143D;    // No keys to add
constexpr unsigned removed_one_key      = 0x143E;    // Removed 1 key
constexpr unsigned removed_keys         = 0x143F;    // Removed %s keys
constexpr unsigned no_keys_on_ring      = 0x1440;    // No keys on the keyring
constexpr unsigned no_room_for_keys     = 0x1441;    // No room for the keys
constexpr unsigned added_to_keyring     = 0x1442;    // Added to the keyring
constexpr unsigned innkeeper_key        = 0x1443;    // The innkeeper wants that key back
constexpr unsigned alagner_key          = 0x1444;    // That key goes back to Alagner
constexpr unsigned avatar_must          = 0x1446;    // The Avatar must do this
constexpr unsigned someone              = 0x1448;    // someone
constexpr unsigned something            = 0x1449;    // something
constexpr unsigned stone                = 0x144A;    // stone
constexpr unsigned no_charges           = 0x144B;    // %s (no charges)
constexpr unsigned one_charge           = 0x144C;    // %s (1 charge)
constexpr unsigned charges              = 0x144D;    // %1 (%2 charges)
constexpr unsigned count_of             = 0x144E;    // %1 of %2
constexpr unsigned count                = 0x144F;    // %1 %2
}

constexpr unsigned qotc_msg_end = 0x2000;    // The block ends before this.

// The text of message 'id' (0: none, ""), as loaded now.
inline const char* Qotc_msg(unsigned id) {
	return id ? get_text_msg(id - msg_file_start) : "";
}

// How many messages in a row from 'first' have text (at most 'most'): a
// group a translation may make longer or shorter.
inline unsigned Qotc_msg_count(unsigned first, unsigned most) {
	unsigned count = 0;
	while (count < most && first + count - msg_file_start < static_cast<unsigned>(get_num_text_msgs())
		   && *get_text_msg(first + count - msg_file_start)) {
		++count;
	}
	return count;
}

// Message 'id' with its placeholders filled from 'args': "%s" takes the
// next one, "%1" to "%9" a given one (so a translation can change their
// order: "Gave %1 to %2"), "%%" is a percent sign.  A missing one is left
// out.  "%s waves." with "Marc": "Marc waves."
inline std::string Qotc_msg(unsigned id, const std::vector<std::string>& args) {
	const std::string text = Qotc_msg(id);
	std::string       out;
	std::size_t       next = 0;
	for (std::size_t i = 0; i < text.size(); ++i) {
		const char after = i + 1 < text.size() ? text[i + 1] : '\0';
		if (text[i] != '%' || (after != 's' && after != '%' && (after < '1' || after > '9'))) {
			out += text[i];
			continue;
		}
		++i;
		if (after == '%') {
			out += '%';
			continue;
		}
		const std::size_t which = after == 's' ? next++ : static_cast<std::size_t>(after - '1');
		if (which < args.size()) {
			out += args[which];
		}
	}
	return out;
}

inline std::string Qotc_msg(unsigned id, std::initializer_list<std::string> args) {
	return Qotc_msg(id, std::vector<std::string>(args));
}

inline std::string Qotc_msg(unsigned id, const std::string& arg) {
	return Qotc_msg(id, {arg});
}

#endif
