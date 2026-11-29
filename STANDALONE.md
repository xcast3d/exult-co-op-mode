# Standalone: enemy health bars

This branch is stock Exult 1.13.1 plus one feature from Quest of the
Companions (QotC, https://github.com/xcast3d/exult-co-op-mode): small
health bars over hurt foes, in the style of Ultima Online. Nothing else
from QotC is in it.

- **Exult base:** `58f31e831` (exult/exult `master`, 2026-10-11)
- **QotC source:** `def0ae835` on `feature/friend-mode` (release
  `qotc-v0.8.12`, plus docs)

## What it adds

An option, off by default: **Game menu → Game Display → Enemy health
bars**. When it is on, a bar 16 pixels wide shows above each creature or
person outside the party who is below full health: green for what is
left, red for what is lost, with a black edge. Unhurt townsfolk show
nothing, and the party never shows a bar.

It is drawn in the 5 pixels Exult already repaints around a moving actor,
so it needs no extra repainting.

Saved as `config/gameplay/combat/health_bars` (`yes` or `no`).

## Files

| File | Change |
| --- | --- |
| `gamerend.cc` | `Game_window::paint_health_bars`, called after the sprites |
| `gamewin.cc`, `gamewin.h` | Reads the setting; the declaration |
| `combat.cc`, `combat_opts.h` | `Combat::health_bars` |
| `gumps/GameDisplayOptions_gump.cc`, `.h` | The option on the Game Display page |

## Known gaps

- The label is plain English, not in `exultmsg.txt`.
- Health is the actor's Health against its Strength, as the game counts
  it.

## Keeping in step with QotC

When QotC changes the bars, list what this branch lacks:

```bash
git log --oneline def0ae835..feature/friend-mode -L '/void Game_window::paint_health_bars/,+35:gamerend.cc'
```

Bring over what applies, then update **QotC source** above and the table in
QotC's `docs/friend-mode/upstreaming.md`.

## Licence and credit

GPL-2.0 or later, like Exult. Written for Quest of the Companions by
xcast3d.
