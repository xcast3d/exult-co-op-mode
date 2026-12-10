# Upstreaming notes

Friend Mode is a fork of [Exult](https://github.com/exult/exult) (the
`upstream` remote). Several of its additions have nothing to do with
co-op and could be offered to Exult on their own. This page says what they
are, where the code is, and what to untangle first.

Everything here is GPL, like Exult. Upstream Exult formats with its
`.clang-format` and wants one feature per pull request.

## Standalone branches (decided 2026-11-29)

Quest of the Companions stays one project: most of its systems lean on
co-op and the Target System. What we offer other forks and upstream is a
clean branch for each feature that stands alone, pushed to our repo.

| Branch | What goes in it | Notes |
| --- | --- | --- |
| **Combat** | Simple Avatar orders, smarter enemy AI, flanking and backstabs for enemies and companions | Ours picks whom to attack with Q (the Target System); on the branch, Exult's own cursor picks instead |
| **Smooth walking** | Actors glide between tiles; diagonal steps take longer than straight ones | |
| **Party formation and order** | The original game's formation for each party size; reordering without leaving and rejoining; doors held until the last member is through and single file near them; two columns in swamps and passages; walking into a closed door opens it, even from standing; "Hold here!" (Y) with a natural stop and idling, "Journey Onward!" to follow | Not stacked on smooth walking: QotC's glide touches (followers in step, the hold's walk-on) are left out |
| **Lighting** | The experimental lighting ([lighting](lighting.md)), and the night palette fade (`gameclk.cc`) | Done apart from bug fixes. The fade works without the lighting too |
| **Keyboard movement** | W, A, S, D walk (Shift+key gives the key's old binding) | The branch's README must list the default keys it overrides. Walking into doors went to Party formation (it uses the party's door list), so WASD needs that branch's door code or none. Maybe later: the backpack and paperdoll keys, making it a keyboard navigation branch. Has the ship fixes since 2026-12-08 (`1fc30afd2`): diagonal facing (`Barge_object::travel_to_tile`), a ship's aim laid off from its centre (`Game_window::start_actor`), and a WASD key let go doesn't stop a ship |
| **Smart placement and Sort** | Items go to the first free spot in a container window; Sort lays it out by kind | Made for the controller; on a branch, plain buttons. The kind list names Black Gate shapes |
| **Enemy health bars** | Optional bars over hurt foes | |
| **Corner minimap** | A small ground map with dots | Drop the co-op player dots |
| **Journal notes** (decided 2026-12-06) | QotC's rewritten `data/bg/autonotes.txt`: about 250 quest steps and 85 people as real notes instead of flag names | Made after [localization](localization.md). Mostly a data file. Check whether short notes sharing a page (`gumps/Notebook_gump.cc`, `48c468f33`) belongs with it. Leave out the shared co-op journal (`c571794b0`) |

Not to be split out:
- **Space closes signs and books:** Space is the Target System's use key;
  in Exult, Escape or a right click closes them.
- **The font's asterisk:** only needed for our chat and emotes.
- **Return to Main Menu:** minor, added for testing.
- **Combat pause in single player:** Exult has it already. Ours only adds
  Space as the pause key when nothing is targeted.

Left off for now:
- **Backpack and paperdoll keys:** made for the controller and keyboard
  play; maybe later with Keyboard movement.
- **Feeding menu (F).**

Not standalone (part of the Target System and its hints): Ready for
torches, Give all and Drop all.

Later, once QotC itself is finished: **Targeting and controller** as one
branch. The controller's rings, aiming and conversation choices all run
through the Target System, so neither stands without the other. The other
keyboard pieces left out above (backpack and paperdoll keys, Space closing
signs, Ready, Give all and Drop all, the item menu, the new way to drop)
would go with it. It is the biggest to untangle from co-op.

### Order

Smallest and most self-contained first, so the method is worked out on easy
ones:

1. **Lighting**, with the night palette fade. Finished and documented, and
   another fork has asked about it.
2. **Enemy health bars.** Small; a second easy one.
3. **Smooth walking**, with the diagonal step fix.
4. **Party formation and order**, with walking into doors and Hold /
   Follow. Built on the fork point, not on smooth walking.
5. **Keyboard movement** (WASD).
6. **Smart placement and Sort.**
7. **Corner minimap.** Needs the HUD-scaled layer it draws in.
8. **Combat.** The most to untangle: Q targeting out, Exult's cursor in.
9. Later: **Targeting and controller.**

### How each branch is made and kept

- **Name:** `standalone/<system>` (`standalone/lighting`,
  `standalone/health-bars`, …), so they can't be mistaken for working
  branches.
- **Base:** our fork point from upstream Exult, `58f31e831` (1.13.1,
  2026-10-11), so a branch holds only its feature. Each is on its own
  unless its notes say it is stacked. Before a pull request to Exult,
  rebase it onto upstream's `master` of the day.
- **Plain names:** no `Friend_` prefixes, no co-op calls, Exult's own
  strings and config keys, upstream's `.clang-format`.
- **A notes file at the root,** `STANDALONE.md`: what is in it, how to turn
  it on, keys or defaults it changes, the files it touches, credits, and two
  lines:
  - `Exult base:` the upstream commit it starts from;
  - `QotC source:` the `feature/friend-mode` commit (and release tag) it is
    in step with.
- **Testing:** build it in its own worktree (`git worktree add
  ../exult-standalone-<system> standalone/<system>`, `autoreconf -i`,
  `./configure`, `make`). Stock Exult's settings point their data folder at
  this checkout, so give the worktree its own config with `data_path` set
  to its own `data` (an untracked `standalone-test.cfg`) and run
  `./exult -c standalone-test.cfg --bg`.
- **CI guard first:** stock Exult's GitHub workflows run on every push and
  fail on a fork. Each branch's first commit guards their jobs with
  `github.repository_owner == 'exult'`, as QotC's `ab0668a41` did (the
  workflow lines of that commit, without `friend-mode-windows.yml`).
- **When it's tested:** commit, then remove the worktree folder
  (`git worktree remove --force ../exult-standalone-<system>`). The branch
  stays in git and on GitHub.
- **Commit trailers:** each commit carries `QotC-Source: <commit>` naming
  the QotC commit or commits it brings over.
- **The table below** keeps the same facts on `feature/friend-mode`.

**Keeping them up to date.** Commit subjects already start with the system
("Lighting:", "Combat System:"). To see what a branch is missing:

```bash
git log --oneline <QotC source>..feature/friend-mode -- <its files>
```

Bring over what applies, update `QotC source:` in `STANDALONE.md` and in the
table. Check them at each QotC release (add it to [releasing](releasing.md)
when the first branch exists), and merge upstream `master` into them now
and then.

| Branch | Exult base | QotC source | Made |
| --- | --- | --- | --- |
| `standalone/lighting` | `58f31e831` | `66bbc4b4f` | 2026-11-29 (`85216225c`; CI guard `f5bbc5de7`); updated 2026-12-01 (`baed5d03c`) and 2026-12-08 (`8eb506696`: rooms one by one, eaves, sails, glows, shape lists; `a7a593b1b`: mountain shadows) |
| `standalone/health-bars` | `58f31e831` | `def0ae835` | 2026-11-29 (`a778ecc7f`) |
| `standalone/smooth-walking` | `58f31e831` | `000dfd808` | 2026-11-29 (`2e43a500f`) |
| `standalone/formation` | `a0eb6f218` | `3b2183477` | 2026-12-01 (CI guard `2aa700e01`, feature `13d4c9a93`); rebased onto Exult `master` 2026-12-08 (CI guard `8aac36fed`, feature `552e30f98`; hints moved to the top) |
| `standalone/keyboard-movement` | `58f31e831` | `fd243e62a` | 2026-12-01 (CI guard `8bb618273`, feature `d02bb2745`); ship fixes 2026-12-08 (`1fc30afd2`) |
| `standalone/smart-placement` | | | |
| `standalone/minimap` | `58f31e831` | `89b1166ea` | 2026-12-10 (CI guard `0eb7b3046`, feature `08f1c3e17`); the Avatar's dot only, no Hold / Follow button, no QotC palette fixes |
| `standalone/combat` | | | |
| `standalone/autonotes` | | | After localization |

### Old branches on GitHub

`feature/battle-orders` and `feature/controller` were working branches;
both are fully merged into `feature/friend-mode` and have nothing it lacks.
They were deleted from GitHub and locally on 2026-11-29 so no one takes
them for standalone branches (last commits `8bc56d954` and `dda7ca465`). Older docs that name them are history.

Not decided yet: the interface kept in the day palette at night, and two
fixes to check against stock Exult (monster bodies kept forever after
loading; Serpent Isle cloaks shown as plain items after loading).

## Candidates (October notes)

| Feature | What it does | Where | Co-op ties |
| --- | --- | --- | --- |
| **Target System** (Q, E, Space) | Keyboard targeting: Q cycles people and creatures, E things (containers, bodies, signs, loot, and what is in open windows), Space talks, attacks, opens, uses, reads, takes, readies or drops. Range circle on big screens. Options page. | exult.cc, "The Target System" section (`Friend_mode_cycle_target`, `Friend_mode_cycle_object`, `Friend_mode_space`, `Friend_thing_group_of`, the paint functions); `TargetingOptions_gump` in gumps/InputOptions_gump.*; `Game_window::set_action_target` | `Friend_mode_is_guest()` branches send a guest's attack or use to the host; drop them. Notices use Friend Mode's pinned notice line (`Friend_mode_target_notice`). |
| **Moving items without the mouse** | `Game_window::move_object`: a drag and drop for a given object (take into a pack, ready, put away, drop at the feet, part of a stack), with the drag's weight, theft and egg rules. | drag.cc (`Dragging_info(obj, gump)`, `lift`, `place`), gamewin.h | The drag hooks `Friend_mode_note_drag_*` are already in Exult's drag code here; upstream would not have them. |
| **Act on an object without the mouse** | `Game_window::double_clicked_object`: double-click logic split from the mouse lookup. | gamewin.cc | Guest branches inside are the existing Friend Mode ones. |
| **Doors open by walking into them** | From standing as well as mid-walk (Exult only opened them when a walk under way met one). | gamewin.cc, `Open_door_ahead` in `start_actor_alt` | A guest's door goes through the host (`Friend_mode_request_object_use`). |
| **WASD movement** | W, A, S, D walk (diagonals with two), read by keyboard position each frame; Shift+key does the key's old binding. Game Input option. | exult.cc (`Friend_wasd_movement`, the main loop's WASD block, `Handle_event`), gumps/InputOptions_gump.* | None. |
| **Backpack and paperdoll keys** | 1-8 close an open paperdoll; Shift+1-8 open or close a member's backpack; Shift+I steps through the party's backpacks. | keyactions.cc (`ActionInventory`), exult.cc (`Friend_mode_backpack_key`) | A guest only has its companion's. |
| **Smart placement and sorting** | Items without a spot in a container window go to the first free place (not piled in the top left, as Exult's purchases are); `sort_objects` lays a window out by kind (Shift+C). | gumps/Gump.cc (`Gump::paint`, `Gump::smart_placement`, `Gump::sort_objects`) | None; the sort's kind list names Black Gate shapes. |
| **Space closes signs and books** | Space as a click while a sign, plaque, scroll or book waits. | exult.cc, `Get_click` (`get_click_space_continues`) | None. |
| **Enemy health bars** | Optional small bars over hurt foes (Game Engine option). | gamerend.cc (`paint_health_bars`), combat.cc (`Combat::health_bars`) | Guests get health from the host. |
| **Font 0 asterisk and plus** | Draws the '*' and '+' Black Gate's overhead font lacks. | shapes/font.cc (`Font::add_missing_marks`) | None. |
| **Corner minimap** | A small ground map with dots, in a HUD-scaled layer. | friendmap.cc | Player dots come from the co-op player list. |
| **Return to Main Menu** | Restarts Exult at the title menu from the game menu. | exult.cc (`Friend_mode_restart_at_menu`), gumps/Gamemenu_gump.* | Strips the co-op arguments. |

Probably not: everything about the network, guests, the leash, the shared
journal, merchant conversations for guests (they rely on the host), and
the item groups' shape lists as they stand (Black Gate only; Serpent Isle
needs its own).

## Before offering one

1. **Names.** Keyboard features carry the `Friend_` / `Friend_mode_`
   prefix because they were written here. Upstream would want plain names
   (`Targeting_...`, a `Targeting` class) and config keys without "friend".
2. **Own files.** The Target System lives in exult.cc next to the network
   code. Move it to its own file (say `targeting.cc`) with a small header,
   keeping the guest branches behind one hook.
3. **Notices.** It shows "Targeting Deer" on Friend Mode's pinned notice
   line; upstream would use Exult's own text effects or a small overlay.
4. **Strings.** Our labels are plain English strings; upstream's options
   pages use translated messages (`exultmsg.txt`).
5. **Docs.** Exult's docs/ReadMe.html lists keys and options; add the new
   ones there.
6. **Tests.** Single player only: the
   [test checklist](test-checklist.md) sections for targeting, minus the
   guest lines.

## Keeping in step with upstream

Merge `upstream/master` into `feature/friend-mode` now and then; the
keyboard features touch Exult's input, drag and key-action code, which is
where conflicts will show first.
