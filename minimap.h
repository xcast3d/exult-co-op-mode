/*
 * An optional corner minimap of the ground around the view, with a dot for
 * the Avatar.
 *
 * It is drawn from each chunk's ground (its terrain's flats), averaged into
 * a few colours per chunk, so towns show as floors without walls (walls and
 * roofs are objects).  Mountains are black, with their ways in picked out.
 * It is for the overworld only.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef MINIMAP_H
#define MINIMAP_H

namespace Minimap {
	// The option (Game Display), off by default, and its size: large is
	// half as big again.
	extern bool enabled;
	extern bool large;

	// Draw it over the game view if it is on, or hide it.  Called once a
	// frame from the main loop.
	void paint();
	// Hide it now (the next paint() puts it back).
	void hide();
}    // namespace Minimap

#endif
