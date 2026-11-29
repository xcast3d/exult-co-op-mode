/*
Copyright (C) 2001-2025 The Exult Team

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

#include "Gamemenu_gump.h"

#include "AudioOptions_gump.h"
#include "File_gump.h"
#include "GameDisplayOptions_gump.h"
#include "GameEngineOptions_gump.h"
#include "Gump_ToggleButton.h"
#include "Gump_button.h"
#include "Gump_manager.h"
#include "InputOptions_gump.h"
#include "Newfile_gump.h"
#include "Text_button.h"
#include "UIOptions_gump.h"
#include "VideoOptions_gump.h"
#include "Yesno_gump.h"
#include "exult.h"
#include "gameclk.h"
#include "gamerend.h"
#include "gamewin.h"
#include "items.h"
#include "mouse.h"

#include <array>
#include <string>
#include <vector>

using std::string;

class Strings : public GumpStrings {
public:
	static auto LoadSaveGame() {
		return get_text_msg(0x5E0 - msg_file_start);
	}

	static auto VideoOptions() {
		return get_text_msg(0x5E1 - msg_file_start);
	}

	static auto AudioOptions() {
		return get_text_msg(0x5E2 - msg_file_start);
	}

	static auto UIOptions() {
		return get_text_msg(0x5E7 - msg_file_start);
	}

	static auto GameDisplay() {
		return get_text_msg(0x5E3 - msg_file_start);
	}

	static auto GameEngine() {
		return get_text_msg(0x5E4 - msg_file_start);
	}

	static auto GameInput() {
		return get_text_msg(0x5E5 - msg_file_start);
	}

	static auto Quit() {
		return get_text_msg(0x5E6 - msg_file_start);
	}
};

using Gamemenu_button = CallbackTextButton<Gamemenu_gump>;

namespace {
// Lighting (experimental): sun shadows and soft light over the original
// pixels.  Each setting takes effect as soon as it is clicked.
class Lighting_options_gump : public Modal_gump {
	enum button_ids { id_ok, id_enabled, id_shadows, id_strength, id_sunlight, id_night, id_colour, id_count };
	enum rows { row_enabled, row_shadows, row_strength, row_sunlight, row_night, row_colour, row_ok = row_colour + 2 };

	static constexpr int width       = 190;
	static constexpr int field_x     = 92;
	static constexpr int field_width = 90;

	std::array<std::unique_ptr<Gump_button>, id_count> buttons;

	using Button = CallbackTextButton<Lighting_options_gump>;
	using Toggle = CallbackToggleTextButton<Lighting_options_gump>;

	template <typename F>
	void change(F&& f) {
		Relight::Settings s = Relight::settings();
		f(s);
		Relight::set_settings(s);
		gwin->paint();    // Show it behind the page right away.
	}

	void set_enabled(int state) {
		change([&](Relight::Settings& s) {
			s.enabled = state == 1;
		});
	}

	void set_shadows(int state) {
		change([&](Relight::Settings& s) {
			s.soft = state == 0;
		});
	}

	void set_strength(int state) {
		change([&](Relight::Settings& s) {
			s.strength = state;
		});
	}

	void set_sunlight(int state) {
		change([&](Relight::Settings& s) {
			s.sunlight = state;
		});
	}

	void set_night(int state) {
		change([&](Relight::Settings& s) {
			s.night_edges = state;
		});
	}

	void set_colour(int state) {
		change([&](Relight::Settings& s) {
			s.full_colour = state == 0;
		});
	}

public:
	Lighting_options_gump() : Modal_gump(nullptr, -1) {
		const Relight::Settings& s = Relight::settings();
		SetProceduralBackground(TileRect(0, 0, width, yForRow(row_ok + 1)), -1);
		buttons[id_enabled]  = std::make_unique<Toggle>(this, &Lighting_options_gump::set_enabled,
                std::vector<std::string>{"Off", "On"}, s.enabled ? 1 : 0, field_x, yForRow(row_enabled), field_width);
		buttons[id_shadows]  = std::make_unique<Toggle>(this, &Lighting_options_gump::set_shadows,
                std::vector<std::string>{"Soft", "Hard"}, s.soft ? 0 : 1, field_x, yForRow(row_shadows), field_width);
		buttons[id_strength] = std::make_unique<Toggle>(this, &Lighting_options_gump::set_strength,
				std::vector<std::string>{"Low", "Medium", "High"}, s.strength, field_x, yForRow(row_strength),
				field_width);
		buttons[id_sunlight] = std::make_unique<Toggle>(this, &Lighting_options_gump::set_sunlight,
				std::vector<std::string>{"Off", "Soft", "Bright"}, s.sunlight, field_x, yForRow(row_sunlight),
				field_width);
		buttons[id_night]    = std::make_unique<Toggle>(this, &Lighting_options_gump::set_night,
				std::vector<std::string>{"Off", "Subtle", "Deeper"}, s.night_edges, field_x, yForRow(row_night),
				field_width);
		buttons[id_colour]   = std::make_unique<Toggle>(this, &Lighting_options_gump::set_colour,
                std::vector<std::string>{"Full colour", "Game palette"}, s.full_colour ? 0 : 1, field_x,
                yForRow(row_colour), field_width);
		buttons[id_ok]       = std::make_unique<Button>(
                this, &Lighting_options_gump::close, Strings::OK(), (width - 50) / 2, yForRow(row_ok), 50);
		set_pos();    // Centred.
	}

	void close() override {
		done = true;
	}

	Gump_button* on_button(int mx, int my) override {
		for (auto& btn : buttons) {
			auto found = btn ? btn->on_button(mx, my) : nullptr;
			if (found) {
				return found;
			}
		}
		return Modal_gump::on_button(mx, my);
	}

	void paint() override {
		Modal_gump::paint();
		for (auto& btn : buttons) {
			if (btn) {
				btn->paint();
			}
		}
		Image_window8* iwin  = gwin->get_win();
		auto           label = [&](int row, const char* text) {
            font->paint_text(iwin->get_ib8(), text, x + label_margin, y + yForRow(row) + 1);
		};
		label(row_enabled, "Lighting:");
		label(row_shadows, "Shadows:");
		label(row_strength, "Strength:");
		label(row_sunlight, "Sunlight:");
		label(row_night, "Night edges:");
		label(row_colour, "Colour:");
		gwin->set_painted();
	}
};
}    // namespace

Gamemenu_gump::Gamemenu_gump() : Modal_gump(nullptr, -1) {
	createButtons();
}

void Gamemenu_gump::createButtons() {
	int y                      = 0;
	int margin                 = 4;
	int preferred_button_width = 108;
	// clear the buttons array
	for (auto& button : buttons) {
		button.reset();
	}

	// Resize the gump to default
	SetProceduralBackground(TileRect(0, 0, 100, yForRow(8)), -1);
	if (!gwin->is_in_exult_menu()) {
		buttons[id_load_save] = std::make_unique<Gamemenu_button>(
				this, &Gamemenu_gump::loadsave, Strings::LoadSaveGame(), margin, yForRow(y++), preferred_button_width, 11);
	}
	buttons[id_video_options] = std::make_unique<Gamemenu_button>(
			this, &Gamemenu_gump::video_options, Strings::VideoOptions(), margin, yForRow(y++), preferred_button_width, 11);
	buttons[id_ui_options] = std::make_unique<Gamemenu_button>(
			this, &Gamemenu_gump::ui_options, Strings::UIOptions(), margin, yForRow(y++), preferred_button_width, 11);
	buttons[id_audio_options] = std::make_unique<Gamemenu_button>(
			this, &Gamemenu_gump::audio_options, Strings::AudioOptions(), margin, yForRow(y++), preferred_button_width, 11);
	buttons[id_game_engine_options] = std::make_unique<Gamemenu_button>(
			this, &Gamemenu_gump::game_engine_options, Strings::GameEngine(), margin, yForRow(y++), preferred_button_width, 11);
	buttons[id_game_display_options] = std::make_unique<Gamemenu_button>(
			this, &Gamemenu_gump::game_display_options, Strings::GameDisplay(), margin, yForRow(y++), preferred_button_width, 11);
	buttons[id_lighting] = std::make_unique<Gamemenu_button>(
			this, &Gamemenu_gump::lighting_options, "Lighting", margin, yForRow(y++), preferred_button_width, 11);
	buttons[id_input] = std::make_unique<Gamemenu_button>(
			this, &Gamemenu_gump::input_options, Strings::GameInput(), margin, yForRow(y++), preferred_button_width, 11);
#if !defined(SDL_PLATFORM_IOS) && !defined(ANDROID)
	if (!gwin->is_in_exult_menu()) {
		buttons[id_quit] = std::make_unique<Gamemenu_button>(
				this, &Gamemenu_gump::quit_exult, Strings::Quit(), margin, yForRow(y++), preferred_button_width, 11);
	}
#endif

	// Resize to fit the combined height of the buttons
	SetProceduralBackground(TileRect(0, yForRow(0) - margin, 100, yForRow(y) + margin), -1, true);

	// Resize to fit width of buttons
	ResizeWidthToFitWidgets(tcb::span(buttons.data(), buttons.size()), margin);

	// Centre all the buttons
	for (auto& button : buttons) {
		if (button) {
			HorizontalArrangeWidgets(tcb::span(&button, 1), 0);
		}
	}
}

//++++++ IMPLEMENT RETURN_TO_MENU!
void Gamemenu_gump::quit(bool return_to_menu) {
	ignore_unused_variable_warning(return_to_menu);
	if (!Yesno_gump::ask(Strings::Doyoureallywanttoquit_())) {
		return;
	}
	quitting_time = QUIT_TIME_YES;
	done          = true;
}

//+++++ implement actual functionality and option screens
void Gamemenu_gump::loadsave() {
	// File_gump *fileio = new File_gump();
	auto* fileio = new Newfile_gump();
	gumpman->do_modal_gump(fileio, Mouse::hand);
	if (fileio->restored_game()) {
		done = true;
	}
	delete fileio;
}

void Gamemenu_gump::video_options() {
	auto* vid_opts = new VideoOptions_gump();
	gumpman->do_modal_gump(vid_opts, Mouse::hand);

	// resolution could have changed, so recenter & repaint menu.
	set_pos();
	gwin->paint();
	gwin->show();
	delete vid_opts;
}

void Gamemenu_gump::audio_options() {
	auto* aud_opts = new AudioOptions_gump();
	gumpman->do_modal_gump(aud_opts, Mouse::hand);
	delete aud_opts;
}

void Gamemenu_gump::ui_options() {
	auto* ui_opts = new UIOptions_gump();
	gumpman->do_modal_gump(ui_opts, Mouse::hand);
	delete ui_opts;
}

void Gamemenu_gump::game_display_options() {
	auto* gp_opts = new GameDisplayOptions_gump();
	gumpman->do_modal_gump(gp_opts, Mouse::hand);
	delete gp_opts;
	// Language might have changed so recreate buttons
	createButtons();
}

void Gamemenu_gump::game_engine_options() {
	auto* cbt_opts = new GameEngineOptions_gump();
	gumpman->do_modal_gump(cbt_opts, Mouse::hand);
	delete cbt_opts;
}

void Gamemenu_gump::input_options() {
	InputOptions_gump input_opts;
	gumpman->do_modal_gump(&input_opts, Mouse::hand);
}

void Gamemenu_gump::lighting_options() {
	Lighting_options_gump lighting;
	gumpman->do_modal_gump(&lighting, Mouse::hand);
}

void Gamemenu_gump::paint() {
	Modal_gump::paint();
	for (auto& btn : buttons) {
		if (btn) {
			btn->paint();
		}
	}
	gwin->set_painted();
}

void Gamemenu_gump::do_exult_menu() {
	// Need to do a very small init of game data... palette, mouse, gumps
	Gamemenu_gump gmenu;
	// Does not return until gump can be deleted:
	Game_window::get_instance()->get_gump_man()->do_modal_gump(&gmenu, Mouse::hand);
}

Gump_button* Gamemenu_gump::on_button(int mx, int my) {
	for (auto& btn : buttons) {
		auto found = btn ? btn->on_button(mx, my) : nullptr;
		if (found) {
			return found;
		}
	}
	return Modal_gump::on_button(mx, my);
}
