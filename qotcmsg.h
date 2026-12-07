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

// QotC's text lives in data/exultmsg.txt from 0x1000 on, clear of Exult's
// own (0x400-0xB1A in 1.13), so a translation's <PATCH>/exultmsg.txt can
// replace it like Exult's (docs/friend-mode/localization.md).  Each group
// has a range of its own; a message is its group's base plus an offset,
// read with get_text_msg(base + n - msg_file_start) as Exult's gumps do.
// New groups go after the last; nothing in the block is ever renumbered.

constexpr unsigned qotc_msg_first = 0x1000;

// Options pages: Game Display's rows (0x1000-0x100F), the Combat System
// page (0x1010-0x102F).
constexpr unsigned qotc_msg_game_display = 0x1000;
constexpr unsigned qotc_msg_combat       = 0x1010;

constexpr unsigned qotc_msg_end = 0x2000;    // The block ends before this.

#endif
