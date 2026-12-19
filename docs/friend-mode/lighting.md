# Lighting (experimental)

How the lighting works, why it works that way, and what it costs. It is off
by default: the Lighting page of the game menu, or Ctrl+Shift+L, turns it on.
Ctrl+Alt+Shift+L cycles the debug views (height, light, normal).

The code is the `Relight` namespace in [gamerend.cc](../../gamerend.cc) and
[gamerend.h](../../gamerend.h); the window's light layer is in
[imagewin.cc](../../imagewin/imagewin.cc) (`set_light_overlay`). It was added
in 0.8.6 (merge `dc21eee17`) and changed in 0.8.7, 0.8.9, 0.8.10 and 0.8.12;
see the history at the end.

## The idea

The original pixels stay as they are. While the map paints, every pixel
gets a **height**, a **facing** (top, east face or south face) and a few
flags, worked out from the 3D box of the shape that drew it. From that
height map the lighting traces sun shadows, ambient occlusion, light through
doors and windows, and lamp pools, then puts the result over the frame.

Units are game pixels: a tile is 8 px, and one lift raises a pixel 4 px up
and 4 px left, so a world point (wx, wy, z) shows at (wx - z, wy - z).

## Recording the heights

- `stamp()` gives each painted pixel the highest point of its object's box
  along the line of sight: the top, or the east or south face, whichever is
  nearest. That is also the pixel's facing.
- Parts drawn beyond the box's south or east side (a ship's sail) count as
  hanging from the top of the box, not lying at its foot; otherwise the
  lower half of a sail sat in the shadow of the upper half. Figures are
  drawn bigger than their tile, so they are left out of this rule.
- A rim a lift or so deep (the edge of a roof piece) counts as part of the
  top, or every roof piece gets an outline.
- Each pixel also records the **base** of what stands there, so the flying
  carpet doesn't darken the ground beside it as a wall would, and whether it
  is a **figure** (a person or creature), so figures' shadows start at their
  feet.
- The buffer reaches **128 px past the screen** on every side, and things
  just out of view are stamped there (`scan_world`), so shadows don't pop in
  as you walk.
- Moongates and vehicle frames (barges) cast nothing.

## Roofs and rooms

Exult hides the roof when you go indoors. The lighting keeps using it:

- The hidden roof is stamped into a separate **casters** map, so the
  building still casts its shadow outside, and the floor straight below it is
  marked **covered** (indoors).
- The floor used is the viewer's storey (5 lifts), not the height they stand
  at, so stairs don't flicker; part way up stairs with the floor above
  shown, that floor is used.
- A room by day is dimmer than outside, but a room **open to the outside**
  is lit almost fully. Rooms are worked out one by one (`open_rooms`,
  2026-12-07): the floor under the roof that joins up, open with a window
  or open shutter in it, or floor leading out to open sky. Walls and
  furniture go with the nearest room. Floor is judged under a person by
  what was drawn behind them (`walkable`), so people in doorways don't cut
  a room off. Rooms are followed over the whole buffer, the screen and its
  128 px margin (2026-12-08): over the screen alone, a hallway whose
  doorway was just off screen was shut until a step brought it into view.
- **Eaves:** the roof reaches past the walls, so floor under it within
  10 px of open floor counts as outdoors (`uncover_eaves`) and takes the
  roof's shadow, not a room's light.
- **Doorway light:** a two-pass chamfer distance over the indoor floor from
  every uncovered floor pixel. The floor near an opening takes up to 75% of
  the light outside (all of it from sunlit ground, about half from shade),
  fading over 168 px. It spreads only across floor, so walls stop it.
- **Sunbeams:** indoor floor that can see the sun out through a door or
  window gets a patch of direct sun, slanting with the time of day. The ray
  has to leave below the eaves (about a door's height, 26 px over the
  floor), not through the roof.
- **Windows and shutters** are found by name ("window" or "shutters", but
  not "closed"), and each puts a soft daylight lamp on the room's side of the
  wall.
- A light under a roof that is still shown (you are outside) doesn't light
  the roof.

## The sun

- **Path:** the sun rises in the east (+x), swings round through the
  **north** (-y) at noon and sets in the west. It does not pass overhead.
  With Ultima VII's view looking down from the south, a sun in the north
  makes noon shadows fall toward the viewer, onto the ground you can see,
  instead of shrinking to nothing under each object.
- **Height:** elevation is 0.10 + 0.78 × sin(angle) radians, so at most
  about 50° at noon. Keeping it low keeps shadows long all day.
- **Screen direction:** the walk toward the sun is the sun's ground
  direction minus the slope on both axes, since rising in height moves a
  point up and left on screen.
- **Fading:** shadows and sunlight fade in over the first part of the
  morning and out before dusk (× min(1, 4 × sin)).
- **Colour (full colour):** warm sun, golden when low; cool sky light in
  the shade.
- **Faces:** east and south faces are brighter or darker by how squarely
  the sun hits them, between 0.75 and 1.3.
- **Dead zone:** a step of just over a lift (5 px) casts no shadow, so the
  rows of a sloped roof don't shade each other. Figures skip most of it, so
  their shadows join their feet, but they keep it on their own pixels so
  they don't shade themselves.
- **Mountains** (2026-12-08): a pixel's height comes from its shape's 3D
  box, but a mountain's picture has a ragged edge well inside its box, so
  the outer rock stood high over grass drawn in the light: a lit gap
  before the shadow. Mountain pixels (a fixed shape list: mountains,
  caverns, rock outcroppings) are marked while stamping, and
  `settle_mountains` caps each one's height by how far the drawn mountain
  runs down and right (where a pixel's foot is). Judged over the whole
  drawn mountain, not piece by piece: the tops are tiles meeting edge to
  edge, and each tile dropping drew a grid. Rock drawn over by someone
  standing in front still counts; the facing is kept (marking the lowered
  rim as a south face lit it as a band in the morning). Left as is: a
  faint strip down each piece's east side, where its box says east face.

### Sun warmth and the Sunlight setting

There is no separate layer for the sun's warmth. It is part of the light
value each pixel gets, which can go above 1 (brighter than the original)
as well as below it (shade). In full colour that value goes into the
multiply ×2 layer, where 128 is unchanged, so the same layer both darkens
shadows and warms sunlit ground (see "Getting it onto the screen").

- **Warm sun:** sunlit pixels are multiplied by the sun's colour, which
  changes with its height. A low sun is golden (red 1.12, green 0.92, blue
  0.72) and from mid-morning it is nearly white (1.03, 1.00, 0.95).
- **Cool shade:** pixels in shadow get a cool sky light instead (0.92,
  0.97, 1.10), so shade reads as blue-ish rather than only darker.
- **Sunlight setting:** brightens what the sun reaches, by 0% (Off), 12%
  (Soft, the default) or 25% (Bright). It never brightens shadows or
  indoors, and it fades in after dawn and out before dusk like the shadows.
  Doorway light and sunbeams indoors use the same boost, and a sunbeam
  reads 8% brighter again.
- **Fog:** warmth, cool shade and the boost all ease toward plain white
  light as the fog comes in; overcast goes half way (see Weather).
- **Game palette mode** has no tint: only the brightness is used, and above
  1 it picks one of four brighter shade levels (7.5% each).

### Sun shadows: one sweep per line

A pixel is in shadow when something within 240 px toward the sun stands
above the sun's ray from it. The first version walked that ray from every
pixel, which was slow at dawn and dusk because a low ray seldom clears
anything. Now (`sweep_shadows`, 0.8.7) each line of pixels toward the sun is
swept once, keeping the highest thing in reach with a sliding maximum (a
monotonic deque), so every hour costs the same. At 6:30 am at 512×384 that
took sun shadows from 30.6 ms to 1.1 ms. The old walk is kept as
`march_shadows` to compare against in the bench.

Soft shadows blur the shadow mask with a 5×5 box. Hard shadows skip the blur.

### Ambient occlusion

For each pixel, 8 directions at 3 and 7 px: neighbours higher by more than
the dead zone, and rising from about this pixel's level (not something in
the air), add occlusion. Some stays in fog so things still stand on the
ground.

## Lamps

`scan_world` collects lights each frame:

| Source | How it's found | Radius (px) | Notes |
|---|---|---|---|
| Lamps, fires, sconces | `get_object_light()` (the game's own light data) | 60–140 by light level; 128 indoors | Warm; at the middle of the object's top |
| Carried torches | `get_light_source()` on party members | 85–130; 128 indoors | Head high, power 0.8; capped (below) |
| Light spell | `is_special_light()` | 200 | Pale, even spread, over whoever the view follows |
| Windows, open shutters | By name | 64 | Daylight, indoors by day only |
| Moongates, magic items | By name ("magic", "moongate", "crystal", "wand", …, not "dispel"/"unlock") | 36–72 | Blue round glow on the picture, no shadows |
| Magic the party wears | By name, per worn item | 72–96 by how many | 0.6–1.0 by how many; capped (below) |

**The party's limit** (2026-12-18, `cap_party_light`): one person's torch
and worn glow come to at most 1.0 (a torch is 0.8; the glow gives way).
Members close together share at most 1.2, about a torch and a half; each
counts less with distance, not at all from 12 tiles.

Indoors and in dungeons a lamp fills the room evenly to about 16 tiles
(128 px). By day indoor lamps run at half strength, so daylight through
doors and windows leads. Magic glows faintly even by day.

**Blocking:** each lit pixel walks toward the lamp through the heights, at
most 16 steps. Only what is shown blocks lamps: the hidden roof or a
dungeon's ceiling would shut every light in. Low clutter doesn't block, and
things above the lamp (tree tops) take a gentler share unblocked, so pools
have no hard rim. Pixels too faint to see (under 0.004) skip the walk.

**Soft lamp shadows** (0.8.9): the light each lamp loses where it is blocked
goes into a separate buffer, which is blurred 5×5 like the sun's shadows and
taken off again, never below what was there before the lamps.

Facing counts too: surfaces facing the lamp get more of it.

## Night edges

At night the edges of the view fade toward dark in an oval (Subtle 35%,
Deeper 55%; 70% of that in dungeons), a little like fog of war. Lamps are
added afterwards, so they still glow at the edges.

## Weather

From 0.8.10. Fog scatters sunlight, so in fog the sun's direction is lost:
shadows, sunlight boost, the sun's warm tint and face contrast fade out.
Overcast (and a rain storm) halves them. How hazy it is (0 clear, 0.5
overcast, 1 fog) eases over **4 seconds**, the same time as the weather
palette's own change (20 ticks of 200 ms), so shadows fade as the fog rolls
in. While it eases, the screen repaints every frame (`Relight::fading()` in
`exult.cc`).

Not done: cloud shadows, light on rain and snow, lightning.

## Getting it onto the screen

Two modes (Colour on the Lighting page):

- **Full colour** (default): the light goes to the window as two layers at
  the game's own pixel size, scaled with the game so they line up with every
  scaler:
  - a **multiply ×2** layer (128 = unchanged), for shadows and sun;
  - an **additive glow** layer: lamp light × each pixel's colour in the
    *day* palette. This is what lets a lamp bring colours back out of a
    near-black dungeon, instead of only scaling dark pixels.

  Pixels drawn over the map afterwards (gumps, text, the cursor) are found by
  comparing with a copy of the painted map, and left unlit.
- **Game palette:** the light is turned into one of 20 shade levels and
  each pixel is swapped for its nearest colour in the current palette
  (tables rebuilt when the palette changes). Colours from 0xE0 up (water and
  other cycling colours) are left alone.

Save thumbnails and the load screen are left unlit (`Relight::Pause`), and
menus and scenes clear the layer.

## The original palettes

The lighting sits **on top of** the game's palettes and doesn't replace
them. [gameclk.cc](../../gameclk.cc) `get_final_palette` still picks the
night, candle, one-light, many-lights and spell palettes as Exult always
has, with or without lighting. So:

- At night, carrying a torch still switches to the candle or light palettes,
  and the lighting adds its own pools over that.
- The Light spell still switches to the spell palette, **and** adds a wide,
  pale lamp (200 px, about 25 tiles) over the viewer, blocked by visible
  walls. Great Light is the same lamp; there is no separate radius.
### Night palette fade (0.8.12)

The original swaps straight between the night, candle, one-light and
many-lights palettes as the light level crosses a threshold (under 224,
under 640, above), so walking through a town at night jumped in three hard
cuts. This happens with or without our lighting.

- A change of night palette now fades from what is on screen to the new
  palette over **0.6 s in 30 steps**, in real time from the main loop
  (`Game_clock::start_light_fade` and `light_fade_frame` in `gameclk.cc`),
  so it looks the same at any frame rate. It uses Exult's palette blending
  (`create_intermediate`), as dawn and dusk do.
- It starts from whatever shows: another fade under way, an hour or weather
  transition, or the palette as set, so quick changes run into each other.
- The light level changes all the time as you walk; a fade starts only when
  the palette would change.
- Guests get it too.
- With our lighting on, the shade tables come from the palette on screen
  part way through the fade (`Game_clock::shown_palette()`), or the fade
  wouldn't show under the lighting. Weather transitions show for the same
  reason.
- The in-between palettes are marked as the game's own and carry the
  brightness, so interface layers kept in the day palette (status bar,
  skills bar, minimap) don't follow the fade and snap back.

## Speed

Everything here is per frame, on the CPU:

- **The whole view is relit on every repaint.** Shadows reach across the
  screen, so `paint_dirty` grows any repaint to the full game view while
  lighting is on.
- **Reuse:** if nothing the light depends on changed (view position,
  minute, fog, settings, dungeon, roof, every height, facing and lamp), the
  last light is reused. Menus, the cursor and animations don't retrace.
- **All cores:** `Row_pool` splits every row loop across the CPU, with up to
  7 worker threads plus the calling one, each taking bands of rows. Rows are
  independent, so the result is the same as one core.
- **Lamps:** at most 16 steps per blocking walk, and none for pixels too
  faint to see.
- **GPU upload:** only the rows of the light layers that changed are sent.

### Timing it

Run with `QOTC_RELIGHT_BENCH=1` in the environment. Every 120 frames it
prints the average and worst lighting time, and how many frames were reused.
After 60 lit frames it also times the current view once at 6:30, 7:30,
12:00, 17:30 and 21:00, three ways (old walk on one core, sweep on one core,
sweep on all cores), and how many pixels' sun shadow differ between the old
and new.

### Measured (2026-11-20, the 0.8.7 speed work)

A tester at 2560×1440 found the game unplayable from about 6 to 8 am, and
the menu cursor dragged at any hour. Dawn and dusk were the worst. The old
sun walk climbed so slowly that nearly every pixel walked the full distance,
and lamps were still on as well, since the game counts early morning as
partly night.

The bench run after the fix, in a town at 512×384 game pixels on an
18-core Mac, the best of 3 runs each:

| Time of day | Old walk, 1 core | Sweep, 1 core | Sweep, all cores | Faster by | Shadow pixels that differ |
|---|---|---|---|---|---|
| 6:30 am | 30.6 ms | 6.1 ms | **1.1 ms** | ~28× | 0.10% |
| 7:30 am | 16.2 ms | 6.0 ms | **1.1 ms** | ~15× | 0.34% |
| Noon | 8.7 ms | 6.0 ms | **1.1 ms** | ~8× | 2.11% |
| 5:30 pm | 27.0 ms | 6.1 ms | **1.1 ms** | ~25× | 0.31% |
| 9 pm | 2.2 ms | 2.1 ms | **0.4 ms** | ~5× | 0.00% |

- The two gains separate cleanly. The sweep made dawn and dusk cost the same
  as noon (6 ms on one core), and spreading across the cores took that from
  6 ms to 1.1 ms, about 5.5×.
- The noon difference: the old walk tested only every second or fourth pixel
  toward the sun, and the sweep tests all of them, so thin posts and trunks
  cast slightly fuller shadows.
- The "old walk" column is the old sun walk inside the new code. The lamps
  already had the 16-step limit and the faint-pixel skip, so the real old
  cost was a little higher.
- While playing afterwards, whole lit frames averaged 0.5 to 2.6 ms
  (3 am, 6 am, 7:40 am, 9 am, noon, 9 pm, midnight), with between about a
  third and all of each 120 frames reusing the light.
- 2560×1440 is about 19 times the pixels. Scaled up, dawn was roughly
  580 ms a frame before and should be around 20 ms now on that Mac; fewer
  cores means slower. We never got real numbers from the tester's PC.

We haven't timed a busy town at night (Trinsic, Britain) with many lights.

## Settings

Saved under `config/video/lighting/`:

| Key | Values | Default |
|---|---|---|
| `enabled` | yes, no | no |
| `shadows` | soft, hard | soft |
| `strength` | low, medium, high | medium |
| `colour` | full, palette | full |
| `sunlight` | off, soft, bright | soft |
| `night_edges` | off, subtle, deeper | subtle |

## Co-op

Each player lights their own screen. Night lighting and the Light spell
lamp follow the actor the view follows (`get_camera_actor()`), so a guest
sees light around their own companion. Nothing about lighting is sent over
the network beyond the world state it reads (lamps turned on, shutters,
weather from the host's clock).

## Problems we hit: roofs and stairs

Roof tiles and stairs gave the most trouble, because Ultima VII's roofs and
stairs are stacks of shapes, not surfaces.

**Roof tiles**
- *Outlines on every roof piece.* Each piece's box has a shallow rim, which
  read as a ledge and drew a dark line round every tile. A rim a lift or so
  deep (5 px or less below the top) now counts as part of the top
  (`stamp`, 0.8.6).
- *Sloped roofs striped with shadow.* The rows of a sloped roof step up a
  lift at a time, and each step shaded the next. Sun shadows and ambient
  occlusion ignore steps under the 5 px dead zone.
- *Going indoors lost the building's shadow.* Exult hides the roof, so the
  heights had a hole where it was. The hidden roof is stamped into
  `casters` (it still casts) and marks the floor below as covered (shade
  and indoor light), without showing up in what lamps are blocked by.
  Otherwise the hidden roof, or a dungeon ceiling, would shut every lamp in.
- *Lamps lighting the roof from inside.* Seen from outside, a lamp under a
  roof that is shown lit the roof tiles above it. A lamp is now dropped when
  something shown stands more than 12 px above it at its spot (0.8.6,
  `3c633ddde`).

**Stairs** (playtest 2026-11-24, item 10; fixed in 0.8.12)
- *Flicker on every tread.* The covered floor and the room's light were
  worked out from the height the viewer stood at, and each tread is a lift
  higher, so all of it was redone, step by step. It now goes from the
  storey's floor (lift rounded down to a multiple of 5).
- *A shadow across the floor above.* Part way up, with the upper floor
  already shown, the cover was cast a storey too low until you reached the
  top. When the viewer is between floors and the floor above is shown,
  that floor is the one used.
- *Still open:* a carried torch is a lamp at the carrier's lift plus its
  height, so on stairs it still moves up a lift at each step, and each tread
  takes light as a little floor of its own. The plan in the feedback notes
  was to have the torch follow the storey's floor (or ease between steps)
  and to light stair shapes as a slope between floors. Neither is done.

## Known gaps and ideas

- Windows, magic items and moongates are found by item name, so they work
  for any game with English names. A shared data file (light sources,
  see-through shapes, roofs) would be cleaner.
- Not checked for this doc: Serpent Isle.
- Helm of Light: not reached in playtests yet. Check how it lights (it is
  probably a carried light source, like a torch).
- Time a busy town at night with the bench.
- Small repaints always grow to the full view, and the light is retraced
  whenever the party moves. Keeping work between frames while walking would
  be the next speed step.
- Weather: cloud shadows, lit rain and snow, lightning.

## History

- **0.8.6** (`eeb37caa9`, `3c633ddde`): first version: heights, sun shadows,
  AO, roofs, doorways, windows, lamps, magic glows, night edges, full colour
  and palette modes; then sunbeams, open rooms, moongates.
- **0.8.7** (`b8040386a`): one sweep per line for sun shadows, reuse,
  changed rows only, all cores, faint-lamp skip, bench switch.
- **0.8.9** (`50db14f5f`, `8d401f79b`): shadows from the feet, sails
  unshaded, soft lamp shadows; no halo round the flying carpet.
- **0.8.10** (`5000798f1`): fog and overcast aware.
- **0.8.12** (`d637e05df`): night palettes fade over 0.6 s; stairs lit by the
  storey shown.
