/*
 *  gamewin.h - X-windows Ultima7 map browser.
 *
 *  Copyright (C) 1998-1999  Jeffrey S. Freedman
 *  Copyright (C) 2000-2022  The Exult Team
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

#ifndef GAMEWIN_H
#define GAMEWIN_H

#include "flags.h"
#include "iwin8.h"
#include "rect.h"
#include "shapeid.h"
#include "shapeinf.h"
#include "tiles.h"
#include "vgafile.h"

#include <array>
#include <memory>
#include <string>    // STL string
#include <vector>

#ifndef ATTR_PRINTF
#	ifdef __GNUC__
#		define ATTR_PRINTF(x, y) __attribute__((format(printf, (x), (y))))
#	else
#		define ATTR_PRINTF(x, y)
#	endif
#endif

class Actor;
// Smooth walking diagnostics: QOTC_GLIDE_LOG=<file> appends a line per
// frame and per step (time, offsets, where the camera actor is drawn).
bool Glide_log_on();
extern const char* Friend_walk_source;    // Test build: keys, pad, mouse.
void Glide_log(const char* fmt, ...)
#ifdef __GNUC__
		__attribute__((format(printf, 1, 2)))
#endif
		;
class Barge_object;
class Container_game_object;
class Map_chunk;
class Chunk_terrain;
class Egg_object;
class Font;
class Game_object;
class Game_clock;
class Time_sensitive;
class Gump;
class Gump_button;
class Ireg_game_object;
class Dead_body;
class Main_actor;
class Npc_actor;
class Npc_face_info;
class Npc_proximity_handler;
class Palette;
class Time_queue;
class Usecode_machine;
class Deleted_objects;
class Gump_manager;
struct SaveGame_Details;
struct SaveGame_Party;
class Map_patch_collection;
class Dragging_info;
class Game_map;
class Shape_manager;
class Party_manager;
class ShapeID;
class Shape_info;
class Game_render;
class Effects_manager;
class unzFile;
using Actor_shared = std::shared_ptr<Actor>;

struct Position2d {
	int x;
	int y;
};

using Game_object_map_xy = std::map<Game_object*, Position2d>;

/*
 *  The main game window:
 */
class Game_window {
	static Game_window* game_window;    // There's just one.
	// Game component classes:
	Dragging_info*         dragging;     // Dragging info:
	Effects_manager*       effects;      // Manages special effects.
	Game_clock*            clock;        // Keeps track of time.
	std::vector<Game_map*> maps;         // Hold all terrain.
	Game_map*              map;          // The current map.
	Game_render*           render;       // Helps with rendering.
	Gump_manager*          gump_man;     // Open containers on screen.
	Party_manager*         party_man;    // Keeps party list.
	Image_window8*         win;          // Window to display into.
	Npc_proximity_handler* npc_prox;     // Handles nearby NPC's.
	Palette*               pal;
	Shape_manager*         shape_man;    // Manages shape file.
	Time_queue*            tqueue;       // Time-based queue.
	Time_sensitive*        background_noise;
	Usecode_machine*       usecode;    // Drives game plot.
	// Game state flags:
	bool combat;                // true if in combat.
	bool focus;                 // Do we have focus?
	bool ice_dungeon;           // true if inside ice dungeon
	bool painted;               // true if we updated image buffer.
	bool ambient_light;         // Permanent version of special_light.
	bool infravision_active;    // Infravision flag.
	// Game state values:
	int           skip_above_actor;      // Level above actor to skip rendering.
	unsigned int  in_dungeon;            // true if inside a dungeon.
	int           num_npcs1;             // Number of type1 NPC's.
	int           std_delay;             // Standard delay between frames.
	long          time_stopped;          // For 'stop time' spell.
	unsigned long special_light;         // Game minute when light spell ends.
	int           theft_warnings;        // # times warned in current chunk.
	short         theft_cx, theft_cy;    // Chunk where warnings occurred.
	// Gameplay objects:
	Barge_object* moving_barge;    // ->cart/ship that's moving, or 0.
	// Track barge landing to keep party and barge moving in sync.
	Barge_object* landing_barge = nullptr;
	// Don't recenter barge during lift off and landing.
	bool                      suppress_barge_recenter = false;
	Main_actor*               main_actor;      // Main sprite to move around.
	Actor*                    controlled_actor; // Actor receiving local player input.
	int                       controlled_actor_previous_schedule;
	bool                      network_friend_control;
	bool                      network_dialogue_paused;
	bool                      network_spectating = false;
	bool                      friend_leash_blocked = false;
	bool                      network_host_paused  = false;
	std::weak_ptr<Game_object> action_target;    // Picked with Q (WASD movement), under a red arrow.
public:
	// Friend Mode host: a companion a guest controls, and its schedule from
	// before (restored when released).
	struct Remote_friend {
		Actor* actor;
		int    previous_schedule;
	};

private:
	std::vector<Remote_friend> remote_friends;
	// Friend Mode host: chunks the Avatar left while a guest was near, so
	// their monster bodies stayed and their eggs weren't reset (map, cx, cy).
	struct Skipped_chunk {
		int map;
		int cx;
		int cy;
	};
	std::vector<Skipped_chunk> skipped_chunks;
	// Delete a chunk's temporary objects and reset its eggs.
	void cull_chunk(Game_map* map, int cx, int cy);
	// Is a chunk within reach of the Avatar (at a chunk) or a guest?
	bool chunk_kept(Game_map* map, int cx, int cy, const Map_chunk* avatar_chunk) const;
	Actor*                    camera_actor;    // What to center view around.
	std::vector<Actor_shared> npcs;            // Array of NPC's + the Avatar.
	std::vector<Dead_body*>   bodies;          // Corresponding Dead_body's.
	// Rendering info:
	int      scrolltx, scrollty;    // Top-left tile of screen.
	TileRect scroll_bounds;         // Walking outside this scrolls.
	TileRect dirty;                 // Dirty rectangle.
	// Savegames:
	std::array<std::string, 10> save_names;    // Names of saved games.
	// Options:
	bool mouse3rd;    // use third (middle) mouse button
	bool fastmouse;
	bool double_click_closes_gumps;
	int  text_bg;                 // draw a dark background behind text
	int  step_tile_delta;         // multiplier for the delta in start_actor_alt
	int  allow_right_pathfind;    // If moving with right click is allowed
	bool scroll_with_mouse;       // scroll game view with mousewheel
	bool alternate_drop;          // don't split stacks, can be inverted with a CTRL
								  // key modifier
	bool         allow_autonotes;
	bool         allow_enhancements;
	bool         in_exult_menu;      // used for menu options
	uint8        use_shortcutbar;    // 0 = no, 1 = trans, 2 = yes
	Pixel_colors outline_color;
	bool         sb_hide_missing;
	bool         extended_intro;    // option to use SI's extended intro

	// Touch Options
	bool item_menu;
	int  dpad_location;
	bool touch_pathfind;

	// Private methods:
	void set_scrolls(Tile_coord cent);
	void clear_world(bool restoremapedit);    // Clear out world's contents.
	void read_save_names();                   // Read in saved-game names.
	long check_time_stopped();

	// Red plasma animation during game load
	uint32                             load_palette_timer;
	std::unique_ptr<class Scene_layer> load_screen_layer;
	int                                plasma_start_color, plasma_cycle_range;

public:
	friend class Game_render;
	/*
	 *  Public flags and gameplay options:
	 */
	int skip_lift;    // Skip objects with lift >= this.  0
	//   means 'terrain-editing' mode.
	bool   paint_eggs;
	int    paint_egg_areas;      // Show egg activation areas (-1=all, 0=off, >0=Egg_types filter).
	bool   armageddon;           // Spell was cast.
	bool   walk_in_formation;    // Use Party_manager for walking.
	int    debug;
	uint32 blits;    // For frame-counting.
	/*
	 *  Class maintenance:
	 */
	Game_window(
			int width, int height, bool fullscreen, int gwidth, int gheight, int scale = 1, int scaler = 0,
			Image_window::FillMode fillmode = Image_window::AspectCorrectCentre, unsigned int fillsclr = 0);
	~Game_window();

	// Get the one game window.
	static Game_window* get_instance() {
		return game_window;
	}

	void abort(const char* msg, ...) ATTR_PRINTF(2, 3);    // Fatal error.
	/*
	 *  Display:
	 */
	void clear_screen(bool update = false);

	// int get_width() const
	//   { return win->get_width(); }
	// int get_height() const
	//   { return win->get_height(); }
	int get_width() const {
		return win->get_game_width();
	}

	int get_height() const {
		return win->get_game_height();
	}

	int get_game_width() const {
		return win->get_game_width();
	}

	int get_game_height() const {
		return win->get_game_height();
	}

	inline int get_scrolltx() const {    // Get window offsets in tiles.
		return scrolltx;
	}

	inline int get_scrollty() const {
		return scrollty;
	}

	inline TileRect get_game_rect() const    // Get window's rectangle.
	{
		return TileRect(0, 0, win->get_game_width(), win->get_game_height());
	}

	inline TileRect get_full_rect() const {    // Get window's rectangle.
		return TileRect(win->get_start_x(), win->get_start_y(), win->get_full_width(), win->get_full_height());
	}

	TileRect get_win_tile_rect() const {    // Get it in tiles, rounding up.
		return TileRect(
				get_scrolltx(), get_scrollty(), (win->get_game_width() + c_tilesize - 1) / c_tilesize,
				(win->get_game_height() + c_tilesize - 1) / c_tilesize);
	}

	// Clip rectangle to window's.
	TileRect clip_to_game(const TileRect& r) const {
		const TileRect wr = get_game_rect();
		return r.intersect(wr);
	}

	TileRect clip_to_win(const TileRect& r) const {
		const TileRect wr = get_full_rect();
		return r.intersect(wr);
	}

	// Resize event occurred.
	void resized(
			unsigned int neww, unsigned int newh, bool newfs, unsigned int newgw, unsigned int newgh, unsigned int newsc,
			unsigned int newsclr, Image_window::FillMode newfill, unsigned int newfillsclr);

	void get_focus();    // Get/lose focus.
	void lose_focus();

	inline bool have_focus() const {
		return focus;
	}

	/*
	 *  Game options:
	 */
	bool get_mouse3rd() const {
		return mouse3rd;
	}

	void set_mouse3rd(bool m) {
		mouse3rd = m;
	}

	bool get_fastmouse(bool ignorefs = false) const {
		return (ignorefs || get_win()->is_fullscreen()) ? fastmouse : false;
	}

	void set_fastmouse(bool f) {
		fastmouse = f;
	}

	bool get_double_click_closes_gumps() const {
		return double_click_closes_gumps;
	}

	void set_double_click_closes_gumps(bool d) {
		double_click_closes_gumps = d;
	}

	int get_text_bg() const {
		return text_bg;
	}

	void set_text_bg(int t) {
		text_bg = t;
	}

	bool can_scroll_with_mouse() const {    // scroll game view with mousewheel
		return scroll_with_mouse;
	}

	void set_mouse_with_scroll(bool ms) {
		scroll_with_mouse = ms;
	}

	bool get_alternate_drop() const {
		return alternate_drop;
	}

	void set_alternate_drop(bool s) {
		alternate_drop = s;
	}

	bool get_allow_autonotes() const {
		return allow_autonotes;
	}

	void set_allow_autonotes(bool s) {
		allow_autonotes = s;
	}

	bool get_allow_enhancements() const {
		return allow_enhancements;
	}

	void set_allow_enhancements(bool s) {
		allow_enhancements = s;
		Shape_info::set_allow_enhancements(allow_enhancements);
	}

	bool is_in_exult_menu() const {    // used for menu options
		return in_exult_menu;
	}

	void set_in_exult_menu(bool im) {
		in_exult_menu = im;
	}

	bool using_shortcutbar() const {
		return use_shortcutbar > 0;
	}

	void set_shortcutbar(uint8 s);

	uint8 get_shortcutbar_type() const {
		return use_shortcutbar;
	}

	Pixel_colors get_outline_color() const {
		return outline_color;
	}

	void set_outline_color(Pixel_colors s) {
		outline_color = s;
	}

	bool sb_hide_missing_items() const {
		return sb_hide_missing;
	}

	void set_sb_hide_missing_items(bool s) {
		sb_hide_missing = s;
	}

	bool get_extended_intro() const {
		return extended_intro;
	}

	void set_extended_intro(bool i) {
		extended_intro = i;
	}

	/*
	 * Touch options:
	 */
	bool get_item_menu() const {
		return item_menu;
	}

	void set_item_menu(bool s) {
		item_menu = s;
	}

	inline void set_dpad_location(int a) {
		dpad_location = a;
	}

	inline int get_dpad_location() const {
		return dpad_location;
	}

	bool get_touch_pathfind() const {
		return touch_pathfind;
	}

	void set_touch_pathfind(bool s) {
		touch_pathfind = s;
	}

	/*
	 *  Game components:
	 */
	inline Game_map* get_map() const {
		return map;
	}

	inline const std::vector<Game_map*>& get_maps() const {
		return maps;
	}

	inline Usecode_machine* get_usecode() const {
		return usecode;
	}

	inline Image_window8* get_win() const {
		return win;
	}

	int create_layer(std::string&& name, int w, int h, unsigned char transparent = 255, int fixed_scale = 0, int z = 0) {
		return win->create_layer(std::move(name), w, h, transparent, fixed_scale, z);
	}

	void destroy_layer(int handle) {
		win->destroy_layer(handle);
	}

	Image_buffer8* get_layer_ibuf(int handle) {
		return static_cast<Image_buffer8*>(win->get_layer_ibuf(handle));
	}

	void layer_set_dirty(int handle) {
		win->layer_set_dirty(handle);
	}

	void layer_set_visible(int handle, bool visible) {
		win->layer_set_visible(handle, visible);
	}

	void layer_set_opaque(int handle, bool opaque) {
		win->layer_set_opaque(handle, opaque);
	}

	bool layer_is_visible(int handle) {
		return win->layer_is_visible(handle);
	}

	void layer_set_z(int handle, int z) {
		win->layer_set_z(handle, z);
	}

	void layer_set_dest(int handle, int x, int y, int w, int h, bool add = false) {
		win->layer_set_dest(handle, x, y, w, h, add);
	}

	void layer_clear_dest(int handle) {
		win->layer_clear_dest(handle);
	}

	void layer_set_ui_kind(int handle, Image_window::UiLayerKind kind) {
		win->layer_set_ui_kind(handle, kind);
	}

	void layer_set_index_argb(int handle, const uint32* argb256) {
		win->layer_set_index_argb(handle, argb256);
	}

	void layer_set_alpha(int handle, unsigned char a) {
		win->layer_set_alpha(handle, a);
	}

	// Overlay-layer ("UI") scaling config (see Image_window::set_ui_config).
	void set_ui_config(int width, int height, int scaler, Image_window::FillMode fmode, int fill_scaler) {
		win->set_ui_config(width, height, scaler, fmode, fill_scaler);
	}

	void set_ui_layer_config(
			Image_window::UiLayerKind kind, int width, int height, int scaler, Image_window::FillMode fmode, int fill_scaler,
			bool protect = false) {
		win->set_ui_layer_config(kind, width, height, scaler, fmode, fill_scaler, protect);
	}

	void set_ui_layer_palette(Image_window::UiLayerKind kind, int mode) {
		win->set_ui_layer_palette(kind, mode);
	}

	int get_ui_layer_palette_mode(Image_window::UiLayerKind kind) const {
		return win->get_ui_layer_palette_mode(kind);
	}

	void set_ui_layer_kind_mask(uint32 mask) {
		win->set_ui_layer_kind_mask(mask);
	}

	uint32 get_ui_layer_kind_mask() const {
		return win->get_ui_layer_kind_mask();
	}

	void set_ui_layer_kind_enabled(Image_window::UiLayerKind kind, bool enabled) {
		win->set_ui_layer_kind_enabled(kind, enabled);
	}

	bool is_ui_layer_kind_enabled(Image_window::UiLayerKind kind) const {
		return win->is_ui_layer_kind_enabled(kind);
	}

	class Scoped_ui_layer_mask {
		Game_window* gw         = nullptr;
		uint32       saved_mask = 0;

	public:
		Scoped_ui_layer_mask(Game_window* gwin, uint32 mask) : gw(gwin) {
			if (gw) {
				saved_mask = gw->get_ui_layer_kind_mask();
				gw->set_ui_layer_kind_mask(mask);
			}
		}

		~Scoped_ui_layer_mask() {
			if (gw) {
				gw->set_ui_layer_kind_mask(saved_mask);
			}
		}

		Scoped_ui_layer_mask(const Scoped_ui_layer_mask&)            = delete;
		Scoped_ui_layer_mask& operator=(const Scoped_ui_layer_mask&) = delete;
	};

	int get_ui_width() const {
		return win->get_ui_width();
	}

	int get_ui_height() const {
		return win->get_ui_height();
	}

	float get_ui_scale_factor() const {
		return win->get_ui_scale_factor();
	}

	bool screen_to_layer(int handle, int sx, int sy, int& lx, int& ly) {
		return win->screen_to_layer(handle, sx, sy, lx, ly);
	}

	// Redirect all shape/text drawing to buf (e.g. a layer's buffer).
	// Returns the previous render target; restore it with pop_render_target.
	Image_buffer8* push_render_target(Image_buffer8* buf);
	void           pop_render_target(Image_buffer8* prev);

	inline Time_queue* get_tqueue() const {
		return tqueue;
	}

	inline Palette* get_pal() const {
		return pal;
	}

	inline Effects_manager* get_effects() const {
		return effects;
	}

	inline Gump_manager* get_gump_man() const {
		return gump_man;
	}

	inline Party_manager* get_party_man() const {
		return party_man;
	}

	inline Npc_proximity_handler* get_npc_prox() const {
		return npc_prox;
	}

	Game_clock* get_clock() const {
		return clock;
	}

	bool      is_background_track(int num) const;    // ripped out of Background_noise
	Game_map* get_map(int num);                      // Read in additional map.
	void      set_map(int num);                      // Make map #num the current map.
	/*
	 *  ExultStudio support:
	 */
	Map_patch_collection& get_map_patches();
	// Locate shape (for EStudio).
	bool locate_shape(int shapenum, bool upwards, int frnum, int qual);
	void send_location();    // Send our location to EStudio.

	/*
	 *  Gameplay data:
	 */
	inline Barge_object* get_moving_barge() const {
		return moving_barge;
	}

	void set_moving_barge(Barge_object* b);
	// Change lift of a barge without recentering the view.
	void barge_lift_move(Game_object* obj, const Tile_coord& t);
	bool is_moving() const;    // Is Avatar (or barge) moving?

	inline Main_actor* get_main_actor() const {
		return main_actor;
	}
	Actor* get_controlled_actor() const {
		return controlled_actor;
	}
	// Whom the party follows: the Avatar, or the companion the host or a
	// single player leads (Friend Mode, Shift+Tab; the Avatar follows it
	// too).  See docs/friend-mode/leading-companions.md.
	Actor* get_party_leader() const;
	// As Main_actor::get_followers, toward the party's leader.
	void get_leader_followers();
	// The person or creature picked with Q (WASD movement), or null.
	Actor* get_action_target() const;
	void   set_action_target(Actor* target);
	const std::vector<Remote_friend>& get_remote_friends() const {
		return remote_friends;
	}
	// Friend Mode host: clean up the chunks left alone because a guest was
	// near, now that no one is.
	void cull_skipped_chunks();
	// Friend Mode host: is this a companion some guest controls?
	bool is_remote_friend(const Game_object* obj) const;
	// The schedule a guest's companion has as a plain party member: the
	// fight in combat mode, else what it had, but never waiting.
	int friend_party_schedule(const Remote_friend& each) const;
	// Friend Mode host: within a screenful of a guest's companion, where
	// creatures and NPCs stay awake as they do near the Avatar.
	bool near_remote_friend(const Game_object* obj) const;
	bool has_network_friend_control() const {
		return network_friend_control;
	}
	bool release_friend_mode_control();
	void enforce_friend_mode_control_safety();
	bool toggle_friend_mode_control();
	bool take_friend_mode_control(int npc_num, bool network_guest = false);
	// Friend Mode leash: guest companions stay near the Avatar, which keeps
	// them inside the area the host simulates.  Warning at one screen,
	// boundary at about a screen and a half.
	static constexpr int friend_leash_warn_tiles = c_screen_tile_size;
	static constexpr int friend_leash_max_tiles  = c_screen_tile_size * 8 / 5;
	// Distance from the Avatar used by the leash (horizontal only).
	int friend_leash_distance(const Tile_coord& t) const;
	// May a leashed actor move from 'from' to 'to'?  Moves back toward the
	// Avatar are always allowed.
	bool friend_leash_allows(const Tile_coord& from, const Tile_coord& to) const;
	void note_friend_leash_blocked() {
		friend_leash_blocked = true;
	}
	bool take_friend_leash_blocked() {
		const bool blocked   = friend_leash_blocked;
		friend_leash_blocked = false;
		return blocked;
	}
	// A network guest without a companion: world input is blocked.
	bool is_network_spectating() const {
		return network_spectating;
	}
	void set_network_spectating(bool spectating);
	// Friend Mode targeting range in tiles (see exult.cc).
	static constexpr int friend_target_range = 40;
	bool network_input_blocked() const {
		return network_dialogue_paused || network_spectating || network_host_paused;
	}
	// The Friend Mode host is in a menu or dialog, so the world is paused.
	void set_network_host_paused(bool paused);
	bool is_network_host_paused() const {
		return network_host_paused;
	}
	bool is_network_dialogue_paused() const {
		return network_dialogue_paused;
	}
	void set_network_dialogue_paused(bool paused);
	// Friend Mode host: a guest takes a companion (others keep theirs).
	bool reserve_friend_mode_actor(int npc_num);
	void release_remote_friend_mode_actor(int npc_num);

	bool is_main_actor_inside() const {
		return skip_above_actor < 31;
	}

	// Returns if skip_above_actor changed!
	bool set_above_main_actor(int lift) {
		if (skip_above_actor == lift) {
			return false;
		}
		skip_above_actor = lift;
		return true;
	}

	int get_render_skip_lift() const {    // Skip rendering here.
		return skip_above_actor < skip_lift ? skip_above_actor : skip_lift;
	}

	bool main_actor_dont_move() const;
	bool main_actor_can_act() const;
	bool main_actor_can_act_charmed() const;
	// Friend Mode: the character being played (the Avatar, a companion the
	// host leads, a guest's) can act, for what the player's input may do.
	// With the Avatar knocked out, a companion played still acts
	// (2026-10-26, docs/friend-mode/feedback-2026-10-25.md).
	bool player_can_act() const;
	bool player_can_act_charmed() const;

	inline bool set_in_dungeon(unsigned int lift) {
		if (in_dungeon == lift) {
			return false;
		}
		in_dungeon = lift;
		return true;
	}

	inline void set_ice_dungeon(bool ice) {
		ice_dungeon = ice;
	}

	inline unsigned int is_in_dungeon() const {
		return in_dungeon;
	}

	bool in_infravision() const;

	void toggle_infravision(bool state) {
		infravision_active = state;
	}

	inline bool is_special_light() const {    // Light spell in effect?
		return ambient_light || special_light != 0;
	}

	// Light spell.
	void add_special_light(int units);

	void toggle_ambient_light(bool state) {
		ambient_light = state;
	}

	// Friend Mode: a guest takes the host's light spell (its end, as a game
	// minute, and the permanent kind); true if it changed.
	bool set_network_light(unsigned long ends, bool ambient) {
		const bool changed = special_light != ends || ambient_light != ambient;
		special_light      = ends;
		ambient_light      = ambient;
		return changed;
	}

	unsigned long get_special_light() const {
		return special_light;
	}

	bool get_ambient_light() const {
		return ambient_light;
	}

	// Handle 'stop time' spell.
	void set_time_stopped(long delay);

	long is_time_stopped() {
		return !time_stopped ? 0 : check_time_stopped();
	}

	int get_std_delay() const {    // Get/set animation frame delay.
		return std_delay;
	}

	void set_std_delay(int msecs) {
		std_delay = msecs;
	}

	Actor* get_npc(long npc_num) const;
	void   locate_npc(int npc_num);

	void set_body(int npc_num, Dead_body* body) {
		if (npc_num >= static_cast<int>(bodies.size())) {
			bodies.resize(npc_num + 1);
		}
		bodies[npc_num] = body;
	}

	Dead_body* get_body(int npc_num) const {
		return bodies[npc_num];
	}

	int get_num_npcs() const {
		return npcs.size();
	}

	int  get_unused_npc();                // Find first unused NPC #.
	void add_npc(Actor* npc, int num);    // Add new one.

	inline bool in_combat() const {    // In combat mode?
		return combat;
	}

	void toggle_combat();

	inline bool get_frame_skipping() const {    // This needs doing
		return true;
	}

	// Get ->party members.
	int get_party(Actor** list, int avatar_too = 0);
	// Add npc to 'nearby' list.
	void add_nearby_npc(Npc_actor* npc);
	void remove_nearby_npc(Npc_actor* npc);
	// Get all nearby NPC's.
	void get_nearby_npcs(std::vector<Actor*>& list) const;
	// Update NPCs' schedules.
	void schedule_npcs(int hour, bool repaint = true);
	void mend_npcs();    // Restore HP's each hour.
	// Find witness to Avatar's 'crime'.
	// 'thief' defaults to the Avatar; Friend Mode passes a guest's companion.
	Actor*     find_witness(Actor*& closest_npc, int align, Actor* thief = nullptr);
	void       theft(Actor* thief = nullptr);    // Handle thievery.
	static int get_guard_shape();
	void       call_guards(Actor* witness = nullptr, bool theft = false);
	void       stop_arresting();
	void       attack_avatar(int create_guards = 0, int align = 0);
	bool       is_hostile_nearby() const;    // detects if hostiles are nearby for movement speed
	bool       failed_copy_protection();
	void       got_bad_feeling(int odds);

	/*
	 *  Rendering:
	 */
	inline void set_painted() {    // Force blit.
		painted = true;
	}

	inline bool was_painted() const {
		return painted;
	}

	bool show(bool force = false) {    // Returns true if blit occurred.
		if (painted || force) {
			win->show();
			++blits;
			painted = false;
			return true;
		}
		return false;
	}

	void clear_dirty() {    // Clear dirty rectangle.
		dirty.w = 0;
	}

	bool is_dirty() const {
		return dirty.w > 0;
	}

	// Paint scene at given tile.
	void paint_map_at_tile(int x, int y, int w, int h, int toptx, int topty, int skip_above = 31);
	// Paint area of image.
	void paint(int x, int y, int w, int h);

	void paint(TileRect& r) {
		paint(r.x, r.y, r.w, r.h);
	}

	void paint();    // Paint whole image.
	void paint_health_bars();    // Optional bars over hurt foes.
	// Paint 'dirty' rectangle.
	void paint_dirty();

	void set_all_dirty() {    // Whole window.
		dirty = TileRect(win->get_start_x(), win->get_start_y(), win->get_full_width(), win->get_full_height());
	}

	void add_dirty(const TileRect& r) {    // Add rectangle to dirty area.
		dirty = dirty.w > 0 ? dirty.add(r) : r;
	}

	// Add dirty rect. for obj. Rets. false
	//   if not on screen.
	bool add_dirty(const Game_object* obj) {
		TileRect rect = get_shape_rect(obj);
		rect.enlarge(1 + c_tilesize / 2);
		rect = clip_to_win(rect);
		if (rect.w > 0 && rect.h > 0) {
			add_dirty(rect);
			return true;
		} else {
			return false;
		}
	}

	bool rotatecolours();

	// Set view (upper-left).
	void set_scrolls(int newscrolltx, int newscrollty);
	void center_view(const Tile_coord& t);    // Center view around t.
	void set_camera_actor(Actor* a);

	Actor* get_camera_actor() {
		return camera_actor;
	}

	// Scroll if necessary.
	bool scroll_if_needed(Tile_coord t);

	bool scroll_if_needed(const Actor* a, const Tile_coord& t);

	// Show abs. location of mouse.
	void show_game_location(int x, int y);

	// Get screen area of shape at pt.
	TileRect get_shape_rect(const Shape_frame* s, int x, int y) const {
		return TileRect(x - s->get_xleft(), y - s->get_yabove(), s->get_width(), s->get_height());
	}

	// Get screen area used by object.
	TileRect get_shape_rect(const Game_object* obj) const;
	// Get screen loc. of object.
	void get_shape_location(const Game_object* obj, int& x, int& y);
	void get_shape_location(const Tile_coord& t, int& x, int& y);
	void plasma(int w, int h, int x, int y, int startc, int endc);
	/*
	 *  Save/restore/startup:
	 */
	void write(bool nopaint = false);      // Write out to 'gamedat'.
	void read();                           // Read in 'gamedat'.
	void write_gwin();                     // Write gamedat/gamewin.dat.
	void read_gwin();                      // Read gamedat/gamewin.dat.
	bool was_map_modified();               // Was any map modified?
	void write_map();                      // Write map data to <PATCH> dir.
	void read_map();                       // Reread initial game map.
	void reload_usecode();                 // Reread (patched) usecode.
	void init_actors();                    // Place actors in the world.
	void init_files(bool cycle = true);    // Load all files

	// From Gamedat
	void get_saveinfo(std::unique_ptr<Shape_file>& map, SaveGame_Details*& details, SaveGame_Party*& party);
	// From Savegame
	bool get_saveinfo(int num, char*& name, std::unique_ptr<Shape_file>& map, SaveGame_Details*& details, SaveGame_Party*& party);
	void read_saveinfo(IDataSource* in, SaveGame_Details*& details, SaveGame_Party*& party);

private:
#ifdef HAVE_ZIP_SUPPORT
	bool get_saveinfo_zip(
			const char* fname, char*& name, std::unique_ptr<Shape_file>& map, SaveGame_Details*& details, SaveGame_Party*& party);
#endif
	void restore_flex_files(IDataSource& in, const char* basepath);

public:
	void write_saveinfo(bool screenshot = true);    // Write the save info to gamedat

	// Get saved-game name.
	inline const std::string& get_save_name(size_t i) const {
		return save_names[i];
	}

	void setup_game(bool map_editing);    // Prepare for game
	void read_npcs();                     // Read in npc's.
	void write_npcs();                    // Write them back.
	void read_schedules();                // Read npc's schedules.
	void write_schedules();               // Write npc's schedules.
	void revert_schedules(Actor*);        // Reset a npc's schedule.
	// Explode a savegame into "gamedat".
	void restore_gamedat(const char* fname);
	void restore_gamedat(int num);
	// Save "gamedat".
	void save_gamedat(const char* fname, const char* savename);
	void save_gamedat(int num, const char* savename);
	bool init_gamedat(bool create);    // Initialize gamedat directory

	// Emergency save Creates a new save in the next available index
	// It preserves the existing GAMEDAT
	// and it does not paint the saving game message on screen or create the
	// miniscreenshot
	void MakeEmergencySave(const char* savename = nullptr);

#ifdef HAVE_ZIP_SUPPORT
private:
	bool save_gamedat_zip(const char* fname, const char* savename);
	bool Restore_level2(unzFile& unzipfile, const char* dirname, int dirlen);
	bool restore_gamedat_zip(const char* fname);

public:
#endif
	/*
	 *  Game control:
	 */
	void view_right();    // Move view 1 chunk to right.
	void view_left();     // Move view left by 1 chunk.
	void view_down();     // Move view down.
	void view_up();       // Move view up.
	// Start moving actor.
	void start_actor_alt(int winx, int winy, int speed);
	void start_actor(int winx, int winy, int speed = 125);
	void start_actor_along_path(int winx, int winy, int speed = 125);
	void stop_actor();    // Stop main actor.

	inline void set_step_tile_delta(int size) {
		step_tile_delta = size;
	}

	inline int get_step_tile_delta() const {
		return step_tile_delta;
	}

	inline void set_allow_right_pathfind(int a) {
		allow_right_pathfind = a;
	}

	inline int get_allow_right_pathfind() const {
		return allow_right_pathfind;
	}

	void teleport_party(const Tile_coord& t, bool skip_eggs = false, int newmap = -1, bool no_status_check = true);
	bool activate_item(int shnum, int frnum = c_any_framenum,
					   int qual = c_any_qual);    // Activate item in party.
	// Find object (x, y) is in.
	Game_object* find_object(int x, int y);
	void         find_nearby_objects(Game_object_map_xy& mobjxy, int x, int y, Gump* gump = nullptr);

	// Show names of items clicked on.
	void show_items(int x, int y, bool ctrl = false);
	// Right-click while combat paused.
	void    paused_combat_select(int x, int y);
	ShapeID get_flat(int x, int y);    // Return terrain (x, y) is in.
	// Schedule object for deletion.
	// Handle a double-click in window.
	void double_clicked(int x, int y);
	// The same for an object in the world, without the mouse (Space on a
	// target picked with Q or E).
	void double_clicked_object(Game_object* obj, bool gump = false);
	bool start_dragging(int x, int y);
	// Friend Mode targeting: a drag and drop without the mouse (drag.cc).
	bool move_object(Game_object* object, Gump* from, Container_game_object* dest, int spot = -1, int count = 0);
	// Why the last move_object refused, for a notice ("Too heavy", "Won't
	// fit"), or null.  A drag flashes the mouse; the keys and the pad don't
	// show it.
	const char* move_refused = nullptr;
	// Friend Mode targeting: as a drag let go at (x, y), or onto 'on' if given.
	bool drop_object_at(Game_object* object, Gump* from, int x, int y, int count, Game_object* on = nullptr,
			bool inside = false);
	bool drag(int x, int y);                        // During dragging.
	bool drop_dragged(int x, int y, bool moved);    // Done dragging.
	void stop_dragging();

	bool is_dragging() const {
		return dragging != nullptr;
	}

	int   drop_at_lift(Game_object* to_drop, int x, int y, int at_lift);
	Gump* get_dragging_gump();
	// Create a mini-screenshot (96x60)
	std::unique_ptr<Shape_file> create_mini_screenshot();
	/*
	 *  Chunk-caching:
	 */
	// Old Style Caching Emulation. Called if player has changed chunks
	void emulate_cache(Map_chunk* olist, Map_chunk* nlist);
	// Is a specific move by a monster or item allowed
	bool emulate_is_move_allowed(int tx, int ty);
	// Swapping a superchunk to disk emulation
	void emulate_swapout(int scx, int scy);

	void setup_load_palette();
	void cycle_load_palette();

private:
	//
	// Interpolated painting stuff, for smooth scrolling
	//

	// These are saved scroll positions
	int scrolltx_l, scrollty_l;
	int scrolltx_lp, scrollty_lp;
	// These are the pixel offset that needs to be subtracted from shape
	// positions due to smooth scrolling
	int scrolltx_lo, scrollty_lo;
	// Delta for camera actor position in pixels due to lerping of position
	int avposx_ld, avposy_ld;
	// Is lerping enabled
	int lerping_enabled;
	// Smooth walking: actors drawn gliding between tiles (see
	// Actor::get_glide_offset), and the ones gliding now, with the screen
	// area each was last drawn in.
	bool smooth_walk = true;

	struct Glider {
		std::weak_ptr<Game_object> obj;
		TileRect                   last;
	};

	std::vector<Glider> gliders;
	// The offset to draw obj at for smooth walking (0, 0 if none).
	void get_glide_offset(const Game_object* obj, int& dx, int& dy) const;
	// The view glides too, on the camera actor's steps: offset (pixels) of
	// the view from where it is scrolled to, shrinking to nothing.
	int    cam_dx = 0, cam_dy = 0;
	uint32 cam_start = 0;
	int    cam_ms    = 0;
	int    cam_last_tx = -1, cam_last_ty = -1;
	bool   cam_gliding = false;

public:
	// The camera actor never glides: it moves with the view, which smooth
	// scrolling (a separate option) glides.
	bool is_smooth_walk() const {
		return smooth_walk;
	}

	void set_smooth_walk(bool on);
	// An actor began gliding to its new tile.
	void add_glider(Actor* actor);
	// Each frame: repaint where gliding actors were and are.
	void update_gliders();
	// Each frame (smooth walking): follow the view's scrolling, and paint
	// it glided.  False if the view isn't gliding (paint as usual).
	bool paint_camera_glide();

	// Reset (well update really) saved lerp scroll positions
	void lerp_reset();

	// (Re)paint the entire screen using a lerp factor 0-0x10000
	void paint_lerped(int factor);

	inline int get_scrolltx_lo() const {
		return scrolltx_lo;
	}

	inline int get_scrollty_lo() const {
		return scrollty_lo;
	}

	int is_lerping_enabled() const {
		return lerping_enabled;
	}

	void set_lerping_enabled(int e) {
		lerping_enabled = e;
	}

	Game_render* get_render() {
		return render;
	}
};

#endif
