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

#include <string>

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

// Message 'id' with its "%s" replaced by 'arg' ("%s waves." -> "Marc
// waves."), so a translation can put the name where its language wants.
// Without a "%s", the text as it is.
inline std::string Qotc_msg(unsigned id, const std::string& arg) {
	std::string  text = Qotc_msg(id);
	const size_t at   = text.find("%s");
	if (at != std::string::npos) {
		text.replace(at, 2, arg);
	}
	return text;
}

#endif
