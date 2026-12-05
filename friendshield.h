/*
 *  friendshield.h - A party member's readied shield, drawn on their figure.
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

#ifndef FRIENDSHIELD_H
#define FRIENDSHIELD_H

// See docs/friend-mode/shield-in-world.md.  Party members' readied shields
// (2026-11-30); in all builds since 2026-12-05.  Test builds: QOTC_TEST_SHIELD=
// <shield shape> shows that shield on anyone with the off hand free.

// Game Display's "Show shields" (config/gameplay/show_shields, on by default).
extern bool Friend_show_shields;

class Actor;
class Shape_frame;

// The shield to draw on a figure as it is now.
struct Carried_shield {
	Shape_frame* frame  = nullptr;    // The picture.
	int          dx     = 0;          // Where its hot spot goes, in pixels
	int          dy     = 0;          //   from the figure's hot spot.
	bool         behind = false;      // Paint it before the figure.
};

// False when there is none to draw (no shield readied, not in the party,
// lying down, sitting, casting, invisible, or switched off).
bool Carried_shield_find(Actor* actor, Carried_shield& out);

#endif
