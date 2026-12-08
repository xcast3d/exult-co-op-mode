# Standalone: keyboard movement (WASD)

This branch is stock Exult 1.13.1 plus one feature from Quest of the
Companions (QotC, https://github.com/xcast3d/exult-co-op-mode): walking with
W, A, S and D, and a key to switch the keys between running and walking.
Nothing else from QotC is in it.

- **Exult base:** `58f31e831` (exult/exult `master`, 2026-10-11)
- **QotC source:** `044ab6c8e` on `feature/friend-mode` (after release
  `qotc-v0.8.12`); the ship fixes from `3b27d023e` and `fd243e62a`
  (2026-12-07 and 2026-12-08)

## What it adds

**WASD movement** (on by default; Game menu → Game Input → WASD
movement).

- W, A, S and D walk; two together walk diagonally. The keys are read
  every frame, as the arrow keys are, so a new direction takes effect at
  once, and a key let go while a menu or another window had the keyboard
  never sticks.
- Holding a WASD key, right-click walking doesn't fight it.
- Not while typing in the journal, while dragging, or with Ctrl, Alt or
  Cmd held.

**R: run or walk.** R switches the keys (WASD and the arrows) between
running, Exult's own speed and the default, and walking, the next speed
down. It shows "Running" or "Walking" and is remembered. In combat or with
hostiles near, the keys go at Exult's combat speed as before.

**Steering a ship with keys.** Keys steer in steps that stock Exult's
mouse rarely makes, which showed three ship bugs; they are fixed here for
the arrow keys and the mouse too:

- a diagonal course (north, then northwest) flipped the ship between two
  directions each step: it keeps the way it faces while the course is
  mostly along it;
- a 90 degree turn showed the old heading for a frame: the aim is now laid
  off from the ship's centre, not turned into a tile through the camera
  (which glides after the ship's centre when it turns);
- letting go of a WASD key no longer stops a ship: a tap sails a short way,
  as with the arrow keys (stopping it mid-turn made the ship jump).

## Keys it changes

With WASD movement on, these keys alone walk or toggle instead of doing
what they did in stock Exult. With Shift they do what the key alone did:

| Key | Stock Exult | With this branch | The stock action |
| --- | --- | --- | --- |
| W | Use the watch | Walk north | Shift+W |
| A | (none) | Walk west | |
| S | Save / Restore | Walk south | Shift+S (and Ctrl+S quicksaves) |
| D | (none) | Walk east | |
| R | Status bars (face stats) | Run / walk | Shift+R |

Ctrl, Alt and Cmd combinations (Ctrl+S, Ctrl+R, Alt+W...) are unchanged.
With WASD movement off, every key is as in stock Exult, and R too.

Saved as `config/gameplay/wasd_movement` and `config/gameplay/running`
(`yes` or `no`).

## Files

| File | Change |
| --- | --- |
| `exult.cc` | The settings; each frame, walk toward the held keys; the keys taken from the key bindings, and Shift passing them on |
| `exult.h` | `Keyboard_wasd_movement`, `Keyboard_running` |
| `keyactions.cc` | `get_walking_speed`: the keys run or walk |
| `gumps/InputOptions_gump.cc`, `.h` | The option |
| `objs/barge.cc` | `travel_to_tile`: a ship keeps its facing on a diagonal |
| `gamewin.cc` | `start_actor`: a ship's aim laid off from its centre |

## Known gaps

- The option's label is plain English, not in `exultmsg.txt`.
- Keys by position (scancodes), so on AZERTY it is Z, Q, S, D.
- Walking into a closed door from standing opens it only with
  `standalone/formation`, which has the party's door handling.
- Tested in Black Gate; Serpent Isle uses the same keys.

## Keeping in step with QotC

QotC's WASD code is in its `exult.cc` (`Friend_wasd_movement`,
`friend_wasd_dx`, the main loop's WASD block, `Friend_mode_toggle_running`)
and `keyactions.cc` (`get_walking_speed`). When it changes:

```bash
git log --oneline 044ab6c8e..feature/friend-mode -G'wasd|Friend_running' -- exult.cc keyactions.cc gumps/InputOptions_gump.cc
```

Bring over what applies, then update **QotC source** above and the table in
QotC's `docs/friend-mode/upstreaming.md`.

## Licence and credit

GPL-2.0 or later, like Exult. Written for Quest of the Companions by
xcast3d.
