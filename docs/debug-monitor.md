# The debug monitor

The developers of *A Final Unity* worked with a second, monochrome screen beside the game. The game wrote what it was doing there, and a menu on it could show objects, load rooms and trigger battle events. The SDL version shows that screen in a window of its own.

- [Start it](#start-it)
- [Menu and windows](#menu-and-windows)
- [The menus](#the-menus)
- [Reading the trace](#reading-the-trace)
- [Worlds and screens](#worlds-and-screens)
- [List of all objects](debug-monitor-objects.md)

## Start it

```
trek.cmd mono              64-bit
trek.cmd win32 mono        32-bit
trek --show-mono GAME-DIR  a build of your own
```

(In PowerShell, type `.\trek.cmd`.) The window opens on a second monitor if there is one, otherwise in the corner of the screen. Until you open the menu it only shows the trace, and the game runs as usual.

## Menu and windows

**Click anywhere in the debug window** to open the menu. The game stops while the menu is open. **Click `[RETURN]`**, at the top right, to go on playing.

- **Menus:** click a title in the top line, then click an entry. Clicking beside the menu closes it.
- **Questions:** type the answer. Enter or `[ OK ]` accepts, Escape or `[CANCEL]` gives up.
- **Keyboard:** the menus need the mouse. While the trace window is in front, any key goes back to the game, like `[RETURN]`.

The windows have these controls:

| Where | What a click does |
|---|---|
| A window behind others | brings it to the front |
| Title line | drag to move the window |
| `■` at the left of the title | closes the window; it asks first if you changed a value |
| `▲` at the right of the title | full size |
| `▼` beside it | minimizes the window; click its title to open it again |
| Lower right corner | drag to change the size |
| Right and bottom edge | scroll |
| A value, double click | edits the value |

## The menus

**Numbers are read in two ways.** *Display Object* and *Display Object Name* take hexadecimal ids, such as `5f0310`. Everything else takes decimal numbers, so the Enterprise, world `5f`, is typed as `95`.

"Front window" below is the window on top, the last one you opened or clicked.

### File

| Entry | What it does |
|---|---|
| Save to file | Writes the front window's text to a file, `SAVE0001.TXT` unless you type another name (12 characters at most). It goes where the saved games go. |
| View file | Shows a text file in the trace window. |
| Quit Startrek | Ends the game after a question, without saving. |

### Windows

| Entry | What it does |
|---|---|
| Update changes | Puts the values you edited in the front window into the running game. |
| Refresh data | Reads the front window's values from the game again. Changes that you have not stored are lost. |

### Tools

| Entry | What it does |
|---|---|
| Memory Usage, Memory Avail | Print memory figures. They are all 0 in the SDL version, which does not count memory this way. |
| Start frame grabs, Memory Dump, Memory Sanity Check, Memory find name / min / max | Nothing. The released game has only empty functions behind them; the three *find* entries still ask their question. |

### Objects

Everything in the game is an object: people, doors, tools, ships, and also the flags that record the story. See the [list of all objects](debug-monitor-objects.md).

| Entry | Type | What it does |
|---|---|---|
| Display Object | hexadecimal id | Opens a window with the object's values, `OBJECT_STRUCT`. |
| Display Object Name | hexadecimal id | Prints the object's name in the trace. |
| Load World | world, decimal | Loads a world's tables. **Do not use it on an away mission**, see below. |
| Load Screen | screen, decimal | Loads a screen of the current world. |
| Load Object | id, **decimal** | Loads an object and opens its window. |
| Save alert level | 0 to 4 | Writes the power settings of the ship's systems to `level0.dat` … `level4.dat`, beside the saved games. |

To **change a value**, for example a story flag:

1. *Objects > Display Object*, type the id, Enter.
2. Double click the value, such as `Obj_state`. Delete the old text with Backspace, type the new one, Enter.
3. *Windows > Update changes*, Enter.

The new value works at once, but the game does not know that the object changed, so a saved game does not contain it. From the code, setting `Diff_state` (the last value in the window) to 2 as well should get it saved; we have not tried this.

These values can be edited in the window but are never stored, as in the original: `Bf`, `Anim_index`, `Bmp`, `Conversation`, `Width`, `Height`, `Skill`, `Timer` and `Anim_init`. In the DOS version *Update changes* also destroys the object's id, because it reads the hexadecimal id as a decimal number. The SDL version does not.

**Load World and Load Screen are not a way to jump through the game.** They load the data but do not change the mode the game is in:

- **On the bridge**, the room's pictures are drawn over the bridge.
- **On an away mission**, *Load Screen* changes the room. The picture may stay the same until the game draws the room again; when we tried it in the middle of a conversation, the new room appeared when the conversation ended.
- **On an away mission, *Load World* followed by *Load Screen* crashes the game.** Load World removes a table that Load Screen needs.

To start in a chosen room, use a saved game instead: [`tools/afu_save.py`](engine/debug-and-launch.md#6-getting-to-a-particular-scene-in-the-original) writes one for any room.

*Display Object* also switches the *Toggle Bitmaps* overlay of the Debug menu each time. The original does this too.

### Combat

These work once the tactical screen has been opened. Before that they answer "Space combat not initialized yet."

| Entry | What it does |
|---|---|
| Target Table, Enterprise Table | Runs one of the battle results, 1 to 12, that the battle's script holds for that ship. Each number works once in a battle, and nothing happens if the ship has no such result. |
| Target Kill, Enterprise Kill | Runs the script for the ship's destruction. |
| Target Stun, Enterprise Stun | Runs the script for the ship being damaged. |
| Exit Result | Runs what happens when the battle ends. |
| Enter Result | Runs what happens when the battle starts. |
| Toggle debug | Switches the trace of a ship's tactics (lines with `TACTIC>`). The first ship is 0. **Do not type the number of ships itself**: the check lets it through, and there is no such ship. |
| Break-out | Prints `breakout()`. |

Kill and Stun need a ship with phaser data; without it they answer that "Steve Tsai has not updated PHASER.MAP".

All of these run the story's scripts, not the ships: *Target Kill* does what the story does after the ship is lost, but does not blow it up.

### Debug

This menu appears after the first visit to an away mission or the transporter room.

| Entry | What it draws over the room |
|---|---|
| Toggle Polys | the areas where people can walk, and their paths |
| Toggle Objs | a box around every object |
| Toggle Bitmaps | a cross at every object's position |

`ON` and `OFF` show the present state. The game draws these only at the moment it sets up a room, and the next picture covers them again. In our tests of the SDL version they could not be seen.

## Reading the trace

The `MonoPrint()` window shows the last lines. Scroll up for earlier ones, or save them with *File > Save to file*.

| Line | Meaning |
|---|---|
| `ObjectFind(5f0310) required file i/o` | object `5f0310` was needed and read from its file |
| `Executing( 5f0310, 0, 0, ffffffff, -1, -1 )` | an object's script starts: object, action, who does it, other object, x, y. `ffffffff` and -1 mean none. |
| `CTX: my 5f0310 action 0 other ffffffff who 0 x,y -1, -1 t10-Initial Log USE` | the same, with the object's name and the action in words |
| `>    Trigger result -- order: 1,1` | the script carries out a result, here a trigger |
| `> [20112] RESULT FAIL: inventory check.` | a result was skipped, because the condition was not met |
| `Stop Here.` | the script ends at this result |
| `Diff added.` | a change to an object was noted; saved games contain these |
| `Writing list member 7003` | a game is being saved |
| `enterprise hps: 86`, `enemy hps: 91` | condition of the ships, in percent |
| `TACTIC> …` | what a ship's tactics decide; switch it on with *Combat > Toggle debug* |
| `ERROR: … FILE: … LINE: …` | a fault, with the original's source file and line |

The actions in `Executing` are 0 use, 1 get, 2 look, 3 timer, 4 walk, 5 and 6 talk; the [script documentation](engine/script-vm.md) explains scripts, conditions and results.

## Worlds and screens

An object id has three parts of two hexadecimal digits: world, screen, number. `040106` is object 6 of screen 1 in world 4.

<!-- tools/debug_lists.py: begin -->

### Worlds

| Type this | In object ids | World | Name in the game's file | Objects |
|---|---|---|---|---|
| 0 | `00` | Crew and carried items | World 0 | 15 |
| 2 | `02` | Allanor (Brinus Zeta III) | World 2 | 481 |
| 3 | `03` | Morassia (Euterpe Epsilon II) | World 3 | 452 |
| 4 | `04` | Mertens Orbital Station (Cymkoe IV) | World 4 | 297 |
| 5 | `05` | Frigis (Shonoisho Epsilon VI) | World 5 | 423 |
| 6 | `06` | Unity Device | World 6 | 287 |
| 7 | `07` | Horst III | Horst World | 61 |
| 16 | `10` | Space combat: one screen for each battle | Combat world | 174 |
| 95 | `5f` | USS Enterprise | World 95 | 371 |

### Screens of world 0 (`00`): Crew and carried items

| Type this | In object ids | Screen | Objects |
|---|---|---|---|
| 0 | `0000` | Screen 0 | 10 |
| 112 | `0070` | Screen 112 | 5 |

### Screens of world 2 (`02`): Allanor (Brinus Zeta III)

| Type this | In object ids | Screen | Objects |
|---|---|---|---|
| 1 | `0201` | Arrival zone | 60 |
| 3 | `0203` | Water room | 24 |
| 4 | `0204` | Maintenance area | 25 |
| 5 | `0205` | Big Door | 20 |
| 6 | `0206` | Robot charger | 36 |
| 7 | `0207` | Chodak meeting | 20 |
| 8 | `0208` | Transporter room | 25 |
| 9 | `0209` | Hallway | 24 |
| 10 | `020a` | Security chamber | 36 |
| 11 | `020b` | Hall of Records | 34 |
| 12 | `020c` | Main computer | 28 |
| 13 | `020d` | Transporter room | 16 |
| 14 | `020e` | Extra Security room | 14 |
| 15 | `020f` | Primus 1 | 26 |
| 16 | `0210` | Maint. terminal | 23 |
| 17 | `0211` | Transporter panel | 23 |
| 18 | `0212` | Security panel | 28 |
| 19 | `0213` | Charger control | 12 |
| 20 | `0214` | Ocular inhibitor | 7 |

### Screens of world 3 (`03`): Morassia (Euterpe Epsilon II)

| Type this | In object ids | Screen | Objects |
|---|---|---|---|
| 1 | `0301` | Left Pathways | 31 |
| 2 | `0302` | Right Pathways | 28 |
| 3 | `0303` | Constable's office | 40 |
| 4 | `0304` | Laboratory | 66 |
| 5 | `0305` | Shuttle dock | 21 |
| 6 | `0306` | Canyon biotope | 35 |
| 7 | `0307` | Bogforest biotope | 46 |
| 8 | `0308` | Marine biotope | 55 |
| 9 | `0309` | Quarantine shelter | 55 |
| 10 | `030a` | BANTER FLAGS | 14 |
| 15 | `030f` | FLAGLANDFROMCONVER. | 43 |
| 16 | `0310` | Power Grid | 18 |

### Screens of world 4 (`04`): Mertens Orbital Station (Cymkoe IV)

| Type this | In object ids | Screen | Objects |
|---|---|---|---|
| 1 | `0401` | Transporter room | 31 |
| 2 | `0402` | Amphitheater (lt) | 35 |
| 3 | `0403` | Upper shaft room | 32 |
| 4 | `0404` | Amphitheater (rt) | 17 |
| 5 | `0405` | Station Admin | 21 |
| 6 | `0406` | Lower shaft room | 38 |
| 7 | `0407` | Engineering (rt) | 25 |
| 8 | `0408` | Engineering (lt) | 19 |
| 9 | `0409` | -Triggers & Flags- | 27 |
| 10 | `040a` | Transporter panel | 11 |
| 11 | `040b` | Life support panel | 13 |
| 12 | `040c` | Power shutoff panel | 17 |
| 13 | `040d` | Core jettison panel | 11 |

### Screens of world 5 (`05`): Frigis (Shonoisho Epsilon VI)

| Type this | In object ids | Screen | Objects |
|---|---|---|---|
| 1 | `0501` | Twin Pyramids | 50 |
| 2 | `0502` | Far Away Pyramid | 20 |
| 3 | `0503` | Discipline Temple | 25 |
| 4 | `0504` | Floor Puzzle | 90 |
| 5 | `0505` | 5th Scroll Room | 22 |
| 6 | `0506` | Chanter Temple | 55 |
| 7 | `0507` | Seeker Temple | 33 |
| 8 | `0508` | \* Advise | 27 |
| 9 | `0509` | Control Panel | 29 |
| 10 | `050a` | Gatekeeper | 27 |
| 11 | `050b` | (no name) | 6 |
| 12 | `050c` | Touchpad | 25 |
| 13 | `050d` | Zoom-In Vault | 14 |

### Screens of world 6 (`06`): Unity Device

| Type this | In object ids | Screen | Objects |
|---|---|---|---|
| 1 | `0601` | Exterior bay | 13 |
| 2 | `0602` | Interior bay | 22 |
| 3 | `0603` | Receiving transport | 12 |
| 4 | `0604` | UD shuttle dock | 16 |
| 5 | `0605` | UD shuttle dock 2 | 25 |
| 6 | `0606` | Testing chamber | 51 |
| 7 | `0607` | Pad and key | 25 |
| 8 | `0608` | Kabilan | 15 |
| 9 | `0609` | UD control tower | 13 |
| 10 | `060a` | control complex | 15 |
| 11 | `060b` | Picard's double | 4 |
| 12 | `060c` | Field generator | 17 |
| 13 | `060d` | Test apparatus | 14 |
| 14 | `060e` | Final door | 30 |
| 15 | `060f` | Panel | 11 |
| 16 | `0610` | The Great Outdoors | 4 |

### Screens of world 7 (`07`): Horst III

| Type this | In object ids | Screen | Objects |
|---|---|---|---|
| 1 | `0701` | Entrance to Site | 13 |
| 2 | `0702` | Site Middle | 16 |
| 3 | `0703` | Site Left | 16 |
| 4 | `0704` | Panel | 7 |
| 5 | `0705` | Advice Screen | 9 |

### Screens of world 16 (`10`): Space combat: one screen for each battle

| Type this | In object ids | Screen | Objects |
|---|---|---|---|
| 1 | `1001` | Example Chodak | 7 |
| 2 | `1002` | Example Klingon | 2 |
| 3 | `1003` | Example Romulan | 2 |
| 4 | `1004` | Example Probe | 2 |
| 6 | `1006` | Example Enterprise | 1 |
| 7 | `1007` | Example Meleiu | 6 |
| 8 | `1008` | Default Screen | 7 |
| 16 | `1010` | Pentara | 6 |
| 32 | `1020` | Rom Rom pre-inv | 3 |
| 33 | `1021` | Rom NZ pre-inv | 2 |
| 34 | `1022` | Rom RomS Pre | 7 |
| 35 | `1023` | Rom NZ Pre | 5 |
| 36 | `1024` | Rom NZ Post | 5 |
| 37 | `1025` | ModRom NZ Post | 5 |
| 38 | `1026` | Rom RomS Post | 5 |
| 39 | `1027` | Rom FedS Post | 5 |
| 40 | `1028` | Tyralak FedS Post | 2 |
| 41 | `1029` | ModRom FedS Post | 5 |
| 48 | `1030` | Ferengi Marauder | 6 |
| 49 | `1031` | Tybok's Marauder | 2 |
| 50 | `1032` | Aramut's Marauder | 2 |
| 51 | `1033` | Rom 5th Scroll 2nd | 5 |
| 52 | `1034` | Chodak FedS/NZ | 6 |
| 53 | `1035` | Probe T1 FedS/NZ | 4 |
| 54 | `1036` | Probe T2 FedS/NZ | 4 |
| 55 | `1037` | Chodak Nebula | 5 |
| 56 | `1038` | Probe T1 Nebula | 4 |
| 57 | `1039` | Probe T2 Nebula | 4 |
| 64 | `1040` | ModRom T1 Nebula | 5 |
| 65 | `1041` | ModRom T2 Nebula | 5 |
| 66 | `1042` | Garidian UD | 2 |
| 67 | `1043` | Chodak/Pentara UD | 5 |
| 68 | `1044` | Probe T2 UD | 4 |
| 69 | `1045` | Klingon | 5 |
| 70 | `1046` | Rom Ayers | 5 |
| 71 | `1047` | Romulan Invasion 1 | 5 |
| 80 | `1050` | Starbase | 2 |
| 81 | `1051` | 3 Warbirds | 7 |
| 82 | `1052` | Klingon 'Mother' | 5 |
| 83 | `1053` | Admin Warbird | 5 |

### Screens of world 95 (`5f`): USS Enterprise

| Type this | In object ids | Screen | Objects |
|---|---|---|---|
| 1 | `5f01` | Universe Objects | 53 |
| 2 | `5f02` | Combat Objects | 2 |
| 3 | `5f03` | Trigger Objects | 255 |
| 4 | `5f04` | Briefing Room | 4 |
| 5 | `5f05` | Bridge Advice | 6 |
| 6 | `5f06` | Flag Objects | 51 |

<!-- tools/debug_lists.py: end -->

## For test scripts

A script (`--script FILE`) can use the monitor with `mclick COLUMN ROW` (80 columns, 25 lines, from 0) and take a picture of it with `mshot FILE.bmp`. Menu entries start at line 2. With a script the window stays hidden.

[How the monitor worked in the original](engine/debug-and-launch.md#5-the-debug-code) covers the DOS version, its code and addresses.
