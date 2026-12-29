# Cheats and leftovers of the developers

What the 1995 program and its data files still hold of the developers' cheats. **Tried** means tried in the C version of this repository, which runs the
same code; nothing here was tried in DOSBox. The evidence tags are those of the [README](README.md#how-each-claim-is-known).

| Cheat | Can a player use it? |
|---|---|
| [`makeitso`](#makeitso-in-a-battle): torpedoes, repairs, cloak, speed, warp, destroy the enemy | yes, in every battle |
| [A second word](#the-hidden-ship) on the F1 screen: a cube with pictures joins the battle | yes, on Normal: five words of seven in the original, all seven in the versions with the bugs fixed |
| [Cheat objects](#cheat-objects-in-the-data-files) that skip parts of a mission | no, nothing in the game switches them on |
| [The debug menus](debug-and-launch.md) on a second monitor | only with a change of the program; in this repository's versions with the [debug monitor](../debug-monitor.md) |

There are no cheats on the command line, in `STTNG.INI` or in an environment variable ([debug-and-launch.md](debug-and-launch.md#2-command-line-and-environment)).

## `makeitso`, in a battle

Type `makeitso` on the tactical screen, without Enter. A line appears for 15 seconds:

    <C>loak <T>orps <D>estroy <F>ix <W>arp <S>peed

| Key | What it does | Tried |
|---|---|---|
| T | sets the torpedoes to 999 | yes |
| D | destroys the target; the story goes on as after a won battle | yes |
| F | repairs all systems of the Enterprise: power to the maximum, damage to 0. Only the player's ship | no |
| C | cloaks the Enterprise, or uncloaks it. The ship is given a cloak for that | no |
| S | makes the ship fast: 999 as the highest and the wanted speed | no |
| W | begins the warp out of the battle. It does not force it: the engines must be able to, only the messages about why not are left out | no |

- Each key ends the line, so type `makeitso` again for the next one. W starts its 15 seconds again instead. Other keys change nothing.
- A key counts from a quarter of a second after the line has appeared.
- Capitals do not matter, and only letters and digits are looked at.
- The program follows the letters everywhere in the game, but only a battle does something with them.

[dec] `cheat_word_matcher` 0x28659 in [util.cpp](../../src/lib/util.cpp) sees every key that `key_read_one` and `key_read_last` read, and sets
`g_flight_cheat_menu_active` (0x20fb74). The keys are in the drawing of the battle, in [texture.cpp](../../src/space/texture.cpp) (the text is at 0xfc34e).
The program tells the second monitor what it did ("Destroy", "Fix", "Cloak", "Warp", "Speed", "Torps", and "blood key %d" for any other key).

## The hidden ship

On **Normal**, in a battle: press F1, type `makeitso`, then one of these words, and leave the screen with Esc. A cube with pictures on its sides is in the battle, not far from
the Enterprise, and each word gives other pictures.

| Word | Materials | |
|---|---|---|
| `august13` | `BX.MTL` | |
| `carly` | `CX.MTL` | |
| `intelinside` | `DX.MTL` | |
| `excruciating` | `EX.MTL` | |
| `shesdeadjim` | `FX.MTL` | |
| `illogical` | `GX.MTL`: `TEST1.IMG` to `TEST6.IMG` | not in the original |
| `scotty` | `HX.MTL`: `SCHNE.IMG` and `COLOR.IMG` | not in the original |

- Tried: `august13` puts a third ship into the battle at the Neutral Zone, and the cube is seen with `august13` and `intelinside`. With the bug fixed, `illogical` and `scotty` bring the ship too.
- **Two words cannot work in the original**, though their pictures are there. The first letter chooses the word, and the first of the list wins: `i` is always `intelinside` and `s` always `shesdeadjim`. All versions but `dos-original` go over
  to the other word at the first letter that differs.
- Both words have to be typed while the F1 screen is open, because opening it clears the cheat. The six keys of the table above work afterwards too.
- There can be only one cube at a time: another one can come after it has been destroyed, or in the next battle. On Easy and Hard nothing happens.
- If the cube is the seventh ship, the scanner says "Every picture tells a lie." and "Polygonal problems attributed to Steve Speer." If it were the first, it would say
  "Hey, Mike Rhing. How's Florida?", but the Enterprise is always the first.
- Typing `makeitso` twice, without a second word, does nothing more than once.

[dec] The word list is at 0x103330, the number of the word in `g_cheat_match_index` (0x10332c), `g_cheat_enabled` at 0x20fb70. `help_run_flight_preview` 0x98384 in
[help.cpp](../../src/space/help.cpp) makes the ship from `BX.BIN`; `g_cheat_ship_letter`, `B` and the word's number, replaces the first letter of the materials' name in
[geoload.cpp](../../src/space/geoload.cpp). [data] `BX.3DV`, `BX.BIN`, `BX.PC1` to `BX.PC6` and `BX.MTL` to `HX.MTL` are in `STTNG.ZIP`.

## Cheat objects in the data files

The designers had invisible places in the rooms that did a part of the mission when somebody used them. They are still in the `O_WWSSNN.BST` files, with their scripts [data].
**A player cannot reach them:** none has the flag "active" (0x20), and no script of the 2561 objects switches one on or uses it. That was checked with the C# version's reader, which prints every script.

| Object | Name | Place | What its *use* script does |
|---|---|---|---|
| `030322` | TZUDAN CHEAT | Morassia, room 3 (200,200) | wakes the answers of conversations `@5,2`, `@5,3` and `@5,4`, and puts Watcher Tzudan (`030903`) into room 9 |
| `030323` | SHUTTLE CHEAT | room 3 (200,200) | wakes the answers of `@6,4`, makes Dr. Hyunh-Foertsch (`03030a`) appear, and lets Constable LLiksze begin `@6,4` |
| `030327` | ACTIVATE DR.HF | room 3 (300,100) | wakes the answers of `@6,0`, and lets the Constable begin it |
| `03030d` | OPEN QUARANTINE | room 3 (20,20) | goes to room 9, the quarantine |
| `030312` | FINISH WORLD | room 3 (100,100) | ends the mission on Morassia: sets the answers on the bridge, and beams the team up |
| `030410` | ZZOLIS CHEAT | room 4 (40,40) | wakes the answers of `@4,1` to `@4,5` that come from Melas, the Constable, Iydia and the samples, and makes ZZolis reachable (`@13,0`) at the comm console |
| `030508` | SHUTTLE CHEAT | room 5 (500,40) | sets the shuttle (`030502`) to state 1: it can be used without the talk before it |
| `030910` | SULTIS CHEAT | room 9 (100,100) | sets the three consoles `030923`, `030924` and `030925` to state 1 |
| `050902` | \*free aelont cheat | Frigis, room 9 (100,100) | sets the panel `050911` back to 0, and exchanges the sign `050903` for `050904`, the one that is there after the team has the translator |
| `050636` | \*Test | Frigis, room 6 (100,100) | gives the team the device `050d0a` and the golden ring `050d09` |
| `021213` | TEST | Allanor, room 18 (20,20) | sets the screen `021201` to 2: the code is known |

Other leftovers:

- **The magic wand** of Allanor: `020120` "magic wand" is a thing whose use begins conversation `@6,0`. The timer of `02013b` "Magic Wand" would put it into the inventory, but that
  timer never runs.
- `050627` "\*\*Test" and `050628` "testing walking" on Frigis have no place in the room. They only repeat things of the finished rooms.
- `5f0304` "t04-beam to world 1" sends the team to world 1, "old test world" in the designers' note. That world is not on the CD.
- `5f0631` "Major kludge" and `5f030b`, which clears it, are no cheats: they can hold back the arrival at the lab, the zoo, Horst III and Ruinore.
- `TEST.IMG` is in the archive. What it shows was not looked at. (`TEST1.IMG` to `TEST6.IMG` are the sides of the cube of `illogical`.)

### To try one

A cheat object can be looked at in this repository's SDL version: *Objects > Display Object* of the [debug monitor](../debug-monitor.md#objects) with its number.
To skip a part of a mission, it is easier to set the state that the object would set, for example `030502` to 1 in place of `030508`, or to go on from a saved game.

A script needs no cheat: with `replay N` it goes on from the last saved game when a battle is lost ([playthrough.md](../playthrough.md)). It can type the cheat, though:
`key M`, `key A`, … then `key T`.
