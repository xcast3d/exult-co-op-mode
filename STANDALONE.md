# Standalone: smooth walking

This branch is stock Exult 1.13.1 plus one feature from Quest of the
Companions (QotC, https://github.com/xcast3d/exult-co-op-mode): people and
creatures glide between tiles instead of jumping a whole tile (8 pixels) a
step. Nothing else from QotC is in it.

- **Exult base:** `58f31e831` (exult/exult `master`, 2026-10-11)
- **QotC source:** `000dfd808` on `feature/friend-mode` (release
  `qotc-v0.8.12`, plus docs)

## What it adds

**Smooth walking** (on by default; Game menu → Game Display → Smooth
walking). Engine only: no new art.

- Each step is drawn as a glide from where the actor was to its new tile.
  The glide lasts the time since the actor's last step plus a quarter, and
  a glide still going when the next step comes carries on from where the
  actor is drawn, so walking has no stops between steps.
- NPCs step left, right, left, without the standing frame between steps
  (they looked like they stopped every other tile).
- The view glides with the Avatar's steps on the same timing, so the
  Avatar stays put on the screen while the world moves. This takes the
  place of smooth scrolling while walking; smooth scrolling still drives
  ships and carts.
- Gliding actors are repainted each frame; clicks and dirty areas use where
  they are drawn.
- Mouse walking aims from the Avatar's tile, not where it is drawn, or on
  diagonals the direction swung between two on alternate steps.
- Even diagonal speed: a diagonal step goes about 1.4 times as far, so the
  party's leader takes that much longer over it (diagonals were noticeably
  faster), and its glide is told the step's length.
- Followers' glides last as long as the leader's step, so the party moves
  in step.

Saved as `config/gameplay/smooth_walking` (`yes` or `no`).
`QOTC_GLIDE_LOG=<file>` in the environment logs each frame's offsets,
steps and scrolls.

## Files

| File | Change |
| --- | --- |
| `actors.cc`, `actors.h` | The glide in `movef`, `get_glide_offset`; NPC walking frames |
| `gamewin.cc`, `gamewin.h` | Gliders, the view's glide, drawn positions, the setting, mouse aim, the glide log |
| `exult.cc` | Each frame: update gliders and paint the view's glide in place of smooth scrolling |
| `actions.cc` | Diagonal steps take longer for the party's leader |
| `party.cc` | Followers glide in time with the leader |
| `gumps/GameDisplayOptions_gump.cc`, `.h` | The option |

## Known gaps

- The label is plain English, not in `exultmsg.txt`.
- The log variable keeps its `QOTC_` name.
- Steps are still whole game pixels per frame (1 to 2 px), so very slow
  frame rates show some roughness. Sub-pixel scrolling was tried in QotC
  and dropped.
- QotC's co-op glides (moves that come over the network) are not here.

## Keeping in step with QotC

When QotC changes smooth walking, list what this branch lacks:

```bash
git log --oneline 000dfd808..feature/friend-mode -G'glide|smooth_walk|next_step_ms' -- actors.cc actors.h gamewin.cc gamewin.h exult.cc actions.cc party.cc
```

Bring over what applies, then update **QotC source** above and the table in
QotC's `docs/friend-mode/upstreaming.md`.

## Licence and credit

GPL-2.0 or later, like Exult. Written for Quest of the Companions by
xcast3d.
