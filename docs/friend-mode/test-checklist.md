# Friend Mode test checklist

A repeatable two-player pass on one Mac. Run it after any change to Friend
Mode, and tick off what you tried. Black Gate only for now.

## Setup

1. Build everything with a full `make -j8`. `make exult` does not rebuild the
   libraries in `objs/`, `usecode/`, `gumps/` and so on, so changes there are
   silently missing.
2. Start the host:

   ```bash
   ./exult --bg --nocrc --friend-host
   ```

3. On the host, load a save with at least one companion besides the Avatar
   (for example Iolo or Spark), and stand somewhere open.
4. Press **Ctrl+F9** on the host to place the object test kit (doors,
   chests, keys, teleporters) around the Avatar. (**F9** alone gathers the
   first group of companions for the Class System, **F8** the second; **Shift+F9** places a fight, two each of troll, headless and skeleton; **Shift+F8** a rat, a wolf and a rabbit; **Alt+F8** (Option on a Mac) opens a menu: the ship, the carriage or the magic carpet, with the deed.) The host
   shows "Friend Mode test kit placed".
   - **Do this before the guest joins.** Objects created after a guest joins
     are not synced yet, but the kit is part of the world the guest downloads.
5. Start the guest:

   ```bash
   ./exult --bg --nocrc -c .friend-mode-local/guest.cfg --friend-join 127.0.0.1
   ```

### The test kit

| Object | Shape | Where (from the Avatar) |
| --- | --- | --- |
| Vertical door | 270 | west, slightly north |
| Horizontal door | 376 | north |
| Closed shutters | 290 | north-east |
| Lamp post | 889 | east, slightly north |
| Sconce | 481 | east |
| Light source | 336 | east, slightly south |
| Lever | 787 | west |
| Chest with food, 25 gold, a bottle, a torch and a key | 800 | south-west |
| Bag with 2 food | 802 | south-east |
| Other door styles | 270 and 376 at frames 8 and 16 | row to the south |
| Portcullis, portcullis door | 271, 935 | row to the south |
| Secret walls | 828, 845 | further south |
| Locked door (key quality 78) | 270 frame 2 | far west, slightly north |
| Locked chest with 50 gold (key quality 77) | 522 | far west, south |
| Locked chest with food, no key (for lockpicks) | 522 | far west, further south |
| Supplies bag: both keys, 5 lockpicks, potions (frames 0-7), 3 food | 802 | east, south |
| Shield bag: buckler, curved heater, wooden, spiked, kite and magic shields | 802 543 545 572 578 609 663 | south-east, further south |
| Teleporter pads (4x4 carpet, linked) | 190 + eggs 275 | far west and far east |

Each teleporter pad drops you just south of the other one. The eggs under
them are invisible; the carpet marks where they are.

The spawned lever isn't linked to any gate, so it only tests that its frame
change syncs. Any shape or frame the game doesn't have is skipped and logged on the host.

## Co-Op Mode menus

Start both without the Friend Mode options:
`./exult --bg --nocrc` (host) and
`./exult --bg --nocrc -c .friend-mode-local/guest.cfg` (guest).

- [x] Host title menu: "Co-Op Mode" shows below Journey Onward.
- [x] Host: Co-Op Mode, then Host a Game: back at the main menu, the line
      reads "Co-Op Mode: Hosting".
- [x] Host: Co-Op Mode again: it offers Stop Hosting; Back and Escape
      return to the main menu without quitting.
- [x] Host: Journey Onward: "Co-Op Mode is open on port 1992".
- [x] Guest: Co-Op Mode, then Join a Game: player name and address, then
      the host's world downloads and the companion picker shows.
- [x] Without hosting, start a game, press Escape: "Open to Co-Op" is
      there. Pick it: the menu closes and "Co-Op Mode is open on port
      1992" shows; a guest can then join. Escape again: the button is gone.
- [x] On the guest, the Escape menu has no "Open to Co-Op".

## Join

- [x] Guest: **Connect to Host** asks for a player name and address.
- [x] Guest: "Connecting to host", "Waiting for the host's world", then
      "Downloading the host's world".
- [x] Guest: the test kit is there, matching the host.
- [x] Host: "<name> has joined", then "<name> enters the world as <companion>".
- [x] Guest: the companion picker lists the party companions; pick one.
- [x] Guest: "Joined <host>'s world".

## Chat and names

- [x] Each side: Enter, type, Enter. The text appears over the speaker in both
      windows, wrapped, and stacks if you send a few quickly.
- [x] Guest: clicking the host's character shows "Avatar (<host name>)".
- [x] Host: clicking the guest's companion shows "<companion> (<guest name>)".

## Movement and leash

- [x] Guest: walk away from the Avatar. Past one screen: "Straying from the
      Avatar" and a green edge arrow pointing back.
- [x] Guest: keep going. The companion stops: "You must return to the Avatar".
- [x] Host: walk the Avatar away from the guest. Guest: "The Avatar needs you",
      then about 5 seconds later "You are beckoned by the Avatar" next to the
      Avatar.

## Doors

- [x] Host opens and closes each door; the guest sees both changes.
- [x] Guest opens and closes each door from a normal double-click distance;
      both windows match.
- [x] Guest tries a locked door (not in the kit; find one in town): "Locked",
      nothing changes.

## Shutters, lights and the lever

For each of: shutters, lamp post, sconce, light source, lever.

- [x] Host toggles it; the guest sees it, including the light at night.
- [x] Guest toggles it on and off; both windows match.
- [ ] At night, the guest's view brightens around a lit lamp near the guest's
      companion (lighting is measured from whoever the view follows).
- [x] Lever: the guest's companion walks to it, not the Avatar.

## Secret walls

Black Gate's sliding secret walls are wall shapes 828 and 845. Double-clicking
one with quality 0 runs Usecode 0x33C/0x34D, which calls 0x81F/0x820 to slide
it, swapping between the two shapes with sounds 30/31. The kit places one of
each (quality 0). Other hidden passages are illusory walls you walk through,
which have no state to sync.

- [ ] Host slides each secret wall open and closed; the guest sees it.
- [ ] Guest slides each one open and closed; both windows match.
- [ ] When you find a real one in town or a dungeon, try it from the guest.

## Items from the host (W3)

- [x] Host takes the food out of the kit's bag; the guest's bag empties too.
- [x] Host drops an item on the floor; it appears on the guest.
- [x] Host moves gold from the chest to the floor; the chest contents and the
      floor match on the guest.
- [x] Guest has the chest open while the host changes it; the guest's chest
      window stays open and shows the new contents.

## Food, potions, keys and lockpicks

- [x] Guest takes food from the supplies bag and double-clicks it: the
      guest's own companion eats and remarks on it, on both screens, and one
      food goes away on both sides. The host log names who ate ("used shape
      377 on <name>").
- [x] Guest drinks a few potions; each one is used up on both sides and its
      message shows.
- [x] Guest drinks a poison potion: on both screens the companion shows as
      poisoned and flashes red as it loses health.
- [ ] Guest double-clicks the quality-77 key, then clicks the locked chest:
      it unlocks on both sides, and both screens show "Unlocked".
- [ ] Guest uses the quality-78 key on the locked door: it unlocks on both.
- [ ] Guest uses a lockpick on the second locked chest. It may take a few
      tries, and a pick can break; both sides match after each try.
- [ ] Guest presses Escape at the crosshair: nothing happens.
- [ ] Guest double-clicks a locked chest: "Locked".
- [ ] Guest tries food from the Avatar's pack: refused.

## Teleporters

- [ ] Guest walks onto the west pad: the companion lands south of the east
      pad on both screens, and the Avatar stays put.
- [ ] Guest walks onto the east pad and comes back.
- [ ] Host walks onto a pad: the Avatar and the whole party, including the
      guest's companion, arrive at the other pad.
- [ ] Find a real teleporter in the game and try it from the guest.

## The Avatar must do this

- [ ] Guest double-clicks an NPC who isn't in the party: "The Avatar must do
      this" over them, and no conversation starts.
- [ ] Guest double-clicks a bed in town: "The Avatar must do this", and
      nothing happens on the host.

## Everyday objects and shortcut keys

- [ ] Guest takes the bottle from the kit's gold chest and double-clicks it:
      the companion drinks it on both screens.
- [ ] Guest double-clicks the torch from that chest: it lights on both;
      again, and it goes out.
- [ ] Guest double-clicks a grandfather clock in town, and a pocketwatch if
      the companion has one: the time shows over it on both.
- [ ] Guest presses F with food in the companion's pack: the companion eats
      on both screens (not the Avatar).
- [ ] Guest presses K, then clicks the kit's locked chest, with its key in
      the companion's pack: it unlocks on both.
- [ ] Guest presses M: the map opens on the guest only.
- [ ] Guest double-clicks a sign, a book and a scroll (any in town): the text
      opens on the guest only; the host sees nothing.
- [ ] Guest uses a telescope or sextant if you find one: it works on the
      guest only.

## Inventories and guest item moves (W4)

- [ ] Host moves an item within the Avatar's or a companion's inventory; the
      guest's paperdoll or pack shows it.
- [ ] Guest takes the food from the bag into the companion's pack; the host
      sees the bag empty and the companion holding it.
- [ ] Guest puts it back into the bag; the host sees it.
- [ ] Guest drops an item on the floor and picks it up again.
- [ ] Guest moves part of the chest's gold (the quantity prompt) into the pack;
      both windows show the split.
- [ ] Guest equips and unequips something on the companion's paperdoll.
- [ ] Guest tries to put something into the Avatar's pack: refused, and the
      guest's view snaps back.
- [ ] Guest has the chest open while the host drags an item out of it: the
      guest's chest window stays open and updates.

## Conversations

- [ ] Host talks to an NPC. The guest sees the portraits, text and choices,
      can't pick a choice or move, and sees "The Avatar is having a
      conversation. Please wait." at the bottom, not over the conversation.
- [ ] With the guest's chat line open, the bar sits above it.
- [ ] When the conversation ends, the bar disappears and the guest can move.
- [ ] Host uses a lockpick on an unlocked chest: a one-line remark with a
      portrait ("Try those on a locked chest or door."). The guest's wait bar
      goes away when it closes, with no "bye".

## Two people grabbing the same item (needs two testers)

A picked-up item disappears for everyone, so normally the other person can't
grab it at all. If both start a drag at nearly the same instant, the host takes
the first request and the second person's drag snaps back.

- [ ] Host picks up an item: the guest can't see it to grab it.
- [ ] Guest picks up an item: the host can't see it to grab it.
- [ ] Both try to grab the same item at the same moment: one gets it, the
      other's drag snaps back, and there is only one copy afterwards.
- [ ] Both take from the same gold stack at once; the totals add up on both
      sides afterwards.

## Host pause

- [ ] Host presses Escape for the menu. Guest: a bar at the bottom says "The
      host has paused the game." and stays; the companion can't move or
      interact; chat still works.
- [ ] Host closes the menu. The bar goes, and nothing snaps back.
- [ ] Host starts dragging an item out of the chest: it disappears on the
      guest at once and reappears where the host drops it.
- [ ] Guest starts dragging an item out of the chest: it disappears on the host
      at once. Dropping it places it on both; cancelling the drag puts it back
      on both.
- [ ] Guest drops part of a gold stack: the dropped part lands, and the rest
      goes back to where it was on both sides.

## Creatures

- [ ] Guest joins near some animals or monsters: each one on the guest is in
      the same place as on the host, and they move the same way.
- [ ] Host presses **Shift+F8**: a rat, a wolf and a rabbit appear near the
      Avatar on both screens.
- [ ] The creatures walk around: the guest sees each one move the way it does
      on the host (no creature moving in another's place).
- [ ] The host's party kills one: it disappears on the guest, and its body
      appears on both.
- [ ] Host walks the party well away from them (into the next town area) and
      comes back: the creatures are where the host has them, with none
      doubled or missing.
- [ ] Guest walks over a spot where the host's monsters appear (a monster
      egg): no creature appears only on the guest.

## Creatures around the guest

Best in Trinsic near the start of the game (the stables).

- [ ] Guest walks about a screen away from the Avatar toward the stables:
      the horses appear on the guest without the host coming closer, and
      on the host if it walks over.
- [ ] Guest stands near them with the Avatar a screen away: they move
      (they don't freeze) on both screens.
- [ ] Guest walks past a spot where monsters appear when the Avatar walks
      there (a dungeon entrance, a road at night): they appear for the guest.
- [ ] Guest walks over a spot that starts music or a script for the Avatar:
      nothing happens until the Avatar goes there.

## Clock and weather

- [ ] Guest joins: the time of day looks the same on both (light, palette).
- [ ] Host turns on cheats and presses **Ctrl-T** a few times to skip ahead
      three hours each: the guest's light changes with the host's, including
      into night.
- [ ] Guest opens the clock or watch (if the party has one) and compares with
      the host: the same time.
- [ ] When it rains, snows or clouds over on the host, the guest gets the same
      weather, and it stops when the host's stops.
- [ ] After a few game hours, the guest's companion's food level matches the
      host's and the guest shows no hunger messages of its own.

## Saving, loading and cheats

- [ ] Guest presses Escape: the menu has no Load/Save entry.
- [ ] Guest presses S, Ctrl-S and Ctrl-R: "The host saves the game" each time.
- [ ] Guest tries to turn on cheats (Game Engine options) or presses a cheat
      key such as Ctrl-T: nothing happens.
- [ ] Host loads a save: the guest shows "The host loaded a saved game", ends
      up in the same world as the host, and controls the same companion.
- [ ] Host loads a save where that companion isn't in the party: the host
      says so and the guest is left watching.

## Bodies and temporary objects

- [ ] Kill a creature (Shift+F9 helps), walk the Avatar about one and a half
      screens away: the body is still there on both when you come back.
- [ ] Walk much further away and back: the body is gone on both (as in U7).
- [ ] With the guest's companion standing by a body, walk the Avatar away a
      screen and a half: the body stays on both.

## Painting, coins, theft and sleepers

- [ ] Guest takes the brush and pigments from the supplies bag, double-clicks
      the brush, clicks the pigments, then the kit's easel: the painting
      appears on both, with a remark.
- [ ] Guest double-clicks the pigments alone: a remark, nothing painted.
- [ ] Guest double-clicks the easel: a remark on the guest only.
- [ ] Guest double-clicks gold with Iolo near the Avatar: the Avatar and
      Iolo trade "Call it." and heads or tails, on the guest only; the host's
      windows stay open.
- [ ] In a shop, the guest takes an item that isn't theirs while the
      shopkeeper is watching: a warning over the shopkeeper (on both); doing
      it again a few times calls the guards.
- [ ] Out of sight of anyone: sometimes "heard something", no guards.
- [ ] Guest moves an item inside its own pack: never counts as theft.
- [ ] At night, the guest's companion walks right past a sleeping NPC (with
      the Avatar further away): after a few tries the NPC wakes, says
      something and goes back to sleep later.

## Spectating and switching companions

- [ ] Guest presses Escape at the companion picker: the bar says "You are
      Spectating. J: choose a companion. X: watch another player."; the view follows the
      Avatar as the host walks, creatures and items keep updating, and chat
      still works.
- [ ] Guest presses J and picks a companion: the bar goes and the guest
      controls it.
- [ ] Guest presses J again and picks another: "<name> switches to
      <companion>" on the host; the first companion follows the party again.
- [ ] Guest presses J during a host conversation: a red X, nothing opens.
- [ ] Host loads a save without the guest's companion, then one with it:
      the guest watches, then picks it again with J.
- [ ] Guest opens Game Engine options: there is no Cheats line.

## Combat

Shift+F8 on the host gives a rat, a wolf and a rabbit to fight (Shift+F9 a harder fight).

- [ ] Guest presses C: the guest is in combat mode; the guest's view of the
      Avatar doesn't start fighting on its own.
- [ ] Guest double-clicks the wolf: the companion walks up and attacks it on
      both screens, with attack frames. The host log says "<companion>
      attacks Wolf for guest".
- [ ] When the wolf dies, the companion stops and waits; its body shows on
      both. Host log: "guest's attack ended (foe defeated)".
- [ ] Guest double-clicks the rat, then walks away mid-fight: the companion
      stops fighting and follows the guest's steps ("guest moved").
- [ ] Guest double-clicks a peaceful townsperson in combat mode: "The Avatar
      must do this", and nothing happens on the host.
- [ ] Guest double-clicks a door in combat mode: it opens as usual.
- [ ] Host toggles combat mode while the guest's companion fights: the
      companion keeps its foe, or stops and waits; it never wanders off
      following the Avatar.

## Missiles, spells and health

- [ ] Give the guest's companion a bow and arrows (or a crossbow), fight a
      creature: the arrows fly on both screens.
- [ ] Host's Avatar or another companion shoots or throws something: it
      flies on the guest too.
- [ ] Host casts a spell with a missile or a visible effect (fireball,
      lightning, heal): the guest sees it.
- [ ] With the combat mode option not "Original", in combat mode the guest
      clicks the wolf during a fight: the number after "Wolf" goes down as
      it is hit, matching the host.
- [ ] Guest turns on Game Engine → "combat shows hits": "-6(2)" style
      labels show over whoever is hit, on the guest too (even with the
      host's setting off).
- [ ] A cat or other animal near the guest, a screen from the Avatar:
      it moves on the guest.
- [ ] Nothing extra happens on the guest: no second hit, no extra arrows
      left on the ground.

## Sounds and health bars

- [ ] Host opens a door near the guest: the guest hears it. Guest opens
      one: both hear it once (not twice on the guest).
- [ ] Guest slides a secret wall or pulls a lever: both hear it.
- [ ] Guest's companion eats or drinks: the sound plays on both.
- [ ] A fight near the guest: hit sounds play on the guest; an explosion
      (if any) too.
- [ ] Birds and crickets play on each machine as before, without doubling.
- [ ] Game Engine → "Enemy health bars" on: a hurt wolf gets a small
      green and red bar that shrinks as it is hit; peaceful NPCs and the
      party get none. Moving creatures leave no trails of old bars.
- [ ] The same on the guest with its own option on.

## Trainers

Markus trains in Trinsic. The companion needs training points (from
experience) and the party needs gold.

- [ ] Guest double-clicks Markus: the conversation opens on the guest only,
      with the companion's portrait.
- [ ] "train": "Which of you wishes to train?" lists only the guest's
      companion (and "Nobody").
- [ ] Train: the gold leaves the party and the companion's stats and
      training points change, on both machines (stats window).
- [ ] With no training points: Markus says the companion needs more
      experience; nothing changes.
- [ ] With too little gold: refused; nothing changes.
- [ ] Host trains with Markus as the Avatar: the whole party is listed, as
      usual.
- [ ] After the guest's conversation ends, the host log shows nothing
      refused and the guest's packs still match the host's.

## Stats and experience

- [ ] Guest opens its companion's stats (paperdoll, stats button) and the
      host opens the same: every number matches, including experience,
      level and training points.
- [ ] The guest's companion kills a creature (Shift+F9): its experience
      goes up on both.
- [ ] Host raises the companion's experience past a level (cheat screen,
      or more fights): the guest's stats window shows the new level and the
      same training points as the host's.

## Shops

Trinsic has Dell's shop (weapons, armour, provisions); go during shop hours.

- [ ] Guest double-clicks Dell: the conversation opens on the guest only;
      the host sees nothing and can keep playing.
- [ ] The guest's side of the conversation shows the companion's portrait,
      not the Avatar's.
- [ ] "job", then "buy", then a category: Dell's wares and prices show.
- [ ] Buy something: the gold leaves the party and the item appears in the
      guest's companion's pack, on both machines (another member's pack
      only if the companion's is full).
- [ ] Buy something the party can't afford: Dell refuses, nothing changes.
- [ ] Outside shop hours (Ctrl-T on the host to skip time): Dell says to
      come back during business hours, as for the Avatar.
- [ ] Guest double-clicks a non-merchant: "The Avatar must do this".
- [ ] At a mage who sells spells (Nicodemus, Rudyom): trying to buy a spell
      says "The Avatar must do this" and takes no gold.
- [ ] Host double-clicks Dell afterwards: the conversation is the Avatar's
      as usual, unaffected by the guest's chat.

## Journal

- [ ] Host writes a note and closes the journal (N, type, Escape). Guest
      opens the journal: the note is there.
- [ ] Guest writes a new note and closes the journal. Host opens it: the
      note is there, at the end.
- [ ] Guest changes an old note and clicks into another note: the host's
      journal shows the change (open it again if it was open).
- [ ] Both have the journal open. Host types in a note: on the guest, the
      host's name shows next to that note's date, and typing in it gives a
      red X. When the host clicks elsewhere, the name goes and the guest
      sees the new text.
- [ ] The same the other way: guest types, host gets the red X.
- [ ] Both type in the same note at the same instant: one keeps it; the
      other's change goes back.
- [ ] An automatic story note on the host (if one comes up) shows on the
      guest.
- [ ] Host loads a save: the guest's journal matches the save's.
- [ ] Host opens the journal: the guest sees "Someone is writing in the
      party journal." at the bottom until the host closes it.
- [ ] Guest opens the journal: the host sees the same bar.
- [ ] With the bar showing, open your own journal: the bar is still readable.

## Music

Turn music on in the guest's audio options if it is off.

- [ ] Guest joins: it plays the same tune as the host.
- [ ] Host walks into a place with its own music (a town, a dungeon): the
      guest's tune changes with it.
- [ ] Kill a creature (Shift+F9): the combat and victory music plays on the
      guest when it does on the host.
- [ ] Guest walks alone past a spot that starts music: nothing changes on
      the guest unless the host's music changes.
- [ ] Guest's companion alone (host not in combat) attacks the wolf: the
      battle music starts on the guest, and the victory tune plays when it
      dies.
- [ ] Host disables audio, then the guest fights the rat: the guest still
      plays the battle and victory music.

## Two guests (Phase 6)

Three windows on one Mac: the host and two guests, each guest with its own
config and gamedat. The host needs a party with at least two companions
(Iolo and Spark, or later). The second guest's config has audio off.

```bash
./exult --bg --nocrc -c .friend-mode-local/guest2.cfg --friend-join 127.0.0.1
```

- [ ] Guest 1 joins and takes Iolo; guest 2 joins. Guest 2's picker shows
      only the companions nobody has (not Iolo).
- [ ] Guest 2 takes Spark. Host: "<name> enters the world as Spark".
- [ ] Each guest sees the other's companion walk (not stand still or run
      its own AI), and the Avatar.
- [ ] Clicking another guest's companion shows `Spark (Name)` on every
      machine.
- [ ] Chat from guest 1 shows over Iolo on the host and on guest 2; chat
      from guest 2 over Spark on the host and guest 1; host chat over the
      Avatar on both guests.
- [ ] Both guests pick up, drop and use items; each guest's held item is
      its own (guest 2 can't take what guest 1 holds).
- [ ] Each guest's leash works on its own ("The Avatar needs you").
- [ ] Guest 1 writes in the journal: the host and guest 2 see the bar and
      guest 1's name on the note.
- [ ] Guest 1 presses J and picks a companion guest 2 has just taken:
      "That companion is taken".
- [ ] Close guest 1: "<name> has left; Iolo rejoins the party"; guest 2
      keeps playing.
- [ ] The host loads a save with both connected: both get the new world
      and their companions back.
- [ ] Join, "enters the world as", switch and leave notices show on the
      host and on both guests.
- [ ] Guest 1 presses J and moves from Iolo to a free companion (Dupre,
      Shamino, or whoever is in the party): everyone sees "<name> switches
      to <companion>"; Iolo follows the party again on all three screens.
- [ ] Guest 2 presses J: Iolo is offered now, and guest 2 takes it.
- [ ] In combat mode, a guest switches away mid-fight: the companion left
      behind keeps fighting.
- [ ] Both guests press Tab and pick the same free companion: the second
      gets "That companion is taken" and the picker again.
- [ ] J does nothing (red X) while the Avatar talks to someone.

## Co-op quality of life (built 2026-10-17, protocol version 29)

- [x] **Player list:** hold Tab on the host and on a guest: Player,
      Character and Health for everyone; spectators show "Spectating", a
      following companion "(following)". Let go and it closes.
- [x] **Picker on J:** J opens the companion picker (J does nothing in the
      journal or chat line).
- [x] **Picker card text:** a long description ("Longtime friend of the
      Avatar") wraps inside the card.
- [x] **Rejoin:** close a guest that has Iolo: "<name> has left; Iolo
      follows the party until they return", and the other guest's picker
      doesn't offer Iolo. Rejoin with the same name within 3 minutes: no
      picker, straight into Iolo, "<name> is back as Iolo".
- [ ] **Rejoin too late:** wait 3 minutes instead: "Iolo is free again".
- [x] **Chat log:** chat, whispers and session notices (joins, leaves,
      switches, autosaves on the host) show bottom left, 20 pixels above
      the bottom, in white letters the size of overhead chat (whispers in
      purple), and fade after about 20 seconds; L hides and shows it, with
      "Chat Log Disabled" / "Chat Log Enabled" (those work). It stays put
      while you walk. (2026-10-18: it showed top left and vanished on
      walking; fixed, retest.) Spectator chat shows in the
      log (near the top only while the log is hidden).
- [x] **Notices in one place:** a join, leave or switch shows in the log
      only (not near the top too); with the log hidden (L), near the top
      only.
- [x] **Log above the bars:** while spectating (or following, or with the
      host paused), the log sits above the bar, and above the chat line
      too when that is open.
- [x] **Notices stay on screen:** joins, switches, "Chat Log Enabled" and
      spectator chat with the log hidden show centred near the top and
      stay there while you walk, then go after a few seconds.
- [x] **Whispers:** `/w <name> text` from a guest to the other guest, to
      the host, and from the host to a guest: only those two see it,
      "[to Name]" and "[Name whispers]". A name with a space works; an
      unknown name gets "Whisper to whom?".
- [x] **Tab completion:** in the chat line, `/w J` + Tab gives `/w Jeff `;
      Tab again cycles to the next player starting with J; `/wa` + Tab gives
      `/wave `; no match flashes a red X. Holding Tab outside the chat line
      still shows the player list.
- [x] **Emotes:** `/wave`, `/bow`, `/point`, `/cheer` pose for a moment;
      `/kneel` and `/sit` until you move. Everyone sees "*waves*" over the
      actor (the asterisks were invisible: font 0 has none, so one is drawn
      in now), and "Marc waves." in the log. From the host (the Avatar) and from a guest. A spectator gets
      "Spectators have no one to move"; anything else starting with "/"
      lists the commands.
- [x] **No arrows to players:** off-screen companions of other players
      get no edge arrow (removed); a straying guest still gets the green
      arrow back to the Avatar.
- [x] **Spectator camera:** a spectating guest presses X: "Watching Iolo
      (Marc)", the view follows Iolo; X again goes to the next player and
      back to the Avatar. If the watched player switches or leaves, the
      view goes back to the Avatar.
- [x] **Autosave:** with a guest connected, the host autosaves every 5
      minutes ("Autosaved" in the host's log) into "Co-Op Autosave" slots
      997-999, over the oldest; your own saves stay untouched. Load one.
- [ ] **Held item in saves:** a guest holds an item (mid-drag) while the
      host saves or another guest joins: the save, and the newcomer's
      world, still have the item.

## Main Menu, Suggest a reply, WASD (built 2026-10-18, protocol version 30)

- [x] **Main Menu:** Escape → Main Menu → "Return to the main menu?" Yes:
      Exult restarts at the title menu without the intro, and you can host
      or join from there. On the host, guests see it leave; on a guest,
      the host keeps its companion for a rejoin. No leftover window or
      process. Answering No stays in the game.
- [x] **Suggest a reply:** the Avatar talks to an NPC; a guest clicks a
      choice: it turns that guest's color on the host and every guest,
      and the log says "<name> suggests: <choice>". The guest clicks
      another: the first goes back to yellow. Two guests: both colors at
      once. The Avatar's pick clears them. A click elsewhere does nothing
      new.
- [ ] **WASD off** (the default): W uses the watch, S opens Save/Restore,
      as before.
- [x] **Chat during a conversation:** while the Avatar talks, a guest's
      chat (and a whisper) shows on the host and the other guest at once,
      not only when the conversation ends.
- [x] **Host chats during its conversation:** Enter opens the chat line
      over the conversation, typing doesn't pick choices, Enter sends (the
      guests see it at once), Escape closes it without leaving the
      conversation. Choices still work with clicks and 1-9.
- [x] **No overhead chat during a conversation:** chat then shows only in
      the log (near the top with the log hidden), not over anyone's head;
      overhead chat is back once the conversation ends.
- [ ] **WASD on** (Game Input → "WASD movement: Yes"): W, A, S, D walk; two
      keys walk diagonally; letting go stops (walking is fluid, 2026-10-18;
      slower in combat, as U7 always is). Shift+W shows the watch,
      Shift+S opens Save/Restore, Ctrl+S quicksaves. Typing in the chat
      line or the journal doesn't walk. The setting is kept after a
      restart.
- [x] **WASD in combat:** C toggles combat; walking with WASD in a fight
      (F9 with Shift spawns test creatures) never leaves the Avatar stuck
      walking; double-click attacks as usual.
- [x] **Targeting (WASD on), out of combat:** Q outlines the nearest
      person or creature on screen (townsfolk too) and nothing is
      attacked; Q again goes to the next nearest, Shift+Q back. Nobody on
      screen: a red X.
- [ ] **Arrow, clearing:** the pick gets a small arrow over its head,
      white out of combat and red in combat mode (no outline; a hit still
      flashes red); it follows the target and leaves no marks. Q past the last target clears it; the next Q
      picks the nearest again (Shift+Q likewise, from the far end). Each
      pick shows "Targeting <name>" near the top, replacing the last one;
      clearing shows "No target" (also when the target dies).
- [ ] **Targeting toggle:** Game Input shows "WASD movement" and
      "Targeting (Q, Space)" as separate options; targeting is on in a
      fresh config; off, Q does nothing, Space pauses combat as before and
      any arrow goes; the setting is kept after a restart.
- [x] **Peaceful targets in combat:** in combat mode Q picks hostiles
      first, then townsfolk and animals; a hostile pick says "Attacking
      Wolf" and is attacked, a peaceful one says "Targeting Deer" and
      isn't until Space ("Attacking Deer").
- [x] **Stopping:** in a fight through targeting, Q past the last target
      ("No target") stops the Avatar attacking; so does walking (WASD or
      right-click), with the arrow still on the target, and Space attacks
      it again. With nothing picked and Q never used, C fights as U7 always
      did. Save mid-fight, load: the Avatar's attack mode is its own.
- [x] **Guests target too:** with WASD off on a guest, Q picks and the
      arrow shows; in combat mode the companion attacks the pick; clearing
      it stops the companion; walking stops it as before.
- [ ] **Space attacks the target:** pick a townsperson with Q out of
      combat, press C: nothing; press Space: combat comes on and the
      Avatar attacks them. In a fight with a hostile picked, Space pauses
      combat as before (if that combat mode pauses). On a guest, Space on
      a peaceful pick gets "The Avatar must do this".
- [x] **Targeting in combat:** with combat on (C) and test creatures
      (Shift+F9), Q cycles only hostiles and the Avatar attacks each pick.
      Picking a wolf out of combat, then C: the Avatar attacks the wolf.
      Picking a townsperson, then C: nobody attacks them. The outline goes
      when the target dies.
- [x] **WASD on a guest:** walking works for a guest's companion (the
      host's leash and refusals apply).

## Fixes from the first internet test (built 2026-10-19, protocol version 31)

Found when a second person joined over the internet (host's public
address). Best tested over the internet again, the guest at a large
resolution.

- [ ] **Join screen:** no flicker. The player name and host address from
      the last join are filled in; Enter alone connects (and the same
      name gets the companion straight back).
- [ ] **Stuck conversation bar:** the host talks to someone (Chantu, the
      Trinsic healer, ends with Escape); the guest's "The Avatar is
      having a conversation" goes when it ends. If it ever stays, it
      should go by itself: the host's log says "conversation left open;
      ending it for guests", or the guest's says "the Avatar moved; ending
      a conversation we never saw end" once the Avatar walks.
- [ ] **Running as a guest over the internet** (locally fine, 2026-10-19;
      waits for the next Windows build): fastest mouse speed and
      WASD walk smoothly, no stutter, flicker or pulling back. A step the
      host refuses (the leash) still snaps the companion back once.
- [x] **Knocked out is not done:** Space on a deer (or a hostile) in
      combat: the attack goes on after it falls unconscious, until it is
      dead; then the next hostile on screen is picked and attacked, never
      a peaceful one, or "No target". On the host and on a guest.
- [x] **Minimap size:** with the minimap on, a large game area (Video
      options) shows it the same size as at a small one; the HUD size in
      the UI options changes it. Still hidden in dungeons and menus.
- [x] **Guest at a merchant:** only name, job, bye and the trade answers
      (Dell: buy, then weapons, armour, provisions, nothing). No "murder"
      or "Fellowship". The shop and training still work, including Perrin
      (training from "job") and Snel.

## Targeting for everything (built 2026-10-19, protocol version 31)

- [x] **Space talks:** out of combat, Q to a townsperson, Space: the
      conversation starts. On a guest: a merchant talks, anyone else says
      "The Avatar must do this". Space on a wolf out of combat does not
      start a fight; C attacks it (hostile pick), and C then Space attacks
      a peaceful one.
- [x] **Party in Q:** out of combat the Avatar's Q reaches Iolo and the
      rest after everyone else; Space talks to them. In combat they aren't
      offered, and a party pick clears when combat starts. Not on guests.
- [x] **E:** cycles chests, crates, barrels, bags and bodies on screen,
      nearest first (Shift+E back), with a green arrow; past the last,
      "No target". Space opens the pick, or "Too far away". Q after E (and
      E after Q) replaces the pick. A pick taken by someone goes.
- [x] **Y follows** on a guest (E no longer does).
- [x] **Range frame:** at a small game area nothing shows. At a game area
      wider or taller than 81 tiles (648 pixels), combat mode or Q/E shows
      a faint square with a border around your character; Q picks nothing
      outside it.
- [ ] **Guest at a large resolution:** Q a deer at the edge of the guest's
      screen (off the host's), C or Space: the companion goes after it
      and fights. The deer exists on the guest out to the frame.

## Targeting, second round (2026-10-19)

- [x] **E reach** and **doors** below: tested on one Mac, working.
- [ ] **Range circle:** at a large game area, combat mode or Q/E shows a
      faint circle with a border, wholly in view (it shrinks to fit the
      shorter side). Small game areas: none.
- [x] **E reach:** E skips containers you can't reach (one in the next
      building, behind a wall); every pick opens with Space.
- [x] **Doors:** stand still in front of a closed door, then walk into it
      (WASD, and holding the mouse): it opens and you walk through. Walking
      into it at an angle, too. A locked door says "Locked" (once every
      1.5 seconds). On a guest, the host opens it for everyone.

## Targeting things (built 2026-10-19)

- [x] **E in the world:** a chest, a body and a dagger on the floor:
      nearest first, the dagger included; a loose item across town is not.
- [x] **E in a window:** Space opens the chest; E now cycles its items,
      with a green arrow over each in the window (also with the window
      scaled in UI options); Space takes one into the pack (a stack of gold
      with no "how many?") and the next is picked. Escape closes the
      window and E is on the world again.
- [x] **Staying in place:** a chest with 12 things, E to the 9th, Space:
      the pick moves to what is now 9th (the 10th before), not back to the
      first; taking the last picks the one before it. Dropping from your
      own pack does the same.
- [x] **Shift:** Shift+Space on 30 gold: "How many?" 10 → 10 taken, 20
      left. Shift+Space on a single item in a body: everything taken.
      Shift+Space on a bag on the floor picks the bag up.
- [x] **Own things:** backpack open, E on a potion, Space drinks it; on a
      spare sword, Space wields it and the old one goes to the pack;
      Space on the wielded one puts it away; on a gem, "Drop the gem?
      Space again", and the second Space drops it beside you.
- [x] **Not yours:** a shop item: the first Space warns, the second takes
      it, and theft follows as usual. Shift+Space on a shop chest asks once.
- [x] **Too heavy:** refused with the usual cursor; the item stays.
- [ ] **On a guest:** the same, with the items moving on both machines.

## Targeting options and groups (built 2026-10-19)

- [x] **Notices:** "Targeting 10 gold coins" (not "10 10").
- [x] **Options page:** Escape → Target System: "Enable" first; set to
      No, the other lines hide. Nine lines in all, loot with "(gold, gems,
      equipment)". Game Input no longer has Targeting. OK keeps changes
      (also after a restart), Cancel drops them.
- [x] **Signs:** E offers a sign, plaque or tombstone within reach; Space
      reads it.
- [x] **Moving restarts the cycle:** Q twice (second nearest), take a step,
      Q: the nearest again. Standing still, Q goes on, then "No target",
      then round. Same for E.
- [x] **Groups:** in a house, E skips chairs, candles, plates, cups and
      papers by default; turn decor or furniture on and they come in. With
      doors and lamps on, E offers a door and Space opens it; Space on a
      candle lights it. A lever (levers on by default): Space pulls it.
- [x] **Circle and party:** "Show range circle: No" hides it; "Q: party
      out of combat: No" leaves companions out of Q.
- [x] **Targeting off:** Q, E and Space do nothing new; Space pauses
      combat as in Exult.
- [x] **Backpacks:** Shift+I opens the Avatar's backpack, again Iolo's,
      and so on; with all open, Shift+I shuts them all. Shift+1 opens the
      Avatar's, Shift+1 again shuts it; Shift+2 Iolo's. E cycles what is
      open. On a guest, only its companion's opens.
- [x] **Paperdolls:** 1 opens the Avatar's, 1 again shuts it; 2 Iolo's.
- [x] **Space closes signs:** Space on a sign reads it; Space again
      closes it. A book: Space turns the pages, then closes. A crosshair
      (a key on a door) is not answered by Space.

## Reading with Space (2026-10-19)

- [x] **On the floor or in a chest:** E on a book, scroll or letter: Space
      reads it and leaves it there; Shift+Space picks it up (one item,
      not the whole chest).
- [x] **In your pack:** Space reads it; Shift+Space drops it beside you,
      with no confirm.
- [ ] **The spellbook:** the same, saying "Open" and opening the book, in your
      pack, in a companion's window, in a chest and on the floor; the item menu
      lists Open first, and Drop when you carry it. A guest's stays as it was.

## Tidy containers (2026-10-19)

- [x] **Smart placement:** with the backpack open, take five things with
      E and Space: each lands in a free place, not on top of each other in
      the top left. Buy something from a shop: same.
- [x] **Shift+C:** a messy backpack open: Shift+C lays it out by kind,
      in rows across the whole window, top to bottom; look-alikes (bread,
      arrows of one kind) stacked a couple of pixels apart. A chest open
      and no backpack: "No backpack open".
- [x] **Sort button:** "Sort", a little below the checkmark, on backpacks
      and bags in someone's inventory only (not chests, bodies,
      paperdolls); it sorts that window.
- [x] **Options:** Target System page: "Smart pickup placement" and "Sort
      container (Shift+C)" show even with Enable off; turning them off
      brings back the old pile, and Shift+C does nothing.

## What Space does (2026-10-19)

- [x] Under each "Targeting ..." a second line: a person "Talk (Space)"
      (a deer or rat "Attack (C, then Space)"; on a guest, anyone but a
      merchant or trainer "Avatar only")
      (in combat "Attack (Space)", while attacking it "Pause (Space)"); a
      chest "Open (Space)", a bag on the floor "Open (Space)  Pick up
      (Shift+Space)"; a stack in a chest "Take (Space)  Split
      (Shift+Space)", a single item there "Take (Space)  Take all
      (Shift+Space)"; a lamp post "Use (Space)"; a sign "Read (Space)"; a
      book "Read (Space)  Take (Shift+Space)"; in the pack a potion "Use
      (Space)  Drop (Shift+Space)", a sword "Ready (Space)  Drop
      (Shift+Space)" or "Put away (Space)  Drop (Shift+Space)", a gem
      "Drop (Space)", food "Use (Space)  Drop some (Shift+Space)";
      Shift+Space asks where with the cursor, Space again drops at your feet. A shop item says "Steal (Space)", and Space asks "Steal?
      Space again". Each matches what Space then does.

## Maps

The world map on U is shelved (see
[shelved/world-map.cc](shelved/world-map.cc)); U does nothing now.

- [x] Game Engine options → "Corner minimap: Yes": a small map at the top
      right follows your view, with player dots (2026-10-18; the dots were
      then halved, to 2x2 with a black edge).
- [x] The minimap's smaller dots are still easy to see.
- [x] Dungeon: the minimap hides, and comes back outside.
- [x] The setting is kept after restarting Exult.
- [x] No slowdown with the corner minimap on (walk around a town).

## Losing a companion, and four players (Phase 6, M5)

- [ ] A guest's companion dies in a fight (not just knocked out): everyone sees "<companion> has
      fallen; <name> is now spectating", and that guest's picker opens
      with the free companions.
- [x] The Avatar dismisses a guest's companion in conversation ("leave"):
      after the conversation, "<companion> has left the party; ..." and
      the guest's picker opens.
- [x] A guest's companion is put to sleep: it stays theirs, and they move
      it again when it wakes (2026-10-18, after a fix: the guest had gone
      to spectating).
- [x] A rejoin, or a host load, while it is asleep: it stays theirs.
- [ ] The same for knocked out and paralyzed.
- [x] The host loads a save where a guest's companion isn't in the party:
      "... is not in the party in this save; <name> is now spectating", and
      the picker opens; the other guest keeps its companion.
- [x] Save on the host while guests hold companions, load it in single
      player: every companion follows the Avatar.
- [ ] Four players: host plus three guests, each on its own companion
      (needs three companions in the party). Third guest:

      ```bash
      ./exult --bg --nocrc -c .friend-mode-local/guest3.cfg
      ```

      Movement, chat and item use from all three; then close one guest and
      the others keep playing.
- [ ] A fifth window joins when every companion has a player: it can join
      to spectate (up to 4 spectators), and chat from it shows as
      "Name: text".

## Scripted events

Story scenes and other scripts run on the host only; guests watch. Try
them with two guests on companions.

- [ ] A script egg the Avatar steps on starts a scene: both guests get the
      conversation bar and the mirrored text and portraits; neither can
      move until it ends.
- [ ] A guest's companion steps on a script, missile-trap or button egg:
      nothing happens on the guest's machine or the host (only monster
      eggs fire for companions).
- [ ] A companion a guest controls speaks in the Avatar's conversation
      (Iolo or Spark interjecting): its portrait and lines show on every
      machine, and the guest gets it back afterwards.
- [ ] A script moves or turns the party (a scene that walks everyone, a
      moongate, the Orb of the Moons, sleeping in a bed): the guests'
      companions go along and the guests get control back where they land.
- [ ] A script that walks a guest's companion (a lever's script walks the
      user there): the guest's moves don't fight it.
- [ ] NPC remarks and barks during scenes show over the right heads on
      both guests.
- [ ] A scene that ends with a companion leaving or dying: see "Losing a
      companion".

## Follow mode and Spectate

- [ ] Guest presses E: the bar shows "Following the Avatar. Move to take
      over." Walk the Avatar a screen away: the companion follows, and the
      leash never beckons it.
- [ ] Turn on combat mode near a creature while following: the companion
      fights with the party.
- [ ] The guest walks (or presses E again): the bar goes and the companion
      is the guest's again, where it stood.
- [ ] While one guest follows, the other guest's J picker doesn't offer
      that companion.
- [ ] E does nothing (red X) while watching or during a host conversation;
      typing "e" in the journal or chat still works.
- [ ] J → Spectate: everyone sees "<name> is now spectating; <companion>
      rejoins the party"; the guest gets the spectating bar, and J again
      offers that companion.

## Pauses in co-op

Built 2026-10-20, untested. Only the host pauses the game.

- [ ] Host and guest: open a backpack or paperdoll during a fight: the
      world keeps going on both screens (with "Gumps pause game" on or
      off). Game Engine options shows that line as "Gumps pause game (not
      in co-op):"; in single player it works as before.
- [ ] Guest presses Escape during a fight: its companion follows the
      Avatar and fights (the host's log: "follows the Avatar"); closing
      the menu hands it back where it stands ("takes over again"), with no
      "Following" bar. A guest already following (Y) stays following.
- [ ] Co-op, on the host and on a guest: while one aims a crosshair (a drop by
      Space and by the item menu, a spell, an item asking for a target, an order)
      or has a short list open (item menu, Orders, how many), the others carry on
      with no message and the world moves; a conversation that starts takes the
      crosshair away. A guest's join waits only until a script's cursor ends. A
      scripted spell's cursor is the one to watch for trouble: from the spell
      bar, a second click on the bar under its crosshair does nothing (one cast,
      one payment of mana, and the world keeps moving).
- [ ] On a pad, switching combat on or off says "Combat Mode" or "Peaceful Mode" at
      the top, however it switched (the button, or a fight starting); a mode line
      replaces the last one. With the mouse and keyboard, no line.
- [ ] Combat pause does nothing in co-op, on the host too. In single player, with
      it on in the options and nothing picked, Space pauses and resumes; with a
      pick, Space attacks it; once paused, Space always resumes. Opening to co-op
      while combat is paused resumes it.
- [ ] The host's Escape menu still pauses everyone, with the bar on guests.

## Class System (protocol 32)

Built 2026-10-20 without a test run (the user was away); played and tuned
since in the 2026-10-22 and 10-23 rounds (their own sections below), but
these boxes were never ticked. Turn it on first: Game menu → Class System → Enable: Yes on
the host. (The 5-second cooldowns for quick rounds,
`config/friend/class/short_cooldowns`, were removed for release on
2026-10-26; the F8 / F9 test keys need a build with `-DFRIEND_TEST_KEYS`.)
The host's log says "Friend Class: Jaana uses Restoration on 3 targets
(+24 health)" for every skill used.

Options page:

- [ ] Game menu shows Class System under Target System. With Enable: No
      the other lines hide; Yes shows them.
- [ ] Skill bar: each of the five places (above the status bar, bottom
      left and right, top left and right) moves the bar there. Above the
      status bar it sits over the party's faces, not on them, with each
      Status Bars setting (Game Display). Top right sits under the corner
      minimap when that is on.
- [ ] The bar's size follows the gumps size setting (UI options), like the
      shortcut bar.
- [ ] On a guest the page shows only Skill bar and Show skill ranges, with
      "The host sets the rest."; the host turning Enable off hides the
      guest's bar.
- [ ] The settings survive a restart (`config/friend/class/...`).

Effect preview:

- [ ] Class System page → Effect preview closes the page and opens a panel
      at the top of the view; the game keeps running.
- [ ] Sprites: < and > play each sprite on your character with "Sprite 16
      (17 of N, 12 frames)"; << and >> step by ten; Play repeats it.
- [ ] Kind → Missiles: each flies from your character to the Q pick, or six
      tiles ahead; Kind → Sounds plays each sound (or says none are
      installed).
- [ ] A guest's preview shows on its own screen; the host's shows on
      guests too (sprites, missiles and sounds are sent).
- [ ] Close removes the panel.

The Avatar's spell bar (host, and single player):

**F9** (2026-10-20) brings a group of companions to the Avatar and into
the party (since 2026-10-23 F9 brings Iolo, Shamino, Dupre, Jaana and Spark,
F8 Sentri, Julia, Katrina and Tseramed, sending the other group away; at
most seven companions), raises companions to level 7 (every skill open) and
the Avatar to level 8 (Time Stop is 8th circle; was 5), and puts a bag with 20 of each reagent in the Avatar's
inventory (U7 only counts what the caster carries), puts every spell in
the Avatar's spellbook (a new book in that bag if the Avatar has none), and
fills the Avatar's mana (magic raised to 8 if lower). Each spell still
needs the level of its circle (Telekinesis 2, Lightning 4, Time Stop 8), as
in U7.

- [ ] Three slots (2026-10-23), empty in a new game or an older save,
      "Empty" on them in small letters; hovering says "Empty Slot" near the top, "Drag a spell here
      from spellbook" under it; a click or Ctrl+1 says so. Hovering a spell
      or skill: its name, then "Use Spell (Ctrl+1)" / "Use Skill (Ctrl+1)";
      no tooltip box over the bar.
- [ ] Drag a spell from the open spellbook: its picture follows the mouse;
      dropped on a slot, the slot shows it ("Lightning on slot 2").
      Dropped anywhere else, nothing changes. A plain click in the book
      still sets the bookmark, a double-click still casts.
- [ ] Drag a slot onto another: they swap. Drag a slot off the bar onto
      the game view: "... taken off the bar", the slot is empty. A plain
      click on a slot still casts.
- [ ] Save, change the bar, load the save: the bar is as saved. A new
      game: empty.
- [ ] A spell with a target (Lightning, Heal, Telekinesis) takes the Q or
      E pick, else the crosshair; one without (Time Stop, Mass Might) just
      casts, pick or not. A peaceful person picked asks first ("... on
      Finnigan? Again"); the party and creatures don't.
- [ ] Greyed with the reason on a click ("You don't know Lightning", "not
      enough mana...", "No spellbook") as the Avatar's book and mana allow.
- [ ] The mouse over a slot shows its name above the bar.
- [ ] Lightning with a Q pick: cast at the pick with no crosshair, mana
      and reagents used as from the book; with no pick, the crosshair.
- [ ] Telekinesis with an E pick (a lever, a chest): used from afar with
      no crosshair; with no E pick the Q pick; with neither, the crosshair
      (no crash: bar clicks run on the next frame, 2026-10-23).
- [ ] Lightning on a creature: combat comes on, and once the cast is over
      the Avatar fights it too (it stood still before, 2026-10-23).
- [ ] Ctrl+1, Ctrl+2, Ctrl+3 use slots 1 to 3, as clicks do; on a guest,
      its companion's skills; with no bar, a red X.
- [ ] Time Stop: no target asked; everyone but the Avatar freezes, as in
      U7. Check what a guest sees (its companion frozen too) and that it
      wears off on both machines.

A guest's skill bar (Iolo, Shamino, Jaana, Dupre or Spark):

- [ ] The bar shows the companion's skills; locked ones are only dimmed
      (no level on them; 2026-10-21), the tooltip says "Locked" under the
      name ("Not Learned" for a spell the Avatar doesn't know), and a click
      says "Battle Hymn: level 6".
- [ ] No bar while spectating or in follow mode (Y); it comes back on
      walking.
- [ ] Switching companions (J) changes the bar; another companion's
      cooldowns are their own.
Skills as changed after testing (2026-10-20, protocol 35), with the later
rounds: bar order is level 1, 4, 7 (was 1, 3, 6, until 2026-10-22);
cooldowns mostly 30, 60 and 90 seconds. Party buffs reach the whole party
with no circle since 2026-10-23.

- [ ] Jaana: Greater Heal (1) heals the most hurt in the party fully;
      Restoration (7) with someone hurt heals the whole party by up to 20,
      "Vas Mani Hur" over her, sparkles on each; the slot counts down 90
      and clicking it meanwhile says "Restoration: 42 seconds".
- [ ] Jaana: Restoration with nobody hurt says "Nobody needs healing"
      and starts no cooldown.
- [ ] Iolo: Song of Peace (1) puts hostiles in the circle to sleep for
      about 5 seconds (some resist), music notes on Iolo and on each; the
      party stays awake. Song of Warding (4) gives the whole party
      protection (U7's protection flag; the blue badge). Battle Hymn (7): the party
      hits harder for 30 seconds.
- [ ] Shamino: Vanish (1) makes him invisible, on the guest who plays him
      too. Aimed Shot (4) at the pick. Volley (7) with a bow and arrows
      shoots at up to three hostiles, an arrow each; without a bow: "Shamino
      needs a bow, crossbow or sling readied".
- [ ] Spark: Stun Shot fires a stone; the target stops for about 3
      seconds, or "*resisted*". Dirty Trick (7): "*throws mud*", hostiles
      within 12 show "*confused*" (or "*resisted*") and a red down arrow,
      and don't attack for 3 seconds; then they fight again.
- [ ] Dupre: Lay on Hands (1) heals the most hurt in the party by 25. Shield
      Ally (4) with a shield readied: the ally a foe is on within 6
      gets a blue shield; for 15 seconds melee blows on that ally land on
      Dupre ("*shields*" over him) while he is within 6 tiles; without a
      shield: "Dupre needs a shield readied". Played by the Class AI, he
      walks back to his ward when he strays.
- [ ] The circle shows on every machine while the mouse is on a shown
      skill and for 2 seconds after it is used; Stun Shot and Volley show
      none. "Show skill ranges: No" hides them on that machine.
- [ ] Sentri: Riposte, then let a foe swing at him: every miss is answered
      with a strike that always hits ("*ripostes*", a sword sprite on the
      foe) for 10 seconds. Master's Strike (4) on an armoured foe does more
      than his normal hits. Blade Dance (7): he darts beside each foe within
      6 in turn (a poof where he was) and strikes each; on a guest too.
- [ ] Tseramed with a bow: Sleep Arrow puts the target to sleep as the
      arrow lands; Crippling Shot makes it attack less often for 10 seconds;
      Hunter's Mark (level 7, 90 s): party hits on it do more (compare
      "combat shows hits" numbers).
- [ ] Julia: Set Trap (1) leaves a red circle 2 tiles round at her feet for
      5 seconds; hostiles in it lose 3 health a second, the party none.
      Quick Fix (4) on the weakest in the party (fewer hits get through for 30
      seconds); Flashbang (7): a keg flies to the pick and hostiles near it
      stop for 2.5 seconds.
- [ ] Katrina: Summon Dogs (1): two sheepdogs; Summon Wolf (4): a wolf;
      Summon Bee (7): a giant bee. Each fights for 30 seconds, then
      vanishes with a poof (guests see it too). The Class AI calls one
      creature at a time, the strongest ready first.
- [ ] Reactions over foes, emote-style, on every machine: *stunned*
      (Stun Shot), *asleep* (Sleep Arrow), *drowsy* (Song of Peace),
      *confused* (Dirty Trick), *dazed* (Flashbang), *crippled* (Crippling
      Shot), *marked* (Hunter's Mark), *enraged* (Challenge), *resisted*
      when a roll fails; *ripostes* over Sentri, *shields* over Dupre.
- [ ] Dupre at level 7: Challenge turns hostiles in the circle on him;
      for 6 seconds they keep coming back to him.

Class AI (companions nobody plays, host):

- [ ] Single player, Class System on, Jaana in the party: someone below
      half health nearby, and she uses Greater Heal by herself; someone
      poisoned (level 4+), Mass Cure; two below half (level 7),
      Restoration.
- [ ] Iolo sings Song of Warding when two or more hostiles are near in a
      fight; Shamino volleys at two or more.
- [ ] A guest's companion never uses skills by itself, but does in follow
      mode.
- [ ] Class AI: No on the page: nobody uses skills by themselves.
- [ ] Cooldowns: the first skill 30 s, the second 60 s, the third 90 s;
      except Crippling Shot 30, Flashbang 60, Summon Dogs 60.
- [ ] Open the game menu during a fight: cooldown numbers, buffs and
      Julia's caltrops stop counting until it closes; the same during a
      conversation.
- [ ] A guest Q-picks a wolf that the companion isn't fighting, then Stun
      Shot: the picked wolf is stunned.
- [ ] During a host conversation the guest's bar is greyed; a click says
      "Wait for the Avatar".
- [ ] Save (or let the autosave run) while a foe is stunned and the
      sheepdogs are out: the dogs leave with a poof, the foe stays stunned
      only its few seconds; load that save: no dog, nobody stuck asleep.
- [ ] Status icons under people, on every machine: a green up arrow
      (Battle Hymn), a blue shield (Quick Fix, Shield Ally, Riposte,
      protection), a red down arrow (Crippling Shot, Hunter's Mark, Dirty
      Trick); gone
      when it ends.
- [ ] Battle Hymn: health goes up by 3 and back down when it ends.
- [ ] The Class System page has no "Require class items" line.
- [ ] After the first test (2026-10-20): the bar's slots are square buttons
      with names; Left side and Right side make a column; corners are
      flush. Hovering a slot shows a black tooltip next to it (name, what
      it does, why not), gone as soon as the mouse leaves.
- [ ] A guest's skill on a rabbit or deer fires at once, turns combat on
      and keeps attacking it; on a townsperson it asks "Click again" first.
- [ ] A guest's Space or double-click on a townsperson in combat mode:
      "Attack Finnigan? Again to attack"; again within 3 seconds attacks.
      Guards come as they would for the Avatar.
- [ ] Fire Blast with a hostile pick out of combat: combat mode comes on
      and it casts; on a peaceful pick out of combat: "Fire Blast on Deer?
      Click again", a second click casts; in combat mode it casts at once.
      A guest's offensive skill on a peaceful pick: "The Avatar must do
      this".
- [ ] The companion picker shows no status icons or circles.
- [ ] The chat line is at the very bottom; the "Following" bar and the chat
      log sit above the faces and the bar.
- [ ] No targeting range circle; Q (or E) with nothing in range says "No
      target in range".
- [ ] Shamino or Iolo with a bow or crossbow: a foe closing to melee makes
      them step back about 4 tiles ("keeps its distance" in the host's
      log), then shoot; never more than 12 tiles from the Avatar.
- [ ] Jaana: two companions below half, the worst far off: she uses
      Restoration, which reaches the whole party (since 2026-10-23 she no
      longer needs to walk into range); a foe beside her sends her back to
      the party ("falls back").
- [ ] Dupre and the others close in as before.
- [ ] A guest's companion is never moved by this; in follow mode it is.

## Leading a companion, step 1 (host and single player)

Built 2026-10-21, not tested yet. See [leading a
companion](leading-companions.md). The party doesn't follow the companion
you lead yet (step 2); it stands where it was.

- [ ] Shift+Tab leads the first companion in the party: the camera follows
      it, "Leading Shamino" near the top, WASD or the mouse walk it. Again:
      the next one, then "Leading the Avatar" after the last.
- [ ] Skipped by Shift+Tab: a guest's companion, and anyone asleep,
      paralyzed or dead.
- [ ] Shift+click on a face in the status bars leads that one (the
      Avatar's face: back to the Avatar); a plain click still shows the
      name, a double-click the paperdoll. A guest's companion: "Iolo is
      another player's".
- [ ] With the Class System on, the skill bar is the led companion's
      (icons), and its skills work from the host: Julia's Set Trap,
      Shamino's Volley at the Q pick. Back on the Avatar, the spell bar.
- [ ] The led companion never uses skills by itself (the Class AI leaves
      it alone); the others still do.
- [ ] Combat mode, Q a wolf: the led companion attacks it (not the
      Avatar); walking stops the attack, Space takes it up again; clearing
      the target stops it; the Avatar and the others fight as U7 does.
- [ ] Double-click in combat mode on a foe: the led companion attacks it.
      On a townsperson (Space or double-click): "Attack Finnigan? Again to
      attack"; again within a few seconds attacks; guards come as usual.
- [ ] Doors, shutters, lamps, levers (the companion walks to the lever, not
      the Avatar), food, potions, keys, lockpicks, books and signs work as
      for a guest; a locked door or chest says "Locked"; other people and
      story objects say "The Avatar must do this".
- [ ] A merchant or trainer talks to the led companion, as to a guest's:
      its portrait, only the shop's answers, the purchase in its pack and
      the gold from the party, training only for it, spells "The Avatar
      must do this". Afterwards the merchant hasn't "met" the Avatar if it
      hadn't, and no story flag changed (the Avatar talking to them after
      gets the usual first meeting).
- [ ] The leash: past 20 tiles from the Avatar "Straying from the Avatar"
      and an arrow back to it; at 32 it won't go further ("You must return
      to the Avatar"); walking back is always allowed.
- [ ] Shift+Tab during combat mode: the companion left goes back into the
      fight.
- [ ] Saving while leading keeps the lead (step 4; it used to hand control
      back); the save loads with everyone following.
- [ ] Co-op: a guest's picker doesn't offer the companion the host leads.

Step 2, the party follows (built 2026-10-21, not tested yet):

- [ ] Leading Shamino, walk: the Avatar and the rest follow him in the same
      formation as when the Avatar leads (the Avatar in Shamino's place);
      they stop when he stops.
- [ ] Through a door, up and down stairs, into and out of a building: roofs
      show for Shamino (the camera), not for where the Avatar is.
- [ ] Walk off fast and far: whoever falls a screen and a half behind
      (the Avatar too) is brought near.
- [ ] Combat mode: the Avatar and the rest fight as U7's party does; after
      combat they follow Shamino again.
- [ ] Shift+Tab to another companion: everyone, the last one led
      included, follows the new one; Shift+Tab back to the Avatar: they
      follow the Avatar again, in formation.
- [ ] A moongate or scripted move of the party while leading: the led
      companion goes too.
- [ ] Eggs: a scripted scene in a room plays when the Avatar arrives, not
      when Shamino does.
- [ ] Co-op: a guest in follow mode (Y) follows Shamino too.

Step 3, Y holds the party (built 2026-10-21, not tested yet):

- [ ] Leading Shamino, Y: "The party holds"; the Avatar and the rest stay
      where they are while he walks off (to the leash's 32 tiles from the
      Avatar). Y again: "The party follows", and they come.
- [ ] On the Avatar, Y: the companions hold while the Avatar walks.
- [ ] Held, a wolf attacks one of them: it strikes back without moving;
      combat mode on: the held strike any hostile in reach (Shamino with
      his bow from where he stands), and none walks off to chase.
- [ ] Shift+Tab during a hold: the one now led walks; the one left stays.
      Y after: everyone follows the one led, nobody stays stuck.
- [ ] Save during a hold, load: everyone follows (not stuck waiting).
- [ ] Take stairs or a teleporter to another map during a hold: the hold
      ends and the party comes along.
- [ ] Co-op: a guest playing a companion isn't held; one in follow mode is.

Step 4, co-op and the edges (built 2026-10-21, not tested yet):

- [ ] Leading Shamino in co-op, the 5-minute autosave and a guest joining
      (its world download) don't take the lead away.
- [ ] Leading Shamino, someone speaks to the Avatar (a guard, a scene), or
      the Avatar's conversation starts some other way: the Avatar takes
      over ("Leading the Avatar"); when it ends, "Leading Shamino" again.
      Shamino's own talk with a merchant doesn't do this.
- [ ] The led companion knocked out: "Shamino is out of the fight; leading
      the Avatar"; killed: "has fallen"; dismissed: "has left the party".
- [ ] Ctrl+F cycles as Shift+Tab does.
- [ ] Leading Shamino, drag something not the party's from a shop counter
      with someone watching: the warnings and guards come for Shamino (the
      witness looks at him, not the Avatar).
- [ ] Leading Shamino during a hold, he's knocked out: "out of the fight",
      the Avatar is played, and Shamino stays held; Y: he follows with the
      rest once he's up.
- [ ] On a guest, Tab (the player list): the host's row shows Shamino while
      the host leads him; the guest's minimap dot for the host is on him.
      A guest playing Sentri shows as "Sentri", not "fighter".

Status marks and windows (2026-10-21): the range circles and the target
arrow are drawn under backpacks and paperdolls. (The status icons under
people moved to the status bar on 2026-10-22.)

- [ ] Open a backpack over Iolo after Song of Warding: the arrow on a
      creature behind it doesn't show through the backpack.

## Feedback round, batch A (2026-10-22)

Levels, Iolo's order, Sentri's lunge, smaller icons, and the 5-second wait
after any skill. See [the feedback round](feedback-2026-10-22.md). Built,
not tested. Class System on, no short cooldowns (they don't change the
5-second wait).

- [ ] A fresh Black Gate start (Iolo and the Avatar at level 3): Iolo's
      bar has Song of Peace first and usable; Song of Warding says "Not
      yet: level 4"; Battle Hymn "level 7".
- [ ] Iolo's first two icons match their names (the peace picture on Song
      of Peace) in both icon styles.
- [ ] F9: every companion reaches level 7 and all three skills open.
- [ ] Skill icons look smaller (36 pixels) and the bar's spacing and
      tooltips still line up, in each bar position.
- [ ] Sentri, Master's Strike on a pick 2 to 4 tiles off: he darts beside
      it (a puff where he stood) and strikes. Beyond 4: "out of range (4
      tiles)". With no weapon: "Needs a weapon in hand".
- [ ] Sentri fighting under the Class AI uses Master's Strike instead of
      never getting close enough.
- [ ] Use any skill: every slot on the bar counts down from 5, and the
      tooltip says "All skills: N seconds". After 5 seconds the others are
      usable; the used one keeps its own cooldown.
- [ ] On a guest the same countdown shows after its own skill.
- [ ] The Class AI with F9's level 7 party against a wave: no companion
      fires two skills within 5 seconds (host log, "Friend Class: ...
      uses").

## Feedback round, batch B (2026-10-22)

Badges on the status bar, the arrow over windows, empty sprites. Built,
not tested.

- [ ] Battle Hymn: a green up arrow on each affected face in the status
      bar, after U7's own badges; nothing under the people in the world.
      It goes when the hymn ends.
- [ ] Quick Fix (armour) or Shield Ally: a blue shield on the face.
      Song of Warding: only U7's protected badge, no second shield.
- [ ] Hunter's Mark, Crippling Shot, Dirty Trick, Stun Shot on a foe:
      "*marked*", "*crippled*", "*confused*", "*stunned*" over it, and no
      picture under it.
- [ ] Two marks on one face (Battle Hymn and Quick Fix) sit side by side,
      not on top of each other, and don't spill off the face.
- [ ] On a guest the same badges show on the faces.
- [ ] E into an open chest: the green arrow shows on the item inside the
      window. Close it, E on the map: the arrow is under an open backpack
      again.
- [ ] A book open over the chest still covers the arrow.
- [ ] Effect preview: step to sprite 20: "Sprite 20 is empty", no crash;
      25 the same; step through every sprite to the end without a crash.

## Feedback round, batches C and D (2026-10-22)

Space, Shift+Space and Alt+Space; running (Caps Lock then, R since
2026-10-23); the window icons; the hold button; the options moved to Game
Display. Tested on the host 2026-10-22 (the feedback round says so), boxes
not ticked. The rules
are in [the feedback round](feedback-2026-10-22.md), C1.

Space and its hint line (the second line under "Targeting ..."):

- [ ] E to a book lying on a table: "Read (Space)  Take (Shift+Space)";
      Space reads it, Shift+Space takes it.
- [ ] The bucket and the gavel on the map: Space uses them, Shift+Space
      takes them (the hint says so).
- [ ] Gold coins on the map: Space takes them (no coin toss).
- [ ] In a chest with a stack of arrows: Space takes the whole stack,
      Shift+Space takes everything in the chest, Alt+Space asks how many.
      The hint reads "Take (Space)  Take all (Shift+Space)  Split
      (Alt+Space)".
- [ ] A book in a chest: Space takes it (doesn't read it); Shift+Space
      takes everything.
- [ ] A chest that isn't yours: Shift+Space asks "Not all yours" once,
      again takes everything (and the theft rules apply).
- [ ] In one's own pack: Space uses or readies; on a gem, Space asks to
      drop; Shift+Space asks where with the cursor; Alt+Space on a stack asks how many
      to drop.
- [ ] Option (Alt)+Space on the Mac works the same.

Walking:

- [ ] WASD and the arrow keys walk at the second fastest speed. R:
      "Running", and they run; R again: "Walking" (Caps Lock until
      2026-10-23). In combat they walk at combat speed either way.
- [ ] Shift+arrows still walk slowly (Exult's own).
- [ ] With WASD on, Shift+S does nothing (no Save/Restore); Ctrl+S still
      quicksaves; Shift+W still shows the watch.
- [ ] A guest running (R) doesn't stutter or get pulled back.

Windows:

- [ ] A backpack: a small Sort icon under the checkmark, no take-all.
- [ ] A chest, a crate, a body, a bag on the ground: Sort and Take all
      icons side by side. Take all empties it into the pack ("Took 5
      things"); one not yours asks "click again".
- [ ] Sort on a chest lays it out by kind, as a backpack.
- [ ] A bag inside a chest: both icons. A bag inside a backpack: Sort only.
- [ ] Shift+C sorts the newest open container, a chest too.
- [ ] A guest: Take all moves the items through the host; sorting a chest
      on host and guest at once just leaves whichever came last.

The hold button:

- [ ] Host with companions: "Hold" under the minimap (minimap on) or in
      the top-right corner (minimap off). Hover: "The party holds where it
      stands" and "Shortcut: Y" near the top. Click: the party holds, and
      the button reads "Follow"; click again, they follow.
- [ ] Y and the button stay in step (Y, then the button reads "Follow").
- [ ] Clicking the button doesn't also walk or pick anything under it.
- [ ] No companions in the party: no button.
- [ ] A guest with a companion: "Follow" (follow the Avatar), then "Take
      over". A spectating guest: no button.
- [ ] Skill bar set to top right: it sits under the minimap and the
      button, with Small and with Large.

Options:

- [ ] Game Engine no longer lists Enemy health bars or Corner minimap.
- [ ] Game Display lists both at the end; with the minimap Yes a "Minimap
      size" row shows (Small, Large); No hides it. OK keeps them, and they
      survive a restart.
- [ ] Large: the minimap is half as big again, the dots in the right
      places, the button under it.

## Feedback round, batch E (2026-10-22)

Built, not tested. Target System → decor on for the pool.

- [ ] A guest double-clicks a bucket (in its pack or on the ground): the
      script runs on the host for the companion (it walks if it needs to);
      fills at a well or trough, empties.
- [ ] A guest double-clicks the gavel (a desk item): crosshair; on a
      person in reach "Hey, that hurt!"; out of reach the host refuses
      (host log "target out of reach"). Other desk items (inkwell, quill)
      still say "The Avatar must do this".
- [ ] A guest at a pool of water (a fountain in Britain): E offers it,
      the hint says "Drink (Space)", Space: the companion drinks, and the
      effect (if the pool has one) lands on the companion, not the Avatar.
- [ ] The host leading Shamino: the same three work for him; Space at the
      pool makes Shamino drink without a crosshair; food from his pack
      feeds him.
- [ ] Leading a companion: a merchant talks to the companion ("buy"
      works with the party's gold); another person says "The Avatar must
      do this".
- [ ] The Sort and Take all icons sit a little lower, clear of the
      checkmark.
- [ ] The hold button fits "Follow" and, on a guest, "Take over".
- [ ] Skill icons are 24 pixels; tooltips and the bar's spacing still
      line up in every bar position, in both icon styles.

## Feedback round, batch F (2026-10-22)

Conversation choices by key. Built, not tested.

- [ ] Host, talking to anyone: E highlights the first choice in white;
      E again the next, round the end; Shift+E back. Space picks it.
- [ ] Space before any E does nothing; 1-9 and clicks still pick.
- [ ] Each new set of choices starts with nothing highlighted.
- [ ] A long list (Lord British): E steps through all of them.
- [ ] With the chat line open, E and Space type into it.
- [ ] A guest during the Avatar's conversation: E highlights on the
      guest's screen only; Space suggests it (its colour on every screen,
      "Marc suggests: ..." in the log), as a click does.
- [ ] A guest at a merchant: E and Space pick its own choices.

## Feedback round, after E and F (2026-10-22)

Built, not tested.

- [ ] A guest uses the bucket: a crosshair first (pick the well or
      trough); its companion walks and fills it, not the Avatar, and the
      host gets no crosshair. Again on someone: empties it on them.
- [ ] Leading Iolo, the bucket from his pack: crosshair, click the well:
      Iolo walks and fills it, and you stay leading Iolo.
- [ ] Leading Iolo, a story scene that takes him over still hands control
      back to the Avatar.
- [ ] The Avatar's own bucket, food and doors still work as before when
      nobody is led.
- [ ] A guest's gavel on a person a few tiles off: "Hey, that hurt!" over
      them on both screens. Beyond 8 tiles: refused (host log).
- [ ] A guest presses Shift+Tab: switches to the next free companion
      ("Marc switches to Shamino"); skips the Avatar, the other guest's and
      the one the host leads; with none free, "No other companion is free".
      A spectating guest takes the first free one.
- [ ] Status bar faces: a dot in the host's colour on the Avatar (or on
      the companion the host leads), and in each guest's colour on its
      companion, on host and guests alike; it moves when someone switches.
      None in single player.
- [ ] Minimap on, talk to someone: the conversation draws over the
      minimap and the hold button. A backpack over the minimap covers it.
- [ ] Standing outside a shop: Q doesn't offer the shopkeeper inside; walk
      in, Q offers them. From inside, Q doesn't offer people out in the
      street under another roof, but does offer those in the open.
- [ ] Pick someone outside, they walk indoors: Space says "Can't see ...".
- [ ] E outside doesn't offer a chest inside a building.
- [ ] In a dungeon Q still offers everyone on screen.

## Feedback round 2026-10-23, batch G

- [x] Guest: the button under the minimap reads "Follow", then "Stop"
      (whole word); hovering says "Take over your companion", "Shortcut: Y".
- [x] Open a chest with items in two or three loose rows: E goes left to
      right along the top row first, then the next row; Shift+E backwards.
- [x] With your backpack open and its item picked, open a chest: the next E
      starts at the chest's top left, not in the backpack.
- [x] E to a chest on the map, Space: the window opens with its top left
      item picked; Shift+Space takes everything.
- [x] Space on an empty chest or body: "Empty", no pick.
- [x] Space on a locked chest: no window, the chest stays picked.
- [x] A guest opening a chest with Space: the first item is picked too.
- [x] Q a person, Escape: "No target", no menu. Escape again: the game
      menu (or the windows close first, if any are open).
- [x] In combat, attacking a Q pick, Escape: the attack stops.
- [x] E an item in a window, Escape: the pick clears and the window
      closes in one press.
- [x] While chatting, Escape still only cancels the chat line.
- [x] Guest: Shift+click a free companion's face: you play it now.
- [x] Guest: Shift+click another player's companion: "<name> is another
      player's"; the one the host leads or one held: "<name> isn't free".
- [x] Guest: Shift+click your own face or the Avatar's: nothing happens.
- [x] Host: Shift+click on a face still leads that companion.

## Feedback round 2026-10-23, batch H

- [x] R: "Running", keys (WASD and arrows) run; R again: "Walking".
- [x] Quit and start again: running or walking is as you left it.
- [x] Caps Lock no longer changes the speed; chat with it off types
      lower case.
- [x] R while chatting types an r, nothing else.
- [x] Shift+R changes the status bar style (R used to).
- [x] Guest: R works the same, and running keeps up with the host.
- [x] Status bar in its side columns (Shift+R until the faces are down
      both sides), skill bar on the left (Class System page): the bar sits
      just inside the faces, not on them. The same on the right.
- [x] The other status bar styles: the left and right bars are back at
      the edge.
- [x] Out of combat, Q a rabbit or deer: the hint says "Attack (C, then
      Space)"; Space does nothing (no "The Avatar must do this"), on the
      host and on a guest.
- [x] Guest, out of combat: Q a rabbit, C, Space: the companion attacks.
- [x] Guest, out of combat: Q a townsperson, Space: "The Avatar must do
      this" still; a merchant still talks.

## Feedback round 2026-10-23, batch I

- [x] F9: Iolo, Shamino, Dupre, Jaana and Spark join and stand by the
      Avatar, at level 7; "Companions gathered (n joined)".
- [x] F8: those five leave the party and wait where they stand; Sentri,
      Julia, Katrina and Tseramed join (Tseramed too).
- [x] F9 again: back to the first group; the second waits where it stands.
- [x] Never more than seven companions in the party (the status bar).
- [x] With a guest playing Iolo, F8: Iolo stays in the party and the
      guest keeps control (no tug of war with the follow AI); Iolo still
      gets level 7 and his crossbow. The same for F9 with a guest on
      Sentri.
- [x] Leading a companion (Shift+Tab) from the other group, F8 or F9:
      it stays, and stays led.
- [x] On a guest, F8 and F9 do nothing.

## Skill changes 2026-10-23: bow range, Jaana's words

- [x] Shamino's Aimed Shot on a pick about 22 tiles off (past the bow's
      own 20): the arrow flies and can hit; past 24: "out of range (24
      tiles)".
- [x] Shamino's Volley picks hostiles up to 24 tiles off.
- [x] Tseramed's Sleep Arrow and Crippling Shot reach 24; Hunter's Mark
      marks a pick 24 off.
- [x] Spark's Stun Shot still stops at 16.
- [x] Ordinary bow shots (no skill) still stop at the bow's 20.
- [x] Jaana says "Vas Mani" for Greater Heal, "Vas Mani Hur" for
      Restoration and "In Vas Mani" for Mending Circle, over her head and
      in the chat log, on host and guest.
- [x] Her second skill is named Restoration on the bar and in its tooltip.

## Skill changes 2026-10-23, second round: reach and choosing

- [x] Jaana's bar: Greater Heal, Mass Cure, Restoration (names and
      tooltips); she says "Vas Mani", "Vas An Nox", "Vas Mani Hur".
- [x] Mass Cure cures a poisoned companion across the screen; Restoration
      heals everyone hurt, however far; neither shows a circle.
- [x] Song of Warding and Battle Hymn reach the whole party, no circle.
- [x] Greater Heal, Lay on Hands, Quick Fix: no crosshair; the most hurt
      (Quick Fix: the weakest) in the whole party, however far.
- [x] Host out of combat, Q on a party member, then Greater Heal: that one
      is healed; at full health: "<name> isn't hurt".
- [x] Shield Ally: no crosshair; the ally within 6 a foe is on is shielded
      (badge), and blows on them land on Dupre while he is within 6 tiles.
- [x] No Q pick: Aimed Shot, Stun Shot, Sleep Arrow, Master's Strike show
      the crosshair; click a hostile: the skill lands on it; a party member:
      "Not a foe"; the ground: "No target"; Escape: nothing used.
- [x] With a Q pick: no crosshair, as before.
- [x] Class System page: "Skills on a foe: Ask" (default). Set Auto: with
      no Q pick, Aimed Shot or Stun Shot lands on the companion's foe or
      the nearest hostile, no crosshair; with none in range, "No hostile in
      range". Kept after a restart; a guest's own setting.
- [x] Hunter's Mark with Auto (and the Class AI): with Shift+F8's rat and
      a troll in range, the troll is marked. The same for Sleep Arrow,
      Crippling Shot and Master's Strike (within 4).
- [x] Flashbang with Auto: thrown at the foe with the most hostiles within
      5 of it, not the nearest lone one.
- [x] Shift+F9: two trolls, two headless and two skeletons appear north-east
      of the Avatar, hostile; "Test creatures placed". Shift+F8: a rat, a
      wolf and a rabbit.
- [x] Song of Peace, Volley, Challenge still use their ranges; circles
      only for Song of Peace, Dirty Trick, Challenge and Set Trap.
- [x] All of the above on a guest, and for a companion the host leads.
- [x] The Class AI (nobody playing Jaana or Dupre) still heals the most
      hurt and shields on its own.

## Vehicles (protocol 39, 2026-11-01)

Ships, carts and the flying carpet. Desktop host and desktop guest passed
2026-11-01; still to try with a browser guest (`web/build.sh`, then
`web/serve.sh`) and over the internet. On the host, **Alt+F8** (Option+fn+F8
on a Mac) opens a menu of vehicles: the ship (with its deed), the carriage
(with its title) or the magic carpet.

- [ ] Host: E finds each vehicle once (not every piece of the carpet or
      cart), and Space says Fly/Land, Set Sail/Furl Sails, Lower/Raise
      Gangplank, Drive/Stop to match. Guests aren't offered them.
- [ ] A ride sets off: the guest gets the Follow bar, and its companion
      rides in its seat.
- [ ] Guest's screen during the ride: the vehicle and riders move
      together, the view keeps the guest's companion on screen, and the
      ship stays whole (it lies across a chunk border at Britain).
- [ ] Stop, then walk on the guest: the companion is the guest's again,
      and the Avatar walking away doesn't pull it along. After the carpet
      lands, the host's log may say "was set to follow; waits for them
      again" (the landing script); that's expected.
- [ ] Browser guest: the same ride, with the tab in front. Then switch tabs
      for a few seconds mid-ride and back: the guest catches up (vehicle,
      riders and view) without half a ship or a stuck companion.
- [ ] Over the internet: the ride stays smooth for a guest some distance
      away (one step message per frame while the vehicle moves).

## Feedback round 2026-11-08 (protocol 40)

See [feedback-2026-11-08.md](feedback-2026-11-08.md).

- [ ] **Pocketwatch on a guest:** double-click, the W key or the controller
      ring's Watch: the time shows over the guest's companion (over the pack
      window when it is open), on the guest only. W and the ring use a watch
      anyone in the party carries (Shamino's). The host's watch and abacus
      show only on the host.
- [ ] **Spell bar after Journey Onward:** put spells on the bar, save, quit,
      Journey Onward: the bar has them (as after Load).
- [ ] **Strength tester (Britain's fair) on a guest:** Space or a
      double-click: the guest's companion walks there and swings; the host
      sees it; the prize goes to the party. Note if the host's open windows
      close (the script closes windows on the machine running it).
- [ ] **Plaques on a guest:** the ones by the strength tester and the sword
      in the stone read on the guest; Lord British's falling plaque still
      says "The Avatar must do this".
- [ ] **Wool and thread:** on the host and a guest, a bale of wool on the
      floor or in the pack: Space says Use, the crosshair asks for the
      spinning wheel (E aims at it), the companion spins; Space on the
      spinning wheel itself uses a bale you carry ("Needs a Bale of Wool"
      without one). The same for a spindle of thread and a loom.
- [ ] **Shears:** on the host and a guest, double-click the shears or Space
      on them in the pack: the crosshair, then cloth (in the pack or within
      reach) becomes bandages. Space on cloth in the pack says "Use Shears"
      ("Needs Shears" without). Shears on the floor: Space says Use (the
      crosshair), Alt+Space takes them; cloth on the floor is taken.
- [ ] **Bread:** on the host and a guest: E finds the flour (kitchen items,
      a sack); Space says Pour Flour, the crosshair asks for a table (E aims
      at the kitchen tables there) and flour lies on it. Fill the bucket at a
      well or trough, use it on the flour (dough), then Space on the dough
      (or on a baking hearth with dough in the pack): bread after a moment,
      seen on both.
- [ ] **Names:** the guest targets a peasant, the Avatar asks the name: the
      guest's label and target now show the name, right away.
- [ ] **NPCs who leave:** free Weston (Lord British), then go to the prison:
      gone on the guest too. The guest's log says "host took NPC ... off the
      map".

## Combat System page (2026-11-09)

- [x] Game menu: Combat System sits under Class System. A fresh config shows
      Battle orders, Enemy tactics, Positional damage and Walking pace Yes,
      Friendly fire No. The Class System page no longer has Enemy tactics,
      and Game Engine no longer has Friendly fire or Positional damage.
- [ ] Battle orders No: in combat the minimap's button stays Hold and Ctrl+C
      / LT + Y do nothing; an order given before turning it off ends.
- [x] Positional damage Yes: *flanked* and *back stab* show (host and guest,
      2026-11-09); No: they don't. Shift+F9's "Unaware trolls" (test-key
      builds) stand facing north: the first blow from behind always lands.
- [ ] Walking pace No: the Avatar moves at U7's slower combat step; Yes:
      walking pace.
- [ ] Guest: the page shows only Walking pace and "The host sets the rest";
      it changes only the guest's own movement.
- [ ] Settings stay after quitting and starting again.

## Leaving

- [ ] Close the guest. Host: "<name> has left; <companion> rejoins the party".
- [ ] Rejoin, then close the host. Guest: "Host disconnected. Exult will
      close." and it exits after about 4 seconds.

## Known gaps to ignore for now

- Theft by guests. (Guests can't give items to other party members; that is
  by design.)
- Stats other than health, food level and status effects (poison, sleep,
  paralysis, charm, curse, protection, might) aren't mirrored to the guest.
- Creature health (Phase 5); a guest's companion fights, but the guest
  doesn't see a creature's health go down.
- Doors whose script swaps to a shape that isn't flagged as a door.
- Sounds for changes made on the other machine.

## Game master's inventories (2026-10-23)

- [ ] Host leading a companion (Shift+Tab): I and Shift+I still open the
      next member's paperdoll or backpack, one per press, as without
      leading; 1-8, Shift+1-8 and double-clicking another member or a bag
      in its pack open them too.
- [ ] Single player: the same as the host.
- [ ] Guest: I and Shift+I open only its companion's; double-clicking
      another member gives the red X.

## Context notice (2026-10-23)

- [ ] One notice at a time near the top: a Q or E pick, the hold button's
      hover and the bar's hover each replace the last, then fade.
- [ ] Hovering a face in the status bar: "Iolo", then "Switch Character
      (Shift+Click)"; the one played now shows only its name; on a guest
      the Avatar too. Another player's: "Iolo (Marc)".
