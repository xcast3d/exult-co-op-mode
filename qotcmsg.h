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

#include <cstdio>
#include <initializer_list>
#include <string>
#include <utility>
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
constexpr unsigned eat                  = 0x1323;    // Eat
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
// Class skills (0x1780-0x17FF; skills, classes and spells by number above).
constexpr unsigned class_off            = 0x1780;    // The Class System is off
constexpr unsigned wait_for_avatar      = 0x1781;    // Wait for the Avatar
constexpr unsigned skill_level          = 0x1782;    // %1: level %2
constexpr unsigned cant_now             = 0x1783;    // %s can't now
constexpr unsigned skill_one_second     = 0x1784;    // %s: 1 second
constexpr unsigned skill_seconds        = 0x1785;    // %1: %2 seconds
constexpr unsigned all_one_second       = 0x1786;    // All skills: 1 second
constexpr unsigned all_seconds          = 0x1787;    // All skills: %s seconds
constexpr unsigned isnt_hurt            = 0x1788;    // %s isn't hurt
constexpr unsigned nobody_hurt          = 0x1789;    // Nobody needs healing
constexpr unsigned nobody_cursed        = 0x178A;    // Nobody needs curing
constexpr unsigned out_of_range         = 0x178B;    // %1 is out of range (%2 tiles)
constexpr unsigned cant_use_on          = 0x178C;    // Can't use %1 on %2
constexpr unsigned no_hostile           = 0x178D;    // No hostile in range
constexpr unsigned nobody_in_range      = 0x178E;    // Nobody in range
constexpr unsigned needs_weapon         = 0x178F;    // Needs a weapon in hand
constexpr unsigned needs_ranged         = 0x1790;    // %s needs a bow, crossbow or sling readied
constexpr unsigned out_of_reach         = 0x1791;    // %1 is out of reach of %2's weapon
constexpr unsigned needs_ranged_ammo    = 0x1792;    // Needs a bow, crossbow or sling, and ammunition
constexpr unsigned no_room_summon       = 0x1793;    // No room
constexpr unsigned needs_shield         = 0x1794;    // %s needs a shield readied
constexpr unsigned not_your_skill       = 0x1795;    // That skill isn't yours
constexpr unsigned game_waiting         = 0x1796;    // Not now: the game is waiting
constexpr unsigned not_a_foe            = 0x1797;    // Not a foe
constexpr unsigned skill_no_target      = 0x1798;    // No target
constexpr unsigned skill_click_again    = 0x1799;    // %1 on %2? Click again
constexpr unsigned skill_again          = 0x179A;    // %1 on %2? Again
constexpr unsigned no_spellbook_bar     = 0x17A0;    // No spellbook
constexpr unsigned dont_know            = 0x17A1;    // You don't know %s
constexpr unsigned no_mana              = 0x17A2;    // %s: not enough mana, reagents or experience
constexpr unsigned empty_slot           = 0x17A3;    // Empty Slot
constexpr unsigned drag_spell           = 0x17A4;    // Drag a spell here from spellbook
constexpr unsigned slot_empty           = 0x17A5;    // Empty
constexpr unsigned slot_locked          = 0x17A6;    // Locked
constexpr unsigned not_learned          = 0x17A7;    // Not Learned
constexpr unsigned use_spell            = 0x17A8;    // Use Spell
constexpr unsigned use_skill            = 0x17A9;    // Use Skill
constexpr unsigned with_ctrl            = 0x17AA;    // %1 (Ctrl+%2)
constexpr unsigned on_slot              = 0x17AB;    // %1 on slot %2
constexpr unsigned off_the_bar          = 0x17AC;    // %s taken off the bar
constexpr unsigned spell_at_pick        = 0x17AD;    // At the Q or E pick, else the crosshair
constexpr unsigned spell_at_once        = 0x17AE;    // Cast at once
constexpr unsigned spell                = 0x17AF;    // Spell
constexpr unsigned pad_cast             = 0x17B0;    // Cast (%1)  Put on a slot (%2 held)
constexpr unsigned pad_choose_spell     = 0x17B1;    // Choose a spell (D-pad)
constexpr unsigned pad_slot             = 0x17B2;    // %1: %2
constexpr unsigned pad_put_in           = 0x17B3;    // Put %s in...

// Chat (0x1900-0x193F).
constexpr unsigned chat_says             = 0x1900;    // %1: %2
constexpr unsigned spectator             = 0x1901;    // Spectator
constexpr unsigned chat_line             = 0x1902;    // Say: %s
constexpr unsigned whisper_to_whom       = 0x1903;    // Whisper to whom? /w name text
constexpr unsigned whisper_to            = 0x1904;    // [to %1] %2
constexpr unsigned whispers              = 0x1905;    // [%1 whispers] %2
constexpr unsigned chat_help             = 0x1906;    // Try /w name text, /wave, ...
constexpr unsigned spectators_cant_emote = 0x1907;    // Spectators have no one to move
constexpr unsigned suggests              = 0x1908;    // %1 suggests: %2
constexpr unsigned chat_phrases_soon     = 0x1909;    // Chat phrases: not built yet
constexpr unsigned chat_log_off          = 0x190A;    // Chat Log Disabled
constexpr unsigned chat_log_on           = 0x190B;    // Chat Log Enabled

// Co-Op (0x1A00-0x1BFF).  The waiting bars are four each (the line, then
// two halves); companions' cards from 0x1AC0 + 2 * npc.
constexpr unsigned menu_lighting          = 0x1A00;    // Lighting
constexpr unsigned menu_targeting         = 0x1A01;    // Target System
constexpr unsigned menu_classes           = 0x1A02;    // Class System
constexpr unsigned menu_combat            = 0x1A03;    // Combat System
constexpr unsigned menu_controller        = 0x1A04;    // Controller
constexpr unsigned menu_coop              = 0x1A05;    // Co-Op Mode
constexpr unsigned menu_updates           = 0x1A06;    // Check Updates
constexpr unsigned menu_main_menu         = 0x1A07;    // Main Menu
constexpr unsigned ask_main_menu          = 0x1A08;    // Return to the main menu?
constexpr unsigned coop_hosting           = 0x1A10;    // Hosting:
constexpr unsigned coop_type              = 0x1A11;    // Type:
constexpr unsigned coop_new_players       = 0x1A12;    // New players:
constexpr unsigned coop_password          = 0x1A13;    // Password:
constexpr unsigned coop_off               = 0x1A14;    // Off
constexpr unsigned coop_on                = 0x1A15;    // On
constexpr unsigned coop_lobby_code        = 0x1A16;    // Lobby code
constexpr unsigned coop_ip_address        = 0x1A17;    // IP address
constexpr unsigned coop_closed            = 0x1A18;    // Closed
constexpr unsigned coop_open              = 0x1A19;    // Open
constexpr unsigned coop_copy              = 0x1A1A;    // Copy
constexpr unsigned coop_password_set      = 0x1A1B;    // Set (click)
constexpr unsigned coop_password_none     = 0x1A1C;    // None (click)
constexpr unsigned title_coop             = 0x1A20;    // CO-OP MODE
constexpr unsigned title_coop_hosting     = 0x1A21;    // CO-OP MODE: HOSTING
constexpr unsigned title_host             = 0x1A22;    // HOST GAME
constexpr unsigned title_host_desktop     = 0x1A23;    // HOST: DESKTOP APP ONLY
constexpr unsigned title_join             = 0x1A24;    // JOIN GAME
constexpr unsigned title_back             = 0x1A25;    // BACK
constexpr unsigned title_type_lobby       = 0x1A26;    // TYPE: LOBBY CODE
constexpr unsigned title_type_ip          = 0x1A27;    // TYPE: IP ADDRESS
constexpr unsigned title_password_set     = 0x1A28;    // PASSWORD: SET
constexpr unsigned title_password_none    = 0x1A29;    // PASSWORD: NONE
constexpr unsigned title_journey          = 0x1A2A;    // JOURNEY ONWARD
constexpr unsigned title_connect          = 0x1A2B;    // Connect to Host
constexpr unsigned join_title             = 0x1A30;    // Join a Game
constexpr unsigned join_name              = 0x1A31;    // Your Name
constexpr unsigned join_code              = 0x1A32;    // Code
constexpr unsigned join_code_ip           = 0x1A33;    // Code/IP
constexpr unsigned join_password          = 0x1A34;    // Password
constexpr unsigned password_title         = 0x1A38;    // Co-Op Password
constexpr unsigned password_label         = 0x1A39;    // Password
constexpr unsigned password_help          = 0x1A3A;    // Guests type it to join. Empty for none.
constexpr unsigned password_keys          = 0x1A3B;    // Enter sets   Esc cancels
constexpr unsigned host_name              = 0x1A40;    // Host
constexpr unsigned cant_open              = 0x1A41;    // Could not open to Co-Op
constexpr unsigned cant_open_why          = 0x1A42;    // Could not open to Co-Op: %s
constexpr unsigned cant_open_port         = 0x1A43;    // Could not open on port %s
constexpr unsigned open_on_port           = 0x1A44;    // Open on port %s
constexpr unsigned coop_is_off            = 0x1A45;    // Co-Op Mode is off
constexpr unsigned open_to_code           = 0x1A46;    // Open to Code %s
constexpr unsigned no_coop_code           = 0x1A47;    // No Co-Op code: %s
constexpr unsigned closed_to_new          = 0x1A48;    // Closed to new players
constexpr unsigned code_is                = 0x1A49;    // Code: %s
constexpr unsigned code_getting           = 0x1A4A;    // Code: getting one...
constexpr unsigned no_code                = 0x1A4B;    // No code: %s
constexpr unsigned ip_is                  = 0x1A4C;    // IP: %s
constexpr unsigned ip_unknown             = 0x1A4D;    // unknown (no lobby?)
constexpr unsigned ip_finding             = 0x1A4E;    // finding...
constexpr unsigned home_network           = 0x1A4F;    // Home network: %s
constexpr unsigned port_is                = 0x1A50;    // Port: %s
constexpr unsigned copied                 = 0x1A51;    // Copied %s
constexpr unsigned player_name            = 0x1A60;    // Player
constexpr unsigned cant_connect           = 0x1A61;    // Could not connect to host
constexpr unsigned cant_store             = 0x1A62;    // Could not store the host's world
constexpr unsigned cant_make_room         = 0x1A63;    // Could not make room for the host's world
constexpr unsigned check_disk             = 0x1A64;    // Check free disk space
constexpr unsigned needs_password         = 0x1A65;    // This game needs a password
constexpr unsigned wrong_password         = 0x1A66;    // Wrong password
constexpr unsigned ask_the_host           = 0x1A67;    // Ask the host, then type it under Password
constexpr unsigned host_removed_you       = 0x1A68;    // The host removed you from this game
constexpr unsigned game_full              = 0x1A69;    // The host's game is full
constexpr unsigned host_no_answer         = 0x1A6A;    // The host did not respond
constexpr unsigned host_refused           = 0x1A6B;    // The host refused the connection
constexpr unsigned all_taken              = 0x1A6C;    // Every companion already has a player
constexpr unsigned same_build             = 0x1A6D;    // Check that both use the same Exult build and game
constexpr unsigned downloading            = 0x1A6E;    // Downloading the host's world
constexpr unsigned kb_to_go               = 0x1A6F;    // %s KB to go
constexpr unsigned waiting_world          = 0x1A70;    // Waiting for the host's world
constexpr unsigned connecting_lobby       = 0x1A71;    // Connecting through the lobby
constexpr unsigned connecting_host        = 0x1A72;    // Connecting to host
constexpr unsigned host_in_menu           = 0x1A73;    // The host may be in a menu
constexpr unsigned esc_cancels            = 0x1A74;    // Esc cancels
constexpr unsigned autosave_name          = 0x1A78;    // Co-Op Autosave
constexpr unsigned autosaved              = 0x1A79;    // Autosaved
constexpr unsigned autosave_failed        = 0x1A7A;    // Autosave failed
constexpr unsigned watching               = 0x1A7C;    // Watching %s
constexpr unsigned watching_player        = 0x1A7D;    // Watching %1 (%2)
constexpr unsigned the_avatar             = 0x1A7E;    // the Avatar
constexpr unsigned bar_journal            = 0x1A80;    // (four lines)
constexpr unsigned bar_conversation       = 0x1A84;    // (four lines)
constexpr unsigned bar_paused             = 0x1A88;    // (four lines)
constexpr unsigned bar_scene              = 0x1A8C;    // (four lines)
constexpr unsigned bar_following          = 0x1A90;    // (four lines)
constexpr unsigned bar_spectating         = 0x1A94;    // (four lines)
constexpr unsigned list_player            = 0x1AA0;    // Player
constexpr unsigned list_character         = 0x1AA1;    // Character
constexpr unsigned list_health            = 0x1AA2;    // Health
constexpr unsigned list_spectating        = 0x1AA3;    // Spectating
constexpr unsigned avatar                 = 0x1AA4;    // Avatar
constexpr unsigned list_following         = 0x1AA5;    // %s (following)
constexpr unsigned ask_remove             = 0x1AA6;    // Remove %s from the game?
constexpr unsigned this_player            = 0x1AA7;    // this player
constexpr unsigned removed_player         = 0x1AA8;    // Removed %s
constexpr unsigned a_player               = 0x1AA9;    // a player
constexpr unsigned name_and_player        = 0x1AAA;    // %1 (%2)
constexpr unsigned pick_title             = 0x1AB0;    // Select Your Character
constexpr unsigned pick_one               = 0x1AB1;    // 1 travel companion available
constexpr unsigned pick_count             = 0x1AB2;    // %s travel companions available
constexpr unsigned pick_spectate          = 0x1AB3;    // Spectate
constexpr unsigned a_companion            = 0x1AB4;    // a companion
constexpr unsigned pick_any               = 0x1AB5;    // Available party companion
constexpr unsigned back_as                = 0x1B00;    // %1 is back as %2
constexpr unsigned has_joined             = 0x1B01;    // %s has joined
constexpr unsigned left_follows           = 0x1B02;    // %1 has left; %2 follows the party until they return
constexpr unsigned has_left               = 0x1B03;    // %s has left
constexpr unsigned free_again             = 0x1B04;    // %s is free again
constexpr unsigned not_in_save            = 0x1B05;    // %2 is not in the party in this save; %1 is now spectating
constexpr unsigned spectating_rejoins     = 0x1B06;    // %1 is now spectating; %2 rejoins the party
constexpr unsigned switches_to            = 0x1B07;    // %1 switches to %2
constexpr unsigned enters_as              = 0x1B08;    // %1 enters the world as %2
constexpr unsigned fallen_spectating      = 0x1B09;    // %2 has fallen; %1 is now spectating
constexpr unsigned left_party_spectating  = 0x1B0A;    // %2 has left the party; %1 is now spectating
constexpr unsigned joined_world           = 0x1B10;    // Joined %s's world
constexpr unsigned host_loaded            = 0x1B11;    // The host loaded a saved game
constexpr unsigned removed_closing        = 0x1B12;    // The host removed you. Exult will close.
constexpr unsigned host_stopped           = 0x1B13;    // The host stopped hosting. Exult will close.
constexpr unsigned host_gone              = 0x1B14;    // Host disconnected. Exult will close.
constexpr unsigned that_companion         = 0x1B15;    // That companion
constexpr unsigned is_another_players     = 0x1B16;    // %s is another player's
constexpr unsigned isnt_free              = 0x1B17;    // %s isn't free
constexpr unsigned none_free              = 0x1B18;    // No other companion is free
constexpr unsigned companion_taken        = 0x1B19;    // That companion is taken
constexpr unsigned cant_take_control      = 0x1B1A;    // Could not take control; spectating
constexpr unsigned beckoned               = 0x1B1B;    // You are beckoned by the Avatar
constexpr unsigned return_to_avatar       = 0x1B1C;    // You must return to the Avatar
constexpr unsigned class_enable         = 0x17C0;    // Enable:
constexpr unsigned class_bar            = 0x17C1;    // Skill bar:
constexpr unsigned class_icons          = 0x17C2;    // Skill icons:
constexpr unsigned class_ranges         = 0x17C3;    // Show skill ranges:
constexpr unsigned class_foe            = 0x17C4;    // Skills on a foe:
constexpr unsigned class_ai             = 0x17C5;    // Class AI:
constexpr unsigned class_exp            = 0x17C6;    // Experience:
constexpr unsigned bar_above_status     = 0x17D0;    // Above status bar
constexpr unsigned bar_bottom_left      = 0x17D1;    // Bottom left
constexpr unsigned bar_bottom_right     = 0x17D2;    // Bottom right
constexpr unsigned bar_top_left         = 0x17D3;    // Top left
constexpr unsigned bar_top_right        = 0x17D4;    // Top right
constexpr unsigned bar_left             = 0x17D5;    // Left side
constexpr unsigned bar_right            = 0x17D6;    // Right side
constexpr unsigned icons_colour         = 0x17D8;    // Colour
constexpr unsigned icons_parchment      = 0x17D9;    // Parchment
constexpr unsigned foe_ask              = 0x17DA;    // Ask
constexpr unsigned foe_auto             = 0x17DB;    // Auto
constexpr unsigned exp_killing_blow     = 0x17DC;    // Killing blow
constexpr unsigned exp_shared           = 0x17DD;    // Shared

// Party, orders and modes, 0x1C00-0x1C2F.
constexpr unsigned leading                  = 0x1C00;    // Leading %s
constexpr unsigned leading_avatar           = 0x1C01;    // Leading the Avatar
constexpr unsigned no_one_to_lead           = 0x1C02;    // No companion to lead
constexpr unsigned fallen_leading           = 0x1C03;    // %s has fallen; leading the Avatar
constexpr unsigned left_leading             = 0x1C04;    // %s has left the party; leading the Avatar
constexpr unsigned out_leading              = 0x1C05;    // %s is out of the fight; leading the Avatar
constexpr unsigned lead_another_players     = 0x1C06;    // %s is another player's
constexpr unsigned cant_lead                = 0x1C07;    // %s can't be led now
constexpr unsigned straying                 = 0x1C08;    // Straying from the Avatar
constexpr unsigned avatar_needs_you         = 0x1C09;    // The Avatar needs you
constexpr unsigned call_hold                = 0x1C0A;    // Hold here!
constexpr unsigned call_follow              = 0x1C0B;    // Journey Onward!
constexpr unsigned party_holds              = 0x1C0C;    // The party holds
constexpr unsigned party_follows            = 0x1C0D;    // The party follows
constexpr unsigned button_orders            = 0x1C0E;    // Orders
constexpr unsigned button_follow            = 0x1C0F;    // Follow
constexpr unsigned button_hold              = 0x1C10;    // Hold
constexpr unsigned button_stop              = 0x1C11;    // Stop
constexpr unsigned orders_now               = 0x1C12;    // Orders: %s
constexpr unsigned shortcut                 = 0x1C13;    // Shortcut: %s
constexpr unsigned follows_you              = 0x1C14;    // The party follows you
constexpr unsigned holds_here               = 0x1C15;    // The party holds where it stands
constexpr unsigned take_over                = 0x1C16;    // Take over your companion
constexpr unsigned follow_avatar            = 0x1C17;    // Follow the Avatar
constexpr unsigned combat_mode              = 0x1C18;    // Combat Mode
constexpr unsigned peaceful_mode            = 0x1C19;    // Peaceful Mode
constexpr unsigned running                  = 0x1C1A;    // Running
constexpr unsigned walking                  = 0x1C1B;    // Walking
constexpr unsigned window                   = 0x1C1C;    // Window
constexpr unsigned whose_window             = 0x1C1D;    // %1's %2
constexpr unsigned host_saves               = 0x1C1E;    // The host saves the game
constexpr unsigned lighting_on              = 0x1C1F;    // Lighting on
constexpr unsigned lighting_off             = 0x1C20;    // Lighting off
constexpr unsigned pad_needs_targeting      = 0x1C21;    // The controller needs the Target System (Game menu)
constexpr unsigned no_skill_bar             = 0x1C22;    // No skill bar (Game menu, Class System)
constexpr unsigned ring_skills              = 0x1C23;    // Skills
constexpr unsigned ring_utilities           = 0x1C24;    // Utilities
constexpr unsigned turn_the_page            = 0x1C25;    // Turn the page: %1 / %2
constexpr unsigned button_dock              = 0x1C26;    // Dock
constexpr unsigned dock_ship                = 0x1C27;    // Bring the ship in and lower the gangplank
// The party's formation, 0x1C30-0x1C3F.
constexpr unsigned formation                = 0x1C30;    // Change Party Formation
constexpr unsigned formation_pad_held       = 0x1C31;    // Change Position (D-pad)  Confirm (%s)
constexpr unsigned formation_pad            = 0x1C32;    // Navigate (D-pad)  Select (%1)  Finalize (%2)
constexpr unsigned formation_keys_held      = 0x1C33;    // Change Position (arrows)  Confirm (space)
constexpr unsigned formation_keys           = 0x1C34;    // Navigate (arrows)  Select (space)  Finalize (Escape)
constexpr unsigned formation_host_only      = 0x1C35;    // Only the host changes the party's order
constexpr unsigned formation_too_few        = 0x1C36;    // Too few companions to put in order
constexpr unsigned pad_south                = 0x1C37;    // South
constexpr unsigned pad_east                 = 0x1C38;    // East
// Battle orders, 0x1C40-0x1C5F.
constexpr unsigned isnt_a_foe               = 0x1C40;    // That isn't a foe
constexpr unsigned order_attack_who         = 0x1C41;    // Attack %s
constexpr unsigned not_party                = 0x1C42;    // That isn't one of the party
constexpr unsigned order_protect_who        = 0x1C43;    // Protect %s
constexpr unsigned order_freely             = 0x1C44;    // Fight freely
constexpr unsigned order_attack             = 0x1C45;    // Attack target
constexpr unsigned order_protect            = 0x1C46;    // Protect
constexpr unsigned order_fall_back          = 0x1C47;    // Fall back
constexpr unsigned order_current            = 0x1C48;    // * %s
constexpr unsigned attack_who               = 0x1C49;    // Attack who?
constexpr unsigned protect_who              = 0x1C4A;    // Protect who?
constexpr unsigned target_gone              = 0x1C4B;    // Target gone: fighting freely
constexpr unsigned fighting_freely          = 0x1C4C;    // Fighting freely
constexpr unsigned orders_attack            = 0x1C4D;    // Attack
// Keys named in hints, 0x1C60-0x1C6F: as printed on the keyboard.
constexpr unsigned key_space                = 0x1C60;    // Space
constexpr unsigned key_shift_space          = 0x1C61;    // Shift+Space
constexpr unsigned key_alt_space            = 0x1C62;    // Alt+Space
constexpr unsigned key_option_space         = 0x1C63;    // Option+Space
constexpr unsigned key_ctrl_space           = 0x1C64;    // Ctrl+Space
constexpr unsigned third_key_taken          = 0x1C70;    // Ctrl+Space used. Fallback is %s
// The Keys page (Game menu, Input), 0x1C80-0x1CBF: the key, then what it does.
constexpr unsigned keys_title               = 0x1C80;    // Keys
constexpr unsigned keys_button              = 0x1C81;    // Keys...
constexpr unsigned keys_targeting           = 0x1C82;    // Targeting:
constexpr unsigned keys_q                   = 0x1C83;    // Q / Shift+Q
constexpr unsigned keys_q_does              = 0x1C84;    // Next / previous person
constexpr unsigned keys_e                   = 0x1C85;    // E / Shift+E
constexpr unsigned keys_e_does              = 0x1C86;    // Next / previous thing
constexpr unsigned keys_space_does          = 0x1C87;    // The hint's first action: talk, open, use...
constexpr unsigned keys_shift_space_does    = 0x1C88;    // Its second: take all, drop, attack, view
constexpr unsigned keys_alt_space_does      = 0x1C89;    // Its third: take, split a stack, give
constexpr unsigned keys_ctrl_space_does     = 0x1C8A;    // More than three: every action (More)
constexpr unsigned keys_escape              = 0x1C8B;    // Escape
constexpr unsigned keys_escape_does         = 0x1C8C;    // Clear the pick, close windows, menu
constexpr unsigned keys_c_does              = 0x1C8D;    // Combat on or off
constexpr unsigned keys_ctrl_c              = 0x1C8E;    // Ctrl+C
constexpr unsigned keys_ctrl_c_does         = 0x1C8F;    // In combat: orders for the party
constexpr unsigned keys_moving              = 0x1C90;    // Moving and the party:
constexpr unsigned keys_wasd_does           = 0x1C91;    // Walk (doors open and close)
constexpr unsigned keys_r_does              = 0x1C92;    // Run or walk
constexpr unsigned keys_shift_tab           = 0x1C93;    // Shift+Tab
constexpr unsigned keys_shift_tab_does      = 0x1C94;    // Lead the next companion
constexpr unsigned keys_y_does              = 0x1C95;    // The party holds or follows
constexpr unsigned keys_i                   = 0x1C96;    // I / 1 to 8
constexpr unsigned keys_i_does              = 0x1C97;    // Paperdolls
constexpr unsigned keys_shift_i             = 0x1C98;    // Shift+I / Shift+1 to 8
constexpr unsigned keys_shift_i_does        = 0x1C99;    // Backpacks
constexpr unsigned keys_shift_c             = 0x1C9A;    // Shift+C
constexpr unsigned keys_shift_c_does        = 0x1C9B;    // Sort the newest window
constexpr unsigned keys_f_does              = 0x1C9C;    // Eat: choose a food, then who
constexpr unsigned keys_ctrl_1              = 0x1C9D;    // Ctrl+1 to 3
constexpr unsigned keys_ctrl_1_does         = 0x1C9E;    // Skill or spell bar slots
constexpr unsigned keys_coop                = 0x1C9F;    // Co-Op:
constexpr unsigned keys_enter               = 0x1CA0;    // Enter or /
constexpr unsigned keys_enter_does          = 0x1CA1;    // Chat (/ for commands)
constexpr unsigned keys_tab                 = 0x1CA2;    // Tab, held
constexpr unsigned keys_tab_does            = 0x1CA3;    // Who plays whom
constexpr unsigned keys_l_does              = 0x1CA4;    // Chat log on or off
constexpr unsigned keys_j_does              = 0x1CA5;    // Choose a companion or spectate
constexpr unsigned keys_y_guest_does        = 0x1CA6;    // Follow the Avatar, or take over
constexpr unsigned keys_x_does              = 0x1CA7;    // Watch the next player
constexpr unsigned page_of                  = 0x1CA8;    // %1  (page %2 of %3)
constexpr unsigned keys_u_does              = 0x1CA9;    // As Ctrl+Space, if another app takes that
// The Controller page and options, 0x1CC0-0x1CFF.
constexpr unsigned pad_shift                = 0x1CC0;    // Shift; pointer up: left click, drag
constexpr unsigned pad_alt                  = 0x1CC1;    // Alt; pointer up: right click
constexpr unsigned pad_next_person          = 0x1CC2;    // Next person or creature
constexpr unsigned pad_next_thing           = 0x1CC3;    // Next thing
constexpr unsigned pad_act                  = 0x1CC4;    // Act on the pick
constexpr unsigned pad_run                  = 0x1CC5;    // Run or walk
constexpr unsigned pad_next_character       = 0x1CC6;    // Next character
constexpr unsigned pad_next_backpack        = 0x1CC7;    // Next backpack
constexpr unsigned pad_player_list          = 0x1CC8;    // Player list (co-op, held)
constexpr unsigned pad_skills               = 0x1CC9;    // Skills ring (held)
constexpr unsigned pad_utilities            = 0x1CCA;    // Utilities ring (held)
constexpr unsigned pad_chat                 = 0x1CCB;    // Chat phrases (coming)
constexpr unsigned pad_close                = 0x1CCC;    // Close the newest window
constexpr unsigned pad_hold                 = 0x1CCD;    // The party holds or follows
constexpr unsigned pad_sort                 = 0x1CCE;    // Sort the newest window
constexpr unsigned pad_item_menu            = 0x1CCF;    // Item menu: every action (More)
constexpr unsigned pad_next_window          = 0x1CD0;    // Next window to the front
constexpr unsigned pad_arrange              = 0x1CD1;    // Arrange the open windows
constexpr unsigned pad_combat               = 0x1CD2;    // Combat on or off
constexpr unsigned pad_paperdoll            = 0x1CD3;    // Paperdoll
constexpr unsigned pad_stats                = 0x1CD4;    // Stats
constexpr unsigned pad_escape               = 0x1CD5;    // Clear the pick, close, menu
constexpr unsigned pad_left_stick           = 0x1CD6;    // Left stick
constexpr unsigned pad_walk                 = 0x1CD7;    // Walk
constexpr unsigned pad_right_stick          = 0x1CD8;    // Right stick
constexpr unsigned pad_pointer              = 0x1CD9;    // Pointer
constexpr unsigned pad_held                 = 0x1CDA;    // %s, held
constexpr unsigned pad_menus                = 0x1CDB;    // Menus:
constexpr unsigned pad_up_down              = 0x1CDC;    // Up / Down, left stick
constexpr unsigned pad_move_highlight       = 0x1CDD;    // Move the highlight
constexpr unsigned pad_choose               = 0x1CDE;    // Choose
constexpr unsigned pad_or                   = 0x1CDF;    // %1 or %2
constexpr unsigned pad_back                 = 0x1CE0;    // Back
constexpr unsigned pad_left_right           = 0x1CE1;    // Left / Right
constexpr unsigned pad_change               = 0x1CE2;    // Change a setting
constexpr unsigned pad_by_ten               = 0x1CE3;    // By ten; Load/Save buttons
constexpr unsigned pad_conversations        = 0x1CE4;    // Conversations:
constexpr unsigned pad_reply_keys           = 0x1CE5;    // %1 / %2, Up / Down
constexpr unsigned pad_pick_reply           = 0x1CE6;    // Pick a reply
constexpr unsigned pad_say_it               = 0x1CE7;    // Say it; skip the intro
constexpr unsigned pad_bye                  = 0x1CE8;    // Bye
constexpr unsigned pad_up                   = 0x1CE9;    // Up
constexpr unsigned pad_down                 = 0x1CEA;    // Down
constexpr unsigned pad_left                 = 0x1CEB;    // Left
constexpr unsigned pad_right                = 0x1CEC;    // Right
constexpr unsigned pad_enable               = 0x1CED;    // Controller:
constexpr unsigned pad_speed                = 0x1CEE;    // Pointer speed:
constexpr unsigned pad_hide                 = 0x1CEF;    // Pointer hides after:
constexpr unsigned pad_swap                 = 0x1CF0;    // Swap %1 and %2:
constexpr unsigned pad_buttons              = 0x1CF1;    // Buttons...
constexpr unsigned pad_needs_target_system  = 0x1CF2;    // Needs the Target System on
constexpr unsigned speed_slowest            = 0x1CF3;    // Slowest
constexpr unsigned speed_slow               = 0x1CF4;    // Slow
constexpr unsigned speed_normal             = 0x1CF5;    // Normal
constexpr unsigned speed_fast               = 0x1CF6;    // Fast
constexpr unsigned speed_fastest            = 0x1CF7;    // Fastest
// Options pages, 0x1D00-0x1D3F: Lighting, Input, the Target System's, Game Engine.
constexpr unsigned light_enabled            = 0x1D00;    // Lighting:
constexpr unsigned light_shadows            = 0x1D01;    // Shadows:
constexpr unsigned light_strength           = 0x1D02;    // Strength:
constexpr unsigned light_sunlight           = 0x1D03;    // Sunlight:
constexpr unsigned light_night              = 0x1D04;    // Night edges:
constexpr unsigned light_colour             = 0x1D05;    // Colour:
constexpr unsigned opt_off                  = 0x1D06;    // Off
constexpr unsigned opt_on                   = 0x1D07;    // On
constexpr unsigned shadows_soft             = 0x1D08;    // Soft
constexpr unsigned shadows_hard             = 0x1D09;    // Hard
constexpr unsigned strength_low             = 0x1D0A;    // Low
constexpr unsigned strength_medium          = 0x1D0B;    // Medium
constexpr unsigned strength_high            = 0x1D0C;    // High
constexpr unsigned sun_soft                 = 0x1D0D;    // Soft
constexpr unsigned sun_bright               = 0x1D0E;    // Bright
constexpr unsigned night_subtle             = 0x1D0F;    // Subtle
constexpr unsigned night_deeper             = 0x1D10;    // Deeper
constexpr unsigned colour_full              = 0x1D11;    // Full colour
constexpr unsigned colour_palette           = 0x1D12;    // Game palette
constexpr unsigned wasd                     = 0x1D13;    // WASD movement:
constexpr unsigned gumps_pause_coop         = 0x1D14;    // Gumps pause game (not in co-op):
constexpr unsigned target_enable            = 0x1D15;    // Enable (Q, E, Space):
constexpr unsigned target_smart             = 0x1D16;    // Smart pickup placement:
constexpr unsigned target_sort              = 0x1D17;    // Sort container (Shift+C):
constexpr unsigned target_q_party           = 0x1D18;    // Q: party out of combat:
constexpr unsigned target_e_loot            = 0x1D19;    // E: loot (gold, gems, equipment):
constexpr unsigned target_e_decor           = 0x1D1A;    // E: decor (dishes, papers):
constexpr unsigned target_e_furniture       = 0x1D1B;    // E: furniture (chairs, candles):
constexpr unsigned target_e_doors           = 0x1D1C;    // E: doors, hidden walls, lamps:
constexpr unsigned target_e_usable          = 0x1D1D;    // E: usable (levers, buckets):
constexpr unsigned target_e_signs           = 0x1D1E;    // E: signs, plaques, graves:
// Lobby problems, 0x1D40-0x1D5F.  %s is the lobby's or the system's own
// words, in English.
constexpr unsigned lobby_host_app_only      = 0x1D40;    // Hosting needs the Mac or Windows app
constexpr unsigned lobby_code_too_long      = 0x1D41;    // That code is too long
constexpr unsigned lobby_no_codes           = 0x1D42;    // This build has no lobby codes
constexpr unsigned lobby_no_codes_join      = 0x1D43;    // This build has no lobby codes; join by address
constexpr unsigned lobby_connection_closed  = 0x1D44;    // The connection closed
constexpr unsigned lobby_connection_error   = 0x1D45;    // Connection error: %s
constexpr unsigned lobby_send_failed        = 0x1D46;    // Send failed: %s
constexpr unsigned lobby_timed_out          = 0x1D47;    // Could not connect through the lobby (timed out)
constexpr unsigned lobby_error_says         = 0x1D48;    // Lobby error: %s
constexpr unsigned lobby_unreachable        = 0x1D49;    // Could not reach the lobby
constexpr unsigned lobby_closed_code        = 0x1D4A;    // The lobby closed the code
constexpr unsigned lobby_error              = 0x1D4B;    // Lobby error
constexpr unsigned lobby_no_direct          = 0x1D4C;    // No direct connection could be made to the host
constexpr unsigned lobby_host_stopped       = 0x1D4D;    // The host stopped hosting
constexpr unsigned lobby_cant_open          = 0x1D4E;    // Could not open the lobby (%s)
constexpr unsigned lobby_unreachable_why    = 0x1D4F;    // Could not reach the lobby (%s)
constexpr unsigned lobby_closed_connection  = 0x1D50;    // The lobby closed the connection
constexpr unsigned lobby_browser_code       = 0x1D51;    // In a browser, join with the host's lobby code
constexpr unsigned keys_shift_y             = 0x1D52;    // Shift+Y
constexpr unsigned keys_shift_y_does        = 0x1D53;    // Dock the ship, near a pier or shore
constexpr unsigned ring_crumbles            = 0x1D54;    // %s's Ring of Regeneration crumbles away
constexpr unsigned wait                     = 0x1D55;    // Wait
constexpr unsigned wait_how_long            = 0x1D56;    // Wait how long?
constexpr unsigned wait_one_hour            = 0x1D57;    // 1 hour
constexpr unsigned wait_hours               = 0x1D58;    // %s hours
constexpr unsigned wait_until_morning       = 0x1D59;    // Until morning
constexpr unsigned wait_until_evening       = 0x1D5A;    // Until evening
constexpr unsigned cant_wait_enemies        = 0x1D5B;    // Not with enemies about
constexpr unsigned cant_wait_sailing        = 0x1D5C;    // Not while sailing
constexpr unsigned waited_until_am          = 0x1D5D;    // It is now %s am
constexpr unsigned waited_until_pm          = 0x1D5E;    // It is now %s pm
constexpr unsigned sell                     = 0x1D5F;    // sell
constexpr unsigned sell_what                = 0x1D60;    // "What wouldst thou sell?"
constexpr unsigned sell_none                = 0x1D61;    // "Thou hast nothing I would buy."
constexpr unsigned sell_paid_more           = 0x1D62;    // "Here are %s gold for it. Anything else?"
constexpr unsigned sell_paid                = 0x1D63;    // "Here are %s gold for it."
constexpr unsigned sell_nothing             = 0x1D64;    // nothing
constexpr unsigned sell_offer               = 0x1D65;    // %s: %s gold
constexpr unsigned sell_offer_many          = 0x1D66;    // %s (%s): %s gold each
}

// Class skills.  A skill's name and description come from its id (the one
// sent over the network, 0-127): name 0x1600 + 2 * id, description one
// after.  A class from its companion's NPC number (Black Gate: Iolo 1 to
// Tseramed 10): its name 0x1700 + 4 * npc, then "Needs a lute" and "Needs
// a lute readied" (none for a class without an item).  Black Gate's 72
// spells by number (circle * 8 + place) from 0x1800.
constexpr unsigned qotc_msg_skills  = 0x1600;
constexpr unsigned qotc_msg_classes = 0x1700;
constexpr unsigned qotc_msg_spells  = 0x1800;
constexpr unsigned qotc_msg_cards   = 0x1AC0;    // Co-Op's companion cards: 0x1AC0 + 2 * npc.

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

// A name that is itself one of our messages (a skill's name): kept as its
// number, so a note sent to another player is read in their language.
constexpr char qotc_ref_mark = '\x02';

inline std::string Qotc_ref(unsigned id) {
	char digits[8];
	std::snprintf(digits, sizeof(digits), "%04X", id & 0xFFFF);
	return qotc_ref_mark + std::string(digits);
}

// A message and its names, read only when shown: "Iolo can't now".
struct Qotc_note {
	unsigned                 msg = 0;    // 0: nothing to say.
	std::vector<std::string> names;

	Qotc_note() = default;

	Qotc_note(unsigned m, std::vector<std::string> n = {}) : msg(m), names(std::move(n)) {}

	explicit operator bool() const {
		return msg != 0;
	}

	std::string text() const {
		std::vector<std::string> shown;
		for (const std::string& name : names) {
			unsigned ref = 0;
			if (name.size() == 5 && name[0] == qotc_ref_mark && std::sscanf(name.c_str() + 1, "%4x", &ref) == 1
				&& ref >= qotc_msg_first && ref < qotc_msg_end) {
				shown.emplace_back(Qotc_msg(ref));
			} else {
				shown.push_back(name);
			}
		}
		return msg ? Qotc_msg(msg, shown) : std::string();
	}
};

// A note for the network (notices, a refused skill): a first byte that is
// never printable, the number (two bytes), then each name ended by a zero
// byte; at most 4 names and 120 bytes.
constexpr unsigned char qotc_note_byte      = 1;
constexpr std::size_t   qotc_note_names_max = 4;
constexpr std::size_t   qotc_note_bytes_max = 120;

inline std::vector<unsigned char> Qotc_note_bytes(const Qotc_note& note) {
	std::vector<unsigned char> bytes{
			qotc_note_byte, static_cast<unsigned char>(note.msg >> 8), static_cast<unsigned char>(note.msg & 0xFF)};
	for (std::size_t i = 0; i < note.names.size() && i < qotc_note_names_max; ++i) {
		for (const char chr : note.names[i]) {
			if (bytes.size() + 1 >= qotc_note_bytes_max) {
				break;
			}
			bytes.push_back(static_cast<unsigned char>(chr));
		}
		bytes.push_back(0);
	}
	return bytes;
}

inline bool Qotc_printable(unsigned char chr) {
	return chr >= 32 && chr < 127;
}

// A note that came from another player: only our own messages, names of
// printable characters (and message references).  An empty note (msg 0)
// if the bytes aren't one.
inline Qotc_note Qotc_note_read(const std::vector<unsigned char>& bytes) {
	if (bytes.empty() || bytes[0] != qotc_note_byte) {
		return {};
	}
	Qotc_note note(bytes.size() >= 3 ? (unsigned{bytes[1]} << 8) | bytes[2] : 0, {std::string()});
	if (note.msg < qotc_msg_first || note.msg >= qotc_msg_end) {
		return {};
	}
	for (std::size_t i = 3; i < bytes.size(); ++i) {
		if (bytes[i] == 0) {
			if (note.names.size() >= qotc_note_names_max) {
				break;
			}
			note.names.emplace_back();
		} else if (Qotc_printable(bytes[i]) || (bytes[i] == static_cast<unsigned char>(qotc_ref_mark) && note.names.back().empty())) {
			note.names.back() += static_cast<char>(bytes[i]);
		}
	}
	return note;
}

// Its text, in this one's language; empty if none.  Bytes that aren't a
// note are plain text, printable characters only.
inline std::string Qotc_note_text(const std::vector<unsigned char>& bytes) {
	auto printable = Qotc_printable;
	if (!bytes.empty() && bytes[0] == qotc_note_byte) {
		return Qotc_note_read(bytes).text();
	}
	std::string text;
	for (const unsigned char chr : bytes) {
		if (printable(chr)) {
			text += static_cast<char>(chr);
		}
	}
	return text;
}

#endif
