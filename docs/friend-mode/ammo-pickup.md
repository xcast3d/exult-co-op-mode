# Ammo pickup

Party members who shoot arrows or bolts pick up their own spent shots
lying nearby, shown over them as an action: `*picking up arrows*`,
`*picking up bolts*` (2026-11-30: an action, not speech, after the
first try). (2026-11-30: from a co-op playtest note, "Could companions who use arrows
and bolts auto pick up".)

Code: `friendammo.cc` / `friendammo.h`, a hook in `effects.cc`
(`Projectile_effect::handle_event`, where a missile drops) and one call
each frame from the main loop in `exult.cc` (`Friend_ammo_frame`, next to
the weather remarks).

## How spent shots get on the map

Exult drops a missile where it lands when it misses, or always for ammo
whose data says "always drop" (`Ammo_info::get_drop_type`). The dropped
object is the missile's sprite shape (arrows: 722, bolts: 723; magic
arrows: their own shape), frame 0, one of it, marked `okay_to_take`, and
`is_temporary` only if the shooter was. A hit with ordinary arrows does
not drop one (Exult matches the original here).

Which kinds drop is in the game's own data (`static/ammo.dat`, the drop
type; checked in Black Gate 2026-11-30). Arrows (722), magic arrows (556),
Tseramed arrows (568) and magic bolts (417) drop on a miss. Ordinary bolts
(723), burst, love and lucky arrows never drop, as in the original. That
left crossbows with nothing to pick up, so a missed plain bolt now lands
half the time (`Friend_ammo_bolt_land_percent`, 50; 2026-11-30, the
user's call: "have a chance to drop"). Only on the host and in single
player (`Friend_ammo_missed_bolt_lands`, asked from the drop in
`effects.cc`); guests get the host's bolts through the item sync. Serpent
Isle's data is the same for plain bolts (its magic bolts never drop).

## What is picked up

- Only shots the party fired. `effects.cc` tells `Friend_ammo_note_spent`
  about each drop; shots from party members (the Avatar too) are kept on a
  list (weak pointers, at most 200, oldest out first). Arrows a player
  drops on purpose, and enemies' arrows, are left alone. The list is not
  saved: shots lying there when a game is loaded are not picked up.
- Only loose ones: still on the map, not in a container or pack, and
  `okay_to_take` (every party shot is). So it is never theft.
- By what each member uses. Its readied weapon (`Actor::get_weapon`) has
  an ammo family in its data (`Weapon_info::get_ammo_consumed`): a bow's is
  arrows, a crossbow's (and the triple crossbow's) is bolts. A shot is
  picked up if its shape is in that family (`In_ammo_family`, the same
  test combat uses, so magic, burst and other arrows count for a bow).
  No shapes or names are written in the code.
- By whoever is near. Two archers with bows: whichever comes within range
  first takes it. Nobody is sent to fetch anything.

## When

- Every half second (`check_ms`), only while there are shots on the list.
- Not in combat mode, not while hostiles are near
  (`Game_window::is_hostile_nearby`), not in a conversation or script,
  not while the game's timers are paused.
- The member must be able to act (awake, not paralysed or knocked out).
- Within `Friend_ammo_pickup_tiles` (3) tiles, on the same floor (4 lifts
  up or down at most), and within reach (`is_grabable`, as for taking by
  hand: not through a wall).

## Where it goes

Onto the quiver's stack if the quiver holds the same shape; into an empty
quiver; otherwise into the member's pack (`Actor::add`, which merges
stacks). Not if it would be too heavy to carry (the drag's weight rule).
If it doesn't fit, it stays where it lay.

The bark (`*picking up arrows*`) comes over the member, at most once each 8 seconds per member
(`bark_gap_ms`), worded from the family shape's plural name in the
game's data ("arrows", "bolts").

## Co-op

All on the host (and in single player). Guests see the shot vanish and the
inventory change through the normal item and inventory sync, and see the
bark (`say` is shared). A guest's companion picks up only while it follows
the Avatar (`Friend_mode_guest_plays` is false), not while its guest plays
it. The Avatar and a companion the host leads pick up as they pass.

## Constants

| Name | Value | Where |
| --- | --- | --- |
| `Friend_ammo_pickup_tiles` | 3 tiles | `friendammo.h` |
| `Friend_ammo_bolt_land_percent` | 50 % of missed plain bolts | `friendammo.h` |
| `check_ms` | 500 ms | `friendammo.cc` |
| `bark_gap_ms` | 8000 ms per member | `friendammo.cc` |
| `lift_reach` | 4 lifts | `friendammo.cc` |
| `max_spent` | 200 shots | `friendammo.cc` |

## Testing

In a test build (`make CPPFLAGS=-DFRIEND_TEST_KEYS`), Ctrl+F9 places a bag
south-west of the Avatar with two bows, a crossbow, a triple crossbow,
arrows, magic arrows and bolts. Ready a bow and arrows on one companion,
a crossbow and bolts on another, fight something (or shoot at a wall in
combat mode), leave combat mode and walk past the spent shots.

Unattended: `QOTC_TEST_AMMO=1` (test builds; with `QOTC_TEST_AUTOSTART=1
./exult --bg --nocrc --skip-intro --friend-host`) gives the first
companion a bow and 10 arrows and the second a crossbow and 10 bolts
(their readied weapons are taken away, so don't save), drops three shots
beside each and one 12 tiles off, and logs each pickup and the quivers
after. Expected: each quiver 13, the two far shots still lying. Checked
2026-11-30 on the Mac (Iolo, Spark).
