# The shield shown in the world

A readied shield shows on the paperdoll, but not on the person walking
around. This is research for showing it, and the new art it would need.

**2026-12-05: in all builds.** Party members' readied shields are drawn
unless Game Display's "Show shields:" is off (`config/gameplay/show_shields`,
each player's own). `QOTC_TEST_SHIELD=<shield shape>` (test builds) still
shows a shield on anyone with the off hand free. The notes below about the
test-build switch are history.
A prototype with a stand-in picture is below (2026-11-30); from the co-op feedback of 2026-11-29 (item 8 in
`feedback-2026-11-29.md`). A feature for later, after the fixes.


## Current prototype art contract

There are **six** equippable shields, not four: buckler 543, curved heater
545, wooden 572, spiked 578, kite 609, magic 663. The earlier art budgets
and four-shield stand-in mappings below are historical research. Current
approach: **one interior sprite per shield**, shared across all four
facings, standing, walking, and one-handed combat. Attachment tables
provide motion; every shield paints behind the actor. Preserve each
shield's size/material identity; do not draw exterior heraldry or spikes
on the inside. The magic shield must retain its bright blue-white rim.
The wooden sprite remains the user's approved hand edit.

## Decisions recorded for this proof of concept

- Use **one art shape containing six frames: one interior frame per shield
  type**. Each frame is reused unchanged for north, south, east and west;
  standing, walking and one-handed combat need placement changes only.
  No separate front, back, raised or direction-specific art is required
  for the current prototype. This is based on the pose previews reviewed
  during this session; revisit only if another actor or pose exposes a gap.
- Always draw the shield **behind the character**, then draw the weapon
  in its normal order. Use `rhand` for the shield and `lhand` for the weapon;
  reflected actor art changes apparent handedness, not equipment slots.
- Drive movement from the actor's current frame, without a separate shield
  timer or interpolation. Avatar walking alternates two poses; NPC walking
  can include the resting pose. Combat review includes ready followed by
  three one-handed strike poses. Two-handed weapons exclude shields.
- Keep the approved native wooden hand edit unchanged. New shields are
  draft interiors based on the original game's materials and silhouettes;
  magic retains a bright blue-white rim. The rim is artwork, not a new
  light source. Editable native PNGs and the palette-mapped packed shape
  are the durable assets; generated originals/previews remain scratch work.
- Convert art to Black Gate palette 0 **before packing**, with opaque
  indices 0–223 and index 255 transparent. Normal repacking does not resize
  native art. Hotspots are the canvas centers, with attachment offsets in
  `friendshield.cc` scaled for the wearer.
- Keep this opt-in and party-only behind `FRIEND_TEST_KEYS` and
  `QOTC_TEST_SHIELD`. Hide unsupported poses and invisible/casting actors.
  Dirty rectangles and lighting include shield pixels. No network protocol
  change is required: guests already have equipped-item state.

The current runtime set is shape 1102, frames 0–5 in equipment-shape order
543, 545, 572, 578, 609, 663. Older shape 1101 and the research below are
retained as prototype history; they are not the current art requirement.

Validation: the test build succeeds, all six packed frames match their
indexed PNGs and hotspots, frame mappings share each sprite across poses,
the wooden edit is unchanged, and magic retains blue/white highlight pixels.
Offline standing, walking and combat previews cover all four facings. The
original stand-in was seen in game; the final six-shield art set still needs
in-game review for movement, occlusion, lighting and companion proportions.

## What the game has

### Weapons are already drawn in hand

`Actor::paint_weapon` (`actors.cc`) draws the weapon over the figure, every
frame:
- Each weapon has extra frames: 0 lying on the ground, 1 held, 2 to 4 swung
  (pointing north, east, south). The magic sword (547) has 5.
- `wihh.dat` ("weapon in hand") holds two kinds of positions, read in
  `Shapes_vga_file` (`shapes/shapevga.cc`) into `Shape_info::weapon_offsets`:
  - for each **figure** shape, where its weapon hand is on each of its 32
    frames (255 where none shows, as lying down);
  - for each **weapon**, where its grip is on each of its frames.
- `Actor::figure_weapon_pos` picks the weapon frame from the figure's frame
  and puts the grip on the hand. A mirrored figure frame (bit 32) mirrors
  the weapon too.
- Only the weapon hand (`lhand`, Exult's name for it) is drawn. Nothing
  draws the other hand (`rhand`, where a shield is readied).

### Shields: no art for one being carried

Six shields (`data/bg/shape_info.txt`, `paperdol_info.txt`, and `docs/bgitems.txt`), each 3 frames. The earlier four-shield list missed the buckler and curved heater:

| Shape | Name |
|---|---|
| 543 | buckler |
| 545 | curved heater |
| 572 | wooden shield |
| 578 | spiked shield |
| 609 | kite shield |
| 663 | magic shield |

- Frame 0: face-on, as it lies on the ground or in a pack (about 16x16
  pixels; the kite shield 14x20).
- Frames 1 and 2: the shield **hung flat on a wall**, one for each wall
  direction (about 16x21 and 21x16). The map places shields this way as
  decoration: kite shields 12 times on frame 1 and 10 on frame 2 (around
  385,2557 and 929,1484, for example); the magic shield only lies face-on.
- No entry in `wihh.dat`: no grip.
- The paperdoll draws shields from its own art (`bg_paperdol.vga`, with
  `data/bg/shieldbacks.shp` for the back view): that art is for the
  paperdoll's single front-on figure, not for the walking figures.

So nothing in the game shows a shield being carried, and nothing says
where the shield hand is on a walking figure.

### How a figure's frames are laid out

`Actor::Frames` (`actors.h`): 16 frames facing north, the same 16 again
(16 to 31) facing south; east and west are those mirrored (bit 32 of the
frame number).

| Frame | Pose |
|---|---|
| 0 | standing |
| 1, 2 | stepping (right foot, left foot) |
| 3 | ready to fight |
| 4, 5, 6 | one-handed strike: raise, reach, strike |
| 7, 8, 9 | two-handed strike: raise, reach, strike |
| 10 | sitting |
| 11 | bowing |
| 12 | kneeling |
| 13 | lying down |
| 14 | both hands up |
| 15 | both hands out |

`tools/friend-mode/shape_png.py <shape>...` draws a shape's frames side by
side as a PNG (the shields above; the Avatar is 721).

## What it would take

### 1. Art: a carried shield

For each of the 4 shields, the shield as held on the arm, seen from the
side, for the two facings drawn (north and south; east and west come
from mirroring, as the figures do):
- **held**: by the body, walking or standing (figure frames 0 to 3);
- **raised**: blocking, for the strikes (frames 4 to 9), if it looks
  better than the held frame there. Could be left for later.

That is 2 to 4 frames a shield, 8 to 16 in all, small (about 8 to 12
pixels wide, 14 to 20 high, to match the figures' scale), in the game's
palette. The magic shield's would be the plain shield's with its colours.

The new frames can go on new shape numbers in our own shapes file
(`bg/qotc_shapes.vga`, packed into `exult_bg.flx`), as the keyring's
picture does (see the Keyring section of `feedback-2026-11-24.md`), so the
game's shapes stay as they are. A table maps each shield to its carried
shape.

### 2. Where the shield hand is

A position for the shield hand on each of the 32 frames of each figure
that can carry a shield, plus whether the shield is in front of the body
or behind it there (behind when the figure faces away, so the arm is on
the far side).

Ways to get it, cheapest first:
1. **Work it out from the weapon hand**: mirror `wihh.dat`'s weapon-hand
   position across the figure's middle. A first guess that shows how far
   off it is.
2. **A small table, tuned by eye**, for the figures the party uses (the
   Avatar's two and the companions', about 10 shapes), starting from the
   guess. Other people (guards with shields) could keep the guess, or not
   show one at all.

### 3. Drawing it

Beside `Actor::paint_weapon`: when `rhand` holds a shield and the figure's
frame has a shield-hand position, draw the carried frame there, before the
figure when it's behind the body, after it when in front. Its dirty
rectangle as the weapon's (`weapon_rect`). Not while lying down, sitting
or casting.

Things to check on the way:
- the lighting (`gamerend.cc`) lights the figure as one shape: the shield
  drawn after it must be lit with it;
- invisible people (drawn as `paint_invisible`) and the red hit outline;
- guests: the shield comes from what the party wears, which guests already
  have, so nothing new over the network.

### 4. A simpler stand-in

The shield **slung on the back** when not fighting: one position for each
facing (behind the body facing south, over the back facing north), using
the wall frames, which already show a shield flat at the two angles. Much
less art and tuning, but not what a fight looks like.

## Prototype: the shield's own picture as a stand-in (2026-11-30)

Test builds only (`make -j8 CPPFLAGS=-DFRIEND_TEST_KEYS`). It replaces the
2026-11-29 test square.

```
QOTC_TEST_SHIELD=1 ./exult --bg --nocrc --skip-intro
QOTC_TEST_SHIELD=572 ./exult --bg --nocrc --skip-intro
```

With `1`, party members (the Avatar and the companions) show the shield
they have readied. With a shield's number (572, 578, 609 or 663), everyone
in the party with the shield hand free shows that one too, so you can look
without handing shields round. Not over a two-handed weapon: bows and
crossbows are two-handed in the game's data, so a shield can't be readied
with one, and none is drawn (2026-11-30). (`QOTC_TEST_SHIELD_BOX=1` still works and
acts like `1`.)

### What it does

- **The picture:** the shield's own wall frames, shrunk to 85%, as a
  stand-in. Frame 1 (hung on a north-south wall, so it lies along the way
  the figure walks) while standing and walking; frame 2 (on an east-west
  wall, facing the way the figure faces) for the strikes, as if raised.
  Tried for the round shields and dropped (the user, 2026-11-30): frame 0,
  face-on (too round), and frame 0 squashed to lean like the figure; first
  at 65%, which looked too small.
- **Where:** a table of hand positions for each pose (frames 0 to 9),
  facing north and facing south, tuned by eye on the Avatar. Facing north
  the shield is on the left of the picture, half hidden behind the cloak;
  facing south, over the right side of the body at hand height (moved 4
  pixels down on 2026-11-30: it sat on the shoulder). Other figures use the
  same table scaled to their height (Spark is 18 pixels to the Avatar's 24);
  a per-figure nudge table is there, empty so far.
- **East and west:** the figure's frames are north and south mirrored (bit
  32; the game swaps x and y). The position and the picture are mirrored
  the same way, as `figure_weapon_pos` does for the weapon. The mirrored
  guess from the weapon hand (the 2026-11-29 square) was dropped: the
  weapon hand swings with the walk, so its mirror jumped around.
- **In front or behind:** facing north (and west) it is painted before the
  figure, so the body covers it; facing south (and east) after.
- **Not shown:** sitting, bowing, kneeling, lying down, hands up for a
  spell (poses 10 to 15), casting, invisible; not for anyone outside the
  party.
- **Repaint:** `Actor::add_dirty` repaints the shield's own rectangle, so
  it leaves no trail.
- **Lighting:** `Relight::stamp_object` stamps the shield's pixels with the
  figure's box, so it is lit and shadowed as part of the figure.

Code: `friendshield.cc` (the tables and `Carried_shield_find`), called from
`Actor::paint` and `Actor::add_dirty` (`actors.cc`) and
`Relight::stamp_object` (`gamerend.cc`).

### How it looks

Seen in game (2026-11-30, walking at Trinsic with lighting on): Iolo, the
Avatar and Spark carry it; it moves with them with no trail and is lit
with them. The strikes were only checked offline.

Offline: `tools/friend-mode/shield_composite.py` draws each party figure
with its shield as the game does (it reads the tables from
`friendshield.cc`): rows north, south, west, east; columns poses 0 to 9.

```
python3 -I tools/friend-mode/shield_composite.py --shield 572
```

The stand-in reads as "a shield", but it is a wall picture: flat, a bit
big, and the same from the front and the back.

### The art to draw

One new shape in our own shapes file, 16 frames: 4 for each shield.

| Frames | Shield |
|---|---|
| 0-3 | wooden shield (572) |
| 4-7 | spiked shield (578) |
| 8-11 | kite shield (609) |
| 12-15 | magic shield (663) |

For each shield, in this order:

| Frame | Pose | Seen | Size (about) |
|---|---|---|---|
| +0 | held, facing north | from behind: the back of the shield, along the way it walks, by the left side | 13-14 wide, 17-19 high |
| +1 | held, facing south | from the front: its face, along the way it walks, by the left side | 13-14 wide, 17-19 high |
| +2 | raised, facing north | from behind: the back, turned to face north | 17-19 wide, 13-14 high |
| +3 | raised, facing south | from the front: its face, turned to face south | 17-19 wide, 13-14 high |

(The sizes are the stand-in's: the wall frames at 85%. The kite shield's
are a little longer.)

- Only north and south: east and west are these mirrored by the game.
- Slanted like everything else in the game: a figure's "up" goes up and to
  the left on screen. The wall frames 1 and 2 of each shield show the two
  slants (held is like frame 1, raised like frame 2), at about 85% size.
- **Hot spot:** where the hand grips (the middle of the shield's back).
  The game puts it on the shield hand.
- The game's palette (Black Gate palette 0); transparent is index 255.
  Exult's Aseprite plugin (`tools/aseprite_plugin`) or Exult Studio can
  make the `.shp`.
- The north frames are mostly hidden behind the body, so they can be
  plain; the south ones carry the shield's colours.

Putting it in:
1. Save it as `data/bg/carried_shields.shp`.
2. Add `:1101:carried_shields.shp` to `data/bg/qotc_shapes.in` and
   `bg/carried_shields.shp` to `EXULT_BG_QOTC_SHAPES_VGA_OBJECTS` in
   `data/Makefile.am` (as the keyring, 1100).
3. In `friendshield.cc`, the shield table becomes
   `{572, 1101, 0, 1, 2, 3, 100, 100}`, `{578, 1101, 4, 5, 6, 7, 100, 100}` and so
   on (100, 100: drawn as is, hot spot on the hand).
4. `make`, then look with `shield_composite.py` and in game; nudge the
   place tables if a pose is off.

## Open questions

- Draw it for everyone with a shield, or only the party? (Party only,
  agreed 2026-11-29.)
- Held only in a fight (and slung or hidden otherwise), or always?
- The art: whoever draws it, in what tool (Exult has an Aseprite plugin in
  `tools/aseprite_plugin`, and Exult Studio can import frames).

## Wooden directional art proof of concept (2026-11-30)

This supersedes the wooden shield's wall-frame stand-in and the proposed
four-frame wooden layout above. The other shields still use wall art.
Shape 1101 is now `data/bg/carried_wooden_shield.shp`, eight frames:

| Frames | Pose | Direction order |
|---|---|---|
| 0–3 | held | north, south, west, east |
| 4–7 | raised | north, south, west, east |

North and west show the interior with leather straps. South and east show
wooden planks. East/west use independent upright art, without transposing
the shield image; the actor and attachment coordinates still transpose.
The west attachment is lowered six native pixels (scaled for actor height)
to account for the upright silhouette. Existing before/after-actor layering
is retained. Held art is 11x17 north/south, 9x17 west/east; raised art is
13x17 north/south, 10x17 west/east. All hotspots are image centers for this
first pass; these approximate the grip between the straps.

The source sheet was made with the built-in imagegen tool, using the
original wooden shield as a style reference. Generation brief: eight
isolated low-resolution wooden shields, a 4x2 grid, columns N/S/W/E,
rows held/raised; brown planks and dark rim, interior straps for N/W,
narrower independent side views, no metal boss or heraldry, transparent
background. The source and palette-mapped frames are in the main checkout's
`.friend-mode-local/shield-assets/wooden-poc-v1/`, along with `frames.json`
and previews for all seven party figure shapes.

`tools/friend-mode/wooden_shield_art.py SOURCE.png OUTPUT_DIRECTORY`
requires Pillow. It crops the eight cells, resizes with nearest-neighbor,
**maps RGB to Black Gate palette 0 before shape encoding**, and writes the
indexed PNGs and RLE shape. Only indices 0–223 are eligible for opaque
pixels; 255 is transparent. The shape encoder stores each explicit hotspot.
The scratch source is local; the packed shape is the distributable asset.

Build and try from this feature checkout:

```
make -j8 CPPFLAGS=-DFRIEND_TEST_KEYS
QOTC_TEST_SHIELD=572 ./exult --bg --nocrc --skip-intro
```

The offline composites verify directional selection and rough attachment;
walking, combat, lighting, and occlusion still need an in-game visual review
with this new artwork. This is an art trial: the upright silhouettes,
first-pass center grips, and fixed shield size on Spark need approval before
extending the treatment to other shields.

### Walking motion correction

The original pose table gave both steps the same attachment point, making
the shield appear fixed to the torso. Steps 1 and 2 now use separate
forward/back shield-hand positions. North/west retain their diagonal arc;
south now sways only vertically (six pixels between steps at Avatar scale),
and east inherits a horizontal swing through transposition. Motion follows the actor's walking frame,
scales for smaller actors, and transposes into east/west with the existing
attachment coordinates. Standing, ready, and combat positions are unchanged.
This first pass animates attachment position; shield tilt still uses the
same held sprite. Review the amplitude in game before adding tilt frames.

### Hand assignment and weapon comparison

Keep Exult's existing assignment: the shield comes from `rhand`; the drawn
weapon comes from `lhand` (`Actor::get_effective_weapon_shape`). Do not swap
those slots to match assumptions about the names. Shield attachment tables
are independent off-hand anchors, not the weapon's grip coordinates.

The composite tool now accepts `--weapon 547` to draw the magic sword using
`wihh.dat` and Actor::figure_weapon_pos's frame selection, after the actor
and shield as in Actor::paint. This makes both hands visible together for
checking all four facings and poses. Generated comparison sheets are named
`shield_572_<figure>_weapon_547.png`. The shield remains on the opposite
side in the Avatar walking comparisons; precise contact with the forearm
still needs per-figure art/attachment tuning, especially on Spark.

### Walk keyframe timing

`actors.cc` defines Avatar walking as poses 1, 2, repeating; pose 0 is
resting, not an intermediate walking pose (`Frames_sequence::get_next`
wraps to index 1). South therefore alternates frames 17 and 18, east
49 and 50. NPC walking normally repeats poses 1, 0, 2, 0; smooth walking
uses the Avatar sequence. The shield selects its attachment directly from
the current actor pose, without a separate animation timer or interpolation.
South/east step offsets are phased opposite the weapon arm: south frame 17
puts the shield forward/down, frame 18 back/up; transposition gives east
the matching horizontal swing. Earlier preview GIFs incorrectly used the
NPC standing intermediates for the Avatar; use the keyframe previews.

### South/east visual off-hand correction

The inventory slots remain fixed, but reflected actor art changes apparent
handedness. The earlier Avatar comparison did not establish correct visual
off-hand placement: the south/east anchors were too near the weapon arm.
South attachment x is now -24 instead of -8 at Avatar scale, preserving
its vertical step motion. East inherits the opposite-side anchor through
transposition, with a six-pixel downward correction for its upright art.
North/west remain unchanged. Wooden south now uses interior frames 0/4;
east retains its exterior frames 3/7. These are prototype attachment
positions requiring visual review, not anatomical hand tracking.

Weapon previews now clip each pose to its own cell, preventing long combat
weapons from bleeding into neighboring walking cells. The corrected
`walking-keyframes-offhand-v2.gif` uses full-frame GIF disposal as well.

### Shield occlusion correction

South/east shields now paint **before** the actor, matching the corrected
far-side off-hand attachment. North/west retain their existing behind-actor
layering. All four prototype facings therefore draw shield, actor, then
weapon; the offline composite uses the same order. This supersedes the
earlier north/west-only behind-actor rule.

### Diagonal north/south art and standing review

Held frame 0 is now a 16x16 diagonal interior sprite, top leaning upper-left
approximately 45 degrees. North/south use it for standing and walking;
east/west keep their approved independent art. The source was edited with
built-in imagegen (`interior-diagonal-source.png` in the scratch assets).
Prompt: isolate the original interior wooden shield, rotate its long axis
upper-left to lower-right by 45 degrees, retain brown planks, dark rim and
two straps, chunky pixels, transparent background. The conversion tool's
optional third argument selects this source for frame 0; palette 0 mapping
still precedes shape encoding. Other frames remain unchanged.

For unreflected standing/walking poses only, tuck the anchor three pixels
inward, except north's step extremes use two/four pixels to reduce its
horizontal swing from six to four pixels. East/west anchors are unchanged.
`shield_pose_preview.py COMPOSITE.png OUTPUT_DIRECTORY` creates labeled
standing views and an exact two-frame Avatar walking GIF. Standing uses
pose 0, not a repeated walking keyframe. Current east still shows exterior
art; these previews let us assess whether that should also be interior.

### Custom shared interior art

The user's `00_held_north-v2.png` now supplies held frame 0 for both north
and south. Its source is preserved as
`data/bg/carried_wooden_shield_interior.png`. Convert with the optional
`--native-interior` flag: retain the entire 16x16 canvas and center hotspot,
without cropping or resizing; map colors to palette 0 before packing.
East/west now both select interior held frame 2 and raised frame 6.
North/south share raised frame 4. Unused exterior frames remain available
in shape 1101 for later art experiments. Current previews are in the main
checkout's `.friend-mode-local/shield-assets/wooden-poc-v1/custom-v2/`.

Standing west only: add two screen pixels to the shield attachment x and
subtract one from y after reflection, revealing a sliver beyond the actor. Walking poses are unchanged.

Standing north only: shift the shield one screen pixel left and one down.
Walking and all other facings retain their existing positions.

All four standing wooden-shield facings now use the same custom interior
frame 0, without reflecting it. Existing directional attachment nudges and
behind-actor layering are retained. Walking/combat frame selection is unchanged.

### Single-sprite combat placement review

Preview only: `shield_composite.py --shield 572 --weapon 547
--combat-preview --single-shield-frame 0 --out DIR` renders poses 3–9 in
larger cells, using the custom interior for every direction/pose, behind
the actor. Current combat anchors remain unchanged. Then run
`shield_combat_preview.py COMPOSITE.png DIR` for labels and a ready/raise/
reach/strike animation. Animation timing is illustrative, not combat logic.
The last three columns inspect two-handed actor art only; shields are
still disallowed with actual two-handed weapons. Missing actor frames
remain blank in these raw art sheets. West's shield is mostly occluded
with current anchors and needs visual placement review. Runtime combat
frame selection has not yet been switched to the shared sprite.

### Three-keyframe combat attachment sweep

The wooden prototype now uses custom frame 0 for every visible pose and
facing. Strike poses 4/5/6 (raise/reach/strike) use three y offsets: north
-17/-14/-11 and south -15/-12/-9 at Avatar scale, keeping x fixed. Reflection
turns these into horizontal west/east sweeps. Two-handed poses are excluded from this review because a shield cannot
be equipped with a two-handed weapon; their placement tables stay unchanged.
Offsets scale with actor height. No extra shield art, rotation, animation
timer, or interpolation is introduced; layering remains behind the actor.
Ready pose 3 retains its original anchor. Combat preview animation shows
ready followed by those three keyframes, with illustrative timing.

### South ready and three-swing recovery arc

South combat now uses its own ready/swing-1/swing-2/swing-3 attachment
table (actor poses 3/4/5/6). At Avatar scale y is -16/-13/-10/-16:
ready is highest, the first two swing poses descend, and the last returns
to ready height. X stays -24. North/east/west retain their prior offsets;
in particular east still reads the old south table before reflection.
The preview shows all four actor poses, with illustrative timing.

### Side combat visibility and cadence

West has its own combat source table: ready/swing-1/swing-2/swing-3 use
pre-reflection y -17/-14/-11/-17, producing a horizontal sweep and recovery.
Apply an additional one screen pixel right and two up to all four west
combat poses. East uses -15/-9/-9/-15: both middle poses hold furthest east,
then return to the ready anchor, with two screen pixels up throughout.
Side vertical corrections apply after reflection; existing six-pixel art
attachment drops still apply. North/south, standing, and walking are unchanged.

East combat refinement: the first swing (pose 4, immediately after ready)
uses pre-reflection y -11 instead of -9, placing it two Avatar-scale pixels
west of swing 2. The east sequence is now -15/-11/-9/-15 horizontally
before other attachment corrections.

## Six-shield single-interior art set (2026-11-30)

The complete recognized set now includes the previously omitted buckler
and curved heater. All six map to **shape 1102**, `carried_shields.shp`:

| Frame | Equipment shape | Shield | Native canvas |
|---|---|---|---|
| 0 | 543 | buckler | 12x12 |
| 1 | 545 | curved heater | 16x18 |
| 2 | 572 | wooden | 16x16 (approved user edit) |
| 3 | 578 | spiked | 16x16 |
| 4 | 609 | kite | 16x18 |
| 5 | 663 | magic | 16x18 |

Each is a single interior sprite, reused without reflection in all four
directions and supported standing/walking/one-handed combat poses. The
same placement/motion tables and behind-actor drawing apply. The five new
sprites are first-pass drafts for visual review, not approved final art.
Buckler retains its smaller dark-metal form and bronze rivets; curved
heater has a silver interior, kite a darker elongated backing, and spiked
shows its red-brown backing/bronze rim without front-facing spikes. Magic
keeps the blue-white luminous border on the interior silhouette. These are
bright palette pixels, lit with the actor; this does not add a separate
light source or glow effect to the engine.

Editable native PNGs are `data/bg/carried_shield_art/`. Repack them with
`tools/friend-mode/carried_shield_art.py OUTPUT_DIRECTORY` (Pillow), then
`make -j8 CPPFLAGS=-DFRIEND_TEST_KEYS`. The packer maps to Black Gate
palette 0 before RLE encoding, uses opaque indices 0-223 and transparent
255, and retains native PNG canvas sizes. Center hotspots are recorded in
`frames.json` beside previews. Optional `--generated-sources DIRECTORY`
recreates the initial five drafts by cropping/downsampling generated art;
normal repacking never resizes native PNGs or the wooden hand edit.

Source references, generated originals, exact generation prompts, palette
previews and actor pose sheets are in the main checkout's scratch folder
`.friend-mode-local/shield-assets/all-shields-v1/`. New drafts used the
built-in imagegen tool, one image per shield, referencing both original
U7 shield art and the approved wooden interior for pose/style. No exterior
heraldry is painted on the interior. Shape 1101 and earlier sprite sheets
are retained as prototype history but are no longer selected for rendering.

Use `QOTC_TEST_SHIELD=543` or `545` to test the missing shields (and the
other four equipment IDs as before); `QOTC_TEST_SHIELD=1` uses actual readied
shields. Party-only and two-handed weapon exclusions remain unchanged.

### Testing in game with real shields

In a test build, **Ctrl+F9** (the test kit) places a bag just south-east of
the Avatar with one of each of the six shields. Hand them out and ready them
in each party member's shield hand, then run with `QOTC_TEST_SHIELD=1` so only
readied shields are drawn. A companion holding a bow or crossbow has to put
it away first: the game won't ready a shield with a two-handed weapon.

## Blocking (design, 2026-12-05)

Built 2026-12-05 (`Friend_shield_block` in friendbattle.cc, the hook in
`Actor::apply_damage`), in testing. Values below are starting points.

### What a shield does in the game now

- **Hit or miss** (`Actor::try_to_hit`, actors.cc): the attacker's combat
  plus a 30-sided roll against the defender's combat skill, +3 with
  Protection. Armor and shields play no part.
- **Damage** (`Actor::apply_damage`): 1..Strength/3 plus 1..weapon damage,
  plus the difficulty bias. Armor is the total of everything worn, the
  shield included, adjusted by Friend Mode class bonuses and piercing.
  Damage then drops by a random 1..armor, so armor removes about half its
  total on average. Lightning, ethereal and sonic damage ignore armor.
- **Shield armor** (static `armor.dat`): buckler 543 = 1, wooden 572 = 2,
  curved heater 545 = 3, kite 609 = 3, spiked 578 = 3, magic 663 = 4. A kite
  shield's 3 points save about 1.5 damage a hit on average.
- Other uses: Shield Ally needs one readied; the carried art above.

### The idea

- After a hit lands, before armor: a defender with a shield readied, able to
  act, facing the attacker (front and shield side) rolls to block.
- Chance: a base per shield (buckler lowest, kite and magic highest) plus a
  little from Dexterity or combat, against the attacker's combat. About
  15-35%.
- A block cuts the damage hard (to about 25%, or 0-2): "*block*" over the figure, a metal clang, the
  shield raised in a combat pose (decided against, below), and the emote
  in co-op too.
- Not blockable: spells, lightning, ethereal, sonic. Arrows and bolts:
  probably blockable.
- Balance: 25% to block taking 75% off a 10-damage hit saves about 1.9 a
  hit on average, close to the kite shield's armor now, but as occasional
  big saves.
- Co-op: the host works out damage already, so it rolls the block; guests
  only see the effect. No protocol change for the damage itself.
- Where: a hook in `Actor::apply_damage`, beside the Shield Ally check.

### Decided

- **Block only** (the user, 2026-12-05): a shield's armor no longer counts
  toward the armor total. When the block fails, the hit takes the normal
  armor reduction from everything else worn.
- **A toggle in the Combat System menu** (the user, 2026-12-05): "Shield
  blocking:" beside Battle orders, Enemy tactics, Positional damage and
  Friendly fire in `Friend_combat_options` (friendbattle.cc), saved as
  `config/friend/combat/shield_blocking`. The host sets it, like the
  others. Off: shields are plain armor again, as in the original game,
  for anyone who doesn't want to play with it.
- **"*block*" over the blocker** (the user, 2026-12-05), like the other
  combat emotes ("*stunned*", "*asleep*", "*flanked*"): drawn over the
  figure and passed to guests (`Friend_mode_note_speech`), as
  `Friend_battle_announce_strike` does. Plus the metal clang.
- **Enemies block too** (the user, 2026-12-05): anyone with a shield
  readied.
- As built: buckler 15%, wooden 20%, curved heater and spiked 25%, kite
  30%, magic 35%, plus combat minus the attacker's combat, plus
  (Dexterity - 15) / 2; kept to 5-50%. Front and sides only; normal damage
  only (weapons, arrows, bolts). A block lets a quarter through, after the
  rest of the armor.
- **No raised shield on a block** (the user, 2026-12-05): a timed pose on
  the shield art is more than it needs. Decided against for now; the idea
  stays here in case it comes back.

### Still open

- Tuning the block chances and the quarter let through, from play.
- The stats display still adds the shield to the armor shown.

## The hand rule (2026-12-05)

Exult, like U7, lets either hand take anything. But only the weapon hand
(`lhand`) is a weapon in a fight (`Actor::get_weapon`) and drawn
(`figure_weapon_pos`), and only the off hand (`rhand`) shows a carried
shield or blocks. A sword in the off hand was invisible and useless; a
shield in the weapon hand was invisible, meant fighting bare-handed, and
still added its armor while blocking was on.

The rule (`Friend_hand_only` in friendbattle.cc, checked in
`Actor::fits_in_spot`): weapons only in the weapon hand, shields only in
the off hand. Dropped on the wrong hand, the item goes where readying puts
it (`find_best_spot`): the right hand if free, else another slot that fits
or the pack. Lights (torches, lit or not, though BG's data calls them
weapons) and anything else held go in either hand. Shields: the six by
shape (the spiked one is a weapon too), or armor in a hand that is no
weapon; the main gauche (a weapon with 1 armor) stays a weapon. Usecode
that forces a spot is not affected. Items already in the wrong hand stay
until moved. Not behind a menu toggle.
