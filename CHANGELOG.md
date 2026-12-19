# Changelog

What changed in each release of Quest of the Companions, newest first,
written for players. (`ChangeLog`, without the extension, is Exult's own.)

## Versions

Versions are **0.MINOR.PATCH** until the public release, which is 1.0.0:

- **MINOR** follows the roadmap phases (docs/ultima-7-friend-mode.md).
  0.8 is Phase 8, lobby codes and the first release builds; 0.9 is the
  release candidate (packaging, installation instructions, a test with
  three or four players).
- **PATCH** goes up for each release of fixes within a phase.
- The **build** is the number of commits since we branched from Exult
  (`git rev-list --count 58f31e831..HEAD`), so two builds of one version
  can be told apart.

Work that isn't in a release yet is under **Unreleased**, with the version
it's heading for.

This version is ours, kept apart from Exult's (`1.13.1git`, which stays as
upstream has it). It lives in `qotcversion.h` (`QOTC_VERSION`); the build
number is counted when the game is built (`qotcbuild.h`). The game shows
both in `--version` and the version files saved with each game.

## 0.9.4, 2026-12-19 (build 397)

Plays with 0.9.3: a 0.9.3 player can still join a 0.9.4 game, and the
other way round. The fixes work best with everyone on 0.9.4.

### Changed

- Guests play on while the host sorts loot: dragging part of a stack
  ("How many?"), the item menu, and aiming a lock pick from that menu no
  longer stop everyone. Conversations, saving and the main menus still do.
- The light a party carries has a limit. A torch, a fire sword and glowing
  magic armour no longer add up until the floor washes out and hides its
  traps; companions close together share about a torch and a half. Lamps
  and the Light spell are as bright as before.
- Docking reaches twice as far, about 24 tiles from a pier or shore, and
  further along it. The ship picks a spot where the whole width of the
  gangplank lands, and only settles for part of it when there's no such
  spot near.

### Fixed

- Slimes that split, and creatures appearing in dungeons, could end up
  inside the walls, where nobody could reach them. Now they only appear
  where they can walk to. A slime already stuck in an older saved game
  comes out when you fight near it.
- A ship could dock with its gangplank over open water, where a bird was
  flying by: creatures and other boats no longer count as land.
- A guest who joined while the ship was sailing saw nobody walk smoothly,
  and kept walking after letting go of a movement key, until they joined
  again.
- The game could crash while the crew took their seats on a ship.

## 0.9.3, 2026-12-12 (build 390)

Doesn't play with 0.9.2: host and guests need 0.9.3.

### Added

- Selling: merchants who sell weapons, armour or jewelry now have a "sell"
  answer, and buy back what they sell at half their price. Pick from a
  list of what the party carries; anything readied or worn is left out.
  Britain's jeweler still buys gems himself. A guest talking to a
  merchant alone can sell too, from the whole party's packs, as buying
  uses the party's gold.
- Wait: pick yourself as the Avatar and press Shift+Space (the hint shows
  it) to pass 1, 2 or 4 hours, or wait until morning or evening, without
  a bed. Townsfolk move on to where they'd be by then, and everyone is
  told the new time. Not in a fight, with enemies about, or while sailing.
- Docking a ship: sailing within about 12 tiles of a pier or shore, a Dock
  button shows under Hold. It (or Shift+Y, or Shift+Space on the sails)
  furls the sails, brings the ship in where its gangplank lands, and lowers
  the plank. No more inching the ship in to find the one spot that works.

### Fixed

- Guests didn't see fire, poison, sleep and caltrops fields (in caves and
  traps, or cast as spells), though walking through them still hurt.
- A ship's gangplank vanished for guests once the ship set sail.
- Using a key and then clicking the keyring did nothing: the key now goes
  onto the ring, as in the Keyring mod.
- A Ring of Regeneration that crumbled away (a 1 in 100 chance each time
  it heals) went without a word: now every player is told whose it was.
- A guest whose companion carried a lot couldn't merge their own arrows
  or bolts, and readying stopped short (93 arrows, 75 bolts): what they
  already carried was counted twice against their weight limit.
- A guest exploring on their own walked straight through traps that
  spring when someone steps near them (in dungeons: skeletons, liches,
  fire fields): only the Avatar set them off. Now guests do too.
- The eat and feed list showed "bottle" once for every kind of bottle:
  things with the same name now share one line, with the count added up.

## 0.9.2, 2026-12-08 (build 372)

Plays with 0.9.1: a 0.9.1 player can still join a 0.9.2 game, and the
other way round.

### Changed

- **The hint's third key is Ctrl+Space.** The Target System's three keys
  are now always Space, Shift+Space and Ctrl+Space. Ctrl+Space does the
  third action, or opens More when there are more than three. It was
  Option/Alt+Space, which other apps' shortcuts often take, so Give, Split
  or Take seemed to do nothing. Option/Alt+Space still works where it gets
  through.
- **U, if another app takes Ctrl+Space.** U always does what Ctrl+Space
  does. If Ctrl+Space doesn't reach the game (Ctrl pressed alone twice
  with something picked), the hint shows U instead and says so, and it
  remembers.

### Fixed

- Readying armor (swamp boots, a helm) put it in the off hand instead of
  its own spot.
- Food said Use in the hint and the item menu; it says Eat now, and drinks
  Drink.
- A ship steered north and then northwest flipped back and forth between
  facing north and west, and could leave a companion seated beside it. On
  a diagonal course it now keeps the way it faces.
- A ship turned 90 degrees showed the way it came for a frame; with W, A,
  S, D a tapped turn also made the ship jump. Turns are clean now, and a
  tap sails a short way as the arrow keys do.
- Lighting indoors: a shut room beside an open hall was lit like the hall
  until you walked over to it; each room is now open or shut by itself.
- Lighting indoors: a bright strip lay between a building's walls and its
  shadow outside; the ground under the eaves is outdoors now.
- Lighting indoors: halls flickered between daylight and dim as people
  walked through doorways (busiest in Lord British's castle).
- Lighting indoors: a dim hallway lit up when one step brought its
  doorway into view; a way out just off screen counts now.
- Lighting: a strip of sunlit grass lay between a mountain and its
  shadow; the shadow starts at the rock now.
- Lighting: a ship's sail had a hard grey band across it, its upper part
  shading the lower; it hangs flat now and still shades the deck.
- A barrel's Sort and Take all buttons were cut off below it; they sit
  beside its checkmark now.

## 0.9.1, 2026-12-07 (build 360)

Players on 0.9.0 can't join a 0.9.1 game, or the other way round: everyone
needs to update.

### Added

- Translations: all of Quest of the Companions' own text (the co-op menus
  and notices, the Target System, class skills, battle orders, the options
  pages, the Keys and Controller pages, emotes and weather comments) can
  now be translated. A translation puts its own `exultmsg.txt` in the
  game's patch folder; each player sees co-op notices in their own
  language, while names and chat stay as typed. TRANSLATING.md explains
  how, for translators.
- The browser version copies a translation's PATCH folder too, when it sits
  next to the STATIC folder you choose.
- Translated games work better: keyring shops, the glow of magic items and
  moongates, and light through windows no longer depend on the items'
  English names, and the chat and name fields take letters beyond plain
  English.

### Fixed

- The last letter of a notice, a chat line or the Target System's hint was
  sometimes cut off.
- The Lighting page, the Follow/Hold button and the skill bar's empty
  slots make room for longer words.

## 0.9.0, 2026-12-05 (build 345)

### Added

- Shields show in the world: a party member's readied shield is drawn on
  their arm, standing, walking and fighting, in all four directions. Each
  of the six shields has its own picture. Game Display's "Show shields"
  turns them off.
- Shield blocking: a readied shield can block a weapon or arrow from the
  front or side, cutting the hit to a quarter and showing `*block*` over
  the blocker. The better the shield and the more skilled the fighter, the
  more often it blocks; enemies with shields block too. A shield no longer
  adds to armor while blocking is on. The host can turn it off in the
  Combat System menu ("Shield blocking"), and shields are plain armor
  again, as in the original.

### Changed

- Weapons ready only in the weapon hand and shields only in the off hand.
  A weapon in the off hand was never drawn and did nothing in a fight, and
  a shield in the weapon hand left you fighting bare-handed. Dropped on the
  wrong hand, the item goes to the right one if it is free. Torches and
  other held things still go in either hand.
- Readying with the Target System swaps out what is held: a torch or
  shield replaces what the off hand holds, a weapon replaces the one in
  hand (two-handed too), and a two-handed weapon puts away both. Things
  for the hands no longer end up on the belt or back.
- Wands not in hand offer Ready first, and firing once readied. The fire
  and lightning wands and the firedoom staff show their charges in the
  Target System ("lightning wand (12 charges)", "no charges"); with none
  left, combat switches to another weapon, as before.

### Fixed

- A window (such as a paperdoll's backpack) lying over the minimap's
  Follow/Hold button now gets the click, instead of the button.

## 0.8.13, 2026-12-02 (build 330)

### Added

- Party members with a bow pick up the arrows they missed with, and
  those with a crossbow their bolts, when they pass within a few tiles
  after a fight, showing `*picking up arrows*` or `*picking up bolts*`
  over them.
- A crossbow bolt that misses now lands on the ground half the time, as
  arrows do (in the original, every bolt broke).

### Changed

- Jaana's Mass Cure waits in a fight until three in the party are
  poisoned (or the fight is over), unless someone is paralyzed or badly
  hurt, instead of curing the first poisoning and recharging while
  everyone is poisoned again.
- Magic things the party wears or holds glow more: a wand alone gives a
  soft light, a full set of magic armour a little more. Swamp
  boots, the magic rings and the firedoom staff glow too.
- The journal's automatic notes (with Autonotes on) tell the story: about
  250 notes for steps of the quests and 85 for the people who matter, in
  place of code names such as IOLO_BARKED. Notes already in a journal that
  were only a code name are removed.
- Short journal notes share a page: the next note follows on the same page
  when there is room, instead of every note starting a new page.
- The minimap shows mountains in black, not the passages inside them, and
  marks the ways in.
- The journal's pages turn with the controller's shoulder buttons, as the
  spellbook's do.
- Sorting a pack or chest, or moving things around in it, shows the same
  for everyone in a Co-Op game.

### Fixed

- With a controller connected, walking with WASD or the mouse no longer
  stalls now and then: a controller's stick at rest (seen with an 8BitDo
  SN30 Pro) stopped the walk.
- "Steal all" (and "Take all" on things that aren't yours) now asks once
  and takes everything on the second press.
- A guest switching companions no longer fills the screen with "switches
  to" lines: each player's newest switch replaces the last.
- Guests can use kegs and casks.
- A guest can look in another party member's paperdoll or pack but no
  longer drag things out of it (which could make an item vanish on the
  guest's screen).
- Bodies left from saves made before 0.8.10 are cleared when the area
  loads, not only after leaving and coming back.
- Lightning flashes no longer cause a hitch with the lighting on.
- Near buildings, walls and trees, companions close in around the leader
  instead of running round (or in through a door) to keep their places
  in the formation.
- Walking with the controller starts at once, instead of a slow first
  step.
- A guest readying arrows or bolts while already wearing some no longer
  crashes: the two stacks are joined and readied together.
- Leading a companion, the Avatar keeps its place in the formation instead
  of wandering off after the leader and falling far behind.
- On a guest following the party over the internet, the view keeps up
  with a long straight walk instead of slowly letting the party drift off
  the screen.
- Magic things inside a building (worn or lying there) no longer glow on
  its roof when you are outside, and magic things lying about glow more
  softly.
- A rainstorm or snowstorm left behind stops with its clouds, rain and
  lightning: before, the rain went on while the game counted the weather
  as clear, so a companion praised the beautiful weather in the rain and
  co-op guests saw clear skies. A guest whose weather has wandered from
  the host's goes back to the host's.
- Companions no longer remark on the weather indoors or in dungeons.
- Companions, and a guest's companion, finish a knocked-out foe instead
  of standing by it: a guest no longer has to attack it again. (The
  Avatar still doesn't strike the helpless unless you pick the foe.)
- Guests can use archery targets (a companion says they're for the
  trainers), instead of "The Avatar must do this".

## 0.8.12, 2026-11-28 (build 310)

### Added

- A keyring, from the Keyring mod, for sale wherever lockpicks are sold
  (Budo, Dell, Greg and Jehanne), 20 gold. Drop a key on it and the key
  goes on the ring, or choose "Add to keyring" on a key; "Add keys" in
  the keyring's menu collects every key the party carries, and "Remove
  keys" puts them back in the pack. The keys belong to the party, not to
  one keyring: a lost keyring is bought again with every key still on it. Keys on the ring
  open doors and chests like keys in a pack (K, the Target System, or
  double-click the keyring). Inn keys and Alagner's key stay off it.

### Changed

- The party walks in the original game's formations: one shape for each
  number of companions, instead of a triangle that grew wider with every
  companion. Walking diagonally, the formation keeps its facing and slides
  along rather than swinging from side to side.
- Torches burn twice as long.
- At night, walking toward or away from lamps and torches, the light fades
  softly instead of jumping in three steps.

### Fixed

- In co-op, after changing the party's order, companions no longer walk
  back and forth between their old and new places, or fall behind with
  nothing in their way.
- After a turn, companions catch up to their places in the formation
  instead of trailing behind in a line.
- In co-op, a guest coming back from a menu sees the whole party where it
  is, instead of some companions flying in from off screen. Outside a
  fight, the guest's companion now stays where it is while the guest is in
  a menu.
- Torches can be readied from the item menu (Ready), as well as lit, and
  always go in a hand, where they give light (the off hand, if a weapon
  is held).
- Switching between party members shows only who you lead now, instead of
  a line for every switch.
- Taking something that won't fit or is too heavy says so, instead of
  nothing happening (a backpack with a bag worn in its place).
- Guests can use the mining machine.
- In co-op, the "Following the Avatar" bar no longer flickers under a
  window's menu.
- Lighting on stairs indoors no longer flickers at every step, or leaves
  a shadow on the floor above until the top.
- With the interface kept in the day palette, the status bar, skills bar
  and minimap no longer darken while the night light fades.

## 0.8.11, 2026-11-23 (build 303)

### Changed

- The game has its own name: on a Mac the app is now
  Quest of the Companions.app, and on Windows the game is
  Quest of the Companions.exe (both were called Exult). It no longer
  replaces Exult itself if you have that installed too. Windows shortcuts
  move to the new name by themselves, and Task Manager and the file's
  Properties show Quest of the Companions with its version. A game you
  pinned to the Windows taskbar needs pinning again.

### Fixed

- The Mac version runs on every Mac with macOS 12 (Monterey) or newer,
  Intel as well as Apple Silicon: one download for both. 0.8.10 needed
  macOS 27 on Apple Silicon and showed a stop sign on the app on other
  Macs.
- The Windows installer's last page named the wrong folder for your
  saves and settings: they're in %LOCALAPPDATA%\Quest of the Companions.

## 0.8.10, 2026-11-22 (build 299)

### Added

- Change the party's formation (the order of the faces along the
  bottom): press Shift+O, or choose Party order on the pad's Triangle /
  Y ring. The arrows or D-pad choose a companion, Space or Cross / A
  picks them up and puts them down in a new place, and Escape or
  Circle / B finishes. In co-op the host sets it and guests see it.
- Companions remark on the weather when it turns: fog rolling in, a rain
  storm, snow, a grey sky, or the sun coming back out. One of them says
  it, picked at random, and in co-op everyone sees it.

### Changed

- The party turns around naturally. Companions keep to their side of the
  formation and stay in their row instead of swinging across to the
  other side, step out of the way when you walk back through them, and
  everyone turns through a sideways step instead of flipping at once.
- Companions walking with you glide in step with you (they used to float
  behind, most of all while turning).
- Walking diagonally is no longer faster than walking straight: a
  diagonal step covers more ground, so it takes a little longer.

### Fixed

- In co-op, monster bodies no longer stay forever where you fought, and
  monsters there spawn again. When the host walked away while a guest was
  still close by, those places were never cleaned up afterwards; now
  they are once everyone has left.
- Monster bodies lying around when you save are cleaned up after you load
  the game again, as they are before saving. Until now they stayed
  forever. Bodies stuck that way in older saves are cleaned up too; the
  bodies of people, and those the game's map places, still stay.
- Companions no longer face a different way from you when walking
  diagonally, and one at the edge of the formation no longer steps in
  toward the middle and back out when something small is in its way.
- With the experimental lighting on, fog no longer looks broken. Sun
  shadows, sunlight and the sun's warm colour fade out as the fog rolls
  in, and come back as it clears, instead of hard dark shadows over a
  pale screen. Under an overcast sky or in a rain storm they are softer
  too, about half as strong. In co-op, guests no longer keep rain or snow
  when the host's weather turns to fog.
- Companions no longer get stuck out of the formation for a while after
  walking diagonally.

## 0.8.9, 2026-11-21 (build 291)

### Added

- Smooth walking (Game Display, on by default): people and creatures
  glide from tile to tile instead of jumping a tile with each step, and
  the view glides with your own steps. NPCs no longer pause on a standing
  frame between steps. It takes the place of smooth scrolling, which now
  only moves ships and carts. In co-op it works on every side: guests see
  the Avatar, NPCs and creatures glide, the host sees guests' companions
  glide, and a guest following the Avatar glides along smoothly.
- Your party walks in two columns behind the leader along swamps and
  through narrow passages, instead of fanning out into the swamp or
  along the walls. Where the way is too narrow for two, they go in
  single file, and they step around swamp rather than through it.
- When the party holds, the Avatar calls out "Hold here!", and anyone
  walking takes a few more steps and comes to a natural stop instead
  of freezing mid-stride; "Journey Onward!" sets them following again.
  Co-op guests' companions are never held. While they wait, they
  now and then look around, take a step or two, or yawn, but never stray
  more than a tile from where they stopped. A while after a fight they lower
  their weapons.

### Fixed

- With lighting on, the flying carpet no longer darkens the ground right
  around it as if it stood there; only its shadow falls on the ground.
- With lighting on, people's and creatures' shadows start at their feet
  instead of a step away, a ship's sail is no longer shaded by its own
  upper half, and with smooth shadows on, the shadows lamps and fires cast
  have soft edges too, not hard, stepped ones.
- In co-op, the flying carpet comes down on guests' screens as it lands,
  rather than its shadow staying up in the air where it stopped.
- With lighting on and Game Mode set to Fill, opening the save menu no
  longer spreads the map into the black bars beside the game, where it
  stayed until the next load.
- Loading a save no longer flashes the menu you loaded from once the game
  has faded in.
- The Ultima VII title menu shows its own cursor again, not a pale cut-off
  one, and going back to Exult's menu no longer turns its cursor orange.

## 0.8.8, 2026-11-20 (build 278)

### Fixed

- At night, menus set to use the day palette (and the party's faces, the
  map and the spell bars) no longer turn bright red. It happened whenever
  the game was started from Exult's own game menu, as the installed game
  is.

## 0.8.7, 2026-11-20 (build 277)

### Fixed

- Lighting is much faster, above all around dawn and dusk, when it could
  slow the game to a crawl at high resolutions. The menu cursor no longer
  drags while lighting is on.
- Save game thumbnails taken at night look like night again (they came
  out in day colours), without the old red and black speckle.
- Loading a save at night no longer undoes the menus' day palette
  setting: menus stayed dark until the setting was changed again.
- The mouse pointer on the title menu no longer shows pale and cut off.

## 0.8.6, 2026-11-19 (build 273)

### Added

- **Lighting (experimental, off by default):** a light layer over the
  original pixels, without changing any of the game's art. Turn it on in the
  game menu under Lighting, or with Ctrl+Shift+L.
  - Sun shadows that swing round with the time of day, long at dawn and dusk,
    soft or hard, and three strengths. Sunlit ground can be brightened a
    little.
  - Lamps, sconces, candles, fires and carried torches cast warm pools of
    light at night, stopped by walls; indoors and in dungeons they fill the
    room. The Light spell gives a wide, pale glow.
  - Daylight comes in through doorways, windows and open shutters, with
    sunbeams slanting in through open doors; by day a room open to the
    outside is lit almost as brightly as outdoors.
  - Moongates and magic items glow blue (moongates cast no shadow); a party
    member wearing magic gives off a faint blue glow.
  - At night the edges of the view fade gently into the dark (Night edges:
    off, subtle or deeper).
  - Full colour, or the game's own 256 colours.

### Fixed

- Menus set to use the day palette at night no longer darken while the
  game's palette is changing (dusk, dawn, after jumping the time).
- Save game thumbnails taken at night no longer come out as red and black
  speckle.
- Guests can give their own things to another party member: Give and Give
  all now show in a guest's item menu, as they do for the host. A guest
  still can't take from, or ready things on, anyone else.
- The update window shows its release notes as black text on white;
  on Windows they came up on a black background.

## 0.8.5, 2026-11-14 (build 265)

### Added

- **Feeding, your way:** F (or Eat on the controller's Utilities ring) lists
  the party's food and drink by kind, with how many of each. Pick one, then
  who eats it, or Auto for the hungriest. In co-op a guest eats it itself,
  from anyone's pack.
- **Your party's packs are all yours:** whoever carries a thing, it shows its
  own action first (Use, Read, Ready), then Drop, Split and Give, on Space,
  Shift+Space and Alt+Space in that order. No more taking from one companion
  to give to another: Give does it.
- **More:** the Target System's hint shows up to three actions; when the
  item menu (Ctrl+Space, or Cross held) has more, it shows two and "More".
- **Give all and Drop all** in the item menu, when a pack holds several of
  the very same item: five loaves of bread to your food carrier, or to the
  floor, at once. Guests get Drop all.
- W and S move up and down in every action list (orders, food, the item
  menu), as the arrow keys and the controller do.

### Changed

- **Companion skills need their gear:** Iolo needs a lute, Spark a sling,
  Shamino and Tseramed a bow, anywhere in their inventory, and their shots
  need it readied (Spark's stones fly from a sling, not a crossbow). Without
  it the skill bar is grey and says what's missing. Dupre's Shield Ally needs
  a shield, as before.
- Guests can drop things twice as far away as before (16 tiles).

### Fixed

- **Co-op:**
  - Guests can play the harpsichord, xylophone, harp, lyre, lute, whistle
    and the ferry's horn (which also calls the Ferryman), and inspect the
    mysterious craft. Everyone hears the tune.
  - Guests can sit on a chair themselves; walking stands them up, and the
    Avatar moving off no longer pulls them out of it.
  - The pocketwatch, the abacus and a coin toss show over whoever used them,
    on every screen.
  - A guest can eat food or drink any party member carries.
  - Guests see the Light spell brighten the world.
  - "Straying from the Avatar" no longer stacks up along the edge of the
    leash.
  - A drop the Avatar's game refuses says why ("Too far away to drop
    there", "Too heavy") instead of the item jumping back into the pack.
- **Target System:**
  - It offers the lyre, lute and whistle (Space plays them) and the
    mysterious craft (Space inspects it).
  - It finds caltrops laid as traps, and other faint, hidden things on the
    ground and in packs.
  - Rudyom's Wand has Use, and guests can use it on blackrock.
- **Controller:**
  - Left and Right page through the companions when choosing one.
  - A skill picked from the Skills ring no longer gets lost as the ring
    closes; if it can't be used, it says why.

## 0.8.4, 2026-11-09 (build 258)

### Added

- **A Combat System:** more say in a fight, and enemies that think. It has its
  own page in the game menu, under Target System and Class System, where each
  part can be turned off. All are on, except Friendly fire.
  - **Battle orders:** in combat, the Hold button under the minimap becomes
    Orders (Ctrl+C, or LT + Y on a controller). Tell your companions to fight
    freely, attack your target, protect someone, fall back or hold. In single
    player the fight pauses while you choose; in co-op it carries on.
  - **Enemy tactics:** enemies fight by what they carry. Archers and mages keep
    their distance, packs spread out instead of queueing, and a group can break
    and run when its leader falls or half of it is gone.
  - **Back stabs and flanking:** melee blows from the side land more often, and
    from behind more often still and harder, with "flanked" or "back stab" over
    the target. Your first blow from behind on a foe who isn't fighting yet
    always lands. Enemies can flank you too.
  - **No friendly fire from your blasts:** explosions your party sets off, like
    the firedoom staff's, no longer hurt your party or summoned creatures.
    Powder kegs, traps and enemy blasts still do.
  - **Walking pace:** you walk at your normal pace in a fight, instead of the
    slower combat step that could feel like lag.
- **Spinning, weaving, baking and bandages with Space:** a bale of wool, a
  spindle of thread, flour or dough says Use and asks what to use it on, and
  Space on a spinning wheel, loom or baking hearth uses the one you carry. E
  finds flour, baking hearths and cannons, and aims at the table to pour the
  flour on. Space on cloth you carry cuts it into bandages with the party's
  shears.

### Changed

- **Fewer interruptions in co-op:** aiming a crosshair (drops, spells, items that
  ask for a target) and short lists such as the item menu no longer stop anyone;
  the game carries on for everyone while you choose.
- **Pausing combat in single player:** if you turn on combat pause in the options,
  Space pauses and resumes when nothing is targeted, and you can give battle orders
  while paused.
- **Combat Mode and Peaceful Mode on a controller:** a message at the top now says
  when combat turns on or off, since the mouse pointer that shows it is hidden.
- **The spellbook opens like a book:** with it targeted, Space or the item menu now
  opens it, and Shift+Space or the menu drops it if you're carrying it.
- **The update window on a Mac** now says Quest of the Companions has a new
  version, not exult.

### Fixed

- **Co-op:** after the Avatar learns someone's name, guests see the name too,
  and someone who leaves (like Weston, freed from Britain's prison) is gone for
  guests as well.
- **Co-op:** guests can read plaques, such as the ones at Britain's fair, use
  the strength tester, spin, weave, pour flour, bake and make bandages.
- **Co-op:** guests can tell the time with any watch in the party, and the
  watch and the abacus show only to whoever used them.
- **Co-op:** a guest sees its own companion swing in a fight right away, not
  only once the companion has moved.
- **The Target System** finds drawers and other things standing against a
  wall inside a house.
- **The spell bar** is filled in after Journey Onward, not only after loading
  a save.
- **Stepping back when hit:** fighters no longer step back in the wrong
  direction when struck.

## 0.8.3, 2026-11-04 (build 249)

### Added

- **A new way to drop things:** dropping is no longer "at your feet or
  nothing". Every drop, by keyboard or controller, now lets you choose where
  the item goes, without dragging it.
  - **Drop:** press the drop button and press it again to drop at your feet.
    The cursor stays out of the way until you start to aim.
  - **Aim:** E (the D-pad on a controller) steps through things, Q through
    people, and the mouse or right stick goes anywhere. Then a click or
    Space (Cross) drops it there.
  - **The hint says what will happen:** "At your feet", "Drop here", "Give
    to Iolo", "Put in Chest" or "Drop on Plaque", changing as you aim.
  - **Give and store from anywhere in reach:** a party member takes the item,
    and an unlocked chest or body holds it, with no window to open. A
    locked or full one has it set on top.
- **Q and E while aiming:** while the cursor is asking where (a drop, a
  spell, a tool), moving it and pressing Q or E picks what's nearest it, and
  pressing again steps to the next, looping round. They stuck on the
  nearest before.
- **More things to target for quests:** E now offers the bleeding stone
  (Space uses your pick), the firepit (the sword blank), the anvil, the
  Well of Souls (the Soul Cage), pedestals, the Skara Brae ferry's horns
  and the Ferryman, giant bones, metal walls and portcullises. Iron bars,
  stone chips, the stone heart, the orrery viewer, bee stingers, sacks of
  wheat, wool, thread and dough now count as Loot, so they're offered
  without turning Decor on.

### Fixed

- **Puzzles that wait for a dropped item:** Penumbra's plaques ignored
  anything dropped with Space, and anything a guest dropped. Both now count.
- **Tools with a window open:** while a tool or spell asks "on what?", E
  picks from the world instead of the open backpack.

## 0.8.2, 2026-11-02 (build 242)

### Added

- **Updates:** the game checks for a new build once a day, so there's no
  more downloading each release. On a Mac it installs when you quit. On
  Windows it asks first, then closes the game (you're asked to quit as
  usual), updates and starts it again. Game menu → Check Updates checks
  right away (on a Mac, also the app menu (exult) → Check for Updates…).
  Your saves and settings aren't touched. (This build is the last one to
  download by hand.)
- **Windows installer:** Windows builds come as an installer instead of a
  zip. It installs for you alone, with no administrator prompt, adds a
  Start menu shortcut, and updates go where you installed it. Copy your
  game data into its blackgate folder as before, or install into the
  folder you've been using: your game data there stays.

### Changed

- **Our own folder:** settings and saves now live in a folder of the
  game's own, apart from Exult's: on a Mac
  `~/Library/Application Support/Quest of the Companions`, on Windows
  `%LOCALAPPDATA%\Quest of the Companions`. The first time you start this
  build, your settings and saves are copied over from Exult's folder, so
  your game goes on where you left it. Exult's folder isn't touched, and
  from then on the two keep their own. New on a Mac: put the game's
  `STATIC` folder in that folder's `blackgate` folder
  (`~/Library/Application Support/Quest of the Companions/blackgate/static`);
  no administrator password needed.
- **Co-op:** hosts and guests need the same release (the co-op protocol is
  now 39).
- **Winches:** the Target System offers them with levers and switches, and
  Space turns them.
- **Locks:** with a locked chest or door targeted, Space says Unlock and
  uses the party's key that fits. With no key it says Locked, and offers
  Pick Lock when you carry lockpicks and the lock can be picked. K (Try
  Keys) uses your target too, with no crosshair.
- **More things to use:** the Target System now offers the mining
  machine, loom, spinning wheel, bellows, wells, water troughs, kegs,
  chicken coops, clocks, the sundial, telescope, crystal ball, mirror,
  instruments, the fair's games, stocks and more, with levers and
  switches. Torches on walls come with lamps, and furniture fixed in
  place (cradles, chairs) is offered when Furniture is on.
- **Ships, carts and the flying carpet:** the Target System offers their
  parts with levers and switches, and Space says what it will do: Lower
  or Raise Gangplank, Set Sail or Furl Sails, Drive or Stop for a cart
  or its horse, Fly or Land for the carpet. They're the Avatar's to
  drive, so guests aren't offered them. When a ride sets off, guests go
  into Follow (Y), with its bar, and walking takes their companion back as
  usual; before, a companion was left following after the ride with no
  bar, and walking didn't end it. On a guest's screen the vehicle now
  moves in step with the host, its riders aboard, instead of lagging
  behind with the riders snapping into place.
- **Conversations and scenes:** the skill bar, the minimap, the
  Follow / Stop button, and the notices and targeting line at the top
  hide while anyone talks and during scenes (the opening too), so they
  no longer pile up over the conversation. The chat log stays.
- **Conversation choices:** the D-pad's left and right (and the arrow
  keys) move along the choices; up and down move to the row above or
  below. With one row, up and down move along it as before.
- **Shortcut bar:** with Exult's shortcut bar on, the targeting line
  and its hint sit just under it instead of covering it.
- **Fountains:** pools of water are in the Target System's Usable group
  (with levers and switches) instead of Decor, so they're offered without
  turning Decor on.
- **Shared experience:** every kill's experience is shared by the party
  members near it (alive and awake), divided among them with a small
  bonus for each extra member, so healers and support companions level
  with the fighters. Kills by Katrina's traps and summoned creatures now
  count too. Game menu → Class System → Experience switches back to
  "Killing blow", Black Gate's own rule.
- **Doors and the party:** a door the party walks through stays open
  until the last of them is through, then closes. Companions used to shut
  it on each other and get stuck inside. Near a door the party walks in
  single file, so no one steps behind the open door. A companion still caught behind
  a closed door opens it after a moment and follows, and one boxed in
  behind an open door walks round it (or, with no way round, catches up
  beside you).
- **Tidier containers:** Sort, and things dropped into a bag, go in the
  first free place where they touch nothing, and overlap only once the
  bag is full.
- **Abacus:** guests can use it, and the controller's utilities ring has
  it whenever anyone in the party carries one. Guests' ring no longer
  shows the Spellbook.
- **Guests and the Avatar's conversations:** when the Avatar starts
  talking, a guest's target clears and their windows close.
- **No mods:** the game plays Black Gate as it shipped, so every co-op
  player runs the same game. Mods are no longer listed or started; for
  mods, use Exult itself. Your installed mods stay where they are.

### Fixed

- **Talking while leading a companion:** on the host or in single
  player, Space on a party member talked to nobody and showed their
  character, and other people said "The Avatar must do this". Now you
  talk to them as the Avatar would, and go back to leading after.
  Merchants and trainers talk to the Avatar too (before, they traded with
  the companion you led); only a guest's companion shops for itself.
- **Guests target the party:** Q now picks the other companions too, not
  just the Avatar and your own, for items and skills on them.
- **Guests' Talk:** Space now talks only to the merchants and trainers a
  guest may visit; with anyone else there's no Talk to try.
- **Conversations at night:** the highlighted choice shows white again
  at night (and in other darkened light), where it looked unhighlighted.

- **Skill range while the Avatar talks:** a guest hovering the skill bar
  during a conversation no longer leaves a range circle stuck on screen.
  The bar ignores the mouse until the conversation ends.
- **Number answers in conversations:** when the Avatar answers with a
  number (how many to buy, for instance), guests now see the Avatar's
  slider move as the host sets it, instead of an empty space. Guests can't
  use it.
- **Bags inside chests:** guests can open a bag or box inside a chest or
  body. They used to get a red X.
- **Cloaks after loading:** with Serpent Isle paperdolls, a worn cloak
  showed as a plain item after loading a game, until worn again.
- **Ready with Space:** a cloak, two-handed weapon or heavy gloves readied
  from the Target System goes in its proper spot.
- **Skill range while the game waits:** a range circle no longer stays on
  screen through the host's conversation or a pause, and the skill bar
  can't be used then.
- **Controller rings during conversations:** a guest's rings don't open
  while the host talks or pauses.
- **E with nothing in reach:** no more half-second stall. The Target
  System's keys no longer flash the red X, which froze the game for a
  moment; the line at the top says what happened.
- **Take all button:** it took nothing ("Nothing taken") from a body or
  chest; it now takes everything, as Shift+Space does.
- **Guest hints:** people a guest can't talk to no longer say "Avatar
  only".
- **Emotes on guests:** a guest's own /wave, /bow and the like now show on
  their own screen. Before, only the other players saw them.
- **Running is remembered:** after R switched to walking once, every
  start walked, even when you'd switched back to running. The controller
  page's "Enabled" and "Swap" choices had the same problem and now stick
  too.

## 0.8.1, 2026-10-30 (build 219)

### Changed

- **Co-op:** hosts and guests need the same release (the co-op protocol is
  now 37).
- **Taking books and bags:** Space reads a book or opens a bag everywhere,
  including inside a chest or someone's pack, so you can look before you
  take. Alt+Space (Option+Space on a Mac) takes it. On a stack, Alt+Space
  still splits. Shift+Space now only means "take all", inside a container.
- **Item menu (Ctrl+Space):** lists Read, Use or Open, Take and Split, as
  they apply. "Put in..." is gone.
- **Target hint:** the target's name and what the keys do stay at the top
  while you have a target, and go as soon as you clear it. They used to
  fade after a few seconds.
- **Mac keys:** hints and the Keys page say Option instead of Alt.
- **Take all:** the hint leaves it out when a container has only one thing
  in it, and says "Steal all" when any of it isn't yours.
- **Beds and bedrolls:** the Target System offers them. Space sleeps, and
  Alt+Space takes a bedroll.
- **Title screen:** a Quest of the Companions title under the Ultima VII
  logo, with the menu moved down to make room. The version line is gone
  from the title menu and Exult's game picker (it was too large or
  overlapped the menu); `--version` still shows it.
- **Targeting things:** E offers things within 18 tiles, and a picked thing
  is dropped once you're more than 18 tiles away or it goes off screen.
  Containers and signs used to be offered anywhere on screen. People keep
  their longer range.
- **Controller aiming:** with the pointer showing (right stick), L1 and R1
  pick the person or thing nearest the pointer first, then go on from
  there. Flick the stick toward a crowd and press. Without the pointer
  they still start nearest you.

### Fixed

- **Controller on Windows:** the right stick moves the pointer, and the
  triggers work, in the game itself. They only worked in menus.

- **Opening scene in co-op:** a guest who joined during the opening no longer
  plays a separate copy of it with its own conversation. Every scene now
  runs only on the host, and guests see it from there.
- **Scenes and cutscenes:** while the Avatar is in a scene, guests watch the
  Avatar, and their companion waits. When the scene ends, guests get their
  companion back.
- **The Avatar in the opening:** guests now see the Avatar arrive. Before,
  the Avatar stayed invisible for them.
- **Conversations stay in step:** a line too long for the dialogue box no
  longer stops the guest's game until the guest clicks. Guests turn the page
  when the host does.
- **Switching windows:** the host's game no longer pauses when you switch
  to another window during a conversation. Its world used to stop (scenes,
  people walking) and sometimes stayed stopped.
- **Targeting:** trolls and other tall creatures (cyclops, dragons) can be
  targeted. They were treated as hidden under a roof.
- **Attacking:** Space and Q always make the character you play attack the
  target: the first target, or one you switch to. Sometimes the Avatar
  stood still while the party fought, and a companion you led wouldn't
  attack the Avatar's foe.
- **Knocked-out Avatar:** if the Avatar is knocked out while you lead a
  companion, you keep control of that companion. The camera used to jump
  back to the Avatar and you couldn't move.
- **Labels:** the names shown when you click something sit just above it,
  whether it's a person, a thing on the map, or an item in a backpack or
  chest. Labels on things used to float too high, and in windows they
  covered the item.
- **Spittoon:** when a guest spits in a spittoon, everyone sees the "ptui!"
  and hears it, not only that guest.

## 0.8.0, 2026-10-26 (build 205, 617fa85)

The first release builds: an optimized Mac disk image (Apple silicon) and
a Windows build. Mac and Windows players can play together.

Before 0.8.0 there were no releases. Work on Exult's 1.13.1 development
version began well before this repository's history, which starts on
2026-10-14. By build 205 the roadmap's first phases were built: playing a companion, two and then several players over the network,
overhead chat, a shared world (items, doors, containers, the journal),
co-op combat and story, shops and trainers for guests, lobby codes over the
internet, the Class System, the Target System and controller support.
