/**
 ** Exult.cc - Multiplatform Ultima 7 game engine
 **
 ** Written: 7/22/98 - JSF
 **/
/*
 *  Copyright (C) 1998-1999  Jeffrey S. Freedman
 *  Copyright (C) 2000-2025  The Exult Team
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

#ifdef HAVE_CONFIG_H
#	include <config.h>
#endif

#include "exult.h"

#include "Audio.h"
#include "AudioMixer.h"
#include "Configuration.h"
#include "Face_stats.h"
#include "Gump_button.h"
#include "Gump_manager.h"
#include "Text_gump.h"
#include "Notebook_gump.h"
#include "Scroll_gump.h"
#include "ShortcutBar_gump.h"
#include "U7file.h"
#include "U7fileman.h"
#include "VideoOptions_gump.h"
#include "Yesno_gump.h"
#include "actors.h"
#include "args.h"
#include "barge.h"
#include "ucinternal.h"
#include "cheat.h"
#include "chunks.h"
#include "combat.h"
#include "combat_opts.h"
#include "contain.h"
#include "crc.h"
#include "dir.h"
#include "drag.h"
#include "effects.h"
#include "egg.h"
#include "gameclk.h"
#include "exult_bg_flx.h"
#include "exult_flx.h"
#include "exult_si_flx.h"
#include "exultmenu.h"
#include "fnames.h"
#include "font.h"
#include "controller.h"
#include "gumps/Spellbook_gump.h"
#include "shapeinf/gumpinf.h"
#include "font_map.h"
#include "qotcmsg.h"
#include "friendammo.h"
#ifdef FRIEND_TEST_KEYS
#	include "ItemMenu_gump.h"
#endif
#include "frienddock.h"
#include "friendbattle.h"
#include "friendclass.h"
#include "friendmap.h"
#include "spellbook.h"
#include "friendconn.h"
#include "friendnet.h"
#include "game.h"
#include "gamemap.h"
#include "iregobjs.h"
#include "objiter.h"
#include "gamemgr/modmgr.h"
#include "gamerend.h"
#include "gamewin.h"
#include "gump_utils.h"
#include "ignore_unused_variable_warning.h"
#include "istring.h"
#include "items.h"
#include "weaponinf.h"
#include "shapeinf/aniinf.h"
#include "keyactions.h"
#include "keys.h"
#include "menulist.h"
#include "mouse.h"
#include "scene_layer.h"
#include "monsters.h"
#include "palette.h"
#include "party.h"
#include "paths.h"
#include "schedule.h"
#include "shapeid.h"
#include "sdlrwopsistream.h"
#include "sdlrwopsostream.h"
#include "touchui.h"
#include "u7drag.h"
#include "usecode/conversation.h"
#include "usecode/keyring.h"
#include "ucmachine.h"
#include "utils.h"
#include "verify.h"
#include "qotcversion.h"
#include "version.h"
#ifdef HAVE_ZIP_SUPPORT
#	include "files/zip/unzip.h"
#endif
#include "qotcservices.h"
#include "qotcupdates.h"

#include <algorithm>
#include <map>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <iomanip>
#if defined(_WIN32)
#	include <process.h>
#else
#	include <unistd.h>
#endif
#include <sstream>
#include <unordered_map>
#include <unordered_set>

#ifdef __GNUC__
#	pragma GCC diagnostic push
#	pragma GCC diagnostic ignored "-Wold-style-cast"
#	pragma GCC diagnostic ignored "-Wzero-as-null-pointer-constant"
#endif    // __GNUC__
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#ifdef __EMSCRIPTEN__
#	include <emscripten.h>
#endif
static const SDL_MouseID EXULT_TOUCH_MOUSEID = SDL_TOUCH_MOUSEID;
static const SDL_TouchID EXSDL_MOUSE_TOUCHID = SDL_MOUSE_TOUCHID;
#ifdef __GNUC__
#	pragma GCC diagnostic pop
#endif    // __GNUC__

#ifdef USE_EXULTSTUDIO /* Only needed for communication with exult studio */
#	if HAVE_SYS_TIME_H
#		include <sys/time.h>
#	endif
#	include "chunks.h"
#	include "chunkter.h"
#	include "objserial.h"
#	include "servemsg.h"
#	include "server.h"
#endif

#if (defined(USECODE_DEBUGGER) && defined(XWIN))
#	include <csignal>
#endif

using namespace Pentagram;

#ifdef SDL_PLATFORM_IOS
#	include "ios_utils.h"
#elif defined(ANDROID)
#	include "TouchUI_Android.h"
#endif

using std::atexit;
using std::atof;
using std::cerr;
using std::cout;
using std::endl;
using std::exit;
using std::string;
using std::toupper;
using std::vector;

Configuration* config      = nullptr;
KeyBinder*     keybinder   = nullptr;
GameManager*   gamemanager = nullptr;

/*
 *  Globals:
 */
Game_window*       gwin          = nullptr;
quitting_time_enum quitting_time = QUIT_TIME_NO;

bool intrinsic_trace = false;    // Do we trace Usecode-intrinsics?
int  usecode_trace   = 0;        // Do we trace Usecode-instructions?
// 0 = no, 1 = short, 2 = long
bool combat_trace = false;    // show combat messages?

// Save game compression level
int  save_compression = 1;
bool ignore_crc       = false;

TouchUI* touchui = nullptr;

bool              g_waiting_for_click = false;
ShortcutBar_gump* g_shortcutBar       = nullptr;

#ifdef USECODE_DEBUGGER
bool        usecode_debugging = false;    // Do we enable the usecode debugger?
extern void initialise_usecode_debugger();
#endif

int current_scaleval = 1;

/*
 *  Local functions:
 */
static int  exult_main(const char* runpath);
static void Init();
static int  Play();
static bool Get_click(int& x, int& y, char* chr, bool drag_ok, bool rotate_colors = false);
static void set_scaleval(int new_scaleval);
#ifdef USE_EXULTSTUDIO
static void Move_dragged_shape(int shape, int frame, int x, int y, int prevx, int prevy, bool show);
static void Move_dragged_combo(
		int xtiles, int ytiles, int tiles_right, int tiles_below, int x, int y, int prevx, int prevy, bool show);
static void Drop_dragged_shape(int shape, int frame, int x, int y);
static void Drop_dragged_chunk(int chunknum, int x, int y);
static void Drop_dragged_npc(int npcnum, int x, int y);
static void Drop_dragged_combo(int cnt, U7_combo_data* combo, int x, int y);
static void Move_grid(int x, int y, int prevx, int prevy, bool ireg, int xtiles, int ytiles, int tiles_right, int tiles_below);
static int  drag_prevx = -1, drag_prevy = -1;
static int  drag_shfile = -1;
static int  drag_shpnum = -1, drag_shfnum = -1;
static int  drag_cbcnt    = -1;
static int  drag_cbxtiles = -1, drag_cbytiles = -1;
static int  drag_cbrtiles = -1, drag_cbbtiles = -1;
static int  drag_npcnum = -1;
static int  drag_cnknum = -1;
#endif
static void BuildGameMap(BaseGameInfo* game, int mapnum);
static void Handle_events();
static void Handle_event(SDL_Event& event);
static bool Friend_actor_is_eligible(uint32 npc_num, bool keeping = false);
// The picker's answer for "Spectate" (give the companion up).
constexpr int friend_pick_spectate = -4;
static int  Select_friend_actor(const std::vector<uint32>& roster, bool offer_watch = false);
static void Friend_mode_send_roster(int player);

// Creatures (monsters without an NPC number) are known to guests by a
// number the host gives them; see the creature sync section.
static uint32 Friend_creature_id(const Actor* actor) {
	const auto* creature = dynamic_cast<const Monster_actor*>(actor);
	return creature ? creature->get_friend_net_id() : 0;
}

static Monster_actor* Friend_creature_by_id(uint32 wanted) {
	if (wanted == 0) {
		return nullptr;
	}
	for (Monster_actor* creature = Monster_actor::get_first_in_world(); creature;
			 creature = creature->get_next_in_world()) {
		if (creature->get_friend_net_id() == wanted) {
			return creature;
		}
	}
	return nullptr;
}

/*
 *  Statics:
 */
static bool   run_bg       = false;        // skip menu and run bg
static bool   run_si       = false;        // skip menu and run si
static bool   run_fov      = false;        // skip menu and run fov
static bool   run_ss       = false;        // skip menu and run ss
static bool   run_sib      = false;        // skip menu and run sib
static string arg_gamename = "default";    // cmdline arguments
static string arg_modname  = "default";    // cmdline arguments
static string arg_configfile;
static int    arg_buildmap     = -1;
static int    arg_mapnum       = -1;
static bool   arg_nomenu       = false;
static bool   arg_edit_mode    = false;    // Start up ExultStudio.
static bool   arg_write_xml    = false;    // Write out game's config. as XML.
static bool   arg_reset_video  = false;    // Resets the video setings.
static bool   arg_verify_files = false;    // Verify a game's files.
static bool   arg_friend_host  = false;
static string arg_friend_join;
static int    arg_friend_port = 1992;    // The year Ultima VII came out.
static bool friend_world_sent     = false;    // Host: the guest has our world, so keep it in step.
static string friend_player_name;    // Typed on Join (starts empty), or the Avatar's.
static string friend_join_password;    // Guest: typed on Join, never kept.
static Friend_mode_session friend_session;
static bool friend_host_dialogue_active = false;
// Guest: when the last conversation message came, and how long after it a
// move of the Avatar means the conversation's end was missed.
static uint32    friend_dialogue_event_at = 0;
constexpr uint32 friend_dialogue_stale_ms = 2000;
static int  friend_saved_attack_mode    = -1;    // The Avatar's, while targeting made it manual.
static std::vector<uint32> friend_sent_party;    // Party last sent to guests.
// Grace period before a companion left beyond the leash returns to the Avatar.
static constexpr uint32 friend_leash_grace_ms  = 5000;
// Guests beyond one per companion who may join to watch.
static constexpr int friend_max_spectators = 4;

// Host: the item a guest has picked up.  It is out of the world (for the
// host and everyone else) until the guest drops it or puts it back.
struct Friend_held_item {
	Game_object_shared obj;
	Game_object_weak   owner;    // Container it came from, if any.
	Tile_coord         tile;     // Or where it lay on the map.
	int                spot = -1;    // Equipment slot it came from.
};

// Host: one connected guest, by player number.
struct Friend_guest {
	std::string      name;
	int              actor = -1;    // Its companion's NPC number, or -1 (watching).
	Tile_coord       last_state{-1, -1, -1};    // Companion position last sent.
	int              last_frame      = -1;
	uint32           leash_return_at = 0;    // Ticks to bring it back, or 0.
	bool             roster_sent     = false;
	bool             journal_open    = false;    // Its journal is open.
	bool             journal_open_sent = false;  // Last "someone writing" sent.
	Friend_held_item held;
	int              attacker = -1;    // Companion fighting for it.
	Game_object_weak attack_foe;
	bool             following = false;    // The party's AI drives its companion.
	bool             menu_following = false;    // ...only while the guest is in a menu.
	uint32           move_seq  = 0;        // Number of its last step handled.
	uint32           speech_at = 0;        // Ticks its last few lines (guest_speech) began.
	int              speech_count = 0;     // Lines since then.
};
static std::map<int, Friend_guest> friend_guests;

// Host: a guest that drops keeps its companion for a while.  The party's AI
// drives it meanwhile, nobody else may pick it, and the same player name
// reconnecting gets it straight back.
static constexpr uint32 friend_rejoin_hold_ms = 3 * 60 * 1000;
struct Friend_rejoin_hold {
	int    actor;
	uint32 until;    // Ticks.
};
static std::map<std::string, Friend_rejoin_hold> friend_rejoin_holds;    // By player name.

static Friend_guest* Friend_guest_of(int player) {
	const auto found = friend_guests.find(player);
	return found == friend_guests.end() ? nullptr : &found->second;
}

// Host: the guest controlling this companion, if any.
static const Friend_guest* Friend_guest_with_actor(const Actor* actor) {
	for (const auto& [player, guest] : friend_guests) {
		if (actor && guest.actor >= 0 && guest.actor == actor->get_npc_num()) {
			return &guest;
		}
	}
	return nullptr;
}

// Guest: every player in the session (from the host's player list).
struct Friend_player {
	std::string name;
	int         actor     = -1;    // NPC number, or -1 (spectating).
	bool        following = false;    // The party's AI drives its companion.
};
static std::map<int, Friend_player> friend_players;
static std::vector<unsigned char>   friend_player_list_sent;    // Host.

// Guest: the player controlling this actor, by the host's list.
static std::string Friend_player_with_actor(const Actor* actor) {
	for (const auto& [player, entry] : friend_players) {
		if (actor && entry.actor >= 0 && entry.actor == actor->get_npc_num()) {
			return entry.name;
		}
	}
	return std::string();
}
static bool friend_chat_active = false;
static std::string friend_chat_text;
static bool friend_chat_slash_typed = false;    // "/" opened it with "/" in it: drop the key's own text.

// The actor this machine's player speaks through, or null while spectating.
static Actor* Friend_mode_local_speaker() {
	if (friend_session.mode() == Friend_mode_session::Mode::guest) {
		return gwin->has_network_friend_control() ? gwin->get_controlled_actor() : nullptr;
	}
	return gwin->get_main_actor();
}

// Resolve the speaker of incoming chat.  The host trusts only its own
// assignment for the sending guest; guests trust the host's NPC number.
static Actor* Friend_mode_remote_speaker(uint32 claimed, int player) {
	if (friend_session.mode() == Friend_mode_session::Mode::host) {
		const Friend_guest* guest = Friend_guest_of(player);
		return guest && guest->actor >= 0 ? gwin->get_npc(guest->actor) : nullptr;
	}
	return claimed == Friend_mode_session::chat_spectator ? nullptr : gwin->get_npc(static_cast<int>(claimed));
}

// A player's name for chat: the host knows its guests; guests use the list.
static std::string Friend_mode_player_name(int player) {
	if (friend_session.mode() == Friend_mode_session::Mode::host) {
		return friend_session.player_name(player);
	}
	const auto found = friend_players.find(player);
	return found != friend_players.end() ? found->second.name : friend_session.player_name(player);
}

// Chat log: the last few lines of player chat, whispers and session
// notices, bottom left, each fading after a while.  L hides or shows it.
// Kept to these, so it never fills up.
struct Friend_log_line {
	std::string text;
	uint32      time;
	bool        whisper;            // Shown in purple.
	// What a line is, for the next of its kind to replace it ("target", the
	// pick's notice; "lead"; "mode"; "switch" plus the player's name):
	// never by its words, which a translation changes.
	std::string kind = {};
};

// Takes the lines of 'kind' out of 'lines'; true if any were.
static bool Friend_drop_kind(std::deque<Friend_log_line>& lines, const std::string& kind) {
	const size_t before = lines.size();
	lines.erase(std::remove_if(lines.begin(), lines.end(),
						[&kind](const Friend_log_line& line) {
							return line.kind == kind;
						}),
			lines.end());
	return lines.size() != before;
}
static std::deque<Friend_log_line> friend_chat_log;
static bool                        friend_chat_log_hidden  = false;
static bool                        friend_chat_log_changed = false;    // Its layer needs repainting.
static constexpr std::size_t       friend_chat_log_lines   = 6;
static constexpr uint32            friend_chat_log_ms      = 20000;

// Notices (and spectator chat or whispers while the log is hidden) near the
// top of the view, centred, for a few seconds each.
static std::deque<Friend_log_line> friend_notices;
static bool                        friend_notices_changed = false;
static constexpr std::size_t       friend_notice_lines    = 3;
static constexpr uint32            friend_notice_ms       = 4000;

static void Friend_mode_top_line(const std::string& text, bool whisper = false, const std::string& kind = {}) {
	if (!kind.empty()) {
		Friend_drop_kind(friend_notices, kind);
	}
	friend_notices.push_back({text, static_cast<uint32>(SDL_GetTicks()), whisper, kind});
	while (friend_notices.size() > friend_notice_lines) {
		friend_notices.pop_front();
	}
	friend_notices_changed = true;
}

static void Friend_mode_log(const std::string& text, bool whisper = false, const std::string& kind = {}) {
	if (!kind.empty()) {
		Friend_drop_kind(friend_chat_log, kind);
	}
	friend_chat_log.push_back({text, static_cast<uint32>(SDL_GetTicks()), whisper, kind});
	while (friend_chat_log.size() > friend_chat_log_lines) {
		friend_chat_log.pop_front();
	}
	friend_chat_log_changed = true;
}

// Emotes, Ultima Online style: "/wave" in the chat line.  The host poses
// the speaker's actor (guests' requests come as chat) and everyone sees
// "*waves*" over it, and "Marc waves." in the log.  Quick gestures end by
// themselves; kneeling and sitting last until the actor moves.
struct Friend_emote {
	const char* command;    // Typed, and sent to the host: never translated.
	unsigned    text;       // Message over the actor ("*waves*").
	unsigned    log;        // Message for the log, with the name ("%s waves.").
	int         frame;
	uint32      ms;    // How long the pose lasts, or 0 until it moves.
};
static const Friend_emote friend_emotes[] = {
		{"/wave", qotc_msg_chat_emotes + 0, qotc_msg_chat_emotes + 1, Actor::raise1_frame, 1200},
		{"/bow", qotc_msg_chat_emotes + 2, qotc_msg_chat_emotes + 3, Actor::bow_frame, 1500},
		{"/point", qotc_msg_chat_emotes + 4, qotc_msg_chat_emotes + 5, Actor::reach1_frame, 1500},
		{"/cheer", qotc_msg_chat_emotes + 6, qotc_msg_chat_emotes + 7, Actor::up_frame, 1500},
		{"/kneel", qotc_msg_chat_emotes + 8, qotc_msg_chat_emotes + 9, Actor::kneel_frame, 0},
		{"/sit", qotc_msg_chat_emotes + 10, qotc_msg_chat_emotes + 11, Actor::sit_frame, 0},
};

static const Friend_emote* Friend_find_emote(const std::string& command) {
	for (const Friend_emote& emote : friend_emotes) {
		if (command == emote.command) {
			return &emote;
		}
	}
	return nullptr;
}

static void Friend_mode_show_chat(Actor* speaker, const std::string& sender, const std::string& text) {
	if (text.empty()) {
		return;
	}
	const std::string who   = sender.empty() ? std::string(Qotc_msg(qm::spectator)) : sender;
	std::string       line  = Qotc_msg(qm::chat_says, {who, text});
	std::string       shown = text;
	// An emote comes as its command ("/wave"), never translated: each player
	// shows it in their own language ("*waves*", "Marc waves.").
	for (const Friend_emote& emote : friend_emotes) {
		if (text == emote.command) {
			line  = Qotc_msg(emote.log, who);
			shown = Qotc_msg(emote.text);
		}
	}
	Friend_mode_log(line);
	// Not over the speaker while the Avatar is in a conversation: it would
	// sit on top of the conversation.  The log has it.
	const bool in_dialogue = friend_host_dialogue_active || gwin->is_network_dialogue_paused();
	if (speaker && !in_dialogue) {
		gwin->get_effects()->add_chat_text(shown.c_str(), speaker);
	} else if (friend_chat_log_hidden) {
		// Spectators have no body: with the log hidden, near the top.
		Friend_mode_top_line(line);
	}
}

// A whisper only the two players see: in the log (or near the top while
// the log is hidden).
static void Friend_mode_show_whisper(const std::string& line) {
	Friend_mode_log(line, true);
	if (friend_chat_log_hidden) {
		Friend_mode_top_line(line, true);
	}
}

// Session status shown near the top of the view, like spectator chat.
static void Friend_mode_notice(const std::string& text, const std::string& kind = {}) {
	cout << "Friend Mode: " << text << endl;
	Friend_mode_top_line(text, false, kind);
}

// Who one leads: replaces the last such notice, so switching through the
// party shows only where it ended (2026-11-25: each switch added a line).
static void Friend_mode_lead_notice(const std::string& text) {
	Friend_mode_notice(text, "lead");
}

// A session notice (joins, leaves, companion changes): in the chat log, or
// near the top while the log is hidden; not both.  "Marc switches to Iolo"
// replaces Marc's last switch or entry (2026-11-29: each switch added a
// line, filling the log), by the note's number, not its words.
static void Friend_mode_session_notice(const Qotc_note& note) {
	const std::string text = note.text();
	if (text.empty()) {
		return;
	}
	cout << "Friend Mode: " << text << endl;
	std::string kind;
	if ((note.msg == qm::switches_to || note.msg == qm::enters_as) && !note.names.empty()) {
		kind = "switch " + note.names[0];
		const bool in_log     = Friend_drop_kind(friend_chat_log, kind);
		const bool in_notices = Friend_drop_kind(friend_notices, kind);
		if (in_log || in_notices) {
			friend_chat_log_changed = true;
			friend_notices_changed  = true;
		}
	}
	if (friend_chat_log_hidden) {
		Friend_mode_top_line(text, false, kind);
	} else {
		Friend_mode_log(text, false, kind);
	}
}

// Host: a notice every player sees, except 'except' (a newcomer has its
// own welcome).  Sent as a note: each player reads it in their own
// language.
static void Friend_mode_announce(const Qotc_note& note, int except = -1) {
	Friend_mode_session_notice(note);
	if (friend_session.connected()) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::notice, Qotc_note_bytes(note),
				Friend_mode_session::everyone, except);
	}
}

// A worn Ring of Regeneration crumbles (its script, 1 in 100 per heal):
// everyone is told whose.
void Friend_ring_crumbles(Game_object* ring) {
	if (!GAME_BG || !ring || ring->get_shapenum() != 298 || Friend_mode_is_guest()) {
		return;
	}
	Actor* wearer = ring->get_owner() ? ring->get_outermost()->as_actor() : nullptr;
	if (!wearer) {
		return;
	}
	Friend_mode_announce(Qotc_note(qm::ring_crumbles, {wearer->get_name()}));
}

static std::string Friend_mode_actor_name(int npc_num) {
	Actor* actor = gwin->get_npc(npc_num);
	return actor ? actor->get_name() : std::string(Qotc_msg(qm::a_companion));
}

struct Friend_emote_pose {
	int    npc;
	int    frame;    // The frame set, with direction.
	uint32 until;
};
static std::vector<Friend_emote_pose> friend_emote_poses;    // Quick gestures to end.

static void Friend_mode_show_chat(Actor* speaker, const std::string& sender, const std::string& text);

// Typed text for chat and the player name: letters a keyboard sends as UTF-8
// (ł, é) go through the font map (font_map.txt, a translation's patch copy
// too) to what the font draws them as, so a translation that keeps its
// letters in ASCII slots gets them typed.  What's left must be printable
// ASCII, as the network takes no other (2026-12-06).
static void Friend_typed_text(std::string& into, const char* typed, std::size_t limit) {
	std::string text = typed;
	translate_usecode_text(text);
	for (const char ch : text) {
		if (into.size() >= limit) {
			break;
		}
		if (static_cast<unsigned char>(ch) >= 32 && static_cast<unsigned char>(ch) < 127) {
			into.push_back(ch);
		}
	}
}

// Pose 'actor' for an emote; a quick gesture ends by itself.
static void Friend_mode_pose(Actor* actor, const Friend_emote& emote) {
	const int frame = actor->get_dir_framenum(emote.frame);
	actor->change_frame(frame);
	if (emote.ms > 0) {
		friend_emote_poses.push_back({actor->get_npc_num(), frame, static_cast<uint32>(SDL_GetTicks()) + emote.ms});
	}
}

// Host: pose 'actor' for 'player' and tell everyone.
static void Friend_mode_emote(Actor* actor, int player, const Friend_emote& emote) {
	Friend_mode_pose(actor, emote);
	Friend_mode_show_chat(actor, friend_session.player_name(player), emote.command);
	if (friend_session.connected()) {
		friend_session.send_chat(static_cast<uint32>(actor->get_npc_num()), player, emote.command);
	}
}

// The player a whisper is for: the longest known name that 'rest' starts
// with (names may have spaces), not counting case.  'message' gets the rest.
static int Friend_mode_find_player(const std::string& rest, std::string& message) {
	std::vector<std::pair<int, std::string>> known;
	if (friend_session.mode() == Friend_mode_session::Mode::host) {
		for (const auto& [player, guest] : friend_guests) {
			known.emplace_back(player, guest.name);
		}
	} else {
		for (const auto& [player, entry] : friend_players) {
			if (player != friend_session.local_player()) {
				known.emplace_back(player, entry.name);
			}
		}
	}
	auto lower = [](std::string text) {
		std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {
			return static_cast<char>(std::tolower(c));
		});
		return text;
	};
	const std::string wanted = lower(rest);
	int               best   = -1;
	std::size_t       length = 0;
	for (const auto& [player, name] : known) {
		const std::string key = lower(name);
		if (!key.empty() && key.size() > length && wanted.compare(0, key.size(), key) == 0
			&& (wanted.size() == key.size() || wanted[key.size()] == ' ')) {
			best   = player;
			length = key.size();
		}
	}
	message = best < 0 ? std::string() : rest.substr(std::min(rest.size(), length + 1));
	return best;
}

static std::string Friend_mode_player_name(int player);
static Actor*      Friend_mode_local_speaker();
static void        Friend_mode_show_whisper(const std::string& line);

// Enter in the chat line: chat, or a command (/w name text, emotes).
static void Friend_mode_send_chat_line(const std::string& line) {
	Actor*     speaker = Friend_mode_local_speaker();
	const bool host    = friend_session.mode() == Friend_mode_session::Mode::host;
	const auto npc = speaker ? static_cast<uint32>(speaker->get_npc_num()) : Friend_mode_session::chat_spectator;
	if (line.empty() || line[0] != '/') {
		Friend_mode_show_chat(speaker, friend_player_name, line);
		friend_session.send_chat(npc, friend_session.local_player(), line);
		return;
	}
	const std::size_t space = line.find(' ');
	std::string       command = line.substr(0, space);
	std::transform(command.begin(), command.end(), command.begin(), [](unsigned char c) {
		return static_cast<char>(std::tolower(c));
	});
	const std::string rest = space == std::string::npos ? std::string() : line.substr(space + 1);
	if (command == "/w" || command == "/whisper") {
		std::string message;
		const int   target = Friend_mode_find_player(rest, message);
		if (target < 0 || message.empty()) {
			Friend_mode_show_whisper(Qotc_msg(qm::whisper_to_whom));
			return;
		}
		Friend_mode_show_whisper(Qotc_msg(qm::whisper_to, {Friend_mode_player_name(target), message}));
		if (host) {
			friend_session.send_whisper(target, npc, Friend_mode_session::host_player, message, target);
		} else {
			friend_session.send_whisper(target, npc, friend_session.local_player(), message);
		}
		return;
	}
	const Friend_emote* emote = Friend_find_emote(command);
	if (!emote) {
		Friend_mode_show_whisper(Qotc_msg(qm::chat_help));
	} else if (!speaker) {
		Friend_mode_show_whisper(Qotc_msg(qm::spectators_cant_emote));
	} else if (host) {
		Friend_mode_emote(speaker, Friend_mode_session::host_player, *emote);
	} else {
		friend_session.send_chat(npc, friend_session.local_player(), command);    // The host poses us.
	}
}

// Tab in the chat line: complete the word being typed to a player's name
// (or, after "/", a command).  Tab again goes to the next match.
static std::string friend_complete_base;      // Text before the word.
static std::string friend_complete_prefix;    // What was typed of it.
static std::string friend_complete_result;    // The line after the last Tab.
static std::size_t friend_complete_index = 0;

static void Friend_mode_complete_chat(std::string& text) {
	if (text != friend_complete_result || friend_complete_result.empty()) {
		// A new completion: the word after the last space.
		const std::size_t start = text.rfind(' ') == std::string::npos ? 0 : text.rfind(' ') + 1;
		friend_complete_base   = text.substr(0, start);
		friend_complete_prefix = text.substr(start);
		friend_complete_index  = 0;
	} else {
		++friend_complete_index;    // The next match.
	}
	std::vector<std::string> names;
	if (!friend_complete_prefix.empty() && friend_complete_prefix[0] == '/') {
		names = {"/w"};
		for (const Friend_emote& emote : friend_emotes) {
			names.emplace_back(emote.command);
		}
	} else if (friend_session.mode() == Friend_mode_session::Mode::host) {
		for (const auto& [player, guest] : friend_guests) {
			names.push_back(guest.name);
		}
	} else {
		for (const auto& [player, entry] : friend_players) {
			if (player != friend_session.local_player()) {
				names.push_back(entry.name);
			}
		}
	}
	auto lower = [](std::string word) {
		std::transform(word.begin(), word.end(), word.begin(), [](unsigned char c) {
			return static_cast<char>(std::tolower(c));
		});
		return word;
	};
	const std::string        typed = lower(friend_complete_prefix);
	std::vector<std::string> matches;
	for (const std::string& name : names) {
		if (!name.empty() && lower(name).compare(0, typed.size(), typed) == 0) {
			matches.push_back(name);
		}
	}
	if (matches.empty()) {
		Mouse::mouse()->flash_shape(Mouse::redx);
		friend_complete_result.clear();
		return;
	}
	text = friend_complete_base + matches[friend_complete_index % matches.size()] + ' ';
	if (text.size() > 80) {
		text.resize(80);
	}
	friend_complete_result = text;
}

// Every frame: quick gestures go back to standing.
static void Friend_mode_end_emotes() {
	const uint32 now = static_cast<uint32>(SDL_GetTicks());
	for (auto it = friend_emote_poses.begin(); it != friend_emote_poses.end();) {
		if (static_cast<sint32>(now - it->until) < 0) {
			++it;
			continue;
		}
		Actor* actor = gwin->get_npc(it->npc);
		if (actor && actor->get_framenum() == it->frame) {    // Still posing.
			actor->change_frame(actor->get_dir_framenum(Actor::standing));
		}
		it = friend_emote_poses.erase(it);
	}
}

// Guest leash state, shown locally from the synced Avatar position.
enum class Friend_leash_zone { near, straying, beyond };
static Friend_leash_zone friend_leash_zone = Friend_leash_zone::near;

// While straying, an arrow at the screen edge points back to the Avatar.
// An arrow at the screen edge from 'from' toward 'to'.
static void Friend_mode_paint_arrow(const Tile_coord& from, const Tile_coord& to);

static void Friend_mode_paint_leash_arrow() {
	if ((friend_session.mode() != Friend_mode_session::Mode::guest && !Friend_mode_led_companion())
		|| friend_leash_zone == Friend_leash_zone::near) {
		return;
	}
	Actor*      actor  = gwin->get_controlled_actor();
	Main_actor* avatar = gwin->get_main_actor();
	if (!actor || actor == avatar) {
		return;
	}
	Friend_mode_paint_arrow(actor->get_tile(), avatar->get_tile());
}

static void Friend_mode_paint_arrow(const Tile_coord& from, const Tile_coord& to) {
	const int        dx   = to.tx - from.tx;
	const int        dy   = to.ty - from.ty;
	if (dx == 0 && dy == 0) {
		return;
	}
	Mouse*       mouse = Mouse::mouse();
	Shape_frame* arrow = mouse->get_pointer_frame(mouse->get_long_arrow(Get_direction(-dy, dx)));
	if (!arrow) {
		return;
	}
	// Walk from the screen centre toward the Avatar until near the edge.
	const int   w      = gwin->get_width();
	const int   h      = gwin->get_height();
	const int   margin = 16;
	const float len    = std::sqrt(static_cast<float>(dx * dx + dy * dy));
	const float ux     = dx / len;
	const float uy     = dy / len;
	const float sx     = ux != 0 ? (w / 2 - margin) / std::abs(ux) : 1e9f;
	const float sy     = uy != 0 ? (h / 2 - margin) / std::abs(uy) : 1e9f;
	const float scale  = std::min(sx, sy);
	const int   x      = w / 2 + static_cast<int>(ux * scale);
	const int   y      = h / 2 + static_cast<int>(uy * scale);
	Image_buffer8* buffer = gwin->get_win()->get_ib8();
	arrow->paint_rle(buffer, x, y);
	gwin->set_painted();
}

// Each player's minimap color: a few clear ones from the palette, by player
// number.
static int Friend_player_color(int player) {
	static const int rgb[][3] = {{63, 12, 12}, {15, 30, 63}, {63, 58, 10}, {15, 58, 15},
			{58, 15, 58}, {10, 58, 58}, {63, 35, 5}, {63, 63, 63}};
	const auto&      c        = rgb[(player + 7) % 8];
	return gwin->get_pal()->find_color(c[0], c[1], c[2]);
}

static std::string Friend_mode_hold_button_label();

int Friend_mode_controller_color(const Actor* actor) {
	if (!actor || !Friend_mode_in_session()) {
		return -1;
	}
	const int npc_num = actor->get_npc_num();
	if (friend_session.mode() == Friend_mode_session::Mode::guest) {
		for (const auto& [player, entry] : friend_players) {
			if (entry.actor >= 0 && entry.actor == npc_num) {
				return Friend_player_color(player);
			}
		}
		return -1;
	}
	const Actor* led = Friend_mode_led_companion();
	if (actor == (led ? led : static_cast<const Actor*>(gwin->get_main_actor()))) {
		return Friend_player_color(Friend_mode_session::host_player);
	}
	for (const auto& [player, guest] : friend_guests) {
		if (guest.actor >= 0 && guest.actor == npc_num) {
			return Friend_player_color(player);
		}
	}
	return -1;
}

// Where every player is, for the corner minimap: the Avatar, and each
// player's companion (just the Avatar in single player).
static void Friend_mode_paint_maps() {
	if (Friend_mode_hud_hidden()) {
		Friend_map_hide();
		return;
	}
	std::vector<Friend_map_dot> dots;
	auto add = [&](Actor* actor, int player) {
		if (!actor || actor->get_map() != gwin->get_main_actor()->get_map()) {
			return;
		}
		dots.push_back({actor->get_tile(), Friend_player_color(player)});
	};
	if (friend_session.mode() == Friend_mode_session::Mode::guest) {
		for (const auto& [player, entry] : friend_players) {
			add(entry.actor >= 0 ? gwin->get_npc(entry.actor) : nullptr, player);
		}
	} else {
		Actor* led = Friend_mode_led_companion();
		add(led ? led : static_cast<Actor*>(gwin->get_main_actor()), Friend_mode_session::host_player);
		for (const auto& [player, guest] : friend_guests) {
			add(guest.actor >= 0 ? gwin->get_npc(guest.actor) : nullptr, player);
		}
	}
	// Sailing within reach of a dock or shore: Dock, under the other.
	Friend_map_paint(dots, {Friend_mode_hold_button_label(), Friend_dock_ready() ? Qotc_msg(qm::button_dock) : std::string()});
}

static void Friend_mode_update_leash_zone(Actor* actor) {
	// Walking along a line crossed it again and again, and the notices
	// stacked (2026-11-14): back out of a zone takes 2 tiles more, and each
	// notice comes at most once each 10 seconds.
	constexpr int    slack  = 2;
	constexpr uint32 gap_ms = 10000;
	static uint32    straying_said_at = 0;
	static uint32    beyond_said_at   = 0;
	Friend_leash_zone zone = Friend_leash_zone::near;
	if (actor && actor != gwin->get_main_actor()) {
		const int dist  = gwin->friend_leash_distance(actor->get_tile());
		const int max   = Game_window::friend_leash_max_tiles - (friend_leash_zone == Friend_leash_zone::beyond ? slack : 0);
		const int warn  = Game_window::friend_leash_warn_tiles - (friend_leash_zone != Friend_leash_zone::near ? slack : 0);
		if (dist > max) {
			zone = Friend_leash_zone::beyond;
		} else if (dist > warn) {
			zone = Friend_leash_zone::straying;
		}
	}
	if (zone != friend_leash_zone) {
		const uint32 now = SDL_GetTicks();
		if (zone == Friend_leash_zone::straying && friend_leash_zone == Friend_leash_zone::near
			&& (straying_said_at == 0 || now - straying_said_at >= gap_ms)) {
			straying_said_at = now;
			gwin->get_effects()->add_chat_text(Qotc_msg(qm::straying), actor);
		} else if (zone == Friend_leash_zone::beyond && (beyond_said_at == 0 || now - beyond_said_at >= gap_ms)) {
			beyond_said_at = now;
			gwin->get_effects()->add_chat_text(Qotc_msg(qm::avatar_needs_you), actor);
		}
		gwin->set_all_dirty();
		friend_leash_zone = zone;
	}
}

void Friend_mode_note_object_change(Game_object* object, int old_shape, int old_frame) {
	if (!object || friend_session.mode() != Friend_mode_session::Mode::host || !friend_session.connected()
		|| !object->get_chunk() || object->get_owner() || object->as_actor()) {
		return;
	}
	const Tile_coord t = object->get_tile();
	friend_session.send_object_change(
			t.tx, t.ty, t.tz, old_shape, object->get_shapenum(), old_frame, object->get_framenum());
}

bool Friend_mode_guest_usable_shape(int shape) {
	if (!GAME_BG) {
		return false;    // Serpent Isle shapes not reviewed yet; doors only.
	}
	switch (shape) {
	case 290:    // Closed shutters.
	case 291:
	case 322:    // Open shutters.
	case 372:
	case 336:    // Light source / lit light source.
	case 338:
	case 435:    // Lit sconce / sconce.
	case 481:
	case 657:    // Curtains.
	case 678:
	case 828:    // Secret walls: double-click slides them open (quality 0).
	case 845:
	case 787:    // Lever.
	case 788:    // Switch.
	case 949:    // Winches (Trinsic, 2026-10-31).
	case 950:
	case 252:    // Grandfather clocks: say the time.
	case 695:
	case 889:    // Lamp post (unlit).
	case 526:    // Lit lamp (a lit lamp post swaps to this shape).
	case 743:    // The fair's strength tester (2026-11-08): its script walks
				 // the user there and tests the user's strength (-356, which
				 // is the guest's companion while the host runs it for them).
	// 2026-11-12: instruments and the like whose scripts only play a tune.
	// The host plays it for the guest, and the host's music reaches everyone.
	case 689:    // Harpsichord.
	case 690:    // Xylophone.
	case 745:    // Harp.
	case 267:    // The mysterious craft: its tune.
	case 888:    // The ferry's horn: frame 1 also calls the Ferryman (the
				 // host's camera stays put: Friend_mode_walker_is_guest).
	case 410:    // Mining machine (2026-11-25): makes ore beside it from
				 // the conveyer belt (411) within 10 tiles; nothing else
				 // (its close_gumps is skipped run for a guest).
	case 258:    // Keg and cask (2026-11-29): their scripts (0x628, 0x629)
	case 434:    // pour a puddle beside them, or fill a bucket set there.
	case 873:    // Chair (2026-11-12): the host sits the guest's companion
				 // alone (Friend_mode_use_object_for_guest), not the script,
				 // which sits the whole party too.
		return true;
	default:
		return false;
	}
}

void Friend_mode_request_object_use(Game_object* object) {
	if (!object || friend_session.mode() != Friend_mode_session::Mode::guest || !friend_session.connected()) {
		return;
	}
	const Tile_coord t = object->get_tile();
	friend_session.send_door_use(t.tx, t.ty, t.tz, object->get_shapenum(), object->get_framenum());
}

// Find a world object at exactly this tile with this shape (and frame, if
// not c_any_framenum).
static Game_object* Friend_find_object(const Tile_coord& tile, int shape, int frame) {
	Game_object_vector found;
	Game_object::find_nearby(found, tile, shape, 1, 0xb0, c_any_qual, frame);
	for (Game_object* obj : found) {
		if (obj->get_tile() == tile && !obj->get_owner()) {
			return obj;
		}
	}
	return nullptr;
}

// Find a world object at this tile: the given shape first, then (for doors,
// which swap shape when opened: 270/376 <-> 432/433) any door shape.
static Game_object* Friend_find_door(const Tile_coord& tile, int shape, int frame) {
	if (Game_object* obj = Friend_find_object(tile, shape, frame)) {
		return obj;
	}
	if (Game_object* obj = Friend_find_object(tile, shape, c_any_framenum)) {
		return obj;
	}
	Game_object_vector found;
	Game_object::find_nearby(found, tile, c_any_shapenum, 1, 0xb0);
	for (Game_object* obj : found) {
		if (obj->get_tile() == tile && !obj->get_owner() && obj->get_info().is_door()) {
			return obj;
		}
	}
	return Game_object::find_door(tile);
}

// Apply a host shape/frame change to a guest's copy of a world object.
static void Friend_apply_object_change(Game_object* obj, int shape, int frame) {
	// Lighting is refigured only by a full paint, as Usecode does.
	const bool was_light = obj->get_info().is_light_source();
	if (obj->get_shapenum() != shape) {
		Map_chunk* chunk = obj->get_chunk();
		if (chunk) {
			const Game_object_shared keep = obj->shared_from_this();
			gwin->add_dirty(obj);
			chunk->remove(obj);    // Re-add so the chunk cache updates.
			obj->set_shape(shape, frame);
			chunk->add(obj);
			gwin->add_dirty(obj);
		}
	}
	if (obj->get_framenum() != frame) {
		obj->change_frame(frame);
	}
	if (was_light != obj->get_info().is_light_source()) {
		gwin->paint();
	}
}

static Actor* friend_usecode_walker = nullptr;

Actor* Friend_mode_usecode_walker() {
	return friend_usecode_walker;
}

Game_object* Friend_mode_item_speaker(Game_object* obj) {
	if (!obj || !Friend_mode_in_session()) {
		return obj;
	}
	Game_object* outer = obj->get_outermost();
	if (outer == obj || !outer->as_actor()) {
		return obj;
	}
	// The one a script runs for (a guest's companion on the host, our own
	// on a guest), else whoever this player controls.
	if (friend_usecode_walker) {
		return friend_usecode_walker;
	}
	Actor* own = gwin->get_controlled_actor();
	return own ? own : gwin->get_main_actor();
}

bool Friend_mode_walker_is_guest() {
	if (!friend_usecode_walker || friend_session.mode() != Friend_mode_session::Mode::host) {
		return false;
	}
	for (const auto& each : gwin->get_remote_friends()) {
		if (each.actor == friend_usecode_walker) {
			return true;
		}
	}
	return false;
}

// Host: a guest's item target its script didn't use at once (the bucket
// asks after a pause), kept for that companion's next click for a while.
static Game_object_weak friend_walker_click_target;
static Game_object_weak friend_walker_click_actor;
static uint32           friend_walker_click_until = 0;

Game_object* Friend_mode_walker_click(Actor* walker, bool& ask) {
	ask = !walker || !gwin->is_remote_friend(walker);
	const Game_object_shared target = friend_walker_click_target.lock();
	if (!target || friend_walker_click_actor.lock().get() != walker || SDL_GetTicks() > friend_walker_click_until) {
		return nullptr;
	}
	friend_walker_click_target.reset();
	return target.get();
}

Actor* Friend_mode_set_usecode_walker(Actor* actor) {
	Actor* before         = friend_usecode_walker;
	friend_usecode_walker = actor;
	return before;
}

Actor* Friend_mode_led_companion() {
	Actor* own = gwin->get_controlled_actor();
	if (Friend_mode_is_guest() || !own || own == gwin->get_main_actor() || gwin->has_network_friend_control()) {
		return nullptr;
	}
	return own;
}

static void Friend_mode_hold_swap(Actor* left, Actor* taken);
static void Friend_mode_lead_lost(Actor* was);
static void Friend_mode_hold_saving(bool before);

// A companion the host or a single player may lead: in the party, awake,
// able, and no guest's.
static bool Friend_mode_can_lead(const Actor* npc) {
	return npc && npc->is_in_party() && !npc->is_dead() && !npc->get_flag(Obj_flags::asleep)
		   && !npc->get_flag(Obj_flags::paralyzed) && !gwin->is_remote_friend(npc);
}

// The companion led last, to say why if it stops being led without
// Shift+Tab (it fell, left the party, was knocked out...).
static Game_object_weak friend_lead_watch;

// Lead 'target' (a companion; the Avatar, or null, to play the Avatar).
// The companion left goes back to the party (fighting, in combat mode).
// The party, the Avatar included, follows the one led
// (Game_window::get_party_leader); see docs/friend-mode/leading-companions.md.
static void Friend_mode_lead(Actor* target) {
	Main_actor* avatar  = gwin->get_main_actor();
	Actor*      current = gwin->get_controlled_actor();
	if (target == avatar) {
		target = nullptr;
	}
	if (target == current || (!target && current == avatar)) {
		return;    // Already.
	}
	Actor* left = current != avatar ? current : nullptr;
	if (left) {
		left->set_target(nullptr);
	}
	friend_lead_watch.reset();
	if (target && gwin->take_friend_mode_control(target->get_npc_num())) {
		friend_lead_watch = weak_from_obj(target);
		Friend_mode_lead_notice(Qotc_msg(qm::leading, target->get_npc_name()));
		// The Avatar follows the one led, as the party does (in combat it
		// fights as U7's party does, and follows again after).
		const int sched = avatar->get_schedule_type();
		if (sched != Schedule::combat && sched != Schedule::follow_avatar && !avatar->get_flag(Obj_flags::asleep)
			&& !Friend_mode_is_held(avatar)) {
			avatar->set_schedule_type(Schedule::follow_avatar);
		}
		gwin->get_leader_followers();
	} else {
		if (current != avatar) {
			gwin->release_friend_mode_control();
		}
		Friend_mode_lead_notice(Qotc_msg(qm::leading_avatar));
	}
	if (left && left != gwin->get_controlled_actor() && gwin->in_combat()
		&& left->get_schedule_type() == Schedule::follow_avatar) {
		left->set_schedule_type(Schedule::combat);    // Back into the fight.
	}
	Actor* now_played = gwin->get_controlled_actor();
	Friend_mode_hold_swap(left ? left : (now_played != avatar ? static_cast<Actor*>(avatar) : nullptr), now_played);
	// Taken while the party held, it was given back 'wait': it follows.
	if (left && left != now_played && !Friend_mode_is_held(left) && !gwin->is_remote_friend(left)
		&& left->get_schedule_type() == Schedule::wait) {
		left->set_schedule_type(gwin->in_combat() ? Schedule::combat : Schedule::follow_avatar);
	}
	gwin->set_all_dirty();
}

// Shift+Tab, on the host and in single player: lead the next companion in
// the party that may be led, or the Avatar after the last.
static void Friend_mode_lead_next() {
	Party_manager*      party = gwin->get_party_man();
	std::vector<Actor*> order;
	for (int i = 0; i < party->get_count(); ++i) {
		Actor* npc = gwin->get_npc(party->get_member(i));
		if (Friend_mode_can_lead(npc)) {
			order.push_back(npc);
		}
	}
	if (order.empty()) {
		Friend_mode_notice(Qotc_msg(qm::no_one_to_lead));
		return;
	}
	const auto at   = std::find(order.begin(), order.end(), gwin->get_controlled_actor());
	const auto next = at == order.end() ? order.begin() : at + 1;
	Friend_mode_lead(next == order.end() ? nullptr : *next);
}

static void Friend_mode_guest_request_companion(int wanted);

// Shift+click at (x, y), game coordinates: on a face in Exult's status bars
// (Face_stats), lead that one.  True if it was a face.
static bool Friend_mode_shift_click_face(int x, int y) {
	Gump_manager* gumps = gwin->get_gump_man();
	Gump*         gump  = gumps->find_gump(x, y);
	if (!dynamic_cast<Face_stats*>(gump)) {
		return false;
	}
	int gx = x;
	int gy = y;
	gumps->map_game_to_gump(gump, x, y, gx, gy);
	Container_game_object* found = gump->find_actor(gx, gy);
	Actor*                 actor = found ? found->as_actor() : nullptr;
	if (actor && Friend_mode_is_guest()) {
		// A guest: play that companion, if it is free (as Shift+Tab, asked
		// for by name).  Its own face and the Avatar's do nothing.
		if (friend_session.connected() && actor != gwin->get_main_actor() && actor != gwin->get_controlled_actor()) {
			Friend_mode_guest_request_companion(actor->get_npc_num());
		}
		return true;
	}
	return actor && Friend_mode_lead_actor(actor);
}

// Every frame: the companion led is no longer (Phase 1's safety check gave
// the Avatar back): say why.
static void Friend_mode_lead_watch_frame() {
	const Game_object_shared watched = friend_lead_watch.lock();
	Actor*                   was     = watched ? watched->as_actor() : nullptr;
	if (!was) {
		friend_lead_watch.reset();
		return;
	}
	if (Friend_mode_led_companion() == was) {
		return;
	}
	friend_lead_watch.reset();
	Friend_mode_lead_lost(was);
	const std::string name = was->get_npc_name();
	if (was->is_dead()) {
		Friend_mode_notice(Qotc_msg(qm::fallen_leading, name));
	} else if (!was->is_in_party()) {
		Friend_mode_notice(Qotc_msg(qm::left_leading, name));
	} else if (was->get_flag(Obj_flags::asleep) || was->get_flag(Obj_flags::paralyzed)) {
		Friend_mode_notice(Qotc_msg(qm::out_leading, name));
	}
}

// Someone speaks to the Avatar (a conversation's first face) while a
// companion is led: the Avatar takes over for it, and the companion is led
// again once the conversation is over.  Not for the companion's own talk
// with a merchant.
static Game_object_weak friend_lead_after_talk;

static void Friend_mode_lead_talk_begins() {
	Actor* led = Friend_mode_led_companion();
	if (!led || gwin->get_usecode()->get_friend_shopper()) {
		return;
	}
	friend_lead_after_talk = weak_from_obj(led);
	Friend_mode_lead(nullptr);
}

static void Friend_mode_lead_talk_ends() {
	if (gwin->get_usecode()->in_usecode()) {
		return;
	}
	const Game_object_shared obj = friend_lead_after_talk.lock();
	friend_lead_after_talk.reset();
	Actor* again = obj ? obj->as_actor() : nullptr;
	if (again && Friend_mode_can_lead(again) && gwin->get_controlled_actor() == gwin->get_main_actor()) {
		Friend_mode_lead(again);
	}
}

void Friend_mode_lead_cycle() {
	if (!Friend_mode_is_guest()) {
		Friend_mode_lead_next();
	}
}

bool Friend_mode_lead_actor(Actor* target) {
	if (Friend_mode_is_guest() || !target) {
		return false;
	}
	if (target != gwin->get_main_actor() && !Friend_mode_can_lead(target)) {
		Friend_mode_notice(Qotc_msg(gwin->is_remote_friend(target) ? qm::lead_another_players : qm::cant_lead,
				target->get_npc_name()));
		return true;
	}
	Friend_mode_lead(target);
	return true;
}

void Friend_mode_lead_use_object(Game_object* obj, Actor* actor) {
	friend_usecode_walker = actor;
	if (obj->get_info().is_door()) {
		const int savequal = obj->get_quality();
		obj->set_quality(0);
		obj->activate();
		obj->set_quality(savequal);
	} else {
		obj->activate();
	}
	friend_usecode_walker = nullptr;
}

// Host: use a door or other guest-usable object for a guest.  Doors are
// toggled the way NPCs do it (quality zeroed so only the door's own toggle
// runs, not story Usecode); shutters, lamps and the like are activated.
static void Friend_mode_use_object_for_guest(const Friend_mode_session::Object_frame_event& request, Actor* actor) {
	const Tile_coord tile(request.tx, request.ty, request.tz);
	Game_object*     obj = Friend_find_door(tile, request.shape, request.old_frame);
	if (!obj || !actor) {
		cout << "Friend Mode: refused object use (nothing at " << tile.tx << ',' << tile.ty << ')' << endl;
		return;
	}
	const bool door = obj->get_info().is_door();
	if (!door && !Friend_mode_guest_usable_shape(obj->get_shapenum())) {
		cout << "Friend Mode: refused object use (shape " << obj->get_shapenum() << " not allowed)" << endl;
		return;
	}
	if (door && obj->get_framenum() % 4 >= 2) {
		cout << "Friend Mode: refused door use (locked)" << endl;
		return;
	}
	// Same reach rule as the guest's double-click (and the Avatar's).
	if (!Fast_pathfinder_client::is_grabable(actor, obj)) {
		cout << "Friend Mode: refused object use (out of reach)" << endl;
		return;
	}
	if (GAME_BG && obj->get_shapenum() == 873) {
		// A chair: just this companion sits (as sit_down does).  Its next
		// step stands it up (the move requests).
		if (Sit_schedule::is_occupied(obj, actor)) {
			gwin->get_effects()->add_text(Qotc_msg(qm::taken), obj);
			cout << "Friend Mode: refused chair (taken)" << endl;
			return;
		}
		if (actor->get_schedule_type() == Schedule::combat) {
			cout << "Friend Mode: refused chair (fighting)" << endl;
			return;
		}
		actor->set_schedule_type(Schedule::sit, std::make_unique<Sit_schedule>(actor, obj));
		cout << "Friend Mode: " << actor->get_name() << " sits for guest at " << tile.tx << ',' << tile.ty << endl;
		return;
	}
	friend_usecode_walker = actor;
	if (door) {
		const int savequal = obj->get_quality();
		obj->set_quality(0);
		obj->activate();
		obj->set_quality(savequal);
	} else {
		obj->activate();
	}
	friend_usecode_walker = nullptr;
	cout << "Friend Mode: used shape " << obj->get_shapenum() << " for guest at " << tile.tx << ',' << tile.ty << endl;
}

// The host's test keys (F9: gather the companions, Ctrl+F9: the test kit,
// Shift+F9 / Shift+F8: creatures; F8: the second group; Alt+F8: the
// vehicles), only in a build
// made with FRIEND_TEST_KEYS defined (e.g. CPPFLAGS=-DFRIEND_TEST_KEYS):
// release builds have neither the keys nor this code (2026-10-26).
#ifdef FRIEND_TEST_KEYS

// Host debug aid (F9): build a Friend Mode test kit around the Avatar with
// one of each object guests can use, plus containers with items.  Black
// Gate shapes.  Spawn before a guest joins: new objects are not synced yet,
// but they are part of the world a joining guest downloads.
static Game_object_shared Friend_test_kit_create(int shape, int frame) {
	const Shape_info&        info = ShapeID::get_info(shape);
	const Game_object_shared obj  = gwin->get_map()->create_ireg_object(info, shape, frame, 0, 0, 0);
	obj->set_flag(Obj_flags::okay_to_take);
	return obj;
}

static bool Friend_test_kit_place(int shape, int frame, int dx, int dy, Game_object_shared* placed = nullptr) {
	// Skip shapes or frames this game's data doesn't have; using them crashes.
	Shapes_vga_file& shapes = Shape_manager::get_instance()->get_shapes();
	if (shape < 0 || shape >= shapes.get_num_shapes() || frame >= shapes.get_num_frames(shape)) {
		cerr << "Friend Mode: no test shape " << shape << " frame " << frame << " in this game" << endl;
		return false;
	}
	const Tile_coord avatar = gwin->get_main_actor()->get_tile();
	const Tile_coord want(avatar.tx + dx, avatar.ty + dy, avatar.tz);
	const Tile_coord pos = Map_chunk::find_spot(want, 3, shape, frame, 1);
	if (pos.tx < 0) {
		cerr << "Friend Mode: no room for test shape " << shape << endl;
		return false;
	}
	const Game_object_shared obj = Friend_test_kit_create(shape, frame);
	obj->move(pos);
	if (placed) {
		*placed = obj;
	}
	return true;
}

static void Friend_test_kit_fill(
		const Game_object_shared& container_obj, int shape, int frame, int quantity, int quality = -1) {
	Container_game_object* container = container_obj ? container_obj->as_container() : nullptr;
	Shapes_vga_file&       shapes    = Shape_manager::get_instance()->get_shapes();
	if (!container || shape >= shapes.get_num_shapes() || frame >= shapes.get_num_frames(shape)) {
		return;
	}
	const Game_object_shared item = Friend_test_kit_create(shape, frame);
	if (quality >= 0) {
		item->set_quality(quality);
	}
	if (quantity > 1) {
		item->modify_quantity(quantity - 1);
	}
	container->add(item.get(), true);
}

// A pair of linked teleporter pads: a 4x4 carpet with a party-footpad
// teleport egg (shape 275 frame 5, auto-reset) under every tile, each
// sending you to just south of the other pad.
static void Friend_test_kit_teleporters(int dx1, int dy1, int dx2, int dy2) {
	constexpr int      pad_shape = 190;    // Carpet, 4x4 and flat.
	Game_object_shared pads[2];
	if (!Friend_test_kit_place(pad_shape, 0, dx1, dy1, &pads[0])
		|| !Friend_test_kit_place(pad_shape, 0, dx2, dy2, &pads[1])) {
		return;
	}
	const Shape_info& info   = ShapeID::get_info(pad_shape);
	const int         xtiles = info.get_3d_xtiles(0);
	const int         ytiles = info.get_3d_ytiles(0);
	// Type teleport, criteria party_footpad, auto-reset.
	const unsigned short itype = Egg_object::teleport | (Egg_object::party_footpad << 4) | (1 << 15);
	for (int i = 0; i < 2; ++i) {
		pads[i]->clear_flag(Obj_flags::okay_to_take);
		const Tile_coord pad   = pads[i]->get_tile();    // Lower-right corner.
		const Tile_coord other = pads[1 - i]->get_tile();
		const Tile_coord dest(other.tx - xtiles / 2, other.ty + 2, other.tz);
		const int        schunk = (dest.ty / c_tiles_per_schunk) * 12 + dest.tx / c_tiles_per_schunk;
		const int        data1  = 255 | (schunk << 8);    // 255: jump to coordinates.
		const int        data2  = (dest.tx % c_tiles_per_schunk) | ((dest.ty % c_tiles_per_schunk) << 8);
		for (int x = 0; x < xtiles; ++x) {
			for (int y = 0; y < ytiles; ++y) {
				const Egg_object_shared egg = Egg_object::create_egg(
						false, 275, 5, 0, 0, 0, itype, 100, static_cast<short>(data1), static_cast<short>(data2),
						static_cast<short>(dest.tz));
				egg->move(pad.tx - x, pad.ty - y, pad.tz);
			}
		}
	}
}

static void Friend_mode_spawn_test_kit() {
	if (!GAME_BG) {
		Friend_mode_notice("The test kit uses Black Gate shapes");
		return;
	}
	Friend_test_kit_place(270, 0, -6, -4);    // Vertical door.
	Friend_test_kit_place(376, 0, -2, -6);    // Horizontal door.
	Friend_test_kit_place(290, 0, 3, -6);     // Closed shutters.
	Friend_test_kit_place(889, 0, 7, -4);     // Lamp post.
	Friend_test_kit_place(481, 0, 7, 0);      // Sconce.
	Friend_test_kit_place(336, 0, 7, 3);      // Light source.
	Friend_test_kit_place(787, 0, -7, 0);     // Lever.
	// Other door styles and portcullises, in a row to the south.
	Friend_test_kit_place(270, 8, -10, 10);     // Vertical door, style 2.
	Friend_test_kit_place(270, 16, -7, 10);     // Vertical door, style 3.
	Friend_test_kit_place(376, 8, -4, 10);      // Horizontal door, style 2.
	Friend_test_kit_place(376, 16, -1, 10);     // Horizontal door, style 3.
	Friend_test_kit_place(271, 0, 5, 10);       // Portcullis.
	Friend_test_kit_place(935, 0, 9, 10);       // Portcullis door.
	// Secret walls: these two wall shapes swap into each other when
	// double-clicked (Usecode 0x33C/0x34D -> 0x81F/0x820), quality 0.
	Friend_test_kit_place(828, 0, -6, 13);
	Friend_test_kit_place(845, 0, 0, 13);
	Game_object_shared chest;
	if (Friend_test_kit_place(800, 0, -4, 5, &chest)) {
		Friend_test_kit_fill(chest, 377, 0, 1);      // Food.
		Friend_test_kit_fill(chest, 644, 0, 25);     // Gold coins.
		Friend_test_kit_fill(chest, 616, 0, 1);      // Bottle.
		Friend_test_kit_fill(chest, 595, 0, 1);      // Torch.
		Friend_test_kit_fill(chest, 641, 0, 1);      // Key.
	}
	Game_object_shared bag;
	if (Friend_test_kit_place(802, 0, 2, 5, &bag)) {
		Friend_test_kit_fill(bag, 377, 0, 2);    // Food.
	}
	// Keys open the lock with the same quality; lockpicks may open either.
	constexpr int chest_lock = 77;
	constexpr int door_lock  = 78;
	Game_object_shared locked_chest;
	if (Friend_test_kit_place(522, 0, -9, 5, &locked_chest)) {    // Locked chest.
		locked_chest->set_quality(chest_lock);
		Friend_test_kit_fill(locked_chest, 644, 0, 50);    // Gold coins.
	}
	Game_object_shared picks_chest;
	if (Friend_test_kit_place(522, 0, -9, 8, &picks_chest)) {    // For lockpicks: no key.
		picks_chest->set_quality(79);
		Friend_test_kit_fill(picks_chest, 377, 0, 1);    // Food.
	}
	Game_object_shared locked_door;
	if (Friend_test_kit_place(270, 2, -10, -4, &locked_door)) {    // Locked vertical door.
		locked_door->set_quality(door_lock);
	}
	// Supplies: keys, lockpicks, potions (one of each kind) and food.
	Game_object_shared supplies;
	if (Friend_test_kit_place(802, 0, 5, 5, &supplies)) {
		Friend_test_kit_fill(supplies, 641, 0, 1, chest_lock);    // Key: locked chest.
		Friend_test_kit_fill(supplies, 641, 0, 1, door_lock);     // Key: locked door.
		Friend_test_kit_fill(supplies, 627, 0, 5);                // Lockpicks.
		Friend_test_kit_fill(supplies, 1100, 0, 1);               // Keyring (ours).
		for (int frame = 0; frame < 8; ++frame) {
			Friend_test_kit_fill(supplies, 340, frame, 1);    // Potions.
		}
		Friend_test_kit_fill(supplies, 377, 0, 3);    // Food.
		Friend_test_kit_fill(supplies, 823, 0, 1);    // Pigments.
		Friend_test_kit_fill(supplies, 823, 2, 1);    // Paint brush.
	}
	Friend_test_kit_place(837, 0, 10, 5);    // Easel, to paint on.
	// Magic gear, for the light it gives (2026-11-29).
	Game_object_shared magic;
	if (Friend_test_kit_place(802, 0, 8, 8, &magic)) {
		Friend_test_kit_fill(magic, 630, 0, 1, 20);    // Fire wand, 20 charges.
		Friend_test_kit_fill(magic, 629, 0, 1, 20);    // Lightning wand, 20 charges.
		Friend_test_kit_fill(magic, 588, 0, 1);    // Swamp boots.
		Friend_test_kit_fill(magic, 686, 0, 1);    // Magic leggings.
		Friend_test_kit_fill(magic, 666, 0, 1);    // Magic armor.
		Friend_test_kit_fill(magic, 383, 0, 1);    // Magic helm.
		Friend_test_kit_fill(magic, 835, 0, 1);    // Magic gauntlets.
		Friend_test_kit_fill(magic, 663, 0, 1);    // Magic shield.
		Friend_test_kit_fill(magic, 547, 0, 1);    // Magic sword.
		Friend_test_kit_fill(magic, 298, 0, 1);    // Ring of Regeneration (2026-12-12).
		Friend_test_kit_fill(magic, 298, 0, 1);    // And one for a guest.
	}
	// QOTC_TEST_CRUMBLE=1: a Ring of Regeneration crumbles at its first heal
	// (usecode/intrinsics.cc), so the party is hurt a little to need one.
	if (std::getenv("QOTC_TEST_CRUMBLE")) {
		Actor*    party[10];
		const int members = gwin->get_party(&party[0], 1);
		for (int i = 0; i < members; ++i) {
			if (party[i] && !party[i]->is_dead()) {
				party[i]->reduce_health(5, Weapon_data::normal_damage);
			}
		}
	}
	// Things merchants buy back (2026-12-12): weapons, armour and jewelry.
	Game_object_shared wares;
	if (Friend_test_kit_place(802, 0, -2, 8, &wares)) {
		Friend_test_kit_fill(wares, 599, 0, 1);    // Sword.
		Friend_test_kit_fill(wares, 599, 0, 1);    // Another.
		Friend_test_kit_fill(wares, 594, 0, 2);    // Daggers.
		Friend_test_kit_fill(wares, 569, 0, 1);    // Leather armour.
		Friend_test_kit_fill(wares, 640, 0, 1);    // Ring.
		Friend_test_kit_fill(wares, 955, 0, 1);    // Amulet.
	}
	// QOTC_TEST_SELL=55,59: those merchants come to the Avatar (55 buys
	// weapons and armour, 59 jewelry).
	if (const char* sellers = std::getenv("QOTC_TEST_SELL")) {
		Actor*      avatar = gwin->get_main_actor();
		int         step   = 0;
		const char* at     = sellers;
		while (avatar && *at) {
			char*        end      = nullptr;
			const long   num      = std::strtol(at, &end, 10);
			Actor* const merchant = end != at ? gwin->get_npc(num) : nullptr;
			if (merchant) {
				merchant->set_schedule_type(Schedule::wait);
				merchant->move(avatar->get_tile() + Tile_coord(2 + 2 * step++, -2, 0));
				cout << "Friend Mode: test merchant " << num << " brought to the Avatar" << endl;
			}
			at = end != at && *end ? end + 1 : at + std::strlen(at);
		}
	}
	// Bows, crossbows and their ammunition, for the ammo pickup (2026-11-30).
	Game_object_shared archery;
	if (Friend_test_kit_place(802, 0, -8, 8, &archery)) {
		Friend_test_kit_fill(archery, 597, 0, 1);      // Bow.
		Friend_test_kit_fill(archery, 597, 0, 1);      // A second bow.
		Friend_test_kit_fill(archery, 598, 0, 1);      // Crossbow.
		Friend_test_kit_fill(archery, 647, 0, 1);      // Triple crossbow.
		// A full stack and a few more of each, to ready and merge
		// (2026-12-12: a guest's stopped at 93 arrows and 75 bolts).
		Friend_test_kit_fill(archery, 722, 0, 100);    // Arrows.
		Friend_test_kit_fill(archery, 722, 0, 4);      // More arrows.
		Friend_test_kit_fill(archery, 556, 0, 20);     // Magic arrows.
		Friend_test_kit_fill(archery, 723, 0, 100);    // Bolts.
		Friend_test_kit_fill(archery, 723, 0, 4);      // More bolts.
	}
	// Every shield, to see each one carried (shield-in-world.md, 2026-11-30).
	Game_object_shared shields;
	if (Friend_test_kit_place(802, 0, 2, 8, &shields)) {
		for (const int shape : {543, 545, 572, 578, 609, 663}) {
			Friend_test_kit_fill(shields, shape, 0, 1);
		}
	}
	// Food and drink, for the eat and feed lists (2026-12-12: every bottle
	// is called "bottle", and each kind had a line of its own).
	Game_object_shared food;
	if (Friend_test_kit_place(802, 0, -4, 8, &food)) {
		for (int frame = 0; frame < 8; ++frame) {
			Friend_test_kit_fill(food, 616, frame, 1);    // Bottles.
		}
		Friend_test_kit_fill(food, 377, 0, 3);    // Food.
		Friend_test_kit_fill(food, 377, 0, 2);    // More of it.
		Friend_test_kit_fill(food, 377, 1, 2);    // Other food.
	}
	// Teleporter pads west and east of the Avatar.
	Friend_test_kit_teleporters(-11, 1, 14, 1);
	gwin->set_all_dirty();
	Friend_mode_notice("Friend Mode test kit placed");
}

static void Friend_test_kit_magic() {
	// Magic, for the Class System's spell bar, carried by the Avatar (U7
	// only counts a book and reagents one carries): a bag with 20 of each
	// reagent, every spell in the Avatar's spellbook (a new book in the bag
	// if it has none), and full mana, at least 8 (Time Stop's cost).  The
	// book still asks for the level of each spell's circle (the kit makes
	// the Avatar level 8).
	const Game_object_shared reagents = Friend_test_kit_create(802, 0);
	if (reagents && gwin->get_main_actor()->add(reagents.get(), true)) {
		for (int frame = 0; frame < 8; ++frame) {
			Friend_test_kit_fill(reagents, 842, frame, 20);    // Reagents.
		}
		Main_actor*        avatar = gwin->get_main_actor();
		Spellbook_object*  book   = nullptr;
		Game_object_vector owned;
		avatar->get_objects(owned, c_any_shapenum, c_any_qual, c_any_framenum);
		for (Game_object* obj : owned) {
			if (!book) {
				book = obj->as_spellbook();
			}
		}
		constexpr int book_shape = 761;
		if (!book && ShapeID::get_info(book_shape).get_shape_class() == Shape_info::spellbook) {
			const Game_object_shared made = Friend_test_kit_create(book_shape, 0);
			if (Container_game_object* bag = reagents->as_container()) {
				bag->add(made.get(), true);
				book = made->as_spellbook();
			}
		}
		if (book) {
			for (int spell = 0; spell < 9 * 8; ++spell) {    // A full book: nine circles of eight.
				book->add_spell(spell);
			}
		}
		if (avatar->get_property(Actor::magic) < 8) {
			avatar->set_property(Actor::magic, 8);
		}
		avatar->set_property(Actor::mana, avatar->get_property(Actor::magic));
	}
}

// The ranged weapon a companion's skills shoot with, in the weapon hand,
// with ammunition (60, readied): what was in the hand goes to the pack.
static void Friend_test_kit_arm(Actor* npc, int weapon_shape) {
	Shapes_vga_file& shapes = Shape_manager::get_instance()->get_shapes();
	if (weapon_shape < 0 || weapon_shape >= shapes.get_num_shapes()) {
		return;
	}
	int                points = 0;
	int                shape  = -1;
	Game_object*       held   = nullptr;
	const Weapon_info* winf   = npc->get_weapon(points, shape, held);
	if (!winf || shape != weapon_shape) {
		if (Game_object* current = npc->get_readied(lhand)) {
			const Game_object_shared keep = current->shared_from_this();
			npc->remove(current);
			npc->add(current, true);
		}
		const Game_object_shared weapon = Friend_test_kit_create(weapon_shape, 0);
		if (!npc->add_readied(weapon.get(), lhand, true, true)) {
			npc->add(weapon.get(), true);
		}
	}
	const Weapon_info* info = ShapeID::get_info(weapon_shape).get_weapon_info();
	const int          ammo = info ? info->get_ammo_consumed() : -1;
	if (ammo >= 0 && ammo < shapes.get_num_shapes() && npc->count_objects(ammo) < 20) {
		const Game_object_shared stack = Friend_test_kit_create(ammo, 0);
		stack->modify_quantity(59);
		npc->add(stack.get(), true);
	}
	npc->ready_ammo();
}

// Black Gate's sling, by its name (its number isn't in our lists).
static int Friend_test_kit_sling() {
	Shapes_vga_file& shapes = Shape_manager::get_instance()->get_shapes();
	for (int shape = 0; shape < shapes.get_num_shapes(); ++shape) {
		const char* name = get_item_name(shape);
		if (name && ShapeID::get_info(shape).get_weapon_info() && std::string(name) == "sling") {
			return shape;
		}
	}
	return -1;
}

// Test kit companions a player has: a guest's, one held for a guest who
// dropped, and the one the host leads.  Gathering leaves their schedules
// alone (setting follow on a guest's fought the guest's input) and never
// sends them away.
static bool Friend_test_kit_player_has(const Actor* npc) {
	if (gwin->is_remote_friend(npc) || npc == Friend_mode_led_companion()) {
		return true;
	}
	for (const auto& [name, hold] : friend_rejoin_holds) {
		if (hold.actor == npc->get_npc_num()) {
			return true;
		}
	}
	return false;
}

// Host debug aid (Alt+F8, Option on a Mac): a menu of Black Gate's
// vehicles as the game starts them (the ship in Britain's harbour, the
// cart by Britain, the flying carpet); the party goes to the one chosen,
// with the deed or title for it in the Avatar's pack, to try their Target
// System actions and riding them in co-op.
static void Friend_mode_visit_vehicle_menu() {
	if (!GAME_BG) {
		Friend_mode_notice("The vehicle tour uses Black Gate's map");
		return;
	}
	struct Vehicle {
		const char* name;
		Tile_coord  at;      // Where the party lands.
		int         owner;    // The part whose quality the deed matches (-1: none).
	};
	static const Vehicle vehicles[] = {
			{"the ship", Tile_coord(982, 1475, 0), 251},    // The lowered gangplank.
			{"the carriage", Tile_coord(906, 1562, 0), 796},
			{"the magic carpet", Tile_coord(625, 1050, 0), -1},
	};
	const int chosen = Controller_choose("Test vehicle", {"Ship", "Carriage", "Magic carpet"});
	if (chosen < 0 || chosen >= 3) {
		return;
	}
	const Vehicle& to = vehicles[chosen];
	gwin->teleport_party(to.at);
	Main_actor* avatar = gwin->get_main_actor();
	std::string note   = std::string("Took the party to ") + to.name;
	if (to.owner >= 0) {
		Game_object_vector parts;
		avatar->find_nearby(parts, to.owner, 30, 0);
		if (!parts.empty()) {
			const Game_object_shared deed = Friend_test_kit_create(797, 0);    // A scroll.
			deed->set_quality(parts.front()->get_quality());
			avatar->add(deed.get(), true);
			note += to.owner == 251 ? ", with its deed" : ", with its title";
		}
	}
	Friend_mode_notice(note);
}

// Host debug aid (Alt+F9, Option on a Mac): a menu of the game's weather,
// as a weather egg sets it, lasting until another is picked (Clear ends
// it).  The old weather goes first, so each choice is seen on its own.
// Guests follow it with the host's clock, as they do an egg's.  Fog is
// daytime only, as in the original (the clock clears it at night).
static void Friend_mode_weather_menu() {
	struct Weather {
		const char* label;
		int         num;    // As Egg_object::set_weather takes it.
	};
	static const Weather choices[] = {
			{"Fog", 4}, {"Rain storm", 2}, {"Snow", 1}, {"Overcast", 5}, {"Clouds", 6}, {"Clear", 0},
	};
	std::vector<std::string> labels;
	for (const auto& w : choices) {
		labels.emplace_back(w.label);
	}
	const int chosen = Controller_choose("Test weather", labels);
	if (chosen < 0 || chosen >= static_cast<int>(std::size(choices))) {
		return;
	}
	gwin->get_effects()->remove_weather_effects();
	Egg_object::set_weather(choices[chosen].num, 0, nullptr);
	const int hour = gwin->get_clock()->get_hour();
	if (choices[chosen].num == 4 && (hour < 6 || hour > 20)) {
		Friend_mode_notice("Fog only shows by day (6 am to 9 pm)");
	} else {
		Friend_mode_notice(std::string("Weather: ") + choices[chosen].label);
	}
}

// Host debug aid (F9 and F8, for the Class System): one group of
// companions stands by the Avatar and joins the party, at level 7 or more
// so all their skills are open; the Avatar at level 5 or more (Great
// Heal's circle), with the magic kit.  F9: Iolo, Shamino, Dupre, Jaana and
// Spark; F8: Sentri, Julia, Katrina and Tseramed.  The other group's
// companions leave the party first (as a script dismisses them, waiting
// where they stand), except those a player has; never more than seven
// companions, U7's party.  Party changes reach guests as always.  Ctrl+F9
// is the object kit, Shift+F9 a list of fights, Shift+F8 a rat, a wolf and a rabbit.
static void Friend_mode_gather_companions(bool second_group) {
	if (!GAME_BG) {
		Friend_mode_notice("The test kit uses Black Gate's companions");
		return;
	}
	static const std::vector<std::string> first  = {"Iolo", "Shamino", "Dupre", "Jaana", "Spark"};
	static const std::vector<std::string> second = {"Sentri", "Julia", "Katrina", "Tseramed"};
	const std::vector<std::string>&       group  = second_group ? second : first;
	const std::vector<std::string>&       others = second_group ? first : second;
	constexpr int                         party_max = 7;    // Companions, besides the Avatar.
	Main_actor*      avatar   = gwin->get_main_actor();
	Party_manager*   partyman = gwin->get_party_man();
	const Tile_coord at       = avatar->get_tile();
	constexpr int    level7   = 50 << 6;    // Level = 1 + log2(experience / 50).
	constexpr int    level8   = 50 << 7;    // The Avatar: every circle (Time Stop is the 8th).
	auto             find_npc = [](const std::string& name) -> Actor* {
		for (int i = 1; i < gwin->get_num_npcs(); ++i) {
			Actor* each = gwin->get_npc(i);
			if (each && each->get_npc_name() == name) {
				return each;
			}
		}
		return nullptr;
	};
	for (const std::string& name : others) {
		Actor* npc = find_npc(name);
		if (npc && npc->is_in_party() && !Friend_test_kit_player_has(npc) && partyman->remove_from_party(npc)) {
			npc->set_alignment(Actor::neutral);    // As the remove_from_party intrinsic.
			npc->set_schedule_type(Schedule::wait);
		}
	}
	int joined = 0;
	int full   = 0;
	for (const std::string& name : group) {
		Actor* npc = find_npc(name);
		if (!npc || npc->is_dead()) {
			continue;
		}
		if (!npc->is_in_party()) {
			if (partyman->get_count() >= party_max || !partyman->add_to_party(npc)) {
				++full;
				continue;
			}
			++joined;
		}
		if (!Friend_test_kit_player_has(npc)) {
			const Tile_coord spot = Map_chunk::find_spot(at, 4, npc);
			if (spot.tx >= 0 && npc->get_map() == avatar->get_map()) {
				npc->move(spot);
			}
			npc->set_schedule_type(gwin->in_combat() ? Schedule::combat : Schedule::follow_avatar);
		}
		// The weapons their skills shoot with.
		if (name == "Shamino" || name == "Tseramed") {
			Friend_test_kit_arm(npc, 597);    // Bow (and arrows).
		} else if (name == "Iolo") {
			Friend_test_kit_arm(npc, 598);    // Crossbow (and bolts).
		} else if (name == "Spark") {
			Friend_test_kit_arm(npc, Friend_test_kit_sling());
		}
		if (npc->get_property(Actor::exp) < level7) {
			npc->set_property(Actor::exp, level7);
		}
	}
	if (avatar->get_property(Actor::exp) < level8) {
		avatar->set_property(Actor::exp, level8);
	}
	Friend_test_kit_magic();
	gwin->set_all_dirty();
	Friend_mode_notice("Companions gathered (" + std::to_string(joined) + " joined"
					   + (full ? ", " + std::to_string(full) + " left out: the party is full" : std::string()) + ")");
}


// Host debug aid: creatures that appear after a guest joined, for creature
// sync, the Class System and combat.  Shift+F8: a rat, a wolf and a rabbit
// (the rabbit for peaceful picks).  Shift+F9: a list of fights, each for
// something to test (2026-11-06; battle orders, enemy tactics).  Found by
// name, so they work in either game; rows a few tiles north-east of the Avatar.
static std::vector<Game_object_weak> friend_test_foes;    // For "Clear them".

static int Friend_test_shape_named(const char* wanted) {
	Shapes_vga_file& shapes = Shape_manager::get_instance()->get_shapes();
	for (int shape = 150; shape < shapes.get_num_shapes(); ++shape) {
		const char* name = get_item_name(shape);
		if (name && std::strcmp(name, wanted) == 0 && ShapeID::get_info(shape).is_npc()) {
			return shape;
		}
	}
	return -1;
}

static Tile_coord Friend_test_spot(int shape, int index, int columns) {
	const Tile_coord avatar = gwin->get_main_actor()->get_tile();
	const Tile_coord want(avatar.tx + 5 + 3 * (index % columns), avatar.ty - 4 - 3 * (index / columns), avatar.tz);
	return Map_chunk::find_spot(want, 4, shape, 0, 1);
}

static void Friend_mode_spawn_test_creatures() {
	static const char* const tame[] = {"rat", "wolf", "rabbit"};
	int                      made   = 0;
	for (int i = 0; i < static_cast<int>(std::size(tame)); ++i) {
		const int shape = Friend_test_shape_named(tame[i]);
		if (shape >= 0) {
			const Tile_coord pos = Friend_test_spot(shape, i, 3);
			if (pos.tx >= 0) {
				Monster_actor::create(shape, pos);
				++made;
			}
		}
	}
	gwin->set_all_dirty();
	Friend_mode_notice(made ? "Test creatures placed" : "No test creatures in this game");
}

namespace {
struct Friend_test_foe {
	const char* name;
	int         count;
	int         weapon = -1;    // In place of its own gear (Black Gate shapes).
	int         ammo   = -1;
	bool        leader = false;    // Plainly the strongest, for morale.
};

struct Friend_test_fight {
	const char*                  label;
	bool                         hostile;
	std::vector<Friend_test_foe> foes;
	bool                         unaware = false;    // Standing, facing north: to sneak up behind.
};

constexpr int friend_test_bow      = 597;
constexpr int friend_test_arrows   = 722;
constexpr int friend_test_firebolt = 856;
}    // namespace

static const std::vector<Friend_test_fight>& Friend_test_fights() {
	static const std::vector<Friend_test_fight> fights = {
			{      "Wolf pack (spread out, never flee)", true,                                                 {{"wolf", 6}}},
			{      "Troll band (leader falls, they run)", true,                     {{"cyclops", 1, -1, -1, true}, {"troll", 5}}},
			{"Archers and mages (keep their distance)", true,
			 {{"fighter", 3, friend_test_bow, friend_test_arrows}, {"mage", 2, friend_test_firebolt}}},
			{    "Skeletons and slimes (never flee)", true,                              {{"skeleton", 3}, {"slime", 3}}},
			{                     "Mixed (tough fight)", true, {{"troll", 2}, {"headless", 2}, {"skeleton", 2}}},
			{ "Peaceful (Attack order, not hostile)", false,                {{"deer", 1}, {"rabbit", 1}, {"cow", 1}}},
			// 2026-11-09, positional damage: they face north, away from the
			// Avatar's side; walk round to the south of one and strike first.
			{"Unaware trolls (sneak up behind: back stab)", false, {{"troll", 3}}, true},
	};
	return fights;
}

static void Friend_test_arm(Actor* actor, const Friend_test_foe& foe) {
	Shapes_vga_file& shapes = Shape_manager::get_instance()->get_shapes();
	if (foe.weapon >= 0 && foe.weapon < shapes.get_num_shapes()) {
		actor->add(Friend_test_kit_create(foe.weapon, 0).get(), true);
	}
	if (foe.ammo >= 0 && foe.ammo < shapes.get_num_shapes()) {
		const Game_object_shared ammo = Friend_test_kit_create(foe.ammo, 0);
		ammo->modify_quantity(49);
		actor->add(ammo.get(), true);
	}
	actor->ready_best_weapon();
}

static void Friend_mode_spawn_test_fight(const Friend_test_fight& fight) {
	int made  = 0;
	int index = 0;
	for (const Friend_test_foe& foe : fight.foes) {
		const int shape = Friend_test_shape_named(foe.name);
		for (int i = 0; shape >= 0 && i < foe.count; ++i, ++index) {
			const Tile_coord pos = Friend_test_spot(shape, index, 4);
			if (pos.tx < 0) {
				continue;
			}
			const Game_object_shared obj
					= fight.hostile   ? Monster_actor::create(shape, pos, Schedule::combat, Actor::evil, true, foe.weapon < 0)
					  : fight.unaware ? Monster_actor::create(shape, pos, Schedule::wait, Actor::neutral, true, true)
									  : Monster_actor::create(shape, pos);
			Actor* actor = obj ? obj->as_actor() : nullptr;
			if (!actor) {
				continue;
			}
			if (foe.weapon >= 0) {
				Friend_test_arm(actor, foe);
			}
			if (fight.unaware) {
				actor->change_frame(actor->get_dir_framenum(north, Actor::standing));
			}
			if (foe.leader) {
				actor->set_property(Actor::strength, actor->get_property(Actor::strength) + 15);
				actor->set_property(Actor::health, actor->get_property(Actor::strength));
				actor->set_property(Actor::combat, actor->get_property(Actor::combat) + 10);
			}
			friend_test_foes.push_back(weak_from_obj(actor));
			++made;
		}
	}
	gwin->set_all_dirty();
	Friend_mode_notice(made ? std::to_string(made) + " test creatures placed" : "No such creatures in this game");
}

static void Friend_mode_test_fight_menu() {
	const auto&              fights = Friend_test_fights();
	std::vector<std::string> labels;
	for (const Friend_test_fight& fight : fights) {
		labels.emplace_back(fight.label);
	}
	labels.emplace_back("Clear them");
	const int chosen = Controller_choose("Test fight", labels);
	if (chosen >= 0 && chosen < static_cast<int>(fights.size())) {
		Friend_mode_spawn_test_fight(fights[chosen]);
	} else if (chosen == static_cast<int>(fights.size())) {
		for (const Game_object_weak& each : friend_test_foes) {
			if (const Game_object_shared obj = each.lock(); obj && obj->get_chunk()) {
				obj->remove_this();
			}
		}
		friend_test_foes.clear();
		gwin->set_all_dirty();
		Friend_mode_notice("Test creatures cleared");
	}
}

#endif    // FRIEND_TEST_KEYS

// ---- Item sync (world sync W3) ------------------------------------------
// The host fingerprints the movable objects (and container contents) in the
// map chunks around the players.  When a chunk changes, it sends that chunk's
// whole object list; the guest keeps exact matches, deletes the rest and
// creates what is missing.  This catches every change whatever caused it.

namespace {
constexpr uint32 friend_item_sync_ms      = 250;
constexpr int    friend_item_avatar_chunks = 3;    // Radius around the Avatar.
constexpr int    friend_item_guest_chunks  = 3;    // Radius around the guest (past the 40-tile target range).
constexpr int    friend_item_max_depth     = 8;    // Container nesting limit.

void Friend_put8(std::vector<unsigned char>& out, int value) {
	out.push_back(static_cast<unsigned char>(value & 0xff));
}

void Friend_put16(std::vector<unsigned char>& out, int value) {
	Friend_put8(out, value);
	Friend_put8(out, value >> 8);
}

// One object as sent: top-level objects carry their tile within the chunk.
struct Friend_item {
	int                        shape = 0, frame = 0, tx = 0, ty = 0, tz = 0, quality = 0, flags = 0;
	std::vector<Friend_item>   children;
	std::vector<unsigned char> bytes;    // Serialized form, for matching.
};

enum Friend_item_flags { friend_item_okay_to_take = 1, friend_item_invisible = 2 };
}    // namespace

// The vehicle under way (a ship, cart or the flying carpet): the host's
// moving barge; on a guest, the one the host said is moving.  Its parts move
// by the barge steps (Friend_mode_barge_pass), not item sync, which would
// resend whole chunks and delete and remake the parts on a guest
// (2026-11-01: the vehicle lagged and its riders snapped).
static Game_object_weak friend_guest_barge;
// Host: the vehicle guests are told is under way; once it stops, still
// until it has been still a moment (friend_barge_settle_at), as the flying
// carpet lands after it stops (2026-11-21: guests' carpet stayed in the
// air, its parts brought down by item sync but not the carpet itself).
static Game_object_weak friend_sent_barge;
static uint32           friend_barge_settle_at = 0;    // Ticks; 0: under way.
// Host: true for the item pass just before a vehicle's start goes out, which
// still counts its parts (see Friend_mode_barge_pass).
static bool friend_item_pass_with_barge = false;

static Barge_object* Friend_riding_barge() {
	if (friend_session.mode() == Friend_mode_session::Mode::guest) {
		const Game_object_shared barge = friend_guest_barge.lock();
		return barge ? barge->as_barge() : nullptr;
	}
	if (friend_item_pass_with_barge) {
		return nullptr;
	}
	if (Barge_object* moving = gwin->get_moving_barge()) {
		return moving;
	}
	const Game_object_shared settling = friend_sent_barge.lock();
	return settling ? settling->as_barge() : nullptr;
}

// A world object that item sync covers: movable (ireg), not an actor, egg or
// barge, nor part of a vehicle under way.  Fields (fire, poison, sleep,
// caltrops, campfires) and mirrors are eggs to the engine but things players
// see, made by monster eggs, traps and spells, so they are covered.
static bool Friend_item_synced(Game_object* obj) {
	if (!obj || obj->as_actor() || obj->as_barge() || !dynamic_cast<Ireg_game_object*>(obj)) {
		return false;
	}
	if (const Egg_object* egg = obj->as_egg(); egg && egg->get_type() < Egg_object::fire_field) {
		return false;
	}
	Barge_object* riding = Friend_riding_barge();
	return !riding || !riding->is_grouped_member(obj);
}

// The frame item sync sends: an animated object (a lit lamp post, a
// fountain) cycles its frames on each machine by itself, so it counts as
// the first frame of its cycle.  Otherwise its chunk would be resent at
// every pass.
static int Friend_item_frame(Game_object* obj) {
	const int frame  = obj->get_framenum();
	const int frames = obj->get_num_frames();
	if (!obj->get_info().is_animated() || frames <= 1) {
		return frame;
	}
	const int rotated = frame & (1 << 5);
	const int plain   = frame & ~(1 << 5);
	const int count   = obj->get_info().get_animation_info_safe(obj->get_shapenum(), frames)->get_frame_count();
	const int cycle   = count < 0 || count >= frames ? frames : count;
	return (plain - plain % cycle) | rotated;
}

static void Friend_put_item(std::vector<unsigned char>& out, Game_object* obj, bool top, int depth) {
	Friend_put16(out, obj->get_shapenum());
	Friend_put8(out, Friend_item_frame(obj));
	if (top) {
		Friend_put8(out, obj->get_tx());
		Friend_put8(out, obj->get_ty());
		Friend_put8(out, obj->get_lift());
	}
	Friend_put8(out, obj->get_quality());    // Also the count for stackables.
	Friend_put8(out, (obj->get_flag(Obj_flags::okay_to_take) ? friend_item_okay_to_take : 0)
							 | (obj->get_flag(Obj_flags::invisible) ? friend_item_invisible : 0));
	std::vector<std::vector<unsigned char>> children;
	Container_game_object* container = obj->as_container();
	if (container && depth < friend_item_max_depth) {
		Object_iterator next(container->get_objects());
		while (Game_object* child = next.get_next()) {
			children.emplace_back();
			Friend_put_item(children.back(), child, false, depth + 1);
		}
		// Order inside a container doesn't matter for matching.
		std::sort(children.begin(), children.end());
	}
	Friend_put16(out, static_cast<int>(children.size()));
	for (const auto& child : children) {
		out.insert(out.end(), child.begin(), child.end());
	}
}

// Serialized top-level objects of a chunk, sorted.
static std::vector<std::vector<unsigned char>> Friend_chunk_items(Map_chunk* chunk) {
	std::vector<std::vector<unsigned char>> items;
	Object_iterator                         next(chunk->get_objects());
	while (Game_object* obj = next.get_next()) {
		if (Friend_item_synced(obj)) {
			items.emplace_back();
			Friend_put_item(items.back(), obj, true, 0);
		}
	}
	std::sort(items.begin(), items.end());
	return items;
}

static uint64 Friend_hash_items(const std::vector<std::vector<unsigned char>>& items) {
	uint64 hash = 1469598103934665603ULL;    // FNV-1a.
	for (const auto& item : items) {
		for (unsigned char byte : item) {
			hash = (hash ^ byte) * 1099511628211ULL;
		}
		hash = (hash ^ 0xffU) * 1099511628211ULL;
	}
	return hash;
}

static std::unordered_map<int, uint64> friend_chunk_hashes;
static uint32                          friend_next_item_sync = 0;

// The map chunks (keys cy * c_num_chunks + cx) near the players that the
// host keeps guests in step with: items and creatures.
static std::unordered_set<int> Friend_sync_chunks() {
	Main_actor* avatar = gwin->get_main_actor();
	std::unordered_set<int> chunks;
	auto                    add_around = [&](Actor* actor, int radius) {
        if (!actor || actor->get_map() != avatar->get_map()) {
            return;
        }
        const int acx = actor->get_cx();
        const int acy = actor->get_cy();
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                const int cx = (acx + dx + c_num_chunks) % c_num_chunks;
                const int cy = (acy + dy + c_num_chunks) % c_num_chunks;
                chunks.insert(cy * c_num_chunks + cx);
            }
        }
	};
	if (!avatar) {
		return chunks;
	}
	add_around(avatar, friend_item_avatar_chunks);
	for (const auto& each : gwin->get_remote_friends()) {
		add_around(each.actor, friend_item_guest_chunks);
	}
	return chunks;
}

// Host: fingerprint chunks near the players; send the ones that changed.
// With send false, only record the current state (right after the guest
// downloads the world, both sides match).
static void Friend_mode_item_pass(bool send) {
	Game_map*   map    = gwin->get_map();
	Main_actor* avatar = gwin->get_main_actor();
	if (!map || !avatar) {
		return;
	}
	const std::unordered_set<int> chunks = Friend_sync_chunks();
	for (int key : chunks) {
		const int cx = key % c_num_chunks;
		const int cy = key / c_num_chunks;
		if (!map->is_chunk_read(cx, cy)) {
			continue;
		}
		Map_chunk* chunk = map->get_chunk_unsafe(cx, cy);
		if (!chunk) {
			continue;
		}
		const auto   items = Friend_chunk_items(chunk);
		const uint64 hash  = Friend_hash_items(items);
		auto         found = friend_chunk_hashes.find(key);
		if (found == friend_chunk_hashes.end()) {
			// First sight: unchanged since the guest's copy was made.
			friend_chunk_hashes[key] = hash;
			continue;
		}
		if (found->second == hash) {
			continue;
		}
		found->second = hash;
		if (!send) {
			continue;
		}
		std::vector<unsigned char> payload;
		Friend_put16(payload, cx);
		Friend_put16(payload, cy);
		Friend_put16(payload, static_cast<int>(items.size()));
		for (const auto& item : items) {
			payload.insert(payload.end(), item.begin(), item.end());
		}
		friend_session.send_blob(Friend_mode_session::Blob_kind::chunk_objects, payload);
		cout << "Friend Mode: sent chunk " << cx << ',' << cy << " (" << items.size() << " objects)" << endl;
	}
}

// Parse one object; returns false on malformed data.
static bool Friend_read_item(
		const std::vector<unsigned char>& data, std::size_t& pos, bool top, int depth, Friend_item& item) {
	const std::size_t start  = pos;
	// shape(2) frame(1) [tx ty tz](3) quality(1) flags(1), then count(2).
	const std::size_t needed = top ? 8 : 5;
	if (depth > friend_item_max_depth || pos + needed + 2 > data.size()) {
		return false;
	}
	auto get8  = [&]() { return static_cast<int>(data[pos++]); };
	auto get16 = [&]() {
		const int lo = get8();
		return lo | (get8() << 8);
	};
	item.shape = get16();
	item.frame = get8();
	if (top) {
		item.tx = get8();
		item.ty = get8();
		item.tz = get8();
	}
	item.quality   = get8();
	item.flags     = get8();
	const int count = get16();
	for (int i = 0; i < count; ++i) {
		item.children.emplace_back();
		if (!Friend_read_item(data, pos, false, depth + 1, item.children.back())) {
			return false;
		}
	}
	item.bytes.assign(data.begin() + start, data.begin() + pos);
	return true;
}

static Game_object_shared Friend_create_item(const Friend_item& item) {
	Shapes_vga_file& shapes = Shape_manager::get_instance()->get_shapes();
	if (item.shape >= shapes.get_num_shapes()) {
		return nullptr;
	}
	const Game_object_shared obj = gwin->get_map()->create_ireg_object(
			ShapeID::get_info(item.shape), item.shape, item.frame, 0, 0, 0);
	obj->set_quality(item.quality);
	if (item.flags & friend_item_okay_to_take) {
		obj->set_flag(Obj_flags::okay_to_take);
	} else {
		obj->clear_flag(Obj_flags::okay_to_take);
	}
	if (item.flags & friend_item_invisible) {
		obj->set_flag(Obj_flags::invisible);
	}
	if (Container_game_object* container = obj->as_container()) {
		for (const Friend_item& child : item.children) {
			if (Game_object_shared made = Friend_create_item(child)) {
				container->add(made.get(), true);
			}
		}
	}
	return obj;
}

// Delete an object and its contents without spilling them, closing any
// window open on it first.
static void Friend_delete_item(Game_object* obj) {
	Gump_manager* gumps = gwin->get_gump_man();
	while (Gump* gump = gumps->find_gump(obj, c_any_shapenum)) {
		gumps->close_gump(gump);
	}
	if (Container_game_object* container = obj->as_container()) {
		std::vector<Game_object*> contents;
		{    // The iterator ends before anything is deleted.
			Object_iterator next(container->get_objects());
			while (Game_object* child = next.get_next()) {
				contents.push_back(child);
			}
		}
		for (Game_object* child : contents) {
			Friend_delete_item(child);
		}
	}
	obj->remove_this();
}

// The same object as 'item', ignoring contents (and, at top level, on the
// same tile)?
static bool Friend_same_object(Game_object* obj, const Friend_item& item, bool top) {
	const int flags = (obj->get_flag(Obj_flags::okay_to_take) ? friend_item_okay_to_take : 0)
					  | (obj->get_flag(Obj_flags::invisible) ? friend_item_invisible : 0);
	if (obj->get_shapenum() != item.shape || obj->get_framenum() != item.frame || obj->get_quality() != item.quality
		|| flags != item.flags) {
		return false;
	}
	return !top || (obj->get_tx() == item.tx && obj->get_ty() == item.ty && obj->get_lift() == item.tz);
}

// Make a container's contents match 'wanted' in place: keep exact matches,
// reconcile nested containers that are the same object, delete the rest and
// create what is missing.  Open windows on kept containers stay open.
static void Friend_reconcile_contents(Container_game_object* container, const std::vector<Friend_item>& wanted, int depth) {
	std::vector<std::pair<Game_object*, std::vector<unsigned char>>> current;
	{    // The iterator ends before the container changes.
		Object_iterator next(container->get_objects());
		while (Game_object* child = next.get_next()) {
			current.emplace_back(child, std::vector<unsigned char>());
			Friend_put_item(current.back().second, child, false, depth);
		}
	}
	std::vector<bool> kept(current.size(), false);
	std::vector<bool> done(wanted.size(), false);
	for (std::size_t w = 0; w < wanted.size(); ++w) {    // Exact matches.
		for (std::size_t i = 0; i < current.size(); ++i) {
			if (!kept[i] && current[i].second == wanted[w].bytes) {
				kept[i] = done[w] = true;
				break;
			}
		}
	}
	for (std::size_t w = 0; w < wanted.size(); ++w) {    // Same container, new contents.
		for (std::size_t i = 0; !done[w] && i < current.size(); ++i) {
			Container_game_object* inner = current[i].first->as_container();
			if (!kept[i] && inner && Friend_same_object(current[i].first, wanted[w], false)) {
				Friend_reconcile_contents(inner, wanted[w].children, depth + 1);
				kept[i] = done[w] = true;
			}
		}
	}
	for (std::size_t i = 0; i < current.size(); ++i) {
		if (!kept[i]) {
			Friend_delete_item(current[i].first);
		}
	}
	for (std::size_t w = 0; w < wanted.size(); ++w) {
		if (!done[w]) {
			if (Game_object_shared made = Friend_create_item(wanted[w])) {
				container->add(made.get(), true);
			}
		}
	}
}

// Guest: make a chunk's movable objects match the host's list.
// Host: the vehicle under way, each step: started (1), stepped (2: from,
// to, facing) or stopped (3), as barge_step blobs.  A guest moves its own
// copy the same way, carrying whoever is aboard, so the riders' positions
// from the host land where the vehicle already is.
enum Friend_barge_step : unsigned char { friend_barge_start = 1, friend_barge_step = 2, friend_barge_stop = 3 };
static Tile_coord       friend_sent_barge_at;
static int              friend_sent_barge_dir = -1;

static void Friend_send_barge(unsigned char kind, const Tile_coord& from, const Tile_coord& to, int dir) {
	if (kind != friend_barge_step) {    // Steps come every frame.
		cout << "Friend Mode: barge " << (kind == friend_barge_start ? "started" : "stopped") << " at " << to.tx << ','
			 << to.ty << ',' << to.tz << endl;
	}
	std::vector<unsigned char> payload{kind};
	for (const Tile_coord& t : {from, to}) {
		Friend_put16(payload, t.tx);
		Friend_put16(payload, t.ty);
		Friend_put8(payload, t.tz);
	}
	Friend_put8(payload, dir);
	friend_session.send_blob(Friend_mode_session::Blob_kind::barge_step, payload);
}

static void Friend_mode_barge_pass() {
	constexpr uint32         settle_ms = 1500;    // Still this long after it stops: stopped.
	Barge_object*            barge     = gwin->get_moving_barge();
	const Game_object_shared was       = friend_sent_barge.lock();
	const uint32             now       = SDL_GetTicks();
	if (Barge_object* old = was ? was->as_barge() : nullptr) {
		const Tile_coord at = old->get_tile();
		if (at != friend_sent_barge_at || old->get_dir() != friend_sent_barge_dir) {
			Friend_send_barge(friend_barge_step, friend_sent_barge_at, at, old->get_dir());
			friend_sent_barge_at  = at;
			friend_sent_barge_dir = old->get_dir();
			if (friend_barge_settle_at) {
				friend_barge_settle_at = now + settle_ms;    // Still landing.
			}
		}
		if (old == barge) {
			friend_barge_settle_at = 0;    // Under way (again).
		} else {
			if (!friend_barge_settle_at) {
				friend_barge_settle_at = now + settle_ms;
			}
			// Another vehicle starting, or this one still a while: stopped.
			if (barge || now >= friend_barge_settle_at) {
				Friend_send_barge(friend_barge_stop, at, at, old->get_dir());
				friend_sent_barge.reset();
				friend_barge_settle_at = 0;
			}
		}
	} else {
		friend_barge_settle_at = 0;
	}
	if (barge && barge != friend_sent_barge.lock().get()) {
		// The script that sets sail also raises the gangplank: a new shape
		// (sent at once) and a move onto the deck, which item sync would
		// leave out from here on.  So one last pass with the vehicle's parts
		// first, or a guest keeps the plank where it was, off the deck, and
		// then deletes it as gone (2026-12-12).
		friend_item_pass_with_barge = true;
		Friend_mode_item_pass(true);
		friend_item_pass_with_barge = false;
		friend_sent_barge     = weak_from_obj(barge);
		friend_sent_barge_at  = barge->get_tile();
		friend_sent_barge_dir = barge->get_dir();
		Friend_send_barge(friend_barge_start, friend_sent_barge_at, friend_sent_barge_at, friend_sent_barge_dir);
	}
}

// Host: a ship slides to land its gangplank (frienddock.cc) with its sails
// furled, so it is not the moving barge.  Guests are told it starts, and
// it counts as stopping: its steps go out as it moves, and its stop once
// it has been still a moment.
void Friend_mode_barge_nudged(Barge_object* barge) {
	if (!barge || friend_session.mode() != Friend_mode_session::Mode::host || !friend_session.connected()
		|| !friend_world_sent || friend_sent_barge.lock().get() == barge) {
		return;
	}
	friend_item_pass_with_barge = true;    // Its parts as they are, first.
	Friend_mode_item_pass(true);
	friend_item_pass_with_barge = false;
	friend_sent_barge      = weak_from_obj(barge);
	friend_sent_barge_at   = barge->get_tile();
	friend_sent_barge_dir  = barge->get_dir();
	friend_barge_settle_at = SDL_GetTicks() + 1500;
	Friend_send_barge(friend_barge_start, friend_sent_barge_at, friend_sent_barge_at, friend_sent_barge_dir);
}

// Guest: the barge whose reference tile is 'at', or null.
static Game_object_shared Friend_barge_at(const Tile_coord& at) {
	Game_map* map = gwin->get_map();
	const int cx  = at.tx / c_tiles_per_chunk;
	const int cy  = at.ty / c_tiles_per_chunk;
	if (cx >= c_num_chunks || cy >= c_num_chunks || !map->is_chunk_read(cx, cy)) {
		return nullptr;
	}
	Object_iterator next(map->get_chunk(cx, cy)->get_objects());
	while (Game_object* obj = next.get_next()) {
		if (obj->as_barge() && obj->get_tile() == at) {
			return obj->shared_from_this();
		}
	}
	return nullptr;
}

static void Friend_mode_apply_barge(const std::vector<unsigned char>& data) {
	if (data.size() < 12) {
		return;
	}
	auto tile = [&](std::size_t at) {
		return Tile_coord(data[at] | (data[at + 1] << 8), data[at + 2] | (data[at + 3] << 8), data[at + 4]);
	};
	const unsigned char kind = data[0];
	const Tile_coord    from = tile(1);
	const Tile_coord    to   = tile(6);
	const int           dir  = data[11];
	Game_object_shared  obj  = friend_guest_barge.lock();
	if (!obj || obj->get_tile() != from) {
		obj = Friend_barge_at(from);
	}
	Barge_object* barge = obj ? obj->as_barge() : nullptr;
	if (kind != friend_barge_step) {    // Steps come every frame.
		cout << "Friend Mode: barge " << (kind == friend_barge_start ? "started" : "stopped") << " at " << to.tx << ','
			 << to.ty << ',' << to.tz << (barge ? "" : " (not found here)") << endl;
	}
	if (kind == friend_barge_stop || !barge) {
		friend_guest_barge.reset();    // Item sync has its parts again.
		return;
	}
	// Its parts and riders at once (also when we join mid-ride): until it
	// knows them, item sync would take parts the host leaves out of a
	// chunk (the vehicle under way) for gone, and delete them (2026-11-01:
	// half a ship lying across a chunk border vanished).
	if (kind == friend_barge_start || friend_guest_barge.lock() != obj) {
		barge->gather();
	}
	friend_guest_barge = obj;
	if (kind == friend_barge_step) {
		if (dir != barge->get_dir()) {
			barge->face_direction(dir * 2);
		}
		if (barge->get_tile() != to) {
			barge->move(to.tx, to.ty, to.tz);
			// The host takes its steps a tile at a time, each scrolling a
			// tile; ours can be two at once, so the view catches up here.
			for (int i = 0; i < 4 && gwin->scroll_if_needed(barge->get_center()); ++i) {
			}
		}
	}
}

static void Friend_mode_apply_chunk(const std::vector<unsigned char>& data) {
	if (data.size() < 6) {
		return;
	}
	std::size_t pos   = 0;
	const int   cx    = data[0] | (data[1] << 8);
	const int   cy    = data[2] | (data[3] << 8);
	const int   count = data[4] | (data[5] << 8);
	pos               = 6;
	if (cx >= c_num_chunks || cy >= c_num_chunks) {
		return;
	}
	std::vector<Friend_item> wanted(static_cast<std::size_t>(count));
	for (Friend_item& item : wanted) {
		if (!Friend_read_item(data, pos, true, 0, item)) {
			cerr << "Friend Mode: malformed chunk " << cx << ',' << cy << endl;
			return;
		}
	}
	Game_map* map = gwin->get_map();
	map->ensure_chunk_read(cx, cy);
	Map_chunk* chunk = map->get_chunk(cx, cy);
	// Current objects with their serialized form.
	std::vector<std::pair<Game_object*, std::vector<unsigned char>>> current;
	{    // The iterator ends before the chunk changes.
		Object_iterator next(chunk->get_objects());
		while (Game_object* obj = next.get_next()) {
			if (Friend_item_synced(obj)) {
				current.emplace_back(obj, std::vector<unsigned char>());
				Friend_put_item(current.back().second, obj, true, 0);
			}
		}
	}
	std::vector<bool> kept(current.size(), false);
	std::vector<const Friend_item*> missing;
	for (const Friend_item& item : wanted) {
		bool matched = false;
		for (std::size_t i = 0; i < current.size(); ++i) {
			if (!kept[i] && current[i].second == item.bytes) {
				kept[i] = matched = true;
				break;
			}
		}
		// Same container whose contents changed: update it in place so an
		// open window on it stays open.
		for (std::size_t i = 0; !matched && i < current.size(); ++i) {
			Container_game_object* container = current[i].first->as_container();
			if (!kept[i] && container && Friend_same_object(current[i].first, item, true)) {
				Friend_reconcile_contents(container, item.children, 1);
				kept[i] = matched = true;
			}
		}
		if (!matched) {
			missing.push_back(&item);
		}
	}
	int removed = 0;
	for (std::size_t i = 0; i < current.size(); ++i) {
		if (!kept[i]) {
			Friend_delete_item(current[i].first);
			++removed;
		}
	}
	for (const Friend_item* item : missing) {
		if (Game_object_shared obj = Friend_create_item(*item)) {
			obj->move(cx * c_tiles_per_chunk + item->tx, cy * c_tiles_per_chunk + item->ty, item->tz);
		}
	}
	gwin->set_all_dirty();    // Contents may have changed in place too.
	if (removed || !missing.empty()) {
		cout << "Friend Mode: chunk " << cx << ',' << cy << ": removed " << removed << ", added " << missing.size()
			 << endl;
	}
}

// ---- Party inventories and guest item moves (world sync W4) -------------

static std::unordered_map<int, uint64> friend_inventory_hashes;

// Serialized inventory entries: equipment slot (255 = none), then the item.
static std::vector<std::vector<unsigned char>> Friend_inventory_items(Actor* actor) {
	std::vector<std::vector<unsigned char>> items;
	Object_iterator                         next(actor->get_objects());
	while (Game_object* obj = next.get_next()) {
		items.emplace_back();
		const int spot = actor->find_readied(obj);
		Friend_put8(items.back(), spot < 0 ? 255 : spot);
		Friend_put_item(items.back(), obj, false, 0);
	}
	std::sort(items.begin(), items.end());
	return items;
}

// Host: send party inventories that changed.  Without send, this only
// records them (the world a guest just got has them already).  A member
// first seen while sending joined the party since (F9, or recruited after
// the guest joined), and its inventory may differ from the guest's copy.
static void Friend_mode_inventory_pass(bool send) {
	std::vector<Actor*> party_actors{gwin->get_main_actor()};
	Party_manager*      party = gwin->get_party_man();
	for (int i = 0; i < party->get_count(); ++i) {
		party_actors.push_back(gwin->get_npc(party->get_member(i)));
	}
	for (Actor* actor : party_actors) {
		if (!actor) {
			continue;
		}
		const auto   items = Friend_inventory_items(actor);
		const uint64 hash  = Friend_hash_items(items);
		const int    npc   = actor->get_npc_num();
		auto         found = friend_inventory_hashes.find(npc);
		if (found == friend_inventory_hashes.end()) {
			friend_inventory_hashes[npc] = hash;
		} else if (found->second == hash) {
			continue;
		} else {
			found->second = hash;
		}
		if (!send) {
			continue;
		}
		std::vector<unsigned char> payload;
		Friend_put16(payload, npc);
		Friend_put16(payload, static_cast<int>(items.size()));
		for (const auto& item : items) {
			payload.insert(payload.end(), item.begin(), item.end());
		}
		friend_session.send_blob(Friend_mode_session::Blob_kind::actor_inventory, payload);
		cout << "Friend Mode: sent inventory of " << actor->get_name() << " (" << items.size() << " items)" << endl;
	}
}

// Guest: make a party member's inventory match the host's.
static void Friend_mode_apply_inventory(const std::vector<unsigned char>& data) {
	if (data.size() < 4) {
		return;
	}
	const int npc   = data[0] | (data[1] << 8);
	const int count = data[2] | (data[3] << 8);
	Actor*    actor = gwin->get_npc(npc);
	if (!actor) {
		return;
	}
	std::size_t                                    pos = 4;
	std::vector<std::pair<int, Friend_item>>       wanted;
	std::vector<std::vector<unsigned char>>        wanted_bytes;
	for (int i = 0; i < count; ++i) {
		if (pos >= data.size()) {
			cerr << "Friend Mode: malformed inventory for NPC " << npc << endl;
			return;
		}
		const std::size_t start = pos;
		const int         spot  = data[pos++];
		Friend_item       item;
		if (!Friend_read_item(data, pos, false, 0, item)) {
			cerr << "Friend Mode: malformed inventory for NPC " << npc << endl;
			return;
		}
		wanted.emplace_back(spot, std::move(item));
		wanted_bytes.emplace_back(data.begin() + start, data.begin() + pos);
	}
	std::vector<std::pair<Game_object*, std::vector<unsigned char>>> current;
	{    // The iterator ends before the inventory changes.
		Object_iterator next(actor->get_objects());
		while (Game_object* obj = next.get_next()) {
			current.emplace_back(obj, std::vector<unsigned char>());
			const int spot = actor->find_readied(obj);
			Friend_put8(current.back().second, spot < 0 ? 255 : spot);
			Friend_put_item(current.back().second, obj, false, 0);
		}
	}
	std::vector<bool> kept(current.size(), false);
	std::vector<std::size_t> missing;
	for (std::size_t w = 0; w < wanted.size(); ++w) {
		bool matched = false;
		for (std::size_t i = 0; i < current.size(); ++i) {
			if (!kept[i] && current[i].second == wanted_bytes[w]) {
				kept[i] = matched = true;
				break;
			}
		}
		// The same pack or bag in the same slot with new contents: update in
		// place so an open window on it stays open.
		for (std::size_t i = 0; !matched && i < current.size(); ++i) {
			Game_object*           obj       = current[i].first;
			Container_game_object* container = obj->as_container();
			const int              spot      = actor->find_readied(obj);
			if (!kept[i] && container && (spot < 0 ? 255 : spot) == wanted[w].first
				&& Friend_same_object(obj, wanted[w].second, false)) {
				Friend_reconcile_contents(container, wanted[w].second.children, 1);
				kept[i] = matched = true;
			}
		}
		if (!matched) {
			missing.push_back(w);
		}
	}
	int removed = 0;
	for (std::size_t i = 0; i < current.size(); ++i) {
		if (!kept[i]) {
			Friend_delete_item(current[i].first);
			++removed;
		}
	}
	for (std::size_t w : missing) {
		Game_object_shared obj = Friend_create_item(wanted[w].second);
		if (!obj) {
			continue;
		}
		const int spot = wanted[w].first;
		if (spot == 255 || !actor->add_readied(obj.get(), spot, true, true)) {
			actor->add(obj.get(), true);
		}
	}
	gwin->set_all_dirty();    // Contents may have changed in place too.
	if (removed || !missing.empty()) {
		cout << "Friend Mode: inventory of " << actor->get_name() << ": removed " << removed << ", added "
			 << missing.size() << endl;
	}
}

// Where an object is, as a path from a root: kind 0 = an object on the map
// (tile, then the object), 1 = an actor's inventory (NPC number), 2 = a bare
// map tile (drop destination).  Each step is shape, frame and quality.
enum Friend_path_kind { friend_path_world = 0, friend_path_actor = 1, friend_path_tile = 2, friend_path_held = 3 };

static bool Friend_put_path(std::vector<unsigned char>& out, Game_object* obj) {
	std::vector<Game_object*> chain;
	for (Game_object* cur = obj; cur; cur = cur->get_owner()) {
		chain.push_back(cur);
		if (chain.size() > static_cast<std::size_t>(friend_item_max_depth)) {
			return false;
		}
	}
	std::reverse(chain.begin(), chain.end());    // Outermost first.
	Actor* root_actor = chain.front()->as_actor();
	if (root_actor) {
		if (root_actor->get_npc_num() <= 0 && root_actor != gwin->get_main_actor()) {
			return false;    // Only numbered NPCs (and the Avatar) can be named.
		}
		Friend_put8(out, friend_path_actor);
		Friend_put16(out, root_actor->get_npc_num());
		chain.erase(chain.begin());
	} else {
		const Tile_coord t = chain.front()->get_tile();
		Friend_put8(out, friend_path_world);
		Friend_put16(out, t.tx);
		Friend_put16(out, t.ty);
		Friend_put8(out, t.tz);
	}
	Friend_put8(out, static_cast<int>(chain.size()));
	for (Game_object* step : chain) {
		Friend_put16(out, step->get_shapenum());
		Friend_put8(out, step->get_framenum());
		Friend_put8(out, step->get_quality());
	}
	return true;
}

static void Friend_put_tile_path(std::vector<unsigned char>& out, const Tile_coord& t) {
	Friend_put8(out, friend_path_tile);
	Friend_put16(out, t.tx);
	Friend_put16(out, t.ty);
	Friend_put8(out, t.tz);
	Friend_put8(out, 0);
}

// Resolve a path.  For a bare tile, returns nullptr and sets 'tile'.
static bool Friend_read_path(
		const std::vector<unsigned char>& data, std::size_t& pos, Game_object*& found, Tile_coord& tile) {
	found = nullptr;
	if (pos >= data.size()) {
		return false;
	}
	auto get8  = [&]() { return pos < data.size() ? static_cast<int>(data[pos++]) : -1; };
	auto get16 = [&]() {
		const int lo = get8();
		return lo | (get8() << 8);
	};
	const int kind = get8();
	Game_object* cur = nullptr;
	if (kind == friend_path_actor) {
		const int npc = get16();
		cur           = npc == 0 ? static_cast<Actor*>(gwin->get_main_actor()) : gwin->get_npc(npc);
		if (!cur) {
			return false;
		}
	} else if (kind == friend_path_world || kind == friend_path_tile) {
		tile.tx = get16();
		tile.ty = get16();
		tile.tz = get8();
	} else {
		return false;
	}
	const int steps = get8();
	if (steps < 0 || pos + static_cast<std::size_t>(steps) * 4 > data.size()) {
		return false;
	}
	for (int i = 0; i < steps; ++i) {
		const int shape   = get16();
		const int frame   = get8();
		const int quality = get8();
		Game_object* next_obj = nullptr;
		if (!cur) {    // First step of a map path: the object on that tile.
			Game_object_vector candidates;
			Game_object::find_nearby(candidates, tile, shape, 0, 0xb0, quality, frame);
			for (Game_object* obj : candidates) {
				if (obj->get_tile() == tile && !obj->get_owner()) {
					next_obj = obj;
					break;
				}
			}
			// Animated things (a fountain's pool of water) change frame on
			// each machine on their own: any frame on that tile.
			if (!next_obj && ShapeID(shape, 0).get_info().is_animated()) {
				candidates.clear();
				Game_object::find_nearby(candidates, tile, shape, 0, 0xb0, quality, c_any_framenum);
				for (Game_object* obj : candidates) {
					if (obj->get_tile() == tile && !obj->get_owner()) {
						next_obj = obj;
						break;
					}
				}
			}
		} else if (Container_game_object* container = cur->as_container()) {
			Object_iterator next(container->get_objects());
			while (Game_object* child = next.get_next()) {
				if (child->get_shapenum() == shape && child->get_framenum() == frame && child->get_quality() == quality) {
					next_obj = child;
					break;
				}
			}
		}
		if (!next_obj) {
			return false;
		}
		cur = next_obj;
	}
	found = cur;
	return kind == friend_path_tile || found != nullptr;
}

// ---- Pack layout -----------------------------------------------------------
// Where things lie in a container window is each machine's own; a sort
// (Shift+C, the window's button) is sent so the others see it sorted too
// (2026-11-29: the host's sort left the guest's pack as it was).  The
// container's path, then each thing: shape, frame, quality, x, y.

// Host: containers whose layout goes out after the next inventory pass
// (2026-11-29: a thing moved within a pack was out of it while dragged; the
// inventory pass sent the pack without it and then with it, and the guest
// put it back where it found room, after the layout had come).
static std::vector<Game_object_weak> friend_pending_layouts;

static void Friend_mode_send_layout(Container_game_object* container);

void Friend_mode_note_sort(Container_game_object* container) {
	if (!container || !friend_session.connected() || friend_session.mode() == Friend_mode_session::Mode::off) {
		return;
	}
	if (friend_session.mode() == Friend_mode_session::Mode::host) {
		friend_pending_layouts.push_back(weak_from_obj(container));
		return;
	}
	Friend_mode_send_layout(container);
}

// Host: send the layouts held back, now that the packs have gone out.
static void Friend_mode_flush_layouts() {
	std::vector<Game_object_weak> pending;
	pending.swap(friend_pending_layouts);
	for (const Game_object_weak& each : pending) {
		const Game_object_shared obj = each.lock();
		if (Container_game_object* container = obj ? obj->as_container() : nullptr) {
			Friend_mode_send_layout(container);
		}
	}
}

static void Friend_mode_send_layout(Container_game_object* container) {
	std::vector<unsigned char> out;
	if (!Friend_put_path(out, container)) {
		return;
	}
	std::vector<Game_object*> things;
	Object_iterator           next(container->get_objects());
	while (Game_object* each = next.get_next()) {
		things.push_back(each);
	}
	if (things.size() > 0xffff) {
		return;
	}
	Friend_put16(out, static_cast<int>(things.size()));
	for (Game_object* each : things) {
		Friend_put16(out, each->get_shapenum());
		Friend_put8(out, each->get_framenum());
		Friend_put8(out, each->get_quality());
		Friend_put8(out, each->get_tx());
		Friend_put8(out, each->get_ty());
	}
	friend_session.send_blob(Friend_mode_session::Blob_kind::pack_layout, out);
}

// Put things where another player's sort put them.  Things not found (the
// packs differ for a moment) stay where they are.  The host passes a guest's
// on to the other guests ('from', the guest it came from).
static void Friend_mode_apply_pack_layout(const std::vector<unsigned char>& data, int from) {
	std::size_t  pos = 0;
	Game_object* found = nullptr;
	Tile_coord   tile;
	if (!Friend_read_path(data, pos, found, tile) || !found || pos + 2 > data.size()) {
		return;
	}
	Container_game_object* container = found->as_container();
	if (!container || container->as_actor()) {
		return;
	}
	const int count = data[pos] | (data[pos + 1] << 8);
	pos += 2;
	if (pos + static_cast<std::size_t>(count) * 6 > data.size()) {
		return;
	}
	std::vector<Game_object*> things;
	Object_iterator           next(container->get_objects());
	while (Game_object* each = next.get_next()) {
		things.push_back(each);
	}
	std::vector<bool> placed(things.size(), false);
	for (int i = 0; i < count; ++i, pos += 6) {
		const int shape   = data[pos] | (data[pos + 1] << 8);
		const int frame   = data[pos + 2];
		const int quality = data[pos + 3];
		for (std::size_t k = 0; k < things.size(); ++k) {
			if (!placed[k] && things[k]->get_shapenum() == shape && things[k]->get_framenum() == frame
				&& things[k]->get_quality() == quality) {
				things[k]->set_shape_pos(data[pos + 4], data[pos + 5]);
				placed[k] = true;
				break;
			}
		}
	}
	gwin->set_all_dirty();
	ignore_unused_variable_warning(from);
	if (friend_session.mode() == Friend_mode_session::Mode::host) {
		// On to the other guests, after the next inventory pass (as the
		// host's own).  The guest it came from gets the same back.
		Friend_mode_note_sort(container);
	}
}

static bool friend_guest_lifted = false;    // Guest: the host holds our dragged item.

void Friend_mode_note_drag_start(Game_object* obj) {
	friend_guest_lifted = false;
	if (!obj || friend_session.mode() != Friend_mode_session::Mode::guest || !gwin->has_network_friend_control()
		|| !friend_session.connected()) {
		return;
	}
	std::vector<unsigned char> source;
	if (Friend_put_path(source, obj)) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::guest_lift, source);
		friend_guest_lifted = true;
	}
}

void Friend_mode_note_drag_put_back() {
	if (friend_guest_lifted && friend_session.connected()) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::guest_put_back, {});
	}
	friend_guest_lifted = false;
}

static bool Friend_keyring_note_drop();

void Friend_mode_note_drag_drop(Game_object* dropped, int quantity, Game_object* gump_container, bool whole) {
	if (!dropped || !friend_guest_lifted || !friend_session.connected()) {
		return;
	}
	if (Friend_keyring_note_drop()) {    // A key onto a keyring: the host puts it on.
		friend_guest_lifted = false;
		return;
	}
	// The source is the item the host is holding for us.
	std::vector<unsigned char> payload{friend_path_held, 0};
	Container_game_object*     owner = dropped->get_owner();
	if (!owner && !dropped->get_chunk()) {
		// Merged into a matching stack: it went into the window's container.
		owner = gump_container ? gump_container->as_container() : nullptr;
		if (!owner) {
			Friend_mode_note_drag_put_back();    // Unknown destination.
			return;
		}
	}
	if (owner) {
		if (!Friend_put_path(payload, owner)) {
			Friend_mode_note_drag_put_back();
			return;
		}
		Actor*    actor_owner = owner->as_actor();
		const int spot        = actor_owner ? actor_owner->find_readied(dropped) : -1;
		Friend_put8(payload, spot < 0 ? 255 : spot);
	} else {
		Friend_put_tile_path(payload, dropped->get_tile());
		Friend_put8(payload, 255);
	}
	Friend_put16(payload, std::max(1, quantity));
	friend_session.send_blob(Friend_mode_session::Blob_kind::guest_move, payload);
	if (whole) {
		friend_guest_lifted = false;    // Otherwise the rest is put back.
	}
}

// Host: may the guest's companion handle things inside or at 'obj'?  Its own
// inventory, or something on the map within reach.  Not other people's packs.
static bool Friend_guest_may_touch(Actor* actor, Game_object* obj) {
	Game_object* outer = obj->get_outermost();
	if (Actor* holder = outer->as_actor()) {
		return holder == actor;
	}
	return Fast_pathfinder_client::is_grabable(actor, outer);
}

// Make the next passes resend everything near the guest and its inventory,
// so a guest whose own move was refused or changed snaps back to the truth.
static void Friend_force_item_resync(Actor* actor) {
	for (auto& entry : friend_chunk_hashes) {
		entry.second = 0;
	}
	if (actor) {
		friend_inventory_hashes[actor->get_npc_num()] = 0;
	}
	friend_next_item_sync = 0;
}

// Return the held item (or what is left of it) to where it came from.
// Put a held item where it came from: its container (its slot, for a
// party member's equipment) or its tile.
static void Friend_place_held_item(const Friend_held_item& friend_guest_held, const Game_object_shared& obj) {
	const Game_object_shared owner    = friend_guest_held.owner.lock();
	Container_game_object*   container = owner ? owner->as_container() : nullptr;
	bool                     placed    = false;
	if (container) {
		Actor* holder = container->as_actor();
		placed        = holder && friend_guest_held.spot >= 0
						 && holder->add_readied(obj.get(), friend_guest_held.spot, true, true);
		if (!placed) {
			placed = container->add(obj.get(), true);
		}
	}
	if (!placed) {
		obj->move(friend_guest_held.tile);
	}
}

static void Friend_return_held_item(Friend_held_item& friend_guest_held) {
	if (!friend_guest_held.obj) {
		return;
	}
	const Game_object_shared obj = std::move(friend_guest_held.obj);
	Friend_place_held_item(friend_guest_held, obj);
	friend_guest_held = Friend_held_item();
	gwin->set_all_dirty();
}

// Host: a save is being written.  Items guests hold are out of the world,
// so each goes back where it came from for the save ('before'), and into
// the guest's hand again afterwards.  Otherwise a save made mid-drag (an
// autosave, or a joining guest's world) loses the item.
void Friend_mode_saving(bool before) {
	Friend_class_saving(before);
	Friend_mode_hold_saving(before);
	// Targeting's manual attack mode is for this fight only: saves keep the
	// Avatar's own.
	static bool swapped = false;
	Main_actor* avatar  = gwin->get_main_actor();
	if (before && avatar && friend_saved_attack_mode >= 0 && avatar->get_attack_mode() == Actor::manual) {
		avatar->set_attack_mode(static_cast<Actor::Attack_mode>(friend_saved_attack_mode), avatar->did_user_set_attack());
		swapped = true;
	} else if (!before && swapped && avatar) {
		avatar->set_attack_mode(Actor::manual, avatar->did_user_set_attack());
		swapped = false;
	}
	for (auto& [player, guest] : friend_guests) {
		Friend_held_item& held = guest.held;
		if (!held.obj) {
			continue;
		}
		if (before) {
			Friend_place_held_item(held, held.obj);
		} else if (Game_object* obj = held.obj.get(); obj->get_owner() || !obj->is_pos_invalid()) {
			obj->remove_this(&held.obj);
		}
	}
}

// Host: a guest picked an item up.
// How far from its companion a guest may drop a thing on the floor (was 8;
// 2026-11-14: doubled, 8 felt very short with the drop cursor).
constexpr int friend_guest_drop_tiles = 16;

// Host: tell one guest why its move was refused (2026-11-14: an item that
// went back into the pack said nothing).
//
// It goes as a note (qotcmsg.h), so each player reads it in their own
// language.
static void Friend_mode_tell_guest(int player, unsigned msg, const std::vector<std::string>& names = {}) {
	if (player >= 0 && friend_session.connected()) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::notice, Qotc_note_bytes(Qotc_note(msg, names)), player);
	}
}

static void Friend_mode_guest_lift(
		const std::vector<unsigned char>& data, Actor* actor, Friend_held_item& friend_guest_held, int player) {
	Friend_return_held_item(friend_guest_held);    // Only one item in hand at a time.
	std::size_t  pos = 0;
	Game_object* src = nullptr;
	Tile_coord   tile;
	const char*  why = !actor                                          ? "no companion"
					   : !Friend_read_path(data, pos, src, tile) || !src ? "not found"
					   : src->as_actor()                                ? "a person"
					   : !Friend_guest_may_touch(actor, src)            ? "out of reach or not theirs"
																		  : nullptr;
	if (why) {
		cout << "Friend Mode: refused guest pick-up (" << why << ')' << endl;
		Friend_mode_tell_guest(player, std::strcmp(why, "out of reach or not theirs") == 0 ? qm::cant_take : qm::couldnt_move);
		Friend_force_item_resync(actor);
		return;
	}
	Container_game_object* owner = src->get_owner();
	if (owner) {
		friend_guest_held.owner = weak_from_obj(owner);
		Actor* holder           = owner->as_actor();
		friend_guest_held.spot  = holder ? holder->find_readied(src) : -1;
	}
	friend_guest_held.tile = src->get_tile();
	src->remove_this(&friend_guest_held.obj);
	gwin->set_all_dirty();
	cout << "Friend Mode: guest picked up shape " << friend_guest_held.obj->get_shapenum() << endl;
}

// Host: carry out a guest's item move after checking it.
static void Friend_mode_perform_guest_move(
		const std::vector<unsigned char>& data, Actor* actor, Friend_held_item& friend_guest_held, int player) {
	auto refuse = [&](const char* why) {
		cout << "Friend Mode: refused guest item move (" << why << ')' << endl;
		// What the guest sees, as its item goes back.
		const std::string reason(why);
		Friend_mode_tell_guest(player, reason == "too heavy"                ? qm::too_heavy
									   : reason == "drop spot out of reach" ? qm::too_far_to_drop
									   : reason == "no room"                ? qm::wont_fit
									   : reason.find("out of reach") != std::string::npos ? qm::too_far
																						  : qm::couldnt_move);
		Friend_force_item_resync(actor);
	};
	if (!actor) {
		return refuse("no companion");
	}
	std::size_t  pos = 0;
	Game_object* src = nullptr;
	Game_object* dst = nullptr;
	Tile_coord   src_tile;
	Tile_coord   dst_tile;
	const bool   held = data.size() >= 2 && data[0] == friend_path_held;
	if (held) {
		src = friend_guest_held.obj.get();
		pos = 2;
		if (!src) {
			return refuse("not holding that item (someone else took it)");
		}
	} else if (!Friend_read_path(data, pos, src, src_tile) || !src) {
		return refuse("source not found");
	}
	const bool dst_ok = Friend_read_path(data, pos, dst, dst_tile);
	if (!dst_ok || pos + 3 > data.size()) {
		Friend_return_held_item(friend_guest_held);
		return refuse("destination not found");
	}
	const int spot     = data[pos];
	const int quantity = data[pos + 1] | (data[pos + 2] << 8);
	// A refused drop of a held item goes back where it came from.
	auto refuse_drop = [&](const char* why) {
		if (held) {
			Friend_return_held_item(friend_guest_held);
		}
		refuse(why);
	};
	if (!held && (src->as_actor() || !Friend_guest_may_touch(actor, src))) {
		return refuse("source out of reach or not yours");
	}
	Container_game_object* container = dst ? dst->as_container() : nullptr;
	if (dst && !container) {
		return refuse_drop("destination is not a container");
	}
	if (container) {
		// A guest may hand its own things to another party member, into
		// their pack (2026-11-19: Give and Give all), but not ready them
		// on that member or take anything of theirs.
		auto gives_to_member = [&]() {
			const Game_object_shared from = held ? friend_guest_held.owner.lock() : nullptr;
			Game_object* const       came = held ? (from ? from->get_outermost() : nullptr) : src->get_outermost();
			Actor* const             to   = container->get_outermost()->as_actor();
			return came == actor && to && to != actor && !container->as_actor() && spot == 255 && !to->is_dead()
				   && (to == gwin->get_main_actor() || to->get_flag(Obj_flags::in_party))
				   && Fast_pathfinder_client::is_grabable(actor, to);
		};
		if (!Friend_guest_may_touch(actor, container) && !gives_to_member()) {
			return refuse_drop("destination out of reach or not yours");
		}
		for (Game_object* up = container; up; up = up->get_owner()) {
			if (up == src) {
				return refuse_drop("container into itself");
			}
		}
		// Party members can carry only so much.  What already is the
		// holder's adds nothing (2026-12-12: it counted twice, so a guest
		// near its limit couldn't merge or ready its own arrows), and only
		// the part of a stack that moves counts.
		Game_object* holder  = container->get_outermost();
		const bool   carried = !held && src->get_outermost() == holder;
		const int    whole   = std::max(1, src->get_quantity());
		const int    adds    = carried ? 0 : src->get_weight() * std::min(quantity, whole) / whole;
		if (holder->get_flag(Obj_flags::in_party) && adds > 0
			&& (holder->get_weight() + adds) / 10 > holder->get_max_weight()) {
			return refuse_drop("too heavy");
		}
	} else if (actor->get_tile().distance(dst_tile) > friend_guest_drop_tiles || dst_tile.tz > actor->get_lift() + 5) {
		return refuse_drop("drop spot out of reach");
	}
	// Lift the item, splitting a stack if only part moves.
	Container_game_object* src_owner = src->get_owner();
	const Tile_coord       src_at    = src->get_tile();
	// Where it really came from (a held item is out of the world already).
	const Game_object_shared held_from = held ? friend_guest_held.owner.lock() : nullptr;
	Game_object* const     origin_owner = held ? held_from.get() : src_owner;
	const Tile_coord       origin_at    = held ? friend_guest_held.tile : src_at;
	const bool             okay_to_move = src->get_flag(Obj_flags::okay_to_take);
	Game_object_shared     moving;
	Friend_held_item       held_origin;
	const bool             split     = quantity < src->get_quantity();
	if (split) {
		moving = gwin->get_map()->create_ireg_object(src->get_shapenum(), src->get_framenum());
		moving->modify_quantity(quantity - 1);
		if (src->get_flag(Obj_flags::okay_to_take)) {
			moving->set_flag(Obj_flags::okay_to_take);
		}
		src->modify_quantity(-quantity);
	} else if (held) {    // The whole item; keep its origin until it lands.
		held_origin       = std::move(friend_guest_held);
		friend_guest_held = Friend_held_item();
		moving            = held_origin.obj;
	} else {
		src->remove_this(&moving);
	}
	bool placed = false;
	if (container) {
		Actor* holder_actor = container->as_actor();
		placed = (holder_actor && spot != 255) ? holder_actor->add_readied(moving.get(), spot)
											   : container->add(moving.get(), false, true);
	} else {
		moving->move(dst_tile);
		placed = true;
	}
	if (!placed) {    // Put it back where it was.
		if (split) {
			src->modify_quantity(quantity);
			if (held) {
				Friend_return_held_item(friend_guest_held);
			}
		} else if (held) {
			friend_guest_held = std::move(held_origin);
			Friend_return_held_item(friend_guest_held);
		} else if (src_owner) {
			src_owner->add(moving.get(), true);
		} else {
			moving->move(src_at);
		}
		return refuse("no room");
	}
	if (!container) {    // On an egg?  As a drop does (Penumbra's plaques).
		const Tile_coord at = moving->get_tile();
		gwin->get_map()->get_chunk(at.tx / c_tiles_per_chunk, at.ty / c_tiles_per_chunk)
				->activate_eggs(moving.get(), at.tx, at.ty, at.tz, at.tx, at.ty);
	}
	gwin->set_all_dirty();
	cout << "Friend Mode: moved shape " << moving->get_shapenum() << " for guest" << endl;
	// Theft, as for the Avatar's drags: an item not okay to take, from
	// outside the party, that actually moved (into another container, or
	// more than 2 tiles), outside dungeons.  Witnesses look at the guest.
	Game_object* const from_holder = origin_owner ? origin_owner->get_outermost() : nullptr;
	const bool         from_party  = from_holder && from_holder->get_flag(Obj_flags::in_party);
	const bool         moved       = container ? container != origin_owner : dst_tile.distance(origin_at) > 2;
	if (!okay_to_move && !from_party && moved && !gwin->is_in_dungeon()) {
		gwin->theft(actor);
	}
	// The guest already moved it locally; resend in case the result differs
	// (stacking, placement inside the container).
	Friend_force_item_resync(actor);
}

// ---- Guest item use -------------------------------------------------------
// Food, potions, keys and lockpicks.  Their Usecode asks for a target click
// (food 0x179 -> 0x813, potion 0x154, lockpick 0x273, key 0x281), so the
// host runs it with that click already answered: the guest's own companion
// for food and potions, or the door or chest the guest picked.

bool Friend_mode_guest_local_shape(int shape, int frame) {
	if (!GAME_BG) {
		return false;    // Serpent Isle shapes not reviewed yet.
	}
	// Each script (and everything it calls) was checked: it only shows
	// something, so it runs on the guest's own copy and the host never sees
	// it.  Books and scrolls are here too; the few that set a story flag
	// when read still need the Avatar to read them for the story to count.
	switch (shape) {
	case 178:    // Cloth map.
	case 379:    // Sign.
	case 715:    // Tombstone.
	case 820:    // Plaque (2026-11-08): its script (0x334), when used, says a
				 // few lines (Penumbra's) and shows the runes for its quality;
				 // quality 48 is the plaque that falls on Lord British
				 // (Friend_mode_guest_local_item keeps that one the Avatar's).
	case 642:    // Book.
	case 797:    // Scroll.
	case 744:    // Telescope.
	case 650:    // Sextant: says where you are.
	case 284:    // Sundial: says the time.
	case 159:    // Pocketwatch: says the time (2026-11-08: was run on the
				 // host, which said it over a pack the host has no window for,
				 // so guests saw nothing).  The guest's clock is the host's.
	case 770:    // Orrery viewer.
	case 729:    // Crystal ball.
	case 944:    // Pot: a remark.  (Frame 0, the spittoon, goes to the
				 // host: Friend_mode_guest_item_use.)
	case 742:    // Stuffed toy: a remark.
	case 837:    // Easel: a remark (paint on it with brush and pigments).
	case 644:    // Gold coin: "Call it." heads or tails (closes windows).
	case 735:    // Archery target (2026-11-30): a companion says they are
				 // for the trainers (0x2DF, 0x8FF): was "The Avatar must do this".
		return true;
	case 675:    // Desk items: the abacus (frame 11) says the party's gold
				 // (2026-11-01).  The gavel (frame 0) goes to the host.
		return frame == 11;
	default:
		return false;
	}
}

// What a crafting thing is used on (Friend_mode_guest_item_use), or -1.
int Friend_craft_target(int shape) {
	if (!GAME_BG) {
		return -1;
	}
	switch (shape) {
	case 653:
		return 651;    // Bale of wool: spinning wheel.
	case 654:
		return 261;    // Spindle of thread: loom.
	case 658:
		return 831;    // Dough: baking hearth.
	case 698:
		return 851;    // Shears: cloth.
	case 863:
		return 1003;    // Kitchen items: flour on a table (or 1018), the rest on dough.
	case 771:
		return 914;    // Rudyom's Wand: blackrock (2026-11-14; the Black Gate is the Avatar's).
	default:
		return -1;
	}
}

// Whether a crafting thing works on 'target' (Friend_mode_use_item_for_guest).
static bool Friend_craft_wants(const Game_object* item, const Game_object* target) {
	const int shape = target->get_shapenum();
	if (item->get_shapenum() == 863) {
		return item->get_framenum() == 0 ? shape == 1003 || shape == 1018 : shape == 658;
	}
	return shape == Friend_craft_target(item->get_shapenum());
}

// Tables the flour's script takes (2026-11-08): E aims at them in a
// crosshair, though they aren't offered otherwise.
static bool Friend_is_flour_table(const Game_object* obj) {
	return GAME_BG && (obj->get_shapenum() == 1003 || obj->get_shapenum() == 1018);
}

// Rudyom's Wand (2026-11-14): used wherever it is, a party member's window too.
static bool Friend_is_wand(const Game_object* obj) {
	return GAME_BG && obj->get_shapenum() == 771;
}

static bool Friend_is_wearable(Actor* own, Game_object* obj);
static bool Friend_is_hand_light(const Game_object* obj);

// An open window (a paperdoll, a pack) covers this point, in render
// coordinates: the minimap's button under it takes no clicks (2026-12-05).
static bool Friend_gump_over_screen(float sx, float sy) {
	int x;
	int y;
	gwin->get_win()->screen_to_game(sx, sy, gwin->get_fastmouse(), x, y);
	return gwin->get_gump_man()->find_gump(x, y, false) != nullptr;
}
static void Friend_mode_give(Game_object* obj);

// An action on the pick: the item menu's entries, and in the party's packs
// what Space, Shift+Space and Alt+Space do, in that order (2026-11-14).
struct Friend_menu_choice {
	std::string           label;
	std::function<void()> run;
};

// A thing in the party's packs (one's own, or for the host and single
// player any party member's: all the player's own): its actions in order,
// its own (read, use, ready, open), Drop, Split, Give, then Give all and
// Drop all.  Empty for anything else.
static std::vector<Friend_menu_choice> Friend_inventory_actions(Actor* own, const Game_object_shared& thing);

// In a party member's window, Space uses a thing with a use (2026-11-14: the
// abacus in Iolo's pack only said Take): not what is worn or opened there.
static bool Friend_window_use(Actor* member, Game_object* obj) {
	return Friend_is_wand(obj)
		   || (obj->usecode_exists() && !obj->as_container() && !Friend_is_wearable(member, obj));
}

bool Friend_mode_party_food(const Game_object* obj) {
	if (!GAME_BG || !obj || (obj->get_shapenum() != 377 && obj->get_shapenum() != 616)) {
		return false;    // Food and drinks only.
	}
	const Actor* holder = obj->get_outermost()->as_actor();
	return holder && !holder->is_dead() && (holder == gwin->get_main_actor() || holder->is_in_party());
}

bool Friend_mode_guest_local_item(const Game_object* obj) {
	if (!obj || !Friend_mode_guest_local_shape(obj->get_shapenum(), obj->get_framenum())) {
		return false;
	}
	return !(obj->get_shapenum() == 820 && obj->get_quality() == 48);
}

Friend_item_use Friend_mode_guest_item_use(int shape, int frame) {
	if (!GAME_BG) {
		return Friend_item_use::none;    // Serpent Isle shapes not reviewed yet.
	}
	// Each of these scripts was checked (Black Gate usecode): it only
	// changes the item or its user, with no story flags, conversation or
	// windows (which would open on the host's screen, where scripts run).
	switch (shape) {
	case 377:    // Food.
	case 340:    // Potion.
	case 616:    // Bottle (drinks): the food script.
	case 595:    // Torch: lights it.
	case 701:    // Lit torch: puts it out.
	case 691:    // Lyre and lute (2026-11-12): a tune, which everyone hears.
	case 692:
		return Friend_item_use::on_self;
	case 693:    // Whistle: frame 0 a tune; frame 1 also stirs the wisps
				 // nearby (closes windows, sets their schedule), the Avatar's.
		return frame == 0 ? Friend_item_use::on_self : Friend_item_use::none;
	case 641:     // Key.
	case 627:     // Lockpick.
	case 1100:    // Keyring (ours): the key on it (Friend_keyring_open).
		return Friend_item_use::on_target;
	// Crafting (2026-11-08; Friend_craft_target says what each wants).  Each
	// script takes the thing into the user's pack (walking to it if on the
	// map), asks "on what?", then walks to that and works it.
	case 653:    // Bale of wool: on a spinning wheel (0x28D, 0x62D).
	case 654:    // Spindle of thread: on a loom (0x28E, 0x62E).
	case 698:    // Shears: on cloth, which becomes bandages (0x2BA).
	case 771:    // Rudyom's Wand (0x303, 2026-11-14): on blackrock the user
				 // blasts it (set_to_attack, -356: the guest's companion).  On
				 // the Black Gate it's the endgame: refused (Friend_craft_wants).
		return Friend_item_use::on_target;
	case 863:    // Kitchen items (0x35F): the flour (frame 0) is poured on a
				 // table (1003, 1018), making the dough water works; frames 8
				 // and 9 work dough (frame 2 to 1).  The rest have no use.
		return frame == 0 || frame == 8 || frame == 9 ? Friend_item_use::on_target : Friend_item_use::none;
	case 658:    // Dough: on a baking hearth (0x292), frames 1 and 2; frame 0
				 // is flour, which the bucket's water makes into dough.
		return frame == 1 || frame == 2 ? Friend_item_use::on_target : Friend_item_use::none;
	case 823:    // Artist's equipment: the brush paints (two clicks, see
				 // Friend_mode_guest_use_item); the pigments only get a remark.
		return Friend_item_use::on_self;
	// Added 2026-10-22 (docs/friend-mode/feedback-2026-10-22.md, E1, E2);
	// scripts read with tools/friend-mode/ucread.py, no story flags.
	case 810:    // Bucket: walks to it, then a later step asks where to
				 // fill or empty it: the guest picks that first.
		return Friend_item_use::on_anything;
	case 893:    // Pool of water (fountains): acts on whoever drinks, by its
				 // quality (cures, heals, hurts, light...); the drinker is us.
		return Friend_item_use::on_self;
	case 675:    // Desk items: only the gavel (frame 0), which strikes what
				 // is clicked ("Hey, that hurt!").
		return frame == 0 ? Friend_item_use::on_anything : Friend_item_use::none;
	case 944:    // Pot: only the spittoon (frame 0), whose "ptui!" and sound
				 // everyone should get (2026-10-28; run on the guest's copy,
				 // only the guest saw it).  The other pots stay local remarks.
		return frame == 0 ? Friend_item_use::on_self : Friend_item_use::none;
	default:
		return Friend_item_use::none;
	}
}

// Black Gate artist's equipment (shape 823): frames 0-1 are pigments, the
// rest the brush.  Its script: brush, then click the pigments, then an easel.
static bool Friend_is_paint_brush(const Game_object* obj) {
	return GAME_BG && obj->get_shapenum() == 823 && obj->get_framenum() >= 2;
}

static bool Friend_is_pigments(const Game_object* obj) {
	return GAME_BG && obj->get_shapenum() == 823 && obj->get_framenum() < 2;
}

bool Friend_mode_guest_use_item(Game_object* item) {
	Actor* own = gwin->get_controlled_actor();
	if (!own) {
		return false;
	}
	if (Friend_is_paint_brush(item)) {
		Game_object* pigments = Friend_mode_pick_item_target();
		Game_object* easel    = pigments ? Friend_mode_pick_item_target() : nullptr;
		if (easel) {
			Friend_mode_request_item_use(item, pigments, easel);
		}
		return true;
	}
	switch (Friend_mode_guest_item_use(item->get_shapenum(), item->get_framenum())) {
	case Friend_item_use::on_self:
		Friend_mode_request_item_use(item, own);
		return true;
	case Friend_item_use::on_target:
	case Friend_item_use::on_anything:
		if (Game_object* target = Friend_mode_pick_item_target()) {
			Friend_mode_request_item_use(item, target);
		}
		return true;
	case Friend_item_use::none:
		break;
	}
	return false;
}

bool Friend_mode_guest_activate(Game_object* item) {
	Actor* own = gwin->get_controlled_actor();
	if (!own) {
		return false;
	}
	if (Friend_mode_guest_use_item(item)) {
		return true;
	}
	if (Friend_mode_guest_local_item(item)) {    // Shows something, here only.
		gwin->get_usecode()->init_conversation();
		Actor* const before = Friend_mode_set_usecode_walker(own);    // We stand in for the Avatar.
		item->activate();
		Friend_mode_set_usecode_walker(before);
		return true;
	}
	gwin->get_effects()->add_text(Qotc_msg(qm::avatar_must), own);
	return true;
}

Game_object* Friend_mode_pick_item_target() {
	int x = 0;
	int y = 0;
	if (!Get_click(x, y, Mouse::greenselect)) {
		return nullptr;
	}
	// Same lookup as Usecode's click_on_item: open windows first.
	Gump_manager* gumps = gwin->get_gump_man();
	if (Gump* gump = gumps->find_gump(x, y)) {
		int gx = 0;
		int gy = 0;
		gumps->map_game_to_gump(gump, x, y, gx, gy);
		return gump->find_object(gx, gy);
	}
	return gwin->find_object(x, y);
}

void Friend_mode_request_item_use(Game_object* item, Game_object* target, Game_object* second) {
	if (!item || !target || friend_session.mode() != Friend_mode_session::Mode::guest || !friend_session.connected()) {
		return;
	}
	std::vector<unsigned char> payload;
	if (!Friend_put_path(payload, item) || !Friend_put_path(payload, target)
		|| (second && !Friend_put_path(payload, second))) {
		return;
	}
	friend_session.send_blob(Friend_mode_session::Blob_kind::guest_use_item, payload);
}

// Host: use an item for a guest after checking it.
static bool Friend_keyring_open(Actor* holder, Game_object* target);

static void Friend_mode_use_item_for_guest(const std::vector<unsigned char>& data, Actor* actor) {
	auto refuse = [&](const char* why) {
		cout << "Friend Mode: refused guest item use (" << why << ')' << endl;
		Friend_force_item_resync(actor);
	};
	if (!actor) {
		return refuse("no companion");
	}
	std::size_t  pos    = 0;
	Game_object* item   = nullptr;
	Game_object* target = nullptr;
	Tile_coord   tile;
	if (!Friend_read_path(data, pos, item, tile) || !item || item->as_actor()
		|| !Friend_read_path(data, pos, target, tile) || !target) {
		return refuse("not found");
	}
	Game_object* second = nullptr;    // A second click (painting).
	if (pos < data.size() && (!Friend_read_path(data, pos, second, tile) || !second)) {
		return refuse("second target not found");
	}
	const Friend_item_use use = Friend_mode_guest_item_use(item->get_shapenum(), item->get_framenum());
	if (use == Friend_item_use::none) {
		return refuse("item not allowed");
	}
	// Food and drink a party member carries, the guest's companion eats too
	// (2026-11-14: parties keep their food on one of them).
	const bool party_food = use == Friend_item_use::on_self && target == actor && Friend_mode_party_food(item);
	if (!party_food && !Friend_guest_may_touch(actor, item)) {
		return refuse("item out of reach or not theirs");
	}
	if (Friend_is_paint_brush(item)) {
		// The brush script asks for the pigments, then the easel.
		if (!Friend_is_pigments(target) || !second || second->get_shapenum() != 837) {
			return refuse("the brush needs pigments, then an easel");
		}
		if (!Friend_guest_may_touch(actor, target) || !Friend_guest_may_touch(actor, second)) {
			return refuse("pigments or easel out of reach");
		}
	} else if (second) {
		return refuse("only painting takes two clicks");
	} else if (use == Friend_item_use::on_self) {
		if (target != actor) {
			return refuse("food and potions are for the guest's own companion");
		}
	} else if (use == Friend_item_use::on_anything) {
		// The gavel: U7 sets no reach on what it strikes; keep it near.
		const Game_object* outer = target->get_outermost();
		if (target != actor && (outer->get_map() != actor->get_map() || actor->distance(outer) > 8)) {
			return refuse("target out of reach");
		}
	} else if (Friend_craft_target(item->get_shapenum()) >= 0) {
		// The script walks there, so not reach: near, on the same map.
		const Game_object* outer = target->get_outermost();
		if (!Friend_craft_wants(item, target)) {
			return refuse("not what this is used on");
		}
		if (item->get_shapenum() == 698 || item->get_shapenum() == 863 || item->get_shapenum() == 771) {
			// The shears' and kitchen things' scripts don't walk: within reach.
			if (!Friend_guest_may_touch(actor, target)) {
				return refuse("cloth out of reach or not theirs");
			}
		} else if (outer->get_map() != actor->get_map() || actor->distance(outer) > 12) {
			return refuse("target out of reach");
		}
	} else if (target->as_actor() || !(target->get_info().is_door() || target->as_container())) {
		return refuse("keys and lockpicks work on doors and chests");
	} else if (!Friend_guest_may_touch(actor, target)) {
		return refuse("target out of reach");
	}
	if (Friend_is_keyring(item)) {    // No script: the key on it, if there is one.
		if (!Friend_keyring_open(actor, target)) {
			return refuse("that key isn't on the keyring");
		}
		gwin->set_all_dirty();
		return;
	}
	Usecode_machine* usecode = gwin->get_usecode();
	friend_usecode_walker    = actor;
	usecode->init_conversation();
	usecode->intercept_click_on_item(target);
	if (second) {
		usecode->queue_click_on_item(second);
	}
	item->activate();
	if (usecode->get_intercept_click_on_item() == target) {
		// Unused yet: a later step of the item's script asks (the bucket).
		friend_walker_click_target = weak_from_obj(target);
		friend_walker_click_actor  = weak_from_obj(actor);
		friend_walker_click_until  = SDL_GetTicks() + 10000;
	}
	usecode->intercept_click_on_item(nullptr);    // In case it went unused.
	friend_usecode_walker = nullptr;
	gwin->set_all_dirty();
	cout << "Friend Mode: used shape " << item->get_shapenum() << " on " << target->get_name() << " for guest" << endl;
}

// Host: the NPCs whose moves and health guests need: Exult's 'nearby' list
// (around the host's view) plus everyone within a screenful of the guest's
// companion, which the host may not be drawing.
static void Friend_npcs_near_players(Actor_vector& out) {
	gwin->get_nearby_npcs(out);
	for (const auto& each : gwin->get_remote_friends()) {
		Actor_vector near_guest;
		each.actor->find_nearby_actors(near_guest, c_any_shapenum, 1 + c_screen_tile_size);
		near_guest.push_back(each.actor);    // Other guests see it move.
		for (Actor* actor : near_guest) {
			if (std::find(out.begin(), out.end(), actor) == out.end()) {
				out.push_back(actor);
			}
		}
	}
}

// Host: creatures and NPCs within a screenful of the guest's companion wake
// as if the host could see them (Exult wakes them only when painted), so
// they move and fight near the guest too.
static void Friend_mode_wake_near_guest() {
	for (const auto& each : gwin->get_remote_friends()) {
		Actor_vector nearby;
		each.actor->find_nearby_actors(nearby, c_any_shapenum, 1 + c_screen_tile_size);
		for (Actor* actor : nearby) {
			Npc_actor* npc = actor->as_npc();
			// Also keeps them in the 'nearby' list, whose moves go to guests.
			if (npc && !npc->is_in_party() && !npc->is_dead()) {
				npc->wake();
			}
		}
	}
}

// Combat.  A guest in combat mode double-clicks a foe; the host runs Exult's
// combat schedule for the guest's companion against that foe alone.  When
// the foe dies or is lost, or the guest walks, the companion waits again.

enum Friend_attack_target { friend_attack_npc = 0, friend_attack_creature = 1, friend_attack_stop = 2 };
// Targeting range: anything on screen, at most 40 tiles off each way (a
// square, as Exult measures distance).  That is how far around a guest's
// companion the host keeps creatures awake.  Screens bigger than that show
// the limit as a faint frame.
constexpr int friend_attack_max_tiles = Game_window::friend_target_range;

// Creatures, and NPCs who are hostile.  Peaceful people stay the Avatar's
// business, as with talking to them.
static bool Friend_guest_may_attack(const Actor* foe) {
	if (foe->get_npc_num() > 0) {
		const int align = foe->get_effective_alignment();
		return align == Actor::evil || align == Actor::chaotic;
	}
	return Friend_creature_id(foe) != 0;
}

// Someone 'own' may pick and fight: not oneself, the Avatar, the party, the
// dead or a body.
static bool Friend_is_attack_target(const Actor* own, const Actor* foe) {
	return own && foe && foe != own && foe != gwin->get_main_actor() && !foe->is_in_party() && !foe->is_dead()
		   && !foe->get_info().is_body_shape();
}

enum class Friend_confirm { none, take, attack };
static bool Friend_confirmed(Game_object* obj, Friend_confirm action, const std::string& ask);
constexpr unsigned char friend_attack_peaceful = 1;    // Last byte: a peaceful foe, confirmed.

// Guests may fight townsfolk too (decided 2026-10-20: part of the game's
// freedom), after confirming: the same key or click again within a few
// seconds.  'confirmed' when that was already asked (a skill's own
// confirmation).  True if an attack was asked of the host.
static bool Friend_mode_guest_request_attack(Actor* foe, bool confirmed) {
	Actor* own = gwin->get_controlled_actor();
	if (!Friend_is_attack_target(own, foe) || friend_session.mode() != Friend_mode_session::Mode::guest) {
		return false;
	}
	const bool peaceful = !Friend_guest_may_attack(foe);
	if (peaceful && !confirmed
		&& !Friend_confirmed(foe, Friend_confirm::attack, Qotc_msg(qm::attack_again_to, foe->get_name()))) {
		return false;
	}
	if (!friend_session.connected()) {
		return false;
	}
	std::vector<unsigned char> payload;
	if (foe->get_npc_num() > 0) {
		Friend_put8(payload, friend_attack_npc);
		Friend_put16(payload, foe->get_npc_num());
		Friend_put16(payload, 0);
	} else {
		const uint32 id = Friend_creature_id(foe);
		Friend_put8(payload, friend_attack_creature);
		Friend_put16(payload, static_cast<int>(id & 0xffff));
		Friend_put16(payload, static_cast<int>(id >> 16));
	}
	Friend_put8(payload, peaceful ? friend_attack_peaceful : 0);
	friend_session.send_blob(Friend_mode_session::Blob_kind::guest_attack, payload);
	cout << "Friend Mode: guest attacks " << foe->get_name() << (peaceful ? " (peaceful, confirmed)" : "") << endl;
	return true;
}

bool Friend_mode_guest_attack(Game_object* obj) {
	Actor* own = gwin->get_controlled_actor();
	Actor* foe = obj ? obj->as_actor() : nullptr;
	if (!Friend_is_attack_target(own, foe) || friend_session.mode() != Friend_mode_session::Mode::guest) {
		return false;    // Not a foe: doors and the like work as usual.
	}
	Friend_mode_guest_request_attack(foe, false);
	return true;
}

// ---- The Target System (Q, E, Space) -------------------------------------
//
// Keyboard targeting, for single player as well as Co-Op Mode (the
// "Target System" options page, config/gameplay/keyboard_targeting and
// config/gameplay/targeting/...; docs/friend-mode/targeting-groups.md).
// It works for whoever is controlled: the Avatar, or a guest's companion,
// whose actions go through the host as its mouse actions do.
//
// - Q picks people and creatures on screen within range
//   (friend_attack_max_tiles), nearest first, Shift+Q the previous; in
//   combat mode hostiles first; out of combat the party last.  The pick is
//   Game_window's action target, with an arrow over it
//   (Friend_mode_paint_target_arrow).
// - E picks things (friend_object_target): with a container window open,
//   what is in the open windows; otherwise containers, bodies and signs
//   within reach and, near one's feet, the groups the options page turns
//   on (Friend_thing_group_of).  Green arrow.
// - Both start again at the nearest after one moves, and pass "No target"
//   on the way round.
// - Space acts on the pick (Friend_mode_space): talk or attack a person;
//   open, use, read, take, ready or drop a thing.  Shift is "more".  Taking
//   and dropping go through the drag code (Game_window::move_object).
// - Fighting through targeting keeps to the pick: the Avatar's attack mode
//   is "manual" until combat mode ends; a knocked-out pick stays attacked
//   until dead, then the nearest hostile is next.
// - On screens bigger than the range, a faint circle shows it
//   (since removed: it cluttered the view; Q says "No target in range").
//
// Nothing here needs the network; the Friend_mode_is_guest() branches send
// a guest's requests to the host.  See docs/friend-mode/upstreaming.md.

// Hostile: evil or chaotic, and someone one may fight.
static bool Friend_is_hostile_target(const Actor* own, const Actor* foe) {
	if (!Friend_is_attack_target(own, foe)) {
		return false;
	}
	const int align = foe->get_effective_alignment();
	return align == Actor::evil || align == Actor::chaotic;
}

static void Friend_mode_take_manual();

// The pick is being attacked (through targeting), so a knockout doesn't end
// the fight and a kill moves on to the next hostile.
static bool friend_attacking_pick = false;

// "Targeting Deer", "Attacking Deer" or "No target" near the top, replacing
// the last one.
// With 'hint', a second line under it says what Space (and Shift+Space)
// would do with the pick: "Talk (Space)", "Take (Space)  Split
// (Shift+Space)" (Friend_space_hint).  Any later notice of these replaces
// both.
static std::string Friend_space_hint();
static std::string friend_hint_shown;            // The hint line showing, if any.
static uint32      friend_hint_at      = 0;      // When it was set (it fades with the notice).
static bool        friend_hint_changed = false;
// The pick's notice and hint: they stay while there is a pick and go with
// it (2026-10-29: they faded after 4 seconds).  Any other context notice
// ends this.
static bool        friend_hint_pinned  = false;

// The context notice near the top (targeting, the hold button, hovering
// the skill bar): one at a time, each replacing the last, whatever its kind,
// then fading as notices do (2026-10-23; they stacked).
static std::string friend_context_line;
static bool        friend_orders_aiming = false;    // Battle orders' crosshair: its prompt stays up.

// 'target': the pick's own notice, marked so the next one replaces it by
// that, not by its words (which a translation changes).
static void Friend_mode_context_line(const std::string& text, bool target = false) {
	const std::string last = friend_context_line;
	friend_notices.erase(std::remove_if(friend_notices.begin(), friend_notices.end(),
								 [&last](const Friend_log_line& line) {
									 return (!last.empty() && line.text == last) || line.kind == "target";
								 }),
						 friend_notices.end());
	friend_context_line = text;
	friend_hint_pinned  = false;
	Friend_mode_top_line(text, false, target ? "target" : "");
}

static void Friend_mode_target_notice(const std::string& text, bool hint = false) {
	Friend_mode_context_line(text, true);
	friend_hint_pinned  = hint;
	friend_hint_shown   = hint ? Friend_space_hint() : std::string();
	friend_hint_at      = static_cast<uint32>(SDL_GetTicks());
	friend_hint_changed = true;
}

// Putting the party in order (Shift+O; defined with the pad's keys).
static bool Friend_party_ordering();
static void Friend_party_order_frame();

// A pick's name for the notices.
static std::string Friend_target_name(const Actor* actor) {
	const std::string name = actor->get_name();
	return name.empty() ? std::string(Qotc_msg(qm::someone)) : name;
}

// The companion one leads stops fighting and waits for input again (it is
// on the wait schedule while led; an attack put it on the combat one).
static void Friend_mode_lead_stands(Actor* led) {
	led->set_target(nullptr);
	if (led->get_schedule_type() != Schedule::wait) {
		led->stop();
		led->set_schedule_type(Schedule::wait);
	}
}

// Combat mode on, the pick not (or no longer) attacked: the Avatar stands,
// or the host stops fighting for a guest's companion.
static void Friend_mode_stop_attack() {
	friend_attacking_pick = false;
	if (!gwin->in_combat()) {
		return;
	}
	if (Friend_mode_is_guest()) {
		if (friend_session.connected()) {
			friend_session.send_blob(Friend_mode_session::Blob_kind::guest_attack, {friend_attack_stop, 0, 0, 0, 0});
		}
	} else if (Actor* led = Friend_mode_led_companion()) {
		Friend_mode_lead_stands(led);
	} else {
		Friend_mode_take_manual();
		gwin->get_main_actor()->set_target(nullptr);
	}
}

void Friend_mode_combat_ended();

// Clearing the target in combat stops the attack: the Avatar (now
// manual) stands, or the host stops fighting for a guest's companion.
static void Friend_mode_clear_target() {
	if (!gwin->get_action_target()) {
		return;
	}
	gwin->set_action_target(nullptr);
	Friend_mode_target_notice(Qotc_msg(qm::no_target));
	Friend_mode_stop_attack();
}

// Out of combat the party may be picked too: the Avatar talks to them, a
// guest uses items and skills on them (2026-11-02: a guest picked only the
// Avatar and itself).
// Q cycling for the crosshair (Get_click): the party and oneself are
// offered in combat too, and a pick there is never attacked.
static bool friend_crosshair_cycle = false;
static bool friend_crosshair_things = false;    // E, as Q's above.

static bool Friend_is_party_pick(const Actor* own, const Actor* actor) {
	if (!own || !actor || !Friend_targeting_party || (gwin->in_combat() && !friend_crosshair_cycle)
		|| actor->is_dead()) {
		return false;
	}
	// Oneself (2026-10-26): potions, a healing pool, an item.  The Avatar
	// too (not in Exult's party list), for a companion one leads or a
	// guest.
	if (actor == own || actor == gwin->get_main_actor()) {
		return true;
	}
	return actor->is_in_party();
}

// Anyone Q may pick just now.
static bool Friend_is_pickable(const Actor* own, const Actor* actor) {
	return Friend_is_attack_target(own, actor) || Friend_is_party_pick(own, actor);
}

// E: things.  The picked container or body (Q picks people instead).
static Game_object_weak friend_object_target;
static bool             friend_object_in_window = false;    // It was picked in a window.
static uint32           friend_range_shown_until = 0;    // Ticks; after Q or E.

Game_object* Friend_mode_object_target() {
	return friend_object_target.lock().get();
}

// Q and E start again at the nearest once one has moved; standing still,
// they go on to the next (and past the last to "No target", then round).
static Tile_coord friend_cycle_at(-1, -1, -1);

// True (once) if 'own' has moved since the last Q or E.
static bool Friend_cycle_moved(const Actor* own) {
	const bool moved = own->get_tile() != friend_cycle_at;
	friend_cycle_at  = own->get_tile();
	return moved;
}

// With the pad pointer showing, L1 and R1 start at the one nearest it,
// not nearest the one played: flick it that way, then pick.  The next
// picks go on in that order (the pointer hides) till one moves.  In game
// coordinates.
static bool friend_cycle_aimed  = false;
static int  friend_cycle_aim_x  = 0;
static int  friend_cycle_aim_y  = 0;
// The crosshair (Get_click): where a pick last left the pointer.  Only the
// player moving it from there, by mouse or stick, starts Q and E again from
// the pointer; a pick moving it must not, or the pick is ever the nearest.
static int  friend_crosshair_left_x = 0;
static int  friend_crosshair_left_y = 0;

static void Friend_picture_middle(Game_object* obj, int& gx, int& gy);

// The pad pointer's window point in game coordinates.
static void Friend_pointer_in_game(float wx, float wy, int& gx, int& gy) {
	SDL_Window* window = gwin->get_win()->get_screen_window();
	float       rx     = 0;
	float       ry     = 0;
	SDL_RenderCoordinatesFromWindow(SDL_GetRenderer(window), wx, wy, &rx, &ry);
	gwin->get_win()->screen_to_game(static_cast<int>(rx), static_cast<int>(ry), gwin->get_fastmouse(), gx, gy);
}

// True if Q or E measure from the pointer; 'fresh' if it was just used
// (the cycle starts again).  'moved': Friend_cycle_moved's answer.
static bool Friend_cycle_aim(bool moved, bool& fresh) {
	fresh = false;
	if (friend_crosshair_cycle || friend_crosshair_things) {
		const int mx = Mouse::mouse()->get_mousex();
		const int my = Mouse::mouse()->get_mousey();
		// 3: the pick's aim, window pixels and back, isn't exact.
		if (std::abs(mx - friend_crosshair_left_x) > 3 || std::abs(my - friend_crosshair_left_y) > 3) {
			friend_crosshair_left_x = friend_cycle_aim_x = mx;
			friend_crosshair_left_y = friend_cycle_aim_y = my;
			friend_cycle_aimed = true;
			fresh              = true;
		}
		return friend_cycle_aimed;
	}
	float wx = 0;
	float wy = 0;
	if (Controller_pointer_at(wx, wy)) {
		Friend_pointer_in_game(wx, wy, friend_cycle_aim_x, friend_cycle_aim_y);
		friend_cycle_aimed = true;
		fresh              = true;
	} else if (moved) {
		friend_cycle_aimed = false;
	}
	return friend_cycle_aimed;
}

// How far 'obj' is from the pointer's aim, squared, in game pixels.
static int Friend_aim_distance(Game_object* obj) {
	int gx;
	int gy;
	Friend_picture_middle(obj, gx, gy);
	const int dx = gx - friend_cycle_aim_x;
	const int dy = gy - friend_cycle_aim_y;
	return dx * dx + dy * dy;
}

// Under a roof that is being drawn: inside a building while we are
// outside it (or in another one), where the roof hides it, so it can't be
// seen to be clicked on.  Exult skips drawing roofs at and above the lift
// of the roof over the one it follows (get_render_skip_lift).  Dungeons'
// ceilings work differently: never hidden there.
static bool Friend_is_hidden_by_roof(const Game_object* obj) {
	if (!obj || gwin->is_in_dungeon()) {
		return false;
	}
	// Inside, roofs at our level and above aren't drawn, ours nor the next
	// house's: what is found above a thing is the top of a wall it stands
	// against (2026-11-08: drawers by a wall, at lift 0 under a wall reaching
	// lift 4, were never offered).  Walls in between are the path check's.
	if (gwin->is_main_actor_inside()) {
		return false;
	}
	const Game_object* outer = obj->get_outermost();
	Map_chunk*         chunk = outer->get_chunk();
	if (!chunk) {
		return false;
	}
	chunk->setup_cache();
	// is_roof looks 4 lifts up.  A creature taller than that (a troll, a
	// cyclops, a dragon) blocks there itself and was its own roof, never
	// pickable (2026-10-28): for people, look above their heads.
	const int height = outer->get_info().get_3d_height();
	const int above  = outer->as_actor() ? std::max(0, height - 4) : 0;
	const int roof   = chunk->is_roof(outer->get_tx(), outer->get_ty(), outer->get_lift() + above);
	if (roof >= gwin->get_render_skip_lift()) {
		return false;
	}
	// A thing that reaches the roof stands under its eave, outside (a lamp
	// post by a house, 2026-10-23): seen, not hidden.  People keep the
	// plain rule.
	return outer->as_actor() || outer->get_lift() + height < roof;
}

// Who Q can pick: on screen, in range, not hidden under a roof; party
// members out of combat (last).
static std::vector<Actor*> Friend_target_candidates(Actor* own) {
	Actor_vector nearby;
	own->find_nearby_actors(nearby, c_any_shapenum, friend_attack_max_tiles);
	const TileRect      view = gwin->get_win_tile_rect();
	if (std::find(nearby.begin(), nearby.end(), own) == nearby.end()) {
		nearby.push_back(own);    // Oneself, if the search left one out.
	}
	std::vector<Actor*> foes;
	for (Actor* actor : nearby) {
		const Tile_coord at = actor->get_tile();
		if (Friend_is_pickable(own, actor) && view.has_point(at.tx, at.ty) && !Friend_is_hidden_by_roof(actor)) {
			foes.push_back(actor);
		}
	}
	return foes;
}

// Q (step 1) and Shift+Q (step -1): the next or previous person.  In combat
// mode a hostile pick is attacked at once.
static void Friend_mode_cycle_target(int step) {
	Actor* own = gwin->get_controlled_actor();
	if (!own || (Friend_mode_is_guest() && !gwin->has_network_friend_control()) || gwin->network_input_blocked()
		|| !gwin->player_can_act()) {
		return;
	}
	friend_range_shown_until     = SDL_GetTicks() + 2000;
	friend_object_target.reset();    // Q picks people, E things.
	const bool          fighting = gwin->in_combat();
	std::vector<Actor*> foes     = Friend_target_candidates(own);
	if (foes.empty()) {
		// Nothing on screen and within the range (40 tiles): say so, since
		// on a big screen something at the far edge may be out of it.
		Friend_mode_clear_target();
		Friend_mode_target_notice(Qotc_msg(qm::no_target_in_range));
		return;
	}
	// Nearest first; in combat mode hostiles come before everyone else, and
	// out of it the party comes last: everyone else, then the Avatar, then
	// the companions.  Aimed with the pad pointer: nearest it, the party
	// too (hostiles still first in combat mode).
	const bool       moved = Friend_cycle_moved(own);
	bool             fresh = false;
	const bool       aimed = Friend_cycle_aim(moved, fresh);
	const Tile_coord from  = own->get_tile();
	Actor*           avatar = gwin->get_main_actor();
	auto             rank  = [avatar, aimed](const Actor* actor) {
		return aimed ? 0 : actor == avatar ? 1 : actor->is_in_party() ? 2 : 0;
	};
	std::stable_sort(foes.begin(), foes.end(), [&](Actor* a, Actor* b) {
		const int ra = rank(a);
		const int rb = rank(b);
		if (ra != rb) {
			return ra < rb;
		}
		if (fighting) {
			const bool ha = Friend_is_hostile_target(own, a);
			const bool hb = Friend_is_hostile_target(own, b);
			if (ha != hb) {
				return ha;
			}
		}
		if (aimed) {
			return Friend_aim_distance(a) < Friend_aim_distance(b);
		}
		return from.distance(a->get_tile()) < from.distance(b->get_tile());
	});
	// Past the last (or, going back, the first) the pick clears; the next Q
	// starts again, as does one after walking or aiming.
	const auto current = moved || fresh ? foes.end() : std::find(foes.begin(), foes.end(), gwin->get_action_target());
	const int  count   = static_cast<int>(foes.size());
	int        index   = step < 0 ? count - 1 : 0;
	if (current != foes.end()) {
		index = static_cast<int>(current - foes.begin()) + step;
		if (friend_crosshair_cycle) {
			index = (index + count) % count;    // The crosshair loops: to aim at nothing, move it.
		} else if (index < 0 || index >= count) {
			Friend_mode_clear_target();
			return;
		}
	}
	// In combat mode a hostile pick is attacked at once; a peaceful one waits
	// for Space (and whatever was being attacked is let go).
	Actor* foe = foes[index];
	gwin->set_action_target(foe);
	if (fighting && !friend_crosshair_cycle && Friend_is_hostile_target(own, foe) && Friend_mode_attack_target(foe)) {
		return;
	}
	Friend_mode_target_notice(Qotc_msg(qm::targeting, Friend_target_name(foe)), true);
	Friend_mode_stop_attack();
}

// Once the Avatar fights through targeting, it attacks only what is picked:
// its attack mode is "manual" (the combat AI picks no foes of its own) until
// combat mode ends, when its own mode comes back (friend_saved_attack_mode;
// saves keep the own one).  Someone who never uses Q fights as U7 always did.

static void Friend_mode_take_manual() {
	Main_actor* avatar = gwin->get_main_actor();
	if (Friend_mode_is_guest() || !avatar || avatar->get_attack_mode() == Actor::manual) {
		return;    // Already (a fresh load brings the Avatar's own mode back).
	}
	friend_saved_attack_mode = avatar->get_attack_mode();
	avatar->set_attack_mode(Actor::manual, avatar->did_user_set_attack());
}

// Combat mode went off (toggle_combat): the Avatar gets its own attack mode
// back, and nothing is being attacked through targeting.
void Friend_mode_combat_ended() {
	friend_attacking_pick = false;
	if (Actor* led = Friend_mode_led_companion()) {
		Friend_mode_lead_stands(led);
	}
	Main_actor* avatar = gwin->get_main_actor();
	// Held, but put on the combat schedule by an attack (Friend_mode_fight):
	// toggle_combat leaves the held alone, so it waits again here.
	if (avatar && Friend_mode_is_held(avatar) && avatar->get_schedule_type() == Schedule::combat) {
		avatar->set_target(nullptr);
		avatar->set_schedule_type(Schedule::wait);
	}
	if (avatar && friend_saved_attack_mode >= 0 && avatar->get_attack_mode() == Actor::manual) {
		avatar->set_attack_mode(static_cast<Actor::Attack_mode>(friend_saved_attack_mode), avatar->did_user_set_attack());
	}
	friend_saved_attack_mode = -1;
}

// The one played goes for 'foe': on the combat schedule (a held party's
// Avatar wasn't put on it when combat mode came on, so it stood while the
// others fought), with the target, and woken if its fight had gone idle
// (start does nothing while it is already busy).  2026-10-28.
static void Friend_mode_fight(Actor* fighter, Actor* foe) {
	if (fighter->get_schedule_type() != Schedule::combat) {
		fighter->set_schedule_type(Schedule::combat);
	}
	fighter->set_target(foe);
	fighter->start(gwin->get_std_delay(), 0);
}

// Attack the picked target (combat mode is on): "Attacking Deer".  False
// if it can't be (a guest and a peaceful person: "The Avatar must do this").
bool Friend_mode_attack_target(Actor* foe, bool confirmed) {
	Actor* own = gwin->get_controlled_actor();
	if (!foe || !Friend_is_attack_target(own, foe)) {
		return false;
	}
	if (Friend_mode_is_guest()) {
		if (!Friend_mode_guest_request_attack(foe, confirmed)) {    // The host fights for our companion.
			return false;
		}
	} else if (Actor* led = Friend_mode_led_companion()) {
		// The companion one leads fights it, as the host fights for a
		// guest's companion; walking or clearing the target ends it.  A
		// peaceful person only after confirming, as for a guest.
		if (!led->can_act_charmed()) {
			return false;
		}
		const bool peaceful = foe->get_npc_num() > 0 && !Friend_guest_may_attack(foe);
		if (peaceful && !confirmed
			&& !Friend_confirmed(foe, Friend_confirm::attack, Qotc_msg(qm::attack_again_to, foe->get_name()))) {
			return false;
		}
		if (led->get_attack_mode() == Actor::flee) {
			led->set_attack_mode(Actor::nearest);
		}
		Friend_mode_fight(led, foe);
	} else {
		Main_actor* avatar = gwin->get_main_actor();
		if (!avatar->can_act_charmed()) {
			return false;
		}
		Friend_mode_take_manual();
		Friend_mode_fight(avatar, foe);    // As a double-click in combat mode.
	}
	Friend_mode_target_notice(Qotc_msg(qm::attacking, Friend_target_name(foe)), true);
	friend_attacking_pick = true;
	return true;
}

// The pick died while being attacked: the nearest hostile on screen is
// next (never a peaceful one), or nothing.
static void Friend_mode_target_next_hostile() {
	Actor* own = gwin->get_controlled_actor();
	if (!own || !gwin->in_combat()) {
		return;
	}
	const Tile_coord from = own->get_tile();
	Actor*           next = nullptr;
	for (Actor* actor : Friend_target_candidates(own)) {
		if (Friend_is_hostile_target(own, actor)
			&& (!next || from.distance(actor->get_tile()) < from.distance(next->get_tile()))) {
			next = actor;
		}
	}
	if (next) {
		gwin->set_action_target(next);
		Friend_mode_attack_target(next);
	}
}

// Combat mode came on: a hostile picked with Q is attacked.  A peaceful one
// isn't, so that turning on combat never starts a fight with townsfolk.
void Friend_mode_combat_started() {
	Actor* target = gwin->get_action_target();
	if (target && Friend_is_hostile_target(gwin->get_controlled_actor(), target)) {
		Friend_mode_attack_target(target);
	}
}

// The arrow over the target, red in combat mode and white otherwise: its own
// layer, placed over the target's head every frame at the world's scale, so
// it leaves nothing behind as the target moves and draws over roofs and
// trees.
static void Friend_mode_paint_target_arrow() {
	static int    layer   = -1;
	static int    painted = -1;    // The colors it has: combat mode, and 2 for a thing.
	static int    z       = -1;    // Its depth now: under windows, or over them.
	Image_window* iwin    = gwin->get_win();
	const Game_object_shared thing  = friend_object_target.lock();
	Game_object*             target = gwin->get_action_target();
	if (!target) {
		target = thing.get();
	}
	Shape_frame* frame = target ? target->get_shape() : nullptr;
	// A thing in a window is drawn in the window's own (scaled) layer.
	Gump* window = thing && target == thing.get() && friend_object_in_window
						   ? gwin->get_gump_man()->find_gump(thing.get())
						   : nullptr;
	const bool visible = target && frame && (target->get_chunk() || window) && !gwin->is_in_exult_menu();
	if (!visible) {
		if (layer >= 0 && iwin->layer_is_visible(layer)) {
			gwin->layer_set_visible(layer, false);
			gwin->set_painted();
		}
		return;
	}
	// A 9x6 arrow pointing down: red (or white) inside a black edge.
	constexpr int         aw         = 9;
	constexpr int         ah         = 6;
	constexpr const char* arrow[ah] = {"BBBBBBBBB", "BRRRRRRRB", ".BRRRRRB.", "..BRRRB..", "...BRB...", "....B...."};
	// On the world: under every window (gumps start at 1 << 18), so a
	// backpack covers it.  On a thing in a window: over the ordinary windows
	// (each is 1 << 18 plus its place), so it shows on the window; books and
	// dialogs (1 << 16 and 1 << 17 higher) still cover it.
	constexpr int world_mark_z  = 1 << 18;
	constexpr int window_mark_z = (1 << 18) + (1 << 16) - 1;
	const int     want_z        = window ? window_mark_z : world_mark_z - 1;
	if (layer < 0) {
		layer   = gwin->create_layer("Target arrow", aw, ah, 255, 0, want_z);
		painted = -1;
		z       = want_z;
		if (layer < 0) {
			return;
		}
	}
	if (z != want_z) {
		gwin->layer_set_z(layer, want_z);
		z = want_z;
	}
	// Red in combat, white out of it; green on a thing (E).
	const int fighting = thing && target == thing.get() ? 2 : gwin->in_combat() ? 1 : 0;
	if (painted != fighting) {
		Image_buffer8* lbuf = gwin->get_layer_ibuf(layer);
		if (!lbuf) {
			return;
		}
		const unsigned char fill
				= fighting == 2 ? static_cast<unsigned char>(gwin->get_pal()->find_color(15, 58, 15))
								: Shape_manager::get_instance()->get_special_pixel(fighting ? HIT_PIXEL : PROTECT_PIXEL);
		lbuf->fill8(255);
		for (int y = 0; y < ah; ++y) {
			for (int x = 0; x < aw; ++x) {
				if (arrow[y][x] != '.') {
					lbuf->put_pixel8(arrow[y][x] == 'R' ? fill : 0, x, y);
				}
			}
		}
		gwin->layer_set_dirty(layer);
		painted = fighting;
	}
	int x;
	int y;
	if (window) {
		window->get_shape_location(target, x, y);
	} else {
		gwin->get_shape_location(target, x, y);
	}
	const int left = x - frame->get_xleft();
	const int top  = y - frame->get_yabove();
	const int ax   = left + frame->get_width() / 2 - aw / 2;
	const int ay   = top - ah - 1;
	int       sx0;
	int       sy0;
	int       sx1;
	int       sy1;
	const int wl = window ? window->get_render_layer() : -1;
	if (wl >= 0 && iwin->layer_is_visible(wl)) {
		// Through the window's layer, as Gump_manager::map_game_to_gump
		// does the other way.
		iwin->layer_to_screen(wl, ax - window->layer_bounds.x, ay - window->layer_bounds.y, sx0, sy0);
		iwin->layer_to_screen(wl, ax + aw - window->layer_bounds.x, ay + ah - window->layer_bounds.y, sx1, sy1);
	} else {
		iwin->game_to_screen(ax, ay, false, sx0, sy0);
		iwin->game_to_screen(ax + aw, ay + ah, false, sx1, sy1);
	}
	gwin->layer_set_dest(layer, sx0, sy0, sx1 - sx0, sy1 - sy0);
	gwin->layer_set_visible(layer, true);
	gwin->set_painted();
}


// Walking in combat with a target picked stops the attack (the target stays
// picked; Space takes it up again).  A guest's walking already ends the
// host's attack for it.
static void Friend_mode_walking_stops_attack() {
	if (Friend_mode_is_guest() || !gwin->in_combat() || !gwin->get_action_target()) {
		return;
	}
	Main_actor* avatar = gwin->get_main_actor();
	friend_attacking_pick = false;
	if (Actor* led = Friend_mode_led_companion()) {
		if (led->get_target() || led->get_schedule_type() == Schedule::combat) {
			Friend_mode_lead_stands(led);
			Friend_mode_target_notice(Qotc_msg(qm::targeting, Friend_target_name(gwin->get_action_target())), true);
		}
		return;
	}
	if (avatar->get_target()) {
		Friend_mode_take_manual();
		avatar->set_target(nullptr);
		Friend_mode_target_notice(Qotc_msg(qm::targeting, Friend_target_name(gwin->get_action_target())), true);
	}
}

static bool Friend_thing_out_of_range(Actor* own, Game_object* obj);

// Every frame: drop the target once it is dead, gone or far off screen.
static void Friend_mode_check_target() {
	Actor* target = gwin->get_action_target();
	Actor* own    = gwin->get_controlled_actor();
	// A thing (E) goes when it is gone: on the map, taken or far off; in a
	// window, out of it or the window closed.
	if (const Game_object_shared thing = friend_object_target.lock()) {
		const bool gone = friend_object_in_window
								  ? !thing->get_owner() || !gwin->get_gump_man()->find_gump(thing.get())
								  : thing->get_owner() || !thing->get_chunk() || !own
											|| Friend_thing_out_of_range(own, thing.get());
		if (!Friend_keyboard_targeting || !own || gone) {
			friend_object_target.reset();
		}
	}
	if (!target) {
		// Gone while attacked: on a guest, a creature the host killed is
		// simply removed.  The next hostile, as for a death.
		if (friend_attacking_pick) {
			friend_attacking_pick = false;
			if (gwin->in_combat()) {
				Friend_mode_target_next_hostile();
				if (!gwin->get_action_target()) {
					Friend_mode_target_notice(Qotc_msg(qm::no_target));
				}
			}
		}
		return;
	}
	if (!Friend_keyboard_targeting || !own || !target->get_chunk()
		|| own->get_tile().distance(target->get_tile()) > friend_attack_max_tiles + 4) {
		Friend_mode_clear_target();
	} else if (!Friend_is_pickable(own, target)) {
		// Dead, or a party member once combat starts.  A kill moves on to
		// the next hostile.
		const bool next = friend_attacking_pick && gwin->in_combat() && target->is_dead();
		Friend_mode_clear_target();
		if (next) {
			Friend_mode_target_next_hostile();
		}
	} else if (friend_attacking_pick && gwin->in_combat() && !Friend_mode_is_guest()) {
		// Knocked out: Exult stops everyone attacking it, but the Avatar (or
		// the companion one leads) keeps at its pick until it is dead.
		Actor* led     = Friend_mode_led_companion();
		Actor* fighter = led ? led : gwin->get_main_actor();
		if (!fighter->get_target() && target->get_flag(Obj_flags::asleep)) {
			fighter->set_target(target);
		}
	}
}

// What E may offer, by group (the Targeting options page turns groups on
// and off).  Black Gate's shape classes lump a chair, a plate and a gem
// together, so the groups are our own lists, from the shapes that can be
// picked up (tools/friend-mode/pickup_items.py lists them); see
// docs/friend-mode/targeting-groups.md.  Weapons, armour and ammunition
// are loot by their game data; anything not listed is decor.
enum class Friend_thing_group { box, loot, decor, furniture, interactive, usable, sign };

// The group of a thing in the world (containers and bodies are 'box').
static Friend_thing_group Friend_thing_group_of(Game_object* obj) {
	static const std::unordered_set<int> loot{
			159, 178, 194, 285, 295, 296, 298, 330, 340, 377, 444, 581, 584, 585, 616, 627, 640, 641, 642, 644,
			645, 646, 648, 649, 650, 662, 668, 726, 728, 738, 746, 747, 754, 756, 760, 761, 769, 771,
			772, 785, 786, 790, 797, 827, 838, 839, 842, 877, 914, 915, 916, 921, 937, 955, 981,
			// Things quests ask for, from a scan of the scripts (2026-11-04):
			// iron bars (Trent's cage), stone chips, the orrery viewer, bee
			// stingers, sacks of wheat, and bale, spindle and dough, which
			// the loom and the oven want.
			264, 815, 770, 947, 677, 653, 654, 658};
	static const std::unordered_set<int> furniture{
			336, 338, 997, 873, 697, 704, 812, 813, 987, 992, 995, 1013};
	// Usable things (2026-10-23; was levers and switches): levers (787),
	// switches (788), the bucket (810), artist's equipment (823: pigments
	// and the paint brush) and the easel (837, was furniture); the gavel
	// below; beds (696, 1011) and the bedroll (583, was loot), 2026-10-29;
	// winches (949, 950: Trinsic's gate, 2026-10-31).  2026-11-01, from a
	// scan of every shape with a script that E never offered (fixed in the
	// map, so not something to pick up): the mining machine (410, the
	// mines' ore extractor), loom (261), spinning wheel (651), bellows
	// (431), wells (470, 740), water troughs (719, 741), keg and cask (258,
	// 434), chicken coop (210), laboratory burner (307), grandfather clocks
	// (252, 695), sundial (284), telescope (744), crystal ball (729), mirror
	// (848), harpsichord, xylophone and harp (689, 690, 745), the fair's
	// strength tester, Virtue Roulette Wheel, Triples and Rat Race (743,
	// 725, 809, 763), puppet show (503), stocks (708), guillotines (709,
	// 734) and archery target (735).  Vehicles (Friend_vehicle_action),
	// 2026-11-01: the gangplank (150 lowered, 781 raised), sails (251),
	// carts (301, 652, 660, 757, 773, 774), the draft horse (796) and the
	// flying carpet (840).  The pool of water (893, fountains: a drink;
	// was decor).  2026-11-04, from what the scripts of tools and quests
	// ask for: the forge's firepit (739, for the sword blank) and anvil (991,
	// was furniture), the Well of Souls (748), pedestals (577), the horns
	// that call the ferry (888), the Ferryman (155), the Dark Core (990),
	// the Enclosed Prism (968) and the giant bones with things in them
	// (418); the bleeding stone below.  Decor is what has no use.
	static const std::unordered_set<int> usable{
			583, 696, 787, 788, 810, 823, 837, 949, 950, 1011, 410, 261, 651, 431, 470, 740, 719, 741,
			258, 434, 210, 307, 252, 695, 284, 744, 729, 848, 689, 690, 745, 743, 725, 809, 763, 503,
			708, 709, 734, 735, 150, 781, 251, 301, 652, 660, 757, 773, 774, 796, 840, 893,
			739, 991, 748, 577, 888, 155, 990, 968, 418,
			831,    // The baking hearth (2026-11-08: Space bakes the dough there).
			702,    // Cannons (2026-11-08, were furniture): fire with a powder keg and a cannon ball beside.
			691, 692, 693,    // Lyre, lute, whistle (2026-11-12, were loot): Space plays, Alt+Space takes.
			267};   // The mysterious craft (2026-11-12, was decor): Space inspects (its tune).
	// Shutters, sconces, lit lamp, curtains, lamp post, and the secret
	// walls (828, 845) that slide open; the Abbey's door (250), metal walls
	// (303, 876) and portcullises (935, 936), which have door scripts.
	static const std::unordered_set<int> interactive{
			290, 291, 322, 372, 435, 481, 526, 657, 678, 828, 845, 889, 250, 303, 876, 935, 936};
	const Shape_info& info  = obj->get_info();
	const int         shape = obj->get_shapenum();
	const int         frame = obj->get_framenum();
	if (info.get_shape_class() == Shape_info::container || info.is_body_shape()) {
		return Friend_thing_group::box;
	}
	if (usable.count(shape) || (shape == 675 && frame == 0)    // 675 frame 0: the gavel.
		|| (shape == 863 && (frame == 0 || frame == 8 || frame == 9))    // Flour and what works dough (2026-11-08).
		|| (shape == 932 && (frame == 2 || frame == 3))) {     // The stone a pick cuts (the rest of 932 are trees).
		return Friend_thing_group::usable;
	}
	if (shape == 379 || shape == 820 || shape == 715) {    // Sign, plaque, tombstone.
		return Friend_thing_group::sign;
	}
	if (info.is_door() || interactive.count(shape)) {
		return Friend_thing_group::interactive;
	}
	if ((shape == 595 || shape == 701) && !obj->is_dragable()) {
		return Friend_thing_group::interactive;    // A torch fixed on a wall: lit or put out.
	}
	if (furniture.count(shape)) {
		return Friend_thing_group::furniture;
	}
	if (loot.count(shape) || (shape == 203 && frame == 10)    // 203 frame 10: the stone heart.
		|| info.get_weapon_info() || info.get_armor_info() || info.get_ammo_info()) {
		return Friend_thing_group::loot;
	}
	return Friend_thing_group::decor;
}

// What Space does to part of a ship, cart or the flying carpet, from the
// game's own scripts: the gangplank's shape says whether it is down (150)
// or up (781); sails, carts and the carpet are going while their barge is
// the one moving (Exult's answer to flag 10).  A message, or 0 for anything else.
// Driving is the Avatar's: guests aren't offered these.
static unsigned Friend_vehicle_action(Game_object* obj) {
	if (!GAME_BG) {
		return 0;
	}
	auto moving = [obj]() {
		Barge_object* barge = Get_barge(obj);    // A search: only for vehicles.
		return barge && barge == gwin->get_moving_barge();
	};
	switch (obj->get_shapenum()) {
	case 150:
		return qm::raise_gangplank;
	case 781:
		return qm::lower_gangplank;
	case 251:
		return moving() ? qm::furl_sails : qm::set_sail;
	case 301:
	case 652:
	case 660:
	case 757:
	case 773:
	case 774:
	case 796:
		return moving() ? qm::stop : qm::drive;
	case 840:
		return moving() ? qm::land : qm::fly;
	default:
		return 0;
	}
}

// E offers things within this many tiles, and a pick on the map is dropped
// once one is farther (2026-10-29: 18 for everything; containers and signs
// were the whole screen, and picks dropped at 44).  People (Q) keep their
// longer range.
constexpr int friend_thing_reach_tiles = 18;

static bool Friend_thing_out_of_range(Actor* own, Game_object* obj) {
	const Tile_coord at = obj->get_tile();
	return !gwin->get_win_tile_rect().has_point(at.tx, at.ty)
		   || own->get_tile().distance(at) > friend_thing_reach_tiles;
}

// Whether the options page lets E offer 'group'.
static bool Friend_thing_group_on(Friend_thing_group group) {
	switch (group) {
	case Friend_thing_group::box:
		return true;
	case Friend_thing_group::loot:
		return Friend_targeting_loot;
	case Friend_thing_group::decor:
		return Friend_targeting_decor;
	case Friend_thing_group::furniture:
		return Friend_targeting_furniture;
	case Friend_thing_group::interactive:
		return Friend_targeting_interactive;
	case Friend_thing_group::usable:
		return Friend_targeting_levers;
	case Friend_thing_group::sign:
		return Friend_targeting_signs;
	}
	return false;
}

// "10 gold coins", "sword": a thing's name for the notices (Exult's names
// already carry the quantity).
// A wand's charges (2026-12-05): the fire and lightning wands and the
// firedoom staff spend one a shot, kept in the quality; at none, combat
// swaps in another weapon.  -1 for anything without charges.
static int Friend_charges(const Game_object* obj) {
	const Shape_info&  info = obj->get_info();
	const Weapon_info* winf = info.get_weapon_info();
	return winf && winf->uses_charges() && info.has_quality() ? obj->get_quality() : -1;
}

// A charged thing not in hand: Ready comes before its use (2026-12-05: a
// wand's first action was to fire it, and Ready was second).
static bool Friend_ready_first(Actor* own, const Game_object* obj) {
	return own && Friend_charges(obj) >= 0 && own->find_readied(const_cast<Game_object*>(obj)) < 0;
}

static std::string Friend_thing_name(Game_object* obj) {
	if (GAME_BG && obj->get_shapenum() == 932 && obj->get_framenum() >= 2) {
		return Qotc_msg(qm::stone);    // Black Gate calls every frame of 932 a tree.
	}
	std::string name = obj->get_name();
	if (name.empty()) {
		name = Qotc_msg(qm::something);
	}
	const int charges = Friend_charges(obj);
	if (charges == 0) {
		return Qotc_msg(qm::no_charges, name);
	}
	if (charges == 1) {
		return Qotc_msg(qm::one_charge, name);
	}
	return charges > 0 ? Qotc_msg(qm::charges, {name, std::to_string(charges)}) : name;
}

// Part of a stack: "3 of arrows".
static std::string Friend_count_of(int count, Game_object* obj) {
	return Qotc_msg(qm::count_of, {std::to_string(count), Friend_thing_name(obj)});
}

// Several stacks of one thing at once: "40 arrows".
static std::string Friend_count_name(int count, Game_object* obj) {
	return Qotc_msg(qm::count, {std::to_string(count), Friend_thing_name(obj)});
}

// Space asks twice for a theft or a drop: the second Space must be on the
// same thing, for the same action, within 3 seconds.
static Game_object_weak friend_confirm_object;
static Friend_confirm   friend_confirm_action = Friend_confirm::none;
static uint32           friend_confirm_until  = 0;

// True on the second Space; on the first, shows 'ask' and remembers it.
static bool Friend_confirmed(Game_object* obj, Friend_confirm action, const std::string& ask) {
	const uint32 now = SDL_GetTicks();
	if (friend_confirm_action == action && friend_confirm_object.lock().get() == obj && now < friend_confirm_until) {
		friend_confirm_action = Friend_confirm::none;
		return true;
	}
	friend_confirm_object = weak_from_obj(obj);
	friend_confirm_action = action;
	friend_confirm_until  = now + 3000;
	Friend_mode_target_notice(ask);
	return false;
}

// Where taken things go: the backpack, else whatever the actor can hold.
static Container_game_object* Friend_pack_of(Actor* own) {
	Game_object*           pack      = own->get_readied(backpack);
	Container_game_object* container = pack ? pack->as_container() : nullptr;
	return container ? container : own;
}

// "How many?" for a stack, with Shift; 0 if cancelled.  Without Shift, all.
static int Friend_how_many(Game_object* obj, bool shift) {
	const int count = obj->get_quantity();
	if (!shift || count <= 1) {
		return count;
	}
	bool escaped = false;
	Friend_mode_next_modal_live();
	const int chosen = gwin->get_gump_man()->prompt_for_number(0, count, 1, count, nullptr, &escaped);
	return escaped ? 0 : chosen;
}

// After a take from a window, pick the next thing in it, so that Space
// again and again empties a chest.
static std::vector<Game_object*> Friend_window_candidates();
static void Friend_mode_pick_thing(Game_object* obj, bool in_window);
static void Friend_mode_pick_when_open(Game_object* container);

// After a take: the thing now at the taken one's place in the open
// windows' list ('index'), or the one before it if that was the last, so
// taking the 9th of 12 doesn't start the cycle over; none when empty.
static void Friend_mode_pick_next_in_window(int index = 0) {
	const std::vector<Game_object*> things = Friend_window_candidates();
	if (things.empty()) {
		friend_object_target.reset();
		Friend_mode_target_notice(Qotc_msg(qm::no_target));
	} else {
		const int last = static_cast<int>(things.size()) - 1;
		Friend_mode_pick_thing(things[std::clamp(index, 0, last)], true);
	}
}

// Where 'obj' is in the open windows' list (E's order), or 0.
static int Friend_window_index(Game_object* obj) {
	const std::vector<Game_object*> things = Friend_window_candidates();
	const auto                      at     = std::find(things.begin(), things.end(), obj);
	return at == things.end() ? 0 : static_cast<int>(at - things.begin());
}

static bool Friend_is_theft(Game_object* obj);

// Everything in 'from' into one's pack, asking once ('ask'; the second
// press on the same window takes) if any of it isn't one's to take.
// Shift+Space in a window and the window's take-all button.  True if
// something was taken.
bool Friend_mode_take_all(Container_game_object* from, Game_object* asker, const std::string& ask) {
	Actor* own = gwin->get_controlled_actor();
	if (!own || !from) {
		return false;
	}
	Container_game_object*          pack = Friend_pack_of(own);
	std::vector<Game_object_shared> all;
	bool                            theirs = false;    // Some of it isn't okay to take.
	{    // The iterator ends before anything moves.
		Object_iterator next(from->get_objects());
		while (Game_object* each = next.get_next()) {
			all.push_back(each->shared_from_this());
			theirs = theirs || !each->get_flag(Obj_flags::okay_to_take);
		}
	}
	if (all.empty()) {
		Friend_mode_target_notice(Qotc_msg(qm::nothing_to_take));
		return true;
	}
	// Asked about the window, not the thing picked (2026-11-29: the pick
	// moved on after the first press, so the second asked again and
	// "Steal all" never took anything).
	ignore_unused_variable_warning(asker);
	if (theirs && !gwin->is_in_dungeon() && !from->get_outermost()->get_flag(Obj_flags::in_party)
		&& !Friend_confirmed(from, Friend_confirm::take, ask)) {
		return false;
	}
	int taken = 0;
	for (const Game_object_shared& each : all) {
		if (!gwin->move_object(each.get(), gwin->get_gump_man()->find_gump(each.get()), pack)) {
			break;
		}
		++taken;
	}
	Friend_mode_target_notice(taken == 1          ? Qotc_msg(qm::took_one)
							  : taken             ? Qotc_msg(qm::took_count, std::to_string(taken))
							  : gwin->move_refused ? Qotc_msg(gwin->move_refused)
												   : Qotc_msg(qm::nothing_taken));
	return taken > 0;
}

// Taking 'obj' would be theft: not okay to take, outside dungeons, and not
// already the party's (Exult's own rule for a drag).
static bool Friend_is_theft(Game_object* obj) {
	return !obj->get_flag(Obj_flags::okay_to_take) && !gwin->is_in_dungeon()
		   && !obj->get_outermost()->get_flag(Obj_flags::in_party);
}

// Something to read: books, scrolls (letters and notes are scroll frames)
// and the cloth map.  Space reads it wherever it is; Shift+Space picks it
// up, or drops one's own.
static bool Friend_is_readable(const Game_object* obj) {
	// The spellbook opens as a book does, for whoever may cast from it (a guest's
	// only says "The Avatar must do this", so there it stays as it was).
	if (obj->as_spellbook() && !Friend_mode_is_guest()) {
		return true;
	}
	const int shape = obj->get_shapenum();
	return GAME_BG && (shape == 642 || shape == 797 || shape == 178);
}

// What Space says for one of those.
static const char* Friend_read_word(const Game_object* obj) {
	return Qotc_msg(obj->as_spellbook() ? qm::open : qm::read);
}

// Something on the map that Space uses rather than takes (Shift+Space
// takes it): what can be read, the gavel, the bucket, pools of water
// (fountains: a drink), and the guests' harmless ones (a telescope, a
// sundial).  A list, not every script: food
// or a gem on a merchant's table is taken, never eaten or "used".
static bool Friend_is_usable_thing(const Game_object* obj) {
	if (obj->as_spellbook()) {
		return Friend_is_readable(obj);    // In either game.
	}
	if (!GAME_BG) {
		return false;
	}
	const int shape = obj->get_shapenum();
	if (shape == 644) {
		return false;    // Gold: taken (its script is the coin toss).
	}
	return Friend_is_readable(obj) || (shape == 675 && obj->get_framenum() == 0)    // Gavel (a desk item).
		   || shape == 810 || shape == 893                                          // Bucket, pool of water.
		   || (Friend_craft_target(shape) >= 0                                      // Wool, thread, dough, shears (2026-11-08).
			   && Friend_mode_guest_item_use(shape, obj->get_framenum()) != Friend_item_use::none)
		   || Friend_mode_guest_local_item(obj) || Friend_mode_guest_usable_shape(shape);
}

// The word for Space's use of a thing: instruments play (2026-11-12),
// the mysterious craft is inspected, food is eaten and bottles drunk
// (2026-12-07), the rest are used.
static const char* Friend_use_word(const Game_object* obj) {
	if (GAME_BG) {
		switch (obj->get_shapenum()) {
		case 689:    // Harpsichord, xylophone, harp, lyre, lute, whistle, horn.
		case 690:
		case 745:
		case 691:
		case 692:
		case 693:
		case 888:
			return Qotc_msg(qm::play);
		case 267:
			return Qotc_msg(qm::inspect);
		case 873:
			return Qotc_msg(qm::sit);
		case 377:
			return Qotc_msg(qm::eat);
		case 616:
			return Qotc_msg(qm::drink);
		default:
			break;
		}
	}
	return Qotc_msg(qm::use);
}

// What Space uses on a thing that does nothing by itself: the tool whose
// script asks "on what?" and takes it.  Null for anything else.
struct Friend_tool {
	int      shape;
	unsigned use;               // "Use Pick" (a message).
	unsigned needs;             // "Needs a Pick".
	bool     craft = false;    // Wool, thread, dough: guests use them too.
};

static const Friend_tool* Friend_tool_for(const Game_object* obj) {
	static const Friend_tool pick{624, qm::use_pick, qm::needs_pick};
	static const Friend_tool blank{668, qm::use_sword_blank, qm::needs_sword_blank};
	static const Friend_tool cage{747, qm::use_soul_cage, qm::needs_soul_cage};
	// What the spinning wheel, loom and baking hearth work (2026-11-08).
	static const Friend_tool wool{653, qm::use_wool, qm::needs_wool, true};
	static const Friend_tool thread{654, qm::use_thread, qm::needs_thread, true};
	static const Friend_tool dough{658, qm::use_dough, qm::needs_dough, true};
	static const Friend_tool shears{698, qm::use_shears, qm::needs_shears, true};
	if (!GAME_BG) {
		return nullptr;
	}
	switch (obj->get_shapenum()) {
	case 651:
		return &wool;
	case 261:
		return &thread;
	case 831:
		return &dough;
	case 851:
		// Cloth one carries: Space cuts it into bandages.  On the map or
		// in a chest it is taken, as before.
		return obj->get_outermost()->as_actor() ? &shears : nullptr;
	case 932:
		return obj->get_framenum() >= 2 ? &pick : nullptr;    // The bleeding stone.
	case 739:
		return &blank;    // The firepit.
	case 748:
		return &cage;    // The Well of Souls.
	default:
		return nullptr;
	}
}

// Readying: an item meant to be worn or wielded.  Anything can be held in
// a hand, so a gem doesn't count: weapons, armour, and items whose own
// spot isn't a hand.
static bool Friend_is_wearable(Actor* own, Game_object* obj) {
	const Shape_info& info = obj->get_info();
	int               prefered;
	int               alt1;
	int               alt2;
	own->get_prefered_slots(obj, prefered, alt1, alt2);
	return info.get_weapon_info() || info.get_armor_info()
		   || (prefered != lhand && prefered != rhand && prefered != backpack
			   && prefered != belt && prefered >= 0);
}

// A torch (lit or not) or another light held in the hand: readied, though
// neither weapon nor armour (Friend_is_wearable leaves hand-held things out).
static bool Friend_is_hand_light(const Game_object* obj) {
	return obj->get_info().is_light_source() || (GAME_BG && (obj->get_shapenum() == 595 || obj->get_shapenum() == 701));
}

// The spot an item would go in, if free; -1 if none is.
static int Friend_free_spot(Actor* own, Game_object* obj) {
	int prefered;
	int alt1;
	int alt2;
	own->get_prefered_slots(obj, prefered, alt1, alt2);
	for (const int spot : {prefered, alt1, alt2}) {
		if (spot >= 0 && own->fits_in_spot(obj, spot)) {
			// The real spot of one that fills two (a cloak's neck is the
			// amulet's); add_readied knows the rest from the item.
			switch (spot) {
			case both_hands:
				return lhand;
			case lrgloves:
				return lfinger;
			case neck:
				return amulet;
			case scabbard:
				return belt;
			default:
				return spot;
			}
		}
	}
	return -1;
}

// Space on a worn or wielded thing in one's own inventory: off to the pack.
// On one in the pack: readied, swapping out what is in its spot.
// A thing in a party member's window (their paperdoll or pack), not one's
// own, on the host and in single player (the Avatar is the party
// administrator): that member, else null.  Space readies, swaps or puts
// away on them; Shift+Space takes it into one's own pack (2026-10-25,
// controller-plan.md, "Items and equipment").  A guest's Space takes, as
// before.
static Actor* Friend_window_member(Actor* own, Game_object* obj, bool in_window) {
	Game_object* outer = obj->get_outermost();
	Actor*       owner = outer ? outer->as_actor() : nullptr;
	if (!in_window || !owner || owner == own || Friend_mode_is_guest()) {
		return nullptr;
	}
	return owner == gwin->get_main_actor() || owner->is_in_party() ? owner : nullptr;
}

// Alt+Space on a worn stack (arrows, bolts): some of it back into the
// wearer's pack (how many).  True if it was such a stack.
static bool Friend_mode_put_some_away(Actor* wearer, Game_object* obj, Gump* window) {
	if (wearer->find_readied(obj) < 0 || obj->get_quantity() <= 1) {
		return false;
	}
	Container_game_object* pack = Friend_pack_of(wearer);
	if (pack == wearer) {
		Friend_mode_target_notice(Qotc_msg(qm::no_backpack));
		return true;
	}
	const int count = Friend_how_many(obj, true);
	if (count > 0 && gwin->move_object(obj, window, pack, -1, count)) {
		Friend_mode_target_notice(Qotc_msg(qm::put_away_name, Friend_count_of(count, obj)));
	}
	return true;
}

static void Friend_mode_equip(Actor* own, Game_object* obj, Gump* window) {
	Container_game_object* pack = Friend_pack_of(own);
	if (own->find_readied(obj) >= 0) {
		if (pack == own) {
			Friend_mode_target_notice(Qotc_msg(qm::no_backpack));
		} else if (gwin->move_object(obj, window, pack)) {
			Friend_mode_target_notice(Qotc_msg(qm::put_away_name, Friend_thing_name(obj)));
		}
		return;
	}
	int spot = Friend_free_spot(own, obj);
	std::vector<Game_object_shared> swapped;    // Taken off to make room.
	// Things for the hands go in their hand, swapping out what is there
	// (2026-12-05), never on the belt or back: a light (2026-11-25: it gives
	// light only in a hand) or a shield in the off hand, a weapon in the
	// weapon hand, a two-handed weapon in both.  A two-handed weapon held
	// goes too when the off hand is wanted.
	const bool two_handed = obj->get_info().get_ready_type() == both_hands;
	const int  hand       = Friend_is_hand_light(obj) ? rhand : two_handed ? lhand : Friend_hand_only(obj);
	if (hand >= 0) {
		std::vector<int> clear{hand};
		if (two_handed) {
			clear.push_back(rhand);
		} else if (hand == rhand && own->is_two_handed()) {
			clear.push_back(lhand);
		}
		bool room = true;
		for (const int each : clear) {
			Game_object* worn = own->get_readied(each);
			if (!worn || worn == obj) {
				continue;
			}
			const Game_object_shared keep = worn->shared_from_this();
			if (pack == own || !gwin->move_object(worn, gwin->get_gump_man()->find_gump(worn), pack)) {
				Friend_mode_target_notice(Qotc_msg(qm::no_room));
				room = false;
				break;
			}
			swapped.push_back(keep);
		}
		spot = room && own->fits_in_spot(obj, hand) ? hand : -1;
	} else if (spot < 0) {
		int prefered;
		int alt1;
		int alt2;
		own->get_prefered_slots(obj, prefered, alt1, alt2);
		// The spot itself (a two-handed weapon's is the left hand, and it
		// needs the right free too).
		int main = prefered;
		if (main == both_hands) {
			main = lhand;
		} else if (main == lrgloves) {
			main = lfinger;
		} else if (main == neck) {
			main = amulet;
		} else if (main == scabbard) {
			main = belt;
		}
		std::vector<int> spots{main};
		if (prefered == both_hands) {
			spots.push_back(rhand);
		}
		for (const int each : spots) {
			Game_object* worn = own->get_readied(each);
			if (!worn) {
				continue;
			}
			// Held first: a stack like the one being readied (arrows onto
			// arrows) merges into it in the pack and is gone (2026-11-30: a
			// guest crashed here).  Then the whole stack is readied.
			const Game_object_shared keep = worn->shared_from_this();
			if (pack == own || !gwin->move_object(worn, gwin->get_gump_man()->find_gump(worn), pack)) {
				Friend_mode_target_notice(Qotc_msg(qm::no_room));
				break;
			}
			swapped.push_back(keep);
		}
		spot = Friend_free_spot(own, obj);
	}
	Gump* from = gwin->get_gump_man()->find_gump(obj);
	if (spot < 0 || !gwin->move_object(obj, from ? from : window, own, spot)) {
		// Couldn't: what was taken off goes back on.
		for (const Game_object_shared& worn : swapped) {
			if (!worn->get_owner() && !worn->get_chunk()) {
				continue;    // Merged into a stack in the pack.
			}
			const int back = Friend_free_spot(own, worn.get());
			if (back >= 0) {
				gwin->move_object(worn.get(), gwin->get_gump_man()->find_gump(worn.get()), own, back);
			}
		}
		if (spot < 0) {
			Friend_mode_target_notice(Qotc_msg(qm::cant_ready));
		}
		return;
	}
	Friend_mode_target_notice(Qotc_msg(qm::readied, Friend_thing_name(obj)));
}

// Space with a pick.
//
// A person out of combat is talked to (a guest gets its usual answer, a
// merchant or "The Avatar must do this").  In combat mode the pick is
// attacked, peaceful or not (after walking stopped an attack, again);
// while the Avatar is already attacking it, Space pauses combat as before
// (in single player only: there is no pausing in co-op).
//
// A thing (E), 2026-10-22 (docs/friend-mode/feedback-2026-10-22.md, C1):
// - on the map, a container or body opens; a door, lamp, lever, piece of
//   furniture, or a thing with a use (Friend_is_usable_thing: books,
//   scrolls, the gavel, the bucket) is used or read.  Alt takes it
//   instead, if it can be taken.  Anything else is taken (Alt: how many).
//   Shift does nothing on the map.
// - in someone else's window: a book is read and a bag opens, Alt+Space
//   takes them; anything else Space takes and Alt+Space splits (how
//   many); Shift+Space takes everything there (2026-10-29).
// - one's own: used, read, readied or put away; what has none of those
//   is dropped where the crosshair says (Friend_mode_drop_where), as
//   Shift+Space drops anything; Alt+Space drops some (how many).
// Not okay to take: asks first.
//
// False if Space should do its usual thing.
// The party for Space: the Avatar and the companions (Exult's party list
// leaves the Avatar out).
static bool Friend_is_party_or_avatar(const Actor* actor) {
	return actor && (actor == gwin->get_main_actor() || actor->is_in_party());
}

// May 'own' open this one's paperdoll from Space?  The host and single
// player any member's (the party administrator); a guest only its own.
static bool Friend_may_view_character(const Actor* own, const Actor* actor) {
	return actor == own || (!Friend_mode_is_guest() && Friend_is_party_or_avatar(actor));
}

// People with a conversation have an NPC number and a script of their
// own; a deer or a rat has neither.
static bool Friend_has_conversation(const Actor* actor) {
	return actor->get_npc_num() > 0 && gwin->get_usecode()->function_exists(actor->get_usecode());
}

static bool Friend_is_merchant(int npc_num);

// Space may talk to them: the Avatar (the host, single player, leading a
// companion or not) to anyone with a conversation; a guest only to the
// merchants and trainers (2026-11-02: others said "The Avatar must do this").
static bool Friend_may_talk(const Actor* actor) {
	return Friend_has_conversation(actor) && (!Friend_mode_is_guest() || Friend_is_merchant(actor->get_npc_num()));
}

static std::string Friend_key_label(const std::string& key);
static const char* Friend_third_key();
static std::string Friend_with_key(const std::string& action, const std::string& key);

// Space on a thing that needs a tool: the party's tool used on it, its "on
// what?" answered.  The tool's own script says if it must be held.  False
// if this thing has none, or for a guest (who has the crosshair).
// The tool 'own' (a guest's companion) or, for the host, the party has:
// one its script works (dough only once it is dough, frames 1 and 2).
static Game_object* Friend_find_tool(Actor* own, const Friend_tool& tool) {
	auto works = [&tool](Game_object* each) {
		return each && (!tool.craft || Friend_mode_guest_item_use(each->get_shapenum(), each->get_framenum())
										   != Friend_item_use::none);
	};
	std::vector<Actor*> people;
	if (Friend_mode_is_guest()) {
		people.push_back(own);
	} else {
		Actor* party[9];
		const int count = gwin->get_party(party, 1);
		people.assign(party, party + count);
	}
	for (Actor* person : people) {
		Game_object_vector all;
		if (person) {
			person->get_objects(all, tool.shape, c_any_qual, c_any_framenum);
		}
		for (Game_object* each : all) {
			if (works(each)) {
				return each;
			}
		}
	}
	return nullptr;
}

static bool Friend_mode_use_tool_on(Game_object* obj) {
	const Friend_tool* tool = Friend_tool_for(obj);
	if (!tool || (Friend_mode_is_guest() && !tool->craft)) {
		return false;
	}
	Actor*       own   = gwin->get_controlled_actor();
	Game_object* found = Friend_find_tool(own, *tool);
	if (!found) {
		Friend_mode_target_notice(Qotc_msg(tool->needs));
		return true;
	}
	if (Friend_mode_is_guest()) {
		Friend_mode_request_item_use(found, obj);    // The host runs it, its "on what?" answered.
		return true;
	}
	if (tool->craft) {
		// This one (dough, not the flour beside it), by whoever carries it.
		Usecode_machine* usecode = gwin->get_usecode();
		Game_object*     old_target;
		Tile_coord*      old_tile;
		usecode->save_intercept(old_target, old_tile);
		usecode->intercept_click_on_item(obj);
		Actor* carrier = found->get_outermost()->as_actor();
		Actor* const before
				= carrier && carrier != gwin->get_main_actor() ? Friend_mode_set_usecode_walker(carrier) : nullptr;
		found->activate();
		if (carrier && carrier != gwin->get_main_actor()) {
			Friend_mode_set_usecode_walker(before);
		}
		usecode->restore_intercept(old_target, old_tile);
		return true;
	}
	Usecode_machine* usecode = gwin->get_usecode();
	Game_object*     old_target;
	Tile_coord*      old_tile;
	usecode->save_intercept(old_target, old_tile);
	usecode->intercept_click_on_item(obj);
	gwin->activate_item(tool->shape);
	usecode->restore_intercept(old_target, old_tile);
	return true;
}

// Dropping by Space or the item menu (2026-11-04): the crosshair says where,
// as Penumbra's plaques and other puzzles care.  E (or the pad's D-pad) aims
// at a thing, Q at a person, the mouse or right stick anywhere; a click or
// Space drops there.  Space with nothing aimed drops at one's feet, so two
// Spaces still drop at one's feet.
static bool friend_drop_cursor = false;    // Get_click: Space answers, aimed or not.
static int  friend_drop_start_x = 0;       // Where the pointer was: not moved, not aimed.
static int  friend_drop_start_y = 0;
static Game_object* friend_drop_item = nullptr;    // What's being dropped.
static Game_object* Friend_crosshair_pick();
static void         Friend_picture_middle(Game_object* obj, int& gx, int& gy);

// What Space would drop on now: the pick if the pointer is on it ('on');
// else true if the pointer has moved, for there; else false, one's feet.
static bool Friend_drop_aimed(Game_object*& on) {
	const int mx = Mouse::mouse()->get_mousex();
	const int my = Mouse::mouse()->get_mousey();
	auto near = [mx, my](int gx, int gy) {
		return std::abs(mx - gx) <= 6 && std::abs(my - gy) <= 6;
	};
	on = Friend_crosshair_pick();
	if (on && on != friend_drop_item) {
		int gx;
		int gy;
		Friend_picture_middle(on, gx, gy);
		if (near(gx, gy)) {
			return true;
		}
	}
	on = nullptr;
	return !near(friend_drop_start_x, friend_drop_start_y);
}

// What dropping on 'person' does, as Actor::drop has it: the party take it,
// anyone else has it land by them.
static std::string Friend_drop_on_person(Actor* person) {
	if (!person->is_in_party()) {
		return Qotc_msg(qm::drop_by, Friend_target_name(person));
	}
	return friend_drop_item && friend_drop_item->get_outermost() == person
				   ? std::string(Qotc_msg(qm::keep))
				   : Qotc_msg(qm::give_to_name, Friend_target_name(person));
}

// A chest, crate or body on the map takes what's dropped on it (unlike a
// drag, where it lands on top).  A locked one doesn't.
static bool Friend_drop_goes_inside(Game_object* thing) {
	return thing != friend_drop_item && thing->as_container() && !thing->as_actor()
		   && Friend_thing_group_of(thing) == Friend_thing_group::box && !thing->get_info().is_container_locked();
}

// What the pointer alone is on, if dropping there does more than set it
// down: a party member or an open chest.  Not with a window over it.
static Game_object* Friend_drop_under(int x, int y) {
	if (gwin->get_gump_man()->find_gump(x, y)) {
		return nullptr;
	}
	Game_object* under  = gwin->find_object(x, y);
	Actor*       person = under ? under->as_actor() : nullptr;
	return under && ((person && person->is_in_party()) || Friend_drop_goes_inside(under)) ? under : nullptr;
}

// The hint under "Drop X where?": what Space does, as the pointer moves.
static std::string Friend_drop_hint() {
	Game_object* on = nullptr;
	if (!Friend_drop_aimed(on)) {
		return Friend_with_key(Qotc_msg(qm::at_your_feet), "Space") + "  "
			   + Qotc_msg(qm::aim, Qotc_msg(Controller_last_input_is_pad() ? qm::aim_pad : qm::aim_keys));
	}
	if (!on) {
		on = Friend_drop_under(Mouse::mouse()->get_mousex(), Mouse::mouse()->get_mousey());
	}
	if (!on) {
		return Friend_with_key(Qotc_msg(qm::drop_here), "Space");
	}
	if (Actor* person = on->as_actor()) {
		return Friend_with_key(Friend_drop_on_person(person), "Space");
	}
	return Friend_with_key(Qotc_msg(Friend_drop_goes_inside(on) ? qm::put_in : qm::drop_on, Friend_thing_name(on)), "Space");
}

// Battle orders: aim the crosshair (Space takes the pick; Q and E cycle).  What
// it found, or null on Escape or nothing there.
Game_object* Friend_mode_aim_for_orders(const std::string& prompt) {
	Friend_mode_target_notice(prompt);
	int x = -1;
	int y = -1;
	friend_orders_aiming = true;
	const bool answered  = Get_click(x, y, Mouse::greenselect);
	friend_orders_aiming = false;
	return answered ? gwin->find_object(x, y) : nullptr;
}

// 'more' (Drop all, 2026-11-14): the same item's other ones, dropped whole
// where the first goes.
static bool Friend_mode_drop_where(Game_object* obj, int count, const std::vector<Game_object*>& more = {}) {
	const Game_object_shared keep = obj->shared_from_this();
	std::vector<Game_object_shared> keep_more;
	int                             total = count;
	for (Game_object* each : more) {
		keep_more.push_back(each->shared_from_this());
		total += each->get_quantity();
	}
	const std::string name = !more.empty()                  ? Friend_count_name(total, obj)
							 : count < obj->get_quantity() ? Friend_count_of(count, obj)
														   : Friend_thing_name(obj);
	if (gwin->get_action_target()) {
		Friend_mode_clear_target();    // A foe picked earlier isn't where this goes.
	}
	Friend_mode_target_notice(Qotc_msg(qm::drop_where, name));
	friend_drop_start_x = Mouse::mouse()->get_mousex();
	friend_drop_start_y = Mouse::mouse()->get_mousey();
	int x = -1;
	int y = -1;
	friend_drop_item   = obj;
	friend_drop_cursor = true;
	Mouse::aim_hidden  = true;    // Till the player starts to aim (Friend_mode_click_wait_poll).
	const bool answered = Get_click(x, y, Mouse::greenselect);
	Mouse::aim_hidden  = false;
	friend_drop_cursor = false;
	if (!answered) {
		friend_drop_item = nullptr;
		Friend_mode_target_notice(Qotc_msg(qm::not_dropped));
		return false;
	}
	Game_object* on = nullptr;
	if (x < 0 && Friend_drop_aimed(on) && !on) {    // Space: where the hint said.
		x = Mouse::mouse()->get_mousex();
		y = Mouse::mouse()->get_mousey();
	}
	if (!on && x >= 0) {
		on = Friend_drop_under(x, y);
	}
	const bool inside = on && Friend_drop_goes_inside(on);
	friend_drop_item  = nullptr;
	// A guest: the host takes drops within 16 tiles of its companion, and
	// one further went back into the pack (2026-11-14).  Say so first.
	if (Friend_mode_is_guest() && !inside && x >= 0) {
		const Tile_coord spot(gwin->get_scrolltx() + x / c_tilesize, gwin->get_scrollty() + y / c_tilesize, 0);
		const Tile_coord at = gwin->get_controlled_actor()->get_tile();
		if (std::max(std::abs(spot.tx - at.tx), std::abs(spot.ty - at.ty)) > friend_guest_drop_tiles) {
			Friend_mode_target_notice(Qotc_msg(qm::too_far_to_drop));
			return false;
		}
	}
	auto drop_one = [&](Game_object* item, int how_many) {
		Gump* from = gwin->get_gump_man()->find_gump(item);
		return on || x >= 0 ? gwin->drop_object_at(item, from, x, y, how_many, on, inside)
							: gwin->move_object(item, from, nullptr, -1, how_many);
	};
	const bool dropped = drop_one(obj, count);
	int        left    = 0;    // Of the others, how many didn't go.
	if (dropped) {
		for (const Game_object_shared& each : keep_more) {
			// Still where it was (a guest's resend may have changed things).
			if (each->get_owner() && !drop_one(each.get(), each->get_quantity())) {
				++left;
			}
		}
	}
	Friend_mode_target_notice(!dropped ? Qotc_msg(qm::cant_drop_there)
							  : left   ? Qotc_msg(qm::dropped_some, std::to_string(left))
									   : Qotc_msg(qm::dropped, name));
	return dropped;
}

// Locks (2026-11-01): a locked chest or door picked with E.  Space unlocks
// it with a key that fits (K does too), else picks the lock with a
// lockpick where Black Gate's lockpick works on it.
enum class Friend_lock { none, key, pick, locked };

// The key or lockpick 'own' would use: a guest only its own, the host and
// single player anyone's in the party (as Try_keys_on).
static Game_object* Friend_lock_tool(Actor* own, int shape, int quality) {
	Game_object_vector found;
	if (Friend_mode_is_guest()) {
		return own && own->get_objects(found, shape, quality, c_any_framenum) ? found[0] : nullptr;
	}
	Actor*    party[10];
	const int count = gwin->get_party(&party[0], 1);
	for (int i = 0; i < count; ++i) {
		found.clear();
		if (party[i]->get_objects(found, shape, quality, c_any_framenum)) {
			for (Game_object* each : found) {
				if (!each->inside_locked()) {
					return each;
				}
			}
		}
	}
	return nullptr;
}

// The keyring (2026-11-25, the Keyring mod's keyring, sold where lockpicks
// are).  One list of keys for the party (Exult's Keyring, Serpent Isle's,
// saved as keyring.dat): any keyring opens what is on it, so a lost one is
// bought again with every key still on it.  A key dropped on a keyring
// goes onto it; the item menu adds all of them, or removes them.  The
// host keeps the list and sends it to guests (Blob_kind::keyring).
constexpr int friend_keyring_shape = 1100;
constexpr int friend_key_shape     = 641;

bool Friend_is_keyring(const Game_object* obj) {
	return GAME_BG && obj && obj->get_shapenum() == friend_keyring_shape;
}

static Keyring* Friend_keyring_keys() {
	return gwin->get_usecode()->getKeyring();
}

// Why this key stays off the ring (the mod's rules, a message), or 0.
static unsigned Friend_keyring_refusal(const Game_object* key) {
	switch (key->get_quality()) {
	case 255:    // Inn rooms: the innkeeper takes it back.
		return qm::innkeeper_key;
	case 254:    // Alagner's storeroom.
		return qm::alagner_key;
	default:
		return 0;
	}
}

// "Added 3 keys" (the count goes in as its name), "No keys to add".
static unsigned Friend_keys_added_msg(int added) {
	return added == 0 ? qm::no_keys_to_add : added == 1 ? qm::added_one_key : qm::added_keys;
}

// The keyrings the party carries show how many keys (frames 0 to 4).
static void Friend_keyring_show() {
	const int count = static_cast<int>(Friend_keyring_keys()->get_keys().size());
	Actor*    party[10];
	const int members = gwin->get_party(&party[0], 1);
	for (int i = 0; i < members; ++i) {
		Game_object_vector rings;
		party[i]->get_objects(rings, friend_keyring_shape, c_any_qual, c_any_framenum);
		for (Game_object* ring : rings) {
			const int frame = std::min(count, ring->get_num_frames() - 1);
			if (frame >= 0 && ring->get_framenum() != frame) {
				ring->change_frame(frame);
			}
		}
	}
}

// Host and single player: 'key' onto the ring.  True if it went (it is gone).
static bool Friend_keyring_add(Game_object* key, bool say) {
	if (!key || key->get_shapenum() != friend_key_shape) {
		return false;
	}
	if (const unsigned why = Friend_keyring_refusal(key)) {
		if (say) {
			Friend_mode_target_notice(Qotc_msg(why));
		}
		return false;
	}
	Friend_keyring_keys()->addkey(key->get_quality());
	key->remove_this();
	Friend_keyring_show();
	return true;
}

// Host and single player: every key 'who' carries (the whole party's, when
// null) onto the ring.  How many went.
static int Friend_keyring_add_all(Actor* who) {
	Actor*    party[10];
	int       members = 1;
	if (who) {
		party[0] = who;
	} else {
		members = gwin->get_party(&party[0], 1);
	}
	int added = 0;
	for (int i = 0; i < members; ++i) {
		Game_object_vector keys;
		party[i]->get_objects(keys, friend_key_shape, c_any_qual, c_any_framenum);
		for (Game_object* key : keys) {
			if (!key->inside_locked() && Friend_keyring_add(key, false)) {
				++added;
			}
		}
	}
	return added;
}

// Host and single player: every key off the ring, into 'who's pack (no
// bag: 2026-11-25, a bag each time piled up bags).  Keys that don't fit
// stay on the ring.  How many came off.
static int Friend_keyring_take_off(Actor* who) {
	const std::set<int> keys = Friend_keyring_keys()->get_keys();
	if (keys.empty() || !who) {
		return 0;
	}
	Container_game_object* pack  = Friend_pack_of(who);
	int                    taken = 0;
	for (const int qual : keys) {
		Game_object_shared key = gwin->get_map()->create_ireg_object(friend_key_shape, qual % 32);
		key->set_quality(qual);
		if (!pack->add(key.get(), false)) {
			break;    // Full: the rest stay on.
		}
		Friend_keyring_keys()->removekey(qual);
		++taken;
	}
	Friend_keyring_show();
	return taken;
}

// Does 'own' (a guest: its companion; else the party) carry a keyring with
// the key to 'quality' on it?  The keyring, or null.
static Game_object* Friend_keyring_with(Actor* own, int quality) {
	if (!GAME_BG || quality == c_any_qual || !Friend_keyring_keys()->checkkey(quality)) {
		return nullptr;
	}
	return Friend_lock_tool(own, friend_keyring_shape, c_any_qual);
}

// Host and single player: open (or lock) 'target' with its key from the
// ring, as the key itself does (its script, with the click answered).
// 'holder' carries the keyring.  False if the key isn't on it.
static bool Friend_keyring_open(Actor* holder, Game_object* target) {
	const int quality = target->get_quality();
	if (!holder || !Friend_keyring_keys()->checkkey(quality)) {
		return false;
	}
	// A key for the moment, in the holder's pack, used and taken away.
	Game_object_shared key = gwin->get_map()->create_ireg_object(friend_key_shape, quality % 32);
	key->set_quality(quality);
	key->set_flag(Obj_flags::is_temporary);
	// In the pack, not a free hand (readying it would run its script).
	Container_game_object* pack = Friend_pack_of(holder);
	if (!pack->add(key.get(), true)) {
		return false;
	}
	Usecode_machine* usecode = gwin->get_usecode();
	Game_object*     old_target;
	Tile_coord*      old_tile;
	usecode->save_intercept(old_target, old_tile);
	usecode->intercept_click_on_item(target);
	key->activate();
	usecode->restore_intercept(old_target, old_tile);
	key->remove_this();
	return true;
}

// K, E's unlock, or a keyring used: the key to 'target' from a keyring the
// party (a guest: its companion) carries.  False if none has it.
bool Friend_keyring_try_on(Game_object* target) {
	if (!target || !GAME_BG) {
		return false;
	}
	Actor*       own  = gwin->get_controlled_actor();
	Game_object* ring = Friend_keyring_with(own, target->get_quality());
	if (!ring) {
		return false;
	}
	if (Friend_mode_is_guest()) {
		Friend_mode_request_item_use(ring, target);    // The host turns it.
		return true;
	}
	Actor* holder = ring->get_outermost()->as_actor();
	return Friend_keyring_open(holder ? holder : own, target);
}

// A keyring double-clicked: as K, a click on what to open.
bool Friend_keyring_activate(Game_object* ring) {
	if (!Friend_is_keyring(ring)) {
		return false;
	}
	ActionTryKeys(nullptr);
	return true;
}

// A guest dropped a key on this keyring: the host, which holds the key,
// puts it on (Friend_mode_note_drag_drop).
static Game_object_weak friend_keyring_drop_ring;

// Game_object::drop: 'key' dropped on 'ring'.  True if it went onto the ring.
bool Friend_keyring_drop(Game_object* ring, Game_object* key) {
	if (!Friend_is_keyring(ring) || !key || key->get_shapenum() != friend_key_shape) {
		return false;
	}
	if (const unsigned why = Friend_keyring_refusal(key)) {
		Friend_mode_target_notice(Qotc_msg(why));
		return false;
	}
	if (!Friend_mode_is_guest()) {
		return Friend_keyring_add(key, true);
	}
	friend_keyring_drop_ring = weak_from_obj(ring);
	key->remove_this();    // On our copy; the host's list follows.
	return true;
}

// Guest: what the keyring message asks of the host.
enum Friend_keyring_request : unsigned char {
	friend_keyring_list     = 0,    // Host: the keys on it.
	friend_keyring_held_key = 1,    // Guest: the key the host holds for us, onto this keyring.
	friend_keyring_add_mine = 2,    // Guest: every key our companion carries.
	friend_keyring_add_one  = 3     // Guest: this key (its path follows the keyring's).
};

// Guest: ask the host to put keys on the ring ('ring': the keyring used;
// 'key': the one key, for friend_keyring_add_one).
static void Friend_keyring_request(Friend_keyring_request what, Game_object* ring, Game_object* key = nullptr) {
	std::vector<unsigned char> payload{static_cast<unsigned char>(what)};
	if (!Friend_put_path(payload, ring) || (key && !Friend_put_path(payload, key))) {
		return;
	}
	friend_session.send_blob(Friend_mode_session::Blob_kind::keyring, payload);
}

// Guest: a drop that put a key on a keyring.  True if it was one (sent).
static bool Friend_keyring_note_drop() {
	const Game_object_shared ring = friend_keyring_drop_ring.lock();
	friend_keyring_drop_ring.reset();
	if (!ring) {
		return false;
	}
	Friend_keyring_request(friend_keyring_held_key, ring.get());
	return true;
}

// Host: the keys on the ring, to guests when they change ('force': to all).
static std::vector<unsigned char> friend_keyring_sent;

static void Friend_mode_keyring_pass(bool force) {
	if (!GAME_BG) {
		return;
	}
	const std::set<int>&       keys = Friend_keyring_keys()->get_keys();
	std::vector<unsigned char> payload{friend_keyring_list};
	Friend_put16(payload, static_cast<int>(keys.size()));
	for (const int qual : keys) {
		Friend_put16(payload, qual);
	}
	if (force || payload != friend_keyring_sent) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::keyring, payload);
		friend_keyring_sent = std::move(payload);
	}
}

static int Friend_get16(const std::vector<unsigned char>& data, size_t& pos);

// Guest: the host's list of keys on the ring.
static void Friend_mode_apply_keyring(const std::vector<unsigned char>& data) {
	if (data.size() < 3 || data[0] != friend_keyring_list) {
		return;
	}
	size_t    pos   = 1;
	const int count = Friend_get16(data, pos);
	if (count < 0 || data.size() < 3 + 2 * static_cast<size_t>(count)) {
		return;
	}
	Keyring* keys = Friend_keyring_keys();
	keys->clear();
	for (int i = 0; i < count; ++i) {
		keys->addkey(Friend_get16(data, pos));
	}
}

// A key's script asked for its target and got a keyring (2026-12-12: as
// the Keyring mod did; Black Gate's key script, 0x281, only played a
// sound): the key goes onto the ring.  On the host, for anyone's key (a
// guest's comes here through its item use).  True if it was a key on a
// keyring; the script then gets no target.
bool Friend_key_onto_keyring(Game_object* key, Game_object* target) {
	if (!GAME_BG || !key || key->get_shapenum() != friend_key_shape || !Friend_is_keyring(target)
		|| Friend_mode_is_guest()) {
		return false;
	}
	const bool mine = key->get_outermost() == gwin->get_controlled_actor();
	if (Friend_keyring_add(key, mine) && mine) {
		Friend_mode_target_notice(Qotc_msg(Friend_keys_added_msg(1), std::to_string(1)));
	}
	Friend_mode_keyring_pass(false);
	return true;
}

// Host: a guest's keyring message.
static void Friend_mode_keyring_for_guest(
		const std::vector<unsigned char>& data, Actor* actor, Friend_held_item& held, int player) {
	if (!actor || data.empty() || !GAME_BG) {
		return;
	}
	size_t       pos  = 1;
	Game_object* ring = nullptr;
	Tile_coord   tile;
	if (!Friend_read_path(data, pos, ring, tile) || !Friend_is_keyring(ring) || !Friend_guest_may_touch(actor, ring)) {
		cout << "Friend Mode: refused guest keyring (no keyring of theirs)" << endl;
		if (data[0] == friend_keyring_held_key) {
			Friend_return_held_item(held);
		}
		Friend_force_item_resync(actor);
		return;
	}
	if (data[0] == friend_keyring_held_key) {
		Game_object* key = held.obj.get();
		if (!key || key->get_shapenum() != friend_key_shape) {
			Friend_return_held_item(held);
			Friend_force_item_resync(actor);
			return;
		}
		if (const unsigned why = Friend_keyring_refusal(key)) {
			Friend_mode_tell_guest(player, why);
			Friend_return_held_item(held);
			Friend_force_item_resync(actor);
			return;
		}
		const Game_object_shared keep = std::move(held.obj);    // Out of the hand...
		held                          = Friend_held_item();
		Friend_keyring_keys()->addkey(keep->get_quality());     // ...onto the ring.
		Friend_keyring_show();
	} else if (data[0] == friend_keyring_add_one) {
		Game_object* key = nullptr;
		if (!Friend_read_path(data, pos, key, tile) || !key || key->get_shapenum() != friend_key_shape
			|| key->get_outermost() != actor) {
			cout << "Friend Mode: refused guest keyring (not a key of theirs)" << endl;
		} else if (const unsigned why = Friend_keyring_refusal(key)) {
			Friend_mode_tell_guest(player, why);
		} else {
			Friend_keyring_add(key, false);
		}
	} else if (data[0] == friend_keyring_add_mine) {
		const int added = Friend_keyring_add_all(actor);
		Friend_mode_tell_guest(player, Friend_keys_added_msg(added), {std::to_string(added)});
	}
	Friend_force_item_resync(actor);
	Friend_mode_keyring_pass(false);
}

// The keyring's item menu: Add keys (everyone's, or a guest's own), and
// Remove keys (the host and single player: the ring is the party's).
static void Friend_keyring_actions(std::vector<Friend_menu_choice>& acts, Actor* own, const Game_object_shared& thing) {
	acts.push_back({Qotc_msg(qm::add_keys), [thing]() {
						if (Friend_mode_is_guest()) {
							Friend_keyring_request(friend_keyring_add_mine, thing.get());
							return;
						}
						const int added = Friend_keyring_add_all(nullptr);
						// The keyring stays picked, its hint with it (2026-11-25).
						Friend_mode_target_notice(Qotc_msg(Friend_keys_added_msg(added), {std::to_string(added)}), true);
					}});
	if (!Friend_mode_is_guest()) {
		acts.push_back({Qotc_msg(qm::remove_keys), [own]() {
							const bool any   = !Friend_keyring_keys()->get_keys().empty();
							const int  taken = Friend_keyring_take_off(own);
							Friend_mode_target_notice(!any         ? Qotc_msg(qm::no_keys_on_ring)
													  : taken == 1 ? Qotc_msg(qm::removed_one_key)
													  : taken      ? Qotc_msg(qm::removed_keys, std::to_string(taken))
																   : Qotc_msg(qm::no_room_for_keys),
													  true);
						}});
	}
}

static Friend_lock Friend_lock_of(Actor* own, Game_object* obj) {
	if (!GAME_BG || !own || !obj) {
		return Friend_lock::none;
	}
	const Shape_info& info  = obj->get_info();
	const bool        chest = info.is_container_locked();
	const int         state = obj->get_framenum() % 4;
	if (!chest && !(info.is_door() && state >= 2)) {
		return Friend_lock::none;
	}
	const int quality = obj->get_quality();
	if (Friend_lock_tool(own, 641, quality) || Friend_keyring_with(own, quality)) {    // A key, or on the keyring.
		return Friend_lock::key;
	}
	// The lockpick's script (shape 627): the locked chest (522) of quality
	// 0 or 255 (trapped), and locked doors (frame 2 of 4) of quality 0.
	const int  shape    = obj->get_shapenum();
	const bool pickable = chest ? shape == 522 && (quality == 0 || quality == 255)
								: state == 2 && quality == 0
										  && (shape == 270 || shape == 376 || shape == 432 || shape == 433);
	if (pickable && Friend_lock_tool(own, 627, c_any_qual)) {
		return Friend_lock::pick;
	}
	return Friend_lock::locked;
}

// Space on a lock: the key, or the lockpick.  False if it isn't locked.
static bool Friend_mode_unlock(Actor* own, Game_object* obj) {
	switch (Friend_lock_of(own, obj)) {
	case Friend_lock::none:
		return false;
	case Friend_lock::key:
		if (!Try_keys_on(obj)) {
			Friend_mode_target_notice(Qotc_msg(qm::no_key_fits));
		}
		return true;
	case Friend_lock::pick: {
		Game_object* pick = Friend_lock_tool(own, 627, c_any_qual);
		if (Friend_mode_is_guest()) {
			Friend_mode_request_item_use(pick, obj);
		} else {
			Usecode_machine* usecode = gwin->get_usecode();
			Game_object*     old_target;
			Tile_coord*      old_tile;
			usecode->save_intercept(old_target, old_tile);
			usecode->intercept_click_on_item(obj);    // The lockpick's "on what?".
			pick->activate();
			usecode->restore_intercept(old_target, old_tile);
		}
		return true;
	}
	case Friend_lock::locked:
		Friend_mode_target_notice(Qotc_msg(qm::locked));
		return true;
	}
	return false;
}

// K with a thing picked: the party's keys on it, with no crosshair.  False
// with no pick, so K asks for a click as in Exult.
bool Friend_mode_try_keys_on_pick() {
	const Game_object_shared thing = friend_object_target.lock();
	if (!thing) {
		return false;
	}
	if (!Try_keys_on(thing.get())) {
		Friend_mode_target_notice(Friend_lock_of(gwin->get_controlled_actor(), thing.get()) == Friend_lock::none
										  ? Qotc_msg(qm::not_locked)
										  : Qotc_msg(qm::no_key_fits));
	}
	return true;
}

// Wait (2026-12-12): the Avatar passes time without a bed, picking itself
// and pressing Shift+Space.  The host's (or a single player's) only, as
// sleep is; guests get the new time with the clock.
static bool Friend_may_wait(const Actor* own) {
	return own && own == gwin->get_main_actor() && !Friend_mode_is_guest();
}

static void Friend_mode_wait() {
	Main_actor* avatar = gwin->get_main_actor();
	if (!avatar || avatar->is_dead() || !avatar->can_act()) {
		return;
	}
	if (gwin->get_moving_barge()) {
		Friend_mode_target_notice(Qotc_msg(qm::cant_wait_sailing));
		return;
	}
	// Not in a fight, nor with anyone hostile about (as for sleep).
	bool foes = gwin->in_combat();
	if (!foes) {
		Actor_vector near;
		avatar->find_nearby_actors(near, c_any_shapenum, 20);
		for (Actor* each : near) {
			if (!each->is_dead() && Friend_is_hostile_target(avatar, each)) {
				foes = true;
				break;
			}
		}
	}
	if (foes) {
		Friend_mode_target_notice(Qotc_msg(qm::cant_wait_enemies));
		return;
	}
	const std::vector<std::string> labels{Qotc_msg(qm::wait_one_hour), Qotc_msg(qm::wait_hours, "2"),
										  Qotc_msg(qm::wait_hours, "4"), Qotc_msg(qm::wait_until_morning),
										  Qotc_msg(qm::wait_until_evening)};
	const int picked = Controller_choose(Qotc_msg(qm::wait_how_long), labels);
	if (picked < 0) {
		return;
	}
	Game_clock* clock = gwin->get_clock();
	const int   now   = clock->get_hour() * 60 + clock->get_minute();
	auto        until = [now](int hour) {
        const int left = (hour * 60 - now + 24 * 60) % (24 * 60);
        return left ? left : 24 * 60;
	};
	static const int hours[] = {1, 2, 4};
	const int minutes = picked < 3 ? hours[picked] * 60 : until(picked == 3 ? 6 : 18);
	// As the game's sleep: fade out, the clock on (NPCs to their new
	// schedules), fade back in.
	constexpr int fade_cycles = 20;
	gwin->get_pal()->fade(fade_cycles, 0);
	clock->increment(minutes);
	gwin->set_all_dirty();
	gwin->paint();
	clock->reset_palette();
	gwin->get_pal()->fade(fade_cycles, 1);
	// "It is now 6 pm": whole sentences, so each player reads it in their
	// own language; only the hour (1-12) travels.
	const int hour = clock->get_hour();
	Friend_mode_announce(Qotc_note(hour < 12 ? qm::waited_until_am : qm::waited_until_pm,
								   {std::to_string(hour % 12 == 0 ? 12 : hour % 12)}));
}

static bool Friend_mode_space(bool shift, bool alt) {
	Actor*                   own    = gwin->get_controlled_actor();
	Actor*                   target = gwin->get_action_target();
	const Game_object_shared thing  = friend_object_target.lock();
	// With nothing picked, Space is the game's own key: combat pause.  Once
	// paused it always resumes, or a pick made during the pause would trap it.
	if (!own || (!target && !thing) || Combat::is_paused()) {
		return false;
	}
	const bool fighting = gwin->in_combat();
	// In combat, Space on a foe always (re)starts the attack by whoever one
	// plays, even if the Avatar already has it (2026-10-28: it bailed out
	// there, so a led companion never attacked the Avatar's foe, and an
	// Avatar whose fight had stalled stayed still).
	if (!thing && fighting && !shift && !Friend_is_attack_target(own, target)) {
		return false;
	}
	if (gwin->network_input_blocked() || !gwin->player_can_act()) {
		return true;
	}
	// Picked outside, then went indoors: the roof hides it now.
	if (Friend_is_hidden_by_roof(thing ? thing.get() : target)) {
		Friend_mode_target_notice(Qotc_msg(qm::cant_see, thing ? Friend_thing_name(thing.get()) : Friend_target_name(target)));
		return true;
	}
	// People (2026-10-26).  Oneself: Space views one's character.
	if (!thing && target == own) {
		if (shift && Friend_may_wait(own)) {
			Friend_mode_wait();    // Shift+Space on oneself, the Avatar: Wait.
		} else {
			own->show_inventory();
		}
		return true;
	}
	// The party (the Avatar too): Shift+Space views their character; Space
	// talks, as below.
	if (!thing && Friend_is_party_or_avatar(target)) {
		if (shift) {
			if (Friend_may_view_character(own, target)) {
				target->show_inventory();
			}
			return true;
		}
		if (!fighting && Friend_may_talk(target)) {
			gwin->double_clicked_object(target);
		}
		return true;
	}
	// Anyone else: a hostile one is attacked by Space, Shift+Space attacks
	// anyone; combat mode comes on by itself (a peaceful person only after
	// asking again).
	if (!thing && (shift || (!fighting && Friend_is_hostile_target(own, target)))) {
		const bool peaceful = target->get_npc_num() > 0 && !Friend_mode_is_hostile(own, target);
		if (peaceful && !fighting
			&& !Friend_confirmed(target, Friend_confirm::attack, Qotc_msg(qm::attack_again, Friend_target_name(target)))) {
			return true;
		}
		if (!fighting) {
			gwin->toggle_combat();
		}
		Friend_mode_attack_target(target, true);
		return true;
	}
	if (!thing) {
		if (!fighting) {
			// Talk.  A deer or a rabbit has nothing to say: Space does nothing
			// (a guest's double-click there said "The Avatar must do this").
			if (Friend_may_talk(target)) {
				gwin->double_clicked_object(target);
			}
		} else {
			Friend_mode_attack_target(target);
		}
		return true;
	}
	Game_object*      obj    = thing.get();
	Gump*             window = friend_object_in_window ? gwin->get_gump_man()->find_gump(obj) : nullptr;
	const bool        mine   = obj->get_outermost() == own;
	if (!cheat.in_hack_mover() && !mine && !Fast_pathfinder_client::is_grabable(own, obj->get_outermost())) {
		Friend_mode_target_notice(Qotc_msg(qm::too_far));
		return true;
	}
	if (shift && !alt && GAME_BG && obj->get_shapenum() == 251 && !obj->get_owner() && Friend_dock_ready()) {
		Friend_dock_now();    // The sails near a shore: Shift+Space docks.
		return true;
	}
	const bool plain = !shift && !alt;
	// The party's packs: Space, Shift+Space and Alt+Space are the first three
	// of the thing's actions (as the hint lists them).
	if (const std::vector<Friend_menu_choice> acts = Friend_inventory_actions(own, thing); !acts.empty()) {
		const std::size_t which = plain ? 0 : shift ? 1 : 2;
		if (which < acts.size()) {
			acts[which].run();
		}
		return true;
	}
	// Something to read: Space reads it wherever it is, and Alt+Space takes
	// it (2026-10-29: in a window Space took it).
	const bool readable = Friend_is_readable(obj);
	if (readable && plain) {
		gwin->double_clicked_object(obj, window != nullptr || mine);
		return true;
	}
	// A party member's window: Space uses, readies, swaps or puts away on
	// them (or opens a bag); Alt+Space puts some of a worn stack away.  It is
	// all the player's own, so nothing is taken from one to another
	// (2026-11-14): Shift+Space, and Space on what has no other action,
	// gives it to someone in the party.
	Actor* member = Friend_window_member(own, obj, window != nullptr);
	if (member) {
		if (plain && Friend_ready_first(member, obj)) {
			Friend_mode_equip(member, obj, window);
			return true;
		}
		if (plain && Friend_window_use(member, obj)) {
			gwin->double_clicked_object(obj, true);    // The abacus, food, the wand's crosshair...
			return true;
		}
		if (plain && Friend_is_wearable(member, obj)) {
			Friend_mode_equip(member, obj, window);
			return true;
		}
		if (plain && obj->as_container()) {
			gwin->double_clicked_object(obj, true);
			return true;
		}
		if (alt) {
			Friend_mode_put_some_away(member, obj, window);
			return true;
		}
		if (obj->is_dragable() && !Friend_mode_is_guest()) {    // Giving is the Avatar's.
			Friend_mode_give(obj);
		}
		return true;
	}
	// One's own.  Space: use, ready or put away; what has none of those is
	// dropped where the crosshair says, as Shift+Space drops anything;
	// Alt+Space drops some (how many), or on a worn stack puts some away.
	if (mine) {
		if (alt && Friend_mode_put_some_away(own, obj, window)) {
			return true;
		}
		if (plain && Friend_tool_for(obj) && Friend_mode_use_tool_on(obj)) {
			return true;    // Cloth: cut with the shears (2026-11-08).
		}
		if (plain && Friend_ready_first(own, obj)) {
			Friend_mode_equip(own, obj, window);
		} else if (plain && (obj->as_container() || obj->usecode_exists())) {
			gwin->double_clicked_object(obj, true);
		} else if (plain && Friend_is_wearable(own, obj)) {
			Friend_mode_equip(own, obj, window);
		} else {
			const int count = Friend_how_many(obj, alt);
			const int index = window ? Friend_window_index(obj) : 0;
			if (count > 0 && Friend_mode_drop_where(obj, count) && window && friend_object_in_window) {
				Friend_mode_pick_next_in_window(index);    // Stay in place.
			}
		}
		return true;
	}
	// On the map, a container or body opens, and a door, lamp, lever, piece
	// of furniture or thing with a use is used; Shift takes it instead, if
	// it can be taken.
	const Friend_thing_group group = Friend_thing_group_of(obj);
	const bool               use   = !window
							 && ((group != Friend_thing_group::loot && group != Friend_thing_group::decor)
								 || Friend_is_usable_thing(obj));
	// Alt+Space takes what Space opens, reads or uses, whole; on anything
	// else it splits a stack (2026-10-29: Shift+Space took these, which in
	// a window means take all).
	const bool whole = use || readable || obj->as_container();
	if (use && plain && Friend_mode_unlock(own, obj)) {
		return true;
	}
	if (use && plain && Friend_mode_use_tool_on(obj)) {
		return true;
	}
	if (use && plain) {
		if (group == Friend_thing_group::box && obj->as_container()) {
			Friend_mode_pick_when_open(obj);    // Its first thing, once it opens.
		}
		gwin->double_clicked_object(obj);
		return true;
	}
	if (use && !(alt && obj->is_dragable())) {
		return true;    // Shift, or nothing to take.
	}
	// In someone else's window, a bag opens as on the map.
	if (plain && window && !member && obj->as_container()) {
		Friend_mode_pick_when_open(obj);
		gwin->double_clicked_object(obj, true);
		return true;
	}
	// Shift+Space on the map: nothing (take all is a window's).
	if (shift && !window) {
		return true;
	}
	// Shift in someone else's window: everything there (in a party member's,
	// Shift+Space takes just this one).
	if (shift && window && !member) {
		// The pick stays while it asks, so the question isn't covered.
		if (Friend_mode_take_all(obj->get_owner(), obj, Qotc_msg(qm::take_all_again, Friend_key_label("Shift+Space")))) {
			Friend_mode_pick_next_in_window();
		}
		return true;
	}
	Container_game_object* pack = Friend_pack_of(own);
	if (Friend_is_theft(obj)
		&& !Friend_confirmed(obj, Friend_confirm::take, Qotc_msg(qm::steal_again, Friend_key_label(alt ? Friend_third_key() : "Space")))) {
		return true;
	}
	const int         count = Friend_how_many(obj, alt && !whole);
	const std::string name  = count < obj->get_quantity()
									 ? Friend_count_of(count, obj)
									 : Friend_thing_name(obj);
	const int index = window ? Friend_window_index(obj) : 0;
	if (count > 0 && gwin->move_object(obj, window, pack, -1, count)) {
		Friend_mode_target_notice(Qotc_msg(qm::took, name));
		if (window) {
			Friend_mode_pick_next_in_window(index);
		} else {
			friend_object_target.reset();
		}
	} else if (count > 0) {
		// Why (2026-11-25: a backpack with a bag worn in its place was
		// silently not taken: it didn't fit in the bag).
		Friend_mode_target_notice(Qotc_msg(gwin->move_refused ? gwin->move_refused : qm::cant_take));
	}
	return true;
}

// What Space (and Shift+Space) would do with the pick, by the same rules
// as Friend_mode_space, for the line under "Targeting ...".
static bool Friend_is_merchant(int npc_num);

// A face button's name as a glyph for the hint line: '\x01' and a letter,
// drawn by Friend_paint_glyph (the PlayStation shapes, the Xbox letters).
// Other names stay text ("L2", "LB").
static std::string Friend_pad_glyph(const std::string& label) {
	static const std::pair<const char*, char> glyphs[]
			= {{"Cross", 'c'}, {"Circle", 'o'}, {"Square", 's'}, {"Triangle", 't'},
			   {"A", 'A'},     {"B", 'B'},      {"X", 'X'},      {"Y", 'Y'}};
	for (const auto& [name, code] : glyphs) {
		if (label == name) {
			return std::string("\x01") + code;
		}
	}
	return label;
}

// A key named in a hint ("Space", "Shift+Space", "Alt+Space", "C"), or,
// when the pad was the last thing used, its button: the Cross or A glyph,
// "L2+" and the glyph (controller.cc names them as printed on the pad).
// A Mac's keyboard says Option, not Alt.
static std::string Friend_key_label(const std::string& key) {
	if (!Controller_last_input_is_pad()) {
		// The keys' own names stay English here ("Space", the code's words);
		// shown, in the player's language.
		if (key == "Space") {
			return Qotc_msg(qm::key_space);
		}
		if (key == "Shift+Space") {
			return Qotc_msg(qm::key_shift_space);
		}
		if (key == "Ctrl+Space") {
			return Qotc_msg(qm::key_ctrl_space);
		}
		if (key == "Alt+Space") {
#ifdef __APPLE__
			return Qotc_msg(qm::key_option_space);
#else
			return Qotc_msg(qm::key_alt_space);
#endif
		}
#ifdef __APPLE__
		if (key.rfind("Alt+", 0) == 0) {
			return "Option+" + key.substr(4);
		}
#endif
		return key;
	}
	const std::string act = Friend_pad_glyph(Controller_label(Controller_action::target_act));
	std::string       button;
	if (key == "Space") {
		button = act;
	} else if (key == "Shift+Space" || key == "Alt+Space") {
		const std::string held
				= Controller_label(key[0] == 'S' ? Controller_action::shift : Controller_action::alt);
		if (!held.empty() && !act.empty()) {
			button = held + "+" + act;
		}
	} else if (key == "C") {
		button = Friend_pad_glyph(Controller_label(Controller_action::key_binding, "TOGGLE_COMBAT"));
	} else if (key == "Ctrl+Space") {
		// The item menu: the button held (controller-plan.md, "Items").
		// (A held button's: the tap map has none, 2026-11-14.)
		const std::string held = Friend_pad_glyph(Controller_hold_label(Controller_action::item_menu));
		const std::string tap  = Friend_pad_glyph(Controller_label(Controller_action::item_menu));
		button                 = !held.empty() ? Qotc_msg(qm::hold_button, held) : tap;
	}
	return button.empty() ? key : button;
}

// An action and its key, as the hint shows them: "Take (Space)".
static std::string Friend_with_key(const std::string& action, const std::string& key) {
	return Qotc_msg(qm::with_key, {action, Friend_key_label(key)});
}

// The hint's third key (2026-12-07): Ctrl+Space on a keyboard, the third
// action, or More when there are more.  It was Option/Alt+Space, which
// other apps' shortcuts often take (it did nothing, with no sign why).
// When Ctrl+Space is taken too (a lone Ctrl tap, twice: the Space never
// came), U does it, and the hint says so; the pad keeps its Alt + act.
static bool friend_ctrl_space_taken        = false;
static bool friend_ctrl_space_taken_loaded = false;

static bool Friend_ctrl_space_taken() {
	if (!friend_ctrl_space_taken_loaded) {
		friend_ctrl_space_taken_loaded = true;
		std::string taken;
		config->value("config/friend/ctrl_space_taken", taken, "no");
		friend_ctrl_space_taken = taken == "yes";
	}
	return friend_ctrl_space_taken;
}

static void Friend_set_ctrl_space_taken(bool taken) {
	Friend_ctrl_space_taken();
	if (friend_ctrl_space_taken == taken) {
		return;
	}
	friend_ctrl_space_taken = taken;
	config->set("config/friend/ctrl_space_taken", taken ? "yes" : "no", true);
	if (taken) {
		Friend_mode_notice(Qotc_msg(qm::third_key_taken, std::string("U")));
	}
	gwin->set_all_dirty();
}

// The third action's key, and More's.
static const char* Friend_third_key() {
	if (Controller_last_input_is_pad()) {
		return "Alt+Space";
	}
	return Friend_ctrl_space_taken() ? "U" : "Ctrl+Space";
}

static const char* Friend_more_key() {
	return Controller_last_input_is_pad() ? "Ctrl+Space" : Friend_third_key();
}

// What Space, Shift+Space and Alt+Space do to the pick (2026-11-14).
struct Friend_hint_parts {
	std::string space, shift, alt;
};

// The item menu's entries for the pick, by label (Friend_space_hint).
static std::vector<std::string> Friend_item_menu_labels();

// The hint's line with Space's and Shift+Space's actions; all three are in
// 'parts' (Friend_space_hint adds Alt+Space's, or "More").
static std::string Friend_space_hint_line(Friend_hint_parts& parts) {
	Actor*                   own    = gwin->get_controlled_actor();
	Actor*                   target = gwin->get_action_target();
	const Game_object_shared thing  = friend_object_target.lock();
	if (!own || (!target && !thing)) {
		return {};
	}
	auto two = [&parts](const std::string& space, const std::string& shift, const std::string& alt = {}) {
		std::string line = Friend_with_key(space, "Space");
		if (!shift.empty()) {
			line += "  " + Friend_with_key(shift, "Shift+Space");
		}
		parts = {space, shift, alt};
		return line;
	};
	// People (2026-10-26): oneself, Space views one's character; the party,
	// Space talks and Shift+Space views theirs; anyone else, Space talks
	// and Shift+Space attacks (combat mode coming on by itself).
	if (!thing && target == own) {
		return two(Qotc_msg(qm::view_character), Friend_may_wait(own) ? Qotc_msg(qm::wait) : "");
	}
	if (!thing) {
		if (!gwin->in_combat()) {
			const bool talks = Friend_may_talk(target);
			const std::string attack = Friend_with_key(Qotc_msg(qm::attack), "Shift+Space");
			if (Friend_is_party_or_avatar(target)) {
				const bool view = Friend_may_view_character(own, target);
				if (talks) {
					return two(Qotc_msg(qm::talk), view ? Qotc_msg(qm::view_character) : "");
				}
				return view ? Friend_with_key(Qotc_msg(qm::view_character), "Shift+Space") : std::string();
			}
			if (Friend_is_hostile_target(own, target)) {
				return two(Qotc_msg(qm::attack), "");    // Space attacks a hostile one.
			}
			if (talks) {
				return two(Qotc_msg(qm::talk), Qotc_msg(qm::attack));
			}
			// A guest talks only to merchants and trainers (the Avatar does):
			// just the action there is (2026-11-01: was "Avatar only" first).
			return attack;
		}
		if (!Friend_is_attack_target(own, target)) {
			return {};
		}
		const bool attacking = !Friend_mode_is_guest() && gwin->get_main_actor()->get_target() == target;
		return two(attacking ? Qotc_msg(qm::pause) : Qotc_msg(qm::attack), "");
	}
	Game_object* obj    = thing.get();
	const bool   window = friend_object_in_window;
	const bool   mine   = obj->get_outermost() == own;
	const bool   stack  = obj->get_quantity() > 1;
	// Taking it would be a crime: "Steal" (Space asks again first).
	const std::string take = Friend_is_theft(obj) ? Qotc_msg(qm::steal) : Qotc_msg(qm::take);
	const std::string some = stack ? Qotc_msg(qm::split) : "";
	// A party member's window: ready / put away on them, Shift takes.
	if (Actor* member = Friend_window_member(own, obj, window)) {
		const bool        worn = member->find_readied(obj) >= 0;
		// No Take between party members (2026-11-14): Give.
		const std::string give = obj->is_dragable() && !Friend_mode_is_guest() ? Qotc_msg(qm::give_to) : "";
		const std::string away = worn && stack ? Qotc_msg(qm::put_some_away) : "";
		if (Friend_is_readable(obj)) {
			return two(Friend_read_word(obj), give, away);
		}
		if (Friend_ready_first(member, obj)) {
			return two(Qotc_msg(qm::ready), give, away);
		}
		if (Friend_window_use(member, obj)) {
			return two(Friend_use_word(obj), give, away);
		}
		if (Friend_is_wearable(member, obj)) {
			return two(worn ? Qotc_msg(qm::put_away) : Qotc_msg(qm::ready), give, away);
		}
		if (obj->as_container()) {
			return two(Qotc_msg(qm::open), give, away);
		}
		return give.empty() ? std::string() : two(give, "", away);
	}
	if (mine) {
		const std::string drop = stack ? (own->find_readied(obj) >= 0 ? Qotc_msg(qm::put_some_away) : Qotc_msg(qm::drop_some)) : "";
		if (Friend_is_readable(obj)) {
			return two(Friend_read_word(obj), Qotc_msg(qm::drop), drop);
		}
		if (const Friend_tool* tool = Friend_tool_for(obj); tool && tool->craft) {
			return two(Qotc_msg(tool->use), Qotc_msg(qm::drop), drop);
		}
		if (GAME_BG && obj->get_shapenum() == 863 && obj->get_framenum() == 0) {
			return two(Qotc_msg(qm::pour_flour), Qotc_msg(qm::drop), drop);
		}
		if (Friend_ready_first(own, obj)) {
			return two(Qotc_msg(qm::ready), Qotc_msg(qm::drop), drop);
		}
		if (obj->as_container() || obj->usecode_exists()) {
			return two(obj->as_container() ? Qotc_msg(qm::open) : Friend_use_word(obj), Qotc_msg(qm::drop), drop);
		}
		if (Friend_is_wearable(own, obj)) {
			return two(own->find_readied(obj) >= 0 ? Qotc_msg(qm::put_away) : Qotc_msg(qm::ready), Qotc_msg(qm::drop), drop);
		}
		return two(Qotc_msg(qm::drop), "", drop);
	}
	// Someone else's window: Shift+Space takes all ("Steal all" if any of
	// it would be theft; nothing when it's the only thing there); Alt+Space
	// takes what Space reads or opens, and splits a stack.
	if (window) {
		std::string all;
		if (Container_game_object* from = obj->get_owner()) {
			int  count  = 0;
			bool steals = false;
			Object_iterator next(from->get_objects());
			while (Game_object* each = next.get_next()) {
				++count;
				steals = steals || Friend_is_theft(each);
			}
			if (count > 1) {
				all = steals ? Qotc_msg(qm::steal_all) : Qotc_msg(qm::take_all);
			}
		}
		if (Friend_is_readable(obj)) {
			return two(Friend_read_word(obj), all, take);
		}
		if (obj->as_container()) {
			return two(Qotc_msg(qm::open), all, take);
		}
		return two(take, all, some);
	}
	// The map: Alt+Space takes what Space uses; Shift+Space does nothing.
	const std::string pick_up = obj->is_dragable() ? take : "";
	switch (Friend_lock_of(own, obj)) {
	case Friend_lock::key:
		return two(Qotc_msg(qm::unlock), "", pick_up);
	case Friend_lock::pick:
		return Qotc_msg(qm::locked) + std::string("  ") + two(Qotc_msg(qm::pick_lock), "", pick_up);
	case Friend_lock::locked:
		parts = {"", "", pick_up};    // Only the third key's.
		return pick_up.empty() ? std::string(Qotc_msg(qm::locked))
							   : Qotc_msg(qm::locked) + std::string("  ") + Friend_with_key(pick_up, Friend_third_key());
	case Friend_lock::none:
		break;
	}
	if (const unsigned drive = Friend_vehicle_action(obj)) {
		if (obj->get_shapenum() == 251 && Friend_dock_ready()) {
			return two(Qotc_msg(drive), Qotc_msg(qm::button_dock), pick_up);    // Shift+Space docks.
		}
		return two(Qotc_msg(drive), "", pick_up);
	}
	if (const Friend_tool* tool = Friend_tool_for(obj); tool && (tool->craft || !Friend_mode_is_guest())) {
		return two(Qotc_msg(tool->use), "");
	}
	if (Friend_is_usable_thing(obj)) {
		const char* what = Friend_is_readable(obj)       ? Friend_read_word(obj)
						   : obj->get_shapenum() == 893 ? Qotc_msg(qm::drink)
						   : GAME_BG && obj->get_shapenum() == 863 && obj->get_framenum() == 0 ? Qotc_msg(qm::pour_flour)
																							   : Friend_use_word(obj);
		return two(what, "", pick_up);
	}
	switch (Friend_thing_group_of(obj)) {
	case Friend_thing_group::box:
		return two(Qotc_msg(qm::open), "", pick_up);
	case Friend_thing_group::sign:
		return two(Qotc_msg(qm::read), "");
	case Friend_thing_group::usable:
		if (GAME_BG && (obj->get_shapenum() == 583 || obj->get_shapenum() == 696 || obj->get_shapenum() == 1011)) {
			return two(Qotc_msg(qm::sleep), "", pick_up);    // Beds and the bedroll.
		}
		return two(Friend_use_word(obj), "", pick_up);
	case Friend_thing_group::interactive:
	case Friend_thing_group::furniture:
		return two(Qotc_msg(qm::use), "", pick_up);
	default:
		return two(take, "", some);
	}
}

// What Space, Shift+Space and Alt+Space do to the pick; when the item menu
// (Ctrl+Space, the pad's button held) has more than those three, the first
// two and "More" (2026-11-14: players didn't know the menu was there, and a
// fourth crowded the line).
static std::string Friend_space_hint() {
	if (friend_drop_cursor) {
		return Friend_drop_hint();
	}
	const Game_object_shared thing = friend_object_target.lock();
	// The party's packs: the actions in order; all of them when three or
	// fewer, else the first two and More (a cup: Drop, Give; bolts: Ready,
	// Drop, More, which has Split and Give).
	if (thing && !friend_drop_cursor) {
		const std::vector<Friend_menu_choice> acts = Friend_inventory_actions(gwin->get_controlled_actor(), thing);
		if (!acts.empty()) {
			const char* const        keys[] = {"Space", "Shift+Space", Friend_third_key()};
			const std::size_t        shown  = acts.size() <= 3 ? acts.size() : 2;
			std::string              text;
			for (std::size_t i = 0; i < shown; ++i) {
				text += (i ? "  " : "") + Friend_with_key(acts[i].label, keys[i]);
			}
			if (shown < acts.size()) {
				text += "  " + Friend_with_key(Qotc_msg(qm::more), Friend_more_key());
			}
			return text;
		}
	}
	Friend_hint_parts parts;
	const std::string line = Friend_space_hint_line(parts);
	if (line.empty() || !thing) {
		return line;
	}
	bool more = false;
	for (const std::string& label : Friend_item_menu_labels()) {
		if (label != parts.space && label != parts.shift && label != parts.alt) {
			more = true;
			break;
		}
	}
	if (more) {
		return line + "  " + Friend_with_key(Qotc_msg(qm::more), Friend_more_key());
	}
	return parts.alt.empty() ? line : line + "  " + Friend_with_key(parts.alt, Friend_third_key());
}

// What the hint's third key does now: its third action (true), or the
// item menu (More, or no third action).  As Friend_space_hint decides.
static bool Friend_third_is_action() {
	const Game_object_shared thing = friend_object_target.lock();
	if (thing) {
		const std::vector<Friend_menu_choice> acts = Friend_inventory_actions(gwin->get_controlled_actor(), thing);
		if (!acts.empty()) {
			return acts.size() == 3;
		}
	}
	Friend_hint_parts parts;
	if (Friend_space_hint_line(parts).empty() || parts.alt.empty()) {
		return false;
	}
	if (thing) {
		for (const std::string& label : Friend_item_menu_labels()) {
			if (label != parts.space && label != parts.shift && label != parts.alt) {
				return false;    // More.
			}
		}
	}
	return true;
}

// Ctrl+Space (or U): the third action, or the item menu.
static void Friend_mode_item_menu();

static void Friend_mode_third_key() {
	if (!friend_drop_cursor && Friend_third_is_action()) {
		Friend_mode_space(false, true);
	} else {
		Friend_mode_item_menu();
	}
}

// The newest open container window (the list runs oldest to newest), or
// null.
static Gump* Friend_newest_window() {
	Gump* newest = nullptr;
	for (Gump* gump : *gwin->get_gump_man()) {
		if (gump && gump->get_container() && !gump->is_persistent()) {
			newest = gump;
		}
	}
	return newest;
}

// The things in 'gump' in reading order, as they show: rows top to bottom,
// each left to right.  Items' positions are their shapes' hot spots, so
// where each is drawn is used instead, and tops within a few pixels of a
// row's first are that row (a loose grid isn't exactly level).
// Paperdolls keep their spots' order.
static std::vector<Game_object*> Friend_window_reading_order(Gump* gump) {
	std::vector<Game_object*> inside;
	Object_iterator           next(gump->get_container()->get_objects());
	while (Game_object* obj = next.get_next()) {
		// Invisible things too (2026-11-14: caltrops, traps until taken):
		// windows draw them like the rest, and E skipped them there.
		inside.push_back(obj);
	}
	if (gump->get_container()->as_actor()) {
		std::stable_sort(inside.begin(), inside.end(), [](const Game_object* a, const Game_object* b) {
			return a->get_ty() != b->get_ty() ? a->get_ty() < b->get_ty() : a->get_tx() < b->get_tx();
		});
		return inside;
	}
	constexpr int row_slack = 8;    // Pixels.
	std::stable_sort(inside.begin(), inside.end(), [gump](const Game_object* a, const Game_object* b) {
		return gump->get_shape_rect(a).y < gump->get_shape_rect(b).y;
	});
	std::vector<Game_object*> ordered;
	for (std::size_t first = 0; first < inside.size();) {
		const int   top = gump->get_shape_rect(inside[first]).y;
		std::size_t end = first + 1;
		while (end < inside.size() && gump->get_shape_rect(inside[end]).y - top <= row_slack) {
			++end;
		}
		std::stable_sort(inside.begin() + first, inside.begin() + end,
						 [gump](const Game_object* a, const Game_object* b) {
							 return gump->get_shape_rect(a).x < gump->get_shape_rect(b).x;
						 });
		ordered.insert(ordered.end(), inside.begin() + first, inside.begin() + end);
		first = end;
	}
	return ordered;
}

// E: things.  With a container window open (a chest, a body, a pack, a
// paperdoll), what is in the open windows, the newest window first, top
// left to bottom right as they show (Friend_window_reading_order).  Otherwise things in the world within reach,
// nearest first: containers and bodies on screen, loose things within 18
// tiles, with a path to them (not one in the next building).  Shift+E the previous; past the last the
// pick clears.  See Friend_mode_space for what Space does with them.
static std::vector<Game_object*> Friend_window_candidates() {
	std::vector<Gump*> windows;
	for (Gump* gump : *gwin->get_gump_man()) {
		if (gump && gump->get_container() && !gump->is_persistent()) {
			windows.insert(windows.begin(), gump);    // Newest first.
		}
	}
	std::vector<Game_object*> things;
	for (Gump* gump : windows) {
		const std::vector<Game_object*> inside = Friend_window_reading_order(gump);
		things.insert(things.end(), inside.begin(), inside.end());
	}
	return things;
}

// The tiles 'own' can walk to near it, found once per E press: Exult's
// reach check (is_grabable) runs up to five path searches per thing, and
// each fails slowly for one behind a wall, so a room of things out of
// reach stalled E for half a second (2026-11-01).  A thing with no
// walkable tile within grabbing distance can't be reached; only the rest
// get the real check.  Steps as the fast pathfinder takes them (a tile's
// height, up or down one), within a square a path the pathfinder would
// try can't leave.
class Friend_walkable_area {
public:
	explicit Friend_walkable_area(Actor* own) : origin(own->get_tile()), seen(side * side, false) {
		const int          flags = own->get_type_flags();
		std::deque<Tile_coord> open{origin};
		seen[index(origin.tx, origin.ty)] = true;
		while (!open.empty()) {
			const Tile_coord at = open.front();
			open.pop_front();
			for (int dy = -1; dy <= 1; ++dy) {
				for (int dx = -1; dx <= 1; ++dx) {
					const int tx = at.tx + dx;
					const int ty = at.ty + dy;
					if ((dx == 0 && dy == 0) || !inside(tx, ty) || seen[index(tx, ty)]) {
						continue;
					}
					Tile_coord step(tx, ty, at.tz);
					if (Map_chunk::is_blocked(step, 1, flags, 1, 1)) {
						continue;
					}
					seen[index(tx, ty)] = true;
					open.push_back(step);
				}
			}
		}
	}

	// A walkable tile within 'reach' of 'obj''s footprint?
	bool near(Game_object* obj, int reach) const {
		const Block box = obj->get_block();
		for (int ty = box.y - reach; ty < box.y + box.d + reach; ++ty) {
			for (int tx = box.x - reach; tx < box.x + box.w + reach; ++tx) {
				if (inside(tx, ty) && seen[index(tx, ty)]) {
					return true;
				}
			}
		}
		return false;
	}

private:
	static constexpr int radius = 30;
	static constexpr int side   = 2 * radius + 1;
	Tile_coord           origin;
	std::vector<bool>    seen;

	bool inside(int tx, int ty) const {
		return std::abs(tx - origin.tx) <= radius && std::abs(ty - origin.ty) <= radius;
	}

	int index(int tx, int ty) const {
		return (ty - origin.ty + radius) * side + (tx - origin.tx + radius);
	}
};

// E with no container window open: things in the world, nearest first.
static std::vector<Game_object*> Friend_object_candidates(Actor* own) {
	const Friend_walkable_area walkable(own);
	Game_object_vector nearby;
	// See-through shapes and invisible things too (0x80 FindMask::Transparent,
	// 0x20 Invisible; 2026-11-14: the caltrops laid as traps in the caves by
	// Cove are invisible, which Exult draws faintly for everyone, and E never
	// saw them).  People are skipped below; what E offers is decided there.
	own->find_nearby(nearby, c_any_shapenum, friend_attack_max_tiles, 0xa0);
	const TileRect            view = gwin->get_win_tile_rect();
	const Tile_coord          from = own->get_tile();
	std::vector<Game_object*> things;
	for (Game_object* obj : nearby) {
		if (obj->as_actor() || obj->get_owner() || !obj->get_chunk()) {
			continue;
		}
		if (Friend_mode_is_guest() && Friend_vehicle_action(obj)) {
			continue;    // Ships, carts and the carpet are the Avatar's.
		}
		const Tile_coord         at    = obj->get_tile();
		const Friend_thing_group group = Friend_thing_group_of(obj);
#ifdef FRIEND_TEST_KEYS
		// Test builds: QOTC_TEST_E_SHAPE=<shape> says why E offers it or not.
		if (const char* want = std::getenv("QOTC_TEST_E_SHAPE"); want && obj->get_shapenum() == std::atoi(want)) {
			const TileRect foot = obj->get_footprint();
			cout << "E test: shape " << obj->get_shapenum() << " at " << at.tx << ',' << at.ty << ',' << at.tz << " foot "
				 << foot.x << ',' << foot.y << ' ' << foot.w << 'x' << foot.h << " height "
				 << obj->get_info().get_3d_height() << " from " << from.tx << ',' << from.ty << ',' << from.tz
				 << ": group " << static_cast<int>(group) << " on " << Friend_thing_group_on(group) << " dist "
				 << from.distance(at) << " roof " << Friend_is_hidden_by_roof(obj) << " view "
				 << view.has_point(at.tx, at.ty) << " dz " << std::abs(at.tz - from.tz) << " walkable "
				 << walkable.near(obj, 5) << " grabable " << Fast_pathfinder_client::is_grabable(own, obj) << endl;
		}
#endif
		// Containers, bodies, signs, things one can pick up, and doors,
		// lamps and levers to use, on screen within 18 tiles (2026-10-29;
		// containers and signs were the whole screen).  All
		// with a path to them that walls don't block, as Exult lets one
		// take things.
		// Furniture fixed in the map (a cradle, a chair) can't be picked
		// up but is used (2026-11-01: it was never offered).
		const bool fixture = group == Friend_thing_group::interactive || group == Friend_thing_group::usable
							 || group == Friend_thing_group::furniture || Friend_is_usable_thing(obj);
		// In a crosshair, also the tables flour is poured on (2026-11-08).
		const bool table   = friend_crosshair_things && Friend_is_flour_table(obj);
		const bool offered = obj->is_dragable() || fixture || group == Friend_thing_group::box
							 || group == Friend_thing_group::sign || table;
		if ((Friend_thing_group_on(group) || table) && offered && from.distance(at) <= friend_thing_reach_tiles
			&& !Friend_is_hidden_by_roof(obj)
			&& view.has_point(at.tx, at.ty) && std::abs(at.tz - from.tz) <= 5
			&& (cheat.in_hack_mover()
				|| (walkable.near(obj, 5) && Fast_pathfinder_client::is_grabable(own, obj)))) {    // 5: as is_grabable.
			things.push_back(obj);
		}
	}
	std::stable_sort(things.begin(), things.end(), [&](const Game_object* a, const Game_object* b) {
		return from.distance(a->get_tile()) < from.distance(b->get_tile());
	});
	// The flying carpet is 72 pieces of one shape, a cart 18 and a ship two
	// sails: one of each vehicle's actions, the nearest.  A ship's two
	// gangplanks are on opposite sides, each its own.
	std::map<std::pair<Barge_object*, unsigned>, bool> seen;
	things.erase(std::remove_if(things.begin(), things.end(),
								[&](Game_object* obj) {
									const unsigned drive = Friend_vehicle_action(obj);
									const int      shape = obj->get_shapenum();
									if (!drive || shape == 150 || shape == 781) {
										return false;
									}
									return !seen.emplace(std::make_pair(Get_barge(obj), drive), true).second;
								}),
				 things.end());
	return things;
}

// Make 'obj' the E pick, saying so near the top.
static Gump* friend_object_window = nullptr;    // The newest window when a thing in one was picked.

static void Friend_mode_pick_thing(Game_object* obj, bool in_window) {
	friend_object_target    = weak_from_obj(obj);
	friend_object_in_window = in_window;
	friend_object_window    = in_window ? Friend_newest_window() : nullptr;
	friend_confirm_action   = Friend_confirm::none;
	Friend_mode_target_notice(Qotc_msg(qm::targeting, Friend_thing_name(obj)), true);
}

// Space opened a container or body on the map: once its window shows, its
// top left thing is the pick, so Shift+Space then takes everything.  A
// guest's window may take a moment; a locked one never comes.
static Game_object_weak friend_open_pick;
static uint32           friend_open_pick_until = 0;    // Ticks.

static void Friend_mode_pick_when_open(Game_object* container) {
	friend_open_pick       = weak_from_obj(container);
	friend_open_pick_until = SDL_GetTicks() + 2000;
}

// Escape: clear Q's or E's pick, if there is one (and say so).  True if
// there was; Escape then goes no further (windows, the game menu).  A pick
// inside a window is cleared and the windows close in the same press.
static bool Friend_mode_escape_clears_pick() {
	friend_open_pick.reset();
	friend_confirm_action = Friend_confirm::none;
	if (gwin->get_action_target()) {
		Friend_mode_clear_target();
		return true;
	}
	if (friend_object_target.lock()) {
		friend_object_target.reset();
		if (friend_object_in_window) {
			return false;    // Exult's Escape closes the windows.
		}
		Friend_mode_target_notice(Qotc_msg(qm::no_target));
		return true;
	}
	return false;
}

// Every frame.
static void Friend_mode_check_open_pick() {
	const Game_object_shared container = friend_open_pick.lock();
	if (!container) {
		return;
	}
	if (static_cast<sint32>(SDL_GetTicks() - friend_open_pick_until) > 0) {
		friend_open_pick.reset();
		return;
	}
	Gump* window = nullptr;
	for (Gump* gump : *gwin->get_gump_man()) {
		if (gump && gump->get_container() == container.get()) {
			window = gump;
		}
	}
	if (!window) {
		return;
	}
	friend_open_pick.reset();
	const std::vector<Game_object*> inside = Friend_window_reading_order(window);
	if (inside.empty()) {
		friend_object_target.reset();
		Friend_mode_target_notice(Qotc_msg(qm::empty));
	} else {
		Friend_mode_pick_thing(inside.front(), true);
	}
}

// Backpacks.  Shift+1 to Shift+8 open one party member's backpack (Shift+1
// the Avatar's), or shut it if open, as 1 to 8 do the paperdolls.  Shift+I
// opens the next one not open yet, the Avatar's first; with all open, it
// shuts them all.  A guest has only its companion's, which either opens
// and shuts.  (I alone still opens the paperdolls.)
static Gump* Friend_backpack_window(Actor* who) {
	Game_object* pack = who ? who->get_readied(backpack) : nullptr;
	if (!pack) {
		return nullptr;
	}
	for (Gump* gump : *gwin->get_gump_man()) {
		if (gump && gump->get_container() == pack) {
			return gump;
		}
	}
	return nullptr;
}

// Open or shut 'who's backpack.  True if it opened.
static bool Friend_mode_toggle_backpack_of(Actor* who) {
	if (Gump* open = Friend_backpack_window(who)) {
		gwin->get_gump_man()->close_gump(open);
		gwin->set_all_dirty();
		return false;
	}
	Game_object*           pack      = who ? who->get_readied(backpack) : nullptr;
	Container_game_object* container = pack ? pack->as_container() : nullptr;
	if (!container) {
		Friend_mode_target_notice(Qotc_msg(qm::no_backpack));
		return false;
	}
	gwin->get_effects()->remove_text_effects();
	container->show_gump();
	return true;
}

// Party member 'index': 0 the Avatar, 1 the first companion, and so on.
static Actor* Friend_party_member(int index) {
	if (index == 0) {
		return gwin->get_main_actor();
	}
	Party_manager* party = gwin->get_party_man();
	return index <= party->get_count() ? gwin->get_npc(party->get_member(index - 1)) : nullptr;
}

// Selling (2026-12-12): the weapon, armour and jewelry merchants, by NPC
// number, and what they buy: shape, frame (-1 any) and gold for one, half
// their own price.  Made by tools/friend-mode/sell_prices.py.
struct Friend_sell_price {
	int shape;
	int frame;
	int gold;
};

static const std::map<int, std::vector<Friend_sell_price>> friend_sell_lists{
		{18, {{597, -1, 15}, {474, -1, 5}, {590, -1, 7}, {602, -1, 40}, {600, -1, 30}, {599, -1, 25}, {659, -1, 7}, {594, -1, 5}, {569, -1, 20}, {575, -1, 35}, {574, -1, 12}, {572, -1, 7}, {1004, -1, 12}}},
		{54, {{647, -1, 200}, {598, -1, 62}, {597, -1, 20}}},
		{55, {{579, -1, 10}, {573, -1, 150}, {571, -1, 75}, {569, -1, 25}, {578, -1, 30}, {542, -1, 37}, {602, -1, 125}, {601, -1, 50}, {593, -1, 12}, {599, -1, 50}, {659, -1, 10}, {592, -1, 12}, {594, -1, 10}, {474, -1, 10}}},
		{59, {{955, 0, 100}, {640, 1, 75}, {640, 0, 50}}},
		{87, {{601, -1, 35}, {602, -1, 62}, {599, -1, 35}, {659, -1, 7}, {594, -1, 6}, {593, -1, 10}, {542, -1, 30}, {576, -1, 60}, {573, -1, 150}, {541, -1, 75}, {580, -1, 10}, {575, -1, 25}, {571, -1, 50}, {539, -1, 40}}},
		{121, {{586, -1, 15}, {570, -1, 60}, {542, -1, 75}, {603, -1, 75}, {599, -1, 30}, {596, -1, 7}, {659, -1, 7}, {594, -1, 5}, {591, -1, 10}, {590, -1, 2}}},
		{181, {{605, -1, 6}, {601, -1, 25}, {593, -1, 9}}},
		{196, {{603, -1, 100}, {602, -1, 87}, {599, -1, 32}, {659, -1, 10}, {596, -1, 12}, {592, -1, 12}, {594, -1, 6}, {586, -1, 15}, {576, -1, 87}, {541, -1, 80}, {578, -1, 75}, {545, -1, 11}, {543, -1, 17}, {580, -1, 9}, {353, -1, 9}}},
		{198, {{606, -1, 200}, {647, -1, 175}, {598, -1, 55}, {597, -1, 17}}},
		{229, {{603, -1, 125}, {599, -1, 50}, {597, -1, 20}, {594, -1, 10}, {590, -1, 10}, {580, -1, 12}, {570, -1, 50}, {586, -1, 20}, {576, -1, 100}, {573, -1, 162}, {541, -1, 100}}},
};

bool Friend_buys_from_party(int npc_num) {
	return GAME_BG && friend_sell_lists.count(npc_num) != 0;
}

std::vector<Friend_sale_offer> Friend_sale_offers(int npc_num) {
	std::vector<Friend_sale_offer> offers;
	const auto                     list = friend_sell_lists.find(npc_num);
	if (list == friend_sell_lists.end()) {
		return offers;
	}
	std::vector<Actor*> party;
	for (int i = 0; i <= gwin->get_party_man()->get_count(); ++i) {
		Actor* who = Friend_party_member(i);
		if (who && !who->is_dead()) {
			party.push_back(who);
		}
	}
	for (const Friend_sell_price& price : list->second) {
		Friend_sale_offer offer{nullptr, price.gold, 0, {}};
		for (Actor* who : party) {
			Game_object_vector found;
			who->get_objects(found, price.shape, c_any_qual, price.frame < 0 ? c_any_framenum : price.frame);
			for (Game_object* each : found) {
				if (each->get_owner() == who) {
					continue;    // Readied or worn: not for sale.
				}
				if (!offer.obj) {
					offer.obj = each;
				}
				offer.count += std::max(1, each->get_quantity());
			}
		}
		if (!offer.obj) {
			continue;
		}
		const Game_object_shared one  = gwin->get_map()->create_ireg_object(price.shape, offer.obj->get_framenum());
		std::string              name = one ? one->get_name() : std::string();
		if (name.empty()) {
			name = Friend_thing_name(offer.obj);
		}
		const std::string gold = std::to_string(price.gold);
		offer.label            = offer.count > 1 ? Qotc_msg(qm::sell_offer_many, {name, std::to_string(offer.count), gold})
												 : Qotc_msg(qm::sell_offer, {name, gold});
		offers.push_back(std::move(offer));
	}
	return offers;
}

static void Friend_sale_remove(Game_object* obj) {
	if (!obj) {
		return;
	}
	cout << "Friend Mode: sold shape " << obj->get_shapenum() << endl;
	if (obj->get_quantity() > 1) {
		obj->modify_quantity(-1);
	} else {
		obj->remove_this();
	}
}

void Friend_sale_take(int npc_num, const Friend_sale_offer& offer) {
	if (!offer.obj) {
		return;
	}
	// A guest (talking to a merchant alone): the host makes the real sale
	// (2026-12-12); this copy shows it until the host resends the packs.
	if (Friend_mode_is_guest() && friend_session.connected()) {
		std::vector<unsigned char> payload;
		Friend_put16(payload, npc_num);
		Friend_put16(payload, offer.obj->get_shapenum());
		Friend_put16(payload, offer.price);
		friend_session.send_blob(Friend_mode_session::Blob_kind::guest_sale, payload);
	}
	Friend_sale_remove(offer.obj);
}

// Host: a guest sold one thing.  It must be one this merchant buys, at
// their price, and the party must carry one (not readied); the gold goes
// to the guest's companion, as a purchase's things do.
static void Friend_mode_sale_for_guest(const std::vector<unsigned char>& data, Actor* actor) {
	if (!actor) {
		return;
	}
	size_t    pos   = 0;
	const int npc   = Friend_get16(data, pos);
	const int shape = Friend_get16(data, pos);
	const int price = Friend_get16(data, pos);
	for (auto& entry : friend_inventory_hashes) {    // Resend the packs either way.
		entry.second = 0;
	}
	friend_next_item_sync = 0;
	const std::vector<Friend_sale_offer> offers = Friend_sale_offers(npc);
	const auto offer = std::find_if(offers.begin(), offers.end(), [&](const Friend_sale_offer& each) {
		return each.obj->get_shapenum() == shape && each.price == price;
	});
	if (pos > data.size() || offer == offers.end()) {
		cout << "Friend Mode: refused guest sale (not something merchant " << npc << " buys)" << endl;
		return;
	}
	Friend_sale_remove(offer->obj);
	const std::vector<Usecode_machine::Party_trade_item> gold{{price, 644, c_any_qual, c_any_framenum}};    // Gold coins.
	gwin->get_usecode()->friend_party_trade({}, gold, actor);
	cout << "Friend Mode: " << actor->get_name() << " sold shape " << shape << " for " << price << " gold" << endl;
}

// Shift+C: sort the newest open container window (a backpack, a chest, a
// ship's hold; every container since 2026-10-22).
static void Friend_mode_sort_window() {
	Gump* newest = nullptr;
	for (Gump* gump : *gwin->get_gump_man()) {
		if (gump && gump->get_container() && !gump->get_container()->as_actor() && !gump->is_persistent()) {
			newest = gump;    // The list runs oldest to newest.
		}
	}
	if (!newest) {
		Friend_mode_target_notice(Qotc_msg(qm::no_container_open));
		return;
	}
	newest->sort_objects();
}

// 'member': 0 the Avatar, 1 the first companion..., or -1 for Shift+I.
static void Friend_mode_backpack_key(int member) {
	Actor* own = gwin->get_controlled_actor();
	if (!own || gwin->network_input_blocked()) {
		return;
	}
	if (Friend_mode_is_guest()) {    // A guest: its companion's only.
		if (own != gwin->get_main_actor()) {
			Friend_mode_toggle_backpack_of(own);
		}
		return;
	}
	// The host and single player are the game master: every member's, even
	// while leading a companion.
	if (member >= 0) {
		if (Actor* who = Friend_party_member(member)) {
			Friend_mode_toggle_backpack_of(who);
		}
		return;
	}
	const int count = gwin->get_party_man()->get_count();
	for (int i = 0; i <= count; ++i) {
		Actor* who = Friend_party_member(i);
		if (who && who->get_readied(backpack) && !Friend_backpack_window(who)) {
			Friend_mode_toggle_backpack_of(who);
			return;
		}
	}
	for (int i = 0; i <= count; ++i) {    // All open: shut them.
		if (Gump* open = Friend_backpack_window(Friend_party_member(i))) {
			gwin->get_gump_man()->close_gump(open);
		}
	}
	gwin->set_all_dirty();
}

// E (step 1) and Shift+E (step -1): the next or previous thing.
static void Friend_mode_cycle_object(int step) {
	Actor* own = gwin->get_controlled_actor();
	if (!own || (Friend_mode_is_guest() && !gwin->has_network_friend_control()) || gwin->network_input_blocked()
		|| !gwin->player_can_act()) {
		return;
	}
	if (gwin->get_action_target()) {
		Friend_mode_clear_target();    // E picks things, Q people.
	}
	// The crosshair wants the world: what's in a window can't be aimed at.
	std::vector<Game_object*> things;
	if (!friend_crosshair_things) {
		things = Friend_window_candidates();
	}
	const bool in_window = !things.empty();
	if (!in_window) {
		friend_range_shown_until = SDL_GetTicks() + 2000;
		things                   = Friend_object_candidates(own);
	}
	const Game_object_shared picked  = friend_object_target.lock();
	// In windows, start again at the newest one's top left once another
	// window has opened since the pick (the pick may be in an older one).
	// In the world, aimed with the pad pointer: nearest it first.
	const bool moved_on = Friend_cycle_moved(own);
	bool       fresh    = false;
	const bool aimed    = Friend_cycle_aim(moved_on, fresh);
	if (aimed && !in_window) {
		std::stable_sort(things.begin(), things.end(), [](Game_object* a, Game_object* b) {
			return Friend_aim_distance(a) < Friend_aim_distance(b);
		});
	}
	const bool moved = in_window ? friend_object_window != Friend_newest_window() : moved_on || fresh;
	const auto current = moved ? things.end() : std::find(things.begin(), things.end(), picked.get());
	const int                count   = static_cast<int>(things.size());
	int                      index   = step < 0 ? count - 1 : 0;
	if (current != things.end()) {
		index = static_cast<int>(current - things.begin()) + step;
		if (friend_crosshair_things) {
			index = (index + count) % count;    // The crosshair loops, as Q does.
		}
	}
	if (things.empty() || index < 0 || index >= count) {
		friend_object_target.reset();
		// No red X (2026-11-01): Exult's flash stops the whole game for
		// 0.6 seconds, felt as a stutter; the notice says it.
		Friend_mode_target_notice(Qotc_msg(things.empty() ? qm::no_target_in_range : qm::no_target));
		return;
	}
	Friend_mode_pick_thing(things[index], in_window);
}

// Host: a guest's companion stops fighting and waits for the guest again.
static void Friend_mode_end_guest_attack(Friend_guest& guest, const char* why) {
	if (guest.attacker < 0) {
		return;
	}
	Actor* actor = gwin->get_npc(guest.attacker);
	if (actor && gwin->is_remote_friend(actor)) {
		actor->set_target(nullptr);
		if (actor->get_schedule_type() != Schedule::wait) {
			actor->set_schedule_type(Schedule::wait);
		}
	}
	cout << "Friend Mode: guest's attack ended (" << why << ')' << endl;
	guest.attacker = -1;
	guest.attack_foe.reset();
}

static void Friend_mode_attack_for_guest(const std::vector<unsigned char>& data, Friend_guest& guest) {
	Actor* actor = guest.actor >= 0 ? gwin->get_npc(guest.actor) : nullptr;
	if (!actor || data.size() < 5) {
		return;
	}
	const int    kind = data[0];
	if (kind == friend_attack_stop) {
		Friend_mode_end_guest_attack(guest, "guest cleared target");
		return;
	}
	const uint32 id   = data[1] | (data[2] << 8) | (data[3] << 16) | (static_cast<uint32>(data[4]) << 24);
	Actor*       foe  = kind == friend_attack_npc ? gwin->get_npc(static_cast<int>(id))
						: kind == friend_attack_creature ? static_cast<Actor*>(Friend_creature_by_id(id))
														 : nullptr;
	const bool confirmed = data.size() >= 6 && data[5] == friend_attack_peaceful;    // A peaceful foe, asked.
	if (!Friend_is_attack_target(actor, foe) || (!Friend_guest_may_attack(foe) && !confirmed)) {
		cout << "Friend Mode: refused guest attack (not a foe)" << endl;
		return;
	}
	if (actor->is_dead() || actor->get_flag(Obj_flags::asleep) || actor->get_flag(Obj_flags::paralyzed)
		|| actor->get_map() != foe->get_map() || actor->distance(foe) > friend_attack_max_tiles) {
		cout << "Friend Mode: refused guest attack (can't reach)" << endl;
		return;
	}
	if (actor->get_attack_mode() == Actor::flee) {
		actor->set_attack_mode(Actor::nearest);
	}
	guest.attacker   = actor->get_npc_num();
	guest.attack_foe = weak_from_obj(foe);
	if (actor->get_schedule_type() != Schedule::combat) {
		actor->set_schedule_type(Schedule::combat);
	}
	actor->set_target(foe);
	cout << "Friend Mode: " << actor->get_name() << " attacks " << foe->get_name() << " for guest" << endl;
}

// Host, every frame: end the attack once its foe is gone or the combat
// schedule moved on (to another foe, or back to following the Avatar).
static void Friend_mode_check_guest_attack(Friend_guest& guest) {
	if (guest.attacker < 0) {
		return;
	}
	Actor* actor = gwin->get_npc(guest.attacker);
	if (guest.attacker != guest.actor || !actor || !gwin->is_remote_friend(actor)) {
		guest.attacker = -1;    // Released; its old schedule was restored.
		guest.attack_foe.reset();
		return;
	}
	const Game_object_shared foe   = guest.attack_foe.lock();
	const Actor*             enemy = foe ? foe->as_actor() : nullptr;
	if (!enemy || enemy->is_dead()) {
		Friend_mode_end_guest_attack(guest, "foe defeated");
	} else if (enemy->get_flag(Obj_flags::asleep)
			   && (actor->get_schedule_type() != Schedule::combat || actor->get_target() != enemy)) {
		// Knocked out: Exult stops everyone attacking it (and the companion
		// may give up the fight or turn to another), but the guest picked
		// it, so keep at it until it is dead (2026-12-02: the guest had to
		// attack it again).
		if (actor->get_schedule_type() != Schedule::combat) {
			actor->set_schedule_type(Schedule::combat);
		}
		actor->set_target(foe.get());
	} else if (actor->get_schedule_type() != Schedule::combat || actor->get_target() != enemy) {
		Friend_mode_end_guest_attack(guest, "foe lost");
	}
}

// Follow mode.  A guest presses Y: the party's AI takes its companion (it
// follows the Avatar, and fights when the party does) but the companion
// stays the guest's, until the guest walks, attacks, switches or presses Y
// again.  For stepping away without losing one's companion.

static bool friend_following = false;    // Guest: the host's AI drives ours.
static bool friend_button_pressed = false;    // The hold button took a click.
static bool friend_orders_clicked = false;    // That click was for battle orders.

// What the Class System (friendclass.cc) needs from here.
Friend_mode_session& Friend_mode_get_session() {
	return friend_session;
}

void Friend_mode_class_notice(const std::string& text) {
	if (!text.empty()) {
		Friend_mode_top_line(text);
	}
}

void Friend_mode_class_hint(const std::string& text, const std::string& hint) {
	Friend_mode_context_line(text);    // Replaces any context notice.
	friend_hint_shown   = hint;
	friend_hint_at      = static_cast<uint32>(SDL_GetTicks());
	friend_hint_changed = true;
}

// Every frame: the mouse came onto a face in the status bar.  The context
// notice says who it is ("Iolo", or "Iolo (Marc)" for another player's)
// and, under it, "Switch Character (Shift+Click)" where Shift+click would
// take or lead that one (Friend_mode_shift_click_face): not the one this
// machine plays now, and on a guest not the Avatar.
static Game_object_weak friend_face_hovered;

static void Friend_mode_face_hover_frame() {
	if (Friend_party_ordering()) {
		return;    // Its lines stay up.
	}
	Gump_manager* gumps = gwin->get_gump_man();
	Actor*        actor = nullptr;
	if (!gumps->modal_gump_mode() && gwin->get_main_actor()) {
		const int x    = Mouse::mouse()->get_mousex();
		const int y    = Mouse::mouse()->get_mousey();
		Gump*     gump = gumps->find_gump(x, y);
		if (dynamic_cast<Face_stats*>(gump)) {
			int gx = x;
			int gy = y;
			gumps->map_game_to_gump(gump, x, y, gx, gy);
			Container_game_object* found = gump->find_actor(gx, gy);
			actor                        = found ? found->as_actor() : nullptr;
		}
	}
	if (actor == friend_face_hovered.lock().get()) {
		return;
	}
	friend_face_hovered = weak_from_obj(actor);
	if (!actor) {
		return;
	}
	const bool switchable = actor != gwin->get_controlled_actor()
							&& !(Friend_mode_is_guest() && actor == gwin->get_main_actor());
	Friend_mode_class_hint(Friend_mode_display_name(actor, actor->get_npc_name()),
						   switchable ? Qotc_msg(qm::switch_character, "Shift+Click") : std::string());
}

bool Friend_mode_is_hostile(const Actor* own, const Actor* foe) {
	return Friend_is_hostile_target(own, foe);
}

bool Friend_mode_is_attackable(const Actor* own, const Actor* foe) {
	return Friend_is_attack_target(own, foe);
}

bool Friend_mode_guest_may_attack(const Actor* own, const Actor* foe, bool peaceful_ok) {
	return Friend_is_attack_target(own, foe) && (peaceful_ok || Friend_guest_may_attack(foe));
}

int Friend_mode_player_playing(const Actor* actor) {
	for (const auto& [player, guest] : friend_guests) {
		if (actor && guest.actor >= 0 && guest.actor == actor->get_npc_num() && !guest.following) {
			return player;
		}
	}
	return -1;
}

bool Friend_mode_guest_following() {
	return friend_following;
}

bool Friend_mode_in_session() {
	return friend_session.mode() != Friend_mode_session::Mode::off;
}

// Someone's network identity: 0 and an NPC number, or 1 and a creature's
// number from the host.  False if guests don't know it.
bool Friend_mode_actor_net_id(const Actor* actor, int& kind, uint32& id) {
	if (!actor) {
		return false;
	}
	if (actor->get_npc_num() >= 0) {
		kind = 0;
		id   = static_cast<uint32>(actor->get_npc_num());
		return true;
	}
	kind = 1;
	id   = Friend_creature_id(actor);
	return id != 0;
}

Actor* Friend_mode_actor_by_net_id(int kind, uint32 id) {
	if (kind == 0) {
		return gwin->get_npc(static_cast<int>(id));
	}
	return kind == 1 ? Friend_creature_by_id(id) : nullptr;
}

// Host: start or stop following for a guest, and tell it the result.
// 'restore_wait' leaves the companion waiting for the guest again; an
// attack or a switch sets its schedule itself.
static void Friend_mode_set_follow(
		int player, Friend_guest& guest, bool on, bool restore_wait = true, bool reply = true) {
	Actor* actor = guest.actor >= 0 ? gwin->get_npc(guest.actor) : nullptr;
	on           = on && actor && !actor->is_dead();
	if (on != guest.following) {
		guest.following = on;
		if (actor && on) {
			Friend_mode_end_guest_attack(guest, "following");
			actor->set_schedule_type(gwin->in_combat() ? Schedule::combat : Schedule::follow_avatar);
		} else if (actor && restore_wait) {
			actor->set_target(nullptr);
			actor->stop();
			actor->set_schedule_type(Schedule::wait);
		}
		cout << "Friend Mode: " << guest.name << (on ? " follows the Avatar" : " takes over again") << endl;
	}
	if (reply) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::guest_follow, {static_cast<unsigned char>(on)}, player);
	}
}

// Host: a ship, cart or the flying carpet set off.  Boarding seated
// everyone, guests' companions too; each guest is now following (Y), with
// its bar, so the party's AI has its companion during the ride and after,
// until the guest walks (2026-11-01: a seated companion was left
// following with no bar, and walking didn't end it).  The seat stays: the
// ride carries it.
void Friend_mode_vehicle_started() {
	for (auto& [player, guest] : friend_guests) {
		Actor* actor = guest.actor >= 0 ? gwin->get_npc(guest.actor) : nullptr;
		if (!actor || actor->is_dead() || (guest.following && !guest.menu_following)) {
			continue;
		}
		// Following quietly while in a menu becomes the real thing, with
		// the bar: the menu closing doesn't end it.
		guest.menu_following = false;
		Friend_mode_end_guest_attack(guest, "riding");
		guest.following = true;
		friend_session.send_blob(Friend_mode_session::Blob_kind::guest_follow, {1}, player);
		cout << "Friend Mode: " << guest.name << " follows the Avatar (riding)" << endl;
	}
}

// Guest: while one of Exult's menus is open (they stop the main loop), the
// host's AI drives our companion, so it isn't left standing in a fight; it
// is ours again when the menu closes.  Quiet: no bar, no notice.
constexpr unsigned char friend_follow_menu_open  = 2;
constexpr unsigned char friend_follow_menu_close = 3;
static bool             friend_menu_following    = false;

static void Friend_mode_host_resumes();

void Friend_mode_modal_menu(bool open) {
	if (!open) {
		Friend_mode_host_resumes();
	}
	if (friend_session.mode() != Friend_mode_session::Mode::guest || !friend_session.connected()) {
		friend_menu_following = false;
		return;
	}
	if (open && !friend_menu_following && !friend_following && gwin->has_network_friend_control()
		&& !gwin->is_network_spectating()) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::guest_follow, {friend_follow_menu_open});
		friend_menu_following = true;
		friend_session.poll();
	} else if (!open && friend_menu_following) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::guest_follow, {friend_follow_menu_close});
		friend_menu_following = false;
		friend_session.poll();
	}
}

// Guest: the host started or stopped following for us.
static void Friend_mode_apply_follow(const std::vector<unsigned char>& data) {
	const bool on = !data.empty() && data[0] != 0;
	if (on != friend_following) {
		friend_following = on;
		gwin->set_all_dirty();    // The bar appears or goes.
	}
}

// Shared journal.  The host's journal is the real one.  Someone writing in a
// note holds it (the host says who) until the cursor leaves it or the
// journal closes; then a guest sends the finished note, and the host sends
// the whole journal to everyone when it changes.

// Who writes in a note: the host is 1, a guest its player number plus one.
constexpr int friend_writer_host = 1;
static int Friend_journal_writer(int player) {
	return player + 1;
}
constexpr int    friend_journal_new       = 0xffff;    // Edit index of a new note.
constexpr size_t friend_journal_max_text  = 4000;
constexpr uint32 friend_journal_sync_ms   = 500;
static std::map<int, int>         friend_journal_writers;    // Host: note -> writer.
static std::vector<unsigned char> friend_journal_sent;       // Host: last journal sent.
static uint32                     friend_next_journal_sync = 0;

static void Friend_put_note(std::vector<unsigned char>& out, const Notebook_gump::Shared_note& note) {
	Friend_put16(out, note.day);
	Friend_put8(out, note.hour);
	Friend_put8(out, note.minute);
	Friend_put16(out, note.tx);
	Friend_put16(out, note.ty);
	Friend_put16(out, note.gflag + 1);
	const size_t length = std::min(note.text.size(), friend_journal_max_text);
	Friend_put16(out, static_cast<int>(length));
	out.insert(out.end(), note.text.begin(), note.text.begin() + length);
}

static int Friend_get16(const std::vector<unsigned char>& data, size_t& pos) {
	if (pos + 2 > data.size()) {
		pos = data.size() + 1;    // Past the end: marks a bad message.
		return 0;
	}
	const int value = data[pos] | (data[pos + 1] << 8);
	pos += 2;
	return value;
}

static bool Friend_read_note(const std::vector<unsigned char>& data, size_t& pos, Notebook_gump::Shared_note& note) {
	note.day = Friend_get16(data, pos);
	if (pos + 2 > data.size()) {
		return false;
	}
	note.hour   = data[pos++] % 24;
	note.minute = data[pos++] % 60;
	note.tx     = Friend_get16(data, pos);
	note.ty     = Friend_get16(data, pos);
	note.gflag  = Friend_get16(data, pos) - 1;
	const size_t length = Friend_get16(data, pos);
	if (pos > data.size() || pos + length > data.size() || length > friend_journal_max_text) {
		return false;
	}
	note.text.clear();
	for (size_t i = 0; i < length; ++i) {    // Printable text and line breaks only.
		const unsigned char chr = data[pos + i];
		if (chr == '\n' || (chr >= ' ' && chr < 127 && chr != '^')) {
			note.text += static_cast<char>(chr);
		}
	}
	pos += length;
	return true;
}

bool Friend_mode_journal_shared() {
	return friend_session.mode() != Friend_mode_session::Mode::off && friend_session.connected();
}

// Host: tell the guest who writes where, and show the guest's note as taken.
static void Friend_mode_send_journal_writers() {
	std::map<int, std::string> others;
	std::vector<unsigned char> payload;
	Friend_put16(payload, static_cast<int>(friend_journal_writers.size()));
	for (const auto& [note, writer] : friend_journal_writers) {
		Friend_put16(payload, note);
		Friend_put8(payload, writer);
		if (writer != friend_writer_host) {
			others[note] = friend_session.player_name(writer - 1);
		}
	}
	Notebook_gump::set_remote_writers(others);
	if (friend_session.connected()) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::journal_locks, payload);
	}
}

bool Friend_mode_journal_begin_edit(int index) {
	if (!Friend_mode_journal_shared()) {
		return true;
	}
	if (friend_session.mode() == Friend_mode_session::Mode::guest) {
		std::vector<unsigned char> payload;    // The host may still say no.
		Friend_put16(payload, index);
		Friend_put8(payload, 1);
		friend_session.send_blob(Friend_mode_session::Blob_kind::journal_lock, payload);
		return true;
	}
	const auto found = friend_journal_writers.find(index);
	if (found != friend_journal_writers.end() && found->second != friend_writer_host) {
		return false;
	}
	friend_journal_writers[index] = friend_writer_host;
	Friend_mode_send_journal_writers();
	return true;
}

bool Friend_mode_journal_end_edit(
		int index, bool changed, int day, int hour, int minute, int tx, int ty, const std::string& text) {
	if (!Friend_mode_journal_shared()) {
		return false;
	}
	if (friend_session.mode() == Friend_mode_session::Mode::host) {
		// The journal goes out on the next sync.
		if (index >= 0 && friend_journal_writers.erase(index)) {
			Friend_mode_send_journal_writers();
		}
		return false;
	}
	std::vector<unsigned char> payload;
	if (!changed) {
		if (index >= 0) {    // Only looked: let go of it.
			Friend_put16(payload, index);
			Friend_put8(payload, 0);
			friend_session.send_blob(Friend_mode_session::Blob_kind::journal_lock, payload);
		}
		return false;
	}
	Friend_put16(payload, index >= 0 ? index : friend_journal_new);
	Friend_put_note(payload, {day, hour, minute, tx, ty, -1, text});
	friend_session.send_blob(Friend_mode_session::Blob_kind::journal_edit, payload);
	cout << "Friend Mode: sent journal note " << index << endl;
	return true;
}

// Host: a guest starts or stops writing in a note.
static void Friend_mode_journal_lock_from_guest(const std::vector<unsigned char>& data, int player) {
	const int writer = Friend_journal_writer(player);
	size_t    pos   = 0;
	const int index = Friend_get16(data, pos);
	if (pos >= data.size()) {
		return;
	}
	const bool lock  = data[pos] != 0;
	const auto found = friend_journal_writers.find(index);
	if (lock) {
		if (found == friend_journal_writers.end()) {
			// One note at a time per guest.
			for (auto it = friend_journal_writers.begin(); it != friend_journal_writers.end();) {
				it = it->second == writer ? friend_journal_writers.erase(it) : std::next(it);
			}
			friend_journal_writers[index] = writer;
		}    // Else someone else has it: the reply tells the guest so.
	} else if (found != friend_journal_writers.end() && found->second == writer) {
		friend_journal_writers.erase(found);
	}
	Friend_mode_send_journal_writers();
}

// Host: a guest finished a note.
static void Friend_mode_journal_edit_from_guest(const std::vector<unsigned char>& data, int player) {
	const int writer = Friend_journal_writer(player);
	size_t                     pos   = 0;
	const int                  index = Friend_get16(data, pos);
	Notebook_gump::Shared_note note;
	if (!Friend_read_note(data, pos, note)) {
		return;
	}
	const auto found = friend_journal_writers.find(index);
	const bool taken = found != friend_journal_writers.end() && found->second != writer;
	if (index == friend_journal_new) {
		if (!note.text.empty() && Notebook_gump::apply_shared_edit(-1, note)) {
			cout << "Friend Mode: guest added a journal note" << endl;
		}
	} else if (!taken && Notebook_gump::apply_shared_edit(index, note)) {
		cout << "Friend Mode: guest changed journal note " << index << endl;
	} else {
		cout << "Friend Mode: refused guest journal note " << index << endl;
	}
	if (found != friend_journal_writers.end() && found->second == writer) {
		friend_journal_writers.erase(found);
	}
	Friend_mode_send_journal_writers();
	// Send it back now, even unchanged: a refused note must go back to ours.
	friend_journal_sent.clear();
	friend_next_journal_sync = 0;
}

// Host: send the journal when it changed (notes finished here or by the
// guest, and automatic notes from the story).
static void Friend_mode_journal_pass(bool force) {
	std::vector<unsigned char>                    payload;
	const std::vector<Notebook_gump::Shared_note> notes = Notebook_gump::get_shared_notes();
	Friend_put16(payload, static_cast<int>(notes.size()));
	for (const auto& note : notes) {
		Friend_put_note(payload, note);
	}
	if (force || payload != friend_journal_sent) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::journal, payload);
		friend_journal_sent = std::move(payload);
	}
}

// Guest: the host's journal and who is writing where.
static void Friend_mode_apply_journal(const std::vector<unsigned char>& data) {
	size_t    pos   = 0;
	const int count = Friend_get16(data, pos);
	std::vector<Notebook_gump::Shared_note> notes;
	for (int i = 0; i < count; ++i) {
		Notebook_gump::Shared_note note;
		if (!Friend_read_note(data, pos, note)) {
			cerr << "Friend Mode: bad journal" << endl;
			return;
		}
		notes.push_back(std::move(note));
	}
	Notebook_gump::set_shared_notes(notes);
}

// Music.  The host's tracks (region music, combat, victory, scripts) play
// on the guest too; the guest's own copy of the world picks none while
// connected, since its eggs and fights would choose differently.
struct Friend_music_state {
	bool        playing    = false;
	int         num        = -1;
	bool        continuous = false;
	int         force      = 0;
	std::string flex;
};
static Friend_music_state friend_host_music;           // Host: what is playing.
static bool               friend_music_from_host = false;    // Guest: playing the host's.

static void Friend_mode_send_music() {
	std::vector<unsigned char> payload;
	Friend_put8(payload, friend_host_music.playing);
	Friend_put16(payload, friend_host_music.num & 0xffff);
	Friend_put8(payload, friend_host_music.continuous);
	Friend_put8(payload, friend_host_music.force);
	const size_t length = std::min<size_t>(friend_host_music.flex.size(), 255);
	Friend_put8(payload, static_cast<int>(length));
	payload.insert(payload.end(), friend_host_music.flex.begin(), friend_host_music.flex.begin() + length);
	friend_session.send_blob(Friend_mode_session::Blob_kind::music, payload);
}

bool Friend_mode_note_music(bool start, int num, bool continuous, int force, const std::string& flex) {
	if (friend_session.mode() == Friend_mode_session::Mode::guest) {
		return friend_music_from_host || !friend_session.connected();
	}
	if (friend_session.mode() == Friend_mode_session::Mode::host) {
		const bool stop        = !start || num == -1 || num == 255;
		const bool was_stopped = !friend_host_music.playing || friend_host_music.num == -1 || friend_host_music.num == 255;
		friend_host_music      = {start, num, continuous, force, flex};
		// Exult asks for silence about once a second while nothing plays.
		if (friend_session.connected() && !(stop && was_stopped)) {
			cout << "Friend Mode: sent music " << (start ? "track " + std::to_string(num) : std::string("stop")) << endl;
			Friend_mode_send_music();
		}
	}
	return true;
}

static void Friend_mode_apply_music(const std::vector<unsigned char>& data) {
	if (data.size() < 6) {
		return;
	}
	const bool   playing    = data[0] != 0;
	const int    num        = static_cast<sint16>(data[1] | (data[2] << 8));
	const bool   continuous = data[3] != 0;
	const int    force      = std::min<int>(data[4], MyMidiPlayer::Force_Ogg);
	const size_t length     = data[5];
	if (data.size() < 6 + length) {
		return;
	}
	const std::string flex(data.begin() + 6, data.begin() + 6 + length);
	cout << "Friend Mode: host music " << (playing ? "track " + std::to_string(num) : std::string("stopped")) << endl;
	friend_music_from_host = true;
	if (playing) {
		Audio::get_ptr()->start_music(num, continuous, static_cast<MyMidiPlayer::ForceType>(force), flex);
	} else {
		Audio::get_ptr()->stop_music();
	}
	friend_music_from_host = false;
}

// Missiles, sprite effects and health.  Fights run on the host; guests
// see the arrows, bolts, spells and blood as pictures, and the health shown
// when clicking a foe in combat mode.

enum Friend_actor_ref { friend_ref_none = 0, friend_ref_npc = 1, friend_ref_creature = 2 };

static void Friend_put_actor_ref(std::vector<unsigned char>& out, const Game_object* obj) {
	const Actor* actor = obj ? obj->as_actor() : nullptr;
	uint32       id    = 0;
	int          kind  = friend_ref_none;
	if (actor && (actor->get_npc_num() > 0 || actor == gwin->get_main_actor())) {
		kind = friend_ref_npc;
		id   = static_cast<uint32>(actor->get_npc_num());
	} else if (actor && (id = Friend_creature_id(actor)) != 0) {
		kind = friend_ref_creature;
	}
	Friend_put8(out, kind);
	Friend_put16(out, static_cast<int>(id & 0xffff));
	Friend_put16(out, static_cast<int>(id >> 16));
}

static Actor* Friend_get_actor_ref(const std::vector<unsigned char>& data, size_t& pos) {
	if (pos + 5 > data.size()) {
		pos = data.size() + 1;
		return nullptr;
	}
	const int    kind = data[pos];
	const uint32 id   = data[pos + 1] | (data[pos + 2] << 8) | (data[pos + 3] << 16) | (static_cast<uint32>(data[pos + 4]) << 24);
	pos += 5;
	if (kind == friend_ref_npc) {
		return id == 0 ? gwin->get_main_actor() : gwin->get_npc(static_cast<int>(id));
	}
	return kind == friend_ref_creature ? Friend_creature_by_id(id) : nullptr;
}

static void Friend_put_tile(std::vector<unsigned char>& out, const Tile_coord& t) {
	Friend_put16(out, t.tx);
	Friend_put16(out, t.ty);
	Friend_put8(out, t.tz);
}

static Tile_coord Friend_get_tile(const std::vector<unsigned char>& data, size_t& pos) {
	const int tx = Friend_get16(data, pos);
	const int ty = Friend_get16(data, pos);
	const int tz = pos < data.size() ? data[pos++] : 0;
	return Tile_coord(tx, ty, tz);
}

static bool Friend_mode_sharing_effects() {
	return friend_session.mode() == Friend_mode_session::Mode::host && friend_session.connected() && friend_world_sent;
}

void Friend_mode_note_projectile(const Tile_coord& from, const Tile_coord& to, int weapon, int sprite, int speed) {
	if (!Friend_mode_sharing_effects()) {
		return;
	}
	std::vector<unsigned char> payload;
	Friend_put_tile(payload, from);
	Friend_put_tile(payload, to);
	Friend_put16(payload, weapon & 0xffff);
	Friend_put16(payload, sprite);
	Friend_put8(payload, speed);
	friend_session.send_blob(Friend_mode_session::Blob_kind::projectile, payload);
}

void Friend_mode_note_sprite(
		int num, Game_object* item, const Tile_coord& pos, int xoff, int yoff, int dx, int dy, int delay, int frame,
		int reps) {
	if (!Friend_mode_sharing_effects()) {
		return;
	}
	std::vector<unsigned char> payload;
	Friend_put16(payload, num);
	Friend_put_actor_ref(payload, item);    // Follows an actor, if any.
	Friend_put_tile(payload, pos);
	for (const int value : {xoff, yoff, dx, dy, delay, frame, reps}) {
		Friend_put16(payload, value & 0xffff);    // Signed, 16 bits.
	}
	friend_session.send_blob(Friend_mode_session::Blob_kind::sprite_effect, payload);
}

static void Friend_mode_apply_projectile(const std::vector<unsigned char>& data) {
	size_t           pos    = 0;
	const Tile_coord from   = Friend_get_tile(data, pos);
	const Tile_coord to     = Friend_get_tile(data, pos);
	const int        weapon = static_cast<sint16>(Friend_get16(data, pos));
	const int        sprite = static_cast<sint16>(Friend_get16(data, pos));
	if (pos >= data.size()) {
		return;
	}
	const int speed = data[pos];
	gwin->get_effects()->add_effect(std::make_unique<Projectile_effect>(from, to, weapon, sprite, speed));
}

static void Friend_mode_apply_sprite(const std::vector<unsigned char>& data) {
	size_t           pos  = 0;
	const int        num  = Friend_get16(data, pos);
	Actor*           item = Friend_get_actor_ref(data, pos);
	const Tile_coord at   = Friend_get_tile(data, pos);
	int              values[7];
	for (int& value : values) {
		value = static_cast<sint16>(Friend_get16(data, pos));
	}
	if (pos > data.size()) {
		return;
	}
	const auto [xoff, yoff, dx, dy, delay, frame, reps] = values;
	if (item) {
		gwin->get_effects()->add_effect(std::make_unique<Sprites_effect>(num, item, xoff, yoff, dx, dy, frame, reps));
	} else {
		gwin->get_effects()->add_effect(std::make_unique<Sprites_effect>(num, at, dx, dy, delay, frame, reps));
	}
}

// Host: health of creatures and NPCs near the players, when it changes,
// with strength (the most health): a guest's own copy of a creature rolls
// its own random strength, which made full health look hurt.
static std::map<uint32, int> friend_health_sent;

static void Friend_mode_health_pass() {
	Actor_vector nearby;
	Friend_npcs_near_players(nearby);
	std::vector<unsigned char> payload;
	int                        count = 0;
	Friend_put16(payload, 0);    // Count, filled in below.
	for (Actor* actor : nearby) {
		if (!actor || actor->is_in_party() || actor->is_dead()) {
			continue;
		}
		const uint32 creature = Friend_creature_id(actor);
		if (actor->get_npc_num() <= 0 && creature == 0) {
			continue;    // Not known to guests by number.
		}
		const uint32 key    = actor->get_npc_num() > 0 ? static_cast<uint32>(actor->get_npc_num()) : (creature | 0x80000000U);
		const int    health   = actor->get_property(static_cast<int>(Actor::health));
		const int    strength = actor->get_property(static_cast<int>(Actor::strength));
		const int    state    = (health & 0xffff) | (strength << 16);
		const auto   found    = friend_health_sent.find(key);
		if (found != friend_health_sent.end() && found->second == state) {
			continue;
		}
		friend_health_sent[key] = state;
		Friend_put_actor_ref(payload, actor);
		Friend_put16(payload, health & 0xffff);
		Friend_put16(payload, strength & 0xffff);
		++count;
	}
	if (count > 0) {
		payload[0] = static_cast<unsigned char>(count & 0xff);
		payload[1] = static_cast<unsigned char>(count >> 8);
		friend_session.send_blob(Friend_mode_session::Blob_kind::actor_health, payload);
	}
}

static void Friend_mode_apply_health(const std::vector<unsigned char>& data) {
	size_t    pos   = 0;
	const int count = Friend_get16(data, pos);
	for (int i = 0; i < count && pos < data.size(); ++i) {
		Actor*    actor    = Friend_get_actor_ref(data, pos);
		const int health   = static_cast<sint16>(Friend_get16(data, pos));
		const int strength = static_cast<sint16>(Friend_get16(data, pos));
		if (actor && !actor->is_in_party() && pos <= data.size()) {
			actor->set_property(static_cast<int>(Actor::strength), strength);
			actor->set_property(static_cast<int>(Actor::health), health);
		}
	}
}

// Host: a hit on someone ("combat shows hits"): sent whatever the host's
// own setting, and shown on a guest if the guest's is on.
void Friend_mode_note_hit(Game_object* target, int damage, int health_left) {
	if (!Friend_mode_sharing_effects()) {
		return;
	}
	std::vector<unsigned char> payload;
	Friend_put_actor_ref(payload, target);
	Friend_put16(payload, damage & 0xffff);
	Friend_put16(payload, health_left & 0xffff);
	friend_session.send_blob(Friend_mode_session::Blob_kind::actor_hit, payload);
}

static void Friend_mode_apply_hit(const std::vector<unsigned char>& data) {
	size_t    pos    = 0;
	Actor*    target = Friend_get_actor_ref(data, pos);
	const int damage = static_cast<sint16>(Friend_get16(data, pos));
	const int left   = static_cast<sint16>(Friend_get16(data, pos));
	if (!target || pos > data.size() || !Combat::show_hits) {
		return;
	}
	char text[50];
	snprintf(text, sizeof(text), "-%d(%d)", damage, left);
	gwin->get_effects()->remove_text_effect(target);
	gwin->get_effects()->add_text(text, target);
}

// Host: world sounds (doors, levers and other scripts, hits, explosions),
// so guests hear what happens near them.  Ambient sounds and menu clicks
// are each machine's own and are not sent.
void Friend_mode_note_sound(int sfx, const Game_object* obj, const Tile_coord* tile) {
	if (sfx < 0 || !Friend_mode_sharing_effects()) {
		return;
	}
	std::vector<unsigned char> payload;
	Friend_put16(payload, sfx);
	if (obj || tile) {
		Friend_put8(payload, 1);
		Friend_put_tile(payload, tile ? *tile : obj->get_outermost()->get_center_tile());
	} else {
		Friend_put8(payload, 0);
	}
	friend_session.send_blob(Friend_mode_session::Blob_kind::world_sound, payload);
}

static void Friend_mode_apply_sound(const std::vector<unsigned char>& data) {
	size_t    pos    = 0;
	const int sfx    = Friend_get16(data, pos);
	if (pos >= data.size()) {
		return;
	}
	if (data[pos++] != 0) {
		const Tile_coord tile = Friend_get_tile(data, pos);
		if (pos <= data.size()) {
			Audio::get_ptr()->play_sound_effect(sfx, tile);
		}
	} else {
		Audio::get_ptr()->play_sound_effect(sfx);
	}
}

// Shops.  A guest's companion talks to a merchant on the guest's own copy
// (nobody else sees it, and the story flags it sets stay there); each
// purchase (the item, then the gold) goes to the host, which takes the
// party's gold and gives the item.  See docs/friend-mode/shops-and-trainers.md.

// Black Gate merchants and trainers, by NPC number
// (tools/friend-mode/shops_and_trainers.py, "shop" and "train" rows).
static const std::unordered_set<int> friend_merchants{
		18,  19,  24,  37,  38,  47,  50,  51,  52,  53,  54,  55,  59,  67,  74,  79,  87,  92,  102, 118, 121, 123,
		130, 153, 163, 179, 181, 188, 189, 190, 194, 196, 198, 199, 206, 207, 215, 216, 219, 222, 229, 231, 237,
		// Trainers (Inforlem, 181, does both).
		7, 20, 36, 49, 76, 94, 95, 104, 115, 119, 159, 161, 192, 205, 228, 238};
constexpr int friend_gold_shape = 644;

// One a guest may talk to (a merchant or trainer).
static bool Friend_is_merchant(int npc_num) {
	return GAME_BG && friend_merchants.count(npc_num) != 0;
}

// The answers a guest sees with each of them: name, job, bye, and those
// that lead to buying, selling or training; not the story ("murder").
// Made by tools/friend-mode/merchant_answers.py.
static const std::unordered_map<int, std::vector<std::string>> friend_merchant_answers{
		{7, {"bye", "job", "name", "train"}},
		{18, {"armour", "buy", "bye", "job", "name", "nothing", "provisions", "weapons"}},
		{19, {"buy", "bye", "job", "name"}},
		{20, {"bye", "job", "name", "train"}},
		{24, {"bye", "job", "magic", "name", "reagents"}},
		{36, {"bye", "job", "name", "train"}},
		{37, {"buy", "bye", "job", "name"}},
		{38, {"buy", "bye", "job", "name"}},
		{47, {"buy", "bye", "job", "name"}},
		{49, {"bye", "job", "name", "train"}},
		{50, {"buy", "bye", "job", "meats", "name"}},
		{51, {"buy", "bye", "job", "name"}},
		{52, {"bread", "buy", "bye", "job", "name", "sell flour"}},
		{53, {"buy", "bye", "job", "name"}},
		{54, {"buy", "bye", "job", "name"}},
		{55, {"armour", "buy", "bye", "job", "name", "weapons"}},
		{59, {"buy", "bye", "job", "name"}},
		{67, {"bye", "job", "mutton", "name"}},
		{74, {"bye", "job", "name", "reagents"}},
		{76, {"bye", "job", "name", "train"}},
		{79, {"buy", "bye", "job", "name"}},
		{87, {"blacksmith", "buy armour", "buy weapons", "bye", "job", "name", "weapons and armour"}},
		{92, {"buy", "bye", "job", "name"}},
		{94, {"bye", "job", "name", "teacher"}},
		{95, {"bye", "job", "name", "trainer"}},
		{102, {"bye", "job", "name", "reagents"}},
		{104, {"bye", "job", "name", "train"}},
		{115, {"bye", "job", "name", "train"}},
		{118, {"buy refreshment", "bye", "drink", "food", "job", "name", "tailor"}},
		{119, {"Library of Scars", "bye", "dagger", "demonstration", "duellists", "job", "name", "potential", "weaponry"}},
		{121, {"Armoury", "armour", "buy", "bye", "job", "name", "weapons"}},
		{123, {"buy", "bye", "job", "name"}},
		{130, {"Modest Damsel", "bye", "eat or drink", "job", "name"}},
		{153, {"bye", "ink wells", "job", "name", "potions", "quills", "reagents", "sell", "shelves", "they"}},
		{159, {"bye", "job", "name", "tutor"}},
		{161, {"bye", "job", "name", "train"}},
		{163, {"buy", "bye", "drink", "food", "job", "name"}},
		{179, {"buy", "bye", "job", "name"}},
		{181, {"buy", "bye", "job", "mage", "name", "train", "warrior"}},
		{188, {"buy", "bye", "jewelry and potions", "job", "name", "reagents"}},
		{189, {"buy", "bye", "job", "name"}},
		{190, {"buy", "bye", "job", "name"}},
		{192, {"bye", "job", "name", "train"}},
		{194, {"bye", "job", "name", "provisions"}},
		{196, {"armour", "bye", "job", "name", "weapons"}},
		{198, {"bye", "job", "missiles", "name", "sell", "weapons"}},
		{199, {"bye", "job", "name", "sell"}},
		{205, {"bye", "job", "name", "train"}},
		{206, {"buy", "bye", "job", "name"}},
		{207, {"buy", "bye", "drink", "food", "job", "name"}},
		{215, {"buy", "bye", "job", "name"}},
		{216, {"bye", "job", "magic", "name", "potions", "reagents", "sell"}},
		{219, {"buy provisions", "bye", "job", "name"}},
		{222, {"bye", "drink", "job", "name"}},
		{228, {"bye", "job", "name", "train"}},
		{229, {"armour", "bye", "job", "name", "provisions", "weapons"}},
		{231, {"buy", "bye", "job", "name"}},
		{237, {"apothecary", "buy potions", "bye", "job", "name", "potions"}},
		{238, {"bye", "job", "name"}},
};


static std::unordered_map<int, int>                    friend_host_schedules;    // Guest: NPC -> host's schedule.
static std::vector<Usecode_machine::Party_trade_item> friend_pending_adds;      // Guest: bought, not paid yet.
// Guest: gold paid for nothing yet (training pays first), and the
// companion's stat changes that follow it.
static std::optional<Usecode_machine::Party_trade_item> friend_pending_payment;
static std::vector<std::array<int, 2>>                  friend_pending_training;    // Property, change.
static std::vector<unsigned char>                      friend_flags_sent;        // Host: last flags sent.
static std::vector<unsigned char>                      friend_flags_waiting;     // Guest: arrived mid-conversation.
static std::vector<unsigned char>                      friend_host_flags;        // Guest: the host's, last applied.

static void Friend_mode_apply_story_flags(const std::vector<unsigned char>& data);

int Friend_mode_host_schedule(const Actor* npc) {
	if (!npc || friend_session.mode() != Friend_mode_session::Mode::guest) {
		return -1;
	}
	const auto found = friend_host_schedules.find(npc->get_npc_num());
	return found == friend_host_schedules.end() ? -1 : found->second;
}

// Guest: send one purchase or training session to the host: what was paid,
// what the party got, and the companion's stat changes.
static void Friend_mode_send_trade(
		const Usecode_machine::Party_trade_item& payment, const std::vector<Usecode_machine::Party_trade_item>& adds,
		const std::vector<std::array<int, 2>>& training) {
	if (!friend_session.connected()) {
		return;
	}
	std::vector<unsigned char> payload;
	auto put_item = [&](const Usecode_machine::Party_trade_item& item) {
		for (const int value : item) {
			Friend_put16(payload, value & 0xffff);
		}
	};
	Friend_put8(payload, 1);
	put_item(payment);
	Friend_put8(payload, static_cast<int>(adds.size()));
	for (const auto& item : adds) {
		put_item(item);
	}
	Friend_put8(payload, static_cast<int>(training.size()));
	for (const auto& [prop, delta] : training) {
		Friend_put8(payload, prop);
		Friend_put16(payload, delta & 0xffff);
	}
	friend_session.send_blob(Friend_mode_session::Blob_kind::guest_trade, payload);
	cout << "Friend Mode: sent a " << (training.empty() ? "purchase" : "training session") << " (" << payment[0]
		 << " gold)" << endl;
}

// Guest: a payment held for training goes out with the stat changes made
// since (none: a payment for nothing, which stays here for now).
static void Friend_mode_flush_training() {
	if (friend_pending_payment && !friend_pending_training.empty()) {
		Friend_mode_send_trade(*friend_pending_payment, {}, friend_pending_training);
	}
	friend_pending_payment.reset();
	friend_pending_training.clear();
}

void Friend_mode_note_party_trade(bool add, int quantity, int shape, int quality, int frame) {
	if (friend_session.mode() != Friend_mode_session::Mode::guest) {
		return;
	}
	if (add) {
		friend_pending_adds.push_back({quantity, shape, quality, frame});
		return;
	}
	Friend_mode_flush_training();    // A new payment ends the last one.
	if (friend_pending_adds.empty()) {
		// Paid first: training (its stat changes come next).
		friend_pending_payment = Usecode_machine::Party_trade_item{quantity, shape, quality, frame};
		return;
	}
	// Paying for what the party just got.
	Friend_mode_send_trade({quantity, shape, quality, frame}, friend_pending_adds, {});
	friend_pending_adds.clear();
}

void Friend_mode_note_training(int prop, int delta) {
	if (friend_session.mode() == Friend_mode_session::Mode::guest && friend_pending_payment) {
		friend_pending_training.push_back({prop, delta});
	}
}

// Host: a guest's purchase.  Only gold may be paid; the party must have it.
static void Friend_mode_trade_for_guest(const std::vector<unsigned char>& data, Actor* actor) {
	if (!actor) {
		return;
	}
	size_t pos       = 0;
	auto   read_list = [&](std::vector<Usecode_machine::Party_trade_item>& out) {
        const int count = pos < data.size() ? data[pos++] : 0;
        for (int i = 0; i < count && i < 8; ++i) {
            Usecode_machine::Party_trade_item item{};
            for (int& value : item) {
                value = static_cast<sint16>(Friend_get16(data, pos));
            }
            out.push_back(item);
        }
	};
	std::vector<Usecode_machine::Party_trade_item> removes;
	std::vector<Usecode_machine::Party_trade_item> adds;
	read_list(removes);
	read_list(adds);
	// Training: the companion's stat changes (strength, dexterity,
	// intelligence, combat, mana, magic, training points), small ones only.
	std::vector<std::array<int, 2>> training;
	const int                       stat_count = pos < data.size() ? data[pos++] : 0;
	for (int i = 0; i < stat_count && i < 8; ++i) {
		const int prop  = pos < data.size() ? data[pos++] : -1;
		const int delta = static_cast<sint16>(Friend_get16(data, pos));
		training.push_back({prop, delta});
	}
	const bool sane_training = std::all_of(training.begin(), training.end(), [](const auto& change) {
		static const std::unordered_set<int> trainable{
				Actor::strength, Actor::dexterity, Actor::intelligence, Actor::combat,
				Actor::mana,     Actor::magic,     Actor::training};
		return trainable.count(change[0]) && change[1] >= -10 && change[1] <= 10;
	});
	const bool gold_only = !removes.empty()
						   && std::all_of(removes.begin(), removes.end(), [](const auto& item) {
								  return item[1] == friend_gold_shape && item[0] > 0;
							  });
	const bool sane_adds = std::all_of(adds.begin(), adds.end(), [](const auto& item) {
		return item[0] > 0 && item[0] <= 500 && item[1] >= 0;
	});
	// Something must be bought: items, or training.
	if (pos > data.size() || !gold_only || !sane_adds || !sane_training || (adds.empty() == training.empty())) {
		cout << "Friend Mode: refused guest purchase (not a purchase)" << endl;
		Friend_force_item_resync(actor);
		return;
	}
	// The guest already showed the purchase on its copy: resend every party
	// pack either way, so a refused one goes back.
	for (auto& entry : friend_inventory_hashes) {
		entry.second = 0;
	}
	friend_next_item_sync = 0;
	if (!gwin->get_usecode()->friend_party_trade(removes, adds, actor)) {
		cout << "Friend Mode: refused guest purchase (the party can't pay)" << endl;
		return;
	}
	for (const auto& [prop, delta] : training) {    // Only ever the guest's own companion.
		actor->set_property(prop, actor->get_property(prop) + delta);
	}
	if (training.empty()) {
		cout << "Friend Mode: " << actor->get_name() << " bought shape " << adds.front()[1] << " for "
			 << removes.front()[0] << " gold" << endl;
	} else {
		cout << "Friend Mode: " << actor->get_name() << " trained (" << training.size() << " changes) for "
			 << removes.front()[0] << " gold" << endl;
	}
}

bool Friend_mode_guest_talk_to_merchant(Actor* npc) {
	Actor* own = gwin->get_controlled_actor();
	if (!GAME_BG || !npc || !own || friend_session.mode() != Friend_mode_session::Mode::guest
		|| !friend_merchants.count(npc->get_npc_num())) {
		return false;
	}
	Usecode_machine* usecode = gwin->get_usecode();
	friend_pending_adds.clear();
	friend_pending_payment.reset();
	friend_pending_training.clear();
	usecode->set_friend_shopper(own);
	const auto answers = friend_merchant_answers.find(npc->get_npc_num());
	if (answers != friend_merchant_answers.end()) {
		usecode->set_friend_answers(npc->get_usecode(), answers->second);
	}
	gwin->get_effects()->remove_text_effects();
	usecode->init_conversation();
	npc->activate();
	usecode->set_friend_shopper(nullptr);
	usecode->set_friend_answers(-1, {});
	Friend_mode_flush_training();
	friend_pending_adds.clear();
	// Throw away whatever else the conversation changed on this copy: the
	// host's story flags go back, and the host resends the party's packs
	// and the items nearby (a free gift, say, never reached the host).
	std::vector<unsigned char> flags;
	flags.swap(friend_flags_waiting);
	if (flags.empty()) {
		flags = friend_host_flags;
	}
	if (!flags.empty()) {
		Friend_mode_apply_story_flags(flags);
	}
	if (friend_session.connected()) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::resync_request, {1});
	}
	return true;
}

// Y on the host and in single player: the party holds (step 3 of
// docs/friend-mode/leading-companions.md).  Everyone but the one played
// waits where it stands (the Avatar too, while a companion is led; never
// a guest's companion, even one following); Y again, or a change of map, and
// they follow.  Held, they strike whatever hostile is within their weapon's
// reach without moving: at once one attacking them, anything in reach once
// combat mode is on.
static bool             friend_holding  = false;
static std::vector<int> friend_held;           // NPC numbers (0 is the Avatar).
static int              friend_hold_map = -1;

// Held, each waits as a person would (Friend_mode_hold_idle): now and then
// it looks another way, or takes a step or two, never more than a tile
// from where it stopped.
struct Friend_hold_idle {
	Tile_coord spot;             // Where it stopped.
	uint32     next     = 0;     // Ticks of its next idle action.
	uint32     struck   = 0;     // Ticks of its last strike.
	int        steps    = 0;     // Steps left in this little walk.
	bool       placed   = false;    // Spot set (once it has stopped).
};

static std::map<int, Friend_hold_idle> friend_hold_idle;    // By NPC number.
static uint32 friend_hold_line_at = 0;    // Ticks: the next idle line, by anyone.


// QOTC_HOLD_LOG=<file>: a line per idle action and settle.
static void Friend_hold_log(const char* fmt, ...) {
	static FILE* file   = nullptr;
	static bool  opened = false;
	if (!opened) {
		opened = true;
		if (const char* path = std::getenv("QOTC_HOLD_LOG")) {
			file = std::fopen(path, "a");
		}
	}
	if (!file) {
		return;
	}
	va_list args;
	va_start(args, fmt);
	std::fprintf(file, "%u ", static_cast<unsigned>(SDL_GetTicks()));
	std::vfprintf(file, fmt, args);
	std::fputc('\n', file);
	std::fflush(file);
	va_end(args);
}

bool Friend_mode_is_held(const Actor* actor) {
	return friend_holding && actor
		   && std::find(friend_held.begin(), friend_held.end(), actor->get_npc_num()) != friend_held.end();
}

// A guest plays this companion now (not following): it isn't the party's to hold.
bool Friend_mode_guest_plays(const Actor* npc) {
	if (!npc) {
		return false;
	}
	for (const auto& [player, guest] : friend_guests) {
		if (guest.actor == npc->get_npc_num()) {
			return !guest.following;
		}
	}
	return false;
}

// Stop where it is.  Stopping sets the standing frame (and the way its
// walk began), which then slides out the rest of the glide: keep the
// stride frame until the glide is done (Friend_mode_hold_idle stands it
// then), facing the way it was going.
static void Friend_mode_hold_stop(Actor* npc) {
	const int  frame  = npc->get_framenum();
	const int  facing = npc->get_dir_facing();
	int        gx     = 0;
	int        gy     = 0;
	const bool stride = (frame & 0xf) == Actor::step_right_frame || (frame & 0xf) == Actor::step_left_frame;
	npc->stop();
	npc->set_target(nullptr);
	npc->set_schedule_type(Schedule::wait);
	if (stride && npc->get_glide_offset(gx, gy)) {
		npc->change_frame(frame);
	} else if ((npc->get_framenum() & 0xf) == Actor::standing) {
		npc->change_frame(npc->get_dir_framenum(facing, Actor::standing));
	}
	friend_hold_idle.erase(npc->get_npc_num());    // A new spot: where it stops.
}

// A guest's companion, played or following: guests are never held.
static bool Friend_mode_guest_owns(const Actor* npc) {
	for (const auto& [player, guest] : friend_guests) {
		if (guest.actor == npc->get_npc_num()) {
			return true;
		}
	}
	return false;
}

static void Friend_mode_hold_one(Actor* npc) {
	if (!npc || npc->is_dead() || npc == gwin->get_controlled_actor() || Friend_mode_guest_owns(npc)
		|| std::find(friend_held.begin(), friend_held.end(), npc->get_npc_num()) != friend_held.end()) {
		return;
	}
	friend_held.push_back(npc->get_npc_num());
	// Walking with the party (in a step, or between the short walks the
	// party gives followers)?  Then it walks on a few steps the way it was
	// going, a little slower, and stops there, rather than stopping dead.
	int        gx      = 0;
	int        gy      = 0;
	const bool gliding = npc->get_glide_offset(gx, gy);
	const bool walking = friend_holding && !gwin->in_combat() && npc->get_schedule_type() == Schedule::follow_avatar
						 && (gliding || (npc->get_action() && npc->is_moving()));
	const int  std_ms  = gwin->get_std_delay();
	const int  speed   = std::clamp(npc->get_frame_time() > 0 ? npc->get_frame_time() : std_ms, std_ms, 2 * std_ms);
	uint32     glide_start = 0;
	int        glide_ms    = 0;
	npc->get_glide_timing(glide_start, glide_ms);
	const int facing = npc->get_dir_facing();
	Friend_mode_hold_stop(npc);
	if (!walking) {
		return;
	}
	// The way it was going: back along its glide (which points to where it
	// came from), else the way it faces.
	int dx = gx > 0 ? -1 : gx < 0 ? 1 : 0;
	int dy = gy > 0 ? -1 : gy < 0 ? 1 : 0;
	if (!dx && !dy) {
		static constexpr int fx[8] = {0, 1, 1, 1, 0, -1, -1, -1};
		static constexpr int fy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
		dx                         = fx[facing & 7];
		dy                         = fy[facing & 7];
	}
	// Its next step comes when this one's would have (a glide lasts a
	// step and a quarter).
	int delay = 0;
	if (gliding) {
		const int gone = static_cast<int>(SDL_GetTicks() - glide_start);
		delay          = std::max(0, glide_ms * 4 / 5 - gone);
	}
	const int        steps = 3 + std::rand() % 2;
	const Tile_coord from  = npc->get_tile();
	const Tile_coord dest(from.tx + dx * steps, from.ty + dy * steps, from.tz);
	npc->walk_to_tile(dest, speed * 6 / 5, delay, 1);
	Friend_hold_log("%d walks on %d steps %d,%d -> %d,%d (speed %d, delay %d)", npc->get_npc_num(), steps, from.tx,
					from.ty, dest.tx, dest.ty, speed * 6 / 5, delay);
}

static void Friend_mode_release_one(int num) {
	friend_held.erase(std::remove(friend_held.begin(), friend_held.end(), num), friend_held.end());
	friend_hold_idle.erase(num);
	Actor* npc = gwin->get_npc(num);
	if (!npc || npc->is_dead() || npc == gwin->get_controlled_actor() || Friend_mode_guest_plays(npc)
		|| npc->get_schedule_type() != Schedule::wait) {
		return;
	}
	npc->set_schedule_type(gwin->in_combat() ? Schedule::combat : Schedule::follow_avatar);
}

// The Avatar calls the party's order out (guests see it too, by say()).
static void Friend_mode_avatar_calls(const char* text) {
	Actor* avatar = gwin->get_main_actor();
	if (avatar && !avatar->is_dead() && avatar->get_chunk() && !gwin->get_usecode()->in_usecode()) {
		gwin->get_effects()->remove_text_effect(avatar);
		avatar->say(text);
	}
}

static void Friend_mode_set_hold(bool hold) {
	if (hold == friend_holding) {
		return;
	}
	if (hold) {
		friend_holding = true;
		Party_manager* party = gwin->get_party_man();
		for (int i = 0; i < party->get_count(); ++i) {
			Friend_mode_hold_one(gwin->get_npc(party->get_member(i)));
		}
		Friend_mode_hold_one(gwin->get_main_actor());
		friend_hold_map = gwin->get_party_leader()->get_map_num();
		Friend_mode_avatar_calls(Qotc_msg(qm::call_hold));
		friend_hold_line_at = static_cast<uint32>(SDL_GetTicks()) + 20000 + std::rand() % 20000;
		Friend_mode_notice(Qotc_msg(qm::party_holds));
		return;
	}
	const std::vector<int> held = friend_held;
	for (const int num : held) {
		Friend_mode_release_one(num);
	}
	friend_held.clear();
	friend_hold_idle.clear();
	friend_holding = false;
	Friend_mode_avatar_calls(Qotc_msg(qm::call_follow));
	Friend_mode_notice(Qotc_msg(qm::party_follows));
	gwin->get_leader_followers();
}

// Y, and the button under the minimap.  The host and a single player: the
// party holds, or follows again.  A guest: follow the Avatar (the party's
// AI drives our companion) until we walk, or Y again.
static void Friend_mode_hold_or_follow() {
	if (!Friend_mode_is_guest()) {
		Friend_mode_set_hold(!friend_holding);
		return;
	}
	Actor* own = gwin->has_network_friend_control() ? gwin->get_controlled_actor() : nullptr;
	if (!friend_session.connected() || !own || gwin->is_network_dialogue_paused() || gwin->is_network_host_paused()) {
		Mouse::mouse()->flash_shape(Mouse::redx);
		return;
	}
	own->stop();
	friend_session.send_blob(Friend_mode_session::Blob_kind::guest_follow, {static_cast<unsigned char>(!friend_following)});
}

// The button's label (what a click does), or empty when it has nothing to
// do: no companions to hold, or a guest without one.  Hidden while the pad
// is in use: D-pad up, held, does it.
static std::string Friend_mode_hold_button_label() {
	if (Controller_last_input_is_pad()) {
		return {};
	}
	if (Friend_orders_available()) {
		return Qotc_msg(qm::button_orders);    // In combat: battle orders (Hold is among them).
	}
	if (!Friend_mode_is_guest()) {
		return gwin->get_party_man()->get_count() > 0 ? Qotc_msg(friend_holding ? qm::button_follow : qm::button_hold) : std::string();
	}
	if (!friend_session.connected() || !gwin->has_network_friend_control()) {
		return {};
	}
	return Qotc_msg(friend_following ? qm::button_stop : qm::button_follow);    // "Take over" didn't fit.
}

// What the button does, near the top with its key, as the Space hint is.
static void Friend_mode_hold_button_hint() {
	if (Friend_orders_available()) {
		Friend_mode_context_line(Qotc_msg(qm::orders_now, Friend_orders_describe()));
		friend_hint_shown   = Qotc_msg(qm::shortcut, "Ctrl+C");
		friend_hint_at      = static_cast<uint32>(SDL_GetTicks());
		friend_hint_changed = true;
		return;
	}
	std::string what;
	if (!Friend_mode_is_guest()) {
		what = Qotc_msg(friend_holding ? qm::follows_you : qm::holds_here);
	} else {
		what = Qotc_msg(friend_following ? qm::take_over : qm::follow_avatar);
	}
	Friend_mode_context_line(what);
	friend_hint_shown   = Qotc_msg(qm::shortcut, "Y");
	friend_hint_at      = static_cast<uint32>(SDL_GetTicks());
	friend_hint_changed = true;
}

// Battle orders (friendbattle.cc) use the party's Hold and these.
bool Friend_mode_party_holding() {
	return friend_holding;
}

void Friend_mode_set_party_hold(bool hold) {
	Friend_mode_set_hold(hold);
}

void Friend_mode_battle_notice(const std::string& text) {
	Friend_mode_notice(text);
}

// On a pad the pointer is hidden, so the red cursor can't say combat is on.
void Friend_mode_combat_switched(bool on) {
	if (!Controller_last_input_is_pad()) {
		return;
	}
	Friend_mode_top_line(Qotc_msg(on ? qm::combat_mode : qm::peaceful_mode), false, "mode");
}

// Shift+Tab while holding: the one led now isn't held; the one left is.
static void Friend_mode_hold_swap(Actor* left, Actor* taken) {
	if (!friend_holding) {
		return;
	}
	if (taken) {
		friend_held.erase(std::remove(friend_held.begin(), friend_held.end(), taken->get_npc_num()), friend_held.end());
		friend_hold_idle.erase(taken->get_npc_num());
		if (taken == gwin->get_main_actor()) {
			// Walking the Avatar from 'wait' sets everyone following
			// (Game_window::start_actor); from 'follow' it doesn't.
			taken->set_schedule_type(Schedule::follow_avatar);
		}
	}
	Friend_mode_hold_one(left);
}

// Held members, every frame: stand once a step's glide is done, put the
// weapon down a while after the last strike, and now and then look
// around or take a step or two, within a tile of the spot.  Much quieter
// than loiter: seconds apart, and never in combat.
static void Friend_mode_hold_idle(uint32 now) {
	const bool quiet = !gwin->get_usecode()->in_usecode() && !gwin->get_tqueue()->is_paused()
					   && !gwin->is_network_dialogue_paused() && !gwin->is_network_host_paused();
	for (const int num : friend_held) {
		Actor* npc = gwin->get_npc(num);
		if (!npc || npc->is_dead() || !npc->can_act() || npc->get_flag(Obj_flags::asleep)
			|| npc->get_schedule_type() != Schedule::wait) {
			continue;
		}
		int gx = 0;
		int gy = 0;
		if (npc->get_action() || npc->get_glide_offset(gx, gy)) {
			continue;    // Mid-step, or walking on to where it stops.
		}
		Friend_hold_idle& idle = friend_hold_idle[num];
		if (!idle.placed) {
			idle.placed = true;
			idle.spot   = npc->get_tile();
			idle.next   = now + 5000 + std::rand() % 8000;
		}
		const int base = npc->get_framenum() & 0xf;
		const int dir  = npc->get_dir_facing();
		if (base == Actor::step_right_frame || base == Actor::step_left_frame) {
			npc->change_frame(npc->get_dir_framenum(dir, Actor::standing));    // The step is done.
			Friend_hold_log("%d settles at %d,%d", num, npc->get_tile().tx, npc->get_tile().ty);
		} else if (base >= Actor::ready_frame && base <= Actor::strike2_frame) {
			if (!gwin->in_combat() && now - idle.struck > 4000) {
				npc->change_frame(npc->get_dir_framenum(dir, Actor::standing));    // At ease.
			}
			continue;
		} else if (base != Actor::standing) {
			continue;    // Sitting, kneeling and so on: left as it is.
		}
		if (!quiet || gwin->in_combat() || now < idle.next) {
			continue;
		}
		const Tile_coord cur = npc->get_tile();
		const int        off = std::max(std::abs(cur.tx - idle.spot.tx), std::abs(cur.ty - idle.spot.ty));
		// Pushed aside further than a tile: back to the spot.
		bool             step = off > 1 || idle.steps > 0 || std::rand() % 4 == 0;
		if (step) {
			Tile_coord dest = idle.spot;
			if (off <= 1 && !(off == 1 && std::rand() % 3 != 0)) {
				// Somewhere else within a tile of the spot, next to us.
				std::vector<Tile_coord> choices;
				for (int dy = -1; dy <= 1; ++dy) {
					for (int dx = -1; dx <= 1; ++dx) {
						const Tile_coord t(idle.spot.tx + dx, idle.spot.ty + dy, cur.tz);
						if (t != cur && std::abs(t.tx - cur.tx) <= 1 && std::abs(t.ty - cur.ty) <= 1) {
							choices.push_back(t);
						}
					}
				}
				dest = choices[std::rand() % choices.size()];
			}
			if (dest != cur) {
				if (idle.steps == 0 && off <= 1) {
					idle.steps = std::rand() % 3 == 0 ? 2 : 1;    // Now and then a second step.
				}
				npc->walk_to_tile(dest, 2 * gwin->get_std_delay(), 0, 1);
				Friend_hold_log("%d steps %d,%d -> %d,%d (spot %d,%d)", num, cur.tx, cur.ty, dest.tx, dest.ty,
								idle.spot.tx, idle.spot.ty);
			}
			idle.steps = std::max(0, idle.steps - 1);
			idle.next  = now + (idle.steps > 0 ? 900 + std::rand() % 700 : 9000 + std::rand() % 12000);
			continue;
		}
		// Now and then, one of them says something (one at a time, half a
		// minute or so apart).
		// "*yawn*", "Ho hum...", "*sigh*", "Hmm...", "*stretches*", "*whistles*".
		constexpr unsigned idle_lines = 6;
		if (now >= friend_hold_line_at && std::rand() % 5 == 0) {
			const char* line = Qotc_msg(qotc_msg_idle + std::rand() % idle_lines);
			gwin->get_effects()->remove_text_effect(npc);
			npc->say(line);
			Friend_hold_log("%d says %s", num, line);
			friend_hold_line_at = now + 25000 + std::rand() % 30000;
			idle.next           = now + 6000 + std::rand() % 8000;
			continue;
		}
		// Look another way: a quarter or half turn.
		static constexpr int turns[] = {2, 6, 2, 6, 4};
		const int            to      = (dir + turns[std::rand() % 5]) % 8;
		npc->change_frame(npc->get_dir_framenum(to, Actor::standing));
		Friend_hold_log("%d looks %d -> %d", num, dir, to);
		idle.next = now + 6000 + std::rand() % 10000;
	}
}

// Weather remarks (2026-11-22): a few seconds after the weather turns (as
// its colours fade in), one companion says something about it, picked at
// random from those in the party near the Avatar that no player plays.
// Host and single player; guests hear it as any speech.  Not during a
// fight or a conversation (it waits a little, then lets it go), and fog
// at night, which doesn't show, says nothing.
static void Friend_mode_weather_remark_frame() {
	enum Kind {
		unknown = -1,
		clear,
		fog,
		rain,
		snow,
		overcast
	};
	static int    last     = unknown;
	static int    pending  = unknown;
	static uint32 say_at   = 0;    // Ticks: when to say it.
	static uint32 give_up  = 0;
	const uint32  now      = SDL_GetTicks();
	const Game_clock* clock = gwin->get_clock();
	int               kind  = last;
	switch (gwin->get_effects()->get_weather()) {
	case 0:
	case 6:    // Clouds passing: still fair.
		kind = clear;
		break;
	case 1:
		kind = snow;
		break;
	case 2:
		kind = rain;
		break;
	case 4:
		kind = clock->is_foggy() ? fog : clear;
		break;
	case 5:
		kind = overcast;
		break;
	default:
		break;    // Sparkles (Ambrosia): no change.
	}
	if (kind != last) {
		// Starting up, or right after loading: no remark.
		pending = last == unknown ? unknown : kind;
		last    = kind;
		say_at  = now + 2500 + std::rand() % 1500;
		give_up = say_at + 15000;
	}
	if (pending == unknown || now < say_at) {
		return;
	}
	if (now > give_up) {
		pending = unknown;
		return;
	}
	if (gwin->in_combat() || gwin->get_usecode()->in_usecode() || gwin->get_tqueue()->is_paused()
		|| !gwin->main_actor_can_act()) {
		return;    // Later, if it's soon enough.
	}
	// Not about the weather indoors or underground (2026-12-01: "It's nice
	// out!" in a dungeon).  Waits, in case they step out soon.
	const Actor* leader = gwin->get_party_leader();
	if (gwin->is_in_dungeon() || (leader && Under_roof(leader->get_tile()))) {
		return;
	}
	Actor*           members[9];
	const int        count  = gwin->get_party(members, 0);
	const Actor*     avatar = gwin->get_main_actor();
	std::vector<Actor*> speakers;
	for (int i = 0; i < count; i++) {
		Actor* npc = members[i];
		if (npc && npc != avatar && !npc->is_dead() && npc->can_act() && !npc->get_flag(Obj_flags::asleep)
			&& !gwin->is_remote_friend(npc) && !Friend_mode_guest_owns(npc) && npc != Friend_mode_led_companion()
			&& npc->distance(avatar) <= 12) {
			speakers.push_back(npc);
		}
	}
	const int remark = pending;
	pending          = unknown;
	if (speakers.empty()) {
		return;
	}
	const int  hour = clock->get_hour();
	const bool day  = hour >= 6 && hour < 20;
	// A line for the weather, from its range in exultmsg.txt (qotcmsg.h).
	unsigned first;
	switch (remark) {
	case fog:
		first = qotc_msg_weather_fog;
		break;
	case rain:
		first = qotc_msg_weather_rain;
		break;
	case snow:
		first = qotc_msg_weather_snow;
		break;
	case overcast:
		first = qotc_msg_weather_overcast;
		break;
	default:
		first = day ? qotc_msg_weather_sun : qotc_msg_weather_night;
		break;
	}
	const unsigned lines = Qotc_msg_count(first, 16);
	if (lines == 0) {
		return;
	}
	Actor* npc = speakers[std::rand() % speakers.size()];
	gwin->get_effects()->remove_text_effect(npc);
	npc->say(Qotc_msg(first + std::rand() % lines));
}

// Every frame, on the host and in single player.
static void Friend_mode_hold_frame() {
	if (!friend_holding) {
		return;
	}
	if (gwin->get_party_leader()->get_map_num() != friend_hold_map) {
		Friend_mode_set_hold(false);    // Another map: nobody is left behind.
		return;
	}
	// A guest took one held: it is theirs now, not the party's to hold.
	for (const int num : std::vector<int>(friend_held)) {
		const Actor* npc = gwin->get_npc(num);
		if (npc && Friend_mode_guest_owns(npc)) {
			friend_held.erase(std::remove(friend_held.begin(), friend_held.end(), num), friend_held.end());
			friend_hold_idle.erase(num);
		}
	}
	static uint32 next = 0;
	const uint32  now  = SDL_GetTicks();
	Friend_mode_hold_idle(now);
	if (now < next || gwin->get_usecode()->in_usecode() || gwin->get_tqueue()->is_paused()) {
		return;
	}
	next = now + 250;
	static std::map<int, uint32> next_strike;    // By NPC.
	for (const int num : friend_held) {
		Actor* npc = gwin->get_npc(num);
		if (!npc || npc->is_dead() || !npc->can_act() || now < next_strike[num] || npc->get_action()) {
			continue;
		}
		int                points = 0;
		int                weapon = -1;
		Game_object*       obj    = nullptr;
		const Weapon_info* winf   = npc->get_weapon(points, weapon, obj);
		if (!winf || weapon < 0) {
			continue;
		}
		const int    reach = npc->get_effective_range(winf, winf->get_range());
		Actor_vector near;
		npc->find_nearby_actors(near, c_any_shapenum, reach);
		Actor* foe = nullptr;
		for (Actor* each : near) {
			if (Friend_is_hostile_target(npc, each) && npc->distance(each) <= reach
				&& (gwin->in_combat() || each->get_target() == npc)
				&& (!foe || npc->distance(each) < npc->distance(foe))) {
				foe = each;
			}
		}
		if (!foe) {
			continue;
		}
		const int pose = npc->distance(foe) <= 1 ? Actor::strike1_frame : Actor::ready_frame;
		npc->change_frame(npc->get_dir_framenum(npc->get_direction(foe), pose));
		Combat_schedule::attack_target(npc, foe, foe->get_tile(), weapon);
		next_strike[num] = now + 2000;
		friend_hold_idle[num].struck = now;
	}
}

// The companion led was given back without Shift+Tab (Phase 1's safety
// check): it joins a hold, or, given back 'wait' (taken while held),
// follows.
static void Friend_mode_lead_lost(Actor* was) {
	if (!was || was->is_dead() || !was->is_in_party() || was == gwin->get_controlled_actor()
		|| gwin->is_remote_friend(was)) {
		return;
	}
	if (friend_holding) {
		Friend_mode_hold_one(was);
	} else if (was->get_schedule_type() == Schedule::wait) {
		was->set_schedule_type(gwin->in_combat() ? Schedule::combat : Schedule::follow_avatar);
	}
}

// Around a save: held companions are written as following.
static void Friend_mode_hold_saving(bool before) {
	for (const int num : friend_held) {
		Actor* npc = gwin->get_npc(num);
		if (npc && !npc->is_dead()) {
			npc->set_schedule_type(before ? Schedule::follow_avatar : Schedule::wait);
		}
	}
}

// Host: the story flags, as bits, when they change.
static void Friend_mode_story_flags_pass(bool force) {
	Usecode_machine*           usecode = gwin->get_usecode();
	const int                  count   = static_cast<int>(usecode->get_num_global_flags());
	std::vector<unsigned char> payload;
	Friend_put16(payload, count & 0xffff);
	payload.resize(2 + (count + 7) / 8, 0);
	for (int i = 0; i < count; ++i) {
		if (usecode->get_global_flag_unsafe(i)) {
			payload[2 + i / 8] |= static_cast<unsigned char>(1 << (i % 8));
		}
	}
	if (force || payload != friend_flags_sent) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::story_flags, payload);
		friend_flags_sent = std::move(payload);
	}
}

// Host: whether the Avatar is in a scene (2026-10-28): the opening, until
// it's done, or a cutscene, which takes the Avatar out of the player's
// hands (dont_move or dont_render, as Exult's own UI hiding goes by).
// Guests watch the Avatar meanwhile (Friend_mode_apply_scene).  Ending
// waits a second, so the steps of one scene don't flicker guests' views.
static bool   friend_scene_sent   = false;
static uint32 friend_scene_off_at = 0;    // Ticks the scene seemed over.
static bool   friend_avatar_hidden_sent = false;

static bool Friend_mode_avatar_in_scene() {
	Usecode_machine* usecode = gwin->get_usecode();
	return gwin->main_actor_dont_move()
		   || (GAME_BG && !usecode->get_global_flag_bool(Usecode_machine::did_first_scene))
		   || (GAME_SI && !usecode->get_global_flag_bool(Usecode_machine::si_did_first_scene));
}

static void Friend_mode_scene_pass(bool force) {
	constexpr uint32 end_hold_ms = 1000;
	const uint32     now         = static_cast<uint32>(SDL_GetTicks());
	bool             scene       = Friend_mode_avatar_in_scene();
	if (scene) {
		friend_scene_off_at = 0;
	} else if (friend_scene_sent) {
		if (friend_scene_off_at == 0) {
			friend_scene_off_at = now;
		}
		scene = now - friend_scene_off_at < end_hold_ms;
	}
	// The Avatar unseen until the opening shows them (Black Gate's
	// bg_dont_render): only the host's script clears it, so guests are told
	// (2026-10-28; they never saw the Avatar arrive).
	const bool hidden = gwin->get_main_actor()->get_flag(Obj_flags::bg_dont_render);
	if (force || scene != friend_scene_sent || hidden != friend_avatar_hidden_sent) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::scene,
				{static_cast<unsigned char>(scene ? 1 : 0), static_cast<unsigned char>(hidden ? 1 : 0)});
		friend_scene_sent         = scene;
		friend_avatar_hidden_sent = hidden;
	}
}

// Guest: the host's word on a scene.  A guest with a companion watches the
// Avatar, its keys held, until it ends (the main loop's spectating).
static bool friend_host_scene = false;

// A conversation (one's own, or the Avatar's watched by a guest) or a
// scene (the opening too): the skill bar, the minimap and the Follow / Stop
// button step aside (2026-11-02).
bool Friend_mode_hud_hidden() {
	Conversation* conversation = gwin->get_usecode() ? gwin->get_usecode()->get_conversation() : nullptr;
	if ((conversation && conversation->get_num_faces_on_screen() > 0) || gwin->is_network_dialogue_paused()) {
		return true;
	}
	if (Friend_mode_is_guest()) {
		return friend_host_scene && friend_session.connected();
	}
	return gwin->get_main_actor() && Friend_mode_avatar_in_scene();
}

static void Friend_mode_apply_scene(const std::vector<unsigned char>& data) {
	friend_host_scene = !data.empty() && data[0] != 0;
	Main_actor* avatar = gwin->get_main_actor();
	if (data.size() > 1 && avatar && avatar->get_flag(Obj_flags::bg_dont_render) != (data[1] != 0)) {
		if (data[1] != 0) {
			avatar->set_flag(Obj_flags::bg_dont_render);
		} else {
			avatar->clear_flag(Obj_flags::bg_dont_render);
		}
		gwin->set_all_dirty();
	}
}

// Guest: take the host's story flags (after a merchant conversation, if
// one is open, so its answers don't change under it).
static void Friend_mode_apply_story_flags(const std::vector<unsigned char>& data) {
	Usecode_machine* usecode = gwin->get_usecode();
	if (usecode->get_friend_shopper()) {
		friend_flags_waiting = data;
		return;
	}
	size_t    pos   = 0;
	const int count = Friend_get16(data, pos);
	for (int i = 0; i < count && 2 + static_cast<size_t>(i / 8) < data.size(); ++i) {
		usecode->set_global_flag(i, (data[2 + i / 8] >> (i % 8)) & 1);
	}
	if (&data != &friend_host_flags) {
		friend_host_flags = data;
	}
}

// Host: every NPC's state guests can't see from the moves near the players
// (2026-11-08): whether the Avatar has met them (Exult names only those met:
// a guest kept "peasant" after the name was asked) and whether they are on
// the map, with their tile (Weston freed from Britain's prison stayed in
// his cell on the guest).  Sent for the NPCs that changed: npc (2), flags
// (1: 1 met, 2 off the map), tile (2, 2, 1).
static std::vector<unsigned char> friend_npc_roster_sent;    // Per NPC: flags, tile (6 bytes).

static void Friend_mode_npc_roster_pass(bool force) {
	const int                  count = gwin->get_num_npcs();
	std::vector<unsigned char> payload;
	if (force || friend_npc_roster_sent.size() != static_cast<size_t>(count) * 6) {
		friend_npc_roster_sent.assign(static_cast<size_t>(count) * 6, 0xff);
	}
	for (int num = 1; num < count; ++num) {
		Actor* npc = gwin->get_npc(num);
		if (!npc || npc->is_unused()) {
			continue;
		}
		const bool    off   = !npc->get_chunk() || npc->is_pos_invalid() || npc->get_map() != gwin->get_map();
		const uint8   flags = (npc->get_flag(Obj_flags::met) ? 1 : 0) | (off ? 2 : 0);
		const Tile_coord at = off ? Tile_coord(0, 0, 0) : npc->get_tile();
		unsigned char entry[6] = {flags,
								  static_cast<unsigned char>(at.tx & 0xff),
								  static_cast<unsigned char>((at.tx >> 8) & 0xff),
								  static_cast<unsigned char>(at.ty & 0xff),
								  static_cast<unsigned char>((at.ty >> 8) & 0xff),
								  static_cast<unsigned char>(at.tz & 0xff)};
		unsigned char* sent = &friend_npc_roster_sent[static_cast<size_t>(num) * 6];
		// A move counts only past a few tiles: the moves near the players
		// (100 ms) carry the rest.
		const int  sent_tx  = sent[1] | (sent[2] << 8);
		const int  sent_ty  = sent[3] | (sent[4] << 8);
		const bool moved    = std::abs(sent_tx - at.tx) > 8 || std::abs(sent_ty - at.ty) > 8;
		if (sent[0] == flags && !moved) {
			continue;
		}
		std::copy(entry, entry + 6, sent);
		Friend_put16(payload, num);
		Friend_put8(payload, flags);
		Friend_put16(payload, at.tx);
		Friend_put16(payload, at.ty);
		Friend_put8(payload, at.tz);
	}
	if (!payload.empty()) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::npc_roster, payload);
	}
}

// Guest: the host's NPC roster.  Our own companion and the party come by
// their own messages; the rest are named as the host names them, taken off
// our map when the host's are gone, and put where the host's are when far.
static void Friend_mode_apply_npc_roster(const std::vector<unsigned char>& data) {
	size_t pos = 0;
	while (pos + 8 <= data.size()) {
		const int        num   = Friend_get16(data, pos);
		const int        flags = data[pos++];
		const int        tx    = Friend_get16(data, pos);
		const int        ty    = Friend_get16(data, pos);
		const int        tz    = data[pos++];
		Actor*           npc   = gwin->get_npc(num);
		if (!npc || npc == gwin->get_main_actor() || npc == gwin->get_controlled_actor()) {
			continue;
		}
		if (flags & 1) {
			npc->set_flag(Obj_flags::met);
		} else {
			npc->clear_flag(Obj_flags::met);
		}
		if (npc->is_in_party() || npc->is_dead()) {
			continue;    // The party list and the deaths say where these are.
		}
		const bool here = npc->get_chunk() && !npc->is_pos_invalid();
		if (flags & 2) {
			if (here) {
				// As Usecode's remove_npc: off the map, kept.
				npc->set_schedule_type(Schedule::wait);
				gwin->add_dirty(npc);
				Game_object_shared keep;
				npc->remove_this(&keep);
				cout << "Friend Mode: host took NPC " << num << " off the map" << endl;
			}
			continue;
		}
		const Tile_coord at(tx, ty, tz);
		if (!here || npc->get_tile().distance(at) > 8) {
			npc->set_schedule_type(Schedule::wait);
			npc->stop();
			npc->move(at);
			gwin->add_dirty(npc);
		}
	}
	gwin->set_all_dirty();    // Names on labels and the target's.
}

// Both sides: say when our journal opens or closes, so the other side can
// show "Someone is writing in the party journal."
static bool friend_journal_open_sent = false;
static bool friend_peer_journal_open = false;

// The host tells each guest whether anyone else (the host or another
// guest) has the journal open.
static void Friend_mode_journal_open_pass(bool force) {
	if (!friend_session.connected()) {
		friend_journal_open_sent = false;
		if (friend_peer_journal_open) {
			friend_peer_journal_open = false;
			gwin->set_all_dirty();
		}
		return;
	}
	const bool open = Notebook_gump::get_instance() != nullptr;
	if (friend_session.mode() == Friend_mode_session::Mode::guest) {
		if (force || open != friend_journal_open_sent) {
			friend_journal_open_sent = open;
			friend_session.send_blob(
					Friend_mode_session::Blob_kind::journal_open, {static_cast<unsigned char>(open)});
		}
		return;
	}
	bool any_guest = false;
	for (auto& [player, guest] : friend_guests) {
		any_guest = any_guest || guest.journal_open;
		bool others = open;
		for (const auto& [other, entry] : friend_guests) {
			others = others || (other != player && entry.journal_open);
		}
		if (force || others != guest.journal_open_sent) {
			guest.journal_open_sent = others;
			friend_session.send_blob(
					Friend_mode_session::Blob_kind::journal_open, {static_cast<unsigned char>(others)}, player);
		}
	}
	if (any_guest != friend_peer_journal_open) {
		friend_peer_journal_open = any_guest;
		gwin->set_all_dirty();    // The bar appears or goes.
	}
}

// Guest: someone else's journal opened or closed.  Host: a guest's did.
static void Friend_mode_apply_journal_open(const std::vector<unsigned char>& data, int player = 0) {
	const bool open = !data.empty() && data[0] != 0;
	if (Friend_guest* guest = Friend_guest_of(player)) {
		guest->journal_open = open;
		return;    // The next pass updates the bar and tells the others.
	}
	if (open != friend_peer_journal_open) {
		friend_peer_journal_open = open;
		gwin->set_all_dirty();    // The bar appears or goes.
	}
}

static void Friend_mode_apply_journal_writers(const std::vector<unsigned char>& data) {
	size_t                     pos   = 0;
	const int                  count = Friend_get16(data, pos);
	std::map<int, std::string> others;
	for (int i = 0; i < count && pos + 3 <= data.size(); ++i) {
		const int note   = Friend_get16(data, pos);
		const int writer = data[pos++];
		if (writer == friend_writer_host) {
			others[note] = friend_session.remote_player_name_value();
		} else if (writer != Friend_journal_writer(friend_session.local_player())) {
			others[note] = Friend_mode_player_name(writer - 1);
		}
	}
	Notebook_gump::set_remote_writers(others);
}

// Guest: show text an object spoke on the host.  Its shape may already have
// changed here or not yet (a chest unlocks by swapping shape), so fall back
// to a door, then to anything else on that tile.
static void Friend_mode_apply_object_speech(const std::vector<unsigned char>& data) {
	if (data.size() < 8) {
		return;
	}
	auto            get16 = [&](std::size_t at) { return data[at] | (data[at + 1] << 8); };
	const Tile_coord tile(get16(0), get16(2), data[4]);
	const int        shape = get16(5);
	const std::string text(data.begin() + 7, data.end());
	Game_object* obj = Friend_find_door(tile, shape, c_any_framenum);
	if (!obj) {
		Game_object_vector found;
		Game_object::find_nearby(found, tile, c_any_shapenum, 0, 0xb0);
		for (Game_object* candidate : found) {
			if (candidate->get_tile() == tile && !candidate->get_owner()) {
				obj = candidate;
				break;
			}
		}
	}
	if (obj) {
		gwin->get_effects()->remove_text_effect(obj);
		gwin->get_effects()->add_text(text.c_str(), obj);
	}
}

// ---- Party status ---------------------------------------------------------
// The host owns health, food and status effects (poison runs on its timers).
// It sends each party member's status when it changes; the guest copies it
// without starting timers of its own, and flashes the hit outline when
// health drops so poison and damage show.

namespace {
// Eight at most (one byte).  Invisible: Shamino's Vanish shows on guests too.
constexpr int friend_status_flags[] = {Obj_flags::asleep,    Obj_flags::charmed,    Obj_flags::cursed,
									   Obj_flags::paralyzed, Obj_flags::poisoned,   Obj_flags::protection,
									   Obj_flags::might,     Obj_flags::invisible};
static_assert(std::size(friend_status_flags) <= 8, "party status sends the flags in one byte");
std::vector<unsigned char> friend_last_party_status;
}    // namespace

// Stats sent with party status (after health and food).
constexpr std::array<int, 7> friend_status_stats{
		Actor::strength, Actor::dexterity, Actor::intelligence, Actor::combat,
		Actor::mana,     Actor::magic,     Actor::training};

static std::vector<unsigned char> Friend_party_status() {
	std::vector<Actor*> party_actors{gwin->get_main_actor()};
	Party_manager*      party = gwin->get_party_man();
	for (int i = 0; i < party->get_count(); ++i) {
		party_actors.push_back(gwin->get_npc(party->get_member(i)));
	}
	std::vector<unsigned char> out;
	for (Actor* actor : party_actors) {
		if (!actor) {
			continue;
		}
		int bits = 0;
		for (std::size_t i = 0; i < std::size(friend_status_flags); ++i) {
			if (actor->get_flag(friend_status_flags[i])) {
				bits |= 1 << i;
			}
		}
		Friend_put16(out, actor->get_npc_num());
		Friend_put8(out, bits);
		Friend_put16(out, actor->get_property(static_cast<int>(Actor::health)) + 128);    // Can go negative.
		Friend_put8(out, actor->get_property(static_cast<int>(Actor::food_level)));
		// Stats, training points and experience (the level comes from it),
		// so training and level-ups show on guests.
		for (const int prop : friend_status_stats) {
			Friend_put16(out, actor->get_property(prop) & 0xffff);
		}
		const int exp = actor->get_property(static_cast<int>(Actor::exp));
		Friend_put16(out, exp & 0xffff);
		Friend_put16(out, (exp >> 16) & 0xffff);
	}
	return out;
}

// Host: send party status if it changed (or always, after a world send).
static void Friend_mode_status_pass(bool force) {
	std::vector<unsigned char> status = Friend_party_status();
	if (force || status != friend_last_party_status) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::party_status, status);
		friend_last_party_status = std::move(status);
	}
}

static void Friend_mode_apply_party_status(const std::vector<unsigned char>& data) {
	auto              get16 = [&](std::size_t at) { return data[at] | (data[at + 1] << 8); };
	const std::size_t entry = 6 + 2 * std::size(friend_status_stats) + 4;
	for (std::size_t at = 0; at + entry <= data.size(); at += entry) {
		const int npc    = get16(at);
		const int bits   = data[at + 2];
		const int health = get16(at + 3) - 128;
		const int food   = data[at + 5];
		Actor*    actor  = npc == 0 ? static_cast<Actor*>(gwin->get_main_actor()) : gwin->get_npc(npc);
		if (!actor) {
			continue;
		}
		for (std::size_t i = 0; i < std::size(friend_status_flags); ++i) {
			const bool on = (bits & (1 << i)) != 0;
			if (actor->get_flag(friend_status_flags[i]) != on) {
				actor->set_friend_status_flag(friend_status_flags[i], on);
			}
		}
		if (health < actor->get_property(static_cast<int>(Actor::health))) {
			actor->flash_hit();
		}
		actor->set_property(static_cast<int>(Actor::health), health);
		actor->set_property(static_cast<int>(Actor::food_level), food);
		// Experience first: on its own it would add training points for a
		// new level, which the host's training value then replaces.
		const std::size_t stats = at + 6;
		const std::size_t exp_at = stats + 2 * std::size(friend_status_stats);
		actor->set_property(static_cast<int>(Actor::exp), get16(exp_at) | (get16(exp_at + 2) << 16));
		for (std::size_t i = 0; i < std::size(friend_status_stats); ++i) {
			actor->set_property(friend_status_stats[i], static_cast<sint16>(get16(stats + 2 * i)));
		}
	}
	gwin->set_all_dirty();    // Portraits show poison and health; stats windows.
}

// ---- Game clock and weather ---------------------------------------------
// The host sends its day, time and weather twice a second when they change.
// The guest's clock stops advancing on its own (hunger, healing and schedule
// changes stay with the host) and jumps to the host's time.

namespace {
constexpr uint32           friend_clock_sync_ms = 500;
std::vector<unsigned char> friend_last_clock;
int                        friend_guest_weather = 0;    // Weather the guest last applied.
}    // namespace

static void Friend_mode_clock_pass(bool force) {
	const Game_clock*          clock = gwin->get_clock();
	std::vector<unsigned char> out;
	Friend_put16(out, clock->get_day() & 0xffff);
	Friend_put16(out, clock->get_day() >> 16);
	Friend_put8(out, clock->get_hour());
	Friend_put8(out, clock->get_minute());
	Friend_put8(out, clock->get_ticks());
	Friend_put8(out, gwin->get_effects()->get_weather());
	// The Light spell (2026-11-14): when it ends, as a game minute (0: none),
	// and the permanent kind.  The guest's clock is ours, so it ends there too.
	const unsigned long light = gwin->get_special_light();
	Friend_put16(out, static_cast<int>(light & 0xffff));
	Friend_put16(out, static_cast<int>((light >> 16) & 0xffff));
	Friend_put8(out, gwin->get_ambient_light() ? 1 : 0);
	if (force || out != friend_last_clock) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::game_clock, out);
		friend_last_clock = std::move(out);
	}
}

static void Friend_mode_apply_clock(const std::vector<unsigned char>& data) {
	if (data.size() < 8) {
		return;
	}
	const int day = data[0] | (data[1] << 8) | (data[2] << 16) | (data[3] << 24);
	Game_clock* clock = gwin->get_clock();
	clock->set_network_follower(true);
	clock->apply_network_time(day, data[4], data[5], data[6]);
	const int weather = data[7];
	// Also when ours has turned into something else since (2026-12-01: the
	// host had rain, the guest clear skies, until the host's next change):
	// at most every 10 s, so a weather that doesn't report itself back
	// the same can't flicker.
	static uint32 last_reapply = 0;
	const uint32  now          = SDL_GetTicks();
	const bool    drifted      = weather == friend_guest_weather && gwin->get_effects()->get_weather() != weather
							 && now - last_reapply > 10000;
	if (weather != friend_guest_weather || drifted) {
		if (drifted) {
			cout << "Friend Mode: weather " << gwin->get_effects()->get_weather() << " here, host's " << weather
				 << "; back to the host's" << endl;
		}
		last_reapply         = now;
		friend_guest_weather = weather;
		// Only the host's one weather: fog after rain doesn't keep the rain.
		gwin->get_effects()->remove_weather_effects();
		Egg_object::set_weather(weather, 0, nullptr);    // Lasts until the host's changes.
	}
	if (data.size() >= 13) {
		const unsigned long light = static_cast<unsigned long>(data[8] | (data[9] << 8))
									| (static_cast<unsigned long>(data[10] | (data[11] << 8)) << 16);
		if (gwin->set_network_light(light, data[12] != 0)) {
			clock->set_palette();    // Brighter, or back to the hour's.
		}
	}
}

// ---- Creature sync -------------------------------------------------------
// Monsters have no NPC number, so the host gives each one near the players a
// network ID.  When the set of creatures near the players changes (one
// appears, dies or leaves), the host sends the whole list; guests create the
// ones they lack, frozen, and delete the rest, including any their own world
// made.  Moves go out every 100 ms as creature states keyed by ID.

namespace {
struct Friend_creature_entry {
	uint32     id    = 0;
	int        shape = 0, frame = 0, align = 0, flags = 0;
	Tile_coord tile;
};

enum Friend_creature_flags { friend_creature_invisible = 1 };

uint32                                      friend_next_creature_id = 1;
std::vector<unsigned char>                  friend_last_creature_set;    // Host: IDs, shapes, alignment, flags.
std::unordered_map<uint32, uint64>          friend_creature_sent;        // Host: ID -> last tile and frame sent.
std::map<uint32, Friend_creature_entry>     friend_guest_creatures;      // Guest: the host's list, kept current.
uint32                                      friend_next_guest_creature_pass = 0;
bool                                        friend_guest_have_creatures     = false;    // A list has arrived.

uint64 Friend_pack_creature_state(const Tile_coord& t, int frame) {
	return static_cast<uint64>(t.tx & 0xffff) | (static_cast<uint64>(t.ty & 0xffff) << 16)
		   | (static_cast<uint64>(t.tz & 0xff) << 32) | (static_cast<uint64>(frame & 0xff) << 40);
}
}    // namespace

// A creature the host syncs: no NPC number, alive, on the map near players.
static bool Friend_creature_in_sync_area(Monster_actor* creature, const std::unordered_set<int>& chunks) {
	if (creature->get_npc_num() > 0 || creature->is_dead() || creature->is_pos_invalid()
		|| creature->get_map() != gwin->get_main_actor()->get_map()) {
		return false;
	}
	return chunks.count(creature->get_cy() * c_num_chunks + creature->get_cx()) != 0;
}

// Host: send the creature list if creatures appeared or went (or always).
static void Friend_mode_creature_pass(bool force) {
	if (!gwin->get_main_actor()) {
		return;
	}
	const std::unordered_set<int> chunks = Friend_sync_chunks();
	std::vector<Monster_actor*>   creatures;
	for (Monster_actor* creature = Monster_actor::get_first_in_world(); creature;
		 creature = creature->get_next_in_world()) {
		if (!Friend_creature_in_sync_area(creature, chunks)) {
			continue;
		}
		if (creature->get_friend_net_id() == 0) {
			creature->set_friend_net_id(friend_next_creature_id++);
		}
		creatures.push_back(creature);
	}
	std::sort(creatures.begin(), creatures.end(), [](const Monster_actor* a, const Monster_actor* b) {
		return a->get_friend_net_id() < b->get_friend_net_id();
	});
	std::vector<unsigned char> set;
	std::vector<unsigned char> payload;
	Friend_put16(payload, static_cast<int>(creatures.size()));
	for (Monster_actor* creature : creatures) {
		const uint32     id    = creature->get_friend_net_id();
		const int        flags = creature->get_flag(Obj_flags::invisible) ? friend_creature_invisible : 0;
		const Tile_coord t     = creature->get_tile();
		for (std::vector<unsigned char>* out : {&set, &payload}) {
			Friend_put16(*out, static_cast<int>(id & 0xffff));
			Friend_put16(*out, static_cast<int>(id >> 16));
			Friend_put16(*out, creature->get_shapenum());
			Friend_put8(*out, creature->get_alignment());
			Friend_put8(*out, flags);
		}
		Friend_put8(payload, creature->get_framenum());
		Friend_put16(payload, t.tx);
		Friend_put16(payload, t.ty);
		Friend_put8(payload, t.tz);
	}
	if (!force && set == friend_last_creature_set) {
		return;
	}
	friend_last_creature_set = std::move(set);
	friend_creature_sent.clear();
	for (Monster_actor* creature : creatures) {
		friend_creature_sent[creature->get_friend_net_id()]
				= Friend_pack_creature_state(creature->get_tile(), creature->get_framenum());
	}
	friend_session.send_blob(Friend_mode_session::Blob_kind::creature_list, payload);
	cout << "Friend Mode: sent " << creatures.size() << " creature(s)" << endl;
}

// Host: send the creatures in the list that moved or changed frame.
// A move that came over the network: glide there, as a step does, rather
// than jump a tile (move() doesn't glide; only walking's steps did, so on
// guests everyone else, and on the host each guest's companion, jumped from
// tile to tile).  A long way (a teleport) or another map just moves.
template <typename Move>
static void Friend_glide_move(Actor* actor, Move&& move) {
	if (!gwin->is_smooth_walk() || !actor->get_chunk()) {
		move();
		return;
	}
	const Tile_coord from = actor->get_tile();
	const int        map  = actor->get_map_num();
	int              ox   = 0;
	int              oy   = 0;
	actor->get_glide_offset(ox, oy);
	move();
	if (actor->get_chunk() && actor->get_map_num() == map && actor->get_tile() != from) {
		actor->begin_glide(from, ox, oy);
	}
}

static void Friend_mode_creature_moves() {
	for (Monster_actor* creature = Monster_actor::get_first_in_world(); creature;
		 creature = creature->get_next_in_world()) {
		auto found = friend_creature_sent.find(creature->get_friend_net_id());
		if (found == friend_creature_sent.end() || creature->is_pos_invalid()) {
			continue;
		}
		const Tile_coord t     = creature->get_tile();
		const uint64     state = Friend_pack_creature_state(t, creature->get_framenum());
		if (state != found->second) {
			found->second = state;
			friend_session.send_creature_state(found->first, t.tx, t.ty, t.tz, creature->get_framenum());
		}
	}
}

// Guest: make a creature's look and place match the host's entry.
static void Friend_creature_match(Monster_actor* creature, const Friend_creature_entry& entry) {
	if (creature->get_tile() != entry.tile) {
		Friend_glide_move(creature, [&]() {
			creature->move(entry.tile.tx, entry.tile.ty, entry.tile.tz);
		});
	}
	if (creature->get_framenum() != entry.frame) {
		creature->change_frame(entry.frame);
	}
	const bool invisible = (entry.flags & friend_creature_invisible) != 0;
	if (creature->get_flag(Obj_flags::invisible) != invisible) {
		if (invisible) {
			creature->set_flag(Obj_flags::invisible);
		} else {
			creature->clear_flag(Obj_flags::invisible);
		}
	}
}

// Guest: keep exactly the host's creatures.  Runs when the list arrives and
// a few times a second, since the guest's own map loading can add creatures
// (from the map files) or drop them.
static void Friend_mode_guest_creature_pass(bool now) {
	const uint32 ticks = SDL_GetTicks();
	if (!now && ticks < friend_next_guest_creature_pass) {
		return;
	}
	friend_next_guest_creature_pass = ticks + friend_item_sync_ms;
	if (!friend_guest_have_creatures || !gwin->get_main_actor()) {
		return;
	}
	std::vector<Monster_actor*> extra;
	std::unordered_set<uint32>  present;
	for (Monster_actor* creature = Monster_actor::get_first_in_world(); creature;
		 creature = creature->get_next_in_world()) {
		if (creature->get_npc_num() > 0) {
			continue;    // Numbered NPCs follow NPC states.
		}
		const uint32 id    = creature->get_friend_net_id();
		auto         found = friend_guest_creatures.find(id);
		if (id == 0 || found == friend_guest_creatures.end() || found->second.shape != creature->get_shapenum()
			|| !present.insert(id).second) {
			extra.push_back(creature);
		}
	}
	bool changed = !extra.empty();
	for (Monster_actor* creature : extra) {
		gwin->add_dirty(creature);
		creature->remove_this();
	}
	Game_map* map = gwin->get_map();
	for (const auto& [id, entry] : friend_guest_creatures) {
		if (present.count(id)) {
			continue;
		}
		const int cx = entry.tile.tx / c_tiles_per_chunk;
		const int cy = entry.tile.ty / c_tiles_per_chunk;
		if (!map || !map->is_chunk_read(cx, cy)) {
			continue;    // Created once the guest's map has that area.
		}
		const Game_object_shared made
				= Monster_actor::create(entry.shape, entry.tile, Schedule::wait, entry.align, true, false);
		auto* creature = static_cast<Monster_actor*>(made.get());
		creature->set_friend_net_id(id);
		creature->set_alignment(entry.align);
		creature->stop();
		Friend_creature_match(creature, entry);
		changed = true;
	}
	if (changed) {
		gwin->set_all_dirty();
	}
}

static void Friend_mode_apply_creature_list(const std::vector<unsigned char>& data) {
	auto get16 = [&](std::size_t at) { return data[at] | (data[at + 1] << 8); };
	if (data.size() < 2) {
		return;
	}
	const int   count = get16(0);
	std::size_t at    = 2;
	friend_guest_creatures.clear();
	friend_guest_have_creatures = true;
	for (int i = 0; i < count && at + 14 <= data.size(); ++i, at += 14) {
		Friend_creature_entry entry;
		entry.id    = static_cast<uint32>(get16(at)) | (static_cast<uint32>(get16(at + 2)) << 16);
		entry.shape = get16(at + 4);
		entry.align = data[at + 6];
		entry.flags = data[at + 7];
		entry.frame = data[at + 8];
		entry.tile  = Tile_coord(get16(at + 9), get16(at + 11), data[at + 13]);
		friend_guest_creatures[entry.id] = entry;
	}
	Friend_mode_guest_creature_pass(true);
	// Existing creatures may have moved since the last states.
	for (const auto& [id, entry] : friend_guest_creatures) {
		if (Monster_actor* creature = Friend_creature_by_id(id)) {
			Friend_creature_match(creature, entry);
		}
	}
}

static void Friend_mode_apply_creature_state(uint32 id, const Tile_coord& tile, int frame) {
	auto found = friend_guest_creatures.find(id);
	if (found == friend_guest_creatures.end()) {
		return;    // Not (yet) in the host's list.
	}
	found->second.tile  = tile;
	found->second.frame = frame;
	if (Monster_actor* creature = Friend_creature_by_id(id)) {
		Friend_creature_match(creature, found->second);
	}
}

bool Friend_mode_is_guest() {
	return friend_session.mode() == Friend_mode_session::Mode::guest;
}

// Keyboard play options (exult.h): WASD movement (Game Input) and the
// Target System (its own options page).  Each machine keeps its own.
bool                            Friend_wasd_movement  = true;
bool                            Friend_running        = true;
bool                            Friend_keyboard_targeting = true;
bool                            Friend_targeting_circle      = true;
bool                            Friend_targeting_party       = true;
bool                            Friend_targeting_loot        = true;
bool                            Friend_targeting_decor       = false;
bool                            Friend_targeting_furniture   = false;
bool                            Friend_targeting_interactive = true;
bool                            Friend_targeting_levers      = true;
bool                            Friend_targeting_signs       = true;
bool                            Friend_sort_key              = true;

// The Target System options, from the config (at start) and back to it
// (the options page's OK).
void Friend_targeting_load_settings() {
	config->value("config/gameplay/keyboard_targeting", Friend_keyboard_targeting, true);
	config->value("config/gameplay/targeting/range_circle", Friend_targeting_circle, true);
	config->value("config/gameplay/targeting/party", Friend_targeting_party, true);
	config->value("config/gameplay/targeting/loot", Friend_targeting_loot, true);
	config->value("config/gameplay/targeting/decor", Friend_targeting_decor, false);
	config->value("config/gameplay/targeting/furniture", Friend_targeting_furniture, false);
	config->value("config/gameplay/targeting/doors_and_lamps", Friend_targeting_interactive, true);
	config->value("config/gameplay/targeting/levers", Friend_targeting_levers, true);
	config->value("config/gameplay/targeting/signs", Friend_targeting_signs, true);
	config->value("config/gameplay/smart_placement", Gump::smart_placement, true);
	config->value("config/gameplay/sort_key", Friend_sort_key, true);
	Gump::sort_button = Friend_sort_key;
}

void Friend_targeting_save_settings() {
	auto put = [](const char* key, bool on) {
		config->set(key, on ? "yes" : "no", false);
	};
	put("config/gameplay/keyboard_targeting", Friend_keyboard_targeting);
	put("config/gameplay/targeting/range_circle", Friend_targeting_circle);
	put("config/gameplay/targeting/party", Friend_targeting_party);
	put("config/gameplay/targeting/loot", Friend_targeting_loot);
	put("config/gameplay/targeting/decor", Friend_targeting_decor);
	put("config/gameplay/targeting/furniture", Friend_targeting_furniture);
	put("config/gameplay/targeting/doors_and_lamps", Friend_targeting_interactive);
	put("config/gameplay/targeting/levers", Friend_targeting_levers);
	put("config/gameplay/targeting/signs", Friend_targeting_signs);
	put("config/gameplay/smart_placement", Gump::smart_placement);
	put("config/gameplay/sort_key", Friend_sort_key);
	Gump::sort_button = Friend_sort_key;
	config->write_back();
}

// WASD movement.  The main loop reads the four keys' state every frame and
// walks that way (two keys diagonally), as the arrow keys do; reading the
// state rather than key-up events means a key let go while a menu or
// another window had the keyboard never sticks.  The key bindings don't
// see the keys; Shift with one does what the key alone did (Shift+W the
// watch, Shift+S Save).
static int friend_wasd_dx = 0;    // The direction walked last frame.
static int friend_wasd_dy = 0;

// One of the four keys, by where it sits on the keyboard.
static bool Friend_is_wasd_key(SDL_Scancode code) {
	return code == SDL_SCANCODE_W || code == SDL_SCANCODE_A || code == SDL_SCANCODE_S || code == SDL_SCANCODE_D;
}

// Return to Main Menu: Exult cannot tear its game down and run the title
// menu again in the same process, so main() starts it afresh (the same
// arguments without the Co-Op ones, skipping the intro).
static bool                     friend_return_to_menu = false;
static bool                     arg_skip_intro        = false;
static std::vector<std::string> friend_restart_args;    // As launched; [0] is the program.

void Friend_mode_request_main_menu() {
	friend_return_to_menu = true;
}

#ifndef __EMSCRIPTEN__
static void Friend_mode_restart_at_menu() {
	friend_session.stop();    // Guests (or the host) see us leave now.
	std::vector<std::string> args;
	for (std::size_t i = 0; i < friend_restart_args.size(); ++i) {
		const std::string& arg = friend_restart_args[i];
		if (arg == "--friend-join" || arg == "--friend-port") {
			++i;    // And its value.
		} else if (arg != "--friend-host" && arg != "--skip-intro") {
			args.push_back(arg);
		}
	}
	args.emplace_back("--skip-intro");
	std::vector<char*> argv;
	for (std::string& arg : args) {
		argv.push_back(arg.data());
	}
	argv.push_back(nullptr);
	Controller_quit();    // (Already, after Play(); harmless twice.)
	SDL_Quit();
#if defined(_WIN32)
	_spawnv(_P_NOWAIT, argv[0], argv.data());
#else
	execv(argv[0], argv.data());
	perror("Return to Main Menu: could not start Exult again");
#endif
}
#endif    // !__EMSCRIPTEN__

// Co-Op Mode hosting: chosen on the title menu (or --friend-host) before a
// game starts, or switched on during play from the game menu.
bool Friend_mode_hosting() {
	return arg_friend_host;
}

// The lobby that hands out codes (tools/lobby); "off" (or empty) for none.
// The default is the build's (qotcservices.h).
static std::string Friend_mode_lobby_url() {
	std::string url;
	config->value("config/friend/lobby_url", url, QOTC_LOBBY_URL);
	return url == "off" ? std::string() : url;
}

// How guests join: by lobby code (default) or by IP address.
bool Friend_mode_coop_by_lobby() {
	std::string type;
	config->value("config/friend/join_by", type, "lobby");
	return type != "ip" && !Friend_mode_lobby_url().empty();
}

// Host: the password guests must give (empty for none), for as long as
// Exult runs; never saved, so a new session starts without one.
static std::string friend_host_password;

static std::string Friend_mode_password() {
	return friend_host_password;
}

// Older builds kept the host's password in exult.cfg: drop it.
static void Friend_mode_forget_saved_password() {
	std::string saved;
	config->value("config/friend/password", saved, "");
	if (!saved.empty()) {
		config->remove("config/friend/password", true);
	}
}

bool Friend_mode_has_password() {
	return !Friend_mode_password().empty();
}

static bool friend_joining_closed = false;    // Host closed the way in.
static bool friend_stopping_host  = false;    // Host: guests are being told; then off.

void Friend_mode_set_hosting(bool on) {
	arg_friend_host = on;
	if (on) {
		arg_friend_join.clear();
	}
	friend_joining_closed = false;
}

// Host: set the password; takes effect for the next guest.
void Friend_mode_set_password(const std::string& password) {
	friend_host_password = password;
	friend_session.set_password(password);
}

std::string Friend_mode_current_password() {
	return Friend_mode_password();
}

static std::string friend_lobby_code_shown;       // Host: the code last announced.
static std::string friend_lobby_problem_shown;    // Host: the lobby problem last announced.

static bool Friend_mode_start_hosting() {
	friend_player_name = gwin->get_main_actor()->get_name();
	if (friend_player_name.empty()) {
		friend_player_name = Qotc_msg(qm::host_name);
	}
	friend_session.set_local_player_name(friend_player_name);
	friend_session.set_password(Friend_mode_password());
	friend_lobby_code_shown.clear();
	friend_lobby_problem_shown.clear();
	friend_joining_closed = false;
	friend_stopping_host  = false;
	const bool by_lobby   = Friend_mode_coop_by_lobby();
	const bool started    = by_lobby ? friend_session.start_host(0, Game::Get_unique_gamecode(), Friend_mode_lobby_url())
									 : friend_session.start_host(arg_friend_port, Game::Get_unique_gamecode());
	if (!started) {
		arg_friend_host = false;
		const std::string problem = friend_session.lobby_problem();
		Friend_mode_notice(!by_lobby        ? Qotc_msg(qm::cant_open_port, std::to_string(arg_friend_port))
						   : problem.empty() ? std::string(Qotc_msg(qm::cant_open))
											 : Qotc_msg(qm::cant_open_why, problem));
		return false;
	}
	if (!by_lobby) {
		Friend_ask_public_ip(Friend_mode_lobby_url());
		Friend_mode_notice(Qotc_msg(qm::open_on_port, std::to_string(arg_friend_port)));
	}
	return true;
}

// Host: stop hosting altogether.  Guests are told and leave (their
// companions go back to the party); the session ends once they have
// (Friend_mode_finish_stopping, from the main loop).
static void Friend_mode_stop_hosting() {
	if (friend_session.mode() != Friend_mode_session::Mode::host || friend_stopping_host) {
		return;
	}
	friend_stopping_host = true;
	friend_session.end_hosting();
	Friend_mode_notice(Qotc_msg(qm::coop_is_off));
}

static void Friend_mode_finish_stopping() {
	if (!friend_stopping_host || friend_session.has_peers()) {
		return;
	}
	friend_session.stop();
	friend_stopping_host = false;
	arg_friend_host      = false;
	friend_rejoin_holds.clear();
	friend_lobby_code_shown.clear();
	friend_lobby_problem_shown.clear();
}

std::string Friend_mode_lobby_code() {
	return friend_session.mode() == Friend_mode_session::Mode::host ? friend_session.lobby_code() : std::string();
}

// Host: one short line when the code arrives, or when there is none.
static void Friend_mode_watch_lobby() {
	if (friend_stopping_host) {
		return;
	}
	const std::string code = friend_session.lobby_code();
	if (!code.empty() && code != friend_lobby_code_shown) {
		friend_lobby_code_shown = code;
		friend_lobby_problem_shown.clear();
		Friend_mode_notice(Qotc_msg(qm::open_to_code, code));
		return;
	}
	const std::string problem = friend_session.lobby_problem();
	if (code.empty() && !problem.empty() && problem != friend_lobby_problem_shown) {
		friend_lobby_problem_shown = problem;
		friend_lobby_code_shown.clear();
		Friend_mode_notice(Qotc_msg(qm::no_coop_code, problem));
	}
}

// What guests need, one line each, for the game menu's Co-Op page: the
// code, or the internet and home-network addresses and the port.
std::vector<std::string> Friend_mode_coop_detail_rows() {
	const bool hosting_now = friend_session.mode() == Friend_mode_session::Mode::host && !friend_stopping_host;
	if (!hosting_now) {
		return {};
	}
	if (friend_joining_closed) {
		return {Qotc_msg(qm::closed_to_new)};
	}
	if (Friend_mode_coop_by_lobby()) {
		const std::string code = friend_session.lobby_code();
		if (!code.empty()) {
			return {Qotc_msg(qm::code_is, code)};
		}
		const std::string problem = friend_session.lobby_problem();
		return {problem.empty() ? std::string(Qotc_msg(qm::code_getting)) : Qotc_msg(qm::no_code, problem)};
	}
	// The internet (IPv4) address: what port forwarding uses.
	const std::string ipv4      = Friend_public_ip();
	const auto        addresses = Friend_local_addresses();
	std::vector<std::string> rows;
	rows.push_back(Qotc_msg(qm::ip_is, !ipv4.empty()               ? ipv4
										: Friend_public_ip_done() ? std::string(Qotc_msg(qm::ip_unknown))
																  : std::string(Qotc_msg(qm::ip_finding))));
	if (!addresses.empty()) {
		rows.push_back(Qotc_msg(qm::home_network, addresses.front()));
	}
	rows.push_back(Qotc_msg(qm::port_is, std::to_string(arg_friend_port)));
	return rows;
}

// Copy the code or the internet address, for pasting into a message.
void Friend_mode_copy_coop_details() {
	std::string text;
	if (Friend_mode_coop_by_lobby()) {
		text = Friend_mode_lobby_code();
	} else {
		text = Friend_public_ip();
		if (text.empty()) {
			const auto addresses = Friend_local_addresses();
			text                 = addresses.empty() ? std::string() : addresses.front();
		}
	}
	if (!text.empty()) {
		SDL_SetClipboardText(text.c_str());
		Friend_mode_notice(Qotc_msg(qm::copied, text));
	}
}

// Lobby code or IP.  While hosting, the old way in closes and the new one
// opens; players already in stay.
void Friend_mode_set_coop_by_lobby(bool by_lobby) {
	config->set("config/friend/join_by", by_lobby ? "lobby" : "ip", true);
	if (friend_session.mode() != Friend_mode_session::Mode::host || friend_stopping_host) {
		return;
	}
	friend_lobby_code_shown.clear();
	friend_lobby_problem_shown.clear();
	if (friend_joining_closed) {
		return;
	}
	if (by_lobby) {
		friend_session.close_tcp();
		friend_session.open_lobby(Friend_mode_lobby_url());
	} else {
		friend_session.close_lobby();
		Friend_ask_public_ip(Friend_mode_lobby_url());
		if (friend_session.open_tcp(arg_friend_port)) {
			Friend_mode_notice(Qotc_msg(qm::open_on_port, std::to_string(arg_friend_port)));
		}
	}
}

bool Friend_mode_coop_joining_open() {
	return !friend_joining_closed;
}

// Close the way in (players already in stay), or open it again (a new
// lobby code).
void Friend_mode_set_coop_joining_open(bool open) {
	friend_joining_closed = !open;
	if (friend_session.mode() != Friend_mode_session::Mode::host || friend_stopping_host) {
		return;
	}
	friend_lobby_code_shown.clear();
	friend_lobby_problem_shown.clear();
	if (!open) {
		friend_session.close_lobby();
		friend_session.close_tcp();
		Friend_mode_notice(Qotc_msg(qm::closed_to_new));
	} else if (Friend_mode_coop_by_lobby()) {
		friend_session.open_lobby(Friend_mode_lobby_url());
	} else if (friend_session.open_tcp(arg_friend_port)) {
		Friend_mode_notice(Qotc_msg(qm::open_on_port, std::to_string(arg_friend_port)));
	}
}

// The game menu's Hosting toggle.
bool Friend_mode_coop_hosting_now() {
	return friend_session.mode() == Friend_mode_session::Mode::host && !friend_stopping_host;
}

void Friend_mode_set_coop_hosting(bool on) {
	if (on) {
		Friend_mode_open_to_coop();
	} else {
		Friend_mode_stop_hosting();
	}
}

bool Friend_mode_open_to_coop() {
	if (friend_session.mode() != Friend_mode_session::Mode::off) {
		return false;    // Already hosting (or stopping), or a guest.
	}
	arg_friend_host = true;
	return Friend_mode_start_hosting();
}

static bool friend_world_reloaded = false;    // Host loaded a save.
static bool friend_picker_requested = false;    // Guest pressed Tab; roster on its way.
static bool friend_cycle_requested = false;    // Guest: Shift+Tab waits for the host's list.
static int  friend_cycle_wanted    = -1;       // Guest: the companion asked for (Shift+click), or -1 for the next.

// Guest: ask the host for what is free now, then take 'wanted' (an NPC
// number, -1 for the next after ours); the main loop takes the answer.
static void Friend_mode_guest_request_companion(int wanted) {
	if (gwin->is_network_dialogue_paused() || gwin->is_network_host_paused()) {
		Mouse::mouse()->flash_shape(Mouse::redx);
	} else if (!friend_cycle_requested && !friend_picker_requested) {
		friend_cycle_requested = true;
		friend_cycle_wanted    = wanted;
		friend_session.take_roster_update();    // Wait for the fresh list.
		friend_session.send_blob(Friend_mode_session::Blob_kind::roster_request, {1});
	}
}
static bool friend_spectate_requested = false;    // Guest chose Spectate itself.
// Guest spectating: the player companion the view follows (X cycles), or
// -1 for the Avatar.
static int        friend_watched_npc = -1;
static Tile_coord friend_watched_at(-1, -1, -1);

// Guest: X while spectating watches the next player (the Avatar first).
static void Friend_mode_watch_next() {
	std::vector<int> actors = {-1};
	for (const auto& [player, entry] : friend_players) {
		if (entry.actor > 0 && gwin->get_npc(entry.actor)) {
			actors.push_back(entry.actor);
		}
	}
	auto      current = std::find(actors.begin(), actors.end(), friend_watched_npc);
	const int next    = current == actors.end() || current + 1 == actors.end() ? actors.front() : *(current + 1);
	friend_watched_npc = next;
	friend_watched_at  = Tile_coord(-1, -1, -1);
	Actor* actor       = next >= 0 ? gwin->get_npc(next) : gwin->get_main_actor();
	gwin->set_camera_actor(actor);
	gwin->center_view(actor->get_tile());
	const std::string who = next >= 0 ? Friend_player_with_actor(actor) : friend_session.remote_player_name_value();
	const std::string watched = next >= 0 ? actor->get_name() : std::string(Qotc_msg(qm::the_avatar));
	Friend_mode_notice(who.empty() ? Qotc_msg(qm::watching, watched) : Qotc_msg(qm::watching_player, {watched, who}));
}


void Friend_mode_note_world_loaded() {
	Friend_class_world_loaded();
	if (friend_session.mode() == Friend_mode_session::Mode::host) {
		friend_world_reloaded = true;
	}
}

// Temporary save used to hand the host's live world to a joining guest.
static constexpr const char* friend_world_file = "<SAVEGAME>/friend_join.sav";

// Guest: the host's world lives in a folder of its own beside ours
// (<GAMEDAT>.coop), so our own game in progress is never touched.  It is
// thrown away the next time Exult starts (a guest's session ends with
// Exult closing or going back to the main menu, or a crash), when <GAMEDAT>
// is ours again.
static std::filesystem::path Friend_coop_world_dir() {
	return std::filesystem::path(get_system_path("<GAMEDAT>") + ".coop");
}

static bool Friend_mode_use_coop_world() {
	namespace fs = std::filesystem;
	const fs::path  dir = Friend_coop_world_dir();
	std::error_code error;
	fs::remove_all(dir, error);
	error.clear();
	fs::create_directories(dir, error);
	if (error) {
		cerr << "Friend Mode: could not make a folder for the host's world (" << error.message() << ")" << endl;
		return false;
	}
	add_system_path("<GAMEDAT>", dir.string());
	cout << "Friend Mode: the host's world goes in " << dir.string() << endl;
	return true;
}

// At start: throw away the host's world after a session as a guest.
static void Friend_mode_discard_coop_world() {
	std::error_code error;
	if (std::filesystem::remove_all(Friend_coop_world_dir(), error) > 0) {
		cout << "Friend Mode: threw away the host's world from the last Co-Op session" << endl;
	}
}

// Guest: the host loaded a save mid-game; load the same world.
static bool Friend_mode_load_world(const std::vector<unsigned char>& data) {
	{
		auto out = U7open_out(friend_world_file);
		if (!out) {
			cerr << "Friend Mode: could not store the host's world" << endl;
			return false;
		}
		out->write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
	}
	gwin->restore_gamedat(friend_world_file);
	U7remove(friend_world_file);
	gwin->read();
	friend_guest_creatures.clear();
	friend_guest_have_creatures = false;
	friend_guest_weather        = 0;
	cout << "Friend Mode: loaded the host's new world (" << data.size() << " bytes)" << endl;
	return true;
}

static bool Friend_mode_read_file(const char* fname, std::vector<unsigned char>& data) {
	auto in = U7open_in(fname);
	if (!in) {
		return false;
	}
	data.assign(std::istreambuf_iterator<char>(*in), std::istreambuf_iterator<char>());
	return in->good() || in->eof();
}

// Host: write the live game to a temporary save and send it to a guest
// (or every guest, after the host loads a save).
static void Friend_mode_send_world(int to = Friend_mode_session::everyone) {
	if (friend_world_sent) {
		// Guests already playing get what changed up to now: the baseline
		// below starts from here.
		Friend_mode_item_pass(true);
		Friend_mode_inventory_pass(true);
	}
	gwin->write(true);
	gwin->save_gamedat(friend_world_file, "Friend Mode join");
	std::vector<unsigned char> data;
	if (Friend_mode_read_file(friend_world_file, data)) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::world_save, data, to);
		cout << "Friend Mode: sent world (" << data.size() << " bytes)" << endl;
		friend_world_sent = true;
		// Both sides now match: record every nearby chunk as the baseline.
		friend_chunk_hashes.clear();
		friend_inventory_hashes.clear();
		Friend_mode_item_pass(false);
		Friend_mode_inventory_pass(false);
		Friend_mode_status_pass(true);
		Friend_mode_clock_pass(true);
		Friend_mode_creature_pass(true);
		Friend_mode_journal_pass(true);
		Friend_mode_send_journal_writers();
		Friend_mode_journal_open_pass(true);
		Friend_mode_send_music();    // Join mid-tune.
		Friend_mode_story_flags_pass(true);
		Friend_mode_keyring_pass(true);
		Friend_mode_npc_roster_pass(true);
		Friend_mode_scene_pass(true);    // Joining mid-scene: watch it.
		friend_health_sent.clear();
		friend_player_list_sent.clear();    // The newcomer needs it too.
	} else {
		cerr << "Friend Mode: could not read " << friend_world_file << endl;
	}
	U7remove(friend_world_file);
}

// The Co-Op screens reached from the title menu (joining, the password,
// the world download) draw through a full-screen scene layer, as the title
// menu itself does, rather than onto the game window: before a game is
// loaded the game window isn't reliably shown, and in a browser these
// screens came up black (only the mouse pointer drawn).  Held for as long
// as the screen is up; 320x240 fits their rows.
struct Friend_title_scene {
	int            topx    = 0;
	int            topy    = 0;
	int            centerx = 0;
	int            centery = 0;
	Image_buffer8* ibuf    = nullptr;
	Scene_view     view{topx, topy, centerx, centery, ibuf, true, 320, 240};
};

static void Friend_mode_show_status(const std::string& line1, const std::string& line2) {
	auto font = fontManager.get_font("MENU_FONT");
	if (!font) {
		return;
	}
	gwin->clear_screen(true);
	Image_buffer8* buffer  = gwin->get_win()->get_ib8();
	const int      centerx = gwin->get_width() / 2;
	const int      top     = std::max(20, gwin->get_height() / 3);
	font->center_text(buffer, centerx, top, line1.c_str());
	if (!line2.empty()) {
		font->center_text(buffer, centerx, top + 18, line2.c_str());
	}
	font->center_text(buffer, centerx, top + 50, Qotc_msg(qm::esc_cancels));
	gwin->show(true);
}

static bool friend_host_paused_sent = false;    // Host: guests told we paused.

// Host: the last menu closed.  Told at once, not at the next pass of the main
// loop: a cursor that follows (a lock pick used from the item menu) would
// keep the guests stopped until it was aimed (2026-12-18).
static void Friend_mode_host_resumes() {
	if (friend_host_paused_sent && friend_session.mode() == Friend_mode_session::Mode::host) {
		if (friend_session.connected()) {
			friend_session.send_host_paused(false);
		}
		friend_host_paused_sent = false;
	}
}

// Host autosave while guests play: every 5 minutes, into three slots of
// its own at the far end of the numbering (997-999, shown in the load
// menu as "Co-Op Autosave"), each time over the oldest.  A player's own
// saves take the first free numbers, so they are never touched.
static constexpr uint32 friend_autosave_ms    = 5 * 60 * 1000;
static constexpr int    friend_autosave_first = 997;
static constexpr int    friend_autosave_slots = 3;
static uint32           friend_next_autosave  = 0;

static void Friend_mode_autosave() {
	int                             slot = friend_autosave_first;
	std::filesystem::file_time_type oldest;
	for (int i = 0; i < friend_autosave_slots; ++i) {
		char fname[50];
		snprintf(fname, sizeof(fname), SAVENAME, friend_autosave_first + i,
				 GAME_BG ? "bg" : (GAME_SI ? "si" : "dev"));
		if (!U7exists(fname)) {
			slot = friend_autosave_first + i;    // An unused one first.
			break;
		}
		std::error_code                       error;
		const std::filesystem::file_time_type time
				= std::filesystem::last_write_time(get_system_path(fname), error);
		if (!error && (i == 0 || time < oldest)) {
			oldest = time;
			slot   = friend_autosave_first + i;
		}
	}
	try {
		gwin->write(true);
		gwin->save_gamedat(slot, Qotc_msg(qm::autosave_name));
		cout << "Friend Mode: autosaved to slot " << slot << endl;
		if (friend_chat_log_hidden) {
			Friend_mode_top_line(Qotc_msg(qm::autosaved));
		} else {
			Friend_mode_log(Qotc_msg(qm::autosaved));
		}
	} catch (exult_exception& /*e*/) {
		Friend_mode_notice(Qotc_msg(qm::autosave_failed));
	}
}

void Friend_mode_background_poll() {
	if (friend_session.mode() == Friend_mode_session::Mode::off) {
		return;
	}
	friend_session.poll();
	// The host's world is paused while a menu or dialog is up: tell guests.
	if (friend_session.mode() == Friend_mode_session::Mode::host && friend_session.connected()
		&& !friend_host_paused_sent) {
		friend_session.send_host_paused(true);
		friend_host_paused_sent = true;
	}
	// A guest joining while the host is in a menu still gets the world:
	// saving from a menu is what Exult's own Save does.  Not while a script
	// is running, though; that request waits for the main loop.
	int requester = 0;
	if (friend_session.mode() == Friend_mode_session::Mode::host && !gwin->get_usecode()->in_usecode()
		&& friend_session.take_world_request(&requester)) {
		Friend_mode_send_world(requester);
	}
}

bool Friend_mode_download_world() {
	const Friend_title_scene scene;
	friend_session.set_local_player_name(friend_player_name.empty() ? std::string(Qotc_msg(qm::player_name)) : friend_player_name);
	friend_session.set_password(friend_join_password);
	const bool by_code = Friend_is_lobby_code(arg_friend_join);
	if (!friend_session.start_guest(
				arg_friend_join, arg_friend_port, Game::Get_unique_gamecode(), Friend_mode_lobby_url())) {
		Friend_mode_show_status(Qotc_msg(qm::cant_connect),
				friend_session.connection_problem().empty() ? arg_friend_join : friend_session.connection_problem());
		SDL_Delay(2500);
		return false;
	}
	bool         requested = false;
	const uint32 deadline  = SDL_GetTicks() + 120000;
	for (;;) {
		friend_session.poll();
		if (friend_session.connected() && !requested) {
			friend_session.request_world();
			requested = true;
		}
		Friend_mode_session::Blob_kind kind;
		std::vector<unsigned char>     data;
		if (friend_session.take_blob(kind, data) && kind == Friend_mode_session::Blob_kind::world_save) {
			auto out = U7open_out(friend_world_file);
			if (!out) {
				Friend_mode_show_status(Qotc_msg(qm::cant_store), "");
				SDL_Delay(2500);
				friend_session.stop();
				return false;
			}
			out->write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
			out.reset();
			cout << "Friend Mode: received world (" << data.size() << " bytes)" << endl;
			if (!Friend_mode_use_coop_world()) {
				U7remove(friend_world_file);
				Friend_mode_show_status(Qotc_msg(qm::cant_make_room), Qotc_msg(qm::check_disk));
				SDL_Delay(3000);
				friend_session.stop();
				return false;
			}
			cheat.disable_for_friend_guest();    // The host's world: no cheats.
			gwin->restore_gamedat(friend_world_file);
			U7remove(friend_world_file);
			return true;
		}
		if (!friend_session.peer_open() && !friend_session.connection_problem().empty()) {
			// Through the lobby: what went wrong ("No game with that code").
			Friend_mode_show_status(Qotc_msg(qm::cant_connect), friend_session.connection_problem());
			SDL_Delay(3000);
			friend_session.stop();
			return false;
		}
		if (!friend_session.peer_open() && friend_session.rejected_password()) {
			Friend_mode_show_status(Qotc_msg(friend_join_password.empty() ? qm::needs_password : qm::wrong_password),
					Qotc_msg(qm::ask_the_host));
			SDL_Delay(3000);
			friend_session.stop();
			return false;
		}
		if (!friend_session.peer_open() && friend_session.was_kicked()) {
			Friend_mode_show_status(Qotc_msg(qm::host_removed_you), "");
			SDL_Delay(3000);
			friend_session.stop();
			return false;
		}
		if (!friend_session.peer_open() || SDL_GetTicks() > deadline) {
			Friend_mode_show_status(
					Qotc_msg(friend_session.rejected_full() ? qm::game_full
							 : friend_session.peer_open()   ? qm::host_no_answer
															: qm::host_refused),
					Qotc_msg(friend_session.rejected_full() ? qm::all_taken : qm::same_build));
			SDL_Delay(3000);
			friend_session.stop();
			return false;
		}
		const uint32 remaining = friend_session.blob_bytes_remaining();
		if (remaining > 0) {
			Friend_mode_show_status(Qotc_msg(qm::downloading), Qotc_msg(qm::kb_to_go, std::to_string(remaining / 1024)));
		} else {
			Friend_mode_show_status(Qotc_msg(friend_session.connected() ? qm::waiting_world
											 : by_code                    ? qm::connecting_lobby
																		  : qm::connecting_host),
					friend_session.connected() ? std::string(Qotc_msg(qm::host_in_menu)) : arg_friend_join);
		}
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			Controller_screen_event(event, true);    // Controller support: the pad as keys.
			if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) {
				friend_session.stop();
				return false;
			}
			if (event.type == SDL_EVENT_QUIT) {
				friend_session.stop();
				throw quit_exception();
			}
		}
		Delay();
	}
}

// The chat line is always at the very bottom of the view (decided
// 2026-10-20), over the HUD if need be; the status bar and the chat log
// stack above both it and the HUD row (the party's faces and the skill bar,
// when they are along the bottom).
static int Friend_mode_chat_line_top() {
	auto      font = fontManager.get_font("MENU_FONT");
	const int h    = (font ? font->get_text_height() : 8) + 8;
	return gwin->get_height() - h - 8;
}

// The chat line, bottom of the view: its own layer at the world's scale,
// above a conversation (whose layer would cover it in the game view).
static void Friend_mode_paint_chat_input() {
	static int         layer = -1;
	static std::string painted;
	static int         painted_w = 0;
	Image_window*      iwin      = gwin->get_win();
	auto               font      = fontManager.get_font("MENU_FONT");
	if (!friend_chat_active || !font) {
		if (layer >= 0 && iwin->layer_is_visible(layer)) {
			gwin->layer_set_visible(layer, false);
			gwin->set_painted();
		}
		return;
	}
	const int   x     = 8;
	const int   h     = font->get_text_height() + 8;
	const int   y     = Friend_mode_chat_line_top();
	const int   w     = std::max(120, gwin->get_width() - 16);
	// "Say: text_", the start of a long line cut off to fit.
	std::string typed = friend_chat_text;
	std::string shown = Qotc_msg(qm::chat_line, typed + "_");
	while (!typed.empty() && font->get_text_width(shown.c_str()) > w - 10) {
		typed.erase(0, 1);
		shown = Qotc_msg(qm::chat_line, typed + "_");
	}
	if (layer < 0 || shown != painted || w != painted_w) {
		if (layer >= 0) {
			gwin->destroy_layer(layer);
		}
		constexpr int text_layer_z = (1 << 18) + (1 << 16);    // As effects.cc's text.
		layer                      = gwin->create_layer("Chat line", w, h, 255, 0, text_layer_z);
		if (layer < 0) {
			return;
		}
		Image_buffer8* lbuf = gwin->get_layer_ibuf(layer);
		if (!lbuf) {
			return;
		}
		lbuf->clear_clip();
		lbuf->fill8(255);
		// Fonts paint into the current render target, not the buffer given.
		Image_buffer8* prev = gwin->push_render_target(lbuf);
		lbuf->draw_box(0, 0, w, h, 1, 0, 15);
		font->draw_text(lbuf, 5, 4, shown.c_str());
		gwin->pop_render_target(prev);
		gwin->layer_set_dirty(layer);
		painted   = shown;
		painted_w = w;
	}
	int sx0;
	int sy0;
	int sx1;
	int sy1;
	iwin->game_to_screen(x, y, false, sx0, sy0);
	iwin->game_to_screen(x + w, y + h, false, sx1, sy1);
	gwin->layer_set_dest(layer, sx0, sy0, sx1 - sx0, sy1 - sy0);
	gwin->layer_set_visible(layer, true);
	gwin->set_painted();
}

// Guest: while the host is in conversation or has paused the game, explain
// it in a bar at the bottom of the screen, clear of the conversation (and
// above the chat line when that is open).  It stays until the wait ends.
static int friend_status_bar_top = -1;    // Its top this frame, or -1: the chat log sits above it.

static void Friend_mode_paint_dialogue_wait() {
	friend_status_bar_top = -1;
	// Not under a menu that keeps the world going (2026-11-25): its own
	// repaints leave the bar out, so drawn in the world's passes between
	// them it flickered ("Following the Avatar" under a window's menu while
	// the Avatar walked).
	if (Friend_mode_in_live_pass()) {
		return;
	}
	if (friend_session.mode() == Friend_mode_session::Mode::off) {
		return;
	}
	const bool guest = friend_session.mode() == Friend_mode_session::Mode::guest;
	// The bar's message: its whole line, then the same in two halves.
	unsigned bar = 0;
	if (!guest) {
		if (!friend_peer_journal_open || !friend_session.connected()) {
			return;
		}
		bar = qm::bar_journal;
	} else if (gwin->is_network_dialogue_paused()) {
		bar = qm::bar_conversation;
	} else if (gwin->is_network_host_paused()) {
		bar = qm::bar_paused;
	} else if (friend_host_scene && friend_session.connected()) {
		bar = qm::bar_scene;
	} else if (friend_following && friend_session.connected()) {
		bar = qm::bar_following;
	} else if (gwin->is_network_spectating() && friend_session.connected()) {
		bar = qm::bar_spectating;
	} else if (friend_peer_journal_open && friend_session.connected()) {
		bar = qm::bar_journal;
	} else {
		return;
	}
	std::vector<std::string> lines{Qotc_msg(bar), Qotc_msg(bar + 1), Qotc_msg(bar + 2)};
	if (lines[2].empty()) {
		lines.pop_back();    // A translation's short line needs no second half.
	}
	auto font = fontManager.get_font("MENU_FONT");
	if (!font) {
		return;
	}
	// One line if it fits, else the two-line form.
	const int max_w = gwin->get_width() - 16;
	if (font->get_text_width(lines[0].c_str()) + 16 > max_w) {
		lines.erase(lines.begin());
	} else {
		lines.resize(1);
	}
	int text_w = 0;
	for (const std::string& line : lines) {
		text_w = std::max(text_w, font->get_text_width(line.c_str()));
	}
	const int line_h = font->get_text_height() + 2;
	const int w      = std::min(max_w, text_w + 16);
	const int h      = static_cast<int>(lines.size()) * line_h + 6;
	const int x      = (gwin->get_width() - w) / 2;
	// Above the party's faces and the skill bar, when they are along the
	// bottom, and above the chat line.
	int y = std::min(gwin->get_height() - h - 8, Friend_hud_bottom_y() - h - 4);
	if (friend_chat_active) {    // And above the chat line.
		y = std::min(y, Friend_mode_chat_line_top() - h - 4);
	}
	Image_buffer8* buffer = gwin->get_win()->get_ib8();
	buffer->draw_box(x, y, w, h, 1, 0, 15);
	friend_status_bar_top = y;
	for (std::size_t i = 0; i < lines.size(); ++i) {
		const int line_x = x + (w - font->get_text_width(lines[i].c_str())) / 2;
		font->draw_text(buffer, line_x, y + 4 + static_cast<int>(i) * line_h, lines[i].c_str());
	}
	gwin->set_painted();
}

// Lines pinned to the screen rather than the world (the chat log, the
// notices): their own layer, scaled like overhead chat (the text-effect UI
// size), with the same white letters and dark shadow; whispers are purple.
struct Friend_pinned_text {
	const char* name;
	int         layer   = -1;
	int         dest[4] = {0, 0, 0, 0};
	int         size[2] = {0, 0};    // The layer's, as painted.
};

// Paint 'lines' (when 'changed') into 'pinned' and place it: its bottom
// left corner at game point (x, y), or with 'centre_top' its top centre.
static void Friend_mode_paint_pinned(Friend_pinned_text& pinned, const std::deque<Friend_log_line>& lines,
		bool& changed, bool shown, int x, int y, bool centre_top) {
	Image_window* iwin = gwin->get_win();
	if (!shown || lines.empty()) {
		if (pinned.layer >= 0 && iwin->layer_is_visible(pinned.layer)) {
			gwin->layer_set_visible(pinned.layer, false);
			gwin->set_painted();
		}
		return;
	}
	Shape_manager* sman   = Shape_manager::get_instance();
	const int      line_h = sman->get_text_height(0) + 1;
	// Room past the text: this font's letters and outline reach beyond
	// their advance (2026-12-07: a line's last letter was cut off).
	// Centred lines get half on each side.
	constexpr int  pad    = 16;
	int            w      = 8;
	for (const Friend_log_line& line : lines) {
		w = std::max(w, sman->get_text_width(0, line.text.c_str()) + pad);
	}
	const int h = static_cast<int>(lines.size()) * line_h;
	// Painted again for new lines, and for any change of size (a line gone
	// by time or replaced): placed at the old size, it was squeezed.
	if (changed || pinned.layer < 0 || w != pinned.size[0] || h != pinned.size[1]) {
		pinned.size[0] = w;
		pinned.size[1] = h;
		if (pinned.layer >= 0) {
			gwin->destroy_layer(pinned.layer);
		}
		constexpr int text_layer_z = (1 << 18) + (1 << 16);    // As effects.cc's text.
		pinned.layer               = gwin->create_layer(pinned.name, w, h, 255, 0, text_layer_z);
		if (pinned.layer < 0) {
			return;
		}
		gwin->layer_set_ui_kind(pinned.layer, Image_window::UiLayerTextEffects);
		Image_buffer8* lbuf = gwin->get_layer_ibuf(pinned.layer);
		if (!lbuf) {
			return;
		}
		lbuf->clear_clip();
		lbuf->fill8(255);    // Fully transparent.
		// Recolor the font's yellow body, keeping its shadow and outline.
		const Palette*      pal    = gwin->get_pal();
		const unsigned char white  = sman->get_special_pixel(PROTECT_PIXEL);
		const unsigned char purple = static_cast<unsigned char>(pal->find_color(52, 30, 63));
		unsigned char       plain[256];
		unsigned char       whisper[256];
		for (int i = 0; i < 256; ++i) {
			const bool body = pal->get_red(i) > 35 && pal->get_green(i) > 35 && pal->get_blue(i) < 30;
			plain[i]        = body ? white : static_cast<unsigned char>(i);
			whisper[i]      = body ? purple : static_cast<unsigned char>(i);
		}
		// Fonts paint into the current render target, not the buffer given.
		Image_buffer8* prev = gwin->push_render_target(lbuf);
		int            ly   = 0;
		for (const Friend_log_line& line : lines) {
			const int lx = centre_top ? (w - sman->get_text_width(0, line.text.c_str())) / 2 : 1;
			sman->get_font(0)->paint_text(lbuf, line.text.c_str(), static_cast<int>(line.text.size()), lx, ly,
					line.whisper ? whisper : plain);
			ly += line_h;
		}
		gwin->pop_render_target(prev);
		gwin->layer_set_dirty(pinned.layer);
		changed        = false;
		pinned.dest[2] = -1;    // Place it again.
	}
	const float f = iwin->get_ui_scale_factor(Image_window::UiLayerTextEffects);
	int         sx;
	int         sy;
	iwin->game_to_screen(x, y, false, sx, sy);
	const int dw      = static_cast<int>(w * f);
	const int dh      = static_cast<int>(h * f);
	const int dest[4] = {centre_top ? sx - dw / 2 : sx, centre_top ? sy : sy - dh, dw, dh};
	if (!std::equal(dest, dest + 4, pinned.dest) || !iwin->layer_is_visible(pinned.layer)) {
		std::copy(dest, dest + 4, pinned.dest);
		gwin->layer_set_dest(pinned.layer, dest[0], dest[1], dest[2], dest[3]);
		gwin->layer_set_visible(pinned.layer, true);
		gwin->set_painted();
	}
}

// Controller support: a face button's glyph in the hint line (the '\x01'
// codes of Friend_pad_glyph), 11 pixels square: a dark button with its
// symbol in the pad's colours, outlined in black like the words.
constexpr int friend_glyph_size = 11;

static void Friend_paint_glyph(Image_buffer8* buf, int x, int y, char code) {
	// The button's symbol, 5 by 5, in the middle of a 9 by 9 disc.
	static const std::pair<char, std::array<const char*, 5>> symbols[] = {
			{'c', {"#...#", ".#.#.", "..#..", ".#.#.", "#...#"}},
			{'o', {".###.", "#...#", "#...#", "#...#", ".###."}},
			{'s', {"#####", "#...#", "#...#", "#...#", "#####"}},
			{'t', {"..#..", ".#.#.", ".#.#.", "#...#", "#####"}},
			{'A', {".###.", "#...#", "#####", "#...#", "#...#"}},
			{'B', {"####.", "#...#", "####.", "#...#", "####."}},
			{'X', {"#...#", ".#.#.", "..#..", ".#.#.", "#...#"}},
			{'Y', {"#...#", ".#.#.", "..#..", "..#..", "..#.."}},
	};
	static const char* const disc[9]
			= {"..#####..", ".#######.", "#########", "#########", "#########",
			   "#########", "#########", ".#######.", "..#####.."};
	struct Rgb {
		int r, g, b;    // 0-63, the palette's range.
	};
	auto colour = [](char c) -> Rgb {
		switch (c) {
		case 'c':
		case 'X':
			return {30, 44, 63};    // Blue.
		case 'o':
		case 'B':
			return {63, 22, 22};    // Red.
		case 's':
			return {63, 36, 56};    // Pink.
		case 't':
			return {22, 58, 42};    // Green (PlayStation).
		case 'A':
			return {26, 56, 22};    // Green (Xbox).
		default:
			return {63, 54, 14};    // Yellow (Y).
		}
	};
	const std::array<const char*, 5>* symbol = nullptr;
	for (const auto& [c, rows] : symbols) {
		if (c == code) {
			symbol = &rows;
		}
	}
	if (!symbol) {
		return;
	}
	Palette*            pal  = gwin->get_pal();
	const Rgb           rgb  = colour(code);
	const unsigned char ink  = static_cast<unsigned char>(pal->find_color(rgb.r, rgb.g, rgb.b));
	const unsigned char body = static_cast<unsigned char>(pal->find_color(12, 12, 14));
	auto in_disc = [](int dx, int dy) {
		return dx >= 0 && dy >= 0 && dx < 9 && dy < 9 && disc[dy][dx] == '#';
	};
	for (int gy = 0; gy < friend_glyph_size; ++gy) {
		for (int gx = 0; gx < friend_glyph_size; ++gx) {
			const int dx = gx - 1;
			const int dy = gy - 1;
			if (in_disc(dx, dy)) {
				const int  sx = dx - 2;
				const int  sy = dy - 2;
				const bool on = sx >= 0 && sy >= 0 && sx < 5 && sy < 5 && (*symbol)[sy][sx] == '#';
				buf->put_pixel8(on ? ink : body, x + gx, y + gy);
			} else if (in_disc(dx - 1, dy) || in_disc(dx + 1, dy) || in_disc(dx, dy - 1) || in_disc(dx, dy + 1)) {
				buf->put_pixel8(0, x + gx, y + gy);    // The outline.
			}
		}
	}
}

// A hint word's width with its glyphs.
static int Friend_hint_word_width(const std::shared_ptr<Font>& font, const std::string& word) {
	int    width = 0;
	size_t at    = 0;
	while (at < word.size()) {
		if (word[at] == '\x01' && at + 1 < word.size()) {
			width += friend_glyph_size;
			at += 2;
			continue;
		}
		const size_t next = std::min(word.find('\x01', at), word.size());
		width += font->get_text_width(word.substr(at, next - at).c_str());
		at = next;
	}
	return width;
}

// The Target System's hint ("Open (Space)  Pick up (Shift+Space)"): its
// top centre at screen point (sx, sy), under the notices, in the menu font (the chat
// line's; the overhead font has no '+') and a little smaller than the
// notices.  It fades with them.
static void Friend_mode_paint_hint(int sx, int sy) {
	static Friend_pinned_text pinned{"Target hint"};
	static int                w = 0;
	static int                h = 0;
	Image_window*             iwin = gwin->get_win();
	auto                      font = fontManager.get_font("MENU_FONT");
	const bool                shown
			= font && !friend_hint_shown.empty() && !Friend_mode_hud_hidden()
			  && static_cast<uint32>(SDL_GetTicks()) - friend_hint_at < friend_notice_ms;
	if (!shown) {
		if (pinned.layer >= 0 && iwin->layer_is_visible(pinned.layer)) {
			gwin->layer_set_visible(pinned.layer, false);
			gwin->set_painted();
		}
		return;
	}
	if (friend_hint_changed || pinned.layer < 0) {
		if (pinned.layer >= 0) {
			gwin->destroy_layer(pinned.layer);
		}
		const int text_h  = font->get_text_height();
		const int glyphs  = friend_hint_shown.find('\x01') != std::string::npos;
		const int line_h  = glyphs ? std::max(text_h, friend_glyph_size) : text_h;
		const int text_y  = 2 + (line_h - text_h) / 2;
		const int glyph_y = 2 + (line_h - friend_glyph_size) / 2;
		const int space   = font->get_text_width(" ");
		w                 = 8;    // Room for the last letter's outline.
		for (size_t start = 0; start <= friend_hint_shown.size();) {
			const size_t end = std::min(friend_hint_shown.find(' ', start), friend_hint_shown.size());
			w += Friend_hint_word_width(font, friend_hint_shown.substr(start, end - start)) + space;
			start = end + 1;
		}
		h = line_h + 4;
		constexpr int text_layer_z = (1 << 18) + (1 << 16);
		pinned.layer               = gwin->create_layer(pinned.name, w, h, 255, 0, text_layer_z);
		if (pinned.layer < 0) {
			return;
		}
		gwin->layer_set_ui_kind(pinned.layer, Image_window::UiLayerTextEffects);
		Image_buffer8* lbuf = gwin->get_layer_ibuf(pinned.layer);
		if (!lbuf) {
			return;
		}
		lbuf->clear_clip();
		lbuf->fill8(255);    // Fully transparent.
		// Fonts paint into the current render target, not the buffer given.
		Image_buffer8* prev = gwin->push_render_target(lbuf);
		// Word by word: this font draws a space as a solid black box.  Each
		// word first in black one pixel all round (an outline, like the
		// notices' font has), then in its own colors on top.
		unsigned char black[256];
		std::fill(std::begin(black), std::end(black), static_cast<unsigned char>(0));
		for (int pass = 0; pass < 2; ++pass) {
			int    wx    = 2;
			size_t start = 0;
			while (start <= friend_hint_shown.size()) {
				size_t end = friend_hint_shown.find(' ', start);
				if (end == std::string::npos) {
					end = friend_hint_shown.size();
				}
				const std::string word = friend_hint_shown.substr(start, end - start);
				// Text runs and the pad's glyphs ('\x01' codes).
				for (size_t at = 0; at < word.size();) {
					if (word[at] == '\x01' && at + 1 < word.size()) {
						if (pass == 1) {
							Friend_paint_glyph(lbuf, wx, glyph_y, word[at + 1]);
						}
						wx += friend_glyph_size;
						at += 2;
						continue;
					}
					const size_t      next = std::min(word.find('\x01', at), word.size());
					const std::string run  = word.substr(at, next - at);
					if (pass == 0) {
						for (int dy = -1; dy <= 1; ++dy) {
							for (int dx = -1; dx <= 1; ++dx) {
								if (dx || dy) {
									font->draw_text(lbuf, wx + dx, text_y + dy, run.c_str(), black);
								}
							}
						}
					} else {
						font->draw_text(lbuf, wx, text_y, run.c_str());
					}
					wx += font->get_text_width(run.c_str());
					at = next;
				}
				wx += space;
				start = end + 1;
			}
		}
		gwin->pop_render_target(prev);
		gwin->layer_set_dirty(pinned.layer);
		friend_hint_changed = false;
		pinned.dest[2]      = -1;    // Place it again.
	}
	constexpr float smaller = 0.8f;
	const float     f       = iwin->get_ui_scale_factor(Image_window::UiLayerTextEffects) * smaller;
	const int       dw      = static_cast<int>(w * f);
	const int dh      = static_cast<int>(h * f);
	const int dest[4] = {sx - dw / 2, sy, dw, dh};
	if (!std::equal(dest, dest + 4, pinned.dest) || !iwin->layer_is_visible(pinned.layer)) {
		std::copy(dest, dest + 4, pinned.dest);
		gwin->layer_set_dest(pinned.layer, dest[0], dest[1], dest[2], dest[3]);
		gwin->layer_set_visible(pinned.layer, true);
		gwin->set_painted();
	}
}

// Drop lines older than 'ms'.
static void Friend_mode_expire_lines(std::deque<Friend_log_line>& lines, uint32 ms, bool& changed) {
	const uint32 now = static_cast<uint32>(SDL_GetTicks());
	while (!lines.empty() && now - lines.front().time > ms) {
		lines.pop_front();    // The line fades out.
		changed = true;
	}
}

// Each frame: the pick's notice and hint renewed while there is a pick (the
// hint redone as what Space would do changes), or gone at once when there
// isn't.
static void Friend_mode_keep_pick_lines() {
	if (!friend_hint_pinned) {
		return;
	}
	const uint32 now = static_cast<uint32>(SDL_GetTicks());
	if (!gwin->get_action_target() && !friend_object_target.lock()) {
		friend_hint_pinned = false;
		friend_notices.erase(std::remove_if(friend_notices.begin(), friend_notices.end(),
									 [](const Friend_log_line& line) {
										 return line.text == friend_context_line;
									 }),
							 friend_notices.end());
		friend_notices_changed = true;
		friend_hint_shown.clear();
		friend_hint_changed = true;
		return;
	}
	for (Friend_log_line& line : friend_notices) {
		if (line.text == friend_context_line) {
			line.time = now;
		}
	}
	friend_hint_at = now;
	static uint32 checked = 0;
	if (now - checked > 250) {
		checked                = now;
		const std::string hint = Friend_space_hint();
		if (hint != friend_hint_shown) {
			friend_hint_shown   = hint;
			friend_hint_changed = true;
		}
	}
}

// The notices near the top and the pick's hint, all gone (till the
// conversation or scene ends: Friend_mode_paint_chat_log brings the pick's
// back).
static bool friend_top_lines_cleared = false;

static void Friend_mode_clear_top_lines() {
	friend_top_lines_cleared = true;
	friend_notices.clear();
	friend_notices_changed = true;
	friend_context_line.clear();
	friend_hint_pinned = false;
	friend_hint_shown.clear();
	friend_hint_changed = true;
}

// The chat log, bottom left: recent lines only, newest at the bottom; and
// the notices, centred near the top.  'restore': the pick's lines may come
// back after a conversation (not while one is starting, its face not yet up).
static void Friend_mode_paint_chat_log(bool restore = true) {
	static Friend_pinned_text log{"Chat log"};
	static Friend_pinned_text notices{"Notices"};
	const bool                on = friend_session.mode() != Friend_mode_session::Mode::off;
	// A conversation or a scene: the notices and the hint go, and stay
	// away till it ends (2026-11-02: they stacked over the conversation).
	static bool hud_was_hidden = false;
	const bool  hud_hidden     = Friend_mode_hud_hidden();
	if (hud_hidden && !hud_was_hidden) {
		Friend_mode_clear_top_lines();
	}
	hud_was_hidden = hud_hidden;
	if (restore && !hud_hidden && std::exchange(friend_top_lines_cleared, false)) {
		// Over: the pick, still held, shows its notice and hint again.
		if (Actor* pick = gwin->get_action_target()) {
			Friend_mode_target_notice(
					Qotc_msg(friend_attacking_pick ? qm::attacking : qm::targeting, Friend_target_name(pick)), true);
		} else if (const Game_object_shared thing = friend_object_target.lock()) {
			Friend_mode_target_notice(Qotc_msg(qm::targeting, Friend_thing_name(thing.get())), true);
		}
	}
	Friend_mode_keep_pick_lines();
	Friend_party_order_frame();
	Friend_mode_expire_lines(friend_chat_log, friend_chat_log_ms, friend_chat_log_changed);
	Friend_mode_expire_lines(friend_notices, friend_notice_ms, friend_notices_changed);
	// The log's bottom 20 pixels above the bottom of the view, 6 from the
	// left, and clear of the chat line and the status bar (spectating,
	// following, paused) when those show.
	int bottom = gwin->get_height() - 20;
	if (friend_chat_active) {
		bottom = std::min(bottom, Friend_mode_chat_line_top() - 3);
	}
	if (friend_status_bar_top >= 0) {
		bottom = std::min(bottom, friend_status_bar_top - 3);
	}
	bottom = std::min(bottom, Friend_hud_bottom_y() - 4);    // Above the faces and the skill bar.
	Friend_mode_paint_pinned(log, friend_chat_log, friend_chat_log_changed, on && !friend_chat_log_hidden, 6, bottom, false);
	// The notices near the top, under Exult's shortcut bar when it shows
	// (2026-11-02: the targeting line covered it).
	int notices_y = 4;
	if (g_shortcutBar && ShortcutBar_gump::Visible()) {
		const TileRect bar = g_shortcutBar->get_rect();
		notices_y          = std::max(notices_y, bar.y + bar.h + 3);
	}
	Friend_mode_paint_pinned(
			notices, friend_notices, friend_notices_changed, !hud_hidden, gwin->get_width() / 2, notices_y, true);
	// The hint just under the notices as they are on screen.
	int top_x;
	int top_y;
	gwin->get_win()->game_to_screen(gwin->get_width() / 2, notices_y, false, top_x, top_y);
	if (!friend_notices.empty() && notices.layer >= 0) {
		top_y = notices.dest[1] + notices.dest[3] + 2;
	}
	Friend_mode_paint_hint(top_x, top_y);
}

// Chat, whispers and guests' emotes that arrived: shown, and on the host
// passed on.  From the main loop, and on the host also while it waits for a
// click (a conversation), so chat isn't held up until the Avatar is done.
// Returns whether anything came.
static bool Friend_mode_take_chats() {
	bool any = false;
	std::string incoming_chat;
	uint32      incoming_speaker = 0;
	int         incoming_player  = 0;
	int         chat_from        = 0;
	int         chat_target      = -1;
	while (friend_session.take_chat(incoming_speaker, incoming_player, incoming_chat, &chat_from, &chat_target)) {
		any = true;
		Actor*     speaker = Friend_mode_remote_speaker(incoming_speaker, incoming_player);
		const bool hosting = friend_session.mode() == Friend_mode_session::Mode::host;
		if (chat_target >= 0) {    // A whisper.
			if (!hosting || chat_target == Friend_mode_session::host_player) {
				Friend_mode_show_whisper(Qotc_msg(qm::whispers, {Friend_mode_player_name(incoming_player), incoming_chat}));
			} else if (Friend_guest_of(chat_target)) {
				friend_session.send_whisper(chat_target,
						speaker ? static_cast<uint32>(speaker->get_npc_num()) : Friend_mode_session::chat_spectator,
						chat_from, incoming_chat, chat_target);
			}
			continue;
		}
		if (hosting && incoming_chat[0] == '/') {    // A guest's emote.
			const Friend_emote* emote = Friend_find_emote(incoming_chat);
			if (emote && speaker) {
				Friend_mode_emote(speaker, chat_from, *emote);
			}
			continue;
		}
		if (!hosting && speaker) {
			// An emote: pose it here too.  The host's frame for a guest's own
			// companion comes with the step it echoes, which the guest ignores.
			for (const Friend_emote& emote : friend_emotes) {
				if (incoming_chat == emote.command) {
					Friend_mode_pose(speaker, emote);
				}
			}
		}
		Friend_mode_show_chat(speaker, Friend_mode_player_name(incoming_player), incoming_chat);
		if (hosting) {
			// Pass it on to the other guests, with the speaker we know.
			friend_session.send_chat(
					speaker ? static_cast<uint32>(speaker->get_npc_num()) : Friend_mode_session::chat_spectator,
					chat_from, incoming_chat, Friend_mode_session::everyone, chat_from);
		}
	}
	return any;
}

// Suggest a reply: a guest clicks one of the Avatar's choices during the
// Avatar's conversation.  The host checks it is on offer, draws it in that
// player's color and passes it on; everyone logs "Marc suggests: Name".
// The host reads these while waiting for its own click (Get_click), since
// its main loop is not running during a conversation.
static void Friend_mode_take_suggestions() {
	if (friend_session.mode() == Friend_mode_session::Mode::off) {
		return;
	}
	const bool    hosting      = friend_session.mode() == Friend_mode_session::Mode::host;
	Conversation* conversation = gwin->get_usecode()->get_conversation();
	int           player       = 0;
	std::string   choice;
	bool          any = false;
	while (friend_session.take_suggestion(player, choice)) {
		if (hosting && (!Friend_guest_of(player) || !friend_host_dialogue_active)) {
			continue;
		}
		const auto color = static_cast<unsigned char>(Friend_player_color(player));
		if (!conversation || !conversation->suggest_choice(choice, color)) {
			continue;    // Not on offer (any more).
		}
		if (hosting) {
			friend_session.send_suggestion(player, choice);
		}
		Friend_mode_session_notice(Qotc_note(qm::suggests, {Friend_mode_player_name(player), choice}));
		any = true;
	}
	if (any) {
		Friend_mode_paint_chat_log();    // Also while the host's conversation waits.
		gwin->set_painted();
	}
}

// Host, waiting for a click (a conversation's choices among others): keep
// reading guests' suggestions.
static void Friend_mode_click_wait_poll() {
	if (friend_orders_aiming) {    // The main loop isn't painting it.
		const uint32 now = static_cast<uint32>(SDL_GetTicks());
		for (Friend_log_line& line : friend_notices) {
			if (line.text == friend_context_line) {
				line.time = now;
			}
		}
		Friend_mode_paint_chat_log(false);
	}
	if (friend_drop_cursor) {    // The main loop isn't painting these: "Drop X where?" and its hint.
		// The mouse, the right stick or a pick (which moves the pointer to it).
		if (Mouse::aim_hidden
			&& (Mouse::mouse()->get_mousex() != friend_drop_start_x || Mouse::mouse()->get_mousey() != friend_drop_start_y)) {
			Mouse::aim_hidden   = false;
			Mouse::mouse_update = true;
		}
		const uint32 now = static_cast<uint32>(SDL_GetTicks());
		for (Friend_log_line& line : friend_notices) {
			if (line.text == friend_context_line) {
				line.time = now;
			}
		}
		friend_hint_at         = now;
		const std::string hint = Friend_space_hint();
		if (hint != friend_hint_shown) {
			friend_hint_shown   = hint;
			friend_hint_changed = true;
		}
		Friend_mode_paint_chat_log(false);
	}
	if (friend_session.mode() != Friend_mode_session::Mode::host) {
		return;
	}
	friend_session.poll();
	Friend_mode_take_chats();
	Friend_mode_take_suggestions();
	if (friend_host_dialogue_active) {
		Friend_mode_paint_chat_input();
		Friend_mode_paint_chat_log();
	}
}

// Hold Tab: a list of the players, their characters and health.  The host
// gets an X by each guest, to remove them.
static bool friend_player_list_shown = false;
struct Friend_kick_box {
	TileRect box;    // Game-view coordinates.
	int      player;
};
static std::vector<Friend_kick_box> friend_kick_boxes;

static void Friend_mode_paint_player_list() {
	if (!friend_player_list_shown || friend_session.mode() == Friend_mode_session::Mode::off) {
		return;
	}
	auto font = fontManager.get_font("MENU_FONT");
	if (!font) {
		return;
	}
	struct Row {
		std::string player, character, health;
		int         guest = -1;    // Host: the guest's player number, for the X.
	};
	auto row_for = [](const std::string& player, int npc, bool following) {
		Row row{player.empty() ? std::string(Qotc_msg(qm::player_name)) : player, Qotc_msg(qm::list_spectating), "-"};
		if (Actor* actor = npc >= 0 ? gwin->get_npc(npc) : nullptr) {
			row.character = actor == gwin->get_main_actor() ? std::string(Qotc_msg(qm::avatar)) : actor->get_npc_name();
			if (following) {
				row.character = Qotc_msg(qm::list_following, row.character);
			}
			row.health = std::to_string(actor->get_property(Actor::health)) + "/"
						 + std::to_string(actor->get_property(Actor::strength));
		}
		return row;
	};
	std::vector<Row> rows = {{Qotc_msg(qm::list_player), Qotc_msg(qm::list_character), Qotc_msg(qm::list_health)}};
	if (friend_session.mode() == Friend_mode_session::Mode::host) {
		const Actor* led = Friend_mode_led_companion();
		rows.push_back(row_for(friend_player_name, led ? led->get_npc_num() : 0, false));
		for (const auto& [player, guest] : friend_guests) {
			rows.push_back(row_for(guest.name, guest.actor, guest.following));
			rows.back().guest = player;
		}
	} else {
		for (const auto& [player, entry] : friend_players) {
			rows.push_back(row_for(entry.name, entry.actor, entry.following));
		}
	}
	int widths[3] = {0, 0, 0};
	for (const Row& row : rows) {
		widths[0] = std::max(widths[0], font->get_text_width(row.player.c_str()));
		widths[1] = std::max(widths[1], font->get_text_width(row.character.c_str()));
		widths[2] = std::max(widths[2], font->get_text_width(row.health.c_str()));
	}
	constexpr int gap    = 12;
	const int     line_h = font->get_text_height() + 3;
	const bool    kicks  = friend_session.mode() == Friend_mode_session::Mode::host && !friend_guests.empty();
	const int     box    = line_h - 2;    // The X's square.
	const int     w      = std::min(gwin->get_width() - 8,
					  widths[0] + widths[1] + widths[2] + 2 * gap + 16 + (kicks ? gap + box : 0));
	const int     h      = static_cast<int>(rows.size()) * line_h + 8;
	const int     x      = (gwin->get_width() - w) / 2;
	const int     y      = std::max(8, gwin->get_height() / 6);
	Image_buffer8* buffer = gwin->get_win()->get_ib8();
	buffer->draw_box(x, y, w, h, 1, 0, 15);
	friend_kick_boxes.clear();
	for (std::size_t i = 0; i < rows.size(); ++i) {
		const int line_y = y + 5 + static_cast<int>(i) * line_h;
		font->draw_text(buffer, x + 8, line_y, rows[i].player.c_str());
		font->draw_text(buffer, x + 8 + widths[0] + gap, line_y, rows[i].character.c_str());
		font->draw_text(buffer, x + 8 + widths[0] + widths[1] + 2 * gap, line_y, rows[i].health.c_str());
		if (kicks && rows[i].guest >= 0) {
			// A small box with an X: click to remove this guest.
			const int bx = x + w - 8 - box;
			const int by = line_y - 2;
			buffer->draw_box(bx, by, box, box, 1, 0, 15);
			font->draw_text(buffer, bx + (box - font->get_text_width("X")) / 2 + 1, line_y, "X");
			friend_kick_boxes.push_back({TileRect(bx, by, box, box), rows[i].guest});
		}
	}
	gwin->set_painted();
}

// Host, holding Tab: a click on a guest's X asks, then removes them.
static bool Friend_mode_kick_click(float screen_x, float screen_y) {
	if (!friend_player_list_shown || friend_session.mode() != Friend_mode_session::Mode::host) {
		return false;
	}
	int x;
	int y;
	gwin->get_win()->screen_to_game(screen_x, screen_y, gwin->get_fastmouse(), x, y);
	for (const Friend_kick_box& kick : friend_kick_boxes) {
		if (!kick.box.has_point(x, y)) {
			continue;
		}
		const std::string name = friend_session.player_name(kick.player);
		friend_player_list_shown = false;    // Tab's key-up goes to the question.
		gwin->set_all_dirty();
		if (Yesno_gump::ask(Qotc_msg(qm::ask_remove, name.empty() ? std::string(Qotc_msg(qm::this_player)) : name).c_str())) {
			friend_session.kick(kick.player);
			Friend_mode_notice(Qotc_msg(qm::removed_player, name.empty() ? std::string(Qotc_msg(qm::a_player)) : name));
		}
		return true;
	}
	return false;
}

std::string Friend_mode_display_name(const Game_object* object, const std::string& character_name) {
	const Actor* actor = object ? object->as_actor() : nullptr;
	if (!actor || friend_session.mode() == Friend_mode_session::Mode::off) {
		return character_name;
	}

	// Guests see the host's Avatar by role, not as "yourself".
	const bool  guest_sees_avatar = friend_session.mode() == Friend_mode_session::Mode::guest
								   && actor == gwin->get_main_actor();
	const std::string shown_name = guest_sees_avatar ? std::string(Qotc_msg(qm::avatar)) : character_name;

	std::string player_name;
	if (friend_session.mode() == Friend_mode_session::Mode::host) {
		if (actor == gwin->get_main_actor()) {
			player_name = friend_player_name;
		} else if (const Friend_guest* guest = Friend_guest_with_actor(actor)) {
			player_name = guest->name;
		}
	} else {
		if (actor == gwin->get_main_actor()) {
			player_name = friend_session.remote_player_name_value();
		} else if (gwin->has_network_friend_control() && actor == gwin->get_controlled_actor()) {
			player_name = friend_player_name;
		} else {
			player_name = Friend_player_with_actor(actor);
		}
	}

	return player_name.empty() ? shown_name : Qotc_msg(qm::name_and_player, {shown_name, player_name});
}

// Host: the Co-Op password, typed on its own screen (title menu).  Empty
// for none.  Kept in exult.cfg (this computer only).
bool Friend_mode_edit_password() {
	const Friend_title_scene scene;
	auto font = fontManager.get_font("MENU_FONT");
	if (!font) {
		return false;
	}
	std::string password = Friend_mode_password();
	SDL_Window* window   = gwin->get_win()->get_screen_window();
	SDL_StartTextInput(window);
	for (;;) {
		gwin->clear_screen(false);
		Image_buffer8* buffer  = gwin->get_win()->get_ib8();
		const int      centerx = gwin->get_width() / 2;
		const int      top     = std::max(20, gwin->get_height() / 4);
		font->center_text(buffer, centerx, top, Qotc_msg(qm::password_title));
		const int y = top + 28;
		font->draw_text(buffer, centerx - 120, y, Qotc_msg(qm::password_label));
		buffer->draw_box(centerx - 25, y - 4, 145, 20, 1, 138, 15);
		const std::string shown(password.size(), '*');
		font->draw_text(buffer, centerx - 18, y, shown.c_str());
		buffer->fill8(15, 1, font->get_text_height(), centerx - 17 + font->get_text_width(shown.c_str()), y);
		font->center_text(buffer, centerx, top + 54, Qotc_msg(qm::password_help));
		font->center_text(buffer, centerx, top + 68, Qotc_msg(qm::password_keys));
		gwin->show(true);

		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			Controller_screen_event(event, true);    // Controller support: the pad as keys.
			if (event.type == SDL_EVENT_TEXT_INPUT) {
				for (const char* ch = event.text.text; *ch && password.size() < 32; ++ch) {
					if (static_cast<unsigned char>(*ch) >= 32 && static_cast<unsigned char>(*ch) < 127) {
						password.push_back(*ch);
					}
				}
			} else if (event.type == SDL_EVENT_KEY_DOWN) {
				if (event.key.key == SDLK_ESCAPE) {
					SDL_StopTextInput(window);
					return false;
				}
				if (event.key.key == SDLK_BACKSPACE && !password.empty()) {
					password.pop_back();
				} else if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) {
					friend_host_password = password;
					SDL_StopTextInput(window);
					return true;
				}
			} else if (event.type == SDL_EVENT_QUIT) {
				SDL_StopTextInput(window);
				throw quit_exception();
			}
		}
		Delay();
	}
}

bool Friend_mode_collect_connection_details() {
	const Friend_title_scene scene;
	auto font = fontManager.get_font("MENU_FONT");
	if (!font) {
		return true;
	}
	// The last name and address typed here are kept in the config, so a
	// rejoin needs only Enter (and the same name gets the companion back).
	std::string last_name;
	std::string last_host;
	config->value("config/friend/player_name", last_name, "");
#ifdef __EMSCRIPTEN__
	config->value("config/friend/last_host", last_host, "");    // Codes only.
#else
	config->value("config/friend/last_host", last_host, "127.0.0.1");
#endif
	// The password isn't kept: typed again each time (empty for none).
	std::array<std::string, 3> values{friend_player_name.empty() ? last_name : friend_player_name,
			arg_friend_join.empty() ? last_host : arg_friend_join, friend_join_password};
	int         active = 0;
	SDL_Window* window = gwin->get_win()->get_screen_window();
	SDL_StartTextInput(window);
	// Fields, then Join Game and Back as the title menu's own text entries
	// (its fonts: plain, and lit under the mouse); game-view coordinates.
#ifdef __EMSCRIPTEN__
	const std::array<unsigned, 3> labels{qm::join_name, qm::join_code, qm::join_password};    // No IP in a browser.
#else
	const std::array<unsigned, 3> labels{qm::join_name, qm::join_code_ip, qm::join_password};
#endif
	auto entry_font = fontManager.get_font("CREDITS_FONT");
	auto entry_lit  = fontManager.get_font("HOT_FONT");
	if (!entry_font || !entry_lit) {
		entry_font = entry_lit = font;
	}
	const std::array<const char*, 2> entries{Qotc_msg(qm::title_join), Qotc_msg(qm::title_back)};
	auto field_box = [&](int i) {
		const int top = std::max(20, gwin->get_height() / 4);
		return TileRect(gwin->get_width() / 2 - 25, top + 24 + i * 36, 145, 20);
	};
	auto entry_box = [&](int i) {
		const int top = std::max(20, gwin->get_height() / 4);
		const int w   = entry_font->get_text_width(entries[i]);
		const int h   = entry_font->get_text_height();
		return TileRect(gwin->get_width() / 2 - w / 2, top + 24 + 3 * 36 + 6 + i * (h + 3), w, h);
	};
	int hovered = -1;    // The entry under the mouse.
	auto join = [&]() {
		if (values[0].empty() || values[1].empty()) {
			return false;
		}
		friend_player_name   = values[0];
		arg_friend_join      = values[1];
		friend_join_password = values[2];
		config->set("config/friend/player_name", friend_player_name, false);
		config->set("config/friend/last_host", arg_friend_join, true);
		SDL_StopTextInput(window);
		return true;
	};
#ifdef FRIEND_TEST_KEYS
	if (std::getenv("QOTC_TEST_AUTOSTART")) {    // Test builds: as typed last time.
		if (values[0].empty()) {
			values[0] = "Tester";
		}
		return join();
	}
#endif
	for (;;) {
		gwin->clear_screen(false);
		Image_buffer8* buffer  = gwin->get_win()->get_ib8();
		const int      centerx = gwin->get_width() / 2;
		const int      top     = std::max(20, gwin->get_height() / 4);
		font->center_text(buffer, centerx, top, Qotc_msg(qm::join_title));
		for (int i = 0; i < 3; ++i) {
			const TileRect box = field_box(i);
			font->draw_text(buffer, centerx - 120, box.y + 4, Qotc_msg(labels[i]));
			buffer->draw_box(box.x, box.y, box.w, box.h, 1, i == active ? 138 : 142, i == active ? 15 : 0);
			const std::string shown = i == 2 ? std::string(values[i].size(), '*') : values[i];
			font->draw_text(buffer, box.x + 7, box.y + 4, shown.c_str());
			if (i == active) {
				const int cursor_x = box.x + 7 + font->get_text_width(shown.c_str());
				buffer->fill8(15, 1, font->get_text_height(), cursor_x + 1, box.y + 4);
			}
		}
		for (int i = 0; i < 2; ++i) {
			const TileRect box = entry_box(i);
			(i == hovered ? entry_lit : entry_font)->draw_text(buffer, box.x, box.y, entries[i]);
		}
		Mouse::mouse()->show();
		gwin->show(true);
		Mouse::mouse()->hide();

		SDL_Event     event;
		SDL_Renderer* renderer = SDL_GetRenderer(window);
		while (SDL_PollEvent(&event)) {
			Controller_screen_event(event, true);    // Controller support: the pad as keys.
			if (event.type == SDL_EVENT_TEXT_INPUT) {
				const std::size_t limit = active == 0 ? 20 : (active == 1 ? 128 : 32);
				if (active == 0) {    // The name; the code and password stay as typed.
					Friend_typed_text(values[active], event.text.text, limit);
				} else {
					for (const char* ch = event.text.text; *ch && values[active].size() < limit; ++ch) {
						if (static_cast<unsigned char>(*ch) >= 32 && static_cast<unsigned char>(*ch) < 127) {
							values[active].push_back(*ch);
						}
					}
				}
			} else if (event.type == SDL_EVENT_MOUSE_MOTION || event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
				SDL_ConvertEventToRenderCoordinates(renderer, &event);
				const bool motion = event.type == SDL_EVENT_MOUSE_MOTION;
				int        gx;
				int        gy;
				gwin->get_win()->screen_to_game(motion ? event.motion.x : event.button.x,
						motion ? event.motion.y : event.button.y, gwin->get_fastmouse(), gx, gy);
				Mouse::mouse()->move(gx, gy);
				hovered = -1;
				for (int i = 0; i < 2; ++i) {
					if (entry_box(i).has_point(gx, gy)) {
						hovered = i;
					}
				}
				if (!motion && event.button.button == 1) {
					for (int i = 0; i < 3; ++i) {
						if (field_box(i).has_point(gx, gy)) {
							active = i;
						}
					}
					if (hovered == 0 && join()) {
						return true;
					}
					if (hovered == 1) {    // Back to the Co-Op choices.
						SDL_StopTextInput(window);
						return false;
					}
				}
			} else if (event.type == SDL_EVENT_KEY_DOWN) {
				if (event.key.key == SDLK_ESCAPE) {
					SDL_StopTextInput(window);
					return false;
				}
				if (event.key.key == SDLK_TAB || event.key.key == SDLK_DOWN) {
					active = (active + 1) % 3;
				} else if (event.key.key == SDLK_UP) {
					active = (active + 2) % 3;
				} else if (event.key.key == SDLK_BACKSPACE && !values[active].empty()) {
					values[active].pop_back();
				} else if ((event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) && join()) {
					return true;
				}
			} else if (event.type == SDL_EVENT_QUIT) {
				SDL_StopTextInput(window);
				throw quit_exception();
			}
		}
		Delay();
	}
}

static void Friend_mode_ensure_dialogue() {
	if (friend_session.mode() == Friend_mode_session::Mode::host && friend_session.connected()
			&& !friend_host_dialogue_active) {
		friend_host_dialogue_active = true;
		cout << "Friend Mode: conversation begins"
			 << (gwin->get_usecode()->in_usecode() ? "" : " (outside a script)") << endl;
		friend_session.send_dialogue_begin();
	}
}

// Guest: what a script we run ourselves says (the watch, the abacus, a
// coin toss: Friend_mode_guest_activate's local ones, and their later
// steps, which keep the walker) goes to the host, who shows it to all.
static void Friend_mode_relay_guest_speech(Game_object* source, const char* text) {
	if (!friend_session.connected() || !Friend_mode_usecode_walker()) {
		return;    // Not our own script: the host's speech, or nothing to send.
	}
	Actor* actor = source->as_actor() ? source->as_actor() : source->get_outermost()->as_actor();
	if (!actor || actor->get_npc_num() < 0 || !*text) {
		return;    // Things on the map speak on the host's copy if at all.
	}
	std::vector<unsigned char> payload;
	Friend_put16(payload, actor->get_npc_num());
	payload.insert(payload.end(), text, text + std::min<std::size_t>(std::strlen(text), 200));
	friend_session.send_blob(Friend_mode_session::Blob_kind::guest_speech, payload);
	friend_session.poll();
}

void Friend_mode_note_speech(Game_object* source, const char* text) {
	if (!source || !text) {
		return;
	}
	if (friend_session.mode() == Friend_mode_session::Mode::guest) {
		Friend_mode_relay_guest_speech(source, text);
		return;
	}
	if (friend_session.mode() != Friend_mode_session::Mode::host || !friend_session.connected()) {
		return;
	}
	Actor* actor = source->as_actor();
	// Something in a pack speaks as whoever carries it (2026-11-12, reverts
	// 2026-11-08's "only to whoever used it": it looks like them saying it).
	// item_say already put it over the one who used it.
	if (!actor && source->get_outermost()->as_actor()) {
		actor = source->get_outermost()->as_actor();
	}
	if (!actor) {
		// Doors and chests ("Locked", "Unlocked"): send the tile and shape of
		// the object, or of whatever it is inside on the map.
		Game_object* outer = source->get_outermost();
		if (!outer->get_chunk()) {
			return;
		}
		const Tile_coord           t = outer->get_tile();
		std::vector<unsigned char> payload;
		Friend_put16(payload, t.tx);
		Friend_put16(payload, t.ty);
		Friend_put8(payload, t.tz);
		Friend_put16(payload, outer->get_shapenum());
		payload.insert(payload.end(), text, text + std::min<std::size_t>(std::strlen(text), 200));
		friend_session.send_blob(Friend_mode_session::Blob_kind::object_speech, payload);
		friend_session.poll();
		return;
	}
	uint32 source_id = 0;
	bool creature = false;
	if (actor->get_npc_num() >= 0) {
		source_id = static_cast<uint32>(actor->get_npc_num());
	} else {
		source_id = Friend_creature_id(actor);
		if (source_id == 0) {
			return;    // Not near the players, so guests don't have it.
		}
		creature = true;
	}
	friend_session.send_speech(source_id, creature, text);
	// Conversations and scripted speech may wait in nested input loops, so do
	// not rely on the outer game loop to flush the event.
	friend_session.poll();
}

// Host: a guest's own script spoke (Friend_mode_relay_guest_speech).  A
// guest's bytes are untrusted: only its companion, the Avatar or the party
// speak, plain text, a few lines at a time.
static void Friend_mode_guest_speech(const std::vector<unsigned char>& data, Friend_guest& guest, int player) {
	auto refuse = [](const char* why) {
		cout << "Friend Mode: refused guest speech (" << why << ')' << endl;
	};
	Actor* own = guest.actor >= 0 ? gwin->get_npc(guest.actor) : nullptr;
	if (!own) {
		return refuse("no companion");
	}
	if (data.size() < 3 || data.size() > 2 + 200) {
		return refuse("bad size");
	}
	const int npc     = data[0] | (data[1] << 8);
	Actor*    speaker = npc < gwin->get_num_npcs() ? gwin->get_npc(npc) : nullptr;
	if (!speaker || speaker->is_dead()
		|| (speaker != own && speaker != gwin->get_main_actor() && !speaker->is_in_party())) {
		return refuse("not the party");
	}
	const std::string text(data.begin() + 2, data.end());
	for (const unsigned char c : text) {
		if (c < 32 || c > 126) {
			return refuse("not plain text");
		}
	}
	const uint32 now = SDL_GetTicks();
	if (now - guest.speech_at > 2000) {
		guest.speech_at    = now;
		guest.speech_count = 0;
	}
	if (++guest.speech_count > 6) {
		return refuse("too many");
	}
	gwin->get_effects()->remove_text_effect(speaker);
	gwin->get_effects()->add_text(text.c_str(), speaker);
	friend_session.send_speech(static_cast<uint32>(npc), false, text, player);    // The others.
}

void Friend_mode_note_dialogue_reset() {
	Friend_mode_lead_talk_ends();
	if (friend_session.mode() == Friend_mode_session::Mode::host && friend_session.connected()
			&& friend_host_dialogue_active) {
		friend_session.send_dialogue_end();
		friend_session.poll();
		friend_host_dialogue_active = false;
		cout << "Friend Mode: conversation ends" << endl;
	}
}

void Friend_mode_note_dialogue_face(int shape, int frame, int slot) {
	Friend_class_hide_overlays();    // The host's main loop waits till it ends (Friend_mode_hud_hidden).
	Friend_mode_clear_top_lines();    // The notices and the hint too.
	Friend_mode_paint_chat_log(false);
	Friend_mode_lead_talk_begins();
	Friend_mode_ensure_dialogue();
	if (friend_host_dialogue_active) {
		friend_session.send_dialogue_face(shape, frame, slot);
		friend_session.poll();
	}
}

void Friend_mode_note_dialogue_face_frame(int frame, int slot) {
	if (friend_host_dialogue_active) {
		friend_session.send_dialogue_face_frame(frame, slot);
		friend_session.poll();
	}
}

void Friend_mode_note_dialogue_remove_face(int shape) {
	if (friend_host_dialogue_active) {
		friend_session.send_dialogue_remove_face(shape);
		friend_session.poll();
	}
}

void Friend_mode_note_dialogue_message(const char* text) {
	Friend_mode_ensure_dialogue();
	if (friend_host_dialogue_active && text) {
		friend_session.send_dialogue_message(text);
		friend_session.poll();
	}
}

void Friend_mode_note_dialogue_choices(const std::vector<std::string>& choices) {
	Friend_mode_ensure_dialogue();
	if (friend_host_dialogue_active) {
		friend_session.send_dialogue_choices(choices);
		friend_session.poll();
	}
}

void Friend_mode_note_dialogue_clear_choices() {
	if (friend_host_dialogue_active) {
		friend_session.send_dialogue_clear_choices();
		friend_session.poll();
	}
}

// The Avatar answers with a number (the slider): guests see its range and
// the value as it moves, where the choices go, until it is answered.
static bool friend_number_shown = false;
static int  friend_number_min   = 0;
static int  friend_number_max   = 0;

void Friend_mode_note_dialogue_number(int min, int max, int value) {
	if (friend_host_dialogue_active) {
		friend_number_shown = true;
		friend_number_min   = min;
		friend_number_max   = max;
		friend_session.send_dialogue_number(min, max, value);
		friend_session.poll();
	}
}

void Friend_mode_note_dialogue_number_value(int value) {
	if (friend_number_shown && friend_host_dialogue_active) {
		friend_session.send_dialogue_number(friend_number_min, friend_number_max, value);
		friend_session.poll();
	}
}

void Friend_mode_note_dialogue_number_done() {
	if (std::exchange(friend_number_shown, false)) {
		Friend_mode_note_dialogue_clear_choices();
	}
}

static std::vector<uint32> Friend_party_members() {
	std::vector<uint32> members;
	Party_manager*      party = gwin->get_party_man();
	for (int i = 0; i < party->get_count(); ++i) {
		members.push_back(static_cast<uint32>(party->get_member(i)));
	}
	return members;
}

// Make the guest's local party match the host's, without running Usecode.
static void Friend_apply_party_members(const std::vector<uint32>& members) {
	Party_manager* party = gwin->get_party_man();
	for (int i = party->get_count() - 1; i >= 0; --i) {
		const uint32 npc_num = static_cast<uint32>(party->get_member(i));
		if (std::find(members.begin(), members.end(), npc_num) == members.end()) {
			party->remove_from_party(gwin->get_npc(static_cast<int>(npc_num)));
		}
	}
	for (uint32 npc_num : members) {
		Actor* actor = gwin->get_npc(static_cast<int>(npc_num));
		if (actor && actor != gwin->get_main_actor() && !actor->is_in_party()) {
			party->add_to_party(actor);
		}
	}
	// And in the host's order (the host can change it; see move_member).
	int place = 0;
	for (uint32 npc_num : members) {
		int at = -1;
		for (int i = 0; i < party->get_count(); ++i) {
			if (static_cast<uint32>(party->get_member(i)) == npc_num) {
				at = i;
				break;
			}
		}
		if (at < 0) {
			continue;
		}
		if (at != place) {
			party->move_member(at, place);
		}
		++place;
	}
}

// A companion a guest can take: in the party and alive, and awake and able
// to move unless the guest is 'keeping' one it already had (after a load or
// a rejoin), which it keeps asleep or paralyzed too.
static bool Friend_actor_is_eligible(uint32 npc_num, bool keeping) {
	Actor* actor = gwin->get_npc(npc_num);
	if (!actor || actor == gwin->get_main_actor() || actor->is_dead()
		|| (!keeping && (actor->get_flag(Obj_flags::asleep) || actor->get_flag(Obj_flags::paralyzed)))) {
		return false;
	}
	Party_manager* party = gwin->get_party_man();
	for (int i = 0; i < party->get_count(); ++i) {
		if (party->get_member(i) == static_cast<int>(npc_num)) {
			return true;
		}
	}
	return false;
}

// Is this companion free for 'player' (nobody else controls it)?
static bool Friend_actor_is_free(uint32 npc_num, int player) {
	if (const Actor* led = Friend_mode_led_companion(); led && led->get_npc_num() == static_cast<int>(npc_num)) {
		return false;    // The host leads it (Shift+Tab).
	}
	for (const auto& [other, guest] : friend_guests) {
		if (other != player && guest.actor == static_cast<int>(npc_num)) {
			return false;
		}
	}
	const Friend_guest* asking = Friend_guest_of(player);
	for (const auto& [name, hold] : friend_rejoin_holds) {
		if (hold.actor == static_cast<int>(npc_num) && (!asking || asking->name != name)) {
			return false;    // Kept for a player who dropped.
		}
	}
	return true;
}

// Host: offer a guest the companions it may control: its own and the free ones.
static void Friend_mode_send_roster(int player) {
	std::vector<uint32> roster;
	Party_manager*      party = gwin->get_party_man();
	for (int i = 0; i < party->get_count(); ++i) {
		const uint32 npc_num = party->get_member(i);
		if (Friend_actor_is_eligible(npc_num) && Friend_actor_is_free(npc_num, player)) {
			roster.push_back(npc_num);
		}
	}
	friend_session.send_party_roster(roster, player);
	cout << "Friend Mode: advertised " << roster.size() << " available companion(s) to player " << player << endl;
}

// Host: a guest's companion is lost (dead, out of the party, or missing
// after a load): the guest spectates, and its picker opens with what is free.
static void Friend_mode_drop_companion(int player, Friend_guest& guest, const Qotc_note& notice) {
	if (guest.actor < 0) {
		return;
	}
	guest.following = false;
	Friend_return_held_item(guest.held);
	gwin->release_remote_friend_mode_actor(guest.actor);    // If still reserved.
	guest.actor = -1;
	Friend_mode_announce(notice);
	friend_session.accept_actor(Friend_mode_session::spectate_actor, player);
	Friend_mode_send_roster(player);
}

// Host: every player, their name and companion, sent when it changes.
static void Friend_mode_player_list_pass() {
	std::vector<unsigned char> payload;
	auto put_player = [&](int player, const std::string& name, int actor, bool following) {
		Friend_put8(payload, player);
		Friend_put16(payload, actor >= 0 ? actor : 0xffff);
		Friend_put8(payload, following ? 1 : 0);
		const size_t length = std::min<size_t>(name.size(), 20);
		Friend_put8(payload, static_cast<int>(length));
		payload.insert(payload.end(), name.begin(), name.begin() + length);
	};
	Friend_put8(payload, static_cast<int>(friend_guests.size() + 1));
	// The host plays the Avatar, or the companion it leads ("Marc leads Shamino").
	const Actor* led = Friend_mode_led_companion();
	put_player(Friend_mode_session::host_player, friend_player_name, led ? led->get_npc_num() : 0, false);
	for (const auto& [player, guest] : friend_guests) {
		put_player(player, guest.name, guest.actor, guest.following);
	}
	if (payload != friend_player_list_sent) {
		friend_session.send_blob(Friend_mode_session::Blob_kind::player_list, payload);
		friend_player_list_sent = std::move(payload);
	}
}

// Guest: the host's player list.
static void Friend_mode_apply_player_list(const std::vector<unsigned char>& data) {
	friend_players.clear();
	size_t pos = 1;
	for (int i = 0; i < (data.empty() ? 0 : data[0]) && pos + 5 <= data.size(); ++i) {
		const int    player    = data[pos];
		const int    actor     = data[pos + 1] | (data[pos + 2] << 8);
		const bool   following = data[pos + 3] != 0;
		const size_t length    = data[pos + 4];
		pos += 5;
		if (pos + length > data.size()) {
			break;
		}
		std::string name;
		for (size_t c = 0; c < length; ++c) {
			if (data[pos + c] >= 32 && data[pos + c] < 127) {
				name += static_cast<char>(data[pos + c]);
			}
		}
		pos += length;
		friend_players[player] = {name, actor == 0xffff ? -1 : actor, following};
	}
	gwin->set_all_dirty();    // Name labels.
}

// A companion's card: two lines by NPC number (Black Gate; the name
// changes in a translation), else "Available party companion".
static std::string Friend_actor_description(const Actor* actor) {
	const int npc = actor ? actor->get_npc_num() : -1;
	if (GAME_BG && npc > 0 && npc < 16) {
		const unsigned    first = qotc_msg_cards + 2 * static_cast<unsigned>(npc);
		const std::string line  = Qotc_msg(first);
		if (!line.empty() && line != "Missing String") {
			const std::string second = Qotc_msg(first + 1);
			return second.empty() || second == "Missing String" ? line : line + "\n" + second;
		}
	}
	return Qotc_msg(qm::pick_any);
}

class Friend_actor_card final : public MenuObject {
	Actor*                actor;
	Shape_frame*          portrait;
	std::shared_ptr<Font> font;
	std::shared_ptr<Font> hot_font;
	std::string           description;

public:
	Friend_actor_card(Actor* npc, Shape_frame* face, std::shared_ptr<Font> normal, std::shared_ptr<Font> hot,
			int centerx, int top, int width, int height)
			: actor(npc), portrait(face), font(std::move(normal)), hot_font(std::move(hot)),
			  description(Friend_actor_description(npc)) {
		x = centerx;
		y = y1 = top;
		x1 = centerx - width / 2;
		x2 = x1 + width;
		y2 = y1 + height;
		selected = false;
		dirty = true;
	}

	void paint(Game_window* window) override {
		if (!dirty) {
			return;
		}
		dirty = false;
		Image_buffer8* buffer = window->get_win()->get_ib8();
		const uint8 background = selected ? 138 : 142;
		buffer->draw_box(x1, y1, x2 - x1, y2 - y1, 1, background, 0);
		buffer->draw_beveled_box(x1 + 2, y1 + 2, x2 - x1 - 4, y2 - y1 - 4, 2, background,
				background - 4, background - 2, background + 2, background + 4);

		const int portrait_x = x1 + 10;
		const int portrait_y = y1 + ((y2 - y1) - portrait->get_height()) / 2;
		Shape_manager::get_instance()->paint_shape(
				portrait_x + portrait->get_xleft(), portrait_y + portrait->get_yabove(), portrait);
		const int text_left = portrait_x + portrait->get_width() + 10;
		const int text_width = x2 - text_left - 8;
		auto name_font = selected ? hot_font : font;
		name_font->center_text(buffer, text_left + text_width / 2, y1 + 13, actor->get_name().c_str());
		// Each line of the description, wrapped to the text area and centred.
		const int   space_width = font->get_text_width(" ");
		int         line_y      = y1 + 34;
		auto        paint_line  = [&](const std::vector<std::string>& words, int line_width) {
			int word_x = text_left + (text_width - line_width) / 2;
			for (const std::string& current_word : words) {
				font->paint_text(buffer, current_word.c_str(), word_x, line_y);
				word_x += font->get_text_width(current_word.c_str()) + space_width;
			}
			line_y += font->get_text_height() + 2;
		};
		std::size_t line_start = 0;
		while (line_start <= description.size()) {
			const std::size_t        line_end = description.find('\n', line_start);
			std::istringstream       line_stream(description.substr(line_start, line_end - line_start));
			std::vector<std::string> words;
			std::string              word;
			int                      line_width = 0;
			while (line_stream >> word) {
				const int word_width = font->get_text_width(word.c_str());
				if (!words.empty() && line_width + space_width + word_width > text_width) {
					paint_line(words, line_width);
					words.clear();
					line_width = 0;
				}
				line_width += (words.empty() ? 0 : space_width) + word_width;
				words.push_back(word);
			}
			paint_line(words, line_width);
			if (line_end == std::string::npos) {
				break;
			}
			line_start = line_end + 1;
		}
		window->get_win()->show(x1, y1, x2 - x1, y2 - y1);
	}

	bool handle_event(SDL_Event& event) override {
		// Left and Right page the companions, as the arrows do (2026-11-14:
		// the pad's D-pad comes as these keys, and only Up and Down moved).
		if (event.type == SDL_EVENT_KEY_DOWN && (event.key.key == SDLK_LEFT || event.key.key == SDLK_RIGHT)) {
			set_id(event.key.key == SDLK_LEFT ? -2 : -3);
			return true;
		}
		return (event.type == SDL_EVENT_KEY_DOWN && (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER))
			   || event.type == SDL_EVENT_MOUSE_BUTTON_UP;
	}
};

static int Select_friend_actor(const std::vector<uint32>& roster, bool offer_watch) {
	std::vector<uint32> choices;
	for (uint32 npc_num : roster) {
		if (gwin->get_npc(npc_num)) {
			choices.push_back(npc_num);
		}
	}
	if (choices.empty()) {
		return -1;
	}
	Friend_class_hide_overlays();    // Its icons and circles stay off the picker.

	auto font = fontManager.get_font("MENU_FONT");
	auto hot_font = fontManager.get_font("HOT_FONT");
	if (!hot_font) {
		hot_font = font;
	}
	const int centerx = gwin->get_width() / 2;
	const int title_y = std::max(12, gwin->get_height() / 7);
	std::size_t selected = 0;

	for (;;) {
		Actor* actor = gwin->get_npc(choices[selected]);
		if (!actor) {
			return -1;
		}
		gwin->clear_screen(false);
		font->center_text(gwin->get_win()->get_ib8(), centerx, title_y, Qotc_msg(qm::pick_title));
		const std::string availability = choices.size() == 1 ? std::string(Qotc_msg(qm::pick_one))
															  : Qotc_msg(qm::pick_count, std::to_string(choices.size()));
		font->center_text(gwin->get_win()->get_ib8(), centerx, title_y + 14, availability.c_str());

		MenuList menu;
		Shape_frame* portrait = ShapeID(actor->get_face_shapenum(), 0, SF_FACES_VGA).get_shape();
		const int card_width = std::min(280, gwin->get_width() - 52);
		const int card_height = std::max(88, portrait->get_height() + 16);
		auto* card = new Friend_actor_card(actor, portrait, font, hot_font, centerx, title_y + 36, card_width, card_height);
		card->set_id(static_cast<int>(choices[selected]));
		menu.add_entry(card);

		Shape_frame* left_shape = ShapeID(EXULT_FLX_SCROLL_LEFT_SHP, choices.size() > 1 ? 1 : 0, SF_EXULT_FLX).get_shape();
		Shape_frame* right_shape = ShapeID(EXULT_FLX_SCROLL_RIGHT_SHP, choices.size() > 1 ? 1 : 0, SF_EXULT_FLX).get_shape();
		auto* previous = new MenuEntry(left_shape, left_shape, centerx - card_width / 2 - 14, title_y + 67);
		previous->set_id(-2);
		menu.add_entry(previous);
		auto* next = new MenuEntry(right_shape, right_shape, centerx + card_width / 2 + 14, title_y + 67);
		next->set_id(-3);
		menu.add_entry(next);
		if (offer_watch) {
			auto* spectate = new MenuTextEntry(hot_font, font, Qotc_msg(qm::pick_spectate), centerx, title_y + 36 + card_height + 12);
			spectate->set_id(friend_pick_spectate);
			menu.add_entry(spectate);
		}
		menu.set_cancel(-1);
		menu.set_selection(0);
		const int choice = menu.handle_events(gwin);
		if (choice == -2) {
			if (choices.size() > 1) {
				selected = selected == 0 ? choices.size() - 1 : selected - 1;
			}
			continue;
		}
		if (choice == -3) {
			if (choices.size() > 1) {
				selected = (selected + 1) % choices.size();
			}
			continue;
		}
		gwin->set_all_dirty();
		return choice;
	}
}

static string arg_installmod  = {};
static string arg_installdata = {};

static bool                 dragging      = false;    // Object or gump being moved.
static bool                 dragged       = false;    // Flag for when obj. moved.
static bool                 right_on_gump = false;    // Right clicked on gump?
static int                  show_items_x = 0, show_items_y = 0;
static unsigned int         show_items_time    = 0;
static bool                 show_items_clicked = false;
static int                  left_down_x = 0, left_down_y = 0;
static int                  joy_aim_x = 0, joy_aim_y = 0;
static uint32               joy_walk_started = 0;    // When the stick left the centre.
Mouse::Avatar_Speed_Factors joy_speed_factor  = Mouse::medium_speed_factor;
static Uint32               last_speed_cursor = 0;    // When we last updated the mouse cursor
#if defined _WIN32
void do_cleanup_output() {
	cleanup_output("std");
}
#endif

/*
 *  Main program.
 */

#ifdef HAVE_PNG_H
#	define EXULT_IMAGE_SUFFIX "png"
#else
#	define EXULT_IMAGE_SUFFIX "pcx"
#endif    // HAVE_PNG_H

int main(int argc, char* argv[]) {
	bool needhelp    = false;
	bool showversion = false;
	int  result;
	Args parameters;

	// Use SDL_IOStream for file I/O in the main game engine for better
	// cross-platform support.  Standalone utilities continue to default
	// to the default std::fstream-based file I/O to avoid taking an SDL
	// dependency.
	U7set_istream_factory([](const char* s, std::ios_base::openmode mode) -> std::unique_ptr<std::istream> {
		auto file = std::make_unique<std::ifstream>(s, mode);
		if (file->good()) {
			return file;
		}
		return std::make_unique<SdlRwopsIstream>(s, mode);
	});
	U7set_ostream_factory([](const char* s, std::ios_base::openmode mode) -> std::unique_ptr<std::ostream> {
		auto file = std::make_unique<std::ofstream>(s, mode);
		if (file->good()) {
			return file;
		}
		return std::make_unique<SdlRwopsOstream>(s, mode);
	});
#ifdef SDL_PLATFORM_IOS
	const char* launchFlag = iOS_GetLaunchGameFlag();

	if (launchFlag) {
		// Convert to appropriate flags
		if (strcmp(launchFlag, "--bg") == 0) {
			run_bg = true;
		} else if (strcmp(launchFlag, "--si") == 0) {
			run_si = true;
		} else if (strcmp(launchFlag, "--fov") == 0) {
			run_fov = true;
		} else if (strcmp(launchFlag, "--ss") == 0) {
			run_ss = true;
		} else if (strcmp(launchFlag, "--sib") == 0) {
			run_sib = true;
		}

		// Clear the launch flag
		iOS_ClearLaunchGameFlag();
	}
#endif
	// Declare everything from the commandline that we're interested in.
	parameters.declare("-h", &needhelp, true);
	parameters.declare("--help", &needhelp, true);
	parameters.declare("/?", &needhelp, true);
	parameters.declare("/h", &needhelp, true);
	parameters.declare("--bg", &run_bg, true);
	parameters.declare("--si", &run_si, true);
	parameters.declare("--fov", &run_fov, true);
	parameters.declare("--ss", &run_ss, true);
	parameters.declare("--sib", &run_sib, true);
	parameters.declare("--nomenu", &arg_nomenu, true);
	parameters.declare("-v", &showversion, true);
	parameters.declare("--version", &showversion, true);
	parameters.declare("--game", &arg_gamename, "default");
	parameters.declare("--mod", &arg_modname, "default");
	parameters.declare("--buildmap", &arg_buildmap, -1);
	parameters.declare("--mapnum", &arg_mapnum, -1);
	parameters.declare("--nocrc", &ignore_crc, true);
	parameters.declare("-c", &arg_configfile, "");
	parameters.declare("--edit", &arg_edit_mode, true);
	parameters.declare("--write-xml", &arg_write_xml, true);
	parameters.declare("--reset-video", &arg_reset_video, true);
	parameters.declare("--verify-files", &arg_verify_files, true);
	parameters.declare("--friend-host", &arg_friend_host, true);
	parameters.declare("--friend-join", &arg_friend_join, "");
	parameters.declare("--friend-port", &arg_friend_port, 1992);
	parameters.declare("--skip-intro", &arg_skip_intro, true);    // Set by Return to Main Menu.
	parameters.declare("--installdata", &arg_installdata);
	parameters.declare("--installmod", &arg_installmod);
#if defined _WIN32
	bool portable = false;
	parameters.declare("-p", &portable, true);
#endif
	// Process the args
	parameters.process(argc, argv);
	for (int i = 0; i < argc; ++i) {
		friend_restart_args.emplace_back(argv[i]);
	}
	if (!friend_restart_args.empty()) {
		// The program by full path, in case the working folder changes.
		std::error_code   error;
		const auto        program = std::filesystem::absolute(friend_restart_args[0], error);
		if (!error && friend_restart_args[0].find('/') != std::string::npos) {
			friend_restart_args[0] = program.string();
		}
	}
	add_system_path("<alt_cfg>", arg_configfile);
#if defined _WIN32
	if (portable) {
		add_system_path("<HOME>", ".");
	}
	setup_program_paths();
	redirect_output("std");
	std::atexit(do_cleanup_output);
#endif

	if (needhelp) {
		cerr << "Usage: exult [--help|-h] [-v|--version] [-c configfile]" << endl
			 << "             [--bg|--fov|--si|--ss|--sib|--game <game>] "
				"[--mod <mod>]"
			 << endl
			 << "             [--nomenu] [--buildmap 0|1|2] [--mapnum <num>]" << endl
			 << "             [--nocrc] [--edit] [--write-xml] [--reset-video]" << endl
			 << "             [--friend-host|--friend-join <address>] [--friend-port <port>]" << endl
			 << "--help\t\tShow this information" << endl
			 << "--version\tShow version info" << endl
			 << " -c configfile\tSpecify alternate config file" << endl
			 << "--bg\t\tSkip menu and run Black Gate (prefers original game)" << endl
			 << "--fov\t\tSkip menu and run Black Gate with Forge of Virtue "
				"expansion"
			 << endl
			 << "--si\t\tSkip menu and run Serpent Isle (prefers original game)" << endl
			 << "--ss\t\tSkip menu and run Serpent Isle with Silver Seed "
				"expansion"
			 << endl
			 << "--sib\t\tSkip menu and run Serpent Isle Beta" << endl
			 << "--nomenu\tSkip BG/SI game menu" << endl
			 << "--game <game>\tSkip menu and run the game with key '<game>' "
				"in Exult.cfg"
			 << endl
			 << "--mod <mod>\tMust be used together with '--bg', '--fov', "
				"'--si', '--ss', '--sib' or"
			 << endl
			 << "\t\t'--game <game>'; runs the specified game using the mod "
				"with"
			 << endl
			 << "\t\ttitle equal to '<mod>'" << endl
			 << "--buildmap <N>\tCreate a fullsize map of the game world in "
				"u7map??."
			 << EXULT_IMAGE_SUFFIX << endl
			 << "\t\t(N=0: all roofs, 1: no level 2 roofs, 2: no roofs)" << endl
			 << "\t\tOnly valid if used together with '--bg', '--fov', '--si', "
				"'--ss', '--sib'"
			 << endl
			 << "\t\tor '--game <game>'; you may optionally specify a mod with" << endl
			 << "\t\t'--mod <mod>' (WARNING: requires big amounts of RAM, HD" << endl
			 << "\t\tspace and time!)" << endl
			 << "--mapnum <N>\tThis must be used with '--buildmap'. Selects "
				"which map"
			 << endl
			 << "\t\t(for multimap games or mods) whose map is desired" << endl
			 << "--nocrc\t\tDon't check crc's of .flx files" << endl
			 << "--verify-files\tVerifies that the files in static dir are not "
				"corrupt"
			 << endl
			 << "\t\tOnly valid if used together with '--bg', '--fov', '--si', "
				"'--ss', '--sib'"
			 << endl
			 << "\t\tor '--game <game>'; you cannot specify a mod with this "
				"flag"
			 << endl
			 << "--edit\t\tStart in map-edit mode" << endl;
#if defined _WIN32
		cerr << " -p\t\tMakes the home path the Exult directory (old Windows "
				"way)"
			 << endl;
#endif
		cerr << "--write-xml\tWrite 'patch/exultgame.xml'" << endl
			 << "--reset-video\tResets to the default video settings" << endl
			 << "--friend-host\tStart an experimental Friend Mode listen server" << endl
			 << "--friend-join <address>\tConnect to an experimental Friend Mode host" << endl
			 << "--friend-port <port>\tFriend Mode TCP port (default 1992)" << endl;

		exit(1);
	}
	const unsigned gameparam = static_cast<unsigned>(run_bg) + static_cast<unsigned>(run_si) + static_cast<unsigned>(run_fov)
							   + static_cast<unsigned>(run_ss) + static_cast<unsigned>(run_sib)
							   + static_cast<unsigned>(arg_gamename != "default");
	if (gameparam > 1) {
		cerr << "Error: You may only specify one of --bg, --fov, --si, --ss, "
				"--sib or --game!"
			 << endl;
		exit(1);
	} else if (arg_buildmap >= 0 && gameparam == 0) {
		cerr << "Error: --buildmap requires one of --bg, --fov, --si, --ss, "
				"--sib or --game!"
			 << endl;
		exit(1);
	} else if (arg_verify_files && gameparam == 0) {
		cerr << "Error: --verify-files requires one of --bg, --fov, --si, "
				"--ss, --sib or --game!"
			 << endl;
		exit(1);
	}
#ifndef HAVE_ZIP_SUPPORT
	else if (!arg_installmod.empty()) {
		cerr << "Error: --installmod unsupported in this build of Exult. Zip "
				"file support not compiled in."
			 << endl;
		exit(-1);
	} else if (!arg_installdata.empty()) {
		cerr << "Error: --installdata unsupported in this build of Exult. Zip "
				"file support not compiled in."
			 << endl;
		exit(-1);
	}
#endif

	if (arg_mapnum >= 0 && arg_buildmap < 0) {
		cerr << "Error: '--mapnum' requires '--buildmap'!" << endl;
		exit(1);
	} else if (arg_mapnum < 0) {
		arg_mapnum = 0;    // Sane default.
	}
	if (arg_friend_host && !arg_friend_join.empty()) {
		cerr << "Error: --friend-host and --friend-join cannot be used together" << endl;
		exit(1);
	}
	if (arg_friend_port < 1 || arg_friend_port > 65535) {
		cerr << "Error: --friend-port must be between 1 and 65535" << endl;
		exit(1);
	}

	// No mods in Quest of the Companions (ModManager::gather_mods).
	if (arg_modname != "default" || !arg_installmod.empty()) {
		cerr << "Quest of the Companions plays Black Gate without mods. For mods, use Exult itself." << endl;
		exit(1);
	}
	if (arg_modname != "default" && !gameparam) {
		cerr << "Error: You must also specify the game to be used!" << endl;
		exit(1);
	} else if (arg_verify_files && arg_modname != "default") {
		cerr << "Error: You cannot combine --mod with --verify-files!" << endl;
		exit(1);
	} else if (arg_verify_files && (!arg_installmod.empty() || !arg_installdata.empty())) {
		cerr << "Error: You cannot combine  --verify-files with --installmod "
				"or --installdata!"
			 << endl;
		exit(1);
	} else if (!arg_installmod.empty() && !arg_installdata.empty()) {
		cerr << "Error: You cannot combine  --installmod with --installdata!" << endl;
		exit(1);
	} else if (!arg_installmod.empty() && arg_modname != "default") {
		cerr << "Error: You cannot combine  --installmod with --mod!" << endl;
		exit(1);
	}

	if (showversion) {
		QOTC_write_version(cerr);    // Ours first, then Exult's own.
		getVersionInfo(cerr);
		return 0;
	}

	try {
		result = exult_main(argv[0]);
#ifndef __EMSCRIPTEN__
		if (friend_return_to_menu) {
			Friend_mode_restart_at_menu();
		}
#endif
	} catch (const quit_exception& /*e*/) {
		Controller_quit();    // Before the window goes: SDL_Quit reports the pads removed.
		// Your basic "shutup Valgrind" code.
		Free_text();
		fontManager.reset();
		delete gamemanager;
		delete Game_window::get_instance();
		delete game;
		Audio::Destroy();    // Deinit the sound system.
		delete config;
		SDL_QuitSubSystem(SDL_INIT_VIDEO);
		SDL_Quit();
		result = 0;
	} catch (const exult_exception& e) {
		cerr << "============================" << endl
			 << "An exception occured: " << endl
			 << e.what() << endl
			 << "errno: " << e.get_errno() << endl;
		if (e.get_errno() != 0) {
			perror("Error Description");
		}
		if (e.sourcefile()) {
			cout << "SourceFile: " << e.sourcefile() << endl;
			cout << "line: " << e.line() << endl;
		}
		cerr << "============================" << endl;

		// Verify Game Files before we exit just incase the unhandled exception
		// was caused by a bad file
		verify_files(nullptr);

		// make an emergency save
		if (gwin && gwin->get_main_actor()) {
			gwin->MakeEmergencySave();
		}
		result = e.get_errno();
	}

#ifdef __EMSCRIPTEN__
	// A page can't start a program again: it reloads itself instead, to the
	// title menu (Main Menu) or to its setup screen (Quit on the title menu).
	EM_ASM({ qotc_game_ended($0); }, friend_return_to_menu);
#endif
	return result;
}

/*
 *  Main program.
 */

int exult_main(const char* runpath) {
	string music_path;
	// output version info
	QOTC_write_version(cout);
	getVersionInfo(cout);

#ifndef _WIN32
	setup_program_paths();
#endif
	// Load font_map.txt from exult.flx and register the UTF-8 -> font
	// glyph translator used by Text_msg_file_reader.
	init_font_map();
	// Read in configuration file
	config = new Configuration;

	if (!arg_configfile.empty()) {
		config->read_abs_config_file(arg_configfile);
	} else {
		config->read_config_file(USER_CONFIGURATION_FILE);
	}

#if defined _WIN32
	// Install the crash handler after we've loaded config
	extern void WindowsInstallCrashHandler();
	WindowsInstallCrashHandler();
#endif
	// reset-video command line option
	if (arg_reset_video) {
		config->set("config/video/display/width", 1024, false);
		config->set("config/video/display/height", 768, false);
		config->set("config/video/game/width", 320, false);
		config->set("config/video/game/height", 200, false);
		config->set("config/video/scale", 2, false);
		config->set("config/video/scale_method", "point", false);
		config->set("config/video/fill_mode", "fit", false);
		config->set("config/video/fill_scaler", "point", false);
		config->set("config/video/share_video_settings", "yes", false);
		config->set("config/video/fullscreen", "no", false);
		// [SDL 3] force_bpp is set to 32 in imagewin/imagewin.cc
		// discard the config/video/force_bpp

		config->write_back();
	}
	if (config->key_exists("config/gameplay/allow_double_right_move")) {
		string str;
		config->value("config/gameplay/allow_double_right_move", str, "yes");
		if (str == "no") {
			config->value("config/gameplay/allow_right_pathfind", str, "no");
			config->set("config/gameplay/allow_right_pathfind", str, false);
		}
		config->remove("config/gameplay/allow_double_right_move", false);
	}

	// Setup virtual directories
	string data_path;
	config->value("config/disk/data_path", data_path, EXULT_DATADIR);
	setup_data_dir(data_path, runpath);

	const std::string default_music = get_system_path("<DATA>/music");
	config->value("config/disk/music_path", music_path, default_music.c_str());

	add_system_path("<MUSIC>", music_path);
	add_system_path("<STATIC>", "static");
	add_system_path("<GAMEDAT>", "gamedat");
	add_system_path("<PATCH>", "patch");
	//	add_system_path("<SAVEGAME>", "savegame");
	add_system_path("<SAVEGAME>", ".");
	add_system_path("<MODS>", "mods");

	std::cout << "Exult path settings:" << std::endl;
#if defined(MACOSX) || defined(SDL_PLATFORM_IOS)
	if (is_system_path_defined("<APP_BUNDLE_RES>")) {
		std::cout << "Bundled Data  : " << get_system_path("<BUNDLE>") << std::endl;
	}
#endif
	std::cout << "Data          : " << get_system_path("<DATA>") << std::endl;
	std::cout << "Digital music : " << get_system_path("<MUSIC>") << std::endl;
	std::cout << std::endl;

	// Check CRCs of our .flx files
	bool         crc_ok   = true;
	const char*  flexname = BUNDLE_CHECK(BUNDLE_EXULT_FLX, EXULT_FLX);
	const uint32 crc      = crc32(flexname);
	if (crc != EXULT_FLX_CRC32) {
		crc_ok = false;
		cerr << "exult.flx has a wrong checksum!" << endl;
	}
	flexname = BUNDLE_CHECK(BUNDLE_EXULT_BG_FLX, EXULT_BG_FLX);
	if (crc32(flexname) != EXULT_BG_FLX_CRC32) {
		crc_ok = false;
		cerr << "exult_bg.flx has a wrong checksum!" << endl;
	}
	flexname = BUNDLE_CHECK(BUNDLE_EXULT_SI_FLX, EXULT_SI_FLX);
	if (crc32(flexname) != EXULT_SI_FLX_CRC32) {
		crc_ok = false;
		cerr << "exult_si.flx has a wrong checksum!" << endl;
	}

	bool config_ignore_crc;
	config->value("config/disk/no_crc", config_ignore_crc);
	ignore_crc |= config_ignore_crc;

	if (!ignore_crc && !crc_ok) {
		cerr << "This usually means the file(s) mentioned above are "
			 << "from a different version" << endl
			 << "of Exult than this one. Please re-install Exult" << endl
			 << endl
			 << "(Note: if you modified the .flx files yourself, "
			 << "you can skip this check" << endl
			 << "by passing the --nocrc parameter.)" << endl;

		return 1;
	}

	// Convert from old format if needed
	const vector<string> vs = config->listkeys("config/disk/game", false);
	if (vs.empty() && config->key_exists("config/disk/u7path")) {
		// Convert from the older format
		string data_directory;
		config->value("config/disk/u7path", data_directory, "./blackgate");
		config->remove("config/disk/u7path", false);
		config->set("config/disk/game/blackgate/path", data_directory, true);
	}

	// Enable tracing of intrinsics?
	config->value("config/debug/trace/intrinsics", intrinsic_trace);

	// Enable tracing of UC-instructions?
	string uctrace;
	config->value("config/debug/trace/usecode", uctrace, "no");
	to_uppercase(uctrace);
	if (uctrace == "YES") {
		usecode_trace = 1;
	} else if (uctrace == "VERBOSE") {
		usecode_trace = 2;
	} else {
		usecode_trace = 0;
	}

	config->value("config/debug/trace/combat", combat_trace);

	// Save game compression level
	config->value("config/disk/save_compression_level", save_compression, 1);
	if (save_compression < 0 || save_compression > 2) {
		save_compression = 1;
	}
	config->set("config/disk/save_compression_level", save_compression, false);
#ifdef USECODE_DEBUGGER
	// Enable usecode debugger
	config->value("config/debug/debugger/enable", usecode_debugging);
	initialise_usecode_debugger();
#endif

#if (defined(USECODE_DEBUGGER) && defined(XWIN))
	signal(SIGUSR1, SIG_IGN);
#endif

	cheat.init();

#ifdef SDL_PLATFORM_IOS
	iOS_SetupQuickActions();
	touchui = new TouchUI_iOS();
#elif defined(ANDROID)
	touchui = new TouchUI_Android();
#endif
	Init();    // Create main window.

	cheat.finish_init();
	cheat.set_map_editor(arg_edit_mode);    // Start in map-edit mode?
	if (arg_write_xml) {
		game->write_game_xml();
	}

	Mouse mouse(gwin);
	Mouse::mouse()->set_shape(Mouse::hand);

	const int result = Play();    // start game

#ifdef USE_EXULTSTUDIO
	// Currently, leaving the game results in destruction of the window.
	//  Maybe sometime in the future, there is an option like "return to
	//  main menu and select another scenario". Becaule DnD isn't registered
	//  until you really enter the game, we remove it here to prevent possible
	//  bugs invilved with registering DnD a second time over an old variable.
	Server_close();
#endif

	return result;
}

namespace ExultIcon {
#include "exulticon.h"
}

static void SetIcon() {
#ifndef MACOSX    // Don't set icon on OS X; the external icon is *much* nicer
	SDL_Color iconpal[256];
	for (int i = 0; i < 256; ++i) {
		iconpal[i].r = ExultIcon::header_data_cmap[i][0];
		iconpal[i].g = ExultIcon::header_data_cmap[i][1];
		iconpal[i].b = ExultIcon::header_data_cmap[i][2];
	}
	SDL_Surface* iconsurface = SDL_CreateSurface(ExultIcon::width, ExultIcon::height, SDL_GetPixelFormatForMasks(32, 0, 0, 0, 0));
	if (iconsurface == nullptr) {
		cout << "Error creating icon surface: " << SDL_GetError() << std::endl;
		return;
	}
	const SDL_PixelFormatDetails* iconsurface_format  = SDL_GetPixelFormatDetails(iconsurface->format);
	SDL_Palette*                  iconsurface_palette = SDL_GetSurfacePalette(iconsurface);
	for (int y = 0; y < static_cast<int>(ExultIcon::height); ++y) {
		for (int x = 0; x < static_cast<int>(ExultIcon::width); ++x) {
			const int    idx = ExultIcon::header_data[(y * ExultIcon::height) + x];
			const Uint32 pix = SDL_MapRGB(iconsurface_format, iconsurface_palette, iconpal[idx].r, iconpal[idx].g, iconpal[idx].b);
			const SDL_Rect destRect = {x, y, 1, 1};
			SDL_FillSurfaceRect(iconsurface, &destRect, pix);
		}
	}
	SDL_SetSurfaceColorKey(
			iconsurface, true, SDL_MapRGB(iconsurface_format, iconsurface_palette, iconpal[0].r, iconpal[0].g, iconpal[0].b));
	SDL_SetWindowIcon(gwin->get_win()->get_screen_window(), iconsurface);
	SDL_DestroySurface(iconsurface);
#endif
}


// R (and the pad's L3): keys run, or walk.  Each machine's own, kept in the
// config.
static void Friend_mode_toggle_running() {
	Friend_running = !Friend_running;
	config->set("config/gameplay/running", Friend_running ? "yes" : "no", true);
	Friend_mode_notice(Qotc_msg(Friend_running ? qm::running : qm::walking), "pace");
}

// The open windows (packs, paperdolls, chests, stats...), oldest first: not
// the HUD's, persistent or modal ones.
static std::vector<Gump*> Friend_open_windows() {
	std::vector<Gump*> windows;
	for (Gump* gump : *gwin->get_gump_man()) {
		if (gump && !gump->is_persistent() && !gump->is_hud() && !gump->is_modal()) {
			windows.push_back(gump);
		}
	}
	return windows;
}

// A window's name for the notices: "Iolo" (a paperdoll), "Iolo's backpack",
// "chest".
static std::string Friend_window_name(Gump* gump) {
	Container_game_object* box = gump->get_container();
	if (!box) {
		return Qotc_msg(qm::window);
	}
	if (Actor* actor = box->as_actor()) {
		return Friend_target_name(actor);
	}
	Game_object* outer  = box->get_outermost();
	Actor*       holder = outer && outer != box ? outer->as_actor() : nullptr;
	return holder ? Qotc_msg(qm::whose_window, {Friend_target_name(holder), Friend_thing_name(box)}) : Friend_thing_name(box);
}

// Each frame: a container in someone's inventory that just opened (by key,
// pad or click) says whose it is at the top, "Iolo's backpack", since
// their windows look alike (2026-10-26).
static void Friend_mode_name_new_windows() {
	static std::vector<Gump*> known;
	const std::vector<Gump*> windows = Friend_open_windows();
	Gump*                    opened  = nullptr;
	for (Gump* gump : windows) {
		if (std::find(known.begin(), known.end(), gump) == known.end() && gump->is_inventory_container()) {
			opened = gump;
		}
	}
	known = windows;
	if (opened) {
		Friend_mode_context_line(Friend_window_name(opened));
	}
}

// Controller support (Share / View tapped): the oldest open window comes to
// the front, as a click on it does, so tapping goes round them all; its
// name shows at the top, and the Target System picks its first thing (R1 /
// E go on from there).
static void Friend_mode_next_window() {
	const std::vector<Gump*> windows = Friend_open_windows();
	if (windows.empty()) {
		return;    // Nothing to do, nothing to say.
	}
	Gump* window = windows.front();
	if (windows.size() > 1) {
		Gump_manager* gumps = gwin->get_gump_man();
		gumps->remove_gump(window);
		gumps->add_gump(window);
		gwin->set_all_dirty();
	}
	const std::vector<Game_object*> inside = Friend_window_reading_order(window);
	if (!inside.empty()) {
		Friend_mode_pick_thing(inside.front(), true);
	}
	Friend_mode_target_notice(Friend_window_name(window));
}

// Controller support (Options / Menu held): the open windows laid out side
// by side so none overlaps: paperdolls first, then the rest, each in the
// order opened, in rows from the top left, above the faces and the skill
// bar.  What doesn't fit cascades from the top left.  Which is in front
// doesn't change.
static void Friend_mode_arrange_windows() {
	std::vector<Gump*> windows = Friend_open_windows();
	if (windows.empty()) {
		return;
	}
	std::stable_partition(windows.begin(), windows.end(), [](Gump* gump) {
		return gump->get_container() && gump->get_container()->as_actor();
	});
	// Inside what's on screen (with the fill modes the game view can reach
	// past it: Gump::isOffscreen's area), a little in from the edges.
	Image_window* iwin   = gwin->get_win();
	constexpr int margin = 16;    // From the screen's edges.
	constexpr int gap    = 8;     // Between windows.
	const int     left   = std::max(0, iwin->get_start_x()) + margin;
	const int     top    = std::max(0, iwin->get_start_y()) + margin;
	const int     right  = std::min(gwin->get_width(), iwin->get_start_x() + iwin->get_full_width()) - margin;
	int bottom = std::min(gwin->get_height(), iwin->get_start_y() + iwin->get_full_height()) - margin;
	bottom     = std::min(bottom, Friend_hud_bottom_y() - margin);
	if (bottom <= top + 40) {
		bottom = gwin->get_height() - margin;
	}
	int x = left;
	int y = top;
	int       row      = 0;    // The tallest in this row.
	int       overflow = 0;
	for (Gump* gump : windows) {
		const TileRect rect = gump->get_rect();
		const int      dx   = rect.x - gump->get_x();    // The window's box against its position.
		const int      dy   = rect.y - gump->get_y();
		if (x > left && x + rect.w > right) {    // Next row.
			x = left;
			y += row + gap;
			row = 0;
		}
		int px = x;
		int py = y;
		if (y + rect.h > bottom) {    // No room left: cascade.
			px = left + overflow * 14;
			py = top + overflow * 14;
			++overflow;
		} else {
			x += rect.w + gap;
			row = std::max(row, rect.h);
		}
		gump->set_pos(px - dx, py - dy);
	}
	gwin->set_all_dirty();
	Friend_mode_target_notice(Qotc_msg(qm::windows_arranged));
}

// The item menu (controller-plan.md, "Items and equipment"; Cross held on
// the pad, Ctrl+Space): what can be done with the pick, the entries that
// apply only.
//
// Give to...: a party member's pack (anyone's for the host and single
// player; a guest gives only its own).  Within reach, or "Too far away";
// how many of a stack.
static void Friend_mode_give(Game_object* obj) {
	Actor*              own    = gwin->get_controlled_actor();
	Game_object*        outer  = obj->get_outermost();
	Actor*              holder = outer ? outer->as_actor() : nullptr;
	std::vector<Actor*> members;
	std::vector<std::string> names;
	for (int i = 0; i <= gwin->get_party_man()->get_count(); ++i) {
		Actor* who = Friend_party_member(i);
		if (who && who != holder && !who->is_dead()) {
			members.push_back(who);
			names.push_back(Friend_target_name(who));
		}
	}
	const int chosen = Controller_choose(Qotc_msg(qm::give_what_to, Friend_thing_name(obj)), names);
	if (chosen < 0) {
		return;
	}
	Actor* to = members[chosen];
	if (!cheat.in_hack_mover() && !Fast_pathfinder_client::is_grabable(own, to)) {
		Friend_mode_target_notice(Qotc_msg(qm::too_far));
		return;
	}
	Container_game_object* pack = Friend_pack_of(to);
	if (pack == to) {
		Friend_mode_target_notice(Qotc_msg(qm::has_no_backpack, Friend_target_name(to)));
		return;
	}
	const int   count = Friend_how_many(obj, true);
	const std::string name = count < obj->get_quantity() ? Friend_count_of(count, obj)
														   : Friend_thing_name(obj);
	if (count <= 0) {
		return;
	}
	if (gwin->move_object(obj, gwin->get_gump_man()->find_gump(obj), pack, -1, count)) {
		Friend_mode_target_notice(Qotc_msg(qm::gave, {name, Friend_target_name(to)}));
	} else {
		Friend_mode_target_notice(Qotc_msg(qm::no_room));
	}
}

// The same item's other ones in its window (2026-11-14: Give all, Drop all):
// same shape and frame, in the same container, not 'obj'.
static std::vector<Game_object*> Friend_same_items(Game_object* obj) {
	std::vector<Game_object*> found;
	Container_game_object*    owner = obj->get_owner();
	if (!owner) {
		return found;
	}
	Object_iterator next(owner->get_objects());
	while (Game_object* each = next.get_next()) {
		if (each != obj && each->get_shapenum() == obj->get_shapenum() && each->get_framenum() == obj->get_framenum()
			&& each->is_dragable()) {
			found.push_back(each);
		}
	}
	return found;
}

// Give all: 'obj' and its like to one party member's pack, asked once (a
// guest only its own).
static void Friend_mode_give_all(Game_object* obj, const std::vector<Game_object*>& more) {
	Actor*              own    = gwin->get_controlled_actor();
	Actor*              holder = obj->get_outermost()->as_actor();
	std::vector<Actor*> members;
	std::vector<std::string> names;
	for (int i = 0; i <= gwin->get_party_man()->get_count(); ++i) {
		Actor* who = Friend_party_member(i);
		if (who && who != holder && !who->is_dead()) {
			members.push_back(who);
			names.push_back(Friend_target_name(who));
		}
	}
	int total = obj->get_quantity();
	for (Game_object* each : more) {
		total += each->get_quantity();
	}
	const std::string what   = Friend_count_name(total, obj);
	const int         chosen = Controller_choose(Qotc_msg(qm::give_what_to, what), names);
	if (chosen < 0) {
		return;
	}
	Actor* to = members[chosen];
	if (!cheat.in_hack_mover() && !Fast_pathfinder_client::is_grabable(own, to)) {
		Friend_mode_target_notice(Qotc_msg(qm::too_far));
		return;
	}
	Container_game_object* pack = Friend_pack_of(to);
	if (pack == to) {
		Friend_mode_target_notice(Qotc_msg(qm::has_no_backpack, Friend_target_name(to)));
		return;
	}
	std::vector<Game_object_shared> items{obj->shared_from_this()};
	for (Game_object* each : more) {
		items.push_back(each->shared_from_this());
	}
	int given = 0;
	for (const Game_object_shared& item : items) {
		if (item->get_owner()
			&& gwin->move_object(item.get(), gwin->get_gump_man()->find_gump(item.get()), pack, -1, item->get_quantity())) {
			++given;
		}
	}
	Friend_mode_target_notice(given == static_cast<int>(items.size()) ? Qotc_msg(qm::gave, {what, Friend_target_name(to)})
							  : given ? Qotc_msg(qm::gave_some, Friend_target_name(to))
									  : Qotc_msg(qm::no_room));
}

static std::vector<Friend_menu_choice> Friend_inventory_actions(Actor* own, const Game_object_shared& thing) {
	std::vector<Friend_menu_choice> acts;
	Game_object* obj = thing.get();
	if (!own || !obj) {
		return acts;
	}
	const bool in_window = friend_object_in_window;
	const bool mine      = obj->get_outermost() == own;
	const bool guest     = Friend_mode_is_guest();
	Actor*     member    = mine || guest ? nullptr : Friend_window_member(own, obj, in_window);
	if (!mine && !member) {
		return acts;
	}
	Actor* wearer = mine ? own : member;
	auto   window = [thing]() {
        return friend_object_in_window ? gwin->get_gump_man()->find_gump(thing.get()) : nullptr;
	};
	auto use = [thing]() {
		gwin->double_clicked_object(thing.get(), true);
	};
	// Its own action.
	const Friend_tool* tool = mine ? Friend_tool_for(obj) : nullptr;
	if (Friend_is_readable(obj)) {
		acts.push_back({Friend_read_word(obj), use});
	} else if (tool && tool->craft) {
		acts.push_back({Qotc_msg(tool->use), [thing]() {
							Friend_mode_use_tool_on(thing.get());    // Cloth: the shears.
						}});
	} else if (GAME_BG && obj->get_shapenum() == 863 && obj->get_framenum() == 0) {
		acts.push_back({Qotc_msg(qm::pour_flour), use});
	} else if (Friend_is_keyring(obj)) {
		Friend_keyring_actions(acts, wearer, thing);
	} else if (obj->as_container()) {
		acts.push_back({Qotc_msg(qm::open), use});
	} else if (mine ? obj->usecode_exists() : Friend_window_use(member, obj)) {
		acts.push_back({Friend_use_word(obj), use});
		// Something worn with a use of its own (a torch: Light) is readied
		// too (2026-11-25: torches had no Ready); a wand not in hand, first.
		if (Friend_is_wearable(wearer, obj) || Friend_is_hand_light(obj)) {
			const Friend_menu_choice ready{wearer->find_readied(obj) >= 0 ? Qotc_msg(qm::put_away) : Qotc_msg(qm::ready),
					[thing, wearer, window]() {
						Friend_mode_equip(wearer, thing.get(), window());
					}};
			if (Friend_ready_first(wearer, obj)) {
				acts.insert(acts.begin() + static_cast<long>(acts.size()) - 1, ready);
			} else {
				acts.push_back(ready);
			}
		}
	} else if (Friend_is_wearable(wearer, obj)) {
		acts.push_back({wearer->find_readied(obj) >= 0 ? Qotc_msg(qm::put_away) : Qotc_msg(qm::ready), [thing, wearer, window]() {
							Friend_mode_equip(wearer, thing.get(), window());
						}});
	}
	// A key, with a keyring in the party (a guest: its own): onto the ring.
	if (GAME_BG && obj->get_shapenum() == friend_key_shape) {
		if (Game_object* ring = Friend_lock_tool(own, friend_keyring_shape, c_any_qual)) {
			const Game_object_shared ring_shared = ring->shared_from_this();
			acts.push_back({Qotc_msg(qm::add_to_keyring), [thing, ring_shared]() {
								if (Friend_mode_is_guest()) {
									Friend_keyring_request(friend_keyring_add_one, ring_shared.get(), thing.get());
								} else if (Friend_keyring_add(thing.get(), true)) {
									Friend_mode_target_notice(Qotc_msg(qm::added_to_keyring));
								}
							}});
		}
	}
	if (!obj->is_dragable()) {
		return acts;
	}
	// Drop, then the rest (staying in place in the window after a drop).
	auto drop = [thing, in_window](int count, const std::vector<Game_object*>& more) {
		Game_object* item  = thing.get();
		const int    index = in_window ? Friend_window_index(item) : 0;
		if (count > 0 && Friend_mode_drop_where(item, count, more) && in_window && friend_object_in_window) {
			Friend_mode_pick_next_in_window(index);
		}
	};
	acts.push_back({Qotc_msg(qm::drop), [thing, drop]() {
						drop(thing->get_quantity(), {});
					}});
	if (obj->get_quantity() > 1) {
		// Some of it: put away from a worn stack, else dropped.
		acts.push_back({Qotc_msg(qm::split), [thing, wearer, window, drop]() {
							if (wearer->find_readied(thing.get()) >= 0) {
								Friend_mode_put_some_away(wearer, thing.get(), window());
							} else {
								drop(Friend_how_many(thing.get(), true), {});
							}
						}});
	}
	if (mine || !guest) {    // A guest gives its own (2026-11-19).
		acts.push_back({Qotc_msg(qm::give), [thing]() {
							Friend_mode_give(thing.get());
						}});
	}
	if (in_window) {
		const std::vector<Game_object*> same = Friend_same_items(obj);
		if (!same.empty()) {
			int total = obj->get_quantity();
			std::vector<Game_object_weak> others;
			for (Game_object* each : same) {
				total += each->get_quantity();
				others.push_back(weak_from_obj(each));
			}
			auto still = [others]() {
				std::vector<Game_object*> left;
				for (const Game_object_weak& each : others) {
					if (const Game_object_shared item = each.lock()) {
						left.push_back(item.get());
					}
				}
				return left;
			};
			const std::string all = std::to_string(total);
			acts.push_back({Qotc_msg(qm::drop_all, all), [thing, still, drop]() {
								drop(thing->get_quantity(), still());
							}});
			if (mine || !guest) {
				acts.push_back({Qotc_msg(qm::give_all, all), [thing, still]() {
									Friend_mode_give_all(thing.get(), still());
								}});
			}
		}
	}
	return acts;
}

// The item menu's entries for 'thing', the pick.
static std::vector<Friend_menu_choice> Friend_item_menu_choices(Actor* own, const Game_object_shared& thing) {
	if (std::vector<Friend_menu_choice> acts = Friend_inventory_actions(own, thing); !acts.empty()) {
		return acts;    // The party's packs: every action, in the hint's order.
	}
	Game_object* obj    = thing.get();
	Game_object* outer  = obj->get_outermost();
	Actor*       holder = outer ? outer->as_actor() : nullptr;
	const bool   party  = holder && (holder == gwin->get_main_actor() || holder->is_in_party());
	const bool   guest  = Friend_mode_is_guest();
	std::vector<Friend_menu_choice> choices;
	// What Space would do, by its hint ("Ready (Space)  Take (Shift+Space)").
	// (Its action, not cut from the line's words: "Locked" before it is no
	// choice, and a translation words the line its own way.)
	Friend_hint_parts parts;
	Friend_space_hint_line(parts);
	const std::string first = parts.space;
	if (!first.empty()) {
		choices.push_back({first, []() {
							   Friend_mode_space(false, false);
						   }});
	}
	// Take, when Space reads, opens or uses it instead: as Alt+Space (in a
	// party member's window, Shift+Space).  Not one's own.
	const std::string take = Friend_is_theft(obj) ? Qotc_msg(qm::steal) : Qotc_msg(qm::take);
	if (first != take && obj->is_dragable() && outer != own && !party) {    // The party's: Give (2026-11-14).
		const bool member = Friend_window_member(own, obj, friend_object_in_window) != nullptr;
		choices.push_back({take, [member]() {
							   Friend_mode_space(member, !member);
						   }});
	}
	if (party && (!guest || outer == own) && obj->is_dragable()) {
		choices.push_back({Qotc_msg(qm::give_to), [thing]() {
							   Friend_mode_give(thing.get());
						   }});
	}
	if (obj->get_quantity() > 1 && (!party || outer == own)) {    // Not between party members.
		choices.push_back({Qotc_msg(qm::split), []() {
							   Friend_mode_space(false, true);    // As Alt+Space: how many.
						   }});
	}
	if (party && obj->is_dragable()) {
		choices.push_back({Qotc_msg(qm::drop), [thing]() {
							   Game_object* item = thing.get();
							   Friend_mode_drop_where(item, item->get_quantity());
						   }});
	}
	// More of the very same item in this window (2026-11-14): all at once.
	if (party && obj->is_dragable() && friend_object_in_window) {
		const std::vector<Game_object*> same = Friend_same_items(obj);
		if (!same.empty()) {
			int total = obj->get_quantity();
			for (Game_object* each : same) {
				total += each->get_quantity();
			}
			const std::string all = std::to_string(total);
			std::vector<Game_object_weak> others;
			for (Game_object* each : same) {
				others.push_back(weak_from_obj(each));
			}
			auto still = [others]() {
				std::vector<Game_object*> left;
				for (const Game_object_weak& each : others) {
					if (const Game_object_shared item = each.lock()) {
						left.push_back(item.get());
					}
				}
				return left;
			};
			if (!guest || outer == own) {
				choices.push_back({Qotc_msg(qm::give_all, all), [thing, still]() {
									   Friend_mode_give_all(thing.get(), still());
								   }});
			}
			choices.push_back({Qotc_msg(qm::drop_all, all), [thing, still]() {
								   Game_object* item = thing.get();
								   Friend_mode_drop_where(item, item->get_quantity(), still());
							   }});
		}
	}
	// Once each (2026-11-14: a cup in one's pack, which Space drops, said
	// Drop twice).
	std::vector<Friend_menu_choice> once;
	for (auto& choice : choices) {
		if (std::none_of(once.begin(), once.end(), [&choice](const Friend_menu_choice& seen) {
				return seen.label == choice.label;
			})) {
			once.push_back(std::move(choice));
		}
	}
	return once;
}

static std::vector<std::string> Friend_item_menu_labels() {
	Actor*                   own   = gwin->get_controlled_actor();
	const Game_object_shared thing = friend_object_target.lock();
	std::vector<std::string> labels;
	if (own && thing) {
		for (const auto& choice : Friend_item_menu_choices(own, thing)) {
			labels.push_back(choice.label);
		}
	}
	return labels;
}

static void Friend_mode_item_menu() {
	Actor*                   own   = gwin->get_controlled_actor();
	const Game_object_shared thing = friend_object_target.lock();
	if (!own || !thing) {
		Friend_mode_target_notice(Qotc_msg(qm::pick_first));
		return;
	}
	const std::vector<Friend_menu_choice> choices = Friend_item_menu_choices(own, thing);
	std::vector<std::string>              labels;
	for (const auto& choice : choices) {
		labels.push_back(choice.label);
	}
	const int chosen = Controller_choose(Friend_thing_name(thing.get()), labels);
	if (chosen >= 0 && friend_object_target.lock() == thing) {
		choices[chosen].run();
	}
}

// Controller support: the radial menus' entries (controller-plan.md, step
// 6).  Skills: the bar's slots as it shows them (a companion's skills, or
// the Avatar's spells).
static std::vector<Controller_ring_entry> Controller_skill_entries() {
	// The Avatar's spells (the bar shows them while playing the Avatar) and
	// names chosen in the options: text; parchment icons carry their own
	// tile: no plate; colour icons sit on a plate.
	const bool spells = gwin->get_controlled_actor() == gwin->get_main_actor() && !Friend_mode_is_guest();
	const Controller_ring_look look
			= spells || Friend_class_icon_style == friend_icons_names ? Controller_ring_look::text
			  : Friend_class_icon_style == friend_icons_parchment     ? Controller_ring_look::bare
																	  : Controller_ring_look::plate;
	std::vector<Controller_ring_entry> entries;
	for (int i = 0; i < 8; ++i) {
		std::string name;
		int         seconds = 0;
		bool        usable  = false;
		if (!Friend_class_slot_info(i, name, seconds, usable)) {
			break;
		}
		Controller_ring_entry entry;
		entry.name   = name;
		entry.corner = seconds > 0 ? std::to_string(seconds) : std::string();
		entry.paint  = [i](Image_buffer8* buf, int cx, int cy) {
			Friend_class_paint_slot(i, buf, cx, cy);
		};
		// Used even when it can't be (the picture is dimmed): the bar says why.
		entry.use = [i]() {
			Friend_class_use_slot(i);
		};
		entry.look = look;
		entries.push_back(std::move(entry));
	}
	return entries;
}

// A shape's frame as a ring picture, centred.
static std::function<void(Image_buffer8*, int, int)> Controller_shape_picture(int shape, int frame, ShapeFile file) {
	return [shape, frame, file](Image_buffer8* buf, int cx, int cy) {
		ShapeID      id(shape, frame, file);
		Shape_frame* picture = id.get_shape();
		if (picture) {
			picture->paint_rle(buf, cx - picture->get_width() / 2 + picture->get_xleft(),
							   cy - picture->get_height() / 2 + picture->get_yabove());
		}
	};
}

// The shortcut bar's picture for its slot (the game's own icons).
static std::function<void(Image_buffer8*, int, int)> Controller_bar_picture(int slot) {
	const Shortcutbar_icon_info* icon = Gump_info::get_shortcutbar_icon(slot);
	if (!icon || !icon->normal.valid) {
		return {};
	}
	return Controller_shape_picture(icon->normal.shape, icon->normal.frame, icon->normal.get_shapefile());
}

// Eat (F, the ring; 2026-11-14): a list of the party's food and drink by
// kind, with how many ("Bread (3)"); one kind goes straight on.  The host
// then gets the food's own crosshair (who eats); a guest's companion eats it
// itself (Friend_mode_party_food lets it take any party member's).  False
// with none.
bool Friend_mode_choose_food() {
	if (!GAME_BG) {
		return gwin->activate_item(377) || gwin->activate_item(616);
	}
	Actor* own = gwin->get_controlled_actor();
	if (!own) {
		own = gwin->get_main_actor();
	}
	// One line per name (2026-12-12: frames that share a name, as the
	// bottles do, each had a line of their own).
	struct Kind {
		std::string  name;     // For one of it.
		Game_object* obj;      // One to eat: one's own first.
		int          total;
	};
	std::vector<Kind>                         kinds;
	std::map<std::pair<int, int>, std::string> food_names;    // By shape and frame.
	auto                                      name_of = [&food_names](Game_object* obj) {
        const std::pair<int, int> key(obj->get_shapenum(), obj->get_framenum());
        auto                      found = food_names.find(key);
        if (found == food_names.end()) {
            const Game_object_shared one = gwin->get_map()->create_ireg_object(key.first, key.second);
            std::string              name = one ? one->get_name() : std::string();
            if (name.empty()) {
                name = Friend_thing_name(obj);
            }
            found = food_names.emplace(key, name).first;
        }
        return found->second;
	};
	auto add = [&](Actor* who) {
		if (!who || who->is_dead()) {
			return;
		}
		for (const int shape : {377, 616}) {
			Game_object_vector found;
			who->get_objects(found, shape, c_any_qual, c_any_framenum);
			for (Game_object* each : found) {
				const std::string name = name_of(each);
				auto              kind = std::find_if(kinds.begin(), kinds.end(), [&name](const Kind& k) {
                    return k.name == name;
                });
				if (kind == kinds.end()) {
					kinds.push_back({name, each, each->get_quantity()});
				} else {
					kind->total += each->get_quantity();
				}
			}
		}
	};
	add(own);
	for (int i = 0; i <= gwin->get_party_man()->get_count(); ++i) {
		Actor* who = Friend_party_member(i);
		if (who != own) {
			add(who);
		}
	}
	if (kinds.empty()) {
		return false;
	}
	std::size_t chosen = 0;
	if (kinds.size() > 1) {
		std::vector<std::string> labels;
		for (const Kind& kind : kinds) {
			labels.push_back(kind.name + " (" + std::to_string(kind.total) + ")");
		}
		const int picked = Controller_choose(Qotc_msg(qm::eat_what), labels);
		if (picked < 0) {
			return true;    // There is food; the player changed their mind.
		}
		chosen = static_cast<std::size_t>(picked);
	}
	Game_object* food = kinds[chosen].obj;
	if (Friend_mode_is_guest()) {
		return Friend_mode_guest_activate(food);    // A guest feeds its own companion.
	}
	// Who eats (2026-11-14: a list like Give's, not the crosshair), Auto
	// first: the hungriest, as the ring's Eat did.
	std::vector<Actor*>      eaters;
	std::vector<std::string> names{Qotc_msg(qm::auto_hungriest)};
	Actor*                   hungriest = nullptr;
	int                      least     = 0;
	for (int i = 0; i <= gwin->get_party_man()->get_count(); ++i) {
		Actor* who = Friend_party_member(i);
		if (!who || who->is_dead() || who->get_info().does_not_eat()) {
			continue;
		}
		eaters.push_back(who);
		names.push_back(Friend_target_name(who));
		const int level = who->get_property(static_cast<int>(Actor::food_level));
		if (!hungriest || level < least) {
			hungriest = who;
			least     = level;
		}
	}
	if (!hungriest) {
		return true;
	}
	const int picked = Controller_choose(Qotc_msg(qm::feed_to, Friend_thing_name(food)), names);
	if (picked < 0) {
		return true;
	}
	Actor* eater = picked == 0 ? hungriest : eaters[picked - 1];
	Usecode_machine* usecode = gwin->get_usecode();
	Game_object*     old_target;
	Tile_coord*      old_tile;
	usecode->save_intercept(old_target, old_tile);
	usecode->intercept_click_on_item(eater);    // The food's "on whom?" answered.
	food->activate();
	usecode->restore_intercept(old_target, old_tile);
	return true;
}

// Utilities: always the same order, so it becomes muscle memory.  An entry
// the party has nothing for is dimmed (no watch, no spellbook...).
static std::vector<Controller_ring_entry> Controller_utility_entries() {
	auto action = [](const char* name) {
		return [name]() {
			keybinder->DoActionByName(name, 0, true);
		};
	};
	auto item = [](int shape, int frame) {
		return [shape, frame]() {
			gwin->activate_item(shape, frame);
		};
	};
	auto has = [](int shape, int frame = c_any_framenum) {
		return is_party_item(shape, frame) != nullptr;
	};
	// Used on the Target System's pick (E), with no crosshair: the item's
	// "on what?" answered with it.
	auto on_pick = [](int shape) {
		return [shape]() {
			Game_object* pick = Friend_mode_object_target();
			if (!pick) {
				Friend_mode_target_notice(Qotc_msg(qm::select_first));
				return;
			}
			Usecode_machine* usecode = gwin->get_usecode();
			Game_object*     old_target;
			Tile_coord*      old_tile;
			usecode->save_intercept(old_target, old_tile);
			usecode->intercept_click_on_item(pick);
			gwin->activate_item(shape);
			usecode->restore_intercept(old_target, old_tile);
		};
	};
	// Unavailable: say why, at the top, where the pick's line shows.
	auto or_say = [](bool available, unsigned why, std::function<void()> use) {
		return [available, why, use]() {
			if (available) {
				use();
			} else {
				Friend_mode_target_notice(Qotc_msg(why));
			}
		};
	};
	std::vector<Controller_ring_entry> entries;
	const bool food = has(377) || has(616);
	entries.push_back({Qotc_msg(qm::ring_eat), Controller_bar_picture(8), {}, food, or_say(food, qm::no_food, []() {
						   Friend_mode_choose_food();
					   })});
	// The watch: anyone's in the party (a guest's runs on its own copy, as
	// the abacus below; 2026-11-08: a guest's ring found Shamino's watch but
	// used only its own companion's).
	entries.push_back({Qotc_msg(qm::ring_watch), Controller_shape_picture(159, 0, SF_SHAPES_VGA), {}, has(159),
					   or_say(has(159), qm::no_watch, []() {
						   Game_object* found = is_party_item(159);
						   if (!found) {
							   return;
						   }
						   if (Friend_mode_is_guest()) {
							   Friend_mode_guest_activate(found);
						   } else {
							   found->activate();
						   }
					   })});
	entries.push_back({Qotc_msg(qm::ring_map), Controller_bar_picture(2), {}, has(178, 0), or_say(has(178, 0), qm::no_map, item(178, 0))});
	entries.push_back({Qotc_msg(qm::ring_journal), Controller_bar_picture(6), {}, true, action("NOTEBOOK")});
	entries.push_back({Qotc_msg(qm::ring_lockpick), Controller_shape_picture(627, 7, SF_SHAPES_VGA), {}, has(627),
					   or_say(has(627), qm::no_lockpick, on_pick(627))});
	// Keys, or the keyring (whose keys Try_keys_on uses too).
	const bool keys = has(641) || (GAME_BG && has(1100));
	entries.push_back({Qotc_msg(qm::ring_keys), Controller_bar_picture(5), {}, keys, or_say(keys, qm::no_keys, []() {
						   Game_object* pick = Friend_mode_object_target();
						   if (!pick) {
							   Friend_mode_target_notice(Qotc_msg(qm::select_first));
						   } else if (!Try_keys_on(pick)) {
							   Friend_mode_target_notice(Qotc_msg(qm::no_key_fits));
						   }
					   })});
	// The abacus (desk items, frame 11) says the party's gold, whoever in
	// the party carries it (2026-11-01).  A guest runs it on its own copy.
	const bool abacus = has(675, 11);
	entries.push_back({Qotc_msg(qm::ring_abacus), Controller_shape_picture(675, 11, SF_SHAPES_VGA), {}, abacus,
					   or_say(abacus, qm::no_abacus, []() {
						   Game_object* found = is_party_item(675, 11);
						   if (!found) {
							   return;
						   }
						   if (Friend_mode_is_guest()) {
							   Friend_mode_guest_activate(found);
						   } else {
							   found->activate();
						   }
					   })});
	// The party's order (its formation), the host's or one's alone.
	if (!Friend_mode_is_guest()) {
		entries.push_back({Qotc_msg(qm::ring_party_order), {}, {}, true, []() {
							   Friend_party_order_start();
						   }});
	}
	// (Hold / Follow isn't here: D-pad up held does it.)  The spellbook is
	// the Avatar's only: dimmed while leading a companion, left out on a
	// guest (2026-11-01).
	if (!Friend_mode_is_guest()) {
		const bool avatar   = gwin->get_controlled_actor() == gwin->get_main_actor();
		const bool can_cast = avatar && has(761);
		entries.push_back({Qotc_msg(qm::ring_spellbook), Controller_bar_picture(3), {}, can_cast,
						   or_say(can_cast, avatar ? qm::no_spellbook : qm::avatar_only, item(761, c_any_framenum))});
	}
	return entries;
}

// Controller support: the Avatar's spellbook, open and in front (it has the
// keys), while playing the Avatar; else null.  It's the Avatar's only.
static Spellbook_gump* Controller_open_spellbook() {
	if (gwin->get_controlled_actor() != gwin->get_main_actor()) {
		return nullptr;
	}
	return dynamic_cast<Spellbook_gump*>(gwin->get_gump_man()->get_kbd_focus());
}

// The pad in the open spellbook: the D-pad moves the bookmark (its arrow
// keys), LB / RB turn the circles (Page Up / Down), Cross casts the
// bookmarked spell aimed at the Target System's pick, closing the book as
// a cast from it does.  (Circle closes it as any window; Square held puts
// the spell on a slot.)
static bool Controller_spellbook_key(SDL_Keycode key, bool down) {
	Spellbook_gump* book = Controller_open_spellbook();
	if (!book || friend_chat_active) {
		return false;
	}
	if (!down) {
		return true;
	}
	if (key == SDLK_SPACE) {
		const int spell = book->bookmarked_spell();
		if (spell < 0) {
			Friend_mode_target_notice(Qotc_msg(qm::choose_spell_first));
			return true;
		}
		gwin->get_gump_man()->close_gump(book);
		gwin->set_all_dirty();
		Friend_class_cast_spell(spell);
		return true;
	}
	SDL_Event press{};
	press.type         = SDL_EVENT_KEY_DOWN;
	press.key.key      = key;
	press.key.scancode = SDL_GetScancodeFromKey(key, nullptr);
	press.key.down     = true;
	book->handle_kbd_event(&press);
	gwin->set_all_dirty();
	return true;
}

// Friend Mode: the party's order (its formation) from the keyboard or the
// pad; the mouse drags faces on the bar (drag.cc).  A ring on the faces
// bar moves along them; picked up, the companion moves with it, the others
// shifting over.  The host's, or one playing alone; guests get the host's.
static bool friend_ordering   = false;
static int  friend_order_from = -1;    // Where the one picked up was.

static bool Friend_party_ordering() {
	return friend_ordering;
}

// Looked up each time: a translation can change while the game runs.
static std::string Friend_order_title() {
	return Qotc_msg(qm::formation);
}

// The context hint: what the keys (or the pad's buttons) do now.
static void Friend_party_order_lines() {
	std::string keys;
	if (Controller_last_input_is_pad()) {
		std::string south = Controller_label(Controller_action::target_act, nullptr);
		std::string east  = Controller_label(Controller_action::close_window, nullptr);
		south             = south.empty() ? std::string(Qotc_msg(qm::pad_south)) : south;
		east              = east.empty() ? std::string(Qotc_msg(qm::pad_east)) : east;
		keys              = Face_stats::order_held ? Qotc_msg(qm::formation_pad_held, south)
												   : Qotc_msg(qm::formation_pad, {south, east});
	} else {
		keys = Qotc_msg(Face_stats::order_held ? qm::formation_keys_held : qm::formation_keys);
	}
	Friend_mode_class_hint(Friend_order_title(), keys);
}

// Each frame: the lines stay up while ordering (notices fade otherwise).
static void Friend_party_order_frame() {
	if (!friend_ordering) {
		return;
	}
	if (friend_context_line != Friend_order_title()) {
		Friend_party_order_lines();    // Something else replaced them.
		return;
	}
	const uint32 now = static_cast<uint32>(SDL_GetTicks());
	for (Friend_log_line& line : friend_notices) {
		if (line.text == friend_context_line) {
			line.time = now;
		}
	}
	friend_hint_at = now;
}

static void Friend_party_order_stop() {
	friend_ordering   = false;
	friend_order_from = -1;
	Face_stats::set_order_highlight(-1, false);
	// Its lines go at once.
	const std::string title = Friend_order_title();
	friend_notices.erase(std::remove_if(friend_notices.begin(), friend_notices.end(),
								 [&title](const Friend_log_line& line) {
									 return line.text == title;
								 }),
						 friend_notices.end());
	friend_notices_changed = true;
	if (friend_context_line == title) {
		friend_context_line.clear();
		friend_hint_shown.clear();
		friend_hint_changed = true;
	}
}

void Friend_party_order_start() {
	if (Friend_mode_is_guest()) {
		Friend_mode_target_notice(Qotc_msg(qm::formation_host_only));
		return;
	}
	if (gwin->get_party_man()->get_count() < 2) {
		Friend_mode_target_notice(Qotc_msg(qm::formation_too_few));
		return;
	}
	if (!Face_stats::Visible()) {
		Face_stats::CreateGump();
	}
	friend_ordering   = true;
	friend_order_from = -1;
	Face_stats::set_order_highlight(0, false);
	Friend_party_order_lines();
}

// A key while ordering (the pad's D-pad, south and east come as arrows,
// Space and Escape); true if used.
static bool Friend_party_order_key(SDL_Keycode key, bool down) {
	if (!friend_ordering) {
		return false;
	}
	Party_manager* party = gwin->get_party_man();
	const int      count = party->get_count();
	if (count < 2 || Friend_mode_is_guest() || friend_chat_active) {
		Friend_party_order_stop();
		return false;
	}
	int  place = std::clamp(Face_stats::order_place, 0, count - 1);
	bool held  = Face_stats::order_held;
	int  step  = 0;
	switch (key) {
	case SDLK_LEFT:
	case SDLK_UP:
		step = -1;
		break;
	case SDLK_RIGHT:
	case SDLK_DOWN:
		step = 1;
		break;
	case SDLK_SPACE:
	case SDLK_RETURN:
	case SDLK_KP_ENTER:
		if (down) {
			if (held) {
				held = false;    // Put down.
			} else {
				held              = true;    // Picked up.
				friend_order_from = place;
			}
		}
		break;
	case SDLK_ESCAPE:
		if (down) {
			if (held) {    // Back where it was.
				if (friend_order_from >= 0 && friend_order_from < count) {
					party->move_member(place, friend_order_from);
					place = friend_order_from;
				}
				held = false;
			} else {
				Friend_party_order_stop();
				return true;
			}
		}
		break;
	default:
		return false;
	}
	if (down && step) {
		const int to = std::clamp(place + step, 0, count - 1);
		if (held && to != place) {
			party->move_member(place, to);
		}
		place = to;
	}
	const bool was_held = Face_stats::order_held;
	Face_stats::set_order_highlight(place, held);
	if (held != was_held) {
		Friend_party_order_lines();
	}
	return true;
}

// The pad's buttons for an open window: the party order first, then the
// spellbook (east, Escape, closes the newest window as before).
// The open journal, in front (2026-11-29: the pad couldn't turn its pages).
static Notebook_gump* Controller_open_journal() {
	return dynamic_cast<Notebook_gump*>(gwin->get_gump_man()->get_kbd_focus());
}

// The pad in the open journal: LB / RB turn the pages (Page Up / Down), the
// D-pad moves through the text (its arrows).  Cross does nothing: as Space
// it would type into the note.
static bool Controller_journal_key(SDL_Keycode key, bool down) {
	Notebook_gump* journal = Controller_open_journal();
	if (!journal || friend_chat_active) {
		return false;
	}
	if (!down) {
		return true;
	}
	switch (key) {
	case SDLK_PAGEUP:
	case SDLK_PAGEDOWN:
	case SDLK_UP:
	case SDLK_DOWN:
	case SDLK_LEFT:
	case SDLK_RIGHT: {
		SDL_Event press{};
		press.type         = SDL_EVENT_KEY_DOWN;
		press.key.key      = key;
		press.key.scancode = SDL_GetScancodeFromKey(key, nullptr);
		press.key.down     = true;
		journal->handle_kbd_event(&press);
		gwin->set_all_dirty();
		return true;
	}
	default:
		return key == SDLK_SPACE;
	}
}

static bool Controller_window_keys(SDL_Keycode key, bool down) {
	if (Friend_party_order_key(key, down)) {
		return true;
	}
	if (key == SDLK_ESCAPE) {
		return false;
	}
	return Controller_spellbook_key(key, down) || Controller_journal_key(key, down);
}

// The open spellbook on the pad: its bookmarked spell at the top, and under
// it what the buttons do with it, kept up while the book is open.
static void Controller_spellbook_hint() {
	static int    shown_spell = -2;
	static uint32 shown_at    = 0;
	Spellbook_gump* book = Controller_last_input_is_pad() ? Controller_open_spellbook() : nullptr;
	if (!book) {
		shown_spell = -2;
		return;
	}
	const int    spell = book->bookmarked_spell();
	const uint32 now   = static_cast<uint32>(SDL_GetTicks());
	if (spell == shown_spell && now - shown_at < 3000) {
		return;    // Notices last 4 seconds: renewed before it fades.
	}
	shown_spell             = spell;
	shown_at                = now;
	const std::string cast  = Friend_pad_glyph(Controller_label(Controller_action::target_act));
	const std::string slot  = Friend_pad_glyph(Controller_label(Controller_action::skills_ring));
	Friend_mode_context_line(spell >= 0 ? Friend_class_spell_name(spell) : std::string(Qotc_msg(qm::ring_spellbook)));
	friend_hint_shown   = spell >= 0 ? Qotc_msg(qm::pad_cast, {cast, slot}) : std::string(Qotc_msg(qm::pad_choose_spell));
	friend_hint_at      = now;
	friend_hint_changed = true;
}

// Square held with a spell bookmarked in the open spellbook: the skills
// ring as a slot picker, "Put Fireball in...", its plates the bar's slots
// as they are.  True if it opened.
static bool Controller_open_slot_picker() {
	Spellbook_gump* book  = Controller_open_spellbook();
	const int       spell = book ? book->bookmarked_spell() : -1;
	if (spell < 0 || Friend_mode_is_guest()) {
		return false;
	}
	auto entries = [spell]() {
		std::vector<Controller_ring_entry> slots;
		for (int i = 0; i < 3; ++i) {
			const int         now  = Friend_class_avatar_slot(i);
			const std::string name = Qotc_msg(qm::pad_slot, {std::to_string(i + 1), Friend_class_spell_name(now)});
			slots.push_back({name, {}, {}, true,
							 [i, spell]() {
								 Friend_class_set_avatar_slot(i, spell);
							 },
							 Controller_ring_look::text});
		}
		return slots;
	};
	Controller_ring_open(Qotc_msg(qm::pad_put_in, Friend_class_spell_name(spell)), entries(), entries);
	return true;
}

// The game menu's Keys page: Friend Mode's keys, a page at a time (the
// controller's are on its own page).
void Friend_mode_keys_page() {
	using Rows = std::vector<std::pair<std::string, std::string>>;
	auto m = [](unsigned id) {
		return std::string(Qotc_msg(id));
	};
	std::vector<Rows> pages;
	pages.push_back({
			{m(qm::keys_targeting), ""},
			{m(qm::keys_q), m(qm::keys_q_does)},
			{m(qm::keys_e), m(qm::keys_e_does)},
			{m(qm::key_space), m(qm::keys_space_does)},
			{m(qm::key_shift_space), m(qm::keys_shift_space_does)},
			{m(qm::key_ctrl_space), m(qm::keys_alt_space_does)},
			{"", m(qm::keys_ctrl_space_does)},
			{"U", m(qm::keys_u_does)},
			{m(qm::keys_escape), m(qm::keys_escape_does)},
			{"C", m(qm::keys_c_does)},
			{m(qm::keys_ctrl_c), m(qm::keys_ctrl_c_does)},
	});
	pages.push_back({
			{m(qm::keys_moving), ""},
			{"W A S D", m(qm::keys_wasd_does)},
			{"R", m(qm::keys_r_does)},
			{m(qm::keys_shift_tab), m(qm::keys_shift_tab_does)},
			{"Y", m(qm::keys_y_does)},
			{m(qm::keys_shift_y), m(qm::keys_shift_y_does)},
			{m(qm::keys_i), m(qm::keys_i_does)},
			{m(qm::keys_shift_i), m(qm::keys_shift_i_does)},
			{m(qm::keys_shift_c), m(qm::keys_shift_c_does)},
			{"F", m(qm::keys_f_does)},
			{m(qm::keys_ctrl_1), m(qm::keys_ctrl_1_does)},
	});
	pages.push_back({
			{m(qm::keys_coop), ""},
			{m(qm::keys_enter), m(qm::keys_enter_does)},
			{m(qm::keys_tab), m(qm::keys_tab_does)},
			{"L", m(qm::keys_l_does)},
			{"J", m(qm::keys_j_does)},
			{"Y", m(qm::keys_y_guest_does)},
			{"X", m(qm::keys_x_does)},
	});
	Controller_show_pages(m(qm::keys_title), pages);
}

// The pad's picking and acting go through the Target System: with it off
// they do nothing, so say why (once in a while).
static bool Controller_needs_targeting() {
	if (Friend_keyboard_targeting) {
		return false;
	}
	static uint32 said_at = 0;
	const uint32  now     = static_cast<uint32>(SDL_GetTicks());
	if (said_at == 0 || now - said_at > 5000) {
		said_at = now;
		Friend_mode_notice(Qotc_msg(qm::pad_needs_targeting));
	}
	return true;
}

// Controller support: what a pad's button does (controller.cc keeps the
// map; docs/friend-mode/controller-plan.md).  The same calls as the keys,
// with the held triggers as Shift and Alt.
static void Controller_run(const Controller_binding& binding, bool down) {
	if (binding.action == Controller_action::player_list) {
		// Held Back: who plays whom, as Tab.
		const bool shown = down && friend_session.mode() != Friend_mode_session::Mode::off && !friend_chat_active;
		if (shown != friend_player_list_shown) {
			friend_player_list_shown = shown;
			gwin->set_all_dirty();
		}
		return;
	}
	// A guest during the Avatar's conversation: R1 / L1 and the D-pad move
	// the highlight through the choices (the D-pad's up and down a row),
	// Cross suggests it (as E, Shift+E, the arrows and Space do).
	if (down && Friend_mode_is_guest() && gwin->is_network_dialogue_paused() && !friend_chat_active) {
		Conversation* conversation = gwin->get_usecode()->get_conversation();
		if (conversation && conversation->choices_shown()) {
			int step = 0;
			switch (binding.action) {
			case Controller_action::target_thing:
				step = 1;
				break;
			case Controller_action::target_person:
				step = -1;
				break;
			case Controller_action::next_character:    // D-pad up.
				conversation->move_highlight_row(-1);
				return;
			case Controller_action::key_binding:
				if (binding.name == "STATS") {    // D-pad down.
					conversation->move_highlight_row(1);
					return;
				}
				step = binding.name == "BACKPACK" ? 1 : binding.name == "INVENTORY" ? -1 : 0;    // Right, left.
				break;
			case Controller_action::target_act: {
				const int choice = conversation->get_highlight();
				if (choice >= 0 && choice < conversation->get_num_answers()) {
					friend_session.send_suggestion(friend_session.local_player(), conversation->get_answer(choice));
				}
				return;
			}
			default:
				break;
			}
			if (step != 0) {
				conversation->move_highlight(step);
				return;
			}
		}
	}
	// Friend Mode: LT + Y in combat, battle orders instead of the utilities.
	if (binding.action == Controller_action::utilities_ring && down && Controller_shift_held() && Friend_orders_available()
		&& !friend_chat_active && !Notebook_gump::get_instance() && !Controller_ring_is_open()) {
		Friend_orders_request();
		return;
	}
	if (binding.action == Controller_action::skills_ring || binding.action == Controller_action::utilities_ring) {
		// Held: the ring opens; let go: the highlighted entry is used.
		if (!down) {
			Controller_ring_close();
			return;
		}
		// Not while the game waits on the host (its conversation, a pause).
		if (friend_chat_active || Notebook_gump::get_instance() || Controller_ring_is_open()
			|| gwin->is_network_dialogue_paused() || gwin->is_network_host_paused()) {
			return;
		}
		if (binding.action == Controller_action::skills_ring && Controller_open_slot_picker()) {
			// (The spellbook open: the picker instead.)
		} else if (binding.action == Controller_action::skills_ring) {
			std::vector<Controller_ring_entry> skills = Controller_skill_entries();
			if (skills.empty()) {
				Friend_mode_notice(Qotc_msg(qm::no_skill_bar));
				return;
			}
			Controller_ring_open(Qotc_msg(qm::ring_skills), std::move(skills), Controller_skill_entries);
		} else {
			Controller_ring_open(Qotc_msg(qm::ring_utilities), Controller_utility_entries(), Controller_utility_entries);
		}
		gwin->stop_actor();    // The left stick picks now; the Avatar stands.
		joy_aim_x = 0;
		joy_aim_y = 0;
		return;
	}
	if (!down || friend_chat_active) {
		return;
	}
	switch (binding.action) {
	case Controller_action::target_person:
	case Controller_action::target_thing:
	case Controller_action::target_act:
	case Controller_action::item_menu:
		if (Controller_needs_targeting()) {
			return;
		}
		break;
	default:
		break;
	}
	const bool shift    = Controller_shift_held();
	const bool alt      = Controller_alt_held();
	const bool notebook = Notebook_gump::get_instance() != nullptr;
	switch (binding.action) {
	case Controller_action::target_person:
		if (Friend_keyboard_targeting && !notebook) {
			Friend_mode_cycle_target(shift ? -1 : 1);
		}
		break;
	case Controller_action::target_thing:
		if (Friend_keyboard_targeting && !notebook) {
			Friend_mode_cycle_object(shift ? -1 : 1);
		}
		break;
	case Controller_action::target_act:
		if (Friend_keyboard_targeting && !notebook) {
			Friend_mode_space(shift, alt);
		}
		break;
	case Controller_action::toggle_run:
		if (!notebook) {
			Friend_mode_toggle_running();
		}
		break;
	case Controller_action::next_character:
		if (notebook) {
			break;
		}
		if (!Friend_mode_is_guest()) {
			Friend_mode_lead_next();
		} else if (friend_session.connected()) {
			Friend_mode_guest_request_companion(-1);
		}
		break;
	case Controller_action::backpack:
		if (!notebook && gwin->get_main_actor()) {
			Friend_mode_backpack_key(-1);
		}
		break;
	case Controller_action::chat_phrases:
		Friend_mode_notice(Qotc_msg(qm::chat_phrases_soon));
		break;
	case Controller_action::hold_follow:
		// Y: the party holds or follows; a guest follows the Avatar or
		// takes over again.
		if (!notebook && (!Friend_mode_is_guest() || friend_session.connected())) {
			Friend_mode_hold_or_follow();
		}
		break;
	case Controller_action::item_menu:
		if (Friend_keyboard_targeting && !notebook) {
			Friend_mode_item_menu();
		}
		break;
	case Controller_action::next_window:
		Friend_mode_next_window();
		break;
	case Controller_action::arrange_windows:
		Friend_mode_arrange_windows();
		break;
	case Controller_action::sort_window:
		if (Friend_sort_key && !notebook && gwin->get_main_actor()) {
			Friend_mode_sort_window();    // Shift+C: tidy the newest window.
		}
		break;
	case Controller_action::close_window: {
		// The newest window (a pack, a paperdoll, stats...) shuts; with
		// none open, the pick clears.
		Gump* newest = nullptr;
		for (Gump* gump : *gwin->get_gump_man()) {
			if (gump && !gump->is_persistent() && !gump->is_hud() && !gump->is_modal()) {
				newest = gump;
			}
		}
		if (newest) {
			gwin->get_gump_man()->close_gump(newest);
			gwin->set_all_dirty();
		} else if (Friend_keyboard_targeting && !notebook) {
			Friend_mode_escape_clears_pick();
		}
		break;
	}
	case Controller_action::key_binding:
		// Start, as Escape: the pick first; then windows, then the menu.
		if (binding.name == "CLOSE_OR_MENU" && Friend_keyboard_targeting && !notebook
			&& Friend_mode_escape_clears_pick()) {
			break;
		}
		if (!keybinder->DoActionByName(binding.name, -1, true)) {
			std::cerr << "Controller: no action \"" << binding.name << "\" (config/gameplay/controller/buttons)"
					  << std::endl;
		}
		break;
	default:
		break;
	}
}

// The pad, or the keyboard and mouse, became the last thing used: the hint
// line names the other's buttons now.
static void Controller_switched_input() {
	if (!friend_hint_shown.empty()) {
		friend_hint_shown   = Friend_space_hint();
		friend_hint_changed = true;
	}
	gwin->set_all_dirty();    // The hold button under the minimap shows or hides.
}

bool Handle_device_connection_event(void* userdata, SDL_Event* event) {
	ignore_unused_variable_warning(userdata);
	// Make sure that game-controllers are opened and closed, as they
	// become connected or disconnected.
	switch (event->type) {
	case SDL_EVENT_GAMEPAD_ADDED: {
		Controller_device_added(event->gdevice.which);    // Controller support.
		break;
	}
	case SDL_EVENT_GAMEPAD_REMOVED: {
		Controller_device_removed(event->gdevice.which);
		break;
	}
	}

	// Returning true will tell SDL3, which can invoke this via a callback
	// setup through SDL_AddEventWatch, to make sure the event gets posted
	// to its event-queue (rather than dropping it).
	return true;
}

#ifdef __EMSCRIPTEN__
/*
 *  A browser names a key by what it types: Shift+A comes as 'A', Shift+1 as
 *  '!', and on a Mac Option+Space as a no-break space.  Exult's keys want the
 *  key itself with the modifiers apart, as on the desktop.  (Typed text comes
 *  separately, as SDL_EVENT_TEXT_INPUT, and is unchanged.)
 */
static bool Browser_key_as_desktop(void* data, SDL_Event* event) {
	ignore_unused_variable_warning(data);
	if (event->type == SDL_EVENT_KEY_DOWN || event->type == SDL_EVENT_KEY_UP) {
		const SDL_Keycode key = event->key.key;
		if ((event->key.mod & (SDL_KMOD_SHIFT | SDL_KMOD_ALT)) || (key >= 'A' && key <= 'Z')) {
			const SDL_Keycode plain = SDL_GetKeyFromScancode(event->key.scancode, SDL_KMOD_NONE, false);
			if (plain != SDLK_UNKNOWN) {
				event->key.key = plain;
			}
		}
	}
	return true;
}
#endif

/*
 *  Initialize and create main window.
 */
static void Init() {
	Friend_mode_forget_saved_password();
	const Uint32 init_flags = SDL_INIT_VIDEO | SDL_INIT_GAMEPAD;
	// Let SDL3 choose its own audio/video drivers until proved otherwise.
	// Remove SDL_HINT_AUDIO_DRIVER set as "DirectSound"
	// Remove SDL_HINT_VIDEO_DRIVER set as "wayland,x11"
	const Uint32 joyinit = 0;
#if defined(SDL_PLATFORM_IOS) || defined(ANDROID)
	SDL_SetHint(SDL_HINT_ORIENTATIONS, "Landscape");
	Mouse::use_touch_input = true;
	// Remove SDL_HINT_MOUSE_EMULATE_WARP_WITH_RELATIVE set as "0"
#	if defined(SDL_PLATFORM_IOS)
	SDL_SetHint(SDL_HINT_IOS_HIDE_HOME_INDICATOR, "2");
#	endif
#	if defined(ANDROID)
	SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "8192");
#	endif
#endif
	// SDL3 lost the pointer when switching Windowed <-> Fullscreen in Wayland
	//   This was fixed
	//     1- By disabling SDL_HINT_VIDEO_WAYLAND_EMULATE_MOUSE_WARP
	//        here in Exult.
	//        [ That hint was generalized to other video backends than Wayland
	//          as SDL_HINT_MOUSE_EMULATE_WARP_WITH_RELATIVE. ]
	//     2- By SDL 3 disabling MOUSE_RELATIVE_MODE_WARP at
	//        Windowed <-> Fullscreen transitions on Wayland or XWayland.
	//        [ Resetting that hint in Exult then became useless. ]
	// Remove SDL_HINT_MOUSE_EMULATE_WARP_WITH_RELATIVE set as "0"
	// Do not confuse that Hint with :
	//        SDL_HINT_MOUSE_RELATIVE_MODE_WARP         set as "0"
	Controller_set_hints();    // Controller support: pads SDL leaves off.
	if (!SDL_Init(init_flags | joyinit)) {
		cerr << "Unable to initialize SDL: " << SDL_GetError() << endl;
		exit(-1);
	}
	std::atexit(SDL_Quit);
#ifdef QOTC_UPDATES
	QOTC_start_updates();    // Update checks (qotcupdates.h).
#endif

	// KBD repeat should be nice.
	SDL_HideCursor();

	// Open any connected game controllers (controller.cc), and give their
	// buttons to the game.
	Controller_init();
	Controller_set_game_hooks(Controller_run, Controller_switched_input);
	Controller_set_window_hook(Controller_window_keys);
	// Listen for game controller device connection and disconnection
	// events. Registering a listener allows these events to be received
	// and processed via any event-processing loop, of which Exult has
	// many, without needing to modify each individual loop, and to
	// make sure that SDL_Gamepad objects are always ready.
	SDL_AddEventWatch(Handle_device_connection_event, nullptr);
#ifdef __EMSCRIPTEN__
	SDL_AddEventWatch(Browser_key_as_desktop, nullptr);
#endif

	// Load games and mods; also stores system paths:
	gamemanager = new GameManager();

	if (arg_buildmap < 0 && !arg_verify_files && arg_installdata.empty() && arg_installmod.empty()) {
		string gr;
		string gg;
		string gb;
		config->value("config/video/gamma/red", gr, "1.0");
		config->value("config/video/gamma/green", gg, "1.0");
		config->value("config/video/gamma/blue", gb, "1.0");
		Image_window8::set_gamma(atof(gr.c_str()), atof(gg.c_str()), atof(gb.c_str()));
		string fullscreenstr;    // Check config. for fullscreen mode.
		config->value("config/video/fullscreen", fullscreenstr, "no");
#ifdef __EMSCRIPTEN__
		// In a browser the page does fullscreen (Alt+Enter or its button):
		// Exult always runs in its canvas, which the page scales to fit.
		fullscreenstr = "no";
#endif
		const bool fullscreen = (fullscreenstr == "yes");
		config->set("config/video/fullscreen", fullscreen ? "yes" : "no", false);

		int border_red;
		int border_green;
		int border_blue;
		config->value("config/video/game/border/red", border_red, 0);
		if (border_red < 0) {
			border_red = 0;
		} else if (border_red > 255) {
			border_red = 255;
		}
		config->set("config/video/game/border/red", border_red, false);

		config->value("config/video/game/border/green", border_green, 0);
		if (border_green < 0) {
			border_green = 0;
		} else if (border_green > 255) {
			border_green = 255;
		}
		config->set("config/video/game/border/green", border_green, false);

		config->value("config/video/game/border/blue", border_blue, 0);
		if (border_blue < 0) {
			border_blue = 0;
		} else if (border_blue > 255) {
			border_blue = 255;
		}
		config->set("config/video/game/border/blue", border_blue, false);

		Palette::set_border(border_red, border_green, border_blue);
		bool disable_fades;
		config->value("config/video/disable_fades", disable_fades, false);

		setup_video(fullscreen, VIDEO_INIT);
		SetIcon();
		Audio::Init();
		gwin->get_pal()->set_fades_enabled(!disable_fades);
		gwin->set_in_exult_menu(false);
	}

	SDL_SetEventFilter(nullptr, nullptr);
	// Show the banner
	game = nullptr;

	do {
		reset_system_paths();
		fontManager.reset();
		U7FileManager::get_ptr()->reset();

		if (game) {
			delete game;
			game = nullptr;
		}

		ModManager* basegame = nullptr;
		if (run_bg) {
			basegame     = gamemanager->get_bg();
			arg_gamename = CFG_BG_NAME;
			run_bg       = false;
		} else if (run_fov) {
			basegame     = gamemanager->get_fov();
			arg_gamename = CFG_FOV_NAME;
			run_fov      = false;
		} else if (run_si) {
			basegame     = gamemanager->get_si();
			arg_gamename = CFG_SI_NAME;
			run_si       = false;
		} else if (run_ss) {
			basegame     = gamemanager->get_ss();
			arg_gamename = CFG_SS_NAME;
			run_ss       = false;
		} else if (run_sib) {
			basegame     = gamemanager->get_sib();
			arg_gamename = CFG_SIB_NAME;
			run_sib      = false;
		}
		BaseGameInfo* newgame = nullptr;
		if (basegame != nullptr || arg_gamename != "default") {
			if (basegame == nullptr) {
				basegame = gamemanager->find_game(arg_gamename);
			}
			if (basegame != nullptr) {
				if (arg_modname != "default") {
					// Prints error messages:
					newgame = basegame->get_mod(arg_modname);
				} else {
					newgame = basegame;
				}
				arg_modname = "default";
			} else {
				cerr << "Game '" << arg_gamename << "' not found." << endl;
				newgame = nullptr;
			}
			// Prevent game from being reloaded in case the player
			// tries to return to the main menu:
			arg_gamename = "default";
		}
#ifdef HAVE_ZIP_SUPPORT
		if (!arg_installmod.empty()) {
			if (newgame != nullptr) {
				newgame->setup_game_paths();
			}
			std::cout << "\nInstallmod: want to install mods in zip " << arg_installmod << std::endl;
			int code = ModManager::InstallModZip(arg_installmod, dynamic_cast<ModManager*>(newgame), gamemanager);

			if (code < 0) {
				std::cerr << "InstallMod: Failed to install one or more mods "
							 "in zip file "
						  << arg_installmod << std::endl
						  << "Error code:" << code << std::endl;
			} else {
				std::cerr << "InstallMod: Sucesssfully installed all mods in "
							 "zip \""
						  << arg_installmod << "\"" << std::endl;
			}

			exit(code);
		}
		if (!arg_installdata.empty()) {
			std::cout << "\nInstallData: want to extract zip \"" << arg_installdata << "\" to <DATA>" << std::endl;

			IFileDataSource ds(arg_installdata);
			if (!ds.good()) {
				std::cerr << "InstallData: Failed to open file \"" << arg_installdata << "\" for reading" << std::endl;
				exit(-2);
			}

			unzFile unzipfile = unzOpen(&ds);
			if (!unzipfile) {
				std::cerr << "InstallData: Failed to open \"" << arg_installdata << "\" as a zip file" << std::endl;
				exit(-3);
			}

			int error = unzExtractAllToPath(unzipfile, "<DATA>");
			if (error < 0) {
				std::cerr << "InstallData: Failed to extract zip file \"" << arg_installdata << "\" to <DATA>. Error code:" << error
						  << std::endl;
			} else {
				std::cerr << "InstallData: Sucesssfully installed \"" << arg_installdata << "\" into <DATA>" << std::endl;
			}

			exit(error);
		}
#endif
		if (!newgame) {
			ExultMenu exult_menu(gwin);
			newgame = exult_menu.run();
		}
		assert(newgame != nullptr);

		if (arg_buildmap >= 0) {
			BuildGameMap(newgame, arg_mapnum);
			exit(0);
		}
		if (arg_verify_files) {
			newgame->setup_game_paths();
			exit(verify_files(newgame));
		}

#ifdef DEBUG
		{
			int ix;
			int compVers = SDL_VERSION, linkVers = SDL_GetVersion();

			cout << "SDL Initialized, Exult compiled against SDL " << SDL_VERSIONNUM_MAJOR(compVers) << "."
				 << SDL_VERSIONNUM_MINOR(compVers) << "." << SDL_VERSIONNUM_MICRO(compVers) << ", Exult running against SDL "
				 << SDL_VERSIONNUM_MAJOR(linkVers) << "." << SDL_VERSIONNUM_MINOR(linkVers) << "." << SDL_VERSIONNUM_MICRO(linkVers)
				 << endl;
			cout << "SDL Video :" << endl;
			cout << "    Hint VIDEO_DRIVER is '"
				 << (SDL_GetHint(SDL_HINT_VIDEO_DRIVER) ? SDL_GetHint(SDL_HINT_VIDEO_DRIVER) : "(null)")
				 << "', Current Video Driver is '" << (SDL_GetCurrentVideoDriver() ? SDL_GetCurrentVideoDriver() : "(null)") << "'"
				 << endl;
			for (ix = 0; ix < SDL_GetNumVideoDrivers(); ix++) {
				cout << "    [ " << ix << " ] Video Driver is '" << SDL_GetVideoDriver(ix) << "'" << endl;
			}
			SDL_DisplayID* display_ids = SDL_GetDisplays(nullptr);
			for (ix = 0; display_ids[ix]; ix++) {
				const SDL_DisplayMode* currMode = SDL_GetCurrentDisplayMode(display_ids[ix]);
				int                    nbpp;
				Uint32                 Rmask;
				Uint32                 Gmask;
				Uint32                 Bmask;
				Uint32                 Amask;
				SDL_GetMasksForPixelFormat(currMode->format, &nbpp, &Rmask, &Gmask, &Bmask, &Amask);
				cout << "    [ " << ix << " ] Video Display Mode [ ID is " << display_ids[ix] << " ] is '" << currMode->w << "x"
					 << currMode->h << "' at '" << currMode->refresh_rate << "Hz' for " << nbpp << " bpp" << endl;
			}
			SDL_free(display_ids);
			const char* rname = SDL_GetRendererName(SDL_GetRenderer(gwin->get_win()->get_screen_window()));
			cout << "    Hint RENDER_DRIVER is '"
				 << (SDL_GetHint(SDL_HINT_RENDER_DRIVER) ? SDL_GetHint(SDL_HINT_RENDER_DRIVER) : "(null)")
				 << "', Current Render Driver is '" << (rname ? rname : "(null)") << "'" << endl;
			for (ix = 0; ix < SDL_GetNumRenderDrivers(); ix++) {
				cout << "    [ " << ix << " ] Video Renderer is '" << (SDL_GetRenderDriver(ix) ? SDL_GetRenderDriver(ix) : "(null)")
					 << "'" << endl;
			}
			cout << "SDL Audio :" << endl;
			cout << "    Hint AUDIO_DRIVER is '"
				 << (SDL_GetHint(SDL_HINT_AUDIO_DRIVER) ? SDL_GetHint(SDL_HINT_AUDIO_DRIVER) : "(null)")
				 << "', Current Audio Driver is '" << (SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "(null)") << "'"
				 << endl;
			for (ix = 0; ix < SDL_GetNumAudioDrivers(); ix++) {
				cout << "    [ " << ix << " ] Audio Driver is '" << SDL_GetAudioDriver(ix) << "'" << endl;
			}
			SDL_AudioDeviceID* devices;
			int                num_devices;
			devices = SDL_GetAudioRecordingDevices(&num_devices);
			for (ix = 0; ix < num_devices; ix++) {
				SDL_AudioSpec as;
				int           frames = 0;
				cout << "    [ " << ix << " ] Audio Device [ ID is " << devices[ix] << " ] is [recording] '"
					 << (SDL_GetAudioDeviceName(devices[ix]) ? SDL_GetAudioDeviceName(devices[ix]) : "(null)") << "'";
				if (!SDL_GetAudioDeviceFormat(devices[ix], &as, &frames)) {
					cout << ", " << static_cast<int>(as.channels) << " channel(s) at '" << as.freq << "Hz', " << frames << " frames"
						 << endl;
				} else {
					cout << endl;
				}
			}
			SDL_free(devices);
			devices = SDL_GetAudioPlaybackDevices(&num_devices);
			for (ix = 0; ix < num_devices; ix++) {
				SDL_AudioSpec as;
				int           frames = 0;
				cout << "    [ " << ix << " ] Audio Device [ ID is " << devices[ix] << " ] is [playback] '"
					 << (SDL_GetAudioDeviceName(devices[ix]) ? SDL_GetAudioDeviceName(devices[ix]) : "(null)") << "'";
				if (!SDL_GetAudioDeviceFormat(devices[ix], &as, &frames)) {
					cout << ", " << static_cast<int>(as.channels) << " channel(s) at '" << as.freq << "Hz', " << frames << " frames"
						 << endl;
				} else {
					cout << endl;
				}
			}
			SDL_free(devices);
		}
#endif
		Game::create_game(newgame);
		Friend_mode_discard_coop_world();    // After a session as a guest.
		Audio* audio = Audio::get_ptr();
		audio->Init_sfx();
		MyMidiPlayer* midi = audio->get_midi();

		Game::setup_text();

		// Skip splash screen?
		bool skip_splash;
		config->value("config/gameplay/skip_splash", skip_splash);
		config->value("config/gameplay/wasd_movement", Friend_wasd_movement, true);
		// Running by default (2026-10-26); R or L3 toggles walking, kept per machine.
		config->value("config/gameplay/running", Friend_running, true);
		Friend_targeting_load_settings();
		Friend_class_load_settings();

		// Check for mod overrides
		bool force_skip_splash   = false;
		bool force_digital_music = false;
		if (gamemanager != nullptr) {
			ModManager* current_game_mgr = gamemanager->find_game(Game::get_gametitle());
			if (current_game_mgr != nullptr && !Game::get_modtitle().empty()) {
				ModInfo* mod_info = current_game_mgr->get_mod(Game::get_modtitle(), false);
				if (mod_info != nullptr) {
					if (mod_info->has_force_skip_splash_set()) {
						force_skip_splash = mod_info->get_force_skip_splash();
					}
					if (mod_info->has_force_digital_music_set()) {
						force_digital_music = mod_info->get_force_digital_music();
					}
				}
			}
		}

		// Digital music if forced by mod
		if (force_digital_music) {
			if (midi != nullptr) {
				midi->set_ogg_enabled(true);
			}
		}

		// Make sure we have a proper palette before playing the intro.
		gwin->get_pal()->load(BUNDLE_CHECK(BUNDLE_EXULT_FLX, EXULT_FLX), EXULT_FLX_EXULT0_PAL);
		gwin->get_pal()->apply();
		if ((!skip_splash && !force_skip_splash && !arg_skip_intro) && (Game::get_game_type() != EXULT_DEVEL_GAME || U7exists(INTRO_DAT))) {
			if (midi) {
				midi->set_timbre_lib(MyMidiPlayer::TIMBRE_LIB_INTRO);
			}
			game->play_intro();
			std::cout << "played intro" << std::endl;
		}

		if (midi) {
			if (arg_nomenu) {
				midi->set_timbre_lib(MyMidiPlayer::TIMBRE_LIB_INTRO);
			} else {
				midi->set_timbre_lib(MyMidiPlayer::TIMBRE_LIB_MAINMENU);
			}
		}
	} while (!game || !game->show_menu(arg_nomenu, !arg_friend_join.empty()));

	// Should not be needed anymore:
	delete gamemanager;
	gamemanager = nullptr;

	Audio*        audio = Audio::get_ptr();
	MyMidiPlayer* midi  = audio->get_midi();
	if (midi) {
		midi->set_timbre_lib(MyMidiPlayer::TIMBRE_LIB_GAME);
	}

	gwin->init_files();
	gwin->read_gwin();
	gwin->setup_game(arg_edit_mode);    // This will start the scene.
	// Journey Onward (and a new game) doesn't go through Game_window::read(),
	// which tells Friend Mode the world is loaded: the Avatar's spell bar
	// stayed empty until a Load (2026-11-08).
	Friend_mode_note_world_loaded();
	if (arg_friend_host) {
		Friend_mode_start_hosting();
	} else if (!arg_friend_join.empty() && friend_session.mode() == Friend_mode_session::Mode::off) {
		// Normally already connected from the title menu while downloading
		// the host's world.
		friend_session.set_local_player_name(friend_player_name.empty() ? std::string(Qotc_msg(qm::player_name)) : friend_player_name);
		friend_session.set_password(friend_join_password);
		friend_session.start_guest(
				arg_friend_join, arg_friend_port, Game::Get_unique_gamecode(), Friend_mode_lobby_url());
	}
										// Get scale factor for mouse.
#ifdef USE_EXULTSTUDIO
	Server_init();    // Initialize server (for map-editor).
	SDL_SetEventEnabled(SDL_EVENT_DROP_FILE, true);
	SDL_SetEventEnabled(SDL_EVENT_DROP_TEXT, true);
#endif
}

/*
 *  Play game.
 */

static int Play() {
	do {
		quitting_time = QUIT_TIME_NO;
		Handle_events();
		if (quitting_time == QUIT_TIME_RESTART) {
			Mouse::mouse()->hide();    // Turn off mouse.
			gwin->read();              // Restart
									   /////gwin->setup_game();
									   //// setup_game is already being called from inside
									   //// of gwin->read(), so no need to call it here, I hope...
		}
	} while (quitting_time == QUIT_TIME_RESTART);

	Controller_quit();    // Before the window goes: SDL_Quit (at exit) reports the pads removed.
	delete gwin;

	Audio::Destroy();    // Deinit the sound system.
	delete keybinder;
	delete config;
	Free_text();
	fontManager.reset();
	delete game;
	return 0;
}

#ifdef USE_EXULTSTUDIO    // Shift-click means 'paint'.
/*
 *  Add a shape while map-editing.
 */

static void Paint_with_shape(
		SDL_Event& event,
		bool       dragging    // Painting terrain.
) {
	static int lasttx = -1;
	static int lastty = -1;
	// int scale = gwin->get_win()->get_scale();
	// int x = event.button.x/scale, y = event.button.y/scale;
	int x;
	int y;
	gwin->get_win()->screen_to_game(event.button.x, event.button.y, false, x, y);

	const int tx = (gwin->get_scrolltx() + x / c_tilesize);
	const int ty = (gwin->get_scrollty() + y / c_tilesize);
	if (dragging) {    // See if moving to a new tile.
		if (tx == lasttx && ty == lastty) {
			return;
		}
	}
	lasttx                 = tx;
	lastty                 = ty;
	const int        shnum = cheat.get_edit_shape();
	int              frnum;
	const SDL_Keymod mod = SDL_GetModState();
	if (mod & SDL_KMOD_ALT) {    // ALT?  Pick random frame.
		const ShapeID id(shnum, 0);
		frnum = std::rand() % id.get_num_frames();
	} else if (mod & SDL_KMOD_CTRL) {    // Cycle through frames.
		frnum = cheat.get_edit_frame();
		const ShapeID id(shnum, 0);
		const int     nextframe = (frnum + 1) % id.get_num_frames();
		cheat.set_edit_shape(shnum, nextframe);
	} else {
		frnum = cheat.get_edit_frame();
	}
	Drop_dragged_shape(shnum, frnum, event.button.x, event.button.y);
}

/*
 *  Set a complete chunk while map-editing.
 */

static void Paint_with_chunk(
		SDL_Event& event,
		bool       dragging    // Painting terrain.
) {
	static int lastcx = -1;
	static int lastcy = -1;
	int        x;
	int        y;
	gwin->get_win()->screen_to_game(event.button.x, event.button.y, false, x, y);
	const int cx = (gwin->get_scrolltx() + x / c_tilesize) / c_tiles_per_chunk;
	const int cy = (gwin->get_scrollty() + y / c_tilesize) / c_tiles_per_chunk;
	if (dragging) {    // See if moving to a new chunk.
		if (cx == lastcx && cy == lastcy) {
			return;
		}
	}
	lastcx          = cx;
	lastcy          = cy;
	const int chnum = cheat.get_edit_chunknum();
	Drop_dragged_chunk(chnum, event.button.x, event.button.y);
}

/*
 *  Select chunks.
 */

static void Select_chunks(
		SDL_Event& event,
		bool       dragging,    // Painting terrain.
		bool       toggle) {
	static int lastcx = -1;
	static int lastcy = -1;
	int        x;
	int        y;
	gwin->get_win()->screen_to_game(event.button.x, event.button.y, false, x, y);
	const int cx = (gwin->get_scrolltx() + x / c_tilesize) / c_tiles_per_chunk;
	const int cy = (gwin->get_scrollty() + y / c_tilesize) / c_tiles_per_chunk;
	if (dragging) {    // See if moving to a new chunk.
		if (cx == lastcx && cy == lastcy) {
			return;
		}
	}
	lastcx           = cx;
	lastcy           = cy;
	Map_chunk* chunk = gwin->get_map()->get_chunk(cx, cy);
	if (toggle) {
		if (!chunk->is_selected()) {
			cheat.add_chunksel(chunk);
		} else {
			chunk->set_selected(false);
		}
	} else {
		cheat.add_chunksel(chunk);
	}
	gwin->set_all_dirty();
}

/*
 *  Select for combo and edit
 */
static void Select_for_combo(
		SDL_Event& event,
		bool       dragging,    // Dragging to select.
		bool       toggle) {
	static Game_object* last_obj = nullptr;
	int                 x;
	int                 y;
	gwin->get_win()->screen_to_game(event.button.x, event.button.y, false, x, y);
	// int tx = (gwin->get_scrolltx() + x/c_tilesize)%c_num_tiles;
	// int ty = (gwin->get_scrollty() + y/c_tilesize)%c_num_tiles;
	Game_object* obj = gwin->find_object(x, y);
	if (obj) {
		if (dragging && obj == last_obj) {
			return;
		}
		last_obj = obj;
	} else {
		return;
	}
	const ShapeID     id   = *obj;
	const Tile_coord  t    = obj->get_tile();
	const std::string name = get_item_name(id.get_shapenum());
	if (toggle) {
		cheat.toggle_selected(obj);
	} else if (!cheat.is_selected(obj)) {
		cheat.append_selected(obj);
		gwin->add_dirty(obj);
	}
	// only send the data if we are in combo mode
	if (cheat.get_edit_mode() == Cheat::combo_pick
		&& Object_out(
				   client_socket, toggle ? Exult_server::combo_toggle : Exult_server::combo_pick, nullptr, t.tx, t.ty, t.tz,
				   id.get_shapenum(), id.get_framenum(), 0, name)
				   == -1) {
		cout << "Error sending shape to ExultStudio" << endl;
	}
}

#endif

/*
 *  Handle events until a flag is set.
 */

// One pass of the main loop.  'input' false: the game goes on under a cursor or
// a short list in co-op (Friend_mode_live_pass), which has the events; so no
// events or held keys here, and nothing that would load a world or open a window.
static std::vector<unsigned char> friend_deferred_world;    // Guest: to load once the cursor's gone.

static void Main_loop_pass(bool input) {
	static uint32 last_repaint = 0;    // For insuring animation repaints.
	static uint32 last_rest    = 0;
#ifdef DEBUG
	static uint32 last_fps = 0;
#endif
	/*
	 *  Main event loop.
	 */
	static int last_x = -1;
	static int last_y = -1;
	// Interpolation duration (ms) for the current smooth-scroll
	// segment. Captured when the scroll actually changes so the glide always
	// runs at the speed of the step that produced it.
	static int lerp_mswait = 0;
	// True once the final catch-up glide has been shortened after the camera
	// actor stopped (see the stop-skate handling below). Reset on each new
	// step so it only ever fires once per stop.
	static bool lerp_stop_anchored = false;
	static bool friend_selection_shown = false;
	static Tile_coord last_avatar_state(-1, -1, -1);
	static int last_avatar_frame = -1;
	static uint32 last_npc_snapshot = 0;
	static uint32 friend_next_clock_sync = 0;
	static int  guest_assigned_actor = -1;
	static Tile_coord last_guest_request(-1, -1, -1);
	// Guest: the steps sent to the host, numbered, until it answers them.
	static uint32                                    guest_move_seq = 0;
	static std::deque<std::pair<uint32, Tile_coord>> guest_sent_steps;
	static std::unordered_set<int> guest_frozen_npcs;
	static uint32                     guest_close_at = 0;    // Ticks when a disconnected guest exits.
	static uint32                     guest_leash_notice_at = 0;    // Last "must return" notice.
	static uint32 friend_last_loop = SDL_GetTicks();
	{
		{
			// A main-loop pass that took long (a hang, or a conversation or menu
			// it waited in): logged to help find freezes.
			const uint32 now = SDL_GetTicks();
			if (now - friend_last_loop > 750) {
				cout << "Friend Mode: main loop waited " << (now - friend_last_loop) << " ms"
					 << (gwin->in_combat() ? " (in combat)" : "") << endl;
			}
			friend_last_loop = now;
		}
		friend_session.poll();
		Friend_mode_journal_open_pass(false);
		Friend_mode_take_chats();
		Friend_mode_take_suggestions();
		if (arg_friend_host) {
			Friend_mode_watch_lobby();
			if (friend_host_paused_sent) {    // Back from a menu or dialog.
				if (friend_session.connected()) {
					friend_session.send_host_paused(false);
				}
				friend_host_paused_sent = false;
			}
			// The main loop runs only outside conversations (they wait for
			// clicks in their own loop), so one still open here never sent
			// its end: send it, or the guests stay paused.
			if (friend_host_dialogue_active && !gwin->get_usecode()->in_usecode()) {
				cout << "Friend Mode: conversation left open; ending it for guests" << endl;
				Friend_mode_note_dialogue_reset();
			}
			int requester = 0;
			// (Under a cursor a spell's script may be running: it waits, as in a menu.)
			while ((input || !gwin->get_usecode()->in_usecode()) && friend_session.take_world_request(&requester)) {
				Friend_mode_send_world(requester);
			}
			// Guests arriving and leaving.  Each has its own companion, held
			// item, leash and attack; leaving hands its companion back.
			int joined = 0;
			while (friend_session.take_peer_joined(&joined)) {
				Friend_guest& guest = friend_guests[joined];
				guest.name          = friend_session.player_name(joined);
				const auto hold     = friend_rejoin_holds.find(guest.name);
				const int  kept     = hold != friend_rejoin_holds.end() ? hold->second.actor : -1;
				if (hold != friend_rejoin_holds.end()) {
					friend_rejoin_holds.erase(hold);
				}
				if (kept >= 0 && Friend_actor_is_eligible(static_cast<uint32>(kept), true)
					&& Friend_actor_is_free(static_cast<uint32>(kept), joined) && gwin->reserve_friend_mode_actor(kept)) {
					// Back from a drop: straight to its companion, no picker.
					guest.actor       = kept;
					guest.roster_sent = true;
					friend_session.send_party_members(Friend_party_members(), joined);
					friend_session.accept_actor(static_cast<uint32>(kept), joined);
					Actor* actor     = gwin->get_npc(kept);
					guest.last_state = actor->get_tile();
					guest.last_frame = actor->get_framenum();
					friend_session.send_actor_state(
							guest.last_state.tx, guest.last_state.ty, guest.last_state.tz, guest.last_frame, joined);
					Friend_mode_announce({qm::back_as, {guest.name, Friend_mode_actor_name(kept)}}, joined);
				} else {
					Friend_mode_announce({qm::has_joined, {guest.name}}, joined);
				}
				if (friend_host_paused_sent) {
					friend_session.send_host_paused(true, joined);    // We're in a menu.
				}
			}
			int         left = 0;
			std::string left_name;
			while (friend_session.take_peer_left(left, left_name)) {
				Friend_guest* guest = Friend_guest_of(left);
				if (!guest) {
					continue;
				}
				Friend_return_held_item(guest->held);    // Left mid-drag.
				Friend_mode_end_guest_attack(*guest, "guest left");
				const int writer = Friend_journal_writer(left);
				bool      freed  = false;
				for (auto it = friend_journal_writers.begin(); it != friend_journal_writers.end();) {
					freed = freed || it->second == writer;
					it    = it->second == writer ? friend_journal_writers.erase(it) : std::next(it);
				}
				if (freed) {
					Friend_mode_send_journal_writers();    // Its note is free again.
				}
				if (guest->actor >= 0) {
					// Kept for a while in case they reconnect; the party's AI
					// drives it meanwhile.
					gwin->release_remote_friend_mode_actor(guest->actor);
					friend_rejoin_holds[left_name]
							= {guest->actor, static_cast<uint32>(SDL_GetTicks()) + friend_rejoin_hold_ms};
					Friend_mode_announce({qm::left_follows, {left_name, Friend_mode_actor_name(guest->actor)}});
				} else {
					Friend_mode_announce({qm::has_left, {left_name}});
				}
				friend_guests.erase(left);
			}
			Friend_mode_finish_stopping();
			Friend_mode_end_emotes();
			if (friend_session.connected() && friend_world_sent) {
				const uint32 now = static_cast<uint32>(SDL_GetTicks());
				if (friend_next_autosave == 0) {
					friend_next_autosave = now + friend_autosave_ms;
				} else if (static_cast<sint32>(now - friend_next_autosave) >= 0 && !gwin->get_usecode()->in_usecode()
						   && !friend_host_dialogue_active && !dragging) {
					Friend_mode_autosave();
					friend_next_autosave = now + friend_autosave_ms;
				}
			} else {
				friend_next_autosave = 0;    // Starts again with the next guest.
			}
			for (auto it = friend_rejoin_holds.begin(); it != friend_rejoin_holds.end();) {
				if (static_cast<sint32>(static_cast<uint32>(SDL_GetTicks()) - it->second.until) >= 0) {
					Friend_mode_announce({qm::free_again, {Friend_mode_actor_name(it->second.actor)}});
					it = friend_rejoin_holds.erase(it);
				} else {
					++it;
				}
			}
			if (friend_world_reloaded) {
				friend_world_reloaded = false;
				// The load replaced the world: anything a guest held is gone
				// with it.  Send the new world, then hand each guest its
				// companion again if it is still in the party.
				friend_journal_writers.clear();    // A new journal.
				for (auto& [player, guest] : friend_guests) {
					guest.held      = Friend_held_item();
					guest.following = false;    // Its companion waits again in the new world.
				}
				if (friend_session.connected()) {
					friend_world_sent = false;    // Nothing to catch up on in the old world.
					Friend_mode_send_world();
					friend_sent_party = Friend_party_members();
					friend_session.send_party_members(friend_sent_party);
					last_avatar_state = Tile_coord(-1, -1, -1);
					last_avatar_frame = -1;
					last_npc_snapshot = 0;
					for (auto& [player, guest] : friend_guests) {
						if (guest.actor < 0) {
							continue;
						}
						const auto actor_num = static_cast<uint32>(guest.actor);
						if (Friend_actor_is_eligible(actor_num, true) && gwin->reserve_friend_mode_actor(guest.actor)) {
							friend_session.accept_actor(actor_num, player);
							Actor* actor     = gwin->get_npc(guest.actor);
							guest.last_state = actor->get_tile();
							guest.last_frame = actor->get_framenum();
							friend_session.send_actor_state(guest.last_state.tx, guest.last_state.ty,
									guest.last_state.tz, guest.last_frame, player);
						} else {
							Friend_mode_drop_companion(
									player, guest, {qm::not_in_save, {guest.name, Friend_mode_actor_name(guest.actor)}});
						}
					}
				}
			}
			// Spectating guests (no companion) are kept in step too.
			if (friend_session.connected() && friend_world_sent) {
				const uint32 now = SDL_GetTicks();
				Friend_mode_barge_pass();    // Every frame: the vehicle under way.
				// A host drag lifts the item out of the world, and guests see
				// it gone at once, the same as when a guest picks one up.
				if (now >= friend_next_item_sync) {
					friend_next_item_sync = now + friend_item_sync_ms;
					// Bodies left where a guest was, now that no one is.
					gwin->cull_skipped_chunks();
					Friend_mode_item_pass(true);
					Friend_mode_inventory_pass(true);
					Friend_mode_flush_layouts();    // After the packs themselves.
					Friend_mode_status_pass(false);
					Friend_mode_wake_near_guest();
					Friend_mode_creature_pass(false);
					Friend_mode_health_pass();
				}
				Friend_mode_scene_pass(false);
				if (now >= friend_next_clock_sync) {
					friend_next_clock_sync = now + friend_clock_sync_ms;
					Friend_mode_clock_pass(false);
					Friend_mode_story_flags_pass(false);
					Friend_mode_keyring_pass(false);
					Friend_mode_npc_roster_pass(false);
				}
				if (now >= friend_next_journal_sync) {
					friend_next_journal_sync = now + friend_journal_sync_ms;
					Friend_mode_journal_pass(false);
				}
			}
			if (!friend_session.connected()) {
				// Nobody left: start over for the next guest.
				friend_chunk_hashes.clear();
				friend_inventory_hashes.clear();
				friend_sent_party.clear();
				friend_creature_sent.clear();
				friend_last_creature_set.clear();
				friend_world_sent = false;
				friend_journal_sent.clear();
				friend_health_sent.clear();
				friend_flags_sent.clear();
				friend_keyring_sent.clear();
				friend_player_list_sent.clear();
				if (!friend_journal_writers.empty()) {
					friend_journal_writers.clear();
					Notebook_gump::set_remote_writers({});
				}
				friend_host_dialogue_active = false;
				last_avatar_state = Tile_coord(-1, -1, -1);
				last_avatar_frame = -1;
				last_npc_snapshot = 0;
			} else {
				std::vector<uint32> members = Friend_party_members();
				if (members != friend_sent_party) {
					friend_sent_party = std::move(members);
					friend_session.send_party_members(friend_sent_party);
				}
				int eligible = 0;
				for (const uint32 member : friend_sent_party) {
					eligible += Friend_actor_is_eligible(member) ? 1 : 0;
				}
				// One guest per companion, plus a few watching.
				friend_session.set_guest_limit(eligible + friend_max_spectators);
				for (auto& [player, guest] : friend_guests) {
					if (!guest.roster_sent) {
						friend_session.send_party_members(friend_sent_party, player);
						Friend_mode_send_roster(player);
						guest.roster_sent = true;
					}
				}
				Friend_mode_player_list_pass();
			}
			uint32 requested_actor = 0;
			while (friend_session.take_actor_request(requested_actor, &requester)) {
				// A guest may pick again at any time (Tab): its old companion
				// goes back to the party's AI.  Others' companions are taken.
				Friend_guest* guest = Friend_guest_of(requester);
				if (!guest) {
					continue;
				}
				if (requested_actor == Friend_mode_session::spectate_actor) {
					// Give the companion back and watch.
					if (guest->actor >= 0) {
						guest->following = false;
						Friend_return_held_item(guest->held);
						gwin->release_remote_friend_mode_actor(guest->actor);
						Friend_mode_announce({qm::spectating_rejoins, {guest->name, Friend_mode_actor_name(guest->actor)}});
						guest->actor = -1;
					}
					friend_session.accept_actor(requested_actor, requester);
					continue;
				}
				const int  previous = guest->actor;
				// Not mid-conversation: the guests are watching it, and a
				// script may be using the companion.
				const bool can_take = !friend_host_dialogue_active && static_cast<int>(requested_actor) != previous
									  && Friend_actor_is_eligible(requested_actor)
									  && Friend_actor_is_free(requested_actor, requester);
				if (previous >= 0 && can_take) {    // Refused requests keep the old one.
					guest->following = false;
					Friend_return_held_item(guest->held);
					gwin->release_remote_friend_mode_actor(previous);
					guest->actor = -1;
				}
				if (static_cast<int>(requested_actor) == previous) {
					friend_session.accept_actor(requested_actor, requester);    // Kept the same one.
				} else if (can_take && gwin->reserve_friend_mode_actor(static_cast<int>(requested_actor))) {
					guest->actor = static_cast<int>(requested_actor);
					friend_session.accept_actor(requested_actor, requester);
					Friend_mode_announce(
							{previous >= 0 ? qm::switches_to : qm::enters_as, {guest->name, Friend_mode_actor_name(guest->actor)}});
					Actor* actor      = gwin->get_npc(guest->actor);
					guest->last_state = actor->get_tile();
					guest->last_frame = actor->get_framenum();
					friend_session.send_actor_state(guest->last_state.tx, guest->last_state.ty,
							guest->last_state.tz, guest->last_frame, requester);
				} else {
					friend_session.reject_actor(requested_actor, requester);
					Friend_mode_send_roster(requester);    // What is free now.
				}
			}
			int tx = 0;
			int ty = 0;
			int tz = 0;
			int requested_frame = 0;
			uint32 move_seq = 0;
			while (friend_session.take_move_request(tx, ty, tz, requested_frame, move_seq, &requester)) {
				Friend_guest* guest = Friend_guest_of(requester);
				Actor*        actor = guest && guest->actor >= 0 ? gwin->get_npc(guest->actor) : nullptr;
				if (!actor) {
					continue;
				}
				guest->move_seq = move_seq;
				if (guest->following) {
					Friend_mode_set_follow(requester, *guest, false);    // Walking takes over.
				}
				const Tile_coord requested(tx, ty, tz);
				// Up to 3 tiles: a guest running on a slow frame can cover
				// more than one step between the positions it sends.
				if (actor->get_tile().distance(requested) <= 3
					&& gwin->friend_leash_allows(actor->get_tile(), requested)) {
					cout << "Friend Mode: host accepted move to " << tx << ',' << ty << ',' << tz << endl;
					Friend_mode_end_guest_attack(*guest, "guest moved");    // Walking takes over.
					if (actor->get_schedule_type() == Schedule::sit) {
						actor->set_schedule_type(Schedule::wait);    // Gets up from a chair.
					}
					// The guest already collision-tested this adjacent step. Applying it
					// directly avoids a second pathfinder disagreeing about door state.
					const Tile_coord from = actor->get_tile();
					Friend_glide_move(actor, [&]() {
						actor->move(requested.tx, requested.ty, requested.tz);
					});
					actor->change_frame(requested_frame);
					// Eggs fire as for any party member's step (teleporters and
					// the like); the guest's own copy leaves them to us.
					if (Map_chunk* chunk = actor->get_chunk()) {
						chunk->activate_eggs(actor, requested.tx, requested.ty, requested.tz, from.tx, from.ty);
					}
				} else {
					cout << "Friend Mode: host rejected out-of-range move to " << tx << ',' << ty << ',' << tz << endl;
					// Resend the true position so the guest snaps back.
					guest->last_state = Tile_coord(-1, -1, -1);
				}
			}
			{
				Friend_mode_session::Blob_kind kind;
				std::vector<unsigned char>     request;
				while (friend_session.take_blob(kind, request, &requester)) {
					Friend_guest* guest = Friend_guest_of(requester);
					if (!guest) {
						continue;
					}
					Actor* guest_actor = guest->actor >= 0 ? gwin->get_npc(guest->actor) : nullptr;
					if (Friend_class_host_blob(kind, request, requester)) {
						continue;    // The Class System's.
					}
					if (kind == Friend_mode_session::Blob_kind::guest_lift) {
						Friend_mode_guest_lift(request, guest_actor, guest->held, requester);
					} else if (kind == Friend_mode_session::Blob_kind::guest_move) {
						Friend_mode_perform_guest_move(request, guest_actor, guest->held, requester);
					} else if (kind == Friend_mode_session::Blob_kind::guest_put_back) {
						Friend_return_held_item(guest->held);
					} else if (kind == Friend_mode_session::Blob_kind::guest_use_item) {
						Friend_mode_use_item_for_guest(request, guest_actor);
					} else if (kind == Friend_mode_session::Blob_kind::keyring) {
						Friend_mode_keyring_for_guest(request, guest_actor, guest->held, requester);
					} else if (kind == Friend_mode_session::Blob_kind::pack_layout) {
						Friend_mode_apply_pack_layout(request, requester);
					} else if (kind == Friend_mode_session::Blob_kind::guest_speech) {
						Friend_mode_guest_speech(request, *guest, requester);
					} else if (kind == Friend_mode_session::Blob_kind::roster_request) {
						Friend_mode_send_roster(requester);
					} else if (kind == Friend_mode_session::Blob_kind::guest_attack) {
						if (guest->following) {
							Friend_mode_set_follow(requester, *guest, false, false);
						}
						Friend_mode_attack_for_guest(request, *guest);
					} else if (kind == Friend_mode_session::Blob_kind::guest_follow) {
						const int what = request.empty() ? 0 : request[0];
						cout << "Friend Mode: " << guest->name << " asks to follow ("
							 << (what == friend_follow_menu_open    ? "menu open"
								 : what == friend_follow_menu_close ? "menu closed"
								 : what                              ? "Y: on"
																	 : "Y: off")
							 << ')' << endl;
						if (what == friend_follow_menu_open) {
							// Only in a fight (2026-11-25): out of one, a guest
							// in a menu stays where it is, and the leash
							// brings it back if the party walks on.
							if (!guest->following && gwin->in_combat()) {    // Not if it follows already (Y).
								Friend_mode_set_follow(requester, *guest, true, true, false);
								guest->menu_following = true;
							}
						} else if (what == friend_follow_menu_close) {
							if (guest->menu_following) {
								guest->menu_following = false;
								Friend_mode_set_follow(requester, *guest, false, true, false);
							}
						} else {
							guest->menu_following = false;
							Friend_mode_set_follow(requester, *guest, what != 0);
						}
					} else if (kind == Friend_mode_session::Blob_kind::journal_edit) {
						Friend_mode_journal_edit_from_guest(request, requester);
					} else if (kind == Friend_mode_session::Blob_kind::journal_lock) {
						Friend_mode_journal_lock_from_guest(request, requester);
					} else if (kind == Friend_mode_session::Blob_kind::journal_open) {
						Friend_mode_apply_journal_open(request, requester);
					} else if (kind == Friend_mode_session::Blob_kind::guest_trade) {
						Friend_mode_trade_for_guest(request, guest_actor);
					} else if (kind == Friend_mode_session::Blob_kind::guest_sale) {
						Friend_mode_sale_for_guest(request, guest_actor);
					} else if (kind == Friend_mode_session::Blob_kind::resync_request) {
						// After a guest's conversation: its copy may hold changes
						// the host never had.
						for (auto& entry : friend_inventory_hashes) {
							entry.second = 0;
						}
						Friend_force_item_resync(guest_actor);
					}
				}
			}
			Friend_mode_session::Object_frame_event door_request;
			while (friend_session.take_door_use(door_request, &requester)) {
				const Friend_guest* guest = Friend_guest_of(requester);
				Friend_mode_use_object_for_guest(
						door_request, guest && guest->actor >= 0 ? gwin->get_npc(guest->actor) : nullptr);
			}
			for (auto& [player, guest] : friend_guests) {
				Friend_mode_check_guest_attack(guest);
				Actor* actor = guest.actor >= 0 ? gwin->get_npc(guest.actor) : nullptr;
				if (guest.actor >= 0 && (!actor || actor->is_dead() || !actor->is_in_party())) {
					// Asleep or paralyzed passes; dead or gone does not.
					const std::string companion = Friend_mode_actor_name(guest.actor);
					Friend_mode_drop_companion(player, guest,
							{actor && actor->is_dead() ? qm::fallen_spectating : qm::left_party_spectating,
									{guest.name, companion}});
					continue;
				}
				if (!actor) {
					continue;
				}
				// The Avatar left the guest's companion beyond the leash: after a
				// grace period, bring it back beside the Avatar like party catch-up.
				Main_actor* avatar    = gwin->get_main_actor();
				const bool  other_map = actor->get_map() != avatar->get_map();
				if (other_map || gwin->friend_leash_distance(actor->get_tile()) > Game_window::friend_leash_max_tiles) {
					const uint32 now = SDL_GetTicks();
					if (guest.leash_return_at == 0) {
						guest.leash_return_at = now + (other_map ? 0 : friend_leash_grace_ms);
					}
					if (now >= guest.leash_return_at) {
						const Tile_coord spot = Map_chunk::find_spot(avatar->get_tile(), 3, actor);
						if (spot.tx >= 0) {
							actor->move(spot, avatar->get_map_num());
							cout << "Friend Mode: " << actor->get_name() << " returned to the Avatar" << endl;
						}
						guest.leash_return_at = 0;
					}
				} else {
					guest.leash_return_at = 0;
				}
				// A script can set the whole party following (the flying
				// carpet's landing does, a moment after it lands); a guest's
				// own companion waits for its guest unless it follows (Y).
				if (!guest.following && guest.attacker < 0 && actor->get_schedule_type() == Schedule::follow_avatar) {
					actor->set_schedule_type(Schedule::wait);
					cout << "Friend Mode: " << guest.name << "'s companion was set to follow; waits for them again" << endl;
				}
				if (actor->get_tile() != guest.last_state || actor->get_framenum() != guest.last_frame) {
					guest.last_state = actor->get_tile();
					guest.last_frame = actor->get_framenum();
					friend_session.send_actor_state(guest.last_state.tx, guest.last_state.ty, guest.last_state.tz,
							guest.last_frame, player, guest.move_seq);
				}
			}
			if (friend_session.connected()) {
				Main_actor* avatar = gwin->get_main_actor();
				const Tile_coord avatar_state = avatar->get_tile();
				const int avatar_frame = avatar->get_framenum();
				if (avatar_state != last_avatar_state || avatar_frame != last_avatar_frame) {
					last_avatar_state = avatar_state;
					last_avatar_frame = avatar_frame;
					friend_session.send_avatar_state(
							avatar_state.tx, avatar_state.ty, avatar_state.tz, avatar_frame);
				}
				const uint32 now = SDL_GetTicks();
				// Everyone near the players every 100 ms; in between, every
				// 20 ms, whoever moved or changed frame, so each step reaches
				// guests when it is taken (2026-11-21: on the 100 ms beat
				// alone, steps a little slower than that came two at once or
				// none, and walking looked uneven on guests).
				static uint32                                 last_npc_quick = 0;
				static std::map<int, std::pair<uint32, int>> npc_sent;    // By NPC: position, frame.
				const bool full = last_npc_snapshot == 0 || now - last_npc_snapshot >= 100;
				if (full || now - last_npc_quick >= 20) {
					last_npc_quick = now;
					if (full) {
						last_npc_snapshot = now;
					}
					Actor_vector nearby;
					Friend_npcs_near_players(nearby);
					// Every guest gets every NPC, including the companions other
					// guests control; each skips its own.
					for (Actor* npc : nearby) {
						if (!npc || npc == gwin->get_main_actor()) {
							continue;
						}
						const Tile_coord state = npc->get_tile();
						if (npc->get_npc_num() > 0) {
							// The frame's upper bits carry the schedule, plus one
							// (so a merchant's shop hours are right on guests).
							const Schedule* schedule = npc->get_schedule();
							const int       sched    = schedule ? schedule->get_actual_type(npc) : npc->get_schedule_type();
							const int       frame    = npc->get_framenum() | (((sched + 1) & 0xff) << 16);
							const uint32    place    = (static_cast<uint32>(state.tx) << 20) | (static_cast<uint32>(state.ty) << 8)
												 | static_cast<uint32>(state.tz & 0xff);
							auto&           sent     = npc_sent[npc->get_npc_num()];
							if (!full && sent.first == place && sent.second == frame) {
								continue;
							}
							sent = {place, frame};
							friend_session.send_npc_state(
									static_cast<uint32>(npc->get_npc_num()), state.tx, state.ty, state.tz, frame);
						}
					}
					Friend_mode_creature_moves();
				}
			}
		} else if (!arg_friend_join.empty()) {
			Friend_mode_end_emotes();
			if (friend_session.take_peer_joined()) {
				Friend_mode_notice(Qotc_msg(qm::joined_world, friend_session.remote_player_name_value()));
			}
			bool host_paused = false;
			if (friend_session.take_host_paused(host_paused)) {
				gwin->set_network_host_paused(host_paused);
				gwin->set_all_dirty();    // The wait bar appears or goes.
			}
			std::vector<uint32> host_party;
			if (friend_session.take_party_members(host_party)) {
				Friend_apply_party_members(host_party);
			}
			Friend_mode_session::Blob_kind blob_kind;
			std::vector<unsigned char>     blob;
			// The host loaded a save: load the same world, then wait for the host
			// to hand our companion back.  Not under a cursor or list, which end
			// first; what came after it waits with it.
			const auto load_world = [&](const std::vector<unsigned char>& save) {
				gwin->set_network_dialogue_paused(false);
				gwin->release_friend_mode_control();
				guest_assigned_actor = -1;
				Friend_mode_apply_follow({0});
				if (Friend_mode_load_world(save)) {
					guest_frozen_npcs.clear();
					last_guest_request = Tile_coord(-1, -1, -1);
					Friend_mode_notice(Qotc_msg(qm::host_loaded));
				}
			};
			if (input && !friend_deferred_world.empty()) {
				const std::vector<unsigned char> save = std::move(friend_deferred_world);
				friend_deferred_world.clear();
				load_world(save);
			}
			while (friend_deferred_world.empty() && friend_session.take_blob(blob_kind, blob)) {
				if (Friend_class_guest_blob(blob_kind, blob)) {
					// The Class System's.
				} else if (blob_kind == Friend_mode_session::Blob_kind::world_save) {
					if (input) {
						load_world(blob);
					} else {
						friend_deferred_world = blob;
					}
				} else if (blob_kind == Friend_mode_session::Blob_kind::chunk_objects) {
					Friend_mode_apply_chunk(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::barge_step) {
					Friend_mode_apply_barge(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::actor_inventory) {
					Friend_mode_apply_inventory(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::object_speech) {
					Friend_mode_apply_object_speech(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::party_status) {
					Friend_mode_apply_party_status(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::game_clock) {
					Friend_mode_apply_clock(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::creature_list) {
					Friend_mode_apply_creature_list(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::journal) {
					Friend_mode_apply_journal(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::journal_locks) {
					Friend_mode_apply_journal_writers(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::journal_open) {
					Friend_mode_apply_journal_open(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::music) {
					Friend_mode_apply_music(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::projectile) {
					Friend_mode_apply_projectile(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::sprite_effect) {
					Friend_mode_apply_sprite(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::actor_health) {
					Friend_mode_apply_health(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::actor_hit) {
					Friend_mode_apply_hit(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::world_sound) {
					Friend_mode_apply_sound(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::story_flags) {
					Friend_mode_apply_story_flags(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::keyring) {
					Friend_mode_apply_keyring(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::pack_layout) {
					Friend_mode_apply_pack_layout(blob, -1);
				} else if (blob_kind == Friend_mode_session::Blob_kind::npc_roster) {
					Friend_mode_apply_npc_roster(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::scene) {
					Friend_mode_apply_scene(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::player_list) {
					Friend_mode_apply_player_list(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::guest_follow) {
					Friend_mode_apply_follow(blob);
				} else if (blob_kind == Friend_mode_session::Blob_kind::notice) {
					Friend_mode_session_notice(Qotc_note_read(blob));
				}
			}
			Friend_mode_session::Object_frame_event frame_event;
			while (friend_session.take_object_frame(frame_event)) {
				const Tile_coord tile(frame_event.tx, frame_event.ty, frame_event.tz);
				Game_object*     obj = Friend_find_door(tile, frame_event.shape, frame_event.old_frame);
				if (obj) {
					Friend_apply_object_change(obj, frame_event.new_shape, frame_event.new_frame);
				} else {
					cerr << "Friend Mode: no object for frame change at " << tile.tx << ',' << tile.ty << endl;
				}
			}
			// Without a companion, a guest only watches; it must not move
			// its local Avatar, which belongs to the host.
			// The host's scenes too (the opening, cutscenes): everyone
			// watches the Avatar, then plays on (2026-10-28).
			const bool spectating
					= guest_assigned_actor < 0 || !gwin->has_network_friend_control() || friend_host_scene;
			if (spectating != gwin->is_network_spectating()) {
				Actor* own = gwin->get_controlled_actor();
				if (spectating && own && own != gwin->get_main_actor()) {
					own->stop();    // Our walk ends where the scene begins.
				}
				gwin->set_network_spectating(spectating);
				friend_watched_npc = -1;    // Spectating starts (or ends) on the Avatar.
				if (!spectating && own && own != gwin->get_main_actor()) {
					// The scene is over: the view goes back to our companion.
					gwin->set_camera_actor(own);
					gwin->center_view(own->get_tile());
				}
			}
			if (spectating && friend_watched_npc >= 0) {
				// Follow the watched player; if they switched, spectate or left,
				// back to the Avatar.
				Actor* watched = gwin->get_npc(friend_watched_npc);
				const bool still_played = watched && !Friend_player_with_actor(watched).empty();
				if (!still_played) {
					friend_watched_npc = -1;
					gwin->set_camera_actor(gwin->get_main_actor());
					gwin->center_view(gwin->get_main_actor()->get_tile());
				} else if (watched->get_tile() != friend_watched_at) {
					const Tile_coord at = watched->get_tile();
					if (friend_watched_at.tx < 0 || friend_watched_at.distance(at) > 8) {
						gwin->center_view(at);
					} else {
						gwin->scroll_if_needed(watched, at);
					}
					friend_watched_at = at;
				}
			}
			if (friend_session.take_connection_lost()) {
				gwin->set_network_dialogue_paused(false);
				gwin->set_network_host_paused(false);
				gwin->release_friend_mode_control();
				guest_assigned_actor = -1;
				// Exult cannot return to the title menu mid-game, so close.
				Friend_mode_notice(Qotc_msg(friend_session.was_kicked()     ? qm::removed_closing
											: friend_session.host_stopped() ? qm::host_stopped
																			: qm::host_gone));
				guest_close_at = SDL_GetTicks() + 4000;
			}
			if (guest_close_at != 0 && SDL_GetTicks() >= guest_close_at) {
				quitting_time = QUIT_TIME_YES;
			}
			// Shift+Tab: the next companion in the host's list after ours
			// (the list is ours and the free ones, in party order).
			if (friend_cycle_requested && !gwin->is_network_dialogue_paused() && friend_session.take_roster_update()) {
				friend_cycle_requested           = false;
				const std::vector<uint32>& roster = friend_session.party_roster();
				const auto                 mine   = std::find(roster.begin(), roster.end(),
                                                    static_cast<uint32>(guest_assigned_actor));
				uint32                     next   = 0;
				bool                       found  = false;
				if (friend_cycle_wanted >= 0) {
					// Shift+click on a face: that one, if it is free.
					const uint32 wanted = static_cast<uint32>(friend_cycle_wanted);
					found = std::find(roster.begin(), roster.end(), wanted) != roster.end();
					next  = wanted;
					if (!found) {
						Actor*            npc  = gwin->get_npc(friend_cycle_wanted);
						const std::string name = npc ? npc->get_npc_name() : std::string(Qotc_msg(qm::that_companion));
						Friend_mode_notice(Qotc_msg(npc && gwin->is_remote_friend(npc) ? qm::is_another_players : qm::isnt_free, name));
					}
				} else if (mine == roster.end()) {
					found = !roster.empty();    // Spectating: the first free one.
					next  = found ? roster.front() : 0;
				} else if (roster.size() > 1) {
					found = true;
					next  = std::next(mine) == roster.end() ? roster.front() : *std::next(mine);
				}
				if (found) {
					friend_session.request_actor(next);
				} else if (friend_cycle_wanted < 0) {
					Friend_mode_notice(Qotc_msg(qm::none_free));
				}
				friend_cycle_wanted = -1;
			}
			// The picker waits out a host conversation (a companion can leave
			// the party in one).
			if (input && friend_picker_requested && !gwin->is_network_dialogue_paused()
				&& friend_session.take_roster_update()) {
				// J: pick a companion again (or a first one, if spectating).
				friend_picker_requested = false;
				friend_selection_shown  = true;
				const int selected = Select_friend_actor(friend_session.party_roster(), guest_assigned_actor >= 0);
				if (selected == friend_pick_spectate) {
					friend_spectate_requested = true;
					friend_session.request_actor(Friend_mode_session::spectate_actor);
				} else if (selected >= 0 && selected != guest_assigned_actor) {
					friend_session.request_actor(static_cast<uint32>(selected));
				} else if (selected >= 0) {
					cout << "Friend Mode: kept the same companion" << endl;
				}
			} else if (input && friend_session.roster_ready() && !friend_selection_shown) {
				friend_selection_shown = true;
				friend_session.take_roster_update();
				int selected = -1;
#ifdef FRIEND_TEST_KEYS
				// Test builds: the first companion, without the picker.
				if (std::getenv("QOTC_TEST_AUTOSTART") && !friend_session.party_roster().empty()) {
					selected = static_cast<int>(friend_session.party_roster().front());
				} else
#endif
					selected = Select_friend_actor(friend_session.party_roster());
				if (selected >= 0) {
					friend_session.request_actor(static_cast<uint32>(selected));
				} else {
					cout << "Friend Mode: no companion selected; spectating" << endl;
				}
			}
			if (friend_session.take_actor_rejected()) {
				// Taken by another guest (or the host is busy): pick again from
				// what is free now; the host has sent a fresh list.
				Friend_mode_notice(Qotc_msg(qm::companion_taken));
				friend_picker_requested = true;
			}
			uint32 assigned_actor = 0;
			if (friend_session.take_actor_assignment(assigned_actor)) {
				if (guest_assigned_actor >= 0 && guest_assigned_actor != static_cast<int>(assigned_actor)) {
					gwin->release_friend_mode_control();    // Switching companions.
					// The one we left now moves as the host says, like any NPC.
					guest_frozen_npcs.erase(guest_assigned_actor);
					guest_assigned_actor = -1;
					Friend_mode_apply_follow({0});
				}
				if (assigned_actor == Friend_mode_session::spectate_actor) {
					cout << "Friend Mode: spectating" << endl;
					if (!friend_spectate_requested) {
						friend_picker_requested = true;    // Lost it: pick another (the list follows).
					}
					friend_spectate_requested = false;
				} else if (!gwin->take_friend_mode_control(static_cast<int>(assigned_actor), true)) {
					cerr << "Friend Mode: assigned companion is unavailable in the local world" << endl;
					Friend_mode_notice(Qotc_msg(qm::cant_take_control));
				} else {
					guest_assigned_actor = static_cast<int>(assigned_actor);
					last_guest_request = gwin->get_controlled_actor()->get_tile();
				}
			}
			int tx = 0;
			int ty = 0;
			int tz = 0;
			int frame = 0;
			uint32 state_seq = 0;
			if (guest_assigned_actor >= 0 && friend_session.take_actor_state(tx, ty, tz, frame, state_seq)) {
				Actor* actor = gwin->get_npc(guest_assigned_actor);
				const Tile_coord state(tx, ty, tz);
				// The host echoes each step it accepts, a round trip late.  An
				// echo of a step we sent is ignored, or the companion is pulled
				// back while running.  That includes the latest one: over the
				// internet we may have taken the next step this frame without
				// sending it yet.  Anything else (a refused step, the leash, a
				// teleporter, the host's AI walking it) is the truth.
				const auto sent = std::find_if(guest_sent_steps.begin(), guest_sent_steps.end(),
						[state_seq](const std::pair<uint32, Tile_coord>& step) {
							return step.first == state_seq;
						});
				const bool echo = sent != guest_sent_steps.end() && sent->second == state;
				if (echo) {
					guest_sent_steps.erase(guest_sent_steps.begin(), sent);
					// Standing on our last step (nothing sent since): the host's
					// frames are ours to show, a swing in a fight (2026-11-09: each
					// update after our last step echoed it, so swings weren't drawn
					// until the host moved us).
					if (actor && guest_sent_steps.size() == 1 && actor->get_tile() == state && !actor->is_moving()
						&& actor->get_framenum() != frame) {
						actor->change_frame(frame);
					}
				} else if (actor && actor->get_tile() != state) {
					const Tile_coord at = actor->get_tile();
					cout << "Friend Mode: host put us at " << state.tx << ',' << state.ty << ',' << state.tz << " from "
						 << at.tx << ',' << at.ty << ',' << at.tz << " (step " << state_seq << ", sent " << guest_move_seq
						 << ")" << endl;
					// A long jump to beside the Avatar is the leash; anywhere else
					// it was a teleporter.
					const bool beckoned = actor->get_tile().distance_2d(state) > Game_window::friend_leash_warn_tiles
										  && gwin->get_main_actor()->get_tile().distance_2d(state) <= 4;
					if (actor->get_tile().distance(state) <= 2 && gwin->get_camera_actor() == actor) {
						// A step (the host's AI walks us while we follow, Y):
						// as our own steps are, the view scrolled first, then a
						// glide, which the view glides with.  Re-centering on
						// each tile jumped the view a tile at a time.
						gwin->scroll_if_needed(actor, state);
						Friend_glide_move(actor, [&]() {
							actor->move(state.tx, state.ty, state.tz);
						});
					} else {
						actor->move(state.tx, state.ty, state.tz);
						gwin->set_camera_actor(actor);
					}
					if (beckoned) {
						gwin->get_effects()->add_chat_text(Qotc_msg(qm::beckoned), actor);
					}
				}
				if (!echo && actor && actor->get_framenum() != frame) {
					actor->change_frame(frame);
				}
				if (!echo) {
					last_guest_request = state;
				}
			}
			if (friend_session.take_avatar_state(tx, ty, tz, frame)) {
				Main_actor* avatar = gwin->get_main_actor();
				const Tile_coord state(tx, ty, tz);
				if (avatar && avatar->get_tile() != state) {
					// The Avatar can't move during the host's conversation (its
					// main loop waits for the click), so a move long after the
					// last conversation message means we missed its end.
					if (gwin->is_network_dialogue_paused()
						&& SDL_GetTicks() - friend_dialogue_event_at > friend_dialogue_stale_ms) {
						cout << "Friend Mode: the Avatar moved; ending a conversation we never saw end" << endl;
						gwin->get_usecode()->get_conversation()->init_faces();
						gwin->set_network_dialogue_paused(false);
						gwin->set_all_dirty();
					}
					if (gwin->is_network_spectating() && friend_watched_npc >= 0) {
						Friend_glide_move(avatar, [&]() {
							avatar->Actor::move(state.tx, state.ty, state.tz);    // Watching another player.
						});
					} else if (gwin->is_network_spectating()) {
						// Watching: the view (and roofs) follow the Avatar.
						const Tile_coord from = avatar->get_tile();
						avatar->move(state.tx, state.ty, state.tz);
						if (from.distance(state) > 8) {
							gwin->center_view(state);
						} else {
							gwin->scroll_if_needed(avatar, state);
						}
					} else {
						// This is a remote visual update, not local camera movement.
						// Bypass Main_actor::move so Iolo's roof state remains local.
						Friend_glide_move(avatar, [&]() {
							avatar->Actor::move(state.tx, state.ty, state.tz);
						});
					}
				}
				if (avatar && avatar->get_framenum() != frame) {
					avatar->change_frame(frame);
				}
			}
			uint32 npc_num = 0;
			while (friend_session.take_npc_state(npc_num, tx, ty, tz, frame)) {
				if (static_cast<int>(npc_num) == guest_assigned_actor) {
					continue;    // Ours comes as our own actor state.
				}
				Actor* npc = gwin->get_npc(static_cast<int>(npc_num));
				const Tile_coord state(tx, ty, tz);
				friend_host_schedules[static_cast<int>(npc_num)] = ((frame >> 16) & 0xff) - 1;
				frame &= 0xffff;
				if (npc && guest_frozen_npcs.insert(static_cast<int>(npc_num)).second) {
					npc->set_schedule_type(Schedule::wait);
					npc->stop();
				}
				if (npc && npc->get_tile() != state) {
					Friend_glide_move(npc, [&]() {
						npc->move(state.tx, state.ty, state.tz);
					});
				}
				if (npc && npc->get_framenum() != frame) {
					npc->change_frame(frame);
				}
			}
			uint32 creature_num = 0;
			while (friend_session.take_creature_state(creature_num, tx, ty, tz, frame)) {
				Friend_mode_apply_creature_state(creature_num, Tile_coord(tx, ty, tz), frame);
			}
			Friend_mode_guest_creature_pass(false);
			uint32 speech_source = 0;
			std::string speech_text;
			bool speech_creature = false;
			while (friend_session.take_speech(speech_source, speech_creature, speech_text)) {
				Actor* speaker = speech_creature
						? static_cast<Actor*>(Friend_creature_by_id(speech_source))
						: gwin->get_npc(static_cast<int>(speech_source));
				if (speaker) {
					// Positional damage's notices go over a bark, as on the host.
					if (speech_text == Qotc_msg(qotc_msg_emotes + 2) || speech_text == Qotc_msg(qotc_msg_emotes + 1)) {
						gwin->get_effects()->remove_text_effect(speaker);
					}
					speaker->say(speech_text.c_str());
				}
			}
			Friend_mode_session::Dialogue_event dialogue_event;
			Conversation* conversation = gwin->get_usecode()->get_conversation();
			while (friend_session.take_dialogue_event(dialogue_event)) {
				friend_dialogue_event_at = SDL_GetTicks();
				if (dialogue_event.type == Friend_mode_session::Dialogue_event_type::begin
					|| dialogue_event.type == Friend_mode_session::Dialogue_event_type::end) {
					cout << "Friend Mode: host conversation "
						 << (dialogue_event.type == Friend_mode_session::Dialogue_event_type::begin ? "began" : "ended")
						 << endl;
				}
				switch (dialogue_event.type) {
				case Friend_mode_session::Dialogue_event_type::begin:
					gwin->set_network_dialogue_paused(true);
					conversation->init_faces();
					// The Avatar talks: our picks clear and our windows close,
					// as the host's do (2026-11-01).
					gwin->set_action_target(nullptr);
					friend_object_target.reset();
					gwin->get_gump_man()->close_all_gumps();
					gwin->set_all_dirty();
					break;
				case Friend_mode_session::Dialogue_event_type::end:
					conversation->init_faces();
					gwin->set_network_dialogue_paused(false);
					break;
				case Friend_mode_session::Dialogue_event_type::face:
					conversation->show_face(dialogue_event.a, dialogue_event.b, dialogue_event.c);
					break;
				case Friend_mode_session::Dialogue_event_type::face_frame:
					conversation->change_face_frame(dialogue_event.a, dialogue_event.b);
					break;
				case Friend_mode_session::Dialogue_event_type::remove_face:
					conversation->remove_face(dialogue_event.a);
					break;
				case Friend_mode_session::Dialogue_event_type::message:
					conversation->show_npc_message(dialogue_event.text.c_str(), true);    // Never waits.
					break;
				case Friend_mode_session::Dialogue_event_type::choices:
					conversation->show_remote_choices(dialogue_event.choices);
					break;
				case Friend_mode_session::Dialogue_event_type::clear_choices:
					conversation->clear_avatar_choices();
					break;
				case Friend_mode_session::Dialogue_event_type::number:
					conversation->show_remote_number(dialogue_event.a, dialogue_event.b, dialogue_event.c);
					break;
				}
			}
			if (guest_assigned_actor >= 0 && gwin->has_network_friend_control()) {
				Actor* actor = gwin->get_npc(guest_assigned_actor);
				Friend_mode_update_leash_zone(actor);
				const uint32 now = SDL_GetTicks();
				if (gwin->take_friend_leash_blocked() && actor && now - guest_leash_notice_at > 3000) {
					guest_leash_notice_at = now;
					gwin->get_effects()->add_chat_text(Qotc_msg(qm::return_to_avatar), actor);
				}
			}
			if (guest_assigned_actor >= 0 && !gwin->is_network_dialogue_paused()) {
				Actor* actor = gwin->get_npc(guest_assigned_actor);
				if (actor && actor->get_tile() != last_guest_request) {
					last_guest_request = actor->get_tile();
					cout << "Friend Mode: guest requested move to " << last_guest_request.tx << ','
						 << last_guest_request.ty << ',' << last_guest_request.tz << endl;
					guest_sent_steps.emplace_back(++guest_move_seq, last_guest_request);
					if (guest_sent_steps.size() > 64) {
						guest_sent_steps.pop_front();
					}
					friend_session.send_move_request(last_guest_request.tx, last_guest_request.ty,
							last_guest_request.tz, actor->get_framenum(), guest_move_seq);
				}
			}
		}
#ifdef USE_EXULTSTUDIO
		// Controller support: Delay's hook (the pad pointer, the triggers)
		// runs here too.  Windows builds have Exult Studio support, so
		// without it the pointer and triggers only worked in menus.
		if (Delay_hook) {
			Delay_hook();
		}
		Server_delay();    // Handle requests.
#else
		Delay();    // Wait a fraction of a second.
#endif
		// Mouse scale factor
		// int scale = gwin->get_fastmouse() ? 1 :
		//              gwin->get_win()->get_scale();

		// NOTE: the cursor layer is deliberately NOT hidden here. Hiding it for
		// the duration of the frame was a relic of the pre-layer renderer, where
		// the cursor was blitted into the frame buffer and had to be lifted off
		// before painting.
		Mouse::mouse_update = false;

		// Get current time.
		const uint32 ticks = SDL_GetTicks();
#if defined(_WIN32) && defined(USE_EXULTSTUDIO)
		if (input && ticks - Game::get_ticks() < 10) {
			// Reducing processor usage with a slight delay.
			SDL_Delay(10 - (ticks - Game::get_ticks()));
			return;
		}
#endif
		Game::set_ticks(ticks);
#ifdef DEBUG
		if (last_fps == 0 || ticks >= last_fps + 10000) {
			const double fps = (gwin->blits * 1000.0) / (ticks - last_fps);
			cerr << "***#ticks = " << ticks - last_fps << ", blits = " << gwin->blits << ", ";
			cerr << "FPS:  " << fps << endl;
			last_fps    = ticks;
			gwin->blits = 0;
		}
#endif

		SDL_Event event;
		while (input && !quitting_time && SDL_PollEvent(&event)) {
			Handle_event(event);
		}

		// Animate unless dormant.
		if (gwin->have_focus() && !dragging) {
			gwin->get_tqueue()->activate(ticks);
		}
		gwin->enforce_friend_mode_control_safety();

		// Moved this out of the animation loop, since we want movement to be
		// more responsive. Also, if the step delta is only 1 tile,
		// always check every loop
		if ((!gwin->is_moving() || gwin->get_step_tile_delta() == 1) && gwin->player_can_act_charmed()) {
			int       x  = Mouse::mouse()->get_mousex();
			int       y  = Mouse::mouse()->get_mousey();
			const int ms = SDL_GetMouseState(nullptr, nullptr);
			if (input && (SDL_BUTTON_RMASK & ms) && !right_on_gump && !friend_wasd_dx && !friend_wasd_dy) {
				gwin->start_actor(x, y, Mouse::mouse()->avatar_speed);
			} else if (ticks > last_rest) {
				const int resttime = ticks - last_rest;
				gwin->get_main_actor()->resting(resttime);

				Party_manager* party_man = gwin->get_party_man();
				const int      cnt       = party_man->get_count();
				for (int i = 0; i < cnt; i++) {
					const int party_member = party_man->get_member(i);
					Actor*    person       = gwin->get_npc(party_member);
					if (!person) {
						continue;
					}
					person->resting(resttime);
				}
				last_rest = ticks;
			}
		}

#ifdef FRIEND_TEST_KEYS
		// Test builds: QOTC_TEST_WALK on a guest walks by itself, east as
		// WASD does, then west as the pad does, to compare the two in the
		// glide log (QOTC_GLIDE_LOG).
		if (std::getenv("QOTC_TEST_WALK")
			&& (Friend_mode_is_guest() ? gwin->has_network_friend_control()
												&& gwin->get_controlled_actor() != gwin->get_main_actor()
									   : gwin->get_main_actor() && gwin->get_main_actor()->get_chunk())) {
			static uint32 walk_t0    = 0;
			static int    walk_phase = -1;
			if (!walk_t0) {
				walk_t0 = ticks;
			}
			const uint32 e     = ticks - walk_t0;
			const int    phase = e < 4000 ? 0 : e < 10000 ? 1 : e < 12000 ? 2 : e < 18000 ? 3 : 4;
			if (phase != walk_phase) {
				walk_phase = phase;
				Glide_log("%u TEST phase %d (%s)", ticks, phase,
						  phase == 1 ? "keys east" : phase == 3 ? "pad west" : "still");
				cout << "Friend Mode: test walk phase " << phase << endl;
				if (phase == 2 || phase == 4) {
					joy_aim_x = joy_aim_y = 0;
					gwin->stop_actor();
				}
			}
			// QOTC_TEST_LEAD=1 (2026-11-30): lead the first companion, as
			// Shift+Tab does, for the Avatar following in its place.
			if (static bool led = false; !led && std::getenv("QOTC_TEST_LEAD") && !Friend_mode_is_guest() && e > 1000) {
				led = true;
				Friend_mode_lead_next();
				cout << "Lead test: leading " << gwin->get_party_leader()->get_name() << endl;
			}
			// QOTC_TEST_GOTO=x,y,z: the Avatar there first; QOTC_TEST_E_SHAPE
			// logs what E makes of a shape there (no walking then).
			if (const char* go = std::getenv("QOTC_TEST_GOTO"); go && !Friend_mode_is_guest()) {
				static bool went = false;
				int         gx = 0, gy = 0, gz = 0;
				if (!went && std::sscanf(go, "%d,%d,%d", &gx, &gy, &gz) == 3) {
					went = true;
					gwin->teleport_party(Tile_coord(gx, gy, gz), false, -1, false);
				}
				if (phase == 2 && std::getenv("QOTC_TEST_E_SHAPE")) {
					static bool scanned = false;
					if (!scanned) {
						scanned = true;
						const auto found = Friend_object_candidates(gwin->get_main_actor());
						cout << "E test: " << found.size() << " offered:";
						for (Game_object* each : found) {
							cout << ' ' << each->get_shapenum();
						}
						cout << endl;
					}
				}
			} else if (std::getenv("QOTC_TEST_E_SHAPE")) {
				static bool scanned = false;
				if (phase == 2 && !scanned) {
					scanned          = true;
					Actor*     own   = gwin->get_controlled_actor();
					const auto found = Friend_object_candidates(own);
					cout << "E test (guest " << own->get_name() << "): " << found.size() << " offered:";
					for (Game_object* each : found) {
						cout << ' ' << each->get_shapenum();
					}
					cout << endl;
				}
			} else if (phase == 1) {
				gwin->start_actor(gwin->get_width() / 2 + 50, gwin->get_height() / 2, get_walking_speed(nullptr));
			} else if (phase == 3 && std::getenv("QOTC_TEST_LEAD")) {
				// Leading: back west with keys, to see the turn.
				gwin->start_actor(gwin->get_width() / 2 - 50, gwin->get_height() / 2, get_walking_speed(nullptr));
			} else if (phase == 3) {
				joy_aim_x        = gwin->get_width() / 2 - 50;
				joy_aim_y        = gwin->get_height() / 2;
				joy_speed_factor = Mouse::fast_speed_factor;
			}
		}
		// QOTC_TEST_RELOAD=<slot> (2026-11-30): the host loads that save
		// (-1: the game as it is) 20 s after a guest joins, as the Load
		// menu does (a guest crashed loading the world after a host load).
		if (const char* slot = std::getenv("QOTC_TEST_RELOAD"); slot && !Friend_mode_is_guest()) {
			static uint32 joined_at = 0;
			static bool   reloaded  = false;
			if (!reloaded && friend_session.connected()) {
				if (!joined_at) {
					joined_at = ticks;
				} else if (ticks - joined_at > 20000) {
					reloaded = true;
					cout << "Reload test: loading " << slot << endl;
					if (std::atoi(slot) >= 0) {
						gwin->restore_gamedat(std::atoi(slot));
					}
					gwin->read();
				}
			}
		}
		// QOTC_TEST_FIELDS=x,y,z (2026-12-12, host and guest): once a guest
		// is in, the host takes the party there; both sides log the fire,
		// sleep, poison and caltrops fields within 20 tiles every 2 s (Black
		// Gate's cave by Jhelom: fire eggs at 363,2803-2811).
		if (const char* spot = std::getenv("QOTC_TEST_FIELDS"); spot && friend_session.connected()
			&& gwin->get_main_actor() && gwin->get_main_actor()->get_chunk()
			&& (Friend_mode_is_guest() || !gwin->get_remote_friends().empty())) {
			static uint32 fields_t0  = 0;
			static uint32 fields_log = 0;
			static bool   went       = false;
			if (!fields_t0) {
				fields_t0 = ticks;
			}
			int fx = 0, fy = 0, fz = 0;
			if (!went && !Friend_mode_is_guest() && ticks - fields_t0 > 2000
				&& std::sscanf(spot, "%d,%d,%d", &fx, &fy, &fz) == 3) {
				went = true;
				gwin->teleport_party(Tile_coord(fx, fy, fz), false, -1, false);
				cout << "Fields test: party to " << fx << ',' << fy << ',' << fz << endl;
			}
			if (ticks - fields_log >= 2000) {
				fields_log = ticks;
				std::ostringstream line;
				const Tile_coord   at = gwin->get_main_actor()->get_tile();
				line << "Fields test " << (ticks - fields_t0) / 1000 << "s (Avatar " << at.tx << ',' << at.ty << "):";
				int count = 0;
				for (int shape : {895, 900, 902, 756}) {
					Game_object_vector found;
					gwin->get_main_actor()->find_nearby(found, shape, 20, 0);
					for (Game_object* each : found) {
						const Tile_coord t = each->get_tile();
						line << ' ' << shape << '@' << t.tx << ',' << t.ty;
						++count;
					}
				}
				line << " (" << count << ')';
				cout << line.str() << endl;
			}
		}
		// QOTC_TEST_WALLS=x,y,z (2026-12-18, host): takes the party there, then
		// compares where slimes split to (the old way and the new) against what
		// the Avatar can reach, and shuts one slime in a wall to see it freed.
		if (const char* spot = std::getenv("QOTC_TEST_WALLS"); spot && !Friend_mode_is_guest() && gwin->get_main_actor()
			&& gwin->get_main_actor()->get_chunk()) {
			static uint32           walls_t0   = 0;
			static int              walls_step = 0;
			static Game_object_weak walled;
			if (!walls_t0) {
				walls_t0 = ticks;
			}
			const uint32 e  = ticks - walls_t0;
			int          wx = 0, wy = 0, wz = 0;
			if (walls_step == 0 && e > 3000 && std::sscanf(spot, "%d,%d,%d", &wx, &wy, &wz) == 3) {
				walls_step = 1;
				gwin->teleport_party(Tile_coord(wx, wy, wz), false, -1, false);
			} else if (walls_step == 1 && e > 5000) {
				walls_step                = 2;
				constexpr int    slime    = 529;
				constexpr int    far      = 24;
				const Tile_coord avatar   = gwin->get_main_actor()->get_tile();
				const int        moves    = Map_chunk::get_move_flags(slime);
				auto             can_meet = [&](const Tile_coord& t) {
                    const Tile_coord near = Map_chunk::find_reachable_spot(avatar, t, far, slime, 0, moves, false);
                    return near.tx == t.tx && near.ty == t.ty;
				};
				int        tried = 0, old_bad = 0, new_bad = 0, new_none = 0, sealed = 0, new_sealed = 0;
				Tile_coord pocket(-1, -1, -1);
				for (int dy = -far / 2; dy <= far / 2; ++dy) {
					for (int dx = -far / 2; dx <= far / 2; ++dx) {
						const Tile_coord at(avatar.tx + dx, avatar.ty + dy, avatar.tz);
						if (!can_meet(at)) {
							continue;
						}
						const Game_object_shared one = Monster_actor::create(slime, at, Schedule::wait, Actor::chaotic);
						for (int i = 0; i < 4; ++i) {
							++tried;
							const Tile_coord was = Map_chunk::find_spot(at, 2, slime, 0, 1);
							if (was.tx >= 0 && !can_meet(was)) {
								++old_bad;
								const Game_object_shared in
										= Monster_actor::create(slime, was, Schedule::wait, Actor::chaotic);
								if (Map_chunk::is_sealed_in(in.get(), moves, 12)) {
									++sealed;
									pocket = was;
								}
								in->remove_this();
							}
							const Tile_coord now = Map_chunk::find_reachable_spot(at, at, 2, slime, 0, moves, true);
							if (now.tx < 0) {
								++new_none;
							} else if (!can_meet(now)) {
								++new_bad;
								const Game_object_shared in = Monster_actor::create(slime, now, Schedule::wait, Actor::chaotic);
								new_sealed += Map_chunk::is_sealed_in(in.get(), moves, 12);
								in->remove_this();
							}
						}
						one->remove_this();
					}
				}
				cout << "Walls test: " << tried << " splits; out of reach: old " << old_bad << " (" << sealed << " sealed in), new "
					 << new_bad << " (" << new_sealed << " sealed in); no room: new " << new_none << endl;
				if (pocket.tx >= 0) {
					const Game_object_shared in = Monster_actor::create(slime, pocket, Schedule::combat, Actor::chaotic);
					walled                      = weak_from_obj(in.get());
					if (!gwin->in_combat()) {
						gwin->toggle_combat();
					}
					cout << "Walls test: slime shut in at " << pocket.tx << ',' << pocket.ty << ',' << pocket.tz << endl;
				}
			} else if (walls_step == 2 && e > 12000) {
				walls_step = 3;
				if (const Game_object_shared in = walled.lock()) {
					const Tile_coord t = in->get_tile();
					cout << "Walls test: slime now at " << t.tx << ',' << t.ty << ',' << t.tz << endl;
				} else {
					cout << "Walls test: slime gone (killed)" << endl;
				}
			}
		}
		// QOTC_TEST_PAUSE=1 (2026-12-18, host and guest): once a guest is in,
		// the host drags part of a gold pile ("How many?"), then opens an item
		// menu and then a save-style menu, 4 s each; the guest logs whether
		// it is stopped.
		if (std::getenv("QOTC_TEST_PAUSE") && friend_session.connected() && gwin->get_main_actor()
			&& gwin->get_main_actor()->get_chunk() && (Friend_mode_is_guest() || !gwin->get_remote_friends().empty())) {
			static uint32 pause_t0   = 0;
			static int    pause_step = 0;
			static uint32 pause_log  = 0;
			static int    passes     = 0;
			if (!pause_t0) {
				pause_t0 = ticks;
			}
			++passes;
			const uint32 e = ticks - pause_t0;
			if (e - pause_log >= 1000) {
				pause_log = e;
				cout << "Pause test " << e / 1000 << "s: passes " << passes << (input ? "" : " (live)")
					 << (gwin->is_network_host_paused() ? " STOPPED" : " going") << endl;
				passes = 0;
			}
			auto escape_key = [] {
				SDL_Event key{};
				key.type     = SDL_EVENT_KEY_DOWN;
				key.key.key  = SDLK_ESCAPE;
				key.key.down = true;
				SDL_PushEvent(&key);
			};
			if (!Friend_mode_is_guest()) {
				static Game_object_weak pile;
				if (pause_step == 0 && e > 6000 && input) {
					pause_step                    = 1;
					const Game_object_shared gold = gwin->get_map()->create_ireg_object(644, 0);
					gold->modify_quantity(19);
					const Tile_coord at = Map_chunk::find_spot(gwin->get_main_actor()->get_tile(), 3, 644, 0, 1);
					gold->move(at);
					pile = weak_from_obj(gold.get());
					int px, py;
					gwin->get_shape_location(gold.get(), px, py);
					px -= 3;
					py -= 3;
					cout << "Pause test: dragging gold" << endl;
					const bool began = gwin->start_dragging(px, py) && gwin->drag(px + 24, py);
					cout << "Pause test: began " << began << endl;
					gwin->drop_dragged(px + 24, py, true);
					cout << "Pause test: slider closed; pile " << gold->get_quantity() << " at " << gold->get_tile().tx << ','
						 << gold->get_tile().ty << " from " << at.tx << ',' << at.ty << endl;
				} else if (pause_step == 1 && e > 10000) {
					pause_step = 2;
					escape_key();
				} else if (pause_step == 2 && e > 13000 && input) {
					pause_step = 3;
					if (const Game_object_shared gold = pile.lock()) {
						int px, py;
						gwin->get_shape_location(gold.get(), px, py);
						cout << "Pause test: item menu" << endl;
						Itemmenu_gump menu(gold.get(), px - 3, py - 3, 60, 60);
						Friend_mode_next_modal_live();
						gwin->get_gump_man()->do_modal_gump(&menu, Mouse::hand, menu.get_outline_painter());
						menu.cancel_menu();
						cout << "Pause test: item menu closed" << endl;
					}
				} else if (pause_step == 3 && e > 15000) {
					pause_step = 4;    // The pile vanishes while its menu is up.
					if (const Game_object_shared gold = pile.lock()) {
						gold->remove_this();
						gwin->set_all_dirty();
					}
				} else if (pause_step == 4 && e > 17000) {
					pause_step = 5;
					escape_key();
				} else if (pause_step == 5 && e > 20000 && input) {
					pause_step = 6;    // Not live: guests do stop.
					cout << "Pause test: a plain menu" << endl;
					bool escaped = false;
					SDL_AddTimer(
							4000,
							[](void*, SDL_TimerID, Uint32) -> Uint32 {
								SDL_Event key{};
								key.type     = SDL_EVENT_KEY_DOWN;
								key.key.key  = SDLK_ESCAPE;
								key.key.down = true;
								SDL_PushEvent(&key);
								return 0;
							},
							nullptr);
					gwin->get_gump_man()->prompt_for_number(0, 10, 1, 5, nullptr, &escaped);
					cout << "Pause test: plain menu closed" << endl;
				}
			}
		}
		// QOTC_TEST_DOCK=<tiles> (2026-12-12, host and guest; may be
		// negative): once a guest is in, the host takes the party to
		// Britain's ship, sets sail, waits for the crew to sit and the
		// planks to come up, pushes the ship that many tiles east (out from
		// the pier; negative: west), then presses Dock (frienddock.cc).
		// "6t": then sails back west and presses Dock under way.
		// Both sides log the planks and the ship each second.
		if (const char* push = std::getenv("QOTC_TEST_DOCK"); push && friend_session.connected()
			&& gwin->get_main_actor() && gwin->get_main_actor()->get_chunk()
			&& (Friend_mode_is_guest() || !gwin->get_remote_friends().empty())) {
			static uint32 dock_t0   = 0;
			static int    dock_step = 0;
			static uint32 dock_log  = 0;
			if (!dock_t0) {
				dock_t0 = ticks;
			}
			const uint32 e      = ticks - dock_t0;
			Main_actor*  avatar = gwin->get_main_actor();
			auto         nearest = [avatar](int shape) -> Game_object* {
                Game_object_vector found;
                avatar->find_nearby(found, shape, 30, 0);
                return found.empty() ? nullptr : found.front();
			};
			if (!Friend_mode_is_guest()) {
				static const uint32 at[] = {3000, 6000, 8000, 10000, 13000, 16000};
				// QOTC_TEST_DOCK=manual: only the trip and the deed.
				const int last = std::strcmp(push, "manual") == 0 ? 1 : 6;
				while (dock_step < last && e >= at[std::min(dock_step, 5)]) {
					Game_object* part = nullptr;
					switch (dock_step) {
					case 0: {
						gwin->teleport_party(Tile_coord(982, 1475, 0), false, -1, false);
						if (Game_object* sails = nearest(251)) {
							const Game_object_shared deed = Friend_test_kit_create(797, 0);
							deed->set_quality(sails->get_quality());
							avatar->add(deed.get(), true);
						}
						break;
					}
					case 1:    // Set sail: the planks come up.
						if ((part = nearest(251)) != nullptr) {
							cout << "Dock test: sails" << endl;
							part->activate();
						}
						break;
					case 2:
						break;
					case 3: {
						// Wait for the crew to sit: only then do the planks come
						// up and may the ship move (as for a player).
						if (nearest(150) != nullptr) {
							dock_t0 += 500;    // Again in half a second.
							goto dock_wait;
						}
						Game_object*  plank = nearest(781);
						Barge_object* barge = plank ? Get_barge(plank) : nullptr;
						if (barge) {
							const int away = std::atoi(push);    // Tiles east, out from the pier.
							barge->gather();
							Friend_mode_barge_nudged(barge);    // Guests follow.
							for (int i = 0; i < std::abs(away); ++i) {
								const Tile_coord t     = barge->get_tile();
								const bool       moved = barge->step(Tile_coord(t.tx + (away < 0 ? -1 : 1), t.ty, t.tz));
								cout << "Dock test: push " << (moved ? "ok" : "blocked") << endl;
								Friend_mode_barge_pass();    // Each step to guests.
							}
						}
						break;
					}
					case 4:    // QOTC_TEST_DOCK=<n>t: then sail back toward the pier.
						if (std::strchr(push, 't') != nullptr) {
							if (Game_object* plank = nearest(781)) {
								if (Barge_object* barge = Get_barge(plank)) {
									const Tile_coord t = barge->get_tile();
									cout << "Dock test: sailing west from " << t.tx << ',' << t.ty << endl;
									barge->travel_to_tile(Tile_coord(t.tx - 6, t.ty, t.tz), 100);
									dock_t0 -= 2600;    // Dock in 0.4 s, under way.
								}
							}
						}
						break;
					case 5:
						cout << "Dock test: Dock button " << (Friend_dock_ready() ? "shown" : "not shown") << endl;
						Friend_dock_now();
						break;
					default:
						break;
					}
					++dock_step;
				}
			dock_wait:;
			}
			if (e - dock_log >= 1000) {
				dock_log = e;
				std::ostringstream line;
				line << "Dock test " << e / 1000 << "s:";
				for (int shape : {150, 781}) {
					Game_object_vector found;
					avatar->find_nearby(found, shape, 40, 0);
					for (Game_object* each : found) {
						const Tile_coord t = each->get_tile();
						line << ' ' << shape << '@' << t.tx << ',' << t.ty << ',' << t.tz;
					}
				}
				if (Game_object* sails = nearest(251)) {
					if (Barge_object* barge = Get_barge(sails)) {
						line << " ship@" << barge->get_tile().tx << ',' << barge->get_tile().ty;
					}
				}
				cout << line.str() << endl;
			}
		}
		// QOTC_TEST_SHIP=1 (2026-12-12, host and guest): once a guest is in,
		// the host takes the party to Britain's ship, sets sail (which raises
		// the planks), sails, furls and lowers a plank; both sides log the
		// planks near the Avatar each second.
		if (std::getenv("QOTC_TEST_SHIP") && friend_session.connected() && gwin->get_main_actor()
			&& gwin->get_main_actor()->get_chunk() && (Friend_mode_is_guest() || !gwin->get_remote_friends().empty())) {
			static uint32 ship_t0   = 0;
			static int    ship_step = 0;
			static uint32 ship_log  = 0;
			if (!ship_t0) {
				ship_t0 = ticks;
			}
			const uint32 e      = ticks - ship_t0;
			Main_actor*  avatar = gwin->get_main_actor();
			auto         use    = [avatar](int shape) {
                Game_object_vector found;
                avatar->find_nearby(found, shape, 30, 0);
                if (found.empty()) {
                    cout << "Ship test: no " << shape << endl;
                    return;
                }
                cout << "Ship test: using " << shape << endl;
                found.front()->activate();
			};
			if (!Friend_mode_is_guest()) {
				static const uint32 at[] = {3000, 4000, 12000, 14000, 20000, 26000, 30000};
				while (ship_step < 7 && e >= at[ship_step]) {
					switch (ship_step) {
					case 0: {
						gwin->teleport_party(Tile_coord(982, 1475, 0), false, -1, false);
						Game_object_vector sails;
						avatar->find_nearby(sails, 251, 30, 0);
						if (!sails.empty()) {
							const Game_object_shared deed = Friend_test_kit_create(797, 0);
							deed->set_quality(sails.front()->get_quality());
							avatar->add(deed.get(), true);
						}
						break;
					}
					case 1:
						break;
					case 2:
						use(251);
						break;
					case 3:
						gwin->start_actor(gwin->get_width() / 2, gwin->get_height() / 2 + 80, get_walking_speed(nullptr));
						break;
					case 4:
						gwin->stop_actor();
						use(251);
						break;
					case 5:
						use(781);
						break;
					default:
						break;
					}
					++ship_step;
				}
			}
			if (e - ship_log >= 1000) {
				ship_log = e;
				std::ostringstream line;
				line << "Ship test " << e / 1000 << "s:";
				for (int shape : {150, 781}) {
					Game_object_vector found;
					avatar->find_nearby(found, shape, 40, 0);
					for (Game_object* each : found) {
						const Tile_coord t = each->get_tile();
						line << ' ' << shape << '@' << t.tx << ',' << t.ty << ',' << t.tz;
					}
				}
				Barge_object* riding = Friend_riding_barge();
				line << (riding ? " riding" : "");
				if (riding) {
					Game_object_vector found;
					avatar->find_nearby(found, 781, 40, 0);
					avatar->find_nearby(found, 150, 40, 0);
					for (Game_object* each : found) {
						line << (riding->is_grouped_member(each) ? " member" : " not-member");
					}
				}
				cout << line.str() << endl;
			}
		}
		// QOTC_TEST_READY=<shape> (2026-11-30): the host puts 5 of it in the
		// pack of each member already wearing it; a guest then readies that
		// pack stack as Space does (arrows onto arrows crashed a guest).
		if (const char* want = std::getenv("QOTC_TEST_READY")) {
			static uint32 ready_t0   = 0;
			static bool   ready_done = false;
			const int     shape      = std::atoi(want);
			if (!ready_t0) {
				ready_t0 = ticks;
			}
			if (!ready_done && !Friend_mode_is_guest() && ticks - ready_t0 > 3000 && gwin->get_main_actor()) {
				ready_done = true;
				std::vector<Actor*> members{gwin->get_main_actor()};
				for (int i = 0; i < gwin->get_party_man()->get_count(); ++i) {
					members.push_back(gwin->get_npc(gwin->get_party_man()->get_member(i)));
				}
				for (Actor* each : members) {
					Container_game_object* pack = each ? Friend_pack_of(each) : nullptr;
					bool                   worn = false;
					for (int s = 0; each && s < 18; ++s) {
						Game_object* on = each->get_readied(s);
						worn            = worn || (on && on->get_shapenum() == shape);
					}
					if (worn && pack && pack != each) {
						const Game_object_shared extra = gwin->get_map()->create_ireg_object(shape, 0);
						extra->modify_quantity(4);
						pack->add(extra.get(), true);
						cout << "Ready test: 5 of " << shape << " into " << each->get_name() << "'s pack" << endl;
					}
				}
			} else if (!ready_done && Friend_mode_is_guest() && gwin->has_network_friend_control()
					   && gwin->get_controlled_actor() != gwin->get_main_actor() && ticks - ready_t0 > 15000) {
				ready_done            = true;
				Actor*                 own  = gwin->get_controlled_actor();
				Container_game_object* pack = Friend_pack_of(own);
				Game_object*           obj  = nullptr;
				if (pack && pack != own) {
					Game_object_vector found;
					pack->get_objects(found, shape, c_any_qual, c_any_framenum);
					for (Game_object* each : found) {
						obj = each->get_owner() == pack ? each : obj;
					}
				}
				cout << "Ready test (guest " << own->get_name() << "): " << (obj ? "readying" : "none in pack") << endl;
				if (obj) {
					Friend_mode_equip(own, obj, nullptr);
					cout << "Ready test: done" << endl;
				}
			}
		}
#endif
		// WASD movement: walk toward the held keys every frame, as the arrow
		// keys do (two keys walk diagonally), so a new direction takes effect
		// at once.  Read from the keyboard itself, so a key let go while a
		// menu or another window had it never sticks.
		if (input && Friend_wasd_movement) {
			const bool*      keys   = SDL_GetKeyboardState(nullptr);
			const SDL_Keymod mod    = SDL_GetModState();
			const bool       typing = friend_chat_active || Notebook_gump::get_instance()
								|| (mod & (SDL_KMOD_SHIFT | SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) || !gwin->have_focus()
								|| dragging;
			const int dx = typing ? 0 : (keys[SDL_SCANCODE_D] ? 1 : 0) - (keys[SDL_SCANCODE_A] ? 1 : 0);
			const int dy = typing ? 0 : (keys[SDL_SCANCODE_S] ? 1 : 0) - (keys[SDL_SCANCODE_W] ? 1 : 0);
			if ((dx || dy) && gwin->player_can_act_charmed()) {
				if (!friend_wasd_dx && !friend_wasd_dy) {
					Friend_mode_walking_stops_attack();
				}
				gwin->start_actor(gwin->get_width() / 2 + 50 * dx, gwin->get_height() / 2 + 50 * dy, get_walking_speed(nullptr));
			} else if ((friend_wasd_dx || friend_wasd_dy) && !gwin->get_moving_barge()) {
				// Let go.  A ship sails on its short way, as with the arrow
				// keys (2026-12-08): stopping it the moment a tap turned it cut
				// the view's catch-up glide short, and the ship jumped.
				gwin->stop_actor();
			}
			friend_wasd_dx = dx;
			friend_wasd_dy = dy;
		}
		Friend_close_door_behind();
		Friend_mode_check_target();
		Friend_mode_check_open_pick();

		// handle delayed showing of clicked items (wait for possible dblclick)
		if (show_items_clicked && ticks > show_items_time) {
			gwin->show_items(show_items_x, show_items_y, false);
			show_items_clicked = false;
		}

		Friend_mode_name_new_windows();
		if (input) {
			Controller_frame();    // Controller support: held buttons.
		}
		Controller_spellbook_hint();
		if (input && (joy_aim_x != 0 || joy_aim_y != 0) && Controller_left_stick_centred()) {
			// Controller support: the stick was let go while a menu or a
			// conversation had the events.
			gwin->stop_actor();
			joy_aim_x = 0;
			joy_aim_y = 0;
		}
		if (input && (joy_aim_x != 0 || joy_aim_y != 0)) {
			// Calculate the player speed: by the push, but no faster than
			// the keys go (R's run or walk, slower in combat).
			// Friend Mode (2026-11-29): the first moment of a push at the
			// keys' speed: the stick passes the slow part on its way out,
			// and the first step, slow, held up the rest (it felt sluggish
			// to start).
			const bool just_pushed = SDL_GetTicks() - joy_walk_started < 200;
			const int  speed       = just_pushed ? get_walking_speed(nullptr)
												 : std::max(200 * gwin->get_std_delay()
																	 / static_cast<int>(joy_speed_factor),
															 get_walking_speed(nullptr));

			// [re]start moving
			gwin->start_actor(joy_aim_x, joy_aim_y, speed);
		}

		gwin->get_clock()->light_fade_frame();    // Night light changing.
		// Smooth walking: repaint actors gliding between tiles, and glide
		// the view on the camera actor's steps (in place of smooth
		// scrolling, except on a moving ship or cart).
		gwin->update_gliders();
		Barge_object* glide_barge = gwin->get_moving_barge();
		const bool    view_glides = input && gwin->is_smooth_walk()
								 && !(glide_barge && glide_barge->contains(gwin->get_main_actor()));
		const bool    didglide    = view_glides && gwin->paint_camera_glide();

		// Lerping stuff...
		const int lerp    = (input && !view_glides) ? gwin->is_lerping_enabled() : 0;
		bool      didlerp = false;

		// Update gumps every frame (drives auto-repeat for held
		// slider/spinner arrows).  Must run even when nothing is dirty.
		if (!gwin->main_actor_dont_move()) {
			gwin->get_gump_man()->update_gumps();
		}

		if (lerp) {
			// Always repaint,
			Actor*        act   = gwin->get_camera_actor();
			Barge_object* barge = gwin->get_moving_barge();

			const bool slow_walk = !barge && act && act->get_frame_time() * 2 >= 3 * gwin->get_std_delay();

			// Force a reset if position changed
			if (last_x != gwin->get_scrolltx() || last_y != gwin->get_scrollty()) {
				// printf ("%i: %i -> %i, %i -> %i\n", ticks, last_x,
				// gwin->get_scrolltx(), last_y, gwin->get_scrollty());
				gwin->lerp_reset();
				last_repaint = ticks;
				// A real step happened, so any pending stop-glide shortening no
				// longer applies; allow it to fire again once we next stop.
				lerp_stop_anchored = false;
				const int ft       = (barge && barge->contains(gwin->get_main_actor())) ? barge->get_frame_time()
																						: (act ? act->get_frame_time() : 0);
				if (ft > 0) {
					lerp_mswait = (ft * lerp) / 100;
				}
			}
			last_x = gwin->get_scrolltx();
			last_y = gwin->get_scrollty();

			int mswait = lerp_mswait;
			if (mswait <= 0) {
				mswait = (gwin->get_std_delay() * lerp) / 100;
			}

			// Shorten the final catch-up glide once the camera actor has
			// stopped.
			if (!lerp_stop_anchored && lerp_mswait > 0 && !gwin->is_moving()) {
				const int stopwait = (gwin->get_std_delay() * lerp) / 100;
				if (stopwait > 0 && stopwait < mswait) {
					int factor = ((ticks - last_repaint) * 0x10000) / mswait;
					if (factor < 0) {
						factor = 0;
					}
					if (factor > 0x10000) {
						factor = 0x10000;
					}
					// Pick last_repaint so the factor is unchanged right now but
					// advances at the faster (stopwait) rate from here on.
					last_repaint = ticks - (factor * stopwait) / 0x10000;
					lerp_mswait  = stopwait;
					mswait       = stopwait;
				}
				lerp_stop_anchored = true;
			}

			// Is lerping (smooth scrolling) enabled
			if (mswait && ticks < (last_repaint + mswait * 2)) {
				// Slow walk doesn't use smooth scrolling.
				const int factor = slow_walk ? 0x10000 : ((ticks - last_repaint) * 0x10000) / mswait;
				gwin->paint_lerped(factor);
				didlerp = true;
			}
		}
		if ((!lerp || !didlerp) && !didglide) {    // No lerping
			if (Relight::fading()) {
				gwin->set_all_dirty();    // Shadows fading as fog comes or goes.
			}
			if (gwin->is_dirty()) {    // Note the ending else in the above #if!
				gwin->paint_dirty();
				if (!input) {
					gwin->get_gump_man()->paint_live_overlay();
				}
			}
			// Reset it for lerping.
			last_x = last_y = -1;
		}
		// update mousecursor appearance if needed
		if (input && last_speed_cursor + 100 < SDL_GetTicks() && !dragging) {
			last_speed_cursor = SDL_GetTicks();
			Mouse::mouse()->set_speed_cursor();
			Mouse::mouse_update = true;
		}
		Mouse::mouse()->show();    // Re-display mouse.
		gwin->rotatecolours();
		Friend_mode_paint_maps();
		// The targeting range circle was taken out after testing (2026-10-20):
		// it cluttered the view; Q says "No target in range" instead.
		if (Combat::is_paused() && Friend_mode_in_session()) {
			Combat::resume();    // Paused before co-op began: no pausing in co-op.
		}
		Friend_class_frame();
		Friend_battle_frame();
		Friend_mode_face_hover_frame();
		if (!Friend_mode_is_guest()) {
			Friend_mode_hold_frame();
			Friend_mode_weather_remark_frame();
			Friend_ammo_frame();    // Archers pick up spent arrows and bolts.
			Friend_dock_frame();    // A ship sliding to land its gangplank.
			Friend_mode_lead_watch_frame();
			// Leading a companion: the guests' leash (none while the Avatar is played).
			Actor* led = Friend_mode_led_companion();
			Friend_mode_update_leash_zone(led);
			static uint32 lead_leash_notice_at = 0;
			const uint32  now                  = SDL_GetTicks();
			if (gwin->take_friend_leash_blocked() && led && now - lead_leash_notice_at > 3000) {
				lead_leash_notice_at = now;
				gwin->get_effects()->add_chat_text(Qotc_msg(qm::return_to_avatar), led);
			}
		}
		Friend_mode_paint_target_arrow();
		Friend_mode_paint_leash_arrow();
		Friend_mode_paint_dialogue_wait();
		Friend_mode_paint_chat_input();
		Friend_mode_paint_chat_log();
		Friend_mode_paint_player_list();
		{
			// Controller support: under the open spellbook or journal, how to
			// turn the pages (its shoulders, as printed on the pad).
			Gump* book = nullptr;
			if (Controller_last_input_is_pad()) {
				book = Controller_open_spellbook();
				if (!book) {
					book = Controller_open_journal();    // The journal too (2026-11-29).
				}
			}
			if (book) {
				const TileRect area = book->get_rect();
				int            note_x;
				int            note_y;
				gwin->get_win()->game_to_screen(area.x + area.w / 2, area.y + area.h + 8, false, note_x, note_y);
				Controller_paint_note(Qotc_msg(qm::turn_the_page, {Controller_button_name(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER),
											  Controller_button_name(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)}),
									  note_x, note_y);
			} else {
				Controller_paint_note({}, 0, 0);
			}
		}
		{
			// Controller support: a radial menu, round the Avatar.  One open
			// as the host's conversation or pause begins closes, unused.
			if (Controller_ring_is_open() && (gwin->is_network_dialogue_paused() || gwin->is_network_host_paused())) {
				Controller_ring_cancel();
			}
			int ring_x;
			int ring_y;
			gwin->get_win()->game_to_screen(gwin->get_width() / 2, gwin->get_height() / 2, false, ring_x, ring_y);
			Controller_ring_paint(ring_x, ring_y);
		}

		if (!gwin->show() &&          // Blit to screen if necessary.
			Mouse::mouse_update) {    // If not, did mouse change?
			Mouse::mouse()->blit_dirty();
		}
	}
}

static void Handle_events() {
	while (!quitting_time) {
		Main_loop_pass(true);
	}
}

// Co-op: a cursor or short list doesn't stop anyone (2026-11-06): the world, the
// sync and the guests carry on under it.  Not during a host's conversation or
// a main menu, which stop everyone anyway; nor one inside another's pass.
static bool friend_in_live_pass  = false;
static bool friend_next_modal_live = false;

static bool Friend_mode_live_allowed() {
	return Friend_mode_in_session() && !friend_in_live_pass && !friend_host_paused_sent && !friend_host_dialogue_active
		   && !gwin->is_network_dialogue_paused();
}

bool Friend_mode_in_live_pass() {
	return friend_in_live_pass;
}

void Friend_mode_live_pass() {
	if (!friend_in_live_pass && !quitting_time) {
		friend_in_live_pass = true;
		Main_loop_pass(false);
		friend_in_live_pass = false;
	}
}

void Friend_mode_next_modal_live() {
	friend_next_modal_live = true;
}

bool Friend_mode_take_modal_live() {
	const bool asked = std::exchange(friend_next_modal_live, false);
	return asked && Friend_mode_live_allowed();
}

bool Translate_keyboard(const SDL_Event& event, SDL_Keycode& chr, SDL_Keycode& unicode, bool numpad) {
	unicode = 0;

	if (event.type == SDL_EVENT_TEXT_INPUT) {
		// Convert UTF-8 to UCS-4
		chr = SDLK_UNKNOWN;
		if ((event.text.text[0] & 0x80) == 0x00) {
			unicode = event.text.text[0];
		} else if ((event.text.text[0] & 0xE0) == 0xC0 && (event.text.text[1] & 0xC0) == 0x80) {
			unicode = ((event.text.text[0] & 0x1F) << 6) | ((event.text.text[1] & 0x3F));
		} else if (
				(event.text.text[0] & 0xF0) == 0xE0 && (event.text.text[1] & 0xC0) == 0x80 && (event.text.text[2] & 0xC0) == 0x80) {
			unicode = ((event.text.text[0] & 0x0F) << 12) | ((event.text.text[1] & 0x3F) << 6) | ((event.text.text[2] & 0x3F));
		} else if (
				(event.text.text[0] & 0xF8) == 0xF0 && (event.text.text[1] & 0xC0) == 0x80 && (event.text.text[1] & 0xC0) == 0x80
				&& (event.text.text[1] & 0xC0) == 0x80) {
			unicode = ((event.text.text[0] & 0x07) << 18) | ((event.text.text[1] & 0x3F) << 12) | ((event.text.text[2] & 0x3F) << 6)
					  | ((event.text.text[3] & 0x3F));
		} else {    // Invalid UTF-8
			unicode = 0;
		}
	} else if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) {
		// Handle Shift all variants, Simulate NumLock set
		chr     = event.key.key;
		unicode = SDL_GetKeyFromScancode(event.key.scancode, (event.key.mod & (SDL_KMOD_SHIFT | SDL_KMOD_CAPS)), false);
		unicode = (unicode & SDLK_SCANCODE_MASK ? 0 : unicode);
	} else {
		return false;
	}
	if (numpad) {
		// Extract Numeric Keypad UCS-4
		const bool numlock_active = (event.key.mod & SDL_KMOD_NUM) != 0;
		switch (event.key.scancode) {
		case SDL_SCANCODE_KP_ENTER:
			chr     = SDLK_RETURN;
			unicode = SDLK_RETURN;
			break;
		case SDL_SCANCODE_KP_PLUS:
			chr     = SDLK_PLUS;
			unicode = '+';
			break;
		case SDL_SCANCODE_KP_MINUS:
			chr     = SDLK_MINUS;
			unicode = '-';
			break;
		case SDL_SCANCODE_KP_MULTIPLY:
			chr     = SDLK_ASTERISK;
			unicode = '*';
			break;
		case SDL_SCANCODE_KP_DIVIDE:
			chr     = SDLK_SLASH;
			unicode = '/';
			break;
		case SDL_SCANCODE_KP_PERIOD:
			if (numlock_active) {
				chr     = SDLK_PERIOD;
				unicode = '.';
			} else {
				chr     = SDLK_DELETE;
				unicode = 0;
			}
			break;
		case SDL_SCANCODE_KP_0:
			if (numlock_active) {
				chr     = SDLK_0;
				unicode = '0';
			} else {
				chr     = SDLK_INSERT;
				unicode = 0;
			}
			break;
		case SDL_SCANCODE_KP_1:
			if (numlock_active) {
				chr     = SDLK_1;
				unicode = '1';
			} else {
				chr     = SDLK_END;
				unicode = 0;
			}
			break;
		case SDL_SCANCODE_KP_2:
			if (numlock_active) {
				chr     = SDLK_2;
				unicode = '2';
			} else {
				chr     = SDLK_DOWN;
				unicode = 0;
			}
			break;
		case SDL_SCANCODE_KP_3:
			if (numlock_active) {
				chr     = SDLK_3;
				unicode = '3';
			} else {
				chr     = SDLK_PAGEDOWN;
				unicode = 0;
			}
			break;
		case SDL_SCANCODE_KP_4:
			if (numlock_active) {
				chr     = SDLK_4;
				unicode = '4';
			} else {
				chr     = SDLK_LEFT;
				unicode = 0;
			}
			break;
		case SDL_SCANCODE_KP_5:
			if (numlock_active) {
				chr     = SDLK_5;
				unicode = '5';
			} else {
				chr     = SDLK_CLEAR;
				unicode = 0;
			}
			break;
		case SDL_SCANCODE_KP_6:
			if (numlock_active) {
				chr     = SDLK_6;
				unicode = '6';
			} else {
				chr     = SDLK_RIGHT;
				unicode = 0;
			}
			break;
		case SDL_SCANCODE_KP_7:
			if (numlock_active) {
				chr     = SDLK_7;
				unicode = '7';
			} else {
				chr     = SDLK_HOME;
				unicode = 0;
			}
			break;
		case SDL_SCANCODE_KP_8:
			if (numlock_active) {
				chr     = SDLK_8;
				unicode = '8';
			} else {
				chr     = SDLK_UP;
				unicode = 0;
			}
			break;
		case SDL_SCANCODE_KP_9:
			if (numlock_active) {
				chr     = SDLK_9;
				unicode = '9';
			} else {
				chr     = SDLK_PAGEUP;
				unicode = 0;
			}
			break;
		default:
			break;
		}
	}
	return (event.key.key != SDLK_LSHIFT && event.key.key != SDLK_RSHIFT && event.key.key != SDLK_CAPSLOCK
			&& event.key.key != SDLK_RCTRL && event.key.key != SDLK_LCTRL && event.key.key != SDLK_RALT
			&& event.key.key != SDLK_LALT && event.key.key != SDLK_LGUI && event.key.key != SDLK_RGUI && event.key.key != SDLK_MODE
			&& event.key.key != SDLK_NUMLOCKCLEAR);
}

// The chat line: Enter or "/" opens it (not while writing in the journal), typing,
// Tab completion, Enter sends, Escape closes.  From Handle_event, and on the
// host also while a conversation waits for a click.  True if the event was
// the chat line's.
static bool Friend_mode_chat_event(SDL_Event& event) {
	if (friend_session.connected()) {
		if (friend_chat_active) {
			if (event.type == SDL_EVENT_TEXT_INPUT) {
				// The "/" that opened the line may also arrive as text.
				const bool repeat_slash = friend_chat_slash_typed && std::string(event.text.text) == "/";
				friend_chat_slash_typed = false;
				if (repeat_slash) {
					return true;
				}
				Friend_typed_text(friend_chat_text, event.text.text, 80);
				gwin->set_all_dirty();
				return true;
			}
			if (event.type == SDL_EVENT_KEY_DOWN) {
				friend_chat_slash_typed = false;
				if (event.key.key == SDLK_ESCAPE) {
					friend_chat_active = false;
					friend_chat_text.clear();
					SDL_StopTextInput(gwin->get_win()->get_screen_window());
					gwin->set_all_dirty();
				} else if (event.key.key == SDLK_TAB) {
					Friend_mode_complete_chat(friend_chat_text);    // Player names, commands.
					gwin->set_all_dirty();
				} else if (event.key.key == SDLK_BACKSPACE) {
					if (!friend_chat_text.empty()) {
						friend_chat_text.pop_back();
						gwin->set_all_dirty();
					}
				} else if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) {
					if (!friend_chat_text.empty()) {
						Friend_mode_send_chat_line(friend_chat_text);
						friend_session.poll();
					}
					friend_chat_active = false;
					friend_chat_text.clear();
					SDL_StopTextInput(gwin->get_win()->get_screen_window());
					gwin->set_all_dirty();
				}
				return true;
			}
			if (event.type == SDL_EVENT_KEY_UP) {
				return true;
			}
		} else if (event.type == SDL_EVENT_KEY_DOWN
				   && (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER
					   || (event.key.key == SDLK_SLASH && !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI))))
				   && !Notebook_gump::get_instance()) {    // Enter in the journal is a new line.
			// "/" opens it with "/" typed, for a command (/w, /wave).
			friend_chat_active      = true;
			friend_chat_slash_typed = event.key.key == SDLK_SLASH;
			friend_chat_text        = friend_chat_slash_typed ? "/" : "";
			gwin->stop_actor();
			SDL_StartTextInput(gwin->get_win()->get_screen_window());
			gwin->set_all_dirty();
			return true;
		}
	}
	return false;
}

// Ctrl pressed and let go with nothing between, while there is a pick:
// the Space of a Ctrl+Space another app took (2026-12-07).  Twice within
// four seconds, and U takes over in the hint (Friend_third_key).
static void Friend_watch_lone_ctrl(const SDL_Event& event) {
	static bool   alone     = false;
	static uint32 first_tap = 0;
	const bool    ctrl_key  = (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP)
							&& (event.key.scancode == SDL_SCANCODE_LCTRL || event.key.scancode == SDL_SCANCODE_RCTRL);
	if (event.type == SDL_EVENT_KEY_DOWN) {
		if (!event.key.repeat) {
			alone = ctrl_key;
		}
		return;
	}
	if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_WHEEL
		|| event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
		alone = false;
		return;
	}
	if (event.type != SDL_EVENT_KEY_UP || !ctrl_key || !std::exchange(alone, false)) {
		return;
	}
	const bool pick = friend_object_target.lock() || gwin->get_action_target();
	if (!Friend_keyboard_targeting || !pick || friend_chat_active || Notebook_gump::get_instance()
		|| Friend_ctrl_space_taken()) {
		return;
	}
	const uint32 now = SDL_GetTicks();
	if (first_tap && now - first_tap <= 4000) {
		first_tap = 0;
		Friend_set_ctrl_space_taken(true);
	} else {
		first_tap = now;
	}
}

/*
 *  Handle an event.  This should work for all platforms, and should only
 *  be called in 'normal' and 'gump' modes.
 */

static void Handle_event(SDL_Event& event) {
	Friend_watch_lone_ctrl(event);
	if (Controller_event(event)) {
		return;    // Controller support: a pad's button (Controller_run).
	}
	// A guest during the Avatar's conversation: E and Shift+E (or the
	// arrows, up and down a row) move a highlight through the choices,
	// Space suggests it (as a click does).
	const SDL_Scancode dialogue_keys[]
			= {SDL_SCANCODE_E, SDL_SCANCODE_SPACE, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN};
	if (Friend_mode_is_guest() && event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat && !friend_chat_active
		&& gwin->is_network_dialogue_paused()
		&& std::find(std::begin(dialogue_keys), std::end(dialogue_keys), event.key.scancode) != std::end(dialogue_keys)
		&& !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI))) {
		Conversation* conversation = gwin->get_usecode()->get_conversation();
		if (conversation && conversation->choices_shown()) {
			if (event.key.scancode == SDL_SCANCODE_E) {
				conversation->move_highlight((event.key.mod & SDL_KMOD_SHIFT) ? -1 : 1);
			} else if (event.key.scancode == SDL_SCANCODE_LEFT || event.key.scancode == SDL_SCANCODE_RIGHT) {
				conversation->move_highlight(event.key.scancode == SDL_SCANCODE_LEFT ? -1 : 1);
			} else if (event.key.scancode == SDL_SCANCODE_UP || event.key.scancode == SDL_SCANCODE_DOWN) {
				conversation->move_highlight_row(event.key.scancode == SDL_SCANCODE_UP ? -1 : 1);
			} else {
				const int choice = conversation->get_highlight();
				if (choice >= 0 && choice < conversation->get_num_answers()) {
					friend_session.send_suggestion(friend_session.local_player(), conversation->get_answer(choice));
				}
			}
			return;
		}
	}
	if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_R && !event.key.repeat
		&& !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI | SDL_KMOD_SHIFT)) && !friend_chat_active
		&& !Notebook_gump::get_instance()) {
		// R: keys run, or walk (get_walking_speed).  2026-10-23, was Caps
		// Lock, which capitalised chat too.  The status bar style moved to
		// Shift+R.  Each machine's own, kept in the config.
		Friend_mode_toggle_running();
		return;
	}
	if (Friend_keyboard_targeting && event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE
		&& !event.key.repeat && !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI | SDL_KMOD_SHIFT))
		&& !friend_chat_active && !Notebook_gump::get_instance() && Friend_mode_escape_clears_pick()) {
		return;    // Escape: the pick first; then windows, then the menu.
	}
	if (Friend_keyboard_targeting && event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_Q
		&& !event.key.repeat && !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !friend_chat_active
		&& !Notebook_gump::get_instance()) {
		Friend_mode_cycle_target((event.key.mod & SDL_KMOD_SHIFT) ? -1 : 1);    // Q: the next one.
		return;
	}
	if (Friend_keyboard_targeting && event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_SPACE
		&& !event.key.repeat && (event.key.mod & SDL_KMOD_CTRL)
		&& !(event.key.mod & (SDL_KMOD_SHIFT | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !friend_chat_active
		&& !Notebook_gump::get_instance()) {
		Friend_set_ctrl_space_taken(false);    // It gets here after all.
		Friend_mode_third_key();               // Ctrl+Space: the third action, or the item menu.
		return;
	}
	if (Friend_keyboard_targeting && event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_U && !event.key.repeat
		&& !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI | SDL_KMOD_SHIFT)) && !friend_chat_active
		&& !Notebook_gump::get_instance()) {
		Friend_mode_third_key();    // U: as Ctrl+Space, for when another app takes that.
		return;
	}
	if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_C && !event.key.repeat
		&& (event.key.mod & SDL_KMOD_CTRL) && !(event.key.mod & (SDL_KMOD_SHIFT | SDL_KMOD_ALT | SDL_KMOD_GUI))
		&& !friend_chat_active && !Notebook_gump::get_instance() && !cheat.in_map_editor()) {
		if (Friend_orders_available()) {
			Friend_orders_request();    // Ctrl+C: battle orders (LT + Y on the pad).
		} else if (!Friend_mode_is_guest()) {
			Mouse::mouse()->flash_shape(Mouse::redx);
		}
		return;
	}
	if (Friend_keyboard_targeting && event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_SPACE
		&& !event.key.repeat && !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) && !friend_chat_active
		&& !Notebook_gump::get_instance()
		&& Friend_mode_space(event.key.mod & SDL_KMOD_SHIFT, event.key.mod & SDL_KMOD_ALT)) {
		return;    // Space: talk to, use or attack the pick.
	}
	if (Friend_keyboard_targeting && event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_E
		&& !event.key.repeat && !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !friend_chat_active
		&& !Notebook_gump::get_instance()) {
		Friend_mode_cycle_object((event.key.mod & SDL_KMOD_SHIFT) ? -1 : 1);    // E: the next thing.
		return;
	}
	if (event.type == SDL_EVENT_KEY_DOWN && (event.key.mod & SDL_KMOD_CTRL) && !event.key.repeat
		&& !(event.key.mod & (SDL_KMOD_SHIFT | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !friend_chat_active
		&& !Notebook_gump::get_instance() && event.key.scancode >= SDL_SCANCODE_1
		&& event.key.scancode <= SDL_SCANCODE_3) {
		// Ctrl+1 to Ctrl+3: the skill or spell bar's slots (2026-10-23).  With
		// the Avatar's spellbook open, the bookmarked spell goes on that slot.
		const int       slot = event.key.scancode - SDL_SCANCODE_1;
		Spellbook_gump* book = Controller_open_spellbook();
		if (book && book->bookmarked_spell() >= 0 && !Friend_mode_is_guest()) {
			Friend_class_set_avatar_slot(slot, book->bookmarked_spell());
			return;
		}
		if (!Friend_class_use_slot(slot)) {
			Mouse::mouse()->flash_shape(Mouse::redx);
		}
		return;
	}
	if (event.type == SDL_EVENT_KEY_DOWN && (event.key.mod & SDL_KMOD_SHIFT) && !event.key.repeat
		&& !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !friend_chat_active
		&& !Notebook_gump::get_instance() && gwin->get_main_actor()
		&& (event.key.scancode == SDL_SCANCODE_I
			|| (event.key.scancode >= SDL_SCANCODE_1 && event.key.scancode <= SDL_SCANCODE_8))) {
		// Shift+I: the next backpack; Shift+1 to Shift+8: one member's.
		// (Shift+C, sorting a window, is just below.)
		Friend_mode_backpack_key(event.key.scancode == SDL_SCANCODE_I ? -1 : event.key.scancode - SDL_SCANCODE_1);
		return;
	}
	if (Friend_sort_key && event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_C
		&& (event.key.mod & SDL_KMOD_SHIFT) && !event.key.repeat
		&& !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !friend_chat_active
		&& !Notebook_gump::get_instance() && gwin->get_main_actor()) {
		Friend_mode_sort_window();    // Shift+C: tidy the newest window.
		return;
	}
	if (Friend_wasd_movement && (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP)
		&& Friend_is_wasd_key(event.key.scancode) && !friend_chat_active && !Notebook_gump::get_instance()) {
		// WASD movement: the keys alone walk (the main loop reads them as
		// they are held), so the key bindings don't get them; with Shift
		// they do what the key alone did (Shift+W the watch), except Shift+S
		// (Save/Restore), taken out 2026-10-22: Ctrl+S quicksaves and the
		// game menu has Save.
		if ((event.key.mod & SDL_KMOD_SHIFT) && event.key.scancode == SDL_SCANCODE_S) {
			return;
		}
		if (event.key.mod & SDL_KMOD_SHIFT) {
			event.key.mod = static_cast<SDL_Keymod>(event.key.mod & ~SDL_KMOD_SHIFT);
			event.key.key = SDL_GetKeyFromScancode(event.key.scancode, SDL_KMOD_NONE, false);
		} else if (!(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI))) {
			return;
		}
	}
	if (friend_session.mode() != Friend_mode_session::Mode::off && !friend_chat_active
		&& event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_L && !event.key.repeat
		&& !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !Notebook_gump::get_instance()) {
		friend_chat_log_hidden = !friend_chat_log_hidden;    // L: hide or show the chat log.
		Friend_mode_notice(Qotc_msg(friend_chat_log_hidden ? qm::chat_log_off : qm::chat_log_on));
		return;
	}
	if (Friend_mode_is_guest() && friend_session.connected() && !friend_chat_active && event.type == SDL_EVENT_KEY_DOWN
		&& event.key.key == SDLK_TAB && (event.key.mod & SDL_KMOD_SHIFT) && !event.key.repeat
		&& !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !Notebook_gump::get_instance()) {
		// Shift+Tab on a guest: the next free companion (never the Avatar,
		// another player's, or the one the host leads).  Asks the host for
		// what is free now; the main loop takes the answer.
		Friend_mode_guest_request_companion(-1);
		return;
	}
	if (!Friend_mode_is_guest() && !friend_chat_active && event.type == SDL_EVENT_KEY_DOWN
		&& event.key.key == SDLK_TAB && (event.key.mod & SDL_KMOD_SHIFT) && !event.key.repeat
		&& !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !Notebook_gump::get_instance()) {
		Friend_mode_lead_next();    // Shift+Tab: lead the next companion.
		return;
	}
	if (friend_session.mode() != Friend_mode_session::Mode::off && !friend_chat_active
		&& (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) && event.key.key == SDLK_TAB) {
		// Hold Tab: who plays whom.
		const bool shown = event.type == SDL_EVENT_KEY_DOWN;
		if (shown != friend_player_list_shown) {
			friend_player_list_shown = shown;
			gwin->set_all_dirty();
		}
		return;
	}
	if (Friend_mode_is_guest() && friend_session.connected() && !friend_chat_active
		&& event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_X && !event.key.repeat
		&& !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !Notebook_gump::get_instance()
		&& gwin->is_network_spectating() && !friend_host_scene) {    // A scene: the Avatar's.
		Friend_mode_watch_next();    // X: watch the next player.
		return;
	}
	if (Friend_mode_is_guest() && friend_session.connected() && !friend_chat_active
		&& event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_J && !event.key.repeat
		&& !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !Notebook_gump::get_instance()) {
		// J: pick a companion (again).  Not while the host is in a conversation
		// or paused; the picker waits for the host's current list.
		if (gwin->is_network_dialogue_paused() || gwin->is_network_host_paused()) {
			Mouse::mouse()->flash_shape(Mouse::redx);
		} else if (!friend_picker_requested) {
			friend_picker_requested = true;
			friend_session.take_roster_update();    // Wait for the fresh list.
			friend_session.send_blob(Friend_mode_session::Blob_kind::roster_request, {1});
		}
		return;
	}
	if (!Friend_mode_is_guest() && !friend_chat_active && event.type == SDL_EVENT_KEY_DOWN
		&& event.key.key == SDLK_Y && !event.key.repeat
		&& !(event.key.mod & (SDL_KMOD_SHIFT | SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI))
		&& !Notebook_gump::get_instance()) {
		Friend_mode_hold_or_follow();    // Y: the party holds, or follows again.
		return;
	}
	if (!Friend_mode_is_guest() && !friend_chat_active && event.type == SDL_EVENT_KEY_DOWN
		&& event.key.key == SDLK_Y && !event.key.repeat && (event.key.mod & SDL_KMOD_SHIFT)
		&& !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !Notebook_gump::get_instance()) {
		// Shift+Y: dock, while the Dock button (under Hold) shows.  Every
		// letter was taken (2026-12-12: R runs or walks).
		if (!Friend_dock_now()) {
			Mouse::mouse()->flash_shape(Mouse::redx);
		}
		return;
	}
	if (Friend_mode_is_guest() && friend_session.connected() && !friend_chat_active
		&& event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_Y && !event.key.repeat
		&& !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !Notebook_gump::get_instance()) {
		Friend_mode_hold_or_follow();    // Y: follow the Avatar, or take over again.
		return;
	}
#ifdef FRIEND_TEST_KEYS    // Host test keys (F8, F9, with Shift or Ctrl): not in release builds.
	if (arg_friend_host && !friend_chat_active && event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_F9) {
		if (event.key.mod & SDL_KMOD_ALT) {
			Friend_mode_weather_menu();    // Fog, rain, snow, clouds, clear.
		} else if (event.key.mod & SDL_KMOD_SHIFT) {
			Friend_mode_test_fight_menu();    // A list of fights.
		} else if (event.key.mod & SDL_KMOD_CTRL) {
			Friend_mode_spawn_test_kit();    // Doors, chests, keys, teleporters...
		} else {
			Friend_mode_gather_companions(false);    // The first group, for the Class System.
		}
		return;
	}
	if (arg_friend_host && !friend_chat_active && event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_F8
		&& !(event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI))) {
		if (event.key.mod & SDL_KMOD_ALT) {
			Friend_mode_visit_vehicle_menu();    // Ship, carriage, carpet (macOS keeps Ctrl+F8).
		} else if (event.key.mod & SDL_KMOD_SHIFT) {
			Friend_mode_spawn_test_creatures();    // A rat, a wolf and a rabbit.
		} else {
			Friend_mode_gather_companions(true);    // F8: the second group.
		}
		return;
	}
#endif
	if (Friend_mode_chat_event(event)) {
		return;
	}
	// Mouse scale factor
	const bool dont_move_mode = gwin->main_actor_dont_move();
	const bool avatar_can_act = gwin->player_can_act();    // The one played (Friend Mode).

	// We want this
	Gump_manager* gump_man = gwin->get_gump_man();
	Gump*         gump     = nullptr;

	SDL_Renderer* renderer = SDL_GetRenderer(gwin->get_win()->get_screen_window());
	// For detecting double-clicks.
	static uint32 last_b1_click     = 0;
	static uint32 last_b3_click     = 0;
	static uint32 last_b1down_click = 0;
	switch (event.type) {
	case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
		// Ignore axis changes on anything but a specific thumb-stick
		// on the game-controller.
		if (event.gaxis.axis != SDL_GAMEPAD_AXIS_LEFTX && event.gaxis.axis != SDL_GAMEPAD_AXIS_LEFTY) {
			break;
		}

		SDL_Gamepad* input_device = SDL_GetGamepadFromID(event.gaxis.which);
		if (input_device && !dont_move_mode && avatar_can_act && gwin->player_can_act_charmed()) {
			auto get_normalized_axis = [input_device](SDL_GamepadAxis axis) {
				return SDL_GetGamepadAxis(input_device, axis) / static_cast<float>(SDL_JOYSTICK_AXIS_MAX);
			};
			// Collect both of the controller thumb-stick's axis values.
			// The input-event only carries one axis, and each thumb-stick
			// has two axes.  Both axes' values are needed in order to
			// call start_actor.
			float axis_x = get_normalized_axis(SDL_GAMEPAD_AXIS_LEFTX);
			float axis_y = get_normalized_axis(SDL_GAMEPAD_AXIS_LEFTY);

			// Dead-zone is applied to each axis, X and Y, on the game's 2d
			// plane. All axis readings below this are ignored
			constexpr const float axis_dead_zone = 0.25f;
			// Medium-speed threashold; below this, move slow
			// (Friend Mode, 2026-11-29: 0.45 and 0.7, were 0.6 and 0.9: a
			// push was slow most of the way out).
			constexpr const float axis_length_move_medium = 0.45f;
			// Fast-speed threashold; above this, move fast
			constexpr const float axis_length_move_fast = 0.70f;

			// Many analog game-controllers report non-zero axis values,
			// even when the controller isn't moving.  These non-zero
			// values can change over time, as the thumb-stick is moved
			// by the player.
			//
			// In order to prevent idle controller sticks from leading
			// to unwanted movements, axis-values that are small will
			// be ignored.  This is sometimes referred to as a
			// "dead zone".
			if (axis_dead_zone >= std::fabs(axis_x)) {
				axis_x = 0;
			}
			if (axis_dead_zone >= std::fabs(axis_y)) {
				axis_y = 0;
			}

			// Pick a player's speed-factor, depending on how much the
			// input-stick is being pushed in a direction.
			const float joy_axis_length = std::sqrt((axis_x * axis_x) + (axis_y * axis_y));
			joy_speed_factor            = Mouse::fast_speed_factor;
			if (joy_axis_length < axis_length_move_medium) {
				joy_speed_factor = Mouse::slow_speed_factor;
			} else if (joy_axis_length < axis_length_move_fast) {
				joy_speed_factor = Mouse::medium_speed_factor;
			}

			// Depending on axis values, we're either going to start moving,
			// restarting moving (which looks the same as starting, to us),
			// or stopping.
			if (axis_x == 0 && axis_y == 0) {
				// Both axes are zero, so we'll stop: only a walk the stick
				// started.  A stick at rest can send small readings all the
				// time; each stopped walking by WASD or the mouse.
				bool stick_walked = joy_aim_x != 0 || joy_aim_y != 0;
#ifdef FRIEND_TEST_KEYS
				if (std::getenv("QOTC_TEST_OLD_STICK")) {    // The old way, to compare.
					stick_walked = true;
				}
#endif
				if (stick_walked) {
					gwin->stop_actor();
				}
				joy_aim_x = 0;
				joy_aim_y = 0;
			} else {
				// At least one axis is non-zero, so we'll [re]start moving.

				// Declare a position to aim for, in window coordinates,
				// relative to the center of the window (where the player is).
				const float aim_distance = 50.f;
				const int   aim_dx       = static_cast<int>(std::lround(aim_distance * axis_x));
				const int   aim_dy       = static_cast<int>(std::lround(aim_distance * axis_y));
				if (joy_aim_x == 0 && joy_aim_y == 0) {
					joy_walk_started = SDL_GetTicks();    // Just pushed.
				}
				joy_aim_x                = (gwin->get_width() / 2) + aim_dx;
				joy_aim_y                = (gwin->get_height() / 2) + aim_dy;
			}
		}
		break;
	}
	case SDL_EVENT_FINGER_DOWN: {
		if ((!Mouse::use_touch_input) && (event.tfinger.touchID != EXSDL_MOUSE_TOUCHID)) {
			Mouse::use_touch_input = true;
			gwin->set_painted();
		}
		break;
	}
	case SDL_EVENT_MOUSE_BUTTON_DOWN: {
		SDL_SetWindowMouseGrab(gwin->get_win()->get_screen_window(), true);
		SDL_ConvertEventToRenderCoordinates(renderer, &event);
		if (dont_move_mode) {
			break;
		}
		last_b1down_click = SDL_GetTicks();
		if (g_shortcutBar && g_shortcutBar->handle_event(&event)) {
			break;
		}
		if (event.button.button == 1 && Friend_map_button_at(event.button.x, event.button.y)
			&& !Friend_gump_over_screen(event.button.x, event.button.y)) {
			friend_button_pressed = true;    // Its button-up does nothing else.
			if (Friend_orders_available()) {
				friend_orders_clicked = true;    // Opens on the button-up.
			} else {
				Friend_mode_hold_or_follow();
			}
			break;
		}
		if (event.button.button == 1 && Friend_map_dock_button_at(event.button.x, event.button.y)
			&& !Friend_gump_over_screen(event.button.x, event.button.y)) {
			friend_button_pressed = true;    // Its button-up does nothing else.
			Friend_dock_now();
			break;
		}
		if (event.button.button == 1 && Friend_mode_kick_click(event.button.x, event.button.y)) {
			friend_button_pressed = true;
			break;
		}
		int x;
		int y;
		int gx;
		int gy;
		gwin->get_win()->screen_to_game(event.button.x, event.button.y, gwin->get_fastmouse(), x, y);
		if (event.button.button == 1) {
			Gump_button* button;
			bool         closing_parent_gump = false;
			if ((gump = gump_man->find_gump(x, y, false)) != nullptr) {
				gump_man->map_game_to_gump(gump, x, y, gx, gy);
				button              = gump->on_button(gx, gy);
				closing_parent_gump = button != nullptr && button->is_checkmark();
			}
			// Allow dragging only either if the avatar can act or if map edit
			// or hackmove is on.
			if (avatar_can_act || cheat.in_hack_mover() || closing_parent_gump) {    // also allow closing
																					 // parent gump when
																					 // clicking on checkmark
#ifdef USE_EXULTSTUDIO
				if (cheat.in_map_editor()) {
					// Paint if shift-click.
					if (cheat.get_edit_shape() >= 0 &&
						// But always if painting.
						(cheat.get_edit_mode() == Cheat::paint || (SDL_GetModState() & SDL_KMOD_SHIFT))) {
						Paint_with_shape(event, false);
						break;
					} else if (cheat.get_edit_chunknum() >= 0 && cheat.get_edit_mode() == Cheat::paint_chunks) {
						Paint_with_chunk(event, false);
						break;
					} else if (cheat.get_edit_mode() == Cheat::select_chunks) {
						Select_chunks(event, false, (SDL_GetModState() & SDL_KMOD_CTRL) != 0);
						break;
					} else if (cheat.get_edit_mode() == Cheat::combo_pick || cheat.get_edit_mode() == Cheat::edit_pick) {
						Select_for_combo(event, false, (SDL_GetModState() & SDL_KMOD_CTRL) != 0);
						break;
					}
					// Don't drag if not in 'move' mode.
					else if (cheat.get_edit_mode() != Cheat::move) {
						break;
					}
				}
#endif
				dragging = gwin->start_dragging(x, y);
				// Mouse::mouse()->set_shape(Mouse::hand);
				dragged = false;
			}
			left_down_x = x;
			left_down_y = y;
		}

		// Middle click, use targetting crosshairs.
		if (gwin->get_mouse3rd()) {
			if (event.button.button == 2) {
				ActionTarget(nullptr);
			}
		}

		// Right click. Only walk if avatar can act.
		if (event.button.button == 3) {
			if (!dragging &&    // Causes crash if dragging.
				gump_man->can_right_click_close() && gump_man->gump_mode() && gump_man->find_gump(x, y, false)) {
				gump          = nullptr;
				right_on_gump = true;
			} else if (avatar_can_act && gwin->player_can_act_charmed()) {
				Friend_mode_walking_stops_attack();
				// Try removing old queue entry.
				gwin->get_tqueue()->remove(gwin->get_main_actor());
				gwin->start_actor(x, y, Mouse::mouse()->avatar_speed);
			}
		}
		break;
	}
	// two-finger scrolling of view port with SDL2.
	case SDL_EVENT_FINGER_MOTION: {
		if (!cheat() || !gwin->can_scroll_with_mouse()) {
			break;
		}
		static int   numFingers = 0;
		SDL_Finger** fingers    = SDL_GetTouchFingers(event.tfinger.touchID, &numFingers);
		if (fingers) {
			SDL_free(fingers);
		}
		if (numFingers > 1) {
			if (event.tfinger.dy < 0) {
				ActionScrollUp(nullptr);
			} else if (event.tfinger.dy > 0) {
				ActionScrollDown(nullptr);
			}
			if (event.tfinger.dx > 0) {
				ActionScrollRight(nullptr);
			} else if (event.tfinger.dx < 0) {
				ActionScrollLeft(nullptr);
			}
		}
		break;
	}
	// Mousewheel scrolling of view port with SDL2.
	case SDL_EVENT_MOUSE_WHEEL: {
		// Try forwarding to open gumps first (dynamic sliders)
		if (gump_man->handle_mouse_wheel(
					event.wheel.y, event.wheel.x, Mouse::mouse()->get_mousex(), Mouse::mouse()->get_mousey())) {
			break;    // consumed by gump
		}
		if (!cheat() || !gwin->can_scroll_with_mouse()) {
			break;
		}
		const SDL_Keymod mod = SDL_GetModState();
		if (event.wheel.y > 0) {
			if (mod & SDL_KMOD_ALT) {
				ActionScrollLeft(nullptr);
			} else {
				ActionScrollUp(nullptr);
			}
		} else if (event.wheel.y < 0) {
			if (mod & SDL_KMOD_ALT) {
				ActionScrollRight(nullptr);
			} else {
				ActionScrollDown(nullptr);
			}
		}
		if (event.wheel.x > 0) {
			ActionScrollRight(nullptr);
		} else if (event.wheel.x < 0) {
			ActionScrollLeft(nullptr);
		}
		break;
	}
	case SDL_EVENT_MOUSE_BUTTON_UP: {
		SDL_SetWindowMouseGrab(gwin->get_win()->get_screen_window(), false);
		SDL_ConvertEventToRenderCoordinates(renderer, &event);
		if (friend_button_pressed && event.button.button == 1) {
			friend_button_pressed = false;
			if (std::exchange(friend_orders_clicked, false)) {
				Friend_orders_request();
			}
			break;
		}
		int x;
		int y;
		gwin->get_win()->screen_to_game(event.button.x, event.button.y, gwin->get_fastmouse(), x, y);
		if (Friend_mode_is_guest() && event.button.button == 1 && gwin->is_network_dialogue_paused()) {
			// Suggest a reply: a click on one of the Avatar's choices.
			Conversation* conversation = gwin->get_usecode()->get_conversation();
			const int     choice = conversation && conversation->choices_shown() ? conversation->conversation_choice(x, y) : -1;
			if (choice >= 0 && choice < conversation->get_num_answers()) {
				friend_session.send_suggestion(friend_session.local_player(), conversation->get_answer(choice));
				break;
			}
		}
		if (dont_move_mode) {
			break;
		}

		if (event.button.button == 3) {
			const uint32 curtime = SDL_GetTicks();
			// If showing gumps, ignore all double-right-click results
			if (gump_man->gump_mode()) {
				if (right_on_gump && (gump = gump_man->find_gump(x, y, false))) {
					const TileRect dirty = gump->get_dirty();
					gwin->add_dirty(dirty);
					gump_man->close_gump(gump);
					gump          = nullptr;
					right_on_gump = false;
				}
			} else if (avatar_can_act) {
				// Last right click not within .5 secs (not a doubleclick or
				// rapid right clicking)?
				if (gwin->get_allow_right_pathfind() == 1 && curtime - last_b3_click > 500 && gwin->player_can_act_charmed()) {
					gwin->start_actor_along_path(x, y, Mouse::mouse()->avatar_speed);
				}

				// Last right click within .5 secs (doubleclick)?
				else if (
						gwin->get_allow_right_pathfind() == 2 && curtime - last_b3_click < 500
						&& gwin->player_can_act_charmed()) {
					gwin->start_actor_along_path(x, y, Mouse::mouse()->avatar_speed);
				}

				else {
					gwin->stop_actor();
					if (Combat::is_paused() && gwin->in_combat()) {
						gwin->paused_combat_select(x, y);
					}
				}
			}
			last_b3_click = curtime;
		} else if (event.button.button == 1) {
			const uint32 curtime       = SDL_GetTicks();
			bool         click_handled = false;
			if (dragging) {
				click_handled = gwin->drop_dragged(x, y, dragged);
				Mouse::mouse()->set_speed_cursor();
			}
			if (g_shortcutBar && g_shortcutBar->handle_event(&event)) {
				break;
			}
			// Last click within .5 secs?
			if (curtime - last_b1_click < 500 && left_down_x - 1 <= x && x <= left_down_x + 1 && left_down_y - 1 <= y
				&& y <= left_down_y + 1) {
				dragging = dragged = false;
				// This function handles the trouble of deciding what to
				// do when the avatar cannot act.
				gwin->double_clicked(x, y);
				Mouse::mouse()->set_speed_cursor();
				show_items_clicked = false;
				break;
			}
			if (!dragging || !dragged) {
				last_b1_click = curtime;
			}

			if (!click_handled && (curtime - last_b1down_click > 500)) {
				if (touchui != nullptr && Combat::is_paused() && gwin->in_combat()) {
					gwin->paused_combat_select(x, y);
					break;
				}
				if (gwin->get_touch_pathfind() && avatar_can_act && gwin->player_can_act_charmed() && !dragging
					&& !gump_man->find_gump(x, y, false)) {
					gwin->start_actor_along_path(x, y, Mouse::mouse()->avatar_speed);
					dragging = dragged = false;
					break;
				}
			}

			if (!click_handled && avatar_can_act && left_down_x - 1 <= x && x <= left_down_x + 1 && left_down_y - 1 <= y
				&& y <= left_down_y + 1 && (SDL_GetModState() & SDL_KMOD_SHIFT) && Friend_mode_shift_click_face(x, y)) {
				dragging = dragged = false;    // Shift+click on a face: lead that one.
				break;
			}
			if (!click_handled && avatar_can_act && left_down_x - 1 <= x && x <= left_down_x + 1 && left_down_y - 1 <= y
				&& y <= left_down_y + 1) {
				show_items_x = x;
				show_items_y = y;
				// Identify item(s) clicked on.
				if (cheat.in_map_editor()) {
					gwin->show_items(x, y, (SDL_GetModState() & SDL_KMOD_CTRL) != 0);
				} else {
					show_items_time    = curtime + 500;
					show_items_clicked = true;
				}
			}
			dragging = dragged = false;
		}
		break;
	}
	case SDL_EVENT_MOUSE_MOTION: {
		SDL_ConvertEventToRenderCoordinates(renderer, &event);
		int mx;
		int my;
		if (Mouse::use_touch_input && event.motion.which != EXULT_TOUCH_MOUSEID) {
			Mouse::use_touch_input = false;
		}
		gwin->get_win()->screen_to_game(event.motion.x, event.motion.y, gwin->get_fastmouse(), mx, my);
		{    // Over the hold button: say what it does, once each time.
			static bool over = false;
			const bool  now  = Friend_map_button_at(event.motion.x, event.motion.y)
							 && !Friend_gump_over_screen(event.motion.x, event.motion.y);
			if (now && !over) {
				Friend_mode_hold_button_hint();
			}
			over = now;
			static bool over_dock = false;    // And the dock button.
			const bool  dock_now  = Friend_map_dock_button_at(event.motion.x, event.motion.y)
								 && !Friend_gump_over_screen(event.motion.x, event.motion.y);
			if (dock_now && !over_dock) {
				Friend_mode_context_line(Friend_with_key(Qotc_msg(qm::dock_ship), Qotc_msg(qm::keys_shift_y)));
			}
			over_dock = dock_now;
		}

		Mouse::mouse()->move(mx, my);
		if (!dragging) {
			last_speed_cursor = SDL_GetTicks();
			Mouse::mouse()->set_speed_cursor();
		}
		Mouse::mouse_update = true;    // Need to blit mouse.
		if (right_on_gump && !(gump_man->can_right_click_close() && gump_man->gump_mode() && gump_man->find_gump(mx, my, false))) {
			right_on_gump = false;
		}

		// Dragging with left button?
		if (event.motion.state & SDL_BUTTON_LMASK) {
#ifdef USE_EXULTSTUDIO    // Painting?
			if (cheat.in_map_editor()) {
				if (cheat.get_edit_shape() >= 0
					&& (cheat.get_edit_mode() == Cheat::paint || (SDL_GetModState() & SDL_KMOD_SHIFT))) {
					Paint_with_shape(event, true);
					break;
				} else if (cheat.get_edit_chunknum() >= 0 && cheat.get_edit_mode() == Cheat::paint_chunks) {
					Paint_with_chunk(event, true);
					break;
				} else if (cheat.get_edit_mode() == Cheat::select_chunks) {
					Select_chunks(event, true, (SDL_GetModState() & SDL_KMOD_CTRL) != 0);
					break;
				} else if (cheat.get_edit_mode() == Cheat::combo_pick || cheat.get_edit_mode() == Cheat::edit_pick) {
					Select_for_combo(event, true, (SDL_GetModState() & SDL_KMOD_CTRL) != 0);
					break;
				}
			}
#endif
			dragged = gwin->drag(mx, my);
		}
		// Dragging with right?
		else if ((event.motion.state & SDL_BUTTON_RMASK) && !right_on_gump) {
			if (avatar_can_act && gwin->player_can_act_charmed()) {
				gwin->start_actor(mx, my, Mouse::mouse()->avatar_speed);
			}
		}
#ifdef USE_EXULTSTUDIO    // Painting?
		else if (
				cheat.in_map_editor() && cheat.get_edit_shape() >= 0
				&& (cheat.get_edit_mode() == Cheat::paint || (SDL_GetModState() & SDL_KMOD_SHIFT))) {
			static int prevx = -1;
			static int prevy = -1;
			Move_dragged_shape(cheat.get_edit_shape(), cheat.get_edit_frame(), event.motion.x, event.motion.y, prevx, prevy, false);
			prevx = event.motion.x;
			prevy = event.motion.y;
		}
#endif
		break;
	}
	case SDL_EVENT_WINDOW_MOUSE_ENTER: {
		int   x;
		int   y;
		float fx, fy;
		SDL_GetMouseState(&fx, &fy);
		x = int(fx);
		y = int(fy);
		gwin->get_win()->screen_to_game(x, y, gwin->get_fastmouse(), x, y);
		Mouse::mouse()->move(x, y);
		gwin->set_painted();
		break;
	}
	case SDL_EVENT_WINDOW_FOCUS_GAINED:
		// Also in co-op if a pause from before co-op began is still on.
		if (friend_session.mode() == Friend_mode_session::Mode::off || !gwin->have_focus()) {
			gwin->get_focus();
		}
		break;
	case SDL_EVENT_WINDOW_FOCUS_LOST:
		// A listen server and local guest must continue simulating while the
		// other window has focus. This is also required for ordinary remote
		// play when the host briefly switches to another application.
		if (friend_session.mode() == Friend_mode_session::Mode::off) {
			gwin->lose_focus();
		}
		break;
	case SDL_EVENT_QUIT:
		gwin->get_gump_man()->okay_to_quit();
		break;
	case SDL_EVENT_KEY_DOWN:    // Keystroke.
	case SDL_EVENT_KEY_UP:
		// Friend Mode: putting the party in order takes the arrows, Space
		// and Escape.
		if (!dragging && Friend_party_order_key(event.key.key, event.type == SDL_EVENT_KEY_DOWN)) {
			break;
		}
		// Experimental relighting: Ctrl+Shift+L turns it on or off;
		// with Alt as well it cycles the debug views.
		if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_L && !event.key.repeat
			&& (event.key.mod & SDL_KMOD_CTRL) && (event.key.mod & SDL_KMOD_SHIFT)) {
			if (event.key.mod & SDL_KMOD_ALT) {
				Relight::cycle_view();
				gwin->get_effects()->center_text(Relight::view_name());
			} else {
				Relight::Settings s = Relight::settings();
				s.enabled           = !s.enabled;
				Relight::set_settings(s);
				gwin->get_effects()->center_text(Qotc_msg(s.enabled ? qm::lighting_on : qm::lighting_off));
			}
			gwin->set_all_dirty();
			break;
		}
		if (!dragging &&    // ESC while dragging causes crashes.
			!gwin->get_gump_man()->handle_kbd_event(&event)) {
			keybinder->HandleEvent(event);
		}
		break;
	case SDL_EVENT_DROP_TEXT:
	case SDL_EVENT_DROP_FILE: {
#ifdef USE_EXULTSTUDIO
		SDL_ConvertEventToRenderCoordinates(renderer, &event);
		int   x;
		int   y;
		float fx = event.drop.x, fy = event.drop.y;
		x = int(fx);
		y = int(fy);
#	ifdef DEBUG
		cout << "(EXULT) SDL_EVENT_DROP_" << (event.type == SDL_EVENT_DROP_TEXT ? "TEXT" : "FILE")
			 << " Event, type = " << event.drop.type << ", file (" << strlen(event.drop.data) << ") = '" << event.drop.data
			 << "', at x = " << x << ", y = " << y << endl;
#	endif
		const unsigned char* data = reinterpret_cast<const unsigned char*>(event.drop.data);
		if (Is_u7_shapeid(data) == true) {
			// Get shape info.
			int file, shape, frame;
			Get_u7_shapeid(data, file, shape, frame);
			cout << "(EXULT) SDL_EVENT_DROP_" << (event.type == SDL_EVENT_DROP_TEXT ? "TEXT" : "FILE")
				 << " Event, Shape: file = " << data << ", shape = " << shape << ", frame = " << frame << ", at x = " << x
				 << ", y = " << y << endl;
			if (shape >= 0) {    // Dropping a shape?
				if (file == U7_SHAPE_SHAPES) {
					// For now, just allow "shapes.vga".
					Drop_dragged_shape(shape, frame, x, y);
				}
			}
			drag_shpnum = -1;
		} else if (Is_u7_chunkid(data) == true) {
			// A whole chunk.
			int chunknum;
			Get_u7_chunkid(data, chunknum);
			cout << "(EXULT) SDL_EVENT_DROP_" << (event.type == SDL_EVENT_DROP_TEXT ? "TEXT" : "FILE")
				 << " Event, Chunk: num = " << chunknum << ", at x = " << x << ", y = " << y << endl;
			if (chunknum >= 0) {    // A whole chunk.
				Drop_dragged_chunk(chunknum, x, y);
			}
			drag_cnknum = -1;
		} else if (Is_u7_npcid(data) == true) {
			int npcnum;
			Get_u7_npcid(data, npcnum);
			cout << "(EXULT) SDL_EVENT_DROP_" << (event.type == SDL_EVENT_DROP_TEXT ? "TEXT" : "FILE")
				 << " Event, Npc: num = " << npcnum << ", at x = " << x << ", y = " << y << endl;
			if (npcnum >= 0) {    // An NPC.
				Drop_dragged_npc(npcnum, x, y);
			}
			drag_npcnum = -1;
		} else if (Is_u7_comboid(data) == true) {
			int            combo_xtiles, combo_ytiles, combo_tiles_right, combo_tiles_below, combo_cnt;
			U7_combo_data* combo;
			Get_u7_comboid(data, combo_xtiles, combo_ytiles, combo_tiles_right, combo_tiles_below, combo_cnt, combo);
			std::unique_ptr<U7_combo_data[]> combo_owner(combo);
			cout << "(EXULT) SDL_EVENT_DROP_" << (event.type == SDL_EVENT_DROP_TEXT ? "TEXT" : "FILE")
				 << " Event, Combo: xtiles = " << combo_xtiles << ", ytiles = " << combo_ytiles
				 << ", tiles_right = " << combo_tiles_right << ", tiles_below = " << combo_tiles_below << ", count = " << combo_cnt
				 << ", at x = " << x << ", y = " << y << endl;
			if (combo_cnt >= 0 && combo) {
				Drop_dragged_combo(combo_cnt, combo, x, y);
			}
			drag_cbcnt = -1;
		}
#	ifdef DEBUG
		cout << "(EXULT) SDL_EVENT_DROP_" << (event.type == SDL_EVENT_DROP_TEXT ? "TEXT" : "FILE") << " Event complete" << endl;
#	endif
#endif
		break;
	}
	case SDL_EVENT_DROP_BEGIN: {
#ifdef USE_EXULTSTUDIO
		SDL_ConvertEventToRenderCoordinates(renderer, &event);
		int   x;
		int   y;
		float fx = event.drop.x, fy = event.drop.y;
		x = int(fx);
		y = int(fy);
#	ifdef DEBUG
		cout << "(EXULT) SDL_EVENT_DROP_BEGIN Event, type = " << event.drop.type << ", at x = " << x << ", y = " << y << endl;
#	endif
		drag_prevx = -1;
		drag_prevy = -1;
		if (drag_shpnum != -1) {
			int file = drag_shfile, shape = drag_shpnum, frame = drag_shfnum;
#	ifdef DEBUG
			cout << "(EXULT) SDL_EVENT_DROP_BEGIN Event, Shape: file = " << file << ", shape = " << shape << ", frame = " << frame
				 << ", at x = " << x << ", y = " << y << endl;
#	endif
			if (shape >= 0) {    // Moving a shape?
				if (file == U7_SHAPE_SHAPES) {
					// For now, just allow "shapes.vga".
					Move_dragged_shape(shape, frame, x, y, drag_prevx, drag_prevy, true);
				}
			}
		} else if (drag_cbcnt != -1) {
			int combo_xtiles = drag_cbxtiles, combo_ytiles = drag_cbytiles;
			int combo_tiles_right = drag_cbrtiles;
			int combo_tiles_below = drag_cbbtiles;
			int combo_cnt         = drag_cbcnt;
#	ifdef DEBUG
			cout << "(EXULT) SDL_EVENT_DROP_BEGIN Event, Combo: xtiles = " << combo_xtiles << ", ytiles = " << combo_ytiles
				 << ", tiles_right = " << combo_tiles_right << ", tiles_below = " << combo_tiles_below << ", count = " << combo_cnt
				 << ", at x = " << x << ", y = " << y << endl;
#	endif
			if (combo_cnt >= 0) {
				Move_dragged_combo(
						combo_xtiles, combo_ytiles, combo_tiles_right, combo_tiles_below, x, y, drag_prevx, drag_prevy, true);
			}
		} else if (drag_cnknum != -1) {
#	ifdef DEBUG
			cout << "(EXULT) SDL_EVENT_DROP_BEGIN Event, Chunk: num = " << drag_cnknum << ", at x = " << x << ", y = " << y << endl;
#	endif
			int cx, cy;
			gwin->get_win()->screen_to_game(x, y, false, cx, cy);
			cx = ((gwin->get_scrolltx() + (cx / c_tilesize)) / c_tiles_per_chunk) * c_tiles_per_chunk;
			cy = ((gwin->get_scrollty() + (cy / c_tilesize)) / c_tiles_per_chunk) * c_tiles_per_chunk;
			cx = ((cx - gwin->get_scrolltx()) * c_tilesize) + c_chunksize;
			cy = ((cy - gwin->get_scrollty()) * c_tilesize) + c_chunksize;
			gwin->get_win()->game_to_screen(cx, cy, false, x, y);
			Move_grid(x, y, drag_prevx, drag_prevy, false, c_tiles_per_chunk, c_tiles_per_chunk, 0, 0);
			gwin->show();
		}
		drag_prevx = x;
		drag_prevy = y;
#	ifdef DEBUG
		cout << "(EXULT) SDL_EVENT_DROP_BEGIN Event complete" << endl;
#	endif
#endif
		break;
	}
	case SDL_EVENT_DROP_COMPLETE:    // Drag pointer left the window, handle as
									 // -1, -1 DROP_POSITION
	case SDL_EVENT_DROP_POSITION: {
#ifdef USE_EXULTSTUDIO
		int x;
		int y;
		SDL_RaiseWindow(gwin->get_win()->get_screen_window());
		if (event.type == SDL_EVENT_DROP_POSITION) {
			// activate Exult for drag'n'drop
			SDL_ConvertEventToRenderCoordinates(renderer, &event);
			float fx = event.drop.x, fy = event.drop.y;
			x = int(fx);
			y = int(fy);
		} else {
			x = -1;
			y = -1;
		}
#	ifdef DEBUG
		cout << "(EXULT) SDL_EVENT_DROP_" << (event.type == SDL_EVENT_DROP_POSITION ? "POSITION" : "COMPLETE")
			 << " Event, type = " << event.drop.type << ", at x = " << x << ", y = " << y << endl;
#	endif
		if (drag_shpnum != -1) {
			int file = drag_shfile, shape = drag_shpnum, frame = drag_shfnum;
#	ifdef DEBUG
			cout << "(EXULT) SDL_EVENT_DROP_" << (event.type == SDL_EVENT_DROP_POSITION ? "POSITION" : "COMPLETE")
				 << " Event, Shape: file = " << file << ", shape = " << shape << ", frame = " << frame << ", at x = " << x
				 << ", y = " << y << endl;
#	endif
			if (shape >= 0) {    // Moving a shape?
				if (file == U7_SHAPE_SHAPES) {
					// For now, just allow "shapes.vga".
					Move_dragged_shape(shape, frame, x, y, drag_prevx, drag_prevy, true);
				}
			}
		} else if (drag_cbcnt != -1) {
			int combo_xtiles = drag_cbxtiles, combo_ytiles = drag_cbytiles;
			int combo_tiles_right = drag_cbrtiles, combo_tiles_below = drag_cbbtiles;
			int combo_cnt = drag_cbcnt;
#	ifdef DEBUG
			cout << "(EXULT) SDL_EVENT_DROP_" << (event.type == SDL_EVENT_DROP_POSITION ? "POSITION" : "COMPLETE")
				 << " Event, Combo: xtiles = " << combo_xtiles << ", ytiles = " << combo_ytiles
				 << ", tiles_right = " << combo_tiles_right << ", tiles_below = " << combo_tiles_below << ", count = " << combo_cnt
				 << ", at x = " << x << ", y = " << y << endl;
#	endif
			if (combo_cnt >= 0) {
				Move_dragged_combo(
						combo_xtiles, combo_ytiles, combo_tiles_right, combo_tiles_below, x, y, drag_prevx, drag_prevy, true);
			}
		} else if (drag_cnknum != -1) {
#	ifdef DEBUG
			cout << "(EXULT) SDL_EVENT_DROP_" << (event.type == SDL_EVENT_DROP_POSITION ? "POSITION" : "COMPLETE")
				 << " Event, Chunk: num = " << drag_cnknum << ", at x = " << x << ", y = " << y << endl;
#	endif
			int cx, cy;
			gwin->get_win()->screen_to_game(x, y, false, cx, cy);
			cx = ((gwin->get_scrolltx() + (cx / c_tilesize)) / c_tiles_per_chunk) * c_tiles_per_chunk;
			cy = ((gwin->get_scrollty() + (cy / c_tilesize)) / c_tiles_per_chunk) * c_tiles_per_chunk;
			cx = ((cx - gwin->get_scrolltx()) * c_tilesize) + c_chunksize;
			cy = ((cy - gwin->get_scrollty()) * c_tilesize) + c_chunksize;
			gwin->get_win()->game_to_screen(cx, cy, false, x, y);
			Move_grid(x, y, drag_prevx, drag_prevy, false, c_tiles_per_chunk, c_tiles_per_chunk, 0, 0);
			gwin->show();
		}
		drag_prevx = x;
		drag_prevy = y;
#	ifdef DEBUG
		cout << "(EXULT) SDL_EVENT_DROP_" << (event.type == SDL_EVENT_DROP_POSITION ? "POSITION" : "COMPLETE") << " Event complete"
			 << endl;
#	endif
#endif
		break;
	}
	default:
		SDL_ConvertEventToRenderCoordinates(renderer, &event);
		if (event.type == ShortcutBar_gump::eventType) {
			if (!dragged) {
				if (g_shortcutBar) {    // just in case
					g_shortcutBar->handleMouseUp(event);
				}
			}
			dragging = dragged = false;
		}
		break;
	}
}

/*
 *  Wait for a click, or optionally, a kbd. chr.
 *
 *  Output: false if user hit ESC.
 */
// Friend Mode: while a sign, plaque, scroll or book waits, Space closes it
// (or turns the page) as a click does.
static bool get_click_space_continues = false;

// What the crosshair would click on: the Target System's pick, a person
// (Q) or a thing (E) on the map (they clear each other), or null.
static Game_object* Friend_crosshair_pick() {
	if (Actor* person = gwin->get_action_target(); person && person->get_chunk()) {
		return person;
	}
	Game_object* thing = Friend_mode_object_target();
	return thing && !friend_object_in_window && thing->get_chunk() ? thing : nullptr;
}

// The middle of 'obj's picture, game coordinates: where a click finds it
// (its hot spot is a corner).
static void Friend_picture_middle(Game_object* obj, int& gx, int& gy) {
	gwin->get_shape_location(obj, gx, gy);
	if (Shape_frame* frame = obj->get_shape()) {
		gx += frame->get_width() / 2 - frame->get_xleft();
		gy += frame->get_height() / 2 - frame->get_yabove();
	}
}

// The crosshair (Get_click) aimed at the pick: the pointer moved onto it
// (controller support).  False with none.
static bool Friend_aim_crosshair_at_pick() {
	Game_object* pick = Friend_crosshair_pick();
	if (!pick) {
		return false;
	}
	int gx;
	int gy;
	Friend_picture_middle(pick, gx, gy);
	int sx;
	int sy;
	gwin->get_win()->game_to_screen(gx, gy, gwin->get_fastmouse(), sx, sy);
	SDL_Window* window = gwin->get_win()->get_screen_window();
	float       wx     = 0;
	float       wy     = 0;
	SDL_RenderCoordinatesToWindow(SDL_GetRenderer(window), static_cast<float>(sx), static_cast<float>(sy), &wx, &wy);
	Controller_aim_pointer(wx, wy);
	Controller_pointer_at(wx, wy);    // Where it went: kept in the window.
	Friend_pointer_in_game(wx, wy, friend_crosshair_left_x, friend_crosshair_left_y);
	return true;
}

static bool friend_cursor_live = false;    // This crosshair doesn't stop the game.

static bool Get_click(
		int& x, int& y,
		char* chr,             // Char. returned if not null.
		bool  drag_ok,         // Okay to drag/close while here.
		bool  rotate_colors    // If the palette colors should rotate.
) {
	dragging               = false;    // Init.
	if (Mouse::mouse()->get_shape() == Mouse::greenselect) {
		// A new crosshair: Q and E go by the pointer once it's moved (or the
		// pad's already showing it).
		float wx = 0;
		float wy = 0;
		friend_crosshair_left_x = friend_cycle_aim_x = Mouse::mouse()->get_mousex();
		friend_crosshair_left_y = friend_cycle_aim_y = Mouse::mouse()->get_mousey();
		friend_cycle_aimed      = Controller_pointer_at(wx, wy);
	}
	uint32 last_rotate     = 0;
	g_waiting_for_click    = true;
	SDL_Renderer* renderer = SDL_GetRenderer(gwin->get_win()->get_screen_window());
	while (true) {
		SDL_Event event;
		Delay();    // Wait a fraction of a second.
		Friend_mode_click_wait_poll();
		if (friend_cursor_live) {
			Friend_mode_live_pass();
			// The fight goes on, and so can the game: a conversation, a loaded
			// save or closing down takes the cursor away.
			if (quitting_time || gwin->is_network_dialogue_paused() || friend_host_dialogue_active
				|| !friend_deferred_world.empty()) {
				g_waiting_for_click = false;
				return false;
			}
		}

		const uint32 ticks = SDL_GetTicks();
		Game::set_ticks(ticks);
		Mouse::mouse()->hide();    // Turn off mouse.
		Mouse::mouse_update = false;

		if (rotate_colors) {
			const int rot_speed = 100 << (gwin->get_win()->fast_palette_rotate() ? 0 : 1);
			if (ticks > last_rotate + rot_speed) {
				// (Blits in simulated 8-bit mode.)
				gwin->get_win()->rotate_colors(0xfc, 3, 0);
				gwin->get_win()->rotate_colors(0xf8, 4, 0);
				gwin->get_win()->rotate_colors(0xf4, 4, 0);
				gwin->get_win()->rotate_colors(0xf0, 4, 0);
				gwin->get_win()->rotate_colors(0xe8, 8, 0);
				gwin->get_win()->rotate_colors(0xe0, 8, 1);
				while (ticks > last_rotate + rot_speed) {
					last_rotate += rot_speed;
				}
				// Non palettized needs explicit blit.
				if (!gwin->get_win()->is_palettized()) {
					gwin->set_painted();
				}
			}
		}

		// Mouse scale factor
		static bool rightclick;
		while (SDL_PollEvent(&event)) {
			Controller_screen_event(event, false);    // Controller support: the pad as keys.
			SDL_ConvertEventToRenderCoordinates(renderer, &event);
			// The host chats during a conversation too.
			if (friend_host_dialogue_active && Friend_mode_chat_event(event)) {
				continue;
			}
			switch (event.type) {
			case SDL_EVENT_MOUSE_BUTTON_DOWN:
				SDL_SetWindowMouseGrab(gwin->get_win()->get_screen_window(), true);
				if (g_shortcutBar && g_shortcutBar->handle_event(&event)) {
					break;
				}
				if (event.button.button == 3) {
					rightclick = true;
				} else if (drag_ok && event.button.button == 1) {
					gwin->get_win()->screen_to_game(event.button.x, event.button.y, gwin->get_fastmouse(), x, y);
					dragging = gwin->start_dragging(x, y);
					dragged  = false;
				}
				break;
			case SDL_EVENT_MOUSE_BUTTON_UP:
				SDL_SetWindowMouseGrab(gwin->get_win()->get_screen_window(), false);
				if (g_shortcutBar && g_shortcutBar->handle_event(&event)) {
					break;
				}
				if (event.button.button == 1) {
					gwin->get_win()->screen_to_game(event.button.x, event.button.y, gwin->get_fastmouse(), x, y);
					const bool drg   = dragging;
					const bool drged = dragged;
					dragging = dragged = false;
					if (!drg || !gwin->drop_dragged(x, y, drged)) {
						if (chr) {
							*chr = 0;
						}
						g_waiting_for_click = false;
						return true;
					}
				} else if (event.button.button == 3) {
					// Just stop.  Don't get followers!
					gwin->get_main_actor()->stop();
					if (gwin->get_mouse3rd() && rightclick) {
						rightclick          = false;
						g_waiting_for_click = false;
						return false;
					}
				}
				break;
			case SDL_EVENT_MOUSE_MOTION: {
				int mx;
				int my;
				gwin->get_win()->screen_to_game(event.motion.x, event.motion.y, gwin->get_fastmouse(), mx, my);

				Mouse::mouse()->move(mx, my);
				Mouse::mouse_update = true;
				if (drag_ok && (event.motion.state & SDL_BUTTON_LMASK)) {
					dragged = gwin->drag(mx, my);
				}
				break;
			}
			case SDL_EVENT_KEY_DOWN: {
				//+++++ convert to unicode first?
				const int c = event.key.key;
				switch (c) {
				case SDLK_ESCAPE:
					g_waiting_for_click = false;
					return false;
				case SDLK_RSHIFT:
				case SDLK_LSHIFT:
				case SDLK_RCTRL:
				case SDLK_LCTRL:
				case SDLK_RALT:
				case SDLK_LALT:
				case SDLK_RGUI:
				case SDLK_LGUI:
				case SDLK_NUMLOCKCLEAR:
				case SDLK_CAPSLOCK:
				case SDLK_SCROLLLOCK:
					break;
				default:
					// The arrows (walking keys) go to a conversation, which moves
					// its highlight with them.
					if (keybinder->IsMotionEvent(event)
						&& !(chr && (c == SDLK_LEFT || c == SDLK_RIGHT || c == SDLK_UP || c == SDLK_DOWN))) {
						break;
					}
					if ((c == SDLK_S) && (event.key.mod & SDL_KMOD_ALT) && (event.key.mod & SDL_KMOD_CTRL)) {
						make_screenshot(true);
						break;
					}
					// The crosshair, by keys or the pad (controller support): Q (L1)
					// steps through the Target System's people, E (R1) through its
					// things, Shift going back, and aims at the one picked; Space
					// (Cross) clicks on it.  The game doesn't say which it wants:
					// the player does.
					const bool crosshair = !chr && Friend_keyboard_targeting
										   && Mouse::mouse()->get_shape() == Mouse::greenselect;
					if (crosshair && (c == SDLK_Q || c == SDLK_E)) {
						const int step = (event.key.mod & SDL_KMOD_SHIFT) ? -1 : 1;
						if (c == SDLK_Q) {
							friend_crosshair_cycle = true;    // The party and oneself, even in combat.
							Friend_mode_cycle_target(step);
							friend_crosshair_cycle = false;
						} else {
							friend_crosshair_things = true;
							Friend_mode_cycle_object(step);
							friend_crosshair_things = false;
						}
						Friend_aim_crosshair_at_pick();
						break;
					}
					if (crosshair && (c == SDLK_UP || c == SDLK_DOWN)) {    // The D-pad: as Shift+E and E.
						friend_crosshair_things = true;
						Friend_mode_cycle_object(c == SDLK_UP ? -1 : 1);
						friend_crosshair_things = false;
						Friend_aim_crosshair_at_pick();
						break;
					}
					if (crosshair && c == SDLK_SPACE && friend_drop_cursor && !event.key.repeat) {
						x                   = -1;    // Friend_mode_drop_where works out where.
						y                   = -1;
						g_waiting_for_click = false;
						return true;
					}
					if (crosshair && c == SDLK_SPACE && !event.key.repeat && Friend_aim_crosshair_at_pick()) {
						Friend_picture_middle(Friend_crosshair_pick(), x, y);
						g_waiting_for_click = false;
						return true;
					}
					if (!chr && c == SDLK_SPACE && get_click_space_continues && !event.key.repeat) {
						x                   = -1;
						y                   = -1;
						g_waiting_for_click = false;
						return true;
					}
					if (chr) {    // Looking for a character?
						switch (c) {
						case SDLK_LEFT:
							*chr = Get_click_left;
							break;
						case SDLK_RIGHT:
							*chr = Get_click_right;
							break;
						case SDLK_UP:
							*chr = Get_click_up;
							break;
						case SDLK_DOWN:
							*chr = Get_click_down;
							break;
						default:
							*chr = (event.key.mod & SDL_KMOD_SHIFT) ? toupper(c) : c;
							break;
						}
						g_waiting_for_click = false;
						return true;
					}
					break;
				}
				break;
			}
			case SDL_EVENT_WINDOW_FOCUS_GAINED:
				if (!gwin->have_focus()) {
					gwin->get_focus();
				}
				break;
			case SDL_EVENT_WINDOW_FOCUS_LOST:
				// Never in co-op, as in the main loop: this is where the host
				// waits during a conversation, and switching to the guest's
				// window paused the host's world (its scripts and NPCs), which
				// the main loop never resumed (2026-10-28).
				if (friend_session.mode() == Friend_mode_session::Mode::off) {
					gwin->lose_focus();
				}
				break;
			}
		}
		if (dragging) {
			gwin->paint_dirty();
		}
		Mouse::mouse()->show();    // Turn on mouse.
		if (!gwin->show() &&       // Blit to screen if necessary.
			Mouse::mouse_update) {
			Mouse::mouse()->blit_dirty();
		}
	}
	g_waiting_for_click = false;
	return false;    // Shouldn't get here.
}

/*
 *  Get a click, or, optionally, a keyboard char.
 *
 *  Output: false if user hit ESC.
 *      Chr gets keyboard char., or 0 if it's was a mouse click.
 */

bool Get_click(
		int& x, int& y,                      // Location returned (if not ESC).
		Mouse::Mouse_shapes shape,           // Mouse shape to use.
		char*               chr,             // Char. returned if not null.
		bool                drag_ok,         // Okay to drag/close while here.
		Paintable*          paint,           // Paint this over everything else.
		bool                rotate_colors    // If the palette colors should rotate.
) {
	if (chr) {
		*chr = 0;    // Init.
	}
	const Mouse::Mouse_shapes saveshape = Mouse::mouse()->get_shape();
	if (shape != Mouse::dontchange) {
		Mouse::mouse()->set_shape(shape);
	}
	if (paint) {
		paint->paint();
	}
	Mouse::mouse()->show();
	gwin->show(true);    // Want to see new mouse.
	// Friend Mode: in co-op a crosshair doesn't stop the game.  Walking does stop:
	// the keys and the stick go to the crosshair.
	const bool live = shape == Mouse::greenselect && Friend_mode_live_allowed();
	if (live) {
		if (friend_wasd_dx || friend_wasd_dy || joy_aim_x || joy_aim_y
			|| (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_RMASK)) {
			gwin->stop_actor();
		}
		friend_wasd_dx = friend_wasd_dy = 0;
		joy_aim_x = joy_aim_y = 0;
	} else {
		gwin->get_tqueue()->pause(Game::get_ticks());
	}
	const bool save_live      = std::exchange(friend_cursor_live, live);
	const bool save_space     = get_click_space_continues;
	get_click_space_continues = dynamic_cast<Text_gump*>(paint) != nullptr;
	const bool ret            = Get_click(x, y, chr, drag_ok, rotate_colors);
	get_click_space_continues = save_space;
	friend_cursor_live        = save_live;
	if (!live) {
		gwin->get_tqueue()->resume(Game::get_ticks());
	}
	Mouse::mouse()->set_shape(saveshape);
	// A table E aimed at for the flour isn't a pick to keep: it would offer
	// to steal a table (2026-11-08).
	if (const Game_object_shared pick = friend_object_target.lock(); pick && Friend_is_flour_table(pick.get())) {
		friend_object_target.reset();
		gwin->set_all_dirty();
	}
	return ret;
}

/*
 *  Wait for someone to stop walking.  If a timeout is given, at least
 *  one animation cycle will still always occur.
 */

void Wait_for_arrival(
		Actor*            actor,      // Whom to wait for.
		const Tile_coord& dest,       // Where he's going.
		long              maxticks    // Max. # msecs. to wait, or 0.
) {
	// Mouse scale factor
	int mx;
	int my;

	const bool    os           = Mouse::mouse()->is_onscreen();
	uint32        last_repaint = 0;    // For insuring animation repaints.
	Actor_action* orig_action  = actor->get_action();
	const uint32  stop_time    = SDL_GetTicks() + maxticks;
	bool          timeout      = false;
	while (actor->is_moving() && actor->get_action() == orig_action && actor->get_tile() != dest && !timeout) {
		Delay();    // Wait a fraction of a second.

		Mouse::mouse()->hide();    // Turn off mouse.
		Mouse::mouse_update = false;

		SDL_Renderer* renderer = SDL_GetRenderer(gwin->get_win()->get_screen_window());
		SDL_Event     event;
		while (SDL_PollEvent(&event)) {
			SDL_ConvertEventToRenderCoordinates(renderer, &event);
			switch (event.type) {
			case SDL_EVENT_MOUSE_MOTION:
				gwin->get_win()->screen_to_game(event.motion.x, event.motion.y, gwin->get_fastmouse(), mx, my);

				Mouse::mouse()->move(mx, my);
				Mouse::mouse_update = true;
				break;
			}
		}
		// Get current time, & animate.
		const uint32 ticks = SDL_GetTicks();
		Game::set_ticks(ticks);
		if (maxticks && ticks > stop_time) {
			timeout = true;
		}
		if (gwin->have_focus()) {
			gwin->get_tqueue()->activate(ticks);
		}
		// Show animation every 1/20 sec.
		if (ticks > last_repaint + 50 || gwin->was_painted()) {
			gwin->paint_dirty();
			while (ticks > last_repaint + 50) {
				last_repaint += 50;
			}
		}

		Mouse::mouse()->show();       // Re-display mouse.
		if (!gwin->show() &&          // Blit to screen if necessary.
			Mouse::mouse_update) {    // If not, did mouse change?
			Mouse::mouse()->blit_dirty();
		}
	}

	if (!os) {
		Mouse::mouse()->hide();
	}
}

/*
 *  Shift 'wizard's view' according to mouse position.
 */

static void Shift_wizards_eye(int mx, int my) {
	// Figure dir. from center.
	const int        cx         = gwin->get_width() / 2;
	const int        cy         = gwin->get_height() / 2;
	const int        dy         = cy - my;
	const int        dx         = mx - cx;
	const Direction  dir        = Get_direction_NoWrap(dy, dx);
	static const int deltas[16] = {0, -1, 1, -1, 1, 0, 1, 1, 0, 1, -1, 1, -1, 0, -1, -1};
	const int        dirx       = deltas[2 * dir];
	const int        diry       = deltas[2 * dir + 1];
	if (dirx == 1) {
		gwin->view_right();
	} else if (dirx == -1) {
		gwin->view_left();
	}
	if (diry == 1) {
		gwin->view_down();
	} else if (diry == -1) {
		gwin->view_up();
	}
}

/*
 *  Do the 'wizard's eye' spell by letting the user browse around.
 */

void Wizard_eye(long msecs    // Length of time in milliseconds.
) {
	// Center of screen.
	const int cx = gwin->get_width() / 2;
	const int cy = gwin->get_height() / 2;

	const bool   os           = Mouse::mouse()->is_onscreen();
	const uint32 stop_time    = SDL_GetTicks() + msecs;
	uint32       last_repaint = 0;    // For insuring animation repaints.
	bool         timeout      = false;
	while (!timeout) {
		if (touchui != nullptr) {
			touchui->showButtonControls();
			touchui->hideGameControls();
		}
		if (Face_stats::Visible()) {
			Face_stats::HideGump();
		}
		if (ShortcutBar_gump::Visible()) {
			ShortcutBar_gump::HideGump();
		}

		Delay();    // Wait a fraction of a second.

		Mouse::mouse()->hide();    // Turn off mouse.
		Mouse::mouse_update    = false;
		SDL_Renderer* renderer = SDL_GetRenderer(gwin->get_win()->get_screen_window());
		SDL_Event     event;
		while (SDL_PollEvent(&event)) {
			SDL_ConvertEventToRenderCoordinates(renderer, &event);
			switch (event.type) {
			case SDL_EVENT_FINGER_MOTION: {
				if (event.tfinger.dy > 0) {
					gwin->view_down();
				} else if (event.tfinger.dy < 0) {
					gwin->view_up();
				}
				if (event.tfinger.dx > 0) {
					gwin->view_right();
				} else if (event.tfinger.dx < 0) {
					gwin->view_left();
				}
				break;
			}
			case SDL_EVENT_MOUSE_MOTION: {
				int mx;
				int my;
				gwin->get_win()->screen_to_game(event.motion.x, event.motion.y, gwin->get_fastmouse(), mx, my);

				Mouse::mouse()->move(mx, my);
				Mouse::mouse()->set_shape(Mouse::mouse()->get_short_arrow(Get_direction_NoWrap(cy - my, mx - cx)));
				Mouse::mouse_update = true;
				break;
			}
			case SDL_EVENT_KEY_DOWN:
				if (event.key.key == SDLK_ESCAPE) {
					timeout = true;
				}
			}
		}
		// Get current time, & animate.
		const uint32 ticks = SDL_GetTicks();
		Game::set_ticks(ticks);
		if (ticks > stop_time) {
			timeout = true;
		}
		if (gwin->have_focus()) {
			gwin->get_tqueue()->activate(ticks);
		}
		// Show animation every 1/20 sec.
		if (ticks > last_repaint + 50 || gwin->was_painted()) {
			// Right mouse button down?
			const int ms = SDL_GetMouseState(nullptr, nullptr);
			int       mx = Mouse::mouse()->get_mousex();
			int       my = Mouse::mouse()->get_mousey();
			if (SDL_BUTTON_RMASK & ms) {
				Shift_wizards_eye(mx, my);
			}
			gwin->set_all_dirty();
			gwin->paint_dirty();
			// Paint sprite over view.
			ShapeID      eye(10, 0, SF_SPRITES_VGA);
			Shape_frame* spr = eye.get_shape();
			// Center it.
			const int w    = gwin->get_width();
			const int h    = gwin->get_height();
			const int sw   = spr->get_width();
			const int sh   = spr->get_height();
			const int topx = (w - sw) / 2;
			const int topy = (h - sh) / 2;
			eye.paint_shape(topx + spr->get_xleft(), topy + spr->get_yabove());
			const int sizex = (w - 320) / 2;
			const int sizey = (h - 200) / 2;
			if (sizey) {    // Black-fill area outside original resolution.
				gwin->get_win()->fill8(0, w, sizey, 0, 0);
				gwin->get_win()->fill8(0, w, sizey, 0, h - sizey);
			}
			if (sizex) {
				gwin->get_win()->fill8(0, sizex, 200, 0, sizey);
				gwin->get_win()->fill8(0, sizex, 200, w - sizex, sizey);
			}
			while (ticks > last_repaint + 50) {
				last_repaint += 50;
			}
		}

		Mouse::mouse()->show();       // Re-display mouse.
		if (!gwin->show() &&          // Blit to screen if necessary.
			Mouse::mouse_update) {    // If not, did mouse change?
			Mouse::mouse()->blit_dirty();
		}
		if (touchui != nullptr) {
			touchui->showGameControls();
		}
		if (!Face_stats::Visible()) {
			Face_stats::ShowGump();
		}
		if (!ShortcutBar_gump::Visible()) {
			ShortcutBar_gump::ShowGump();
		}
	}

	if (!os) {
		Mouse::mouse()->hide();
	}
	gwin->center_view(gwin->get_main_actor()->get_tile());
}

void increase_scaleval() {
	if (!cheat()) {
		return;
	}

	current_scaleval++;
	if (current_scaleval >= 9) {
		current_scaleval = 1;
	}
	set_scaleval(current_scaleval);
}

void decrease_scaleval() {
	if (!cheat()) {
		return;
	}

	current_scaleval--;
	if (current_scaleval < 1) {
		current_scaleval = 8;
	}
	set_scaleval(current_scaleval);
}

void set_scaleval(int new_scaleval) {
	const int  scaler     = gwin->get_win()->get_scaler();
	const bool fullscreen = gwin->get_win()->is_fullscreen();
	if (new_scaleval >= 1 && !fullscreen && scaler == Image_window::point && cheat.in_map_editor()) {
		current_scaleval = new_scaleval;
		bool share_settings;
		config->value("config/video/share_video_settings", share_settings, true);
		const string& vidStr = (fullscreen || share_settings) ? "config/video" : "config/video/window";
		int           resx;
		int           resy;
		config->value(vidStr + "/display/width", resx);
		config->value(vidStr + "/display/height", resy);

		// for Studio zooming we set game area to auto, fill quality to point,
		// fill mode to fill and increase/decrease the scale value
		gwin->resized(resx, resy, fullscreen, 0, 0, current_scaleval, scaler, Image_window::Fill, Image_window::point);
	}
}

void make_screenshot(bool silent) {
	// TODO: Maybe some form of "My Pictures" on Windows.
	const string     savegamepath = get_system_path("<SAVEGAME>");
	const size_t     strsize      = savegamepath.size() + 20;
	char*            fn           = new char[strsize];
	bool             namefound    = false;
	Effects_manager* eman         = gwin->get_effects();

	// look for the next available exult???.pcx or .png file
	for (int i = 0; i < 1000 && !namefound; i++) {
		snprintf(fn, strsize, "%s/exult%03i." EXULT_IMAGE_SUFFIX, savegamepath.c_str(), i);
		FILE* f = fopen(fn, "rb");
		if (f) {
			fclose(f);
		} else {
			namefound = true;
		}
	}

	if (!namefound) {
		if (!silent) {
			eman->center_text(get_text_msg(0x740 - msg_file_start));    // "Too many screenshots"
		}
	} else {
		SDL_IOStream* dst = SDL_IOFromFile(fn, "wb");

		if (gwin->get_win()->screenshot(dst, false)) {
			cout << "Screenshot saved in " << fn << endl;
			if (!silent) {
				eman->center_text(get_text_msg(0x741 - msg_file_start));    // "Screenshot"
			}
		} else {
			if (!silent) {
				eman->center_text(get_text_msg(0x742 - msg_file_start));    // "Screenshot failed"
			}
		}
	}
	delete[] fn;
}

void change_gamma(bool down) {
	double       r;
	double       g;
	double       b;
	char         text[256];
	const double delta = down ? 0.05 : -0.05;
	Image_window8::get_gamma(r, g, b);
	Image_window8::set_gamma(r + delta, g + delta, b + delta);
	gwin->get_pal()->apply(true);    // So new brightness applies.

	// Message
	Image_window8::get_gamma(r, g, b);
	std::ostringstream s;
	s << get_text_msg(0x743 - msg_file_start) << std::fixed    // "Gamma set to"
	  << std::setprecision(2) << " R: " << r << " G: " << g << " B: " << b;
	gwin->get_effects()->center_text(s.str().c_str());

	int igam = std::lround(r * 10000);
	snprintf(text, sizeof(text), "%d.%04d", igam / 10000, igam % 10000);
	config->set("config/video/gamma/red", text, true);

	igam = std::lround(g * 10000);
	snprintf(text, sizeof(text), "%d.%04d", igam / 10000, igam % 10000);
	config->set("config/video/gamma/green", text, true);

	igam = std::lround(b * 10000);
	snprintf(text, sizeof(text), "%d.%04d", igam / 10000, igam % 10000);
	config->set("config/video/gamma/blue", text, true);
}

void BuildGameMap(BaseGameInfo* game, int mapnum) {
	// create 2048x2048 screenshots of the full Ultima 7 map.
	// WARNING!! Takes up lots of memory and diskspace!
	if (arg_buildmap >= 0) {
		int maplift = 16;
		switch (arg_buildmap) {
		case 0:
			maplift = 16;
			break;
		case 1:
			maplift = 10;
			break;
		case 2:
			maplift = 5;
			break;
		}
		int w;
		int h;
		int sc;
		int sclr;
		h = w = c_tilesize * c_tiles_per_schunk;
		sc    = 1;
		sclr  = Image_window::point;
		Image_window8::set_gamma(1, 1, 1);
		const Image_window::FillMode fillmode = Image_window::Fit;

		// string    fullscreenstr;      // Check config. for fullscreen mode.
		// config->value("config/video/fullscreen",fullscreenstr,"no");
		//  set windowed mode
		// config->set("config/video/fullscreen","no",false);
		gwin = new Game_window(w, h, false, w, h, sc, sclr, fillmode, sclr);
		// restore original fullscreen setting
		// config->set("config/video/fullscreen",fullscreenstr,true);
		Audio::Init();
		Game::create_game(game);
		gwin->init_files(false);    // init, but don't show plasma
		gwin->get_map()->init();    // +++++Got to clean this up.
		gwin->set_map(mapnum);
		gwin->get_pal()->set(0);
		const string savegamepath = get_system_path("<SAVEGAME>");
		for (int x = 0; x < c_num_chunks / c_chunks_per_schunk; x++) {
			for (int y = 0; y < c_num_chunks / c_chunks_per_schunk; y++) {
				gwin->paint_map_at_tile(0, 0, w, h, x * c_tiles_per_schunk, y * c_tiles_per_schunk, maplift);
				const size_t strsize = savegamepath.size() + 20;
				char*        fn      = new char[strsize];
				snprintf(fn, strsize, "%s/u7map%02x." EXULT_IMAGE_SUFFIX, savegamepath.c_str(), (12 * y) + x);
				SDL_IOStream* dst = SDL_IOFromFile(fn, "wb");
				cerr << x << "," << y << ": ";
				gwin->get_win()->screenshot(dst, true);
			}
		}
		cout << "--buildmap saved the map screenshots in " << savegamepath << endl;
		Audio::Destroy();
		exit(0);
	}
}

// Applies the UI layer configuration from the config file to the game window.
static void apply_ui_layer_config() {
	if (gwin == nullptr) {
		return;
	}
	bool ui_universal;
	config->value("config/video/ui/universal", ui_universal, true);

	auto normalize_dims = [](int& width, int& height) {
		if (width == 0 && height == 0) {
			return;
		}
		if (width <= 0 || height <= 0) {
			width  = 420;
			height = 263;
		}
	};

	struct LayerUiCfg {
		int                    width;
		int                    height;
		int                    scaler;
		Image_window::FillMode fillmode;
		int                    fill_scaler;
		int                    palette;    // Image_window::UiPaletteMode.
	};

	auto palette_from_string = [](const string& s, int fallback) {
		if (s == "day") {
			return static_cast<int>(Image_window::UiPaletteDay);
		}
		if (s == "dusk") {
			return static_cast<int>(Image_window::UiPaletteDusk);
		}
		if (s == "invisible") {
			return static_cast<int>(Image_window::UiPaletteInvisible);
		}
		if (s == "overcast") {
			return static_cast<int>(Image_window::UiPaletteOvercast);
		}
		if (s == "fog") {
			return static_cast<int>(Image_window::UiPaletteFog);
		}
		if (s == "spell") {
			return static_cast<int>(Image_window::UiPaletteSpell);
		}
		if (s == "candle") {
			return static_cast<int>(Image_window::UiPaletteCandle);
		}
		if (s == "red") {
			return static_cast<int>(Image_window::UiPaletteRed);
		}
		if (s == "lightning") {
			return static_cast<int>(Image_window::UiPaletteLightning);
		}
		if (s == "single_light") {
			return static_cast<int>(Image_window::UiPaletteSingleLight);
		}
		if (s == "many_lights") {
			return static_cast<int>(Image_window::UiPaletteManyLights);
		}
		if (s == "disabled") {
			return static_cast<int>(Image_window::UiPaletteDisabled);
		}
		return fallback;
	};
	auto palette_to_string = [](int mode) -> const char* {
		switch (mode) {
		case Image_window::UiPaletteDay:
			return "day";
		case Image_window::UiPaletteDusk:
			return "dusk";
		case Image_window::UiPaletteInvisible:
			return "invisible";
		case Image_window::UiPaletteOvercast:
			return "overcast";
		case Image_window::UiPaletteFog:
			return "fog";
		case Image_window::UiPaletteSpell:
			return "spell";
		case Image_window::UiPaletteCandle:
			return "candle";
		case Image_window::UiPaletteRed:
			return "red";
		case Image_window::UiPaletteLightning:
			return "lightning";
		case Image_window::UiPaletteSingleLight:
			return "single_light";
		case Image_window::UiPaletteManyLights:
			return "many_lights";
		default:
			return "disabled";
		}
	};

	auto read_layer_cfg = [&](const string& base, const LayerUiCfg& fallback) {
		LayerUiCfg cfg = fallback;
		config->value(base + "/width", cfg.width, fallback.width);
		config->value(base + "/height", cfg.height, fallback.height);
		normalize_dims(cfg.width, cfg.height);

		string s;
		config->value(base + "/scale_method", s, Image_window::get_name_for_scaler(fallback.scaler));
		cfg.scaler = Image_window::get_scaler_for_name(s.c_str());
		if (cfg.scaler < 0) {
			cfg.scaler = fallback.scaler;
		}

		string fb_fmode;
		Image_window::fillmode_to_string(fallback.fillmode, fb_fmode);
		string fm;
		config->value(base + "/fill_mode", fm, fb_fmode.c_str());
		cfg.fillmode = Image_window::string_to_fillmode(fm.c_str());
		if (cfg.fillmode == 0) {
			cfg.fillmode = fallback.fillmode;
		}

		string fs;
		config->value(base + "/fill_scaler", fs, Image_window::get_name_for_scaler(fallback.fill_scaler));
		cfg.fill_scaler = Image_window::get_scaler_for_name(fs.c_str());
		if (cfg.fill_scaler < 0) {
			cfg.fill_scaler = fallback.fill_scaler;
		}

		string pl;
		config->value(base + "/palette", pl, palette_to_string(fallback.palette));
		cfg.palette = palette_from_string(pl, fallback.palette);
		return cfg;
	};

	auto write_layer_cfg = [&](const string& base, const LayerUiCfg& cfg, bool overwrite) {
		if (overwrite || !config->key_exists(base + "/width")) {
			config->set(base + "/width", cfg.width, false);
		}
		if (overwrite || !config->key_exists(base + "/height")) {
			config->set(base + "/height", cfg.height, false);
		}
		if (overwrite || !config->key_exists(base + "/scale_method")) {
			config->set(base + "/scale_method", Image_window::get_name_for_scaler(cfg.scaler), false);
		}
		if (overwrite || !config->key_exists(base + "/fill_mode")) {
			string fmode_s;
			Image_window::fillmode_to_string(cfg.fillmode, fmode_s);
			config->set(base + "/fill_mode", fmode_s, false);
		}
		if (overwrite || !config->key_exists(base + "/fill_scaler")) {
			config->set(base + "/fill_scaler", Image_window::get_name_for_scaler(cfg.fill_scaler), false);
		}
		if (overwrite || !config->key_exists(base + "/palette")) {
			config->set(base + "/palette", palette_to_string(cfg.palette), false);
		}
	};

	LayerUiCfg global_cfg;
	global_cfg.width  = 420;
	global_cfg.height = 263;
	config->value("config/video/ui/width", global_cfg.width, 420);
	config->value("config/video/ui/height", global_cfg.height, 263);
	normalize_dims(global_cfg.width, global_cfg.height);
	{
		string s;
		config->value("config/video/ui/scale_method", s, Image_window::get_name_for_scaler(Image_window::point));
		global_cfg.scaler = Image_window::get_scaler_for_name(s.c_str());
		if (global_cfg.scaler < 0) {
			global_cfg.scaler = Image_window::point;
		}
		string fit_default;
		Image_window::fillmode_to_string(Image_window::Fit, fit_default);
		string fm;
		config->value("config/video/ui/fill_mode", fm, fit_default.c_str());
		global_cfg.fillmode = Image_window::string_to_fillmode(fm.c_str());
		if (global_cfg.fillmode == 0) {
			global_cfg.fillmode = Image_window::Fit;
		}
		string fs;
		config->value("config/video/ui/fill_scaler", fs, Image_window::get_name_for_scaler(Image_window::point));
		global_cfg.fill_scaler = Image_window::get_scaler_for_name(fs.c_str());
		if (global_cfg.fill_scaler < 0) {
			global_cfg.fill_scaler = Image_window::point;
		}
		string pl;
		config->value("config/video/ui/palette", pl, "disabled");
		global_cfg.palette = palette_from_string(pl, Image_window::UiPaletteDisabled);
	}

	config->set("config/video/ui/universal", ui_universal ? "yes" : "no", false);
	write_layer_cfg("config/video/ui", global_cfg, true);

	gwin->set_ui_config(global_cfg.width, global_cfg.height, global_cfg.scaler, global_cfg.fillmode, global_cfg.fill_scaler);

	auto apply_named_layer = [&](Image_window::UiLayerKind kind, const string& key) {
		const string base = "config/video/ui/" + key;
		LayerUiCfg   cfg  = ui_universal ? global_cfg : read_layer_cfg(base, global_cfg);
		gwin->set_ui_layer_config(kind, cfg.width, cfg.height, cfg.scaler, cfg.fillmode, cfg.fill_scaler);
		gwin->set_ui_layer_palette(kind, cfg.palette);
		write_layer_cfg(base, cfg, !ui_universal);
	};

	apply_named_layer(Image_window::UiLayerConversations, "conversations");
	apply_named_layer(Image_window::UiLayerMousePointer, "mouse_pointer");
	apply_named_layer(Image_window::UiLayerGumps, "gumps");
	apply_named_layer(Image_window::UiLayerHudGumps, "hud_gumps");
	apply_named_layer(Image_window::UiLayerTextGumps, "text_gumps");
	apply_named_layer(Image_window::UiLayerModalGumps, "modal_gumps");
	apply_named_layer(Image_window::UiLayerDisplayMap, "display_map");
	apply_named_layer(Image_window::UiLayerTextEffects, "text_effect");
}

/*
 *  Most of the game setable video configuration stuff is stored here so
 *  it isn't duplicated all over the place. fullscreen is determined
 *  before coming here. config->write_back() is done after (if needed).
 *  video_init does save before trying to open the Game_window just in case
 */
void setup_video(
		bool fullscreen, int setup_video_type, int resx, int resy, int gw, int gh, int scaleval, int scaler,
		Image_window::FillMode fillmode, int fill_scaler) {
	string fmode_string;
	string sclr;
	string scalerName;
	string fillScalerName;
	bool   video_init  = false;
	bool   set_config  = false;
	bool   change_gwin = false;
	bool   menu_init   = false;
	bool   read_config = false;
	if (setup_video_type == VIDEO_INIT) {
		read_config = video_init = set_config = true;
	} else if (setup_video_type == TOGGLE_FULLSCREEN) {
		read_config = change_gwin = true;
	} else if (setup_video_type == MENU_INIT) {
		read_config = menu_init = true;
	} else if (setup_video_type == SET_CONFIG) {
		set_config = true;
	}
	bool share_settings;
	config->value("config/video/share_video_settings", share_settings, true);
	const string vidStr((fullscreen || share_settings) ? "config/video" : "config/video/window");
	if (read_config) {
#ifdef DEBUG
		cout << "Reading video menu adjustable configuration options" << endl;
#endif
#if defined(SDL_PLATFORM_IOS) || defined(ANDROID)
		// Default resolution is 320x240 with 1x scaling
		const int    w                   = 320;
		const int    h                   = 240;
		const int    sc                  = 1;
		const string default_scaler      = "point";
		const string default_fill_scaler = "point";
		const string default_fmode       = "Fill";
		fullscreen                       = true;
		// [SDL 3] force_bpp is set to 32 in imagewin/imagewin.cc
		// discard the config/video/force_bpp
#else
		// Default resolution is 320x240 with 2x scaling
		const int    w                   = 320;
		const int    h                   = 240;
		const int    sc                  = 2;
		const string default_scaler      = "point";
		const string default_fill_scaler = "point";
		const string default_fmode       = "Fit";
#endif
		string fill_scaler_str;
		if (video_init) {
			// Convert from old video dims to new
			if (config->key_exists("config/video/width")) {
				config->value("config/video/width", resx, w);
				config->remove("config/video/width", false);
			} else {
				resx = w;
			}
			if (config->key_exists("config/video/height")) {
				config->value("config/video/height", resy, h);
				config->remove("config/video/height", false);
			} else {
				resy = h;
			}
		} else {
			resx = w;
			resy = h;
		}
		config->value(vidStr + "/scale_method", sclr, default_scaler.c_str());
		config->value(vidStr + "/scale", scaleval, sc);
		scaler = Image_window::get_scaler_for_name(sclr.c_str());
		// Ensure a default scaler if a wrong scaler name is set
		if (scaler == Image_window::NoScaler || scaler == Image_window::SDLScaler) {
			scaler = Image_window::get_scaler_for_name(default_scaler.c_str());
		}
		// Ensure proper values for scaleval based on scaler.
		if (scaler == Image_window::Hq3x || scaler == Image_window::_3xBR) {
			scaleval = 3;
		} else if (scaler == Image_window::Hq4x || scaler == Image_window::_4xBR) {
			scaleval = 4;
		} else if (
				scaler != Image_window::point && scaler != Image_window::SDLScaler && scaler != Image_window::interlaced
				&& scaler != Image_window::bilinear) {
			scaleval = 2;
		}
		int dw = resx * scaleval;
		int dh = resy * scaleval;
#if defined(SDL_PLATFORM_IOS) || defined(ANDROID)
		// Default display is desktop
		const SDL_DisplayMode* dispmode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
		if (dispmode) {
			dw = dispmode->w;
			dh = dispmode->h;
		}
#else
		// Default display is 1024x768
		dw = (dw > 1024 ? dw : 1024);
		dh = (dh > 768 ? dh : 768);
#endif
		config->value(vidStr + "/display/width", resx, dw);
		config->value(vidStr + "/display/height", resy, dh);
		config->value(vidStr + "/game/width", gw, 320);
		config->value(vidStr + "/game/height", gh, 200);
		config->value(vidStr + "/fill_mode", fmode_string, default_fmode);
		fillmode = Image_window::string_to_fillmode(fmode_string.c_str());
		if (fillmode == 0) {
			fillmode = Image_window::AspectCorrectFit;
		}
		config->value(vidStr + "/fill_scaler", fill_scaler_str, default_fill_scaler);
		fill_scaler = Image_window::get_scaler_for_name(fill_scaler_str.c_str());
		if (fill_scaler == Image_window::NoScaler) {
			fill_scaler = Image_window::bilinear;
		}
	}
	if (set_config) {
		scalerName     = Image_window::get_name_for_scaler(scaler);
		fillScalerName = Image_window::get_name_for_scaler(fill_scaler);
		Image_window::fillmode_to_string(fillmode, fmode_string);
#ifdef DEBUG
		cout << "Setting video menu adjustable configuration options " << resx << " resX, " << resy << " resY, " << gw << " gameW, "
			 << gh << " gameH, " << scaleval << " scale, " << scalerName << " scaler, " << fmode_string << " fill mode, "
			 << fillScalerName << " fill scaler, " << (fullscreen ? "full screen" : "window") << endl;
#endif
		config->set((vidStr + "/display/width").c_str(), resx, false);
		config->set((vidStr + "/display/height").c_str(), resy, false);
		config->set((vidStr + "/game/width").c_str(), gw, false);
		config->set((vidStr + "/game/height").c_str(), gh, false);
		config->set((vidStr + "/scale").c_str(), scaleval, false);
		config->set((vidStr + "/scale_method").c_str(), scalerName, false);
		config->set((vidStr + "/fill_mode").c_str(), fmode_string, false);
		config->set((vidStr + "/fill_scaler").c_str(), fillScalerName, false);
	}
	if (video_init) {
#ifdef DEBUG
		cout << "Initializing Game_window to " << resx << " resX, " << resy << " resY, " << gw << " gameW, " << gh << " gameH, "
			 << scaleval << " scale, " << scalerName << " scaler, " << fmode_string << " fill mode, " << fillScalerName
			 << " fill scaler, " << (fullscreen ? "full screen" : "window") << endl;
#endif
		config->set("config/video/share_video_settings", share_settings ? "yes" : "no", false);
		config->write_back();
		gwin = new Game_window(resx, resy, fullscreen, gw, gh, scaleval, scaler, fillmode, fill_scaler);
		// Ensure proper clipping:
		gwin->get_win()->clear_clip();
	} else if (change_gwin) {
#ifdef DEBUG
		if (!set_config) {
			Image_window::fillmode_to_string(fillmode, fmode_string);
			scalerName     = Image_window::get_name_for_scaler(scaler);
			fillScalerName = Image_window::get_name_for_scaler(fill_scaler);
		}
		cout << "Changing Game_window to " << resx << " resX, " << resy << " resY, " << gw << " gameW, " << gh << " gameH, "
			 << scaleval << " scale, " << scalerName << " scaler, " << fmode_string << " fill mode, " << fillScalerName
			 << " fill scaler, " << (fullscreen ? "full screen" : "window") << endl;
#endif
		gwin->resized(resx, resy, fullscreen, gw, gh, scaleval, scaler, fillmode, fill_scaler);
	}
	if ((video_init || change_gwin) && gwin != nullptr) {
		// Apply the overlay-layer ("UI") scaling settings.
		apply_ui_layer_config();
	}
	if (menu_init) {
#ifdef DEBUG
		Image_window::fillmode_to_string(fillmode, fmode_string);
		scalerName     = Image_window::get_name_for_scaler(scaler);
		fillScalerName = Image_window::get_name_for_scaler(fill_scaler);
		cout << "Initializing video options menu settings " << resx << " resX, " << resy << " resY, " << gw << " gameW, " << gh
			 << " gameH, " << scaleval << " scale, " << scalerName << " scaler, " << fmode_string << " fill mode, "
			 << fillScalerName << " fill scaler, " << (fullscreen ? "full screen" : "window") << endl;
#endif
		VideoOptions_gump* videoGump = VideoOptions_gump::get_instance();
		videoGump->set_scaling(scaleval - 1);
		videoGump->set_scaler(scaler);
		videoGump->set_resolution(resx << 16 | resy);
		videoGump->set_game_resolution(gw << 16 | gh);
		videoGump->set_fill_scaler(fill_scaler);
		videoGump->set_fill_mode(fillmode);
	}
}

#ifdef USE_EXULTSTUDIO

/*
 *  Show a grid being dragged.
 */

static void Move_grid(
		int x, int y,                       // Mouse coords. within window.
		int prevx, int prevy,               // Prev. coords, or -1.
		bool ireg,                          // A single IREG object?
		int xtiles, int ytiles,             // Dimension of grid to show.
		int tiles_right, int tiles_below    // # tiles to show to right of and
											//   below (x, y).
) {
	// int scale = gwin->get_win()->get_scale();
	// x /= scale;           // Watch for scaled window.
	// y /= scale;
	gwin->get_win()->screen_to_game(x, y, false, x, y);

	const int lift = cheat.get_edit_lift();
	x += lift * 4 - 1;    // Take lift into account, round.
	y += lift * 4 - 1;
	int tx = x / c_tilesize;    // Figure tile on ground.
	int ty = y / c_tilesize;
	tx += tiles_right;
	ty += tiles_below;
	if (prevx != -1) {    // See if moved to a new tile.
		gwin->get_win()->screen_to_game(prevx, prevy, false, prevx, prevy);
		prevx += lift * 4 - 1;    // Take lift into account, round.
		prevy += lift * 4 - 1;
		int ptx = prevx / c_tilesize;
		int pty = prevy / c_tilesize;
		ptx += tiles_right;
		pty += tiles_below;
		if (tx == ptx && ty == pty) {
			return;    // Will be in same tile.
		}
		// Repaint over old area.
		const int pad = 8;
		TileRect  r(
                (ptx - xtiles + 1) * c_tilesize - pad, (pty - ytiles + 1) * c_tilesize - pad, xtiles * c_tilesize + 2 * pad,
                ytiles * c_tilesize + 2 * pad);
		r = gwin->clip_to_win(r);
		gwin->add_dirty(r);
		gwin->paint_dirty();
	}
	// First see if it's a gump.
	if (ireg && gwin->get_gump_man()->find_gump(x, y)) {
		return;    // Skip if so.
	}
	tx -= xtiles - 1;    // Get top-left of footprint.
	ty -= ytiles - 1;
	// Let's try a green outline.
	const int      pix = Shape_manager::get_instance()->get_special_pixel(POISON_PIXEL);
	Image_window8* win = gwin->get_win();
	win->set_clip(0, 0, win->get_game_width(), win->get_game_height());
	for (int Y = 0; Y <= ytiles; Y++) {
		win->fill8(pix, xtiles * c_tilesize, 1, tx * c_tilesize, (ty + Y) * c_tilesize);
	}
	for (int X = 0; X <= xtiles; X++) {
		win->fill8(pix, 1, ytiles * c_tilesize, (tx + X) * c_tilesize, ty * c_tilesize);
	}
	win->clear_clip();
	gwin->set_painted();
}

/*
 *  Show where a shape dragged from a shape-chooser will go.
 *  ALSO, this is called with shape==-1 to just force a repaint.
 */

static void Move_dragged_shape(
		int shape, int frame,    // What to create, OR -1 to just
		//   repaint window.
		int x, int y,            // Mouse coords. within window.
		int prevx, int prevy,    // Prev. coords, or -1.
		bool show                // Blit window.
) {
	if (shape == -1) {
		gwin->set_all_dirty();
		return;
	}
	const Shape_info& info = ShapeID::get_info(shape);
	// Get footprint in tiles.
	const int xtiles = info.get_3d_xtiles(frame);
	const int ytiles = info.get_3d_ytiles(frame);
	const int sclass = info.get_shape_class();
	// Is it an ireg (changeable) obj?
	const bool ireg = (sclass != Shape_info::unusable && sclass != Shape_info::building);
	Move_grid(x, y, prevx, prevy, ireg, xtiles, ytiles, 0, 0);
	if (show) {
		gwin->show();
	}
}

/*
 *  Show where a shape dragged from a shape-chooser will go.
 */

static void Move_dragged_combo(
		int xtiles, int ytiles,           // Dimensions in tiles.
		int tiles_right,                  // Tiles right of & below hot-spot.
		int tiles_below, int x, int y,    // Mouse coords. within window.
		int prevx, int prevy,             // Prev. coords, or -1.
		bool show                         // Blit window.
) {
	Move_grid(x, y, prevx, prevy, false, xtiles, ytiles, tiles_right, tiles_below);
	if (show) {
		gwin->show();
	}
}

/*
 *  Create an object as moveable (IREG) or fixed.
 */

static Game_object_shared Create_object(
		int shape, int frame,    // What to create.
		bool& ireg               // Rets. TRUE if ireg (moveable).
) {
	const Shape_info& info   = ShapeID::get_info(shape);
	const int         sclass = info.get_shape_class();
	// Is it an ireg (changeable) obj?
	ireg = (sclass != Shape_info::unusable && sclass != Shape_info::building);
	Game_object_shared newobj;
	if (ireg) {
		newobj = gwin->get_map()->create_ireg_object(info, shape, frame, 0, 0, 0);
	} else {
		newobj = gwin->get_map()->create_ifix_object(shape, frame);
	}
	return newobj;
}

/*
 *  Drop a shape dragged from a shape-chooser via drag-and-drop.
 */

static void Drop_dragged_shape(
		int shape, int frame,    // What to create.
		int x, int y             // Mouse coords. within window.
) {
	if (!cheat.in_map_editor()) {    // Get into editing mode.
		cheat.toggle_map_editor();
	}
	cheat.clear_selected();    // Remove old selected.
	gwin->get_map()->set_map_modified();
	gwin->get_win()->screen_to_game(x, y, false, x, y);
	const ShapeID sid(shape, frame);
	if (gwin->skip_lift == 0) {    // Editing terrain?
		int            tx    = (gwin->get_scrolltx() + x / c_tilesize) % c_num_tiles;
		int            ty    = (gwin->get_scrollty() + y / c_tilesize) % c_num_tiles;
		const int      cx    = tx / c_tiles_per_chunk;
		const int      cy    = ty / c_tiles_per_chunk;
		Map_chunk*     chunk = gwin->get_map()->get_chunk(cx, cy);
		Chunk_terrain* ter   = chunk->get_terrain();
		tx %= c_tiles_per_chunk;
		ty %= c_tiles_per_chunk;
		const ShapeID curid = ter->get_flat(tx, ty);
		if (sid.get_shapenum() != curid.get_shapenum() || sid.get_framenum() != curid.get_framenum()) {
			ter->set_flat(tx, ty, sid);
			Game_map::set_chunk_terrains_modified();
			gwin->set_all_dirty();    // ++++++++For now.++++++++++
		}
		return;
	}
	Shape_frame* sh = sid.get_shape();
	if (!sh || !sh->is_rle()) {    // Flats are only for terrain.
		return;                    // Shouldn't happen.
	}
	cout << "Last drag pos: (" << x << ", " << y << ')' << endl;
	cout << "Create shape (" << shape << '/' << frame << ')' << endl;
	bool                     ireg;    // Create object.
	const Game_object_shared newobj = Create_object(shape, frame, ireg);
	Dragging_info            drag(newobj);
	drag.drop(x, y, true);    // (Dels if it fails.)
}

/*
 *  Drop a chunk dragged from a chunk-chooser via drag-and-drop.
 */

static void Drop_dragged_chunk(
		int chunknum,    // Index in 'u7chunks'.
		int x, int y     // Mouse coords. within window.
) {
	if (!cheat.in_map_editor()) {    // Get into editing mode.
		cheat.toggle_map_editor();
	}
	gwin->get_win()->screen_to_game(x, y, false, x, y);
	cout << "Last drag pos: (" << x << ", " << y << ')' << endl;
	cout << "Set chunk (" << chunknum << ')' << endl;
	// Need chunk-coordinates.
	const int tx = (gwin->get_scrolltx() + x / c_tilesize) % c_num_tiles;
	const int ty = (gwin->get_scrollty() + y / c_tilesize) % c_num_tiles;
	const int cx = tx / c_tiles_per_chunk;
	const int cy = ty / c_tiles_per_chunk;
	gwin->get_map()->set_chunk_terrain(cx, cy, chunknum);
	gwin->paint();
}

/*
 *  Drop a npc dragged from a npc-chooser via drag-and-drop.
 */

static void Drop_dragged_npc(
		int npcnum, int x, int y    // Mouse coords. within window.
) {
	if (!cheat.in_map_editor()) {    // Get into editing mode.
		cheat.toggle_map_editor();
	}
	gwin->get_win()->screen_to_game(x, y, false, x, y);
	cout << "Last drag pos: (" << x << ", " << y << ')' << endl;
	cout << "Set npc (" << npcnum << ')' << endl;
	Actor* npc = gwin->get_npc(npcnum);
	if (!npc) {
		return;
	}
	const Game_object_shared safe_npc = npc->shared_from_this();
	Game_object_shared       npckeep;
	if (npc->is_pos_invalid()) {    // Brand new?
		npc->clear_flag(Obj_flags::dead);
	} else {
		npc->remove_this(&npckeep);    // Remove if already on map.
	}
	Dragging_info drag(safe_npc);
	if (drag.drop(x, y)) {
		npc->set_unused(false);
	}
	gwin->paint();
}

/*
 *  Drop a combination object dragged from ExultStudio.
 */

void Drop_dragged_combo(
		int            cnt,      // # shapes.
		U7_combo_data* combo,    // The shapes.
		int x, int y             // Mouse coords. within window.
) {
	if (!cheat.in_map_editor()) {    // Get into editing mode.
		cheat.toggle_map_editor();
	}
	cheat.clear_selected();    // Remove old selected.
	gwin->get_win()->screen_to_game(x, y, false, x, y);
	const int at_lift = cheat.get_edit_lift();
	x += at_lift * 4 - 1;    // Take lift into account, round.
	y += at_lift * 4 - 1;
	// Figure tile at mouse pos.
	const int tx = (gwin->get_scrolltx() + x / c_tilesize) % c_num_tiles;
	const int ty = (gwin->get_scrollty() + y / c_tilesize) % c_num_tiles;
	for (int i = 0; i < cnt; i++) {
		// Drop each shape.
		const U7_combo_data& elem = combo[i];
		// Figure new tile coord.
		int ntx = (tx + elem.tx) % c_num_tiles;
		int nty = (ty + elem.ty) % c_num_tiles;
		int ntz = at_lift + elem.tz;
		if (ntz < 0) {
			ntz = 0;
		}
		const ShapeID sid(elem.shape, elem.frame);
		if (gwin->skip_lift == 0) {    // Editing terrain?
			const int      cx    = ntx / c_tiles_per_chunk;
			const int      cy    = nty / c_tiles_per_chunk;
			Map_chunk*     chunk = gwin->get_map()->get_chunk(cx, cy);
			Chunk_terrain* ter   = chunk->get_terrain();
			ntx %= c_tiles_per_chunk;
			nty %= c_tiles_per_chunk;
			ter->set_flat(ntx, nty, sid);
			Game_map::set_chunk_terrains_modified();
			continue;
		}
		bool                     ireg;    // Create object.
		const Game_object_shared newobj = Create_object(elem.shape, elem.frame, ireg);
		newobj->set_invalid();    // Not in world.
		newobj->move(ntx, nty, ntz);
		// Add to selection.
		cheat.append_selected(newobj.get());
	}
	gwin->set_all_dirty();    // For now, until we clear out grid.
}

void Set_dragged_shape(int file, int shnum, int frnum) {
	drag_shfile = file;
	drag_shpnum = shnum;
	drag_shfnum = frnum;
	drag_cbcnt  = -1;
	drag_npcnum = -1;
	drag_cnknum = -1;
}

void Set_dragged_combo(int cnt, int xtl, int ytl, int rtl, int btl) {
	drag_shpnum   = -1;
	drag_cbcnt    = cnt;
	drag_cbxtiles = xtl;
	drag_cbytiles = ytl;
	drag_cbrtiles = rtl;
	drag_cbbtiles = btl;
	drag_npcnum   = -1;
	drag_cnknum   = -1;
}

void Set_dragged_npc(int npcnum) {
	drag_shpnum = -1;
	drag_cbcnt  = -1;
	drag_npcnum = npcnum;
	drag_cnknum = -1;
}

void Set_dragged_chunk(int chunknum) {
	drag_shpnum = -1;
	drag_cbcnt  = -1;
	drag_npcnum = -1;
	drag_cnknum = chunknum;
}
#endif
