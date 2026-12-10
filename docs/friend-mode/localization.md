# Localization

Status (2026-12-06): **started** on `feature/localization`; step 1 (the English-name matches) built and tested. A Polish fan translator
asked on Reddit whether QotC's own text can be translated. We said we'll
move it into Exult's `exultmsg.txt` system. They're on Linux and will test
once there's a build there (see [Linux support](linux-support.md)).

What they asked for:
1. To know which font each kind of QotC text uses. Their Polish letters
   sit in unused ASCII slots (`{` = ł, `]` = ż, …), and the slots differ
   between fonts.
2. Room for longer text: Polish runs longer than English.
3. `autonotes.txt` from the patch folder. Exult already does this (below),
   so nothing to build. Tell them.

Their patch replaces in STATIC: USECODE (text only, same function numbers
and code), LINKDEP1/2, TEXT.FLX, FONTS.VGA, GUMPS.VGA, MAINSHP.FLX and a
few more.

## How Exult does it

- **exultmsg.txt:** one message per line, `0x50a:Avatar!  Please restrain
  thyself!`. The code asks by number, `get_text_msg(0x600 -
  msg_file_start)` (`shapes/items.h`). Exult's messages run from 0x400 to
  0xB1A today. `Setup_text` in `shapes/items.cc` loads, in order:
  1. English from exult.flx;
  2. the chosen language's copy from exult.flx (French, German or Spanish
     only; `Game_Language` in `exult_constants.h`);
  3. `<PATCH>/exultmsg.txt`;
  4. `<PATCH>/exultmsg_<lang>.txt`.

  A later file overrides an earlier one message by message. Polish isn't a
  language Exult knows, so a Polish translation ships its own
  `<PATCH>/exultmsg.txt`.
- **font_map.txt** (`shapes/font_map.cc`, `data/fonts/font_map.txt`, new
  upstream in 2026): maps UTF-8 letters to font slots as the message files
  are read. It has two sections:
  - `builtin` is for Exult's own fonts (font setting "original" or
    "serif"): letter to frame number.
  - `original` is for the game's FONTS.VGA (font setting "disabled"):
    letter to a replacement string.

  `<PATCH>/font_map.txt` overlays both. So the translator could write real
  Polish (ł) in exultmsg.txt and map it to their slot (`:C582/{` under
  `original`) instead of typing `{`. Their call. Only 2-byte UTF-8 is
  mapped, which covers all the Polish letters. The map is one for all
  fonts, which is why they'd want the same slot in every font.
- **The Language setting** (Game Display; `config/gameplay/language`,
  `Game::get_game_message_language`): English, French, German or Spanish.
  - It picks Exult's message file. It doesn't translate the game: dialogue,
    books and item names come from the game files, so only Origin's
    French, German or Spanish editions are in those languages.
  - Exult detects those editions by their game code and picks the
    language by itself; the setting overrides that.
  - The copies are partial, and missing lines fall back to English.
    German has about 730 lines, including menu labels. Spanish has about
    140, only NPC lines like "Thief!!" and the intro and ending text, so
    switching to Spanish shows almost no change (seen 2026-12-06).
  - Once QotC's text is in exultmsg.txt it follows this setting too: our
    block in `exultmsg_de.txt` would give German players German menus.
- **The title menu:** the game's own entries (View Introduction, Start
  New Game, Journey Onward, View Credits, Return to Menu) are pictures in
  MAINSHP.FLX, which a translation replaces. Exult's game picker (Black
  Gate or Serpent Isle) is exultmsg.txt text. Our co-op entries are
  English in the code (below).
- **autonotes.txt:** `<PATCH>/autonotes.txt` replaces the journal notes
  (`gumps/Notebook_gump.cc`). Ours is the one to translate
  (`data/bg/autonotes.txt`): QotC rewrote about 250 quest steps and 85
  people in 0.8.13.
- **Font setting** (`config/gameplay/fonts`, `Game::setup_fonts`):
  - "original" (the default) and "serif" draw with Exult's own fonts from
    exult.flx (`<PATCH>/fonts_original.vga` overrides them).
  - "disabled" draws with the game's FONTS.VGA.

  A translator who replaced FONTS.VGA must be using "disabled", or
  patching Exult's fonts too.

## Which font QotC's text uses

All QotC text uses the standard game fonts, so the translator's mapping
covers it. MENU_FONT comes from MAINSHP.FLX, which they translate too.

| Text | Font | From |
| --- | --- | --- |
| Emotes over heads (`*block*`, class skills, chat emotes), weather comments, chat lines, notices, Target System hints | font 0 | FONTS.VGA (with "disabled") |
| Options pages (Game Display, Combat System, Lighting…), class skill slots, minimap labels | SMALL_BLACK_FONT (font 2) | FONTS.VGA |
| Pickers (Controller_choose), Join/Host screens, co-op menus | MENU_FONT | MAINSHP.FLX shape 9 (with "disabled") |
| The highlighted choice in pickers, the Join screen's fields | HOT_FONT, CREDITS_FONT | Exult's own fonts_original.vga, whatever the setting, as on Exult's title menu |

So the answer to their question 1: almost everything is font 0 or font 2.
Only the highlighted entries use Exult's own font, as Exult's title menu
already does.

## What's English today

About 1,500 quoted strings were added since the fork. That count is rough:
it includes config keys and log text, so the real number is lower. By
area:

- **Menus and options:** the options pages, the Combat System and
  Lighting rows, the co-op host/join screens, Controller_choose pickers.
- **Emotes:** combat (`*block*`, `*flanked*`, `*back stab*`,
  `*picking up arrows*`), about 35 class skills in `friendclass.cc` (some
  say "his" or "her"), idle (`*yawn*`, `*stretches*`), and the chat
  emotes in exult.cc (`/wave` → `*waves*`).
- **Weather comments:** the party's lines when the weather changes
  (exult.cc, `fog_lines`, `rain_lines`, …).
- **Target System:** "Give to …", "Put in …", "Drop here", "Ready",
  "Targeting …", the item menu, wand charges ("(12 charges)"), the
  confirmations, "The Avatar must do this", "Locked", "Not yours".
- **Class skills:** "Needs a lute", "… is out of range (N tiles)",
  "Can't use … on …", built by gluing pieces together.
- **Chat** commands and their help ("Try /w name text, /wave…").
- **Co-op:**
  - the title menu's entries (`game.cc`): CO-OP MODE (and "CO-OP MODE:
    HOSTING"), HOST GAME, JOIN GAME, "HOST: DESKTOP APP ONLY", TYPE: LOBBY
    CODE / IP ADDRESS, PASSWORD: SET / NONE, JOURNEY ONWARD, BACK, and
    "Connect to Host";
  - the Join and Host screens: Your Name, Code/IP (Code in the browser),
    Password, Co-Op Password;
  - the notices: Open to Code …, Open on port …, Joined …, Removed …,
    Closed to new players, Co-Op Mode is off, Watching, That companion is
    taken, No other companion is free, Could not take control; spectating,
    The host loaded a saved game, The party follows / holds;
  - the guest's "Following the Avatar" bar, the Follow/Hold button, the
    player list, and the "Co-Op Autosave" save name;
  - refusals a guest sees: "The Avatar must do this", "Not yours".

  The title menu's entries are drawn in Exult's own menu fonts
  (CREDITS_FONT and HOT_FONT from fonts_original.vga), not the game's.
  Polish letters there need that font patched as well
  (`<PATCH>/fonts_original.vga`).
- **Names QotC sets itself:** the keyring (`Set_item_name(1100,
  "keyring")` in `game.cc` and "Keyring"/"keyring" in the shops), and
  "stone" for shape 932's rock frames (`Friend_thing_name`).

## Things that match on English words

These break quietly under a translated TEXT.FLX or USECODE. Fix them
first, since that helps any translation, not just ours:

- **Keyring shops** (`Usecode_internal::friend_shops_sell_keyrings`,
  `usecode/ucdisasm.cc`): finds each shop by a price-list name starting
  with "lockpick". In Polish the keyring just isn't sold. Fix: find the
  shop by the list of shape numbers holding 627, the lockpick (the code
  already finds that list, after the names), and take the names list as
  the string list of the same length before it. The name it adds should be
  item name 1100, not a literal.
- **Lighting** (`gamerend.cc`): moongates ("moongate"), magic glows
  ("magic", "crystal", "wand", …, not "dispel"/"unlock") and windows
  ("window", "shutters", not "closed") are found by item name. In a
  translated game, those objects lose their glow, and windows stop
  letting in light. Fix: work the shape lists out once from the English
  names and keep them as shape numbers (Black Gate and Serpent Isle).
- **Chat** takes only ASCII 32–126 (exult.cc, the chat line's
  `SDL_EVENT_TEXT_INPUT`). Fix: let UTF-8 in and run
  `translate_utf8_to_font_hex` on it, so a Polish keyboard's ł becomes the
  translator's slot. The same goes for the player name field.

## How to write the strings

- **One message per sentence, with placeholders.** "Give to %s" is one
  message, so a translator can move the name or rephrase. Never build a
  line from "Give to " plus a name.
- **Polish endings:** a placeholder can't decline a noun. If it reads badly
  in practice, the hints could become "Give: Iolo" style so the name never
  has to change. Not decided. Ask the translator once the messages exist.
- **Plurals:** separate messages at least for one and many ("(1 charge)"
  and "(%d charges)"). Polish has three forms. If that matters, add a
  third message later.
- **His/her:** two messages, or wording without it ("*whistles for the
  dogs*").
- **The asterisks** stay in the message, so a translation can drop or keep
  them.
- **Keys and commands stay English:** `/wave`, `/w`, key names. Their help
  text is translated.

## Room for longer text

- **Options pages** built on `Modal_gump` place each button after its
  label's width (`get_button_pos_for_label`), so long labels push the
  buttons right. Check that the background is wide enough. Game Display
  and Combat System have fixed widths.
- **Fixed boxes to check:** Controller_choose pickers, the notice line,
  the Target System hint, class skill slots (SMALL_BLACK_FONT in a small
  slot), the Join/Host screens, chat line width (80 characters).
- **Test with a stretched pseudo-locale:** a generated `exultmsg.txt` in a
  test patch folder where every QotC message is about 40% longer, with
  accents (`[Šhöw šhîêlðš::::]`). Anything clipped or overlapping shows
  at once, and any English left over is untranslated. A small script in
  `tools/friend-mode/` makes it from our block of exultmsg.txt.

## Numbers

QotC's messages get their own block, **0x1000–0x1FFF**, well clear of
Exult's (0x400–0xB1A today), so upstream can grow without clashing. They
go in a section of their own at the end of `data/exultmsg.txt`, in groups
with a comment each (menus, emotes, weather, Target System, classes,
chat, co-op). The code reads them through named constants in one header
(`qotcmsg.h`: `QOTC_MSG_BLOCK = 0x1000`, …), never bare numbers.

Gaps between groups leave room to add to each.

## Plan

Branch: **`feature/localization`** from `feature/friend-mode`, in its own
worktree (`./configure --with-optimization=normal`).

1. **The English matches** (above): keyring shops by shape, lighting by
   shape lists, chat and name fields taking UTF-8 through the font map.
   Testable with today's English.

   Built 2026-12-06. Tested with a "renamed" setup in
   `.friend-mode-local/`:
   - `loc-renamed.cfg` points at a copy of static (`loc-static/`) whose
     USECODE has "lockpick" changed to "wytrycha" (same length, so
     nothing moves), and a patch folder (`loc-renamed-patch/textmsg.txt`;
     the name has no s) that renames about fifteen items, the keyring
     (1100) among them.
   - Result: the shops listed "wytrycha" and the keyring under its new
     name, wands and the magic shield showed their new names, and windows,
     moongates and magic items still lit as before.
   - `loc-plain.cfg` is the same build with the normal files.
2. **The header and the first group:** `qotcmsg.h` and the Game Display /
   Combat System labels. This works the method out on something small.
   Check the patch folder override with a test `exultmsg.txt`.
3. **The rest, group by group:** emotes, weather, Target System, class
   skills, chat, co-op screens, notices. Each group is a commit,
   played in English before the next.
4. **The pseudo-locale script** and a pass for clipped text, fixing
   fixed-width boxes.

   Done 2026-12-07 (`tools/friend-mode/pseudo_locale.py`). It found
   notices, hints and the controller's note cutting off their last letter,
   the Lighting page's fixed columns, and "Empty" running past its skill
   slot; all fixed. The browser version now copies a PATCH folder next to
   STATIC, so a translation reaches it too.
5. **Docs:** a "Translating" section for translators in the README or on
   the site: the patch files (exultmsg.txt, autonotes.txt,
   font_map.txt), the font table above, the number block, and a guide to
   each group of messages (below).

   Done 2026-12-07: [TRANSLATING.md](../../TRANSLATING.md), linked from the
   README. The site could link to it too (website-notes.md).
6. **Release** (the version after 0.9.0); tell the Polish translator. They
   test on Linux once that build exists.

### What the translator notes cover

Each group of messages gets a short description: where it shows up, what
fills each placeholder, and how much room it has. The Target System is
the biggest group and needs the most explaining, since its words appear
in several places (the hint line, the item menu, the controller's rings
and the notices):

- **Actions on people and things:** Talk, Attack, Use, Open, Read, Take,
  Take all, Steal, Steal all, Ready, Put away, Put some away, Give,
  Give to…, Drop, Drop some, Eat, Feed, Sit, Sleep, Pick Lock, Unlock,
  Pour (Flour), More, View Character, Stop, Follow, Take over.
- **Hint lines with keys:** "Ready (Space)  Take (Shift+Space)", "Open
  (Space)  Pick up (Shift+Space)". The key names stay as they are; only
  the words are translated.
- **Lines with a name in them:** "Targeting %s", "Attacking %s",
  "Give to %s", "Put in %s", "Feed %s", "Readied %s", "Removed %s",
  "Dropped %s", "Put %s in…", "Drop %s where?". The name comes from the
  game's own text (TEXT.FLX), so it's already translated, in its basic
  form.
- **Answers and refusals:** Taken, Locked, Unlocked, Not yours, No
  target, No food, Eat what?, Pick a thing first, The Avatar must do this.
- **Confirmations:** the second press for a theft or a drop ("… Again").
- **The item menu:** the same action words, plus the keyring's Add keys,
  Add to keyring and Remove keys.
- **Wand charges:** "(no charges)", "(1 charge)", "(%d charges)".

The other groups (options pages, emotes, weather comments, class skills,
chat, co-op screens) get the same treatment in less detail.

### The standalone branches

Upstream Exult wants translated messages (`exultmsg.txt`) on its options
pages anyway ([upstreaming](upstreaming.md), "Before offering one",
point 4), so the standalone branches get the same treatment:

| Branch | What text it has | Work |
| --- | --- | --- |
| `standalone/lighting` | The Lighting options page (rows and values), Ctrl+Shift+L notices | Messages; the name matches as shape lists (same fix as QotC) |
| `standalone/formation` | Party order screen, "Hold here!", "Journey Onward!" | Messages |
| `standalone/health-bars` | One option label | Messages |
| `standalone/smooth-walking` | One option label | Messages |
| `standalone/keyboard-movement` | One option label | Messages |
| `standalone/minimap` | Two option labels and Small / Large | Messages |
| `standalone/combat` | Not made yet | Make it after localization, so it starts with messages |
| `standalone/autonotes` (new, decided 2026-12-06) | QotC's journal notes: about 250 quest steps and 85 people as real notes (`data/bg/autonotes.txt`, 0.8.13) | Make it after localization. The file is already translatable through `<PATCH>/autonotes.txt`, so it needs no message numbers |

On a standalone branch the messages use the same text as QotC but **no
numbers from our block**. They take the next free numbers after Exult's
own (0xB1B on), as an upstream pull request would. Pick the numbers when
the branch is rebased onto upstream `master` before a PR, since upstream's
last number moves. Record each branch's numbers in its `STANDALONE.md`.
Bring the change over the usual way (the `QotC-Source:` trailer, update
the table in [upstreaming](upstreaming.md)) after QotC's own localization
is released.

## Not doing

- **Translating it ourselves.** Translators bring their files; we keep
  English.
- **gettext / .po files:** the usual open-source tool, with proper plurals,
  but a new dependency that works differently from the rest of Exult.
  exultmsg.txt fits the engine and upstream.
- **A Polish entry in Exult's language list.** Translations come through
  the patch folder, which needs nothing from us.
