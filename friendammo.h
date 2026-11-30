/*
 *  friendammo.h - Party archers pick up their spent arrows and bolts.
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

#ifndef FRIENDAMMO_H
#define FRIENDAMMO_H

// See docs/friend-mode/ammo-pickup.md.

class Game_object;

// How near (tiles) a party member must be to pick up a spent shot.
constexpr int Friend_ammo_pickup_tiles = 3;

// Plain bolts never drop in the games' data (static/ammo.dat), unlike
// arrows.  A missed one lands this often (percent) all the same, so a
// crossbow's bolts can be picked up as a bow's arrows are (2026-11-30).
constexpr int Friend_ammo_bolt_land_percent = 50;

// effects.cc: does this missed shot of 'ammo_shape' land anyway?  Plain
// bolts, by chance; on the host and in single player only (guests get the
// host's through the item sync).
bool Friend_ammo_missed_bolt_lands(int ammo_shape);

// effects.cc: a missile 'ammo' fell to the ground, fired by 'shooter'.
// Only shots from the party are kept track of.
void Friend_ammo_note_spent(Game_object* ammo, Game_object* shooter);

// Each frame, from the main loop (the host and single player): members
// near a spent shot of the kind their weapon fires pick it up.
void Friend_ammo_frame();

#endif
