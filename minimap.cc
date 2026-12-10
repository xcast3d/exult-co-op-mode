/*
 * The corner minimap: see minimap.h.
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

#ifdef HAVE_CONFIG_H
#	include <config.h>
#endif

#include "minimap.h"

#include "actors.h"
#include "chunks.h"
#include "chunkter.h"
#include "exult_constants.h"
#include "gamemap.h"
#include "gamewin.h"
#include "ibuf8.h"
#include "palette.h"
#include "ucmachine.h"

#include <algorithm>
#include <array>
#include <vector>

namespace Minimap {
	bool enabled = false;
	bool large   = false;
}    // namespace Minimap

namespace {
	// Each chunk's ground as a grid of averaged colours.
	constexpr int cells     = 4;
	constexpr int cell_size = c_tiles_per_chunk / cells;    // Tiles per cell side.
	constexpr int span      = 12 * cells;                   // 12 chunks across, a pixel per cell.
	constexpr int size      = span + 2;                     // With a black edge.

	struct Terrain_colors {
		bool                                     ready = false;
		std::array<unsigned char, cells * cells> cell{};
	};

	std::vector<Terrain_colors> terrain_colors;    // By terrain number.

	const Palette& day_palette() {
		static Palette palette;
		static bool    set = false;
		if (!set) {
			palette.set(PALETTE_DAY, 100, false);
			set = true;
		}
		return palette;
	}

	// Work out a terrain's colours from its rendered flats (as Exult's own
	// minimap writer does), once.
	const Terrain_colors& colors_for(int tnum) {
		static const Terrain_colors none;
		Game_map*                   map = Game_window::get_instance()->get_map();
		if (tnum < 0 || tnum >= map->get_num_chunk_terrains()) {
			return none;
		}
		if (terrain_colors.size() < static_cast<size_t>(map->get_num_chunk_terrains())) {
			terrain_colors.resize(map->get_num_chunk_terrains());
		}
		Terrain_colors& colors = terrain_colors[tnum];
		if (colors.ready) {
			return colors;
		}
		Chunk_terrain* terrain = Game_map::get_terrain(tnum);
		Image_buffer8* flats   = terrain ? terrain->get_rendered_flats() : nullptr;
		if (!flats) {
			return none;
		}
		const Palette&       pal  = day_palette();
		const unsigned char* bits = flats->get_bits();
		const int            w    = flats->get_width();
		const int            h    = flats->get_height();
		for (int cy = 0; cy < cells; ++cy) {
			for (int cx = 0; cx < cells; ++cx) {
				unsigned long sum[3] = {0, 0, 0};
				int           count  = 0;
				for (int y = cy * h / cells; y < (cy + 1) * h / cells; ++y) {
					for (int x = cx * w / cells; x < (cx + 1) * w / cells; ++x) {
						const unsigned char pixel = bits[y * w + x];
						sum[0] += pal.get_red(pixel);
						sum[1] += pal.get_green(pixel);
						sum[2] += pal.get_blue(pixel);
						++count;
					}
				}
				count = std::max(count, 1);
				colors.cell[cy * cells + cx]
						= static_cast<unsigned char>(pal.find_color(sum[0] / count, sum[1] / count, sum[2] / count));
			}
		}
		colors.ready = true;
		return colors;
	}

	// Which cells of each chunk lie under a mountain top, a bit per cell.
	// Without this the map showed the passages inside mountains, painted
	// from the cave floor.  Bits are only ever added: a chunk read before
	// its neighbours (whose mountain tops cover it too), or read again after
	// it was dropped, knew less, and the passages came back as the party
	// came near.  For the map it was worked out on.
	std::vector<int> mountain_cells;
	int              mountain_map = -1;

	int mountain_mask(Game_map* map, int cx, int cy) {
		if (mountain_map != map->get_num() || mountain_cells.empty()) {
			mountain_map = map->get_num();
			mountain_cells.assign(c_num_chunks * c_num_chunks, 0);
		}
		int& mask = mountain_cells[cy * c_num_chunks + cx];
		if (!map->is_chunk_read(cx, cy)) {
			return mask;
		}
		Map_chunk* chunk = map->get_chunk_unsafe(cx, cy);
		if (chunk && chunk->has_dungeon()) {
			for (int cell = 0; cell < cells * cells; ++cell) {
				const int tx = (cell % cells) * cell_size + cell_size / 2;
				const int ty = (cell / cells) * cell_size + cell_size / 2;
				if (chunk->is_dungeon(tx, ty)) {
					mask |= 1 << cell;
				}
			}
		}
		return mask;
	}

	// Is the cell holding tile (tx, ty) under a mountain?
	bool under_mountain(Game_map* map, int tx, int ty) {
		tx             = (tx % c_num_tiles + c_num_tiles) % c_num_tiles;
		ty             = (ty % c_num_tiles + c_num_tiles) % c_num_tiles;
		const int cell = ((ty % c_tiles_per_chunk) / cell_size) * cells + (tx % c_tiles_per_chunk) / cell_size;
		return (mountain_mask(map, tx / c_tiles_per_chunk, ty / c_tiles_per_chunk) >> cell) & 1;
	}

	// Mountains are black; a way in (a cell with mountain on two sides or
	// more, a notch in it) is bright, to stand out against them.
	unsigned char entrance_color() {
		static int color = -1;
		if (color < 0) {
			color = day_palette().find_color(60, 52, 30);
		}
		return static_cast<unsigned char>(color);
	}

	unsigned char avatar_color() {
		static int color = -1;
		if (color < 0) {
			color = day_palette().find_color(63, 63, 63);
		}
		return static_cast<unsigned char>(color);
	}

	// The Avatar's dot: white with a black edge.
	void paint_dot(Image_buffer8* buffer, int x, int y) {
		buffer->fill8(0, 4, 4, x - 2, y - 2);
		buffer->fill8(avatar_color(), 2, 2, x - 1, y - 1);
	}

	// The map has its own layer, sized by Exult's HUD scale (Game Engine's
	// UI options), so it stays the same size on screen whatever the game
	// area's resolution; drawn in the game view, a big game area made it
	// tiny.
	constexpr int layer_z = -3;    // Under a conversation's layers (-1, 0).
	int           layer   = -1;
	bool          shown   = false;

	void paint_map() {
		Game_window* gwin   = Game_window::get_instance();
		Actor*       viewer = gwin->get_camera_actor();
		if (!viewer || gwin->is_in_dungeon()) {
			Minimap::hide();    // Overworld only.
			return;
		}
		if (layer < 0) {
			// Over the world, under conversations and windows.
			layer = gwin->create_layer("Corner minimap", size, size, 255, 0, layer_z);
			if (layer < 0) {
				return;
			}
			gwin->layer_set_ui_kind(layer, Image_window::UiLayerHudGumps);
		}
		Image_buffer8* buffer = gwin->get_layer_ibuf(layer);
		if (!buffer) {
			return;
		}
		// Redrawn only when the view or the Avatar moves.
		static Tile_coord drawn_at(-1, -1, -1);
		static Tile_coord drawn_avatar(-1, -1, -1);
		Actor*            avatar  = gwin->get_main_actor();
		const Tile_coord  at      = viewer->get_tile();
		const bool        on_map  = avatar && avatar->get_map() == viewer->get_map();
		const Tile_coord  dot     = on_map ? avatar->get_tile() : Tile_coord(-1, -1, -1);
		const bool        changed = at != drawn_at || dot != drawn_avatar;
		if (changed || !shown) {
			drawn_at       = at;
			drawn_avatar   = dot;
			Game_map* map  = gwin->get_map();
			const int left = at.tx - span / 2 * cell_size;
			const int top  = at.ty - span / 2 * cell_size;
			buffer->clear_clip();
			buffer->fill8(0);
			for (int y = 0; y < span; ++y) {
				const int ty = ((top + y * cell_size) % c_num_tiles + c_num_tiles) % c_num_tiles;
				for (int x = 0; x < span; ++x) {
					const int             tx     = ((left + x * cell_size) % c_num_tiles + c_num_tiles) % c_num_tiles;
					const Terrain_colors& colors = colors_for(map->get_terrain_num(tx / c_tiles_per_chunk, ty / c_tiles_per_chunk));
					if (!colors.ready) {
						continue;
					}
					const int     cell  = ((ty % c_tiles_per_chunk) / cell_size) * cells + (tx % c_tiles_per_chunk) / cell_size;
					unsigned char color = colors.cell[cell];
					if (under_mountain(map, tx, ty)) {
						color = 0;
					} else {
						const int sides = under_mountain(map, tx - cell_size, ty) + under_mountain(map, tx + cell_size, ty)
										  + under_mountain(map, tx, ty - cell_size) + under_mountain(map, tx, ty + cell_size);
						if (sides >= 2) {
							color = entrance_color();
						}
					}
					buffer->put_pixel8(color, 1 + x, 1 + y);
				}
			}
			if (on_map) {
				const int dx = (dot.tx - left) / cell_size;
				const int dy = (dot.ty - top) / cell_size;
				if (dx >= 2 && dy >= 2 && dx < span - 2 && dy < span - 2) {
					paint_dot(buffer, 1 + dx, 1 + dy);
				}
			}
			gwin->layer_set_dirty(layer);
		}
		// Top right of the game view, 5 game pixels in, at the HUD's scale.
		Image_window* iwin = gwin->get_win();
		const float   f    = iwin->get_ui_scale_factor(Image_window::UiLayerHudGumps);
		int           sx;
		int           sy;
		iwin->game_to_screen(gwin->get_width() - 5, 5, false, sx, sy);
		const int  dw        = static_cast<int>(size * f * (Minimap::large ? 1.5f : 1.0f));
		static int placed[3] = {-1, -1, -1};
		const bool moved     = placed[0] != sx - dw || placed[1] != sy || placed[2] != dw;
		if (moved) {
			placed[0] = sx - dw;
			placed[1] = sy;
			placed[2] = dw;
			gwin->layer_set_dest(layer, sx - dw, sy, dw, dw);
		}
		if (!shown) {
			gwin->layer_set_visible(layer, true);
			shown = true;
		}
		if (changed || moved) {
			gwin->set_painted();
		}
	}
}    // namespace

void Minimap::hide() {
	Game_window* gwin = Game_window::get_instance();
	if (layer >= 0 && shown) {
		gwin->layer_set_visible(layer, false);
		gwin->set_painted();
	}
	shown = false;
}

void Minimap::paint() {
	Game_window* gwin = Game_window::get_instance();
	if (!gwin->get_map() || !enabled || gwin->is_in_exult_menu()) {
		hide();
		return;
	}
	// A conversation's faces take the top of the screen: step aside.
	Usecode_machine* usecode = gwin->get_usecode();
	if (usecode && usecode->get_num_faces_on_screen() > 0) {
		hide();
		return;
	}
	paint_map();
}
