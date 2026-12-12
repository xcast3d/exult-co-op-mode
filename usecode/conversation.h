/*
 *  Copyright (C) 2001-2022  The Exult Team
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

#ifndef CONVERSATION_H
#define CONVERSATION_H

#include "rect.h"
#include "shapeid.h"
#include "singles.h"

#include <array>
#include <deque>
#include <map>
#include <string>
#include <vector>

class Npc_face_info;
class Usecode_value;
class Game_window;
class Slider_gump;

class Conversation : public Game_singletons, public Paintable {
public:
	~Conversation() override;

private:
	std::array<Npc_face_info*, 2> face_info{nullptr, nullptr};    // NPC's on-screen faces in convers.
	int                           num_faces       = 0;
	int                           last_face_shown = 0;               // Index of last npc face shown.
	TileRect                      avatar_face     = {0, 0, 0, 0};    // Area take by Avatar in conversation.
	TileRect*                     conv_choices    = nullptr;         // Choices during a conversation.
	int                           conv_layer      = -1;              // Overlay layer with faces/text.
	int                           conv_bg_layer   = -1;              // Overlay layer with translucent text backgrounds.
	bool                          choices_active  = false;           // Avatar choices are being shown.
	Slider_gump*                  remote_slider   = nullptr;         // Friend Mode guest: the Avatar's slider, shown.

	std::vector<std::string>             answers;
	std::deque<std::vector<std::string>> answer_stack;
	// Friend Mode: choices a guest suggested, drawn in that player's color.
	std::map<std::string, unsigned char> suggestions;
	int highlight = -1;    // Friend Mode: the choice E moved to, or -1.

public:
	inline int get_num_answers() const {
		return answers.size();
	}

	inline int get_num_faces_on_screen() const {
		return num_faces;
	}

	void init_faces();
	void show_face(int shape, int frame, int slot = -1);
	void change_face_frame(int frame, int slot);
	void remove_face(int shape);
	void remove_slot_face(int slot);    // SI.
	void remove_last_face();            // SI.
	// 'remote': a Friend Mode guest showing the host's line; it never waits
	// (the host sends the rest of a long line as it turns the page).
	void show_npc_message(const char* msg, bool remote = false);
	bool is_npc_text_pending();
	void clear_text_pending();
	void show_avatar_choices();
	void clear_avatar_choices();
	void show_remote_choices(const std::vector<std::string>& choices);
	// Friend Mode guest: the Avatar is choosing a number; its slider shows
	// here, moving as the host's does, but can't be used.
	void show_remote_number(int min, int max, int value);
	void hide_remote_number();
	// Friend Mode: draw 'choice' in palette color 'color' (one choice per
	// color, so a player's new suggestion replaces their last).  False if
	// 'choice' isn't being offered.
	bool suggest_choice(const std::string& choice, unsigned char color);
	bool choices_shown() const {
		return choices_active;
	}
	// Friend Mode: E and Shift+E move a highlight through the choices (round
	// the ends; the first E takes the first); Space picks it.  -1: none.
	void move_highlight(int by);
	// The D-pad's up and down: to the nearest choice on the row above or
	// below (round the ends), or along the one row as E does.
	void move_highlight_row(int by);
	int  get_highlight() const {
		return highlight;
	}
	int  conversation_choice(int x, int y);

	void set_slot(int i) {
		last_face_shown = i;    // SI.
	}

	void paint() override;    // Paint entire conversation.
	void paint_faces(bool text = false);

	void add_answer(Usecode_value& val);
	void remove_answer(Usecode_value& val);
	void clear_answers();
	int  locate_answer(const char* str);

	const char* get_answer(int num) {
		return answers[num].c_str();
	}

	// Friend Mode: 'str' before the answer 'before' (or last); untranslated.
	void insert_answer(const std::string& str, const char* before);
	void remove_own_answer(const std::string& str) {
		answers.erase(std::remove(answers.begin(), answers.end(), str), answers.end());
	}
	void push_answers();
	void pop_answers();

	bool stack_empty() const {
		return answer_stack.empty();
	}

	static bool noface;

private:
	void     set_face_rect(Npc_face_info* info, Npc_face_info* prev);
	TileRect get_conv_rect() const;
	// Create the overlay layer for faces/text; -1 if unavailable.
	int get_conv_layer();
	// Create the overlay layer for conversation text backgrounds; -1 if unavailable.
	int get_conv_bg_layer();
	// Place the layer over a fixed 320x200 rectangle centered in the game area.
	void position_conv_layer(int layer);
	// Repaint the conversation into the overlay layer.
	void repaint_conversation();
	// Rebuild the overlay layer from the current faces, text and choices.
	void render_conv_layer();
	// Draw the Avatar's face and answer choices into the current target.
	void build_avatar_choices();
	void show_avatar_choices(int num_choices, char** choices);
	void add_answer(const char* str);
	void remove_answer(const char* str);
};

#endif
