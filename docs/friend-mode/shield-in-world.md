# The shield shown in the world

A readied shield shows on the paperdoll, but not on the person walking
around. This is research for showing it, and the new art it would need.
Not started; from the co-op feedback of 2026-11-29 (item 8 in
`feedback-2026-11-29.md`). A feature for later, after the fixes.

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

Four shields (`shape_info.txt`, `text.flx`), each 3 frames:

| Shape | Name |
|---|---|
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

## Prototype: a square where the shield goes (2026-11-29)

Test builds only: `QOTC_TEST_SHIELD_BOX=1` draws a 6x8 square, black-edged,
where a carried shield would go, on party members (the Avatar and the
companions; agreed) with a shield readied (armour in the off hand, `rhand`). In `actors.cc` (`Shield_box_pos`,
`Shield_box_paint`, called from `Actor::paint_weapon`; `Actor::add_dirty`
repaints a tile around the figure so it leaves no trail).
- **Where:** option 1 above: the weapon hand from `wihh.dat` (swapped for
  a mirrored frame, as the weapon is), mirrored across the middle of the
  figure's picture.
- **Colour:** red where the shield would be behind the body (frames 0-15:
  facing north, or west when mirrored), green where in front.
- Drawn after the figure always, so a red square shows where a hidden
  shield would be rather than hiding it.
- Not drawn lying down (no hand on that frame) or invisible.

Ran unattended (walked, no crash); not looked at yet (a macOS capture is
black while the Mac is locked, and Exult's own screenshot leaves out the
world). To look: `QOTC_TEST_SHIELD_BOX=1 ./exult --bg --nocrc --skip-intro`, with a shield readied on
someone, walking each way and fighting. When the art comes, the square
becomes the carried frame at the same spot, and a tuned table replaces the
mirrored guess where it's off.

## Open questions

- Draw it for everyone with a shield, or only the party?
- Held only in a fight (and slung or hidden otherwise), or always?
- The art: whoever draws it, in what tool (Exult has an Aseprite plugin in
  `tools/aseprite_plugin`, and Exult Studio can import frames).
