# Standalone: party formation, order and hold

This branch is stock Exult 1.13.1 plus the party's movement from Quest of
the Companions (QotC, https://github.com/xcast3d/exult-co-op-mode): the
original game's formations, better ways through doors, swamps and narrow
passages, putting the party in order, and Hold / Follow. Nothing else from
QotC is in it.

It doesn't need `standalone/smooth-walking`; the two can be used together.
(In QotC, with smooth walking on, followers glide in time with the leader
and a hold lets walkers finish their glide; those touches are left out
here.)

- **Exult base:** `a0eb6f218` (exult/exult `master`, 2026-12-07; first
  made on `58f31e831`, 2026-10-11)
- **QotC source:** `3b2183477` on `feature/friend-mode` (after release
  `qotc-v0.8.12`); checked against `dd8268823` (2026-12-08), with no
  party movement changes since

## What it adds

**The original formations.** Comparing Exult with the DOS game showed
Exult's walking formation isn't the original's. The party now walks in the
original shape for each party size, each follower stepping toward its own
spot measured from the leader, front rows first:

- the formation faces one of four ways, with a little grace before it
  turns; on a turn the formation or its mirror image is chosen, whichever
  is nearer where everyone is, so companions keep their side and row;
- followers ahead of the leader step aside out of its way, don't trade
  places for a few steps after a turn, and face as the leader does when
  stepping within 45 degrees of its way;
- the leader turns about through a sideways step on a reversal;
- one walking back to the party goes to its own spot, not near the leader
  at random, and catches up after turns instead of trailing in a line;
- spots keep to the leader's side of walls and trees, and outdoors
  followers don't cut through houses (closed doors block their catch-up
  paths); one on the other side of a building's wall follows through the
  door.

**Doors, swamps and narrow passages.**

- Walking into a closed door opens it, from standing as well as on the
  move. Exult opened doors only when a walk already under way met one, so
  from in front of a door the Avatar slid sideways or stopped. A locked
  door says "Locked".
- Through doorways the party walks in single file, two tiles apart, and
  along swamps and through narrow passages in two columns; around swamp
  rather than through it.
- A door a party member's walk opens stays open until the last of the
  party is through, then closes (it used to shut on the next one, leaving
  companions stuck inside). A follower shut in behind a closed door, with
  the leader on the other side, gets it opened; one boxed in by an open
  door walks round it or is put beside the leader. Doors the Avatar opens
  by walking into them close the same way.

**Party order (Shift+O).** Rings a face on the faces bar: the arrows choose,
Space picks the companion up and puts it down in a new place (the others
shift over), Escape puts it back or finishes. The order is the formation's,
so there's no need to ask members to leave and rejoin.

**Hold / Follow (Y).** The Avatar calls "Hold here!" and the party waits
where it is: those walking carry on 3 or 4 steps the way they face and
stop naturally. Held, each now and then looks around, takes a step or
two within a tile of its spot, or says a short idle line. Y again ("Journey
Onward!"), or a change of map, and they follow. Held members travel with the
party (teleports, moongates) and are saved as following.

Keys are in `data/bg/defaultkeys.txt` and `data/si/defaultkeys.txt`
(`party_order`, `party_hold`); Y and Shift+O are unused in stock Exult.
`QOTC_PARTY_LOG=<file>` and `QOTC_HOLD_LOG=<file>` log why the party walks
as it does and what held members do.

## Files

| File | Change |
| --- | --- |
| `party.cc`, `party.h` | The formations, single file and two columns, steps and facings, `move_member`; the party's doors; Hold; party order |
| `actors.cc` | Followers go to their formation spot, and don't cut through houses outdoors |
| `actions.cc`, `actions.h` | The party's doors close when it is through; the leader turns through a sideways step |
| `paths.cc`, `paths.h` | `No_closed_doors`: closed doors block a path while set |
| `dir.cc`, `dir.h` | `Turning_facing` |
| `gamewin.cc` | Walking into a closed door opens it; held members travel and are saved as following |
| `exult.cc` | The party's doors and hold each frame; order keys while ordering |
| `keyactions.cc`, `keyactions.h`, `keys.cc`, `data/*/defaultkeys.txt` | Shift+O and Y |
| `gumps/Face_stats.cc`, `.h` | The ring on the faces bar while ordering |

## Known gaps

- Hints and calls are plain English, not in `exultmsg.txt`; the two key
  actions don't show in the key list.
- The log variables keep their `QOTC_` names.
- Held members don't strike foes in reach (QotC's combat does that); in a
  fight they wait.
- Leading a companion and everything co-op stay in QotC.
- Black Gate tested; Serpent Isle not yet.

## Keeping in step with QotC

When QotC changes the party's movement, list what this branch lacks:

```bash
git log --oneline 3b2183477..feature/friend-mode -- party.cc party.h actors.cc actions.cc actions.h paths.cc paths.h dir.cc dir.h
```

The hold and order code lives in QotC's `exult.cc` (`Friend_mode_hold_*`,
`Friend_party_order_*`) and the door code in its `gamewin.cc`
(`Door_closing`, `Unstick_followers`). Bring over what applies (without
the smooth walking calls), then update **QotC source** above and the table in QotC's
`docs/friend-mode/upstreaming.md`.

## Licence and credit

GPL-2.0 or later, like Exult. Written for Quest of the Companions by
xcast3d.
