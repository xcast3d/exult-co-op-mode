/*
Copyright (C) 2000-2025 The Exult Team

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

#include "Notebook_gump.h"

#include "Configuration.h"
#include "Gump_button.h"
#include "Gump_manager.h"
#include "U7file.h"
#include "actors.h"
#include "cheat.h"
#include "exult.h"
#include "exult_flx.h"
#include "fnames.h"
#include "game.h"
#include "gameclk.h"
#include "gamewin.h"
#include "items.h"
#include "mouse.h"
#include "msgfile.h"
#include "touchui.h"
#include "ucmachine.h"

using std::cout;
using std::endl;
using std::ifstream;
using std::ofstream;
using std::ostream;
using std::string;
using std::vector;
#include <algorithm>
#include <cstdlib>
#include <sstream>

class Strings : public GumpStrings {
public:
	static auto Day() {
		return get_text_msg(0x658 - msg_file_start);
	}

	static auto am() {
		return get_text_msg(0x659 - msg_file_start);
	}

	static auto pm() {
		return get_text_msg(0x65A - msg_file_start);
	}
};

vector<One_note*>    Notebook_gump::notes;
bool                 Notebook_gump::initialized           = false;    // Set when read in.
bool                 Notebook_gump::initialized_auto_text = false;
Notebook_gump*       Notebook_gump::instance              = nullptr;
vector<Notebook_top> Notebook_gump::page_info;
vector<vector<Notebook_slot>> Notebook_gump::page_slots;
vector<string>       Notebook_gump::auto_text;
int                  Notebook_gump::edit_note = -1;
std::map<int, string> Notebook_gump::remote_writers;

/*
 *  Defines in 'gumps.vga':
 */
#define LEFTPAGE  (GAME_BG ? 44 : 39)    // At top-left of left page.
#define RIGHTPAGE (GAME_BG ? 45 : 40)    // At top-right of right page.

const int font  = 4;    // Small black.
const int vlead = 1;    // Extra inter-line spacing.
#if defined(SDL_PLATFORM_IOS) || defined(ANDROID)
const int pagey = 7;    // Top of text area of page.
#else
const int pagey = 10;    // Top of text area of page.
#endif
const int lpagex = 36, rpagex = 174;    // X-coord. of text area of page.

class One_note {
	int    day = 0, hour = 0, minute = 0;    // Game time when note was written.
	int    tx = 0, ty = 0;                   // Tile coord. where written.
	string text;                             // Text, 0-delimited.
	string committed;                        // Text as last finished (shared).
	int    gflag = -1;                       // >=0 if created automatically when
	//   the global flag was set.
	bool is_new = false;    // Newly created at cur. time/place.
public:
	friend class Notebook_gump;
	One_note() = default;

	void set_time(int d, int h, int m) {
		day    = d;
		hour   = h;
		minute = m;
	}

	void set_loc(int x, int y) {
		tx = x;
		ty = y;
	}

	void set_text(const string& txt) {
		text = txt;
	}

	void set_gflag(int gf) {
		gflag = gf;
	}

	void set(int d, int h, int m, int x, int y, const string& txt, int gf = -1, bool isnew = false) {
		set_time(d, h, m);
		set_loc(x, y);
		set_text(txt);
		gflag  = gf;
		is_new = isnew;
	}

	One_note(int d, int h, int m, int x, int y, const string& txt = "", int gf = -1, bool isnew = false) {
		set(d, h, m, x, y, txt, gf, isnew);
	}

	// Insert text.
	void insert(int chr, int offset) {
		text.insert(offset, 1, chr);
	}

	// Delete text.
	bool del(int offset) {
		if (offset < 0 || static_cast<size_t>(offset) >= text.length()) {
			return false;
		} else {
			text.erase(offset, 1);
			return true;
		}
	}

	void write(ostream& out);    // Write out as XML.
	void add_text_with_line_breaks(const std::string& text);
};

/*
 *  Write out as XML.
 */

void One_note::write(ostream& out) {
	out << "<note>" << endl;
	out << "<time> " << day << ':' << hour << ':' << minute << " </time>" << endl;
	out << "<place> " << tx << ':' << ty << " </place>" << endl;
	if (gflag >= 0) {
		out << "<gflag> " << gflag << " </gflag>" << endl;
	}
	out << "<text>" << endl;
	// Encode entities (prevents crashes on load with ampersands).
	out << encode_entity(text);
	out << endl << "</text>" << endl;
	out << "</note>" << endl;
}

/*
 *  Get left/right text area.
 */

inline TileRect Get_text_area(bool right, bool startnote) {
	const int ninf = 12;    // Space for note info.
	if (!startnote) {
		return right ? TileRect(rpagex, pagey, 122, 130) : TileRect(lpagex, pagey, 122, 130);
	} else {
		return right ? TileRect(rpagex, pagey + ninf, 122, 130 - ninf) : TileRect(lpagex, pagey + ninf, 122, 130 - ninf);
	}
}

/*
 *  A 'page-turner' button.
 */
class Notebook_page_button : public Gump_button {
	int leftright;    // 0=left, 1=right.
public:
	Notebook_page_button(Gump* par, int px, int py, int lr) : Gump_button(par, lr ? RIGHTPAGE : LEFTPAGE, px, py), leftright(lr) {}

	// What to do when 'clicked':
	bool activate(MouseButton button) override;

	bool push(MouseButton button) override {
		ignore_unused_variable_warning(button);
		return false;
	}

	void unpush(MouseButton button) override {
		ignore_unused_variable_warning(button);
	}
};

/*
 *  Handle click.
 */

bool Notebook_page_button::activate(MouseButton button) {
	if (button != MouseButton::Left) {
		return false;
	}
	static_cast<Notebook_gump*>(parent)->change_page(leftright ? 1 : -1);
	return true;
}

/*
 *  Read in notes the first time.
 */

void Notebook_gump::initialize() {
	initialized = true;
	read();
}

/*
 *  Clear out.
 */

void Notebook_gump::clear() {
	while (!notes.empty()) {
		One_note* note = notes.back();
		delete note;
		notes.pop_back();
	}
	page_info.clear();
	page_slots.clear();
	initialized = false;
	edit_note   = -1;
	remote_writers.clear();
}

/*
 *  Add a new note at the current time/place.
 */

void Notebook_gump::add_new(const string& text, int gflag) {
	Game_clock*      clk  = gwin->get_clock();
	const Tile_coord t    = gwin->get_main_actor()->get_tile();
	auto*            note = new One_note(clk->get_day(), clk->get_hour(), clk->get_minute(), t.tx, t.ty, text, gflag);
	note->is_new          = true;
	note->committed       = text;
	notes.push_back(note);
}

/*
 *  Create notebook gump.
 */

Notebook_gump::Notebook_gump() : Gump(nullptr, EXULT_FLX_NOTEBOOK_SHP, SF_EXULT_FLX) {
#if defined(SDL_PLATFORM_IOS) || defined(ANDROID)
	// on iOS the Notebook gump needs to be aligned with the top
	set_pos(5, -2);
#endif
	handles_kbd   = true;
	cursor.offset = 0;
	cursor.x = cursor.y = -1;
	cursor.line = cursor.nlines = 0;
	// (Obj. area doesn't matter.)
	set_object_area(TileRect(36, 10, 100, 100), 23, 28);
	if (page_info.empty()) {
		page_info.emplace_back(0, 0);
	}
	// Where to paint page marks:
	const int lpagex  = 35;
	const int rpagex  = 298;
	const int lrpagey = 12;
	leftpage          = new Notebook_page_button(this, lpagex, lrpagey, 0);
	rightpage         = new Notebook_page_button(this, rpagex, lrpagey, 1);
	add_new("");    // Add new note to end.
}

Notebook_gump* Notebook_gump::create() {
	if (!initialized) {
		initialize();
	}
	if (!instance) {
		instance = new Notebook_gump;
#ifdef FRIEND_TEST_KEYS
		if (std::getenv("QOTC_TEST_CATCHUP_NOTES") && !Friend_mode_is_guest()) {
			instance->catch_up_notes();
		}
#endif
		if (touchui != nullptr) {
			touchui->hideGameControls();
			SDL_Window* window = gwin->get_win()->get_screen_window();
			if (!SDL_TextInputActive(window)) {
				TouchUI::startTextInput(window);
			}
		}
	}
	return instance;
}

/*
 *  Cleanup.
 */
Notebook_gump::~Notebook_gump() {
	finish_edit(false);    // Closing finishes the note being written.
	if (!notes.empty()) {
		// Check for empty 'new' note.
		One_note* note = notes.back();
		if (note->is_new && !note->text.length()) {
			notes.pop_back();
			delete note;
		} else {
			note->is_new = false;
		}
	}
	delete leftpage;
	delete rightpage;
	if (this == instance) {
		instance = nullptr;
	}
	if (touchui != nullptr) {
		Gump_manager* gumpman = gwin->get_gump_man();
		if (!gumpman->gump_mode()) {
			touchui->showGameControls();
		}
		SDL_Window* window = gwin->get_win()->get_screen_window();
		if (SDL_TextInputActive(window)) {
			SDL_StopTextInput(window);
		}
	}
}

/*
 *  Paint a page and find where its text ends.
 *
 *  Output: True if finished entire note.
 *      Cursor.x is possibly set.
 */

bool Notebook_gump::paint_page(
		const TileRect& box,       // Display box rel. to gump.
		One_note*       note,      // Note to print.
		int&            offset,    // Starting offset into text.  Updated.
		int             pagenum,
		int*            used) {    // Height of the text painted (if wanted).
	const bool find_cursor = (note == notes[curnote] && cursor.x < 0);
	if (offset == 0) {    // Print note info. at start.
		char        buf[60];
		const char* ampm = Strings::am();
		int         h    = note->hour;
		if (h >= 12) {
			h -= 12;
			ampm = Strings::pm();
		}
		snprintf(buf, sizeof(buf), "%s %d, %02d:%02d%s", Strings::Day(), note->day, h ? h : 12, note->minute, ampm);
#if defined(SDL_PLATFORM_IOS) || defined(ANDROID)
		const int fontnum = 4;
		const int yoffset = 0;
#else
		const int fontnum = 2;
		const int yoffset = 4;
#endif
		// Above the text box (Friend Mode: notes share a page, so not at the
		// page's top).
		const int head_y = box.y - 12;
		sman->paint_text(fontnum, buf, x + box.x, y + head_y);
		// Friend Mode: someone else is writing this note.
		const auto found = std::find(notes.begin(), notes.end(), note);
		const auto writer = remote_writers.find(static_cast<int>(found - notes.begin()));
		if (writer != remote_writers.end()) {
			const string who = "(" + writer->second + ")";
			sman->paint_text(4, who.c_str(), x + box.x + sman->get_text_width(fontnum, buf) + 4, y + head_y);
		}
		// when cheating show location of entry (in dec - could use sextant
		// postions)
		if (cheat()) {
			snprintf(buf, sizeof(buf), "%d, %d", note->tx, note->ty);
			sman->paint_text(4, buf, x + box.x + 80, y + head_y - yoffset);
		}
		// Use bright green for automatic text.
		gwin->get_win()->fill8(
				sman->get_special_pixel(note->gflag >= 0 ? POISON_PIXEL : CHARMED_PIXEL), box.w, 1, x + box.x, y + box.y - 3);
	}
	const char* str = note->text.c_str() + offset;
	cursor.offset -= offset;
	const int endoff = sman->paint_text_box(
			font, str, x + box.x, y + box.y, box.w, box.h, vlead, false, false, -1, find_cursor ? &cursor : nullptr);
	cursor.offset += offset;
	if (endoff > 0) {    // All painted?
		// Value returned is height.
		str = note->text.c_str() + note->text.length();
	} else {    // Out of room.
		str += -endoff;
	}
	if (find_cursor && cursor.x >= 0) {
		gwin->get_win()->fill8(sman->get_special_pixel(POISON_PIXEL), 1, sman->get_text_height(font), cursor.x - 1, cursor.y - 1);
		curpage = pagenum;
	}
	offset = str - note->text.c_str();    // Return offset past end.
	if (used) {
		*used = endoff > 0 ? endoff : box.h;
	}
	// Watch for exactly filling page.
	return endoff > 0 && endoff < box.h;
}

/*
 *  Change page.
 */

void Notebook_gump::change_page(int delta) {
	if (delta == 0) {
		return;
	}

	const int topleft = curpage & ~1;
	int       new_page;

	if (delta > 0) {
		new_page = topleft + 2;
		if (new_page >= static_cast<int>(page_info.size())) {
			return;
		}
	} else {
		if (topleft == 0) {
			return;
		}
		new_page = topleft - 2;
	}

	curpage = new_page;
	curnote = page_info[curpage].notenum;
	updnx = cursor.offset = 0;
	paint();
	check_edit_focus();
}

/*
 *  Is a given screen point on one of our buttons?  If not, we try to
 *  set cursor pos. within the text.
 *
 *  Output: ->button if so.
 */

Gump_button* Notebook_gump::on_button(
		int mx, int my    // Point in window.
) {
	Gump_button* btn = Gump::on_button(mx, my);
	if (btn) {
		return btn;
	} else if (leftpage->on_button(mx, my)) {
		return leftpage;
	} else if (rightpage->on_button(mx, my)) {
		return rightpage;
	}
	// Friend Mode: the note under the click, among those on the two pages.
	const int   topleft = curpage & ~1;
	SDL_Window* window  = gwin->get_win()->get_screen_window();
	for (int page = topleft; page <= topleft + 1 && page < static_cast<int>(page_slots.size()); ++page) {
		for (const Notebook_slot& slot : page_slots[page]) {
			TileRect box = slot.box;
			box.shift(x, y);    // Window area.
			if (!box.has_point(mx, my) || slot.notenum >= static_cast<int>(notes.size())) {
				continue;
			}
			const One_note* note = notes[slot.notenum];
			int coff = sman->find_cursor(font, note->text.c_str() + slot.offset, box.x, box.y, box.w, box.h, mx, my, vlead);
			if (coff < 0) {    // Below its text: its end on this page.
				coff = slot.end - slot.offset;
			}
			curpage       = page;
			curnote       = slot.notenum;
			cursor.offset = slot.offset + coff;
			paint();
			check_edit_focus();
			updnx = cursor.x - x - ((page % 2) ? rpagex : lpagex);
			if (!SDL_TextInputActive(window)) {
				TouchUI::startTextInput(window);
			}
			return nullptr;
		}
	}
	return nullptr;
}

/*
 *  Paint notebook.
 */

void Notebook_gump::paint() {
	// The notebook is composited from its own scaled overlay layer. During the
	// normal render pass the gump manager makes that layer the active render
	// target before calling paint(). But paint() is also invoked directly from
	// input handlers (to reposition the text cursor, turn a page, edit text).
	// In that case the active render target is the main game buffer, and
	// drawing there leaves an unscaled duplicate of the notebook underneath the
	// real (scaled) gump — very visible on iOS, where the gump layer is scaled
	// up. Detect a stray paint and redirect it to a throwaway buffer: it still
	// updates pagination and cursor.x/y (in game coordinates, as the navigation
	// code expects) without touching the visible buffer, and we mark the gump
	// dirty so its layer is re-rendered for the actual on-screen update.
	Image_window8* iwin      = gwin->get_win();
	Image_buffer8* layer_buf = render_layer >= 0 ? gwin->get_layer_ibuf(render_layer) : nullptr;
	if (layer_buf != nullptr && iwin->get_render_buffer() == layer_buf) {
		paint_contents();    // Normal layer render pass.
		return;
	}
	// Reused off-screen scratch buffer (game-window sized) so cursor.x/y are
	// computed exactly as if painting to the game buffer, just discarded.
	static std::unique_ptr<Image_buffer> scratch;
	static int                           scratch_w = 0;
	static int                           scratch_h = 0;
	const int                            w         = gwin->get_width();
	const int                            h         = gwin->get_height();
	if (!scratch || scratch_w != w || scratch_h != h) {
		scratch   = iwin->create_buffer(w, h);
		scratch_w = w;
		scratch_h = h;
	}
	if (scratch) {
		Image_buffer8* prev = gwin->push_render_target(static_cast<Image_buffer8*>(scratch.get()));
		paint_contents();
		gwin->pop_render_target(prev);
		gwin->add_dirty(get_rect());    // Re-render the layer for display.
	} else {
		paint_contents();
	}
}

void Notebook_gump::paint_contents() {
	Gump::paint();
	if (curpage > 0) {    // Not the first?
		leftpage->paint();
	}
	const int topleft = curpage & ~1;
	if (static_cast<int>(page_slots.size()) < topleft + 2) {
		page_slots.resize(topleft + 2);
	}
	page_slots[topleft].clear();
	page_slots[topleft + 1].clear();
	int notenum = page_info[topleft].notenum;
	if (notenum < 0 || notenum >= static_cast<int>(notes.size())) {
		return;
	}
	int offset = page_info[topleft].offset;
	cursor.x   = -1;
	// Friend Mode (2026-11-29): a note that ends with room to spare is
	// followed by the next on the same page (one note a page made a long
	// journal of mostly empty pages).  A note starts on a page only with
	// room for its date and two lines.
	constexpr int gap      = 6;     // Between notes.
	constexpr int page_h   = 130;   // The text area's height.
	constexpr int head_h   = 12;    // A note's date line.
	const int     line_h   = sman->get_text_height(font) + vlead;
	const int     last     = static_cast<int>(notes.size()) - 1;
	for (int side = 0; side < 2; ++side) {
		const int page = topleft + side;
		if (side == 1) {
			if (page >= static_cast<int>(page_info.size())) {    // Store right-page info.
				page_info.resize(page + 1);
			}
			page_info[page].notenum = notenum;
			page_info[page].offset  = offset;
		}
		int top = 0;    // Used so far, from the page's top.
		while (true) {
			TileRect box = Get_text_area(side == 1, offset == 0);
			box.y += top;
			box.h -= top;
			One_note*  note     = notes[notenum];
			const int  start    = offset;
			int        used     = 0;
			const bool finished = paint_page(box, note, offset, page, &used);
			Notebook_slot slot;
			slot.notenum = notenum;
			slot.offset  = start;
			slot.end     = finished ? static_cast<int>(note->text.length()) : offset;
			slot.box     = box;
			page_slots[page].push_back(slot);
			if (!finished) {
				break;    // The page is full: the note goes on.
			}
			if (notenum == last) {
				// The last note: its box takes the rest of the page (a click
				// below it goes to its end).
				return;    // (No page after this one.)
			}
			++notenum;
			offset = 0;
			// Earlier notes on the page only take their own lines.
			page_slots[page].back().box.h = used + gap;
			top = box.y + used + gap - pagey;
			if (top + head_h + 2 * line_h > page_h) {
				break;    // No room to start the next one here.
			}
		}
	}
	rightpage->paint();
	const int nxt = topleft + 2;    // For next pair of pages.
	if (nxt >= static_cast<int>(page_info.size())) {
		page_info.resize(nxt + 1);
	}
	page_info[nxt].notenum = notenum;
	page_info[nxt].offset  = offset;
}

int Notebook_gump::slot_on_page(int page, int notenum) const {
	if (page < 0 || page >= static_cast<int>(page_slots.size())) {
		return -1;
	}
	const std::vector<Notebook_slot>& slots = page_slots[page];
	for (size_t i = 0; i < slots.size(); ++i) {
		if (slots[i].notenum == notenum) {
			return static_cast<int>(i);
		}
	}
	return -1;
}

int Notebook_gump::note_start() const {
	const int at = slot_on_page(curpage, curnote);
	return at >= 0 ? page_slots[curpage][at].offset : 0;
}

/*
 *  Move to end of prev. page.
 */

void Notebook_gump::prev_page() {
	if (!curpage) {
		return;
	}
	// The current note goes on from the page before (callers check that).
	const int start = note_start();
	--curpage;
	cursor.offset = start > 0 ? start - 1 : 0;
}

/*
 *  Move to next page.
 */

void Notebook_gump::next_page() {
	if (curpage + 1 >= static_cast<int>(page_info.size())) {
		return;
	}
	++curpage;
	const Notebook_top& pinfo = page_info[curpage];
	curnote                   = pinfo.notenum;
	cursor.offset             = pinfo.offset;    // Start of page.
}

/*
 *  See if on last/first line of current page.
 *  Note:   These assume paint() was done, so cursor is correct.
 */

bool Notebook_gump::on_last_page_line() {
	return cursor.line == cursor.nlines - 1;
}

bool Notebook_gump::on_first_page_line() {
	return cursor.line == 0;
}

/*
 *  Handle down/up arrows.  (Friend Mode: the cursor's line counts are those
 *  of the current note's part of the page; past its end it goes to the next
 *  note, wherever that starts.)
 */

void Notebook_gump::down_arrow() {
	const int ht = sman->get_text_height(font);
	int       at = slot_on_page(curpage, curnote);
	if (at < 0) {
		return;
	}
	if (!on_last_page_line()) {
		const Notebook_slot& slot = page_slots[curpage][at];
		TileRect             box  = slot.box;
		box.shift(x, y);    // Window coords.
		const int mx   = box.x + updnx + 1;
		const int my   = cursor.y + ht + ht / 2;
		const int coff = sman->find_cursor(
				font, notes[curnote]->text.c_str() + slot.offset, box.x, box.y, box.w, box.h, mx, my, vlead);
		if (coff >= 0) {    // Found it?
			cursor.offset = slot.offset + coff;
			paint();
			return;
		}
		// No line below in this note (2026-11-29: a note ending in a line
		// break stopped the cursor a line short of its end): on to the next.
	}
	const Notebook_slot& here = page_slots[curpage][at];
	if (here.end < static_cast<int>(notes[curnote]->text.length())) {
		// The note goes on over the page.
		if (curpage >= static_cast<int>(page_info.size()) - 1) {
			return;
		}
		next_page();
		paint();
		return;
	}
	// The next note: further down this page, or on the next.
	if (curnote + 1 >= static_cast<int>(notes.size())) {
		return;
	}
	if (slot_on_page(curpage, curnote + 1) < 0) {
		if (curpage + 1 >= static_cast<int>(page_info.size())) {
			return;
		}
		++curpage;
	}
	++curnote;
	cursor.offset = 0;
	paint();
	check_edit_focus();
}

void Notebook_gump::up_arrow() {
	const int ht = sman->get_text_height(font);
	int       at = slot_on_page(curpage, curnote);
	if (at < 0) {
		return;
	}
	if (!on_first_page_line()) {
		const Notebook_slot& slot = page_slots[curpage][at];
		TileRect             box  = slot.box;
		box.shift(x, y);    // Window coords.
		const int mx   = box.x + updnx + 1;
		const int my   = cursor.y - ht / 2;
		const int coff = sman->find_cursor(
				font, notes[curnote]->text.c_str() + slot.offset, box.x, box.y, box.w, box.h, mx, my, vlead);
		if (coff >= 0) {    // Found it?
			cursor.offset = slot.offset + coff;
			paint();
			return;
		}
	}
	if (page_slots[curpage][at].offset > 0) {
		// The note began on the page before: its end there.
		if (!curpage) {
			return;
		}
		prev_page();
		paint();
		return;
	}
	// The note before: its end, on this page or the one before.
	if (curnote == 0) {
		return;
	}
	if (slot_on_page(curpage, curnote - 1) < 0) {
		if (!curpage) {
			return;
		}
		--curpage;
	}
	--curnote;
	cursor.offset = static_cast<int>(notes[curnote]->text.length());
	paint();
	check_edit_focus();
}

/*
 *  Handle keystroke.
 */
bool Notebook_gump::handle_kbd_event(void* vev) {
	SDL_Event&  ev      = *static_cast<SDL_Event*>(vev);
	SDL_Keycode unicode = 0;    // Unicode is way different in SDL2
	SDL_Keycode chr     = 0;
	Translate_keyboard(ev, chr, unicode, true);

	if (ev.type == SDL_EVENT_KEY_UP) {
		return true;    // Ignoring key-up at present.
	}
	if (ev.type != SDL_EVENT_KEY_DOWN) {
		return false;
	}
	if (curpage >= static_cast<int>(page_info.size())) {
		return false;    // Shouldn't happen.
	}
	check_edit_focus();    // (Before taking pinfo: finishing can reflow.)
	if (curpage >= static_cast<int>(page_info.size())) {
		return false;
	}
	// Friend Mode: the note the cursor is in (several share a page).
	if (curnote < 0 || curnote >= static_cast<int>(notes.size())) {
		return false;
	}
	One_note* note  = notes[curnote];
	const int start = note_start();    // Its first character on this page.
	switch (chr) {
	case SDLK_ESCAPE: {
		// Close the gump
		if (gwin && gwin->get_gump_man()) {
			gwin->get_gump_man()->close_gump(this);
			return true;
		}
		return false;
	}
	case SDLK_HOME:
		// Jump to first entry
		jump_to_first_entry();
		break;
	case SDLK_END:
		// Jump to last entry (first page of the last note)
		jump_to_last_entry();
		break;
	case SDLK_RETURN:
		if (!begin_edit(curnote)) {
			return true;
		}
		note->insert('\n', cursor.offset);
		++cursor.offset;
		paint();    // (Not very efficient...)
		if (need_next_page()) {
			next_page();
			paint();
		}
		break;
	case SDLK_BACKSPACE:
		if (cursor.offset > 0 && !begin_edit(curnote)) {
			return true;
		}
		if (note->del(cursor.offset - 1)) {
			if (--cursor.offset < start && curpage % 2 == 0) {
				prev_page();
			}
			paint();
		}
		break;
	case SDLK_DELETE:
		if (cursor.offset < static_cast<int>(note->text.length()) && !begin_edit(curnote)) {
			return true;
		}
		if (note->del(cursor.offset)) {
			paint();
		}
		break;
	case SDLK_LEFT:
		if (cursor.offset) {
			if (--cursor.offset < start && curpage % 2 == 0) {
				prev_page();
			}
			paint();
		}
		break;
	case SDLK_RIGHT:
		if (cursor.offset < static_cast<int>(note->text.length())) {
			++cursor.offset;
			paint();
			if (need_next_page()) {
				next_page();
				paint();
			}
		}
		break;
	case SDLK_UP:
		up_arrow();
		check_edit_focus();
		return true;    // Don't set updnx.
	case SDLK_DOWN:
		down_arrow();
		check_edit_focus();
		return true;    // Don't set updnx.
	case SDLK_PAGEUP:
		change_page(-1);
		break;
	case SDLK_PAGEDOWN:
		change_page(1);
		break;
	default:
		if (unicode < ' ') {
			return true;    // Ignore other special chars.
		}
		if (unicode >= 256 || !isascii(unicode)) {
			return true;
		}
		// Special case: ignore "^" character
		if (unicode == '^') {
			return true;
		}
		if (!begin_edit(curnote)) {
			return true;
		}

		// Check if adding this character would make the current word too long
		// by simulating inserting the character and then checking
		string test_text = note->text;
		test_text.insert(cursor.offset, 1, unicode);

		if (word_exceeds_line_length(test_text, cursor.offset + 1, curpage)) {
			// Find the start of the current word
			int word_start = cursor.offset;
			while (word_start > 0 && test_text[word_start - 1] != ' ' && test_text[word_start - 1] != '\n') {
				word_start--;
			}

			// If this is a single word that's too long by itself
			// (rather than a line that's too long because of multiple words)
			if (word_start == 0 || test_text[word_start - 1] == '\n') {
				// Insert a newline BEFORE the character that would make
				// it too long
				note->insert('\n', cursor.offset);
				++cursor.offset;

				// Then insert the character on the new line
				note->insert(unicode, cursor.offset);
				++cursor.offset;
			} else {
				// Normal case - break at word boundary
				note->insert(unicode, cursor.offset);
				++cursor.offset;

				// Insert newline after the most recent space
				int pos = cursor.offset - 1;
				while (pos > 0 && note->text[pos] != ' ') {
					pos--;
				}
				if (pos > 0) {
					note->text[pos] = '\n';
				}
			}
		} else {
			// Normal case, just insert the character
			note->insert(unicode, cursor.offset);
			++cursor.offset;
		}

		paint();    // (Not very efficient...)
		if (need_next_page()) {
			next_page();
			paint();
		}
		break;
	}
	check_edit_focus();
	updnx = cursor.x - x - ((curpage % 2) ? rpagex : lpagex);
#ifdef DEBUG
	std::cout << "updnx = " << updnx << std::endl;
//	std::cout << "Notebook chr: " << chr << std::endl;
#endif
	return true;
}

/*
 *  Automatically add a text entry when a usecode global flag is set.
 */

// Friend Mode (2026-11-29): Exult's autonotes list every story flag, most
// only by name ("IOLO_BARKED").  A name isn't a note.
static bool Is_flag_name(const string& text) {
	static const string space(" \t\r\n\0", 5);
	const size_t        first = text.find_first_not_of(space);
	if (first == string::npos) {
		return false;
	}
	const size_t last = text.find_last_not_of(space);
	return std::all_of(text.begin() + first, text.begin() + last + 1, [](char c) {
		return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
	});
}

void Notebook_gump::add_gflag_text(int gflag, const string& text) {
	if (Is_flag_name(text)) {
		return;
	}
	if (!initialized) {
		initialize();
	}
	// See if already there.
	for (auto* note : notes) {
		if (note->gflag == gflag) {
			return;
		}
	}
	if (gwin->get_allow_autonotes()) {
		instance->add_new_with_line_breaks(text, gflag);
	}
}

/*
 *  Test builds: a note for each story flag already set that has one and
 *  isn't in the journal yet (stamped now), before the new note at the end.
 *  For previewing how a long journal fills its pages; needs Autonotes on.
 */

void Notebook_gump::catch_up_notes() {
	if (!initialized_auto_text) {
		read_auto_text();
	}
	Usecode_machine* usecode = gwin->get_usecode();
	if (!usecode) {
		return;
	}
	One_note* trailing = nullptr;    // The empty new note: kept last.
	if (!notes.empty() && notes.back()->is_new && notes.back()->text.empty()) {
		trailing = notes.back();
		notes.pop_back();
	}
	int added = 0;
	for (int flag = 0; flag < static_cast<int>(auto_text.size()); ++flag) {
		if (auto_text[flag].empty() || Is_flag_name(auto_text[flag]) || !usecode->get_global_flag_bool(flag)) {
			continue;
		}
		const bool have = std::any_of(notes.begin(), notes.end(), [flag](const One_note* note) {
			return note->gflag == flag;
		});
		if (!have) {
			add_new_with_line_breaks(auto_text[flag], flag);
			notes.back()->is_new = false;
			++added;
		}
	}
	if (trailing) {
		notes.push_back(trailing);
	}
	page_info.clear();
	page_info.emplace_back(0, 0);
	page_slots.clear();
	curpage = curnote = 0;
	cursor.offset     = 0;
	std::cout << "Friend Mode: test catch-up added " << added << " journal notes" << std::endl;
}

/*
 *  Add a new note with proper line breaking. Reuses One_note's line breaking
 * logic.
 */
void Notebook_gump::add_new_with_line_breaks(const string& text, int gflag) {
	Game_clock*      clk = gwin->get_clock();
	const Tile_coord t   = gwin->get_main_actor()->get_tile();

	// Create a new note
	One_note* note = new One_note(clk->get_day(), clk->get_hour(), clk->get_minute(), t.tx, t.ty, "", gflag);
	note->is_new   = true;

	// Use existing line breaking logic from One_note
	note->add_text_with_line_breaks(text);
	note->committed = note->text;

	// Add the note to the collection
	notes.push_back(note);
}

/*
 *  Write it out.
 */

void Notebook_gump::write() {
	auto pOut = U7open_out(NOTEBOOKXML);
	if (!pOut) {
		return;
	}
	auto& out = *pOut;
	out << "<notebook>" << endl;
	if (initialized) {
		for (auto* note : notes) {
			if (note->text.length() || !note->is_new) {
				note->write(out);
			}
		}
	}
	out << "</notebook>" << endl;
}

/*
 *  Read it in from 'notebook.xml'.
 */

void Notebook_gump::read() {
	const string  root;
	Configuration conf;

	conf.read_abs_config_file(NOTEBOOKXML, root);
	const string identstr;
	// not spamming the terminal with all the notes in normal play
#ifdef DEBUG
	conf.dump(cout, identstr);
#endif
	Configuration::KeyTypeList note_nds;
	const string               basekey = "notebook";
	conf.getsubkeys(note_nds, basekey);
	One_note* note = nullptr;
	for (const auto& notend : note_nds) {
		if (notend.first == "note") {
			note = new One_note();
			notes.push_back(note);
		} else if (notend.first == "note/time") {
			int d;
			int h;
			int m;
			sscanf(notend.second.c_str(), "%d:%d:%d", &d, &h, &m);
			if (note) {
				note->set_time(d, h, m);
			}
		} else if (notend.first == "note/place") {
			int x;
			int y;
			sscanf(notend.second.c_str(), "%d:%d", &x, &y);
			if (note) {
				note->set_loc(x, y);
			}
		} else if (notend.first == "note/text") {
			if (note) {
				// Add text with line breaks directly to the note
				note->add_text_with_line_breaks(notend.second);
			}
		} else if (notend.first == "note/gflag") {
			int gf;
			sscanf(notend.second.c_str(), "%d", &gf);
			if (note) {
				note->set_gflag(gf);
			}
		}
	}
	// Friend Mode: drop flag names written as notes by earlier versions.
	notes.erase(std::remove_if(notes.begin(), notes.end(),
						[](One_note* each) {
							if (each->gflag < 0 || !Is_flag_name(each->text)) {
								return false;
							}
							delete each;
							return true;
						}),
				notes.end());
	for (auto* each : notes) {
		each->committed = each->text;
	}
}

/*
 *  Read in text to be inserted automatically when global flags are set.
 */

// read in from external file
void Notebook_gump::read_auto_text_file(const char* filename) {
	if (gwin->get_allow_autonotes()) {
		initialized_auto_text     = true;
		IFileDataSource notesfile = [&]() -> IFileDataSource {
			if (is_system_path_defined("<PATCH>") && U7exists(PATCH_AUTONOTES)) {
				cout << "Loading patch autonotes" << endl;
				return IFileDataSource(PATCH_AUTONOTES, true);
			}
			cout << "Loading autonotes from file " << filename << endl;
			return IFileDataSource(filename, true);
		}();
		if (notesfile.good()) {
			Text_msg_file_reader reader(notesfile);
			reader.get_global_section_strings(auto_text);
		}
	}
}

// read in from flx bundled file
void Notebook_gump::read_auto_text() {
	if (gwin->get_allow_autonotes()) {
		initialized_auto_text = true;
		if (is_system_path_defined("<PATCH>") && U7exists(PATCH_AUTONOTES)) {
			cout << "Loading patch autonotes" << endl;
			IFileDataSource notesfile(PATCH_AUTONOTES, true);
			if (notesfile.good()) {
				Text_msg_file_reader reader(notesfile);
				reader.get_global_section_strings(auto_text);
			}
		} else {
			const str_int_pair& resource = game->get_resource("config/autonotes");
			IExultDataSource    notesfile(resource.str, resource.num);
			if (notesfile.good()) {
				cout << "Loading default autonotes" << endl;
				Text_msg_file_reader reader(notesfile);
				reader.get_global_section_strings(auto_text);
			}
		}
	}
}

bool Notebook_gump::word_exceeds_line_length(const string& text, int offset, int curpage) {
	// Find the end of the current word.
	int word_end = offset;

	// Find the start of the current word.
	int word_start = word_end;
	while (word_start > 0 && text[word_start - 1] != ' ' && text[word_start - 1] != '\n') {
		--word_start;
	}

	// Calculate the length of the current word.
	int word_length = offset - word_start;

	// Get the text area for the current page.
	TileRect box = Get_text_area((curpage % 2) != 0, false);

	// Calculate the available width on the current line.
	// Find the last newline character before the offset
	int last_newline = 0;
	for (int i = 0; i < word_start; ++i) {
		if (text[i] == '\n') {
			last_newline = i + 1;    // Start after the newline
		}
	}

	// Calculate the width of the current line up to the start of the word
	string current_line = text.substr(last_newline, word_start - last_newline);

	// Calculate line width once and use it consistently
	int current_line_width = sman->get_text_width(font, current_line.c_str());

	// Get the width of the word
	int word_width = sman->get_text_width(font, text.substr(word_start, word_length).c_str());

	// Always treat words with trailing
	// punctuation as if the punctuation weren't there
	bool has_punct       = (word_length > 1 && ispunct(text[word_start + word_length - 1]));
	int  base_word_width = word_width;

	if (has_punct) {
		// Get just the word without the trailing punctuation
		base_word_width = sman->get_text_width(font, text.substr(word_start, word_length - 1).c_str());
	}

	// Use base_word_width for consistency with add_text_with_line_breaks
	return current_line_width + (has_punct ? base_word_width : word_width) > box.w;
}

void One_note::add_text_with_line_breaks(const std::string& input) {
	Shape_manager* sman      = Shape_manager::get_instance();
	TileRect       box       = Get_text_area(false, false);
	int            max_width = box.w;

	// Clear existing text before formatting
	this->text = "";

	// Strip existing newlines and replace with spaces
	// to ensure proper re-wrapping of long lines
	std::string processed_input = input;
	for (size_t i = 0; i < processed_input.size(); ++i) {
		if (processed_input[i] == '\n') {
			processed_input[i] = ' ';
		}
	}

	std::istringstream iss(processed_input);
	std::string        word;
	std::string        current_line;
	int                current_line_width = 0;

	// Parse word by word, not line by line
	while (iss >> word) {
		// Calculate word width
		int word_width = sman->get_text_width(font, word.c_str());

		// Handle very long words that need to be broken up
		// mid-word
		if (word_width > max_width) {
			// First add any existing content as its own line
			if (!current_line.empty()) {
				this->text += current_line + "\n";
				current_line       = "";
				current_line_width = 0;
			}

			// Now break up the long word
			std::string remaining_word = word;

			while (!remaining_word.empty()) {
				std::string part       = "";
				int         part_width = 0;

				// Build up the part character by character until it's almost at
				// max width
				for (size_t i = 0; i < remaining_word.length(); ++i) {
					std::string test_part  = part + remaining_word[i];
					int         test_width = sman->get_text_width(font, test_part.c_str());

					if (test_width >= max_width) {
						break;
					}

					part       = std::move(test_part);
					part_width = test_width;
				}

				if (part.empty()) {
					// Even a single character is too wide - take the first char
					// anyway
					part       = remaining_word.substr(0, 1);
					part_width = sman->get_text_width(font, part.c_str());
				}

				// Add this part to the text
				if (!current_line.empty()) {
					this->text += current_line + "\n";
				}
				current_line       = part;
				current_line_width = part_width;

				// Remove the used part from the remaining word
				remaining_word = remaining_word.substr(part.length());

				// If there's more to come, add this part as a complete line
				if (!remaining_word.empty()) {
					this->text += current_line + "\n";
					current_line       = "";
					current_line_width = 0;
				}
			}
			continue;    // Skip the rest of the loop for this word
		}

		// Check for punctuation at the end of the word
		bool has_punct       = (word.length() > 1 && ispunct(word[word.length() - 1]));
		int  base_word_width = word_width;

		if (has_punct) {
			// Get just the word without the trailing punctuation
			base_word_width = sman->get_text_width(font, word.substr(0, word.length() - 1).c_str());
		}

		// Space width (if needed)
		int space_width = current_line_width > 0 ? sman->get_text_width(font, " ") : 0;

		// Check if adding this word would exceed max width
		if (current_line_width > 0 && current_line_width + space_width + base_word_width >= max_width) {
			// Line would be too long, start a new line
			this->text += current_line + "\n";
			current_line       = word;
			current_line_width = word_width;    // Use FULL width for tracking
		} else {
			// Word fits on the current line
			if (!current_line.empty()) {
				current_line += " ";
				current_line_width += space_width;
			}
			current_line += word;
			current_line_width += word_width;
		}
	}

	// Add the final line if there's anything left
	if (!current_line.empty()) {
		this->text += current_line;
	}
}

// Jump to the first entry (beginning of the notebook)
void Notebook_gump::jump_to_first_entry() {
	if (page_info.empty()) {
		page_info.emplace_back(0, 0);
	}
	curpage       = 0;
	curnote       = page_info[0].notenum;
	cursor.offset = 0;
	paint();
}

// Jump to the last entry (first page where the last note begins)
void Notebook_gump::jump_to_last_entry() {
	if (notes.empty()) {
		return;
	}
	// Friend Mode: the last note may start part way down a page.
	show_position(static_cast<int>(notes.size()) - 1, 0);
}

/*
 *  Friend Mode shared journal.
 *
 *  A note is written by one person at a time.  Writing starts with the
 *  first change to a note and ends when the cursor leaves it or the
 *  journal closes; only then does the note go to the others.
 */

// Shared notes come first; a trailing new note nobody has finished is not
// shared yet.
int Notebook_gump::shared_count() {
	const int count = static_cast<int>(notes.size());
	if (count > 0 && notes.back()->is_new && notes.back()->committed.empty()) {
		return count - 1;
	}
	return count;
}

bool Notebook_gump::begin_edit(int notenum) {
	if (notenum == edit_note) {
		return true;
	}
	if (edit_note >= 0) {    // Shouldn't happen: focus checks finish it.
		finish_edit();
		return false;
	}
	if (notenum < 0 || notenum >= static_cast<int>(notes.size())) {
		return false;
	}
	if (Friend_mode_journal_shared()) {
		if (remote_writers.count(notenum)) {
			Mouse::mouse()->flash_shape(Mouse::redx);    // Someone else's.
			return false;
		}
		if (notenum < shared_count() && !Friend_mode_journal_begin_edit(notenum)) {
			Mouse::mouse()->flash_shape(Mouse::redx);
			return false;
		}
	}
	edit_note = notenum;
	return true;
}

void Notebook_gump::finish_edit(bool repaint) {
	const int notenum = edit_note;
	edit_note         = -1;
	if (notenum < 0 || notenum >= static_cast<int>(notes.size())) {
		return;
	}
	One_note*  note     = notes[notenum];
	const bool new_note = notenum >= shared_count();
	const bool changed  = note->text != note->committed;
	note->committed     = note->text;
	if (!Friend_mode_journal_shared()) {
		return;
	}
	const bool handed_over = Friend_mode_journal_end_edit(
			new_note ? -1 : notenum, changed, note->day, note->hour, note->minute, note->tx, note->ty, note->text);
	if (handed_over && new_note) {
		// A guest's new note: the host adds it and sends it back.
		notes.erase(notes.begin() + notenum);
		delete note;
		if (repaint) {
			reflow();
		} else {
			page_info.clear();
			page_info.emplace_back(0, 0);
		}
	}
}

void Notebook_gump::check_edit_focus() {
	if (edit_note >= 0
		&& (curpage >= static_cast<int>(page_info.size()) || curnote != edit_note)) {
		finish_edit();
	}
}

// Lay the pages out again and put the cursor at 'offset' in 'notenum'.
void Notebook_gump::show_position(int notenum, int offset) {
	page_info.clear();
	page_info.emplace_back(0, 0);
	curpage = curnote = 0;
	cursor.offset     = 0;
	if (notes.empty()) {
		return;
	}
	notenum = std::clamp(notenum, 0, static_cast<int>(notes.size()) - 1);
	offset  = std::clamp(offset, 0, static_cast<int>(notes[notenum]->text.length()));
	int found = -1;
	for (int safety = 0; safety < 10000 && found < 0; ++safety) {
		const int topleft = curpage & ~1;
		paint();    // Fills page_info for this pair and the next.
		const int length = static_cast<int>(notes[notenum]->text.length());
		for (int page = topleft; page <= topleft + 1 && page < static_cast<int>(page_slots.size()) && found < 0; ++page) {
			for (const Notebook_slot& slot : page_slots[page]) {
				if (slot.notenum == notenum && slot.offset <= offset
					&& (offset < slot.end || (offset == slot.end && slot.end == length))) {
					found = page;
					break;
				}
			}
		}
		const int nxt = topleft + 2;
		if (found >= 0 || nxt >= static_cast<int>(page_info.size()) || page_info[nxt].notenum > notenum) {
			break;
		}
		curpage       = nxt;
		curnote       = page_info[curpage].notenum;
		cursor.offset = page_info[curpage].offset;
	}
	curpage       = found >= 0 ? found : 0;
	curnote       = found >= 0 ? notenum : page_info[0].notenum;
	cursor.offset = found >= 0 ? offset : page_info[0].offset;
	paint();
	updnx = 0;
}

void Notebook_gump::reflow(int notenum, int offset) {
	if (!instance) {
		page_info.clear();    // Laid out again when it opens.
		page_info.emplace_back(0, 0);
		return;
	}
	if (notenum < 0) {
		notenum = instance->curnote;
		offset  = instance->cursor.offset;
	}
	instance->show_position(notenum, offset);
	gwin->set_all_dirty();
}

std::vector<Notebook_gump::Shared_note> Notebook_gump::get_shared_notes() {
	if (!initialized) {
		initialize();
	}
	std::vector<Shared_note> shared;
	const int                count = shared_count();
	for (int i = 0; i < count; ++i) {
		const One_note* note = notes[i];
		shared.push_back({note->day, note->hour, note->minute, note->tx, note->ty, note->gflag, note->committed});
	}
	return shared;
}

void Notebook_gump::set_shared_notes(const std::vector<Shared_note>& shared) {
	initialized             = true;    // The host's journal, not our gamedat.
	const int old_shared    = shared_count();
	One_note* trailing      = static_cast<int>(notes.size()) > old_shared ? notes.back() : nullptr;
	const int trailing_at   = static_cast<int>(notes.size()) - 1;
	int       cur_note      = -1;
	int       cur_offset    = 0;
	if (instance && instance->curpage < static_cast<int>(page_info.size())) {
		cur_note   = instance->curnote;
		cur_offset = instance->cursor.offset;
	}
	// Keep what we are writing in a shared note: the host leaves it alone.
	const int kept_at   = edit_note >= 0 && edit_note < old_shared ? edit_note : -1;
	const string kept   = kept_at >= 0 ? notes[kept_at]->text : string();
	const bool editing_new = trailing && edit_note == trailing_at;
	for (int i = 0; i < old_shared; ++i) {
		delete notes[i];
	}
	notes.clear();
	for (const Shared_note& each : shared) {
		auto* note      = new One_note(each.day, each.hour, each.minute, each.tx, each.ty, each.text, each.gflag);
		note->committed = each.text;
		notes.push_back(note);
	}
	if (kept_at >= 0 && kept_at < static_cast<int>(notes.size())) {
		notes[kept_at]->text = kept;
	} else if (kept_at >= 0) {
		edit_note = -1;
	}
	if (trailing) {
		notes.push_back(trailing);
		if (editing_new) {
			edit_note = static_cast<int>(notes.size()) - 1;
		}
		if (cur_note == trailing_at) {
			cur_note = static_cast<int>(notes.size()) - 1;
		}
	}
	reflow(cur_note, cur_offset);
}

bool Notebook_gump::apply_shared_edit(int index, const Shared_note& shared) {
	if (!initialized) {
		initialize();
	}
	const int count = shared_count();
	int       cur_note   = -1;
	int       cur_offset = 0;
	if (instance && instance->curpage < static_cast<int>(page_info.size())) {
		cur_note   = instance->curnote;
		cur_offset = instance->cursor.offset;
	}
	if (index >= 0) {
		if (index >= count || index == edit_note) {
			return false;    // No such note, or we are writing it.
		}
		notes[index]->text = notes[index]->committed = shared.text;
	} else {
		// A new note goes after the shared ones, before a new note of ours.
		auto* note = new One_note(shared.day, shared.hour, shared.minute, shared.tx, shared.ty, shared.text);
		note->committed = shared.text;
		notes.insert(notes.begin() + count, note);
		if (edit_note >= count) {
			++edit_note;
		}
		if (cur_note >= count) {
			++cur_note;
		}
	}
	if (instance) {
		reflow(cur_note, cur_offset);
	}
	return true;
}

void Notebook_gump::set_remote_writers(const std::map<int, string>& writers) {
	remote_writers = writers;
	if (edit_note >= 0 && remote_writers.count(edit_note) && edit_note < static_cast<int>(notes.size())) {
		// Someone else started this note first: back to its finished text.
		notes[edit_note]->text = notes[edit_note]->committed;
		edit_note              = -1;
		Mouse::mouse()->flash_shape(Mouse::redx);
	}
	if (instance) {
		reflow();
	}
}
