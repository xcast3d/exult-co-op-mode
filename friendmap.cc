/*
 * Friend Mode's corner minimap with player dots.  (The world map on U is
 * shelved in docs/friend-mode/shelved/world-map.cc.)
 */
#ifdef HAVE_CONFIG_H
#	include <config.h>
#endif

#include "friendmap.h"

#include "actors.h"
#include "chunks.h"
#include "chunkter.h"
#include "exult_constants.h"
#include "font.h"
#include "gamemap.h"
#include "gamewin.h"
#include "ibuf8.h"
#include "palette.h"
#include "shapeid.h"

#include <algorithm>
#include <array>

bool Friend_minimap_enabled = true;
bool Friend_minimap_large   = false;

namespace {
// Each chunk's ground as a grid of averaged colors for the corner minimap
// (and one color for the whole chunk, which the shelved world map used).
constexpr int cells     = 4;
constexpr int cell_size = c_tiles_per_chunk / cells;    // Tiles per cell side.

struct Terrain_colors {
	bool                                    ready = false;
	std::array<unsigned char, cells * cells> cell{};
	unsigned char                           whole = 0;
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

// Work out a terrain's colors from its rendered flats (as Exult's own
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
	const Palette&       pal   = day_palette();
	const unsigned char* bits  = flats->get_bits();
	const int            w     = flats->get_width();
	const int            h     = flats->get_height();
	unsigned long        all[3] = {0, 0, 0};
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
			for (int c = 0; c < 3; ++c) {
				all[c] += sum[c];
			}
			colors.cell[cy * cells + cx] = static_cast<unsigned char>(
					pal.find_color(sum[0] / count, sum[1] / count, sum[2] / count));
		}
	}
	const unsigned long pixels = std::max(1, w * h);
	colors.whole               = static_cast<unsigned char>(pal.find_color(all[0] / pixels, all[1] / pixels, all[2] / pixels));
	colors.ready               = true;
	return colors;
}

// A player's dot: their color with a black edge.
// Which cells of each chunk lie under a mountain top (2026-11-29: the map
// showed the passages inside mountains, painted from the cave floor).  A
// bit per cell.  Bits are only ever added: a chunk read before its
// neighbours (whose mountain tops cover it too), or read again after it was
// dropped, knew less, and the passages came back as the party came near.
// For the map it was worked out on.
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
	tx = (tx % c_num_tiles + c_num_tiles) % c_num_tiles;
	ty = (ty % c_num_tiles + c_num_tiles) % c_num_tiles;
	const int cell = ((ty % c_tiles_per_chunk) / cell_size) * cells + (tx % c_tiles_per_chunk) / cell_size;
	return (mountain_mask(map, tx / c_tiles_per_chunk, ty / c_tiles_per_chunk) >> cell) & 1;
}

// Mountains are black; a way in (a cell with mountain on two sides or
// more, a notch in it) is bright, to stand out against them.
unsigned char mountain_color() {
	return 0;
}

unsigned char entrance_color() {
	static int color = -1;
	if (color < 0) {
		color = day_palette().find_color(60, 52, 30);
	}
	return static_cast<unsigned char>(color);
}

void paint_dot(Image_buffer8* buffer, int x, int y, int color) {
	buffer->fill8(0, 4, 4, x - 2, y - 2);
	buffer->fill8(static_cast<unsigned char>(color), 2, 2, x - 1, y - 1);
}

// The map has its own layer, sized by Exult's HUD scale (Game Engine's UI
// options), so it stays the same size on screen whatever the game area's
// resolution; drawn in the game view, a big game area made it tiny.
constexpr int minimap_layer_z = -3;    // Under a conversation's layers (-1, 0).
int  map_layer = -1;
bool map_shown = false;
int  map_bottom = -1;    // Where the minimap ends on screen, while shown.

// The hold / follow button, and the dock button under it while sailing
// near a shore: each its own layer, at the HUD's scale like the map.
struct Corner_button {
	const char* name;                       // The layer's.
	int         layer   = -1;
	bool        shown   = false;
	std::string drawn;                      // The label it has.
	int         rect[4] = {0, 0, 0, 0};     // On screen: x, y, w, h.
	int         w;                          // Wider for a longer label (a translation's).
};
constexpr int button_min_w = 46;    // Game pixels, before the HUD's scale ("Follow" fits).
constexpr int button_h     = 13;
Corner_button hold_button{"Hold button", -1, false, {}, {0, 0, 0, 0}, button_min_w};
Corner_button dock_button{"Dock button", -1, false, {}, {0, 0, 0, 0}, button_min_w};

void hide_corner_map() {
	Game_window* gwin = Game_window::get_instance();
	if (map_layer >= 0 && map_shown) {
		gwin->layer_set_visible(map_layer, false);
		gwin->set_painted();
	}
	map_shown  = false;
	map_bottom = -1;
}

void hide_button(Corner_button& button) {
	Game_window* gwin = Game_window::get_instance();
	if (button.layer >= 0 && button.shown) {
		gwin->layer_set_visible(button.layer, false);
		gwin->set_painted();
	}
	button.shown = false;
}

// Exult's drawn button (as Basic_button's colours) with the label, its top
// at 'top' on screen (-1: the top-right corner).  Returns its bottom.
int paint_button(Corner_button& button, const std::string& label, int top) {
	Game_window* gwin = Game_window::get_instance();
	auto         font = fontManager.get_font("SMALL_BLACK_FONT");
	// As wide as its label needs, growing to the left; never narrower than
	// "Follow"'s.  A new width needs a new layer.
	const int width = std::max(button_min_w, font ? font->get_text_width(label.c_str()) + 10 : 0);
	if (button.layer >= 0 && width != button.w) {
		gwin->destroy_layer(button.layer);
		button.layer   = -1;
		button.shown   = false;
		button.rect[2] = 0;
	}
	button.w = width;
	if (button.layer < 0) {
		button.layer = gwin->create_layer(button.name, button.w, button_h, 255, 0, minimap_layer_z);    // As the map.
		if (button.layer < 0) {
			return top;
		}
		gwin->layer_set_ui_kind(button.layer, Image_window::UiLayerHudGumps);
		button.drawn.clear();
	}
	if (label != button.drawn) {
		Image_buffer8* buffer = gwin->get_layer_ibuf(button.layer);
		if (!buffer) {
			return top;
		}
		constexpr int background = 140;    // Basic_button's colours.
		buffer->clear_clip();
		buffer->fill8(0);    // The black edge.
		buffer->draw_beveled_box(1, 1, button.w - 2, button_h - 2, 1, background, background - 2, background - 2,
								 background + 3, background + 4, background + 1);
		if (font) {
			// Fonts paint into the current render target.
			Image_buffer8* prev = gwin->push_render_target(buffer);
			const int      x    = (button.w - font->get_text_width(label.c_str())) / 2;
			const int      y    = (button_h - font->get_text_height()) / 2;
			font->paint_text(buffer, label.c_str(), x, y);
			gwin->pop_render_target(prev);
		}
		gwin->layer_set_dirty(button.layer);
		button.drawn = label;
		gwin->set_painted();
	}
	Image_window* iwin = gwin->get_win();
	const float   f    = iwin->get_ui_scale_factor(Image_window::UiLayerHudGumps);
	int           sx;
	int           sy;
	iwin->game_to_screen(gwin->get_width() - 5, 5, false, sx, sy);
	const int dw = static_cast<int>(button.w * f);
	const int dh = static_cast<int>(button_h * f);
	const int at = top >= 0 ? top : sy;
	if (button.rect[0] != sx - dw || button.rect[1] != at || button.rect[2] != dw || button.rect[3] != dh) {
		button.rect[0] = sx - dw;
		button.rect[1] = at;
		button.rect[2] = dw;
		button.rect[3] = dh;
		gwin->layer_set_dest(button.layer, sx - dw, at, dw, dh);
		gwin->set_painted();
	}
	if (!button.shown) {
		gwin->layer_set_visible(button.layer, true);
		button.shown = true;
		gwin->set_painted();
	}
	return at + dh;
}

bool button_at(const Corner_button& button, float sx, float sy) {
	return button.shown && sx >= button.rect[0] && sy >= button.rect[1] && sx < button.rect[0] + button.rect[2]
		   && sy < button.rect[1] + button.rect[3];
}

void paint_corner_map(const std::vector<Friend_map_dot>& dots) {
	Game_window* gwin   = Game_window::get_instance();
	Actor*       viewer = gwin->get_camera_actor();
	if (!viewer || gwin->is_in_dungeon()) {
		hide_corner_map();    // Overworld only.
		return;
	}
	constexpr int span = 12 * cells;    // 12 chunks across, a pixel per cell.
	constexpr int size = span + 2;      // With a black edge.
	if (map_layer < 0) {
		// Over the world, under conversations (their layers are -1 and 0)
		// and windows.
		map_layer = gwin->create_layer("Corner minimap", size, size, 255, 0, minimap_layer_z);
		if (map_layer < 0) {
			return;
		}
		gwin->layer_set_ui_kind(map_layer, Image_window::UiLayerHudGumps);
	}
	Image_buffer8* buffer = gwin->get_layer_ibuf(map_layer);
	if (!buffer) {
		return;
	}
	// Redrawn only when the view or a dot moves.
	static Tile_coord                  drawn_at(-1, -1, -1);
	static std::vector<Friend_map_dot> drawn_dots;
	const Tile_coord                   at      = viewer->get_tile();
	const bool                         changed = at != drawn_at || drawn_dots.size() != dots.size()
						 || !std::equal(dots.begin(), dots.end(), drawn_dots.begin(),
								 [](const Friend_map_dot& a, const Friend_map_dot& b) {
									 return a.tile == b.tile && a.color == b.color;
								 });
	if (changed || !map_shown) {
		drawn_at   = at;
		drawn_dots = dots;
		Game_map* map  = gwin->get_map();
		const int left = at.tx - span / 2 * cell_size;
		const int top  = at.ty - span / 2 * cell_size;
		buffer->clear_clip();
		buffer->fill8(0);
		for (int y = 0; y < span; ++y) {
			const int ty = ((top + y * cell_size) % c_num_tiles + c_num_tiles) % c_num_tiles;
			for (int x = 0; x < span; ++x) {
				const int tx = ((left + x * cell_size) % c_num_tiles + c_num_tiles) % c_num_tiles;
				const Terrain_colors& colors
						= colors_for(map->get_terrain_num(tx / c_tiles_per_chunk, ty / c_tiles_per_chunk));
				if (colors.ready) {
					const int cell
							= ((ty % c_tiles_per_chunk) / cell_size) * cells + (tx % c_tiles_per_chunk) / cell_size;
					unsigned char color = colors.cell[cell];
					if (under_mountain(map, tx, ty)) {
						color = mountain_color();
					} else {
						const int sides = under_mountain(map, tx - cell_size, ty) + under_mountain(map, tx + cell_size, ty)
										  + under_mountain(map, tx, ty - cell_size)
										  + under_mountain(map, tx, ty + cell_size);
						if (sides >= 2) {
							color = entrance_color();
						}
					}
					buffer->put_pixel8(color, 1 + x, 1 + y);
				}
			}
		}
		for (const Friend_map_dot& dot : dots) {
			const int dx = (dot.tile.tx - left) / cell_size;
			const int dy = (dot.tile.ty - top) / cell_size;
			if (dx >= 2 && dy >= 2 && dx < span - 2 && dy < span - 2) {
				paint_dot(buffer, 1 + dx, 1 + dy, dot.color);
			}
		}
		gwin->layer_set_dirty(map_layer);
	}
	// Top right of the game view, 5 game pixels in, at the HUD's scale.
	Image_window* iwin = gwin->get_win();
	const float   f    = iwin->get_ui_scale_factor(Image_window::UiLayerHudGumps);
	int           sx;
	int           sy;
	iwin->game_to_screen(gwin->get_width() - 5, 5, false, sx, sy);
	const int  dw        = static_cast<int>(size * f * (Friend_minimap_large ? 1.5f : 1.0f));
	static int placed[3] = {-1, -1, -1};
	const bool moved     = placed[0] != sx - dw || placed[1] != sy || placed[2] != dw;
	if (moved) {
		placed[0] = sx - dw;
		placed[1] = sy;
		placed[2] = dw;
		gwin->layer_set_dest(map_layer, sx - dw, sy, dw, dw);
	}
	if (!map_shown) {
		gwin->layer_set_visible(map_layer, true);
		map_shown = true;
	}
	map_bottom = sy + dw;
	if (changed || moved) {
		gwin->set_painted();
	}
}
}    // namespace

void Friend_map_hide() {
	hide_corner_map();
	hide_button(hold_button);
	hide_button(dock_button);
}

void Friend_map_paint(const std::vector<Friend_map_dot>& dots, const Friend_map_button& button) {
	Game_window* gwin = Game_window::get_instance();
	if (!gwin->get_map()) {
		return;
	}
	if (Friend_minimap_enabled && !gwin->is_in_exult_menu()) {
		paint_corner_map(dots);
	} else {
		hide_corner_map();
	}
	// Under the minimap, or in the top-right corner without it; the dock
	// button under the other.
	const float gap    = 3 * gwin->get_win()->get_ui_scale_factor(Image_window::UiLayerHudGumps);
	int         bottom = map_bottom;
	auto        place  = [&](Corner_button& which, const std::string& label) {
        if (label.empty() || gwin->is_in_exult_menu()) {
            hide_button(which);
            return;
        }
        bottom = paint_button(which, label, bottom >= 0 ? bottom + static_cast<int>(gap) : -1);
	};
	place(hold_button, button.label);
	place(dock_button, button.dock);
}

int Friend_map_top_right_height() {
	int height = 0;
	if (map_shown) {
		height = 5 + static_cast<int>((12 * cells + 2) * (Friend_minimap_large ? 1.5f : 1.0f));
	}
	for (const Corner_button* each : {&hold_button, &dock_button}) {
		if (each->shown) {
			height = (height ? height + 3 : 5) + button_h;
		}
	}
	return height;
}

bool Friend_map_button_at(float sx, float sy) {
	return button_at(hold_button, sx, sy);
}

bool Friend_map_dock_button_at(float sx, float sy) {
	return button_at(dock_button, sx, sy);
}
