# Translating Quest of the Companions

Quest of the Companions plays your own copy of *Ultima VII: The Black
Gate*. A translation of Ultima VII (its conversations, books, item names
and menus) already works here as it does in Exult. This guide is about
the rest: the text Quest of the Companions adds (co-op, the Target
System, class skills, the options pages, emotes and notices).

All of it is in one file, `exultmsg.txt`, one message per line. You put
your translated copy in the game's **patch folder**, and nothing else
needs changing: no rebuild, no code.

## What comes from where

| Text | File | Translate by |
| --- | --- | --- |
| Conversations, books, signs, the story | `STATIC/USECODE` | Your Ultima VII translation, as for Exult |
| Item and creature names | `STATIC/TEXT.FLX` | The same |
| The game's title menu pictures (Start New Game…) | `STATIC/MAINSHP.FLX` | The same |
| Letters of the game's fonts | `STATIC/FONTS.VGA` | The same (see [Fonts](#fonts)) |
| Exult's own menus and messages | `exultmsg.txt`, 0x400-0xFFF | Your `PATCH/exultmsg.txt` (or `exultmsg_<lang>.txt`) |
| **Quest of the Companions' text** | `exultmsg.txt`, **0x1000-0x1FFF** | **Your `PATCH/exultmsg.txt`** |
| The journal's notes (quest steps, people) | `autonotes.txt` | Your `PATCH/autonotes.txt` |

The English originals are [`data/exultmsg.txt`](data/exultmsg.txt) (our
part starts at the line `# Quest of the Companions: its own messages`)
and [`data/bg/autonotes.txt`](data/bg/autonotes.txt).

## The patch folder

Exult reads a game's patch folder after its own files: any message in
`PATCH/exultmsg.txt` replaces the English one with the same number. The
folder is called `patch`, inside the game's folder, next to `static`:

- **Mac:** `~/Library/Application Support/Quest of the Companions/blackgate/patch`
  (or the folder your game is in, next to its `static`).
- **Windows:** `blackgate\patch` in the folder Quest of the Companions is
  installed in, next to `blackgate\static`.
- **Linux:** next to the `static` folder of your Black Gate.
- **In a browser:** put a folder named `PATCH` next to `STATIC` in the
  folder you choose on the page; it is copied with the game files.

If `exult.cfg` sets `<patch>` for the game, that folder is used instead.

Put only what you translate in your `exultmsg.txt`. A message you leave
out stays English, so a new version of Quest of the Companions with new
messages still works with your file: the new ones show in English until
you add them.

## How the file is written

```
# A comment
0x1302:View Character
0x144D:%1 (%2 charges)
```

- One message per line: its number, a colon, the text. Lines starting with
  `#` are comments. Numbers never change from one version to the next.
- A message is one line; there is no way to break it.
- **Placeholders** are filled in by the game:
  - `%s` takes the next value in order;
  - `%1` to `%9` take a given one, so you can change their order: for
    `0x144D:%1 (%2 charges)` (a wand, then a number), `0x144D:%1 (ładunki: %2)`
    or `0x144D:%2 x %1` both work. `%1` and `%2` work in place of `%s`
    too, where the English has `%s` twice;
  - `%%` is a percent sign.

  Keep every placeholder the English has. The comments above each group
  in `data/exultmsg.txt` say what fills them.
- **Names** in placeholders come from the game's own text (your
  translated TEXT.FLX), in their basic form. A placeholder can't change a
  word's ending, so word a message so the name fits as it is
  ("Give: %s" rather than a phrase that needs another case) if that reads
  better.
- **Player names and chat** are what players typed; they are never
  translated.
- **Commands and keys:** chat commands (`/wave`, `/w`) stay English, since
  players type them. Key names in hints ("Space", "Shift+Space") are
  messages 0x1C60-0x1C6F, if your keyboards name them differently;
  single letters (Q, E, Y) aren't messages.
- **Asterisks** around emotes (`*waves*`) are part of the text: keep them
  or not.
- **Empty lines:** an empty message (`0x1202:`) is allowed. In the
  weather comments it ends the list early (see below); elsewhere it
  shows nothing, so avoid it.

## Fonts

Quest of the Companions draws its text in the same fonts as the game, so
the letters you add for your language work for our text too.

- **The Fonts setting** (Game menu → Game Display → Fonts) chooses them:
  - **Disabled** draws with the game's own `FONTS.VGA`. If your
    translation adds letters to FONTS.VGA, players need this setting.
  - **Original** (the default) and **Serif** draw with Exult's own fonts,
    which a patch can replace with `PATCH/fonts_original.vga` (or
    `fonts_serif.vga`).
- **Which text uses which font:**

  | Text | Font |
  | --- | --- |
  | Emotes over heads, weather comments, the chat log, notices near the top | Font 0 (FONTS.VGA with Disabled) |
  | Options pages, skill slots, the Hold button | Font 2, SMALL_BLACK_FONT (FONTS.VGA with Disabled) |
  | Pickers, the Join and Host screens, co-op menus, the hint line | MENU_FONT (MAINSHP.FLX) |
  | The highlighted entry in pickers, the Join screen's fields | Exult's own `fonts_original.vga`, whatever the setting |

- **font_map.txt:** if you'd rather write real letters (ą, ę, ł) in
  `exultmsg.txt` than the characters whose slots you drew them in, a
  `PATCH/font_map.txt` maps each UTF-8 letter to its slot as the file is
  read. Its `original` section is for FONTS.VGA (Disabled), its `builtin`
  section for Exult's fonts. See Exult's `data/fonts/font_map.txt` for the
  format.

## The groups

Each group starts at its own number; the comments in `data/exultmsg.txt`
say more about each.

| Numbers | What | Where it shows |
| --- | --- | --- |
| 0x1000-0x100F | Game Display rows | Game menu → Game Display |
| 0x1010-0x102F | Combat System page | Game menu |
| 0x1100-0x110F | Combat emotes (`*block*`, `*flanked*`) | Over people in a fight |
| 0x1110-0x1115 | What a party holding still says | Over companions; **exactly six** |
| 0x1120-0x113F | Chat emotes, then their log sentence | Over the player's character, in the chat log |
| 0x1140-0x119F | Class skills' words and reactions | Over the user and the foe |
| 0x1200-0x125F | Weather comments: fog, rain, snow, clouding over, clearing by day, by night | Over a companion. **16 numbers each**: one is picked at random, up to the first empty one, so you may add lines or end a list early with an empty one |
| 0x1300-0x137F | Target System actions (Talk, Take, Give…) | The hint line, the item menu, the controller's rings |
| 0x1380-0x13BF | The hint line's pieces | Under "Targeting …" |
| 0x13C0-0x13FF | The controller's Utilities ring | Its entries, then why one is dimmed |
| 0x1400-0x15FF | Notices: the pick, taking, readying, dropping, giving, eating, locks, names | Near the top of the screen |
| 0x1600-0x16FF | Skills: name, then what it does | The skill bar, the Class System |
| 0x1700-0x177F | Classes by companion | The Class System, the skill bar |
| 0x1780-0x17FF | Why a skill can't be used; the Class System page | Notices, the Game menu |
| 0x1800-0x1847 | Black Gate's spells by number | The skill bar; use your spellbook's names |
| 0x1900-0x193F | Chat | The chat line and log |
| 0x1A00-0x1BFF | Co-op: menus, the Join and Host screens, the picker, the player list, what happens in the session | The title menu, the Game menu, notices |
| 0x1C00-0x1C5F | Leading, holding, battle orders, party formation | Notices, the Hold button, the orders menu |
| 0x1C60-0x1C6F | Key names in hints | The hint line |
| 0x1C70-0x1C7F | When another app takes Ctrl+Space (its font has no "+") | A notice near the top |
| 0x1C80-0x1CBF | The Keys page | Game menu → Input → Keys |
| 0x1CC0-0x1CFF | The Controller page and options | Game menu → Controller |
| 0x1D00-0x1D3F | Lighting, Input and Target System options | Game menu |
| 0x1D40-0x1D5F | Lobby problems (`%s` is the lobby's or the system's own words, in English) | When co-op can't connect |

### The Target System

It is the biggest group, and its words show in several places:

- **Actions** (0x1300 on): Talk, Attack, Use, Open, Take, Give, Drop, Eat…
  One word or a few: they appear as "Take (Space)" in the hint line and
  alone in the item menu and the controller's rings.
- **With a key:** 0x1380 is `%s (%s)`: the action, then its key. Change
  the brackets or the order there if your language wants.
- **With a name:** "Targeting %s", "Give to %s", "Put in %s", "Readied %s".
- **Confirmations:** a theft or a drop asks first; the same press again
  goes ahead ("… Again").
- **Wand charges:** "%s (no charges)", "%s (1 charge)", "%1 (%2 charges)"
  (the wand's name, then the number). Polish
  has a third form for 2-4; if it matters, tell us and we'll add one.

## Testing

- Start a game with your patch folder in place. Untranslated text is
  English; text that doesn't fit is cut off at its box's edge.
- **Room:** boxes grow with their text on the options pages, the Hold
  button, notices and hints. Skill slots are small: a long word there
  drops to a smaller font. Keep pickers' entries and button labels short.
- **A stretched test:** `tools/friend-mode/pseudo_locale.py OUT_FOLDER`
  writes an `exultmsg.txt` with every message 40% longer and in brackets
  (`[Giivee too %s~~]`). Anything cut off, or English without brackets,
  shows at once.
- If a message shows as **"Missing String"**, its number isn't in any
  file: check for a typo in the number.

## Sending it in

We don't ship translations in the game itself: players add your patch
folder to theirs. If something can't be translated, needs a plural form,
or doesn't fit, open an issue or tell us where you found the project, and
we'll add a message for it.
