# Standalone: corner minimap

This branch is stock Exult 1.13.1 plus one feature from Quest of the
Companions (QotC, https://github.com/xcast3d/exult-co-op-mode): a small map
of the ground around the Avatar in the top-right corner of the game view.
Nothing else from QotC is in it.

- **Exult base:** `58f31e831` (exult/exult `master`, 2026-10-11)
- **QotC source:** `89b1166ea` on `feature/friend-mode` (release
  `qotc-v0.9.2`, plus docs)

## What it adds

An option, off by default: **Game menu → Game Display → Corner minimap**,
and under it, while the map is on, **Minimap size** (Small or Large; large
is half as big again).

The map shows 12 chunks across, centred on the view, at a pixel for each
4 × 4 tiles. Its colours come from each chunk's ground (the terrain's flat
tiles, averaged as Exult's own minimap writer does), so towns show as
floors without their walls and roofs. Ground under a mountain top is
black, and a notch in a mountain (a way in) is a bright brown, so cave
mouths stand out. The Avatar is a white dot with a black edge.

- **Overworld only:** it hides in dungeons and caves.
- **Conversations:** it hides while faces are on screen, and comes back
  after.
- **Size on screen:** it has its own layer at Exult's HUD scale (Game
  Engine's UI options), so it keeps its size whatever the game area's
  resolution. It sits over the world and under windows and conversations.
- **Cost:** each terrain's colours are worked out once; the map is redrawn
  only when the view or the Avatar moves.

Saved as `config/gameplay/minimap` (`yes` or `no`) and
`config/gameplay/minimap_size` (`small` or `large`).

## What QotC has that this leaves out

- One dot for each player in co-op, in that player's colour.
- The Hold / Follow button under the map (it belongs with party
  formation's Hold here and Journey Onward).
- Hiding during scenes and the co-op picker, which QotC tracks itself.

## Files

| File | Change |
| --- | --- |
| `minimap.cc`, `minimap.h` | New: the map, its layer and the option's flags |
| `exult.cc` | Calls `Minimap::paint()` once a frame, after the screen is drawn |
| `gamewin.cc` | Reads the settings |
| `gumps/GameDisplayOptions_gump.cc`, `.h` | The two options on the Game Display page |
| `Makefile.am`, `Makefile.common`, `msvcstuff/vs2019/Exult.vcxproj(.filters)`, `ios/Exult.xcodeproj/project.pbxproj` | The new files |

## Known gaps

- The labels are plain English, not in `exultmsg.txt`.
- Not built or tried on Windows, iOS or Android; the project files list
  the new source, nothing more.
- QotC's palette fixes for HUD layers (`palette.cc`) are not here. At
  dusk and dawn the map may darken with the fade and snap back, as Exult's
  other HUD layers do.

## Keeping in step with QotC

When QotC changes the minimap, list what this branch lacks:

```bash
git log --oneline 89b1166ea..feature/friend-mode -- friendmap.cc friendmap.h
```

Bring over what applies, then update **QotC source** above and the table in
QotC's `docs/friend-mode/upstreaming.md`.

## Licence and credit

GPL-2.0 or later, like Exult. Written for Quest of the Companions by
xcast3d.
