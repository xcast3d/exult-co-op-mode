/*
 *  frienddock.h - Lowering a ship's gangplank brings the ship to the shore.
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

#ifndef FRIENDDOCK_H
#define FRIENDDOCK_H

class Barge_object;
class Game_object;
class Tile_coord;

// How far (tiles) the ship may slide to bring its plank to land.
constexpr int Friend_dock_reach = 24;

// objs.cc, Game_object::activate: the raised gangplank (781) was used.
// If lowered where it is the plank would be blocked or end over water,
// and a spot within reach makes it land, the ship slides there first and
// the plank comes down when it arrives: true (the script runs later).
// Under sail, with such a spot (or landing where it is), the sails are
// furled first.  Otherwise false, and the game's own script runs now.
// Black Gate, on the host and in single player.
bool Friend_dock_plank(Game_object* plank);

// Sailing (the host or a single player, the Avatar aboard): a raised plank
// that would land from here or within reach, else null.  A Dock button
// shows under the hold button then.
Game_object* Friend_dock_ready();
// The Dock button (under the hold button): furl, slide and lower that
// plank.  False if none.
bool Friend_dock_now();

// Ground or a pier to step onto, whoever is standing there or flying over.
bool Friend_dock_is_land(const Tile_coord& tile);

// Each frame (host and single player): the ship's slide, then the plank.
void Friend_dock_frame();

// exult.cc: the host tells guests the ship moves (a slide has no sails).
void Friend_mode_barge_nudged(Barge_object* barge);

#endif
