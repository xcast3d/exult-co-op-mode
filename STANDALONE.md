# Standalone: experimental lighting

This branch is stock Exult 1.13.1 plus one feature from Quest of the
Companions (QotC, https://github.com/xcast3d/exult-co-op-mode): an
experimental lighting layer, and a soft fade between the night palettes.
Nothing else from QotC is in it.

- **Exult base:** `58f31e831` (exult/exult `master`, 2026-10-11)
- **QotC source:** `66bbc4b4f` on `feature/friend-mode` (2026-12-08, after
  release `qotc-v0.9.1`); first made from `42316488e`

How it works, why, and what it costs: `docs/friend-mode/lighting.md` on
the QotC branch.

## What it adds

**Lighting (off by default).** A light layer over the original pixels.
While the map paints, every pixel gets a height and facing from its shape's
3D box; from that come:

- sun shadows along a sun path through the north (noon shadows fall toward
  you), soft or hard, three strengths, fading in fog and under overcast;
- ambient occlusion, a warm sun and cool shade, and an optional sunlight
  boost;
- rooms: the hidden roof still shades the floor and casts the building's
  shadow; daylight through doorways, windows and open shutters; sunbeams;
  each room is open or shut by itself (a window, an open shutter, or floor
  leading out under open sky), worked out a little past the screen's edge
  so a hallway doesn't change as you scroll; people in doorways don't shut
  a room off, and the ground under the eaves counts as outdoors;
- a ship's sail hangs flat at its top, so it isn't striped by its own
  shadow;
- a mountain's shadow starts at the rock: the rock at its ragged drawn
  edge comes down to the ground there instead of standing at its box's
  height over sunlit grass;
- pools of light from lamps, fires, carried torches and the Light spell,
  blocked by walls, with soft shadows; blue glows on moongates and magic
  items, and around party members wearing or holding magic (swamp boots,
  rings, wands), brighter with each;
- a gentle darkening of the view's edges at night.
- lightning flashes are shown unlit, and the shade tables of the last few
  palettes are kept, so a storm doesn't hitch on each flash.

It sits on top of Exult's palettes: night, candle, light, many lights and
the spell palette still apply as before.

**Night palette fade (always on).** When the night palette changes (night,
candle, one light, many lights), it fades over 0.6 s instead of cutting.
This works with the lighting off too.

## Turning it on

- Game menu → **Lighting**: Lighting On/Off, Shadows, Strength, Sunlight,
  Night edges, Colour (full colour or the game's 256 colours). Each takes
  effect at once.
- **Ctrl+Shift+L** turns lighting on or off.
- **Ctrl+Alt+Shift+L** cycles debug views (height, light, normal).
- `QOTC_RELIGHT_BENCH=1` in the environment prints timings to the console.

Settings are saved under `config/video/lighting/` (`enabled`, `shadows`,
`strength`, `colour`, `sunlight`, `night_edges`).

## Files

| File | Change |
| --- | --- |
| `gamerend.cc`, `gamerend.h` | The lighting (`Relight` namespace) and its hooks in the map paint |
| `imagewin/imagewin.cc`, `imagewin.h` | The light and glow layers drawn over the game area |
| `effects.h` | `Lightning_effect::is_flashing`: lightning flashes are left unlit |
| `gameclk.cc`, `gameclk.h` | The night palette fade; `is_foggy`, `is_overcast`, `shown_palette` |
| `palette.cc`, `palette.h` | `day_palette`; in-between palettes keep the brightness and can skip the repaint |
| `gamewin.cc` | Menus and scenes stay unlit; save thumbnails unlit and clipped to the game view |
| `exult.cc` | Ctrl+Shift+L, the fade's step each frame, repaints while fog fades the shadows |
| `gumps/Gamemenu_gump.cc`, `.h` | The Lighting page |

## Known gaps

- The Lighting page's labels are plain English, not in `exultmsg.txt`.
- The bench variable keeps its `QOTC_` name.
- Windows, shutters, moongates and magic items come from fixed shape
  lists in Black Gate and Serpent Isle; other games (mods) still go by
  English item name.
- Tested in Black Gate only.

## Keeping in step with QotC

When QotC changes the lighting or the fade, list what this branch lacks:

```bash
git log --oneline 66bbc4b4f..feature/friend-mode -- gamerend.cc gamerend.h imagewin/imagewin.cc imagewin/imagewin.h gameclk.cc gameclk.h palette.cc palette.h
```

Bring over what applies, then update **QotC source** above and the table in
QotC's `docs/friend-mode/upstreaming.md`.

## Licence and credit

GPL-2.0 or later, like Exult. Written for Quest of the Companions by
xcast3d.
