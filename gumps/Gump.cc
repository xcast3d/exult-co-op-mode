/*
Copyright (C) 2000-2024 The Exult Team

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
*/

#ifdef HAVE_CONFIG_H
#	include <config.h>
#endif

#include "Gump.h"

#include "Dynamic_button.h"
#include "Dynamic_shape_widget.h"
#include "Dynamic_slider.h"
#include "Dynamic_text_widget.h"
#include "Gump_button.h"
#include "Gump_manager.h"
#include "Text_button.h"
#include "U7obj.h"
#include "cheat.h"
#include "contain.h"
#include "exult.h"
#include "game.h"
#include "gamewin.h"
#include "gumpinf.h"
#include "misc_buttons.h"
#include "objiter.h"
#include "qotcmsg.h"
#include "utils.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <sstream>

/*
 *  Create a gump.
 */

Gump::Gump(
		Container_game_object* cont,    // Container it represents.
		int initx, int inity,           // Coords. on screen.
		int       shnum,                // Shape #.
		ShapeFile shfile)
		: Gump_Base(shnum, 0, shfile), container(cont), x(initx), y(inity), handles_kbd(false) {
	if (container) {
		if (container->validGumpXY()) {
			if (Game_window::get_instance() == gwin && gwin->get_win()) {
				int cgx;
				int cgy;
				gwin->get_win()->screen_to_game(container->getGumpX(), container->getGumpY(), false, cgx, cgy);
				Shape_frame* s = get_shape();
				if (s) {
					x = cgx - s->get_width() / 2 + s->get_xleft();
					y = cgy - s->get_height() / 2 + s->get_yabove();
				} else {
					x = cgx;
					y = cgy;
				}
			} else {
				x = container->getGumpX();
				y = container->getGumpY();
			}
		}
	}
}

/*
 *  Create, centered on screen.
 */

Gump::Gump(
		Container_game_object* cont,     // Container it represents.
		int                    shnum,    // Shape #.
		ShapeFile              shfile)
		: Gump_Base(shnum, shnum == -1 ? -1 : 0, shfile), container(cont), x(0), y(0), handles_kbd(false) {
	center_rect_on_screen(Gump::get_rect());
}

/*
 *  Create for cloning.
 */

Gump::Gump(Container_game_object* cont, int initx, int inity, Gump* from)
		: Gump_Base(from->get_shapenum(), from->get_framenum(), from->get_shapefile()), container(cont), x(initx), y(inity),
		  object_area(from->object_area), handles_kbd(false) {
	// Clone widgets.
	for (auto* elem : from->elems) {
		if (elem) {
			auto* cloned = elem->clone(this);
			if (cloned) {
				add_elem(cloned);
			}
		}
	}
}

/*
 *  Delete gump.
 */

Gump::~Gump() {
	free_render_layer();
	for (auto* elem : elems) {
		delete elem;
	}
	if (container) {    // Probabbly dont need to check.. but would crash the
						// game if it was NULL.
		// Store the display coordinates of the gump's shape centre
		if (Game_window::get_instance() == gwin && gwin->get_win()) {
			int          cgx = x;
			int          cgy = y;
			Shape_frame* s   = get_shape();
			if (s) {
				cgx = x - s->get_xleft() + s->get_width() / 2;
				cgy = y - s->get_yabove() + s->get_height() / 2;
			}
			int dcx;
			int dcy;
			gwin->get_win()->game_to_screen(cgx, cgy, false, dcx, dcy);
			container->setGumpXY(dcx, dcy);
		} else {
			container->setGumpXY(x, y);
		}
	}
}

/*
 *  Release this gump's overlay layer, if any. Guard against gwin having
 *  already been torn down at program exit.
 */
void Gump::free_render_layer() {
	if (render_layer >= 0 && Game_window::get_instance() == gwin) {
		gwin->destroy_layer(render_layer);
	}
	render_layer = -1;
	layer_bounds = TileRect(0, 0, 0, 0);
	if (render_layer2 >= 0 && Game_window::get_instance() == gwin) {
		gwin->destroy_layer(render_layer2);
	}
	render_layer2 = -1;
	layer_bounds2 = TileRect(0, 0, 0, 0);
}

/*
 *   Set centered.
 */

void Gump::center_rect_on_screen(const TileRect& rect) {
	x = (gwin->get_width() - rect.w) / 2 - rect.x;
	y = (gwin->get_height() - rect.h) / 2 - rect.y;
}

void Gump::set_pos() {
	// reset coords to 0 while getting rect
	x         = 0;
	y         = 0;
	auto rect = get_rect();
	// mark old position dirty
	gwin->add_dirty(rect);
	center_rect_on_screen(rect);

	// mark new position dirty
	gwin->add_dirty(get_rect());
}

void Gump::set_pos(int newx, int newy) {    // Set new spot on screen.
	if (x == newx && y == newy) {
		return;
	}
	// mark old position dirty
	gwin->add_dirty(get_rect());
	x = newx;
	y = newy;
	// mark new position dirty
	gwin->add_dirty(get_rect());
}

void Gump::set_object_area(TileRect area, int checkx, int checky, bool set_check) {
	// Try to read container area and checkmark position from gump_info.txt
	if (get_shapenum() >= 0 && get_shapefile() == SF_GUMPS_VGA) {
		const Gump_info* info = Gump_info::get_gump_info(get_shapenum());
		if (info) {
			if (info->has_area) {
				area.x = info->container_x;
				area.y = info->container_y;
				area.w = info->container_w;
				area.h = info->container_h;
			}
			if (info->has_checkmark) {
				checkx = info->checkmark_x;
				checky = info->checkmark_y;
			}
		}
	}

	object_area = area;
	if (set_check && std::none_of(elems.begin(), elems.end(), [](auto elem) -> bool {
			return dynamic_cast<Checkmark_button*>(elem) != nullptr;
		})) {
		elems.push_back(new Checkmark_button(this, checkx, checky));
	}

	// Create dynamic elements from gump_info.txt configuration.
	// Only fires for gumps that have dynamic element definitions — zero impact
	// on existing gumps.
	if (get_shapenum() >= 0 && get_shapefile() == SF_GUMPS_VGA) {
		const Gump_info* info = Gump_info::get_gump_info(get_shapenum());
		if (info) {
			for (const auto& def : info->dynamic_buttons) {
				elems.push_back(new Dynamic_button(this, def));
			}
			for (const auto& def : info->dynamic_texts) {
				elems.push_back(new Dynamic_text_widget(this, def));
			}
			for (const auto& def : info->dynamic_shapes) {
				elems.push_back(new Dynamic_shape_widget(this, def));
			}
			for (const auto& def : info->dynamic_sliders) {
				elems.push_back(new Dynamic_slider(this, def));
			}
		}
	}
}

/*
 *  Get screen rectangle for one of our objects.
 */

TileRect Gump::get_shape_rect(const Game_object* obj) const {
	const Shape_frame* s = obj->get_shape();
	if (!s) {
		return TileRect(0, 0, 0, 0);
	}
	return TileRect(
			x + object_area.x + obj->get_tx() - s->get_xleft(), y + object_area.y + obj->get_ty() - s->get_yabove(), s->get_width(),
			s->get_height());
}

/*
 *  Get screen location of object within.
 */

void Gump::get_shape_location(const Game_object* obj, int& ox, int& oy) const {
	ox = x + object_area.x + obj->get_tx();
	oy = y + object_area.y + obj->get_ty();
}

/*
 *  Find object a screen point is on.
 *
 *  Output: Object found, or null.
 */

Game_object* Gump::find_object(
		int mx, int my    // Mouse pos. on screen.
) {
	int          cnt = 0;
	Game_object* list[100];
	if (!container) {
		return nullptr;
	}
	Object_iterator next(container->get_objects());
	Game_object*    obj;
	Shape_frame*    s;

	int ox;
	int oy;

	while ((obj = next.get_next()) != nullptr) {
		const TileRect box = get_shape_rect(obj);
		if (box.has_point(mx, my)) {
			s = obj->get_shape();
			get_shape_location(obj, ox, oy);
			if (s->has_point(mx - ox, my - oy)) {
				list[cnt++] = obj;
			}
		}
	}
	// ++++++Return top item.
	return cnt ? list[cnt - 1] : nullptr;
}

/*
 *  Get the entire screen rectangle covered by this gump and its contents.
 */

TileRect Gump::get_dirty() {
	TileRect rect = get_rect();
	if (!container) {
		return rect;
	}
	Object_iterator next(container->get_objects());
	Game_object*    obj;
	while ((obj = next.get_next()) != nullptr) {
		const TileRect orect = get_shape_rect(obj);
		rect                 = rect.add(orect);
	}
	return rect;
}

/*
 *  Get object this belongs to.
 */

Game_object* Gump::get_owner() {
	return container;
}

/*
 *  Is a given screen point on the checkmark?
 *
 *  Output: ->button if so.
 */

Gump_button* Gump::on_button(
		int mx, int my    // Point in window.
) {
	for (auto* w : elems) {
		if (w && w->on_button(mx, my)) {
			return w->as_button();
		}
	}
	return nullptr;
}

/*
 *  Forward a mouse-down event to child widgets (e.g. slider thumb/track).
 *  Returns the widget that handled the event, or nullptr.
 */

Gump_widget* Gump::forward_mouse_down(int mx, int my, MouseButton button) {
	for (auto* w : elems) {
		if (w && w->mouse_down(mx, my, button)) {
			return w;
		}
	}
	return nullptr;
}

/*
 *  Add an object.  If mx, my, sx, sy are all -1, the object's position
 *  is calculated by 'paint()'.  If they're all -2, it's assumed that
 *  obj->tx, obj->ty are already correct.
 *
 *  Output: false if cannot add it.
 */

bool Gump::add(
		Game_object* obj, int mx, int my,    // Mouse location.
		int sx, int sy,                      // Screen location of obj's hotspot.
		bool dont_check,                     // Skip volume check.
		bool combine                         // True to try to combine obj.  MAY
											 //   cause obj to be deleted.
) {
	ignore_unused_variable_warning(combine);
	if (!container || (!cheat.in_hack_mover() && !dont_check && !container->has_room(obj))) {
		return false;    // Full.
	}
	// Dropping on same thing?
	Game_object* onobj = find_object(mx, my);
	// If possible, combine.

	if (onobj && onobj != obj && onobj->drop(obj)) {
		return true;
	}

	if (!container->add(obj, dont_check)) {    // DON'T combine here.
		return false;
	}

	// Not a valid spot?
	if (sx == -1 && sy == -1 && mx == -1 && my == -1) {
		// Let paint() set spot.
		obj->set_shape_pos(255, 255);
	}
	// -2's mean tx, ty are already set.
	else if (sx != -2 && sy != -2 && mx != -2 && my != -2) {
		// Put it where desired.
		sx -= x + object_area.x;    // Get point rel. to object_area.
		sy -= y + object_area.y;
		Shape_frame* shape = obj->get_shape();
		// But shift within range.
		if (sx - shape->get_xleft() < 0) {
			sx = shape->get_xleft();
		} else if (sx + shape->get_xright() > object_area.w) {
			sx = object_area.w - shape->get_xright();
		}
		if (sy - shape->get_yabove() < 0) {
			sy = shape->get_yabove();
		} else if (sy + shape->get_ybelow() > object_area.h) {
			sy = object_area.h - shape->get_ybelow();
		}
		obj->set_shape_pos(sx, sy);
	}
	return true;
}

bool Gump::smart_placement = true;
bool Gump::sort_button     = true;
bool Gump::pad_in_use      = false;

namespace {
	// A small (16x16) Exult drawn button with a picture: B black, X the
	// light colour, '.' the button showing through.
	constexpr int icon_button_size = 16;
	constexpr int icon_picture     = 9;

	class Icon_button : public Basic_button {
		const char* const* rows;

	public:
		Icon_button(Gump* par, int px, int py, const char* const* picture)
				: Basic_button(par, px, py, icon_button_size, icon_button_size), rows(picture) {}

		// Hidden, and not there to click, while the pad is in use.
		Gump_button* on_button(int mx, int my) override {
			return Gump::pad_in_use ? nullptr : Basic_button::on_button(mx, my);
		}

		void paint() override {
			if (Gump::pad_in_use) {
				return;
			}
			Basic_button::paint();
			Image_buffer8* ib8  = gwin->get_win()->get_ib8();
			TileRect       area = get_draw_area();
			local_to_screen(area.x, area.y);
			const int x0 = area.x + (area.w - icon_picture) / 2;
			const int y0 = area.y + (area.h - icon_picture) / 2;
			for (int y = 0; y < icon_picture; ++y) {
				for (int x = 0; x < icon_picture; ++x) {
					if (rows[y][x] == 'B') {
						ib8->put_pixel8(0, x0 + x, y0 + y);
					} else if (rows[y][x] == 'X') {
						ib8->put_pixel8(BevelDoubleHighlight, x0 + x, y0 + y);
					}
				}
			}
		}
	};

	// Sort: rows of things, longest first.
	const char* const sort_picture[icon_picture]
			= {"BBBBBBBBB", "BXXXXXXXB", "BBBBBBBBB", ".........", "BBBBBBB..",
			   "BXXXXXB..", "BBBBBBB..", ".........", "BBBBB...."};
	// Take all: an arrow down into a tray.
	const char* const take_picture[icon_picture]
			= {"...BBB...", "...BXB...", "...BXB...", ".BBBXBBB.", "..BXXXB..",
			   "...BXB...", "B...B...B", "BX.....XB", "BBBBBBBBB"};

	// The sort button, under the checkmark: sorts the window's container.
	class Sort_button : public Icon_button {
	public:
		Sort_button(Gump* par, int px, int py) : Icon_button(par, px, py, sort_picture) {}

		bool activate(MouseButton button) override {
			auto* gump = dynamic_cast<Gump*>(parent);
			if (button == MouseButton::Left && gump) {
				gump->sort_objects();
				return true;
			}
			return false;
		}
	};

	// Take all, beside it, on containers in the world: everything into the
	// controlled actor's pack, as Shift+Space in the window.
	class Take_all_button : public Icon_button {
	public:
		Take_all_button(Gump* par, int px, int py) : Icon_button(par, px, py, take_picture) {}

		bool activate(MouseButton button) override {
			auto* gump = dynamic_cast<Gump*>(parent);
			if (button == MouseButton::Left && gump && gump->get_container()) {
				Friend_mode_take_all(gump->get_container(), gump->get_container(), Qotc_msg(qm::take_all_click));
				return true;
			}
			return false;
		}
	};
}    // namespace

/*
 *  Is this window a container in someone's inventory (a backpack, a bag in
 *  it)?  Those don't get the take-all button.  (Since 2026-10-22 every
 *  container window sorts: a ship's hold, a chest on the magic carpet.)
 */

bool Gump::is_inventory_container() const {
	if (!container || container->as_actor()) {
		return false;
	}
	Game_object* outer = container->get_outermost();
	return outer != container && outer->as_actor();
}

/*
 *  Lay the items out in rows, grouped by kind (see Gump.h).  Rows that
 *  don't fit wrap round onto the first, overlapping.
 */

bool Gump::sort_objects() {
	if (!container || container->as_actor()) {
		return false;
	}
	auto kind = [](Game_object* obj) {
		const Shape_info& info  = obj->get_info();
		const int         shape = obj->get_shapenum();
		if (info.get_weapon_info()) {
			return 0;
		}
		if (info.get_armor_info()) {
			return 1;
		}
		if (info.get_ammo_info()) {
			return 2;
		}
		if (info.get_shape_class() == Shape_info::container) {
			return 3;
		}
		if (!GAME_BG) {
			return 10;
		}
		switch (shape) {
		case 340:    // Potion.
			return 4;
		case 377:    // Food.
		case 616:    // Bottle.
		case 772:    // Honey.
			return 5;
		case 842:    // Reagent.
			return 6;
		case 641:    // Key.
		case 627:    // Lockpick.
			return 7;
		case 644:    // Gold coins, nuggets and bars, gems.
		case 645:
		case 646:
		case 760:
			return 8;
		case 642:    // Book, scroll, cloth map.
		case 797:
		case 178:
			return 9;
		default:
			return 10;
		}
	};
	std::vector<Game_object*> items;
	Object_iterator           next(container->get_objects());
	while (Game_object* obj = next.get_next()) {
		if (obj->get_shape()) {
			items.push_back(obj);
		}
	}
	std::stable_sort(items.begin(), items.end(), [&kind](Game_object* a, Game_object* b) {
		const int ka = kind(a);
		const int kb = kind(b);
		if (ka != kb) {
			return ka < kb;
		}
		if (a->get_shapenum() != b->get_shapenum()) {
			return a->get_shapenum() < b->get_shapenum();
		}
		return a->get_framenum() < b->get_framenum();
	});
	// Each in the first free place, top to bottom and left to right, where
	// its picture touches no other (2026-11-01: rows as tall as their
	// tallest thing left gaps under short ones and wrapped early, so a few
	// pieces of food piled up while half the window was empty).  Only when
	// nothing fits does it go where it overlaps least.  Look-alikes (same
	// shape and frame) lie on top of each other, each a pixel or two
	// further, so they read as a stack.
	constexpr int         fan     = 2;    // Between the pieces of a stack.
	constexpr int         fan_max = 4;    // Pieces drawn apart; the rest share the last spot.
	constexpr int         step    = 2;    // Pixels between places tried.
	std::vector<TileRect> taken;
	auto overlap = [&taken](const TileRect& spot) {
		int area = 0;
		for (const TileRect& other : taken) {
			if (spot.intersects(other)) {
				const TileRect both = spot.intersect(other);
				area += both.w * both.h;
			}
		}
		return area;
	};
	for (size_t i = 0; i < items.size();) {
		// The run of look-alikes starting here.
		size_t end = i + 1;
		while (end < items.size() && items[end]->get_shapenum() == items[i]->get_shapenum()
			   && items[end]->get_framenum() == items[i]->get_framenum()) {
			++end;
		}
		Shape_frame* shape  = items[i]->get_shape();
		const int    pieces = std::min(static_cast<int>(end - i), fan_max) - 1;
		const int    w      = std::min(shape->get_width() + fan * pieces, static_cast<int>(object_area.w));
		const int    h      = std::min(shape->get_height() + fan * pieces, static_cast<int>(object_area.h));
		int          best_x = 0;
		int          best_y = 0;
		int          least  = -1;
		for (int py = 0; least != 0 && py + h <= object_area.h; py += step) {
			for (int px = 0; least != 0 && px + w <= object_area.w; px += step) {
				const int covered = overlap(TileRect(px, py, w, h));
				if (least < 0 || covered < least) {
					least  = covered;
					best_x = px;
					best_y = py;
				}
			}
		}
		taken.emplace_back(best_x, best_y, w, h);
		for (size_t j = i; j < end; ++j) {
			const int k = std::min(static_cast<int>(j - i), fan_max - 1);
			items[j]->set_shape_pos(best_x + fan * k + shape->get_xleft(), best_y + fan * k + shape->get_yabove());
		}
		i = end;
	}
	gwin->set_all_dirty();
	Friend_mode_note_sort(container);    // The other players' windows too.
	return true;
}

/*
 *  Remove object.
 */

void Gump::remove(Game_object* obj) {
	container->remove(obj);

	// Paint Objects
	TileRect box = object_area;    // Paint objects inside.
	box.shift(x, y);               // Set box to screen location.

	gwin->set_all_dirty();
	gwin->paint_dirty();
}

/*
 *  Paint all elems.
 */

void Gump::paint_elems() {
	for (auto* elem : elems) {
		if (elem) {
			elem->paint();
		}
	}
}

void check_elem_positions(Object_list& objects) {
	int             prevx = -1;
	int             prevy = -1;
	int             count = 0;
	Game_object*    obj;
	Object_iterator next(objects);
	// See if all have the same position, indicating from a new game.
	while ((obj = next.get_next()) != nullptr) {
		const int tx = obj->get_tx();
		const int ty = obj->get_ty();
		count++;
		if (prevx == -1) {
			prevx = tx;
			prevy = ty;
		} else if (tx != prevx || ty != prevy) {
			return;    // Different positions, already placed
		}
	}
	// Only reset to 255,255 if all objects have same position AND
	// there are multiple objects (new game detection).
	// Single objects with a set position should not be reset.
	if (count <= 1) {
		return;    // Single object or empty - don't reset
	}
	next.reset();
	while ((obj = next.get_next()) != nullptr) {
		obj->set_shape_pos(255, 255);
	}
}

/*
 *  Paint on screen.
 */

void Gump::paint() {
	// Paint the gump itself.
	if (get_shape()) {
		paint_shape(x, y);
	}
	gwin->set_painted();

	// Paint red "checkmark".
	paint_elems();

	if (!container) {
		return;    // Empty.
	}
	Object_list& objects = container->get_objects();
	if (objects.is_empty()) {
		return;    // Empty.
	}
	TileRect box = object_area;    // Paint objects inside.
	box.shift(x, y);               // Set box to screen location.
	int       cury = 0;
	int       curx = 0;
	const int endy = box.h;
	const int endx = box.w;
	int       loop = 0;               // # of times covering container.
	check_elem_positions(objects);    // Set to place if new game.
	Game_object*    obj;
	Object_iterator next(objects);
	// Does obj. appear to be placed?
	auto placed = [this](Game_object* each, Shape_frame* shape) {
		const int objx = each->get_tx() - shape->get_xleft() + 1 + object_area.x;
		const int objy = each->get_ty() - shape->get_yabove() + 1 + object_area.y;
		return object_area.has_point(objx, objy)
			   && object_area.has_point(objx + shape->get_xright() - 1, objy + shape->get_ybelow() - 1);
	};
	// Smart placement: where the placed items are, relative to object_area.
	std::vector<TileRect> taken;
	if (smart_placement) {
		while ((obj = next.get_next()) != nullptr) {
			Shape_frame* shape = obj->get_shape();
			if (shape && placed(obj, shape)) {
				taken.emplace_back(obj->get_tx() - shape->get_xleft(), obj->get_ty() - shape->get_yabove(),
						shape->get_width(), shape->get_height());
			}
		}
		next.reset();
	}
	while ((obj = next.get_next()) != nullptr) {
		Shape_frame* shape = obj->get_shape();
		if (!shape) {
			continue;
		}
		bool found = false;
		if (!placed(obj, shape) && smart_placement) {
			// The first free place, top to bottom and left to right, where
			// it touches nothing; with none, where it overlaps least
			// (2026-11-01: a crowded window fell back to the old flow below,
			// piling things up at the top left).
			const int w     = shape->get_width();
			const int h     = shape->get_height();
			int       least = -1;
			int       best_x = 0;
			int       best_y = 0;
			for (int py = 0; least != 0 && py + h <= object_area.h; py += 2) {
				for (int px = 0; least != 0 && px + w <= object_area.w; px += 2) {
					const TileRect spot(px, py, w, h);
					int            covered = 0;
					for (const TileRect& other : taken) {
						if (spot.intersects(other)) {
							const TileRect both = spot.intersect(other);
							covered += both.w * both.h;
						}
					}
					if (least < 0 || covered < least) {
						least  = covered;
						best_x = px;
						best_y = py;
					}
				}
			}
			if (least >= 0) {
				found = true;
				obj->set_shape_pos(best_x + shape->get_xleft(), best_y + shape->get_yabove());
				taken.emplace_back(best_x, best_y, w, h);
			}
		}
		if (!found && !placed(obj, shape)) {
			// No (and no free place): the old flow from the top left.
			int px = curx + shape->get_width();
			int py = cury + shape->get_height();
			if (px > endx) {
				px = endx;
			}
			if (py > endy) {
				py = endy;
			}
			obj->set_shape_pos(px - shape->get_xright(), py - shape->get_ybelow());
			// Mostly avoid overlap.
			curx += shape->get_width() - 1;
			if (curx >= endx) {
				cury += 8;
				curx = 0;
				if (cury >= endy) {
					cury = 2 * (++loop);
				}
			}
		}
		obj->paint_shape(box.x + obj->get_tx(), box.y + obj->get_ty());
	}
	// Outline selections in this gump.
	const Game_object_shared_vector& sel = cheat.get_selected();
	for (const auto& it : sel) {
		Game_object* obj = it.get();
		if (container == obj->get_owner()) {
			int x;
			int y;
			get_shape_location(obj, x, y);
			obj->ShapeID::paint_outline(x, y, HIT_PIXEL);
		}
	}
}

/*
 *  Close and delete.
 */

void Gump::close() {
	gumpman->close_gump(this);
}

/*
 *  Does the gump have this spot?  Check the background shape first,
 *  then fall back to checking child widgets (buttons, sliders, etc.)
 *  which may extend beyond the background art.
 */
bool Gump::has_point(int sx, int sy) const {
	Shape_frame* s = get_shape();
	if (s && s->has_point(sx - x, sy - y)) {
		return true;
	}
	// Check if any child widget covers this point.
	for (const auto* w : elems) {
		if (w && w->on_widget(sx, sy)) {
			return true;
		}
	}
	return false;
}

/*
 *  Get screen area used by a gump.
 */

TileRect Gump::get_rect() const {
	Shape_frame* s = get_shape();

	if (!s) {
		return TileRect(0, 0, 0, 0);
	}

	return TileRect(x - s->get_xleft(), y - s->get_yabove(), s->get_width(), s->get_height());
}

bool Gump::isOffscreen(bool partially) const {
	auto rect = get_rect();

	auto iwin = gwin->get_win();

	// convert to full image window coords from game window coords
	rect.shift(-iwin->get_start_x(), -iwin->get_start_y());

	if (partially) {
		return rect.x < 0 || rect.y < 0 || (rect.x + rect.w) > iwin->get_full_width()
			   || (rect.y + rect.h) > iwin->get_full_height();
	} else {
		return rect.x >= iwin->get_full_width() || rect.y >= iwin->get_full_height() || (rect.x + rect.w) <= 0
			   || (rect.y + rect.h) <= 0;
	}
}

/*
 *  Container_gump Initialize
 */

void Container_gump::initialize(int shnum) {
	if (shnum == game->get_shape("gumps/box")) {
		set_object_area(TileRect(46, 28, 74, 32), 24, 44);
	} else if (shnum == game->get_shape("gumps/crate")) {
		set_object_area(TileRect(50, 20, 80, 24), 24, 52);
	} else if (shnum == game->get_shape("gumps/barrel")) {
		set_object_area(TileRect(32, 32, 40, 40), 28, 112);
	} else if (shnum == game->get_shape("gumps/bag")) {
		set_object_area(TileRect(48, 20, 66, 44), 24, 54);
	} else if (shnum == game->get_shape("gumps/backpack")) {
		set_object_area(TileRect(36, 36, 85, 40), 24, 50);
	} else if (shnum == game->get_shape("gumps/basket")) {
		set_object_area(TileRect(42, 32, 70, 26), 24, 44);
	} else if (shnum == game->get_shape("gumps/chest")) {
		set_object_area(TileRect(40, 18, 60, 37), 24, 34);
	} else if (shnum == game->get_shape("gumps/shipshold")) {
		set_object_area(TileRect(38, 10, 82, 80), 24, 80);
	} else if (shnum == game->get_shape("gumps/drawer")) {
		set_object_area(TileRect(36, 12, 70, 26), 24, 34);
	} else if (shnum == game->get_shape("gumps/tree")) {
		set_object_area(TileRect(62, 22, 36, 44), 25, 88);
	} else if (shnum == game->get_shape("gumps/body")) {
		set_object_area(TileRect(36, 46, 84, 40), 24, 58);
	} else {
		set_object_area(TileRect(52, 22, 60, 40), 24, 52);
	}
	// The sort button, a little below the checkmark (every container), and
	// take all beside it (containers in the world, not in anyone's
	// inventory).
	const bool sorts = sort_button && container && !container->as_actor();
	const bool takes = container && !container->as_actor() && !container->get_outermost()->as_actor();
	if (sorts || takes) {
		for (Gump_widget* elem : elems) {
			if (dynamic_cast<Checkmark_button*>(elem)) {
				// A shape is drawn around its hot spot; the button from its
				// top left.
				Shape_frame* check = elem->get_shape();
				const int    left  = elem->get_x() - (check ? check->get_xleft() : 0);
				const int    below = elem->get_y() + (check ? check->get_ybelow() : 8);
				int          x     = left - 4;
				int          y     = below + 7;
				// The window is drawn only within its picture: where the
				// buttons would hang below it (the barrel, 2026-12-07: cut
				// to a sliver), they go beside the checkmark instead.
				Shape_frame* own = get_shape();
				if (own && y + icon_button_size > own->get_ybelow()) {
					const int top    = elem->get_y() - (check ? check->get_yabove() : 8);
					const int height = check ? check->get_height() : 16;
					x                = elem->get_x() + (check ? check->get_xright() : 8) + 6;
					y                = top + (height - icon_button_size) / 2;
				}
				if (sorts) {
					add_elem(new Sort_button(this, x, y));
					x += icon_button_size + 2;
				}
				if (takes) {
					add_elem(new Take_all_button(this, x, y));
				}
				break;
			}
		}
	}
}
