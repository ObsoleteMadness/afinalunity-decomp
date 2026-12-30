# Playing the game from a script

The game can play itself in every version but `dos-original`: `--script FILE` reads commands from a file, and `--speed N` runs the game N times as fast.
[tools/playthrough/story.txt](../tools/playthrough/story.txt) plays the whole story, from the start to the credits.

```
trek.cmd release --speed 100 --script tools/playthrough/story.txt --save build/playthrough
```

The spoken lines, the choices and the steps are printed. The program ends with exit code 0 after the credits, and with 3 when a step
does not have the result that the script expects, again and again; then it prints where the game is and what is in the room.

- Use an empty `--save` directory: the script saves in slots 1 to 9 as it goes.
- Every step goes through the mouse and the keyboard, as a player's would. The script changes nothing in the game's state, with these
  exceptions: a battle that does not end is closed before a saved game is loaded (see `replay`), and the shortcuts `beamto` and `battle`.
- `--show` (SDL) plays the script in a window. The mouse and the keyboard do nothing until its last command is done; then you can play on. End such a script with `play off`.
- `seed 1` makes the random numbers start alike, but the battles still differ from run to run, because they depend on the time.
  A battle can be lost, and a drone can catch the team; `replay` then goes on from the last saved game, and prints a line that starts with `--`.

## Recording a script

`--record FILE` writes a script while you play. It is meant as the start of a test or of a new script, not as a film of the game:

```
trek.cmd release --record build/my-way.txt --save build/my-way
trek.cmd release --script build/my-way.txt --save build/my-way-again
```

- **What it holds:** the answers (`say`), what each member of the team looked at, took, used, talked to and walked to, the phaser's power, the team and its things (`beam`),
  the places clicked on the bridge, courses and warp, saving and loading, and the difficulty.
- **What came of a step** is written as its goal, `get 050d08 => have 050d08`, so the player tries it again until it holds, as you would. When you waited to see something happen, there is an `until`, or an `await`.
- **Comments** tell the rest: the names of things, the words that were said, the answers (`>`), the changes of the story's flags, and the course of each battle: the ships, when one was
  hit, disabled or destroyed.
- **Loading a game that was saved in the same recording** takes back what was done since: the script goes on from the save, as if it had been done right at once. So a lost battle is not in it, but
  `replay 5` is put before that `save`, because what went wrong once can do so again.
- Several tries of the same step become one, and `quit` is always the last line, so the file is a whole script even when the game stops in the middle.
- A script that plays is recorded too: `--script A --record B`.

Look it over before you use it as a test:

- Add `replay 5` before the first `save` when it is not there yet, and save before a battle. **Battles are not repeated shot by shot**: Worf fights them anew, and they can be lost or leave the engines without power.
- **Ships met on a journey, and their answers, are chance.** The recording waits for them with `await mode tactical`, and goes on when nobody comes. Make it `until` when the test is about that
  battle. For other answers use `prefer`, which stays, in place of `say`, which counts once.
- So are some questions. The Gatekeeper on Frigis asks others each time: put in `prefer` lines for all of them, as [story.txt](../tools/playthrough/story.txt) does before `walk 050a17`.
- Puzzles that were solved with plain clicks (the engineering screen, for example) are recorded as `click X Y`.
- Add `expect CONDITION` for what the test is about. The comments with the changed states tell which flag to ask for.

How far this goes: missions and side stories that were recorded play back by themselves. A recording of the whole story does not. The four tries (each version's recording in each version, with the
Gatekeeper's lines and `replay 5` put in) all stopped on a journey: another ship had turned up, or none, so the story asked for another course than the
one that was recorded. Record the story in parts, each from a saved game, or put in the `course` by hand. `python tools/playthrough.py --targets win64 --script mertens-benyt-saved --record` records a run and plays the recording.

| Version | How it records |
|---|---|
| SDL, Windows with GDI, `dos-modern` | `--record FILE` (in DOS a name of 8 and 3 letters) |
| Web | `?record`; the page's button for the saved games downloads `recording.txt` with them |
| ScummVM | `trek_record` in `scummvm.ini`, or `tools/build_scummvm.py --run --record FILE` |
| Godot (afinalunity-godot) | `--record=FILE` after `--`; the two versions play each other's scripts |

The code is in [recorder.cpp](../src/platform/shared/script/recorder.cpp): it watches the mouse and the keys that the game takes, and what changes afterwards. It changes nothing in the game.
[view.cpp](../src/platform/shared/script/view.cpp) is what the player and the recorder both know of the screen.

## Many times, on every platform

```
python tools/playthrough.py --targets win64,win32,linux64,gdi32,web,scummvm,dos-modern --runs 10 --jobs 6
```

[playthrough.py](../tools/playthrough.py) starts the built programs without a window, each run with an empty directory for saved games, and prints a line for each.
A run has passed when the program ends by itself with exit code 0 after the script's last line and the credits. Logs and saved games stay in `build/playthrough/TARGET/NUMBER`.
The number of the run is also its `seed`. In DOSBox that is not enough: the game sets its random numbers anew from fixed values and from its clock, and DOSBox keeps the time exactly, so runs with different seeds were the same to the last line. There the number also makes the PC a little faster (250 `cycles` for each run), which gives different games. The last lines of the output say how many logs differ.

## Other endings and side stories

`story.txt` takes one way through the game, to the ending with the credits. The scripts in [tools/playthrough/branches](../tools/playthrough/branches) take others:

```
python tools/playthrough.py --targets win64 --branches --jobs 4
python tools/playthrough.py --targets dos-modern --script opening-warbird mertens-benyt-saved
```

| Script | What happens |
|---|---|
| `opening-warbird` | Picard ignores Pentara's hail, and her warbird is beaten |
| `opening-scout-lost` | Picard does not take the risk, and the scout ship is lost |
| `ending-shuttle` | Picard takes Riker's advice and fires on the warbird, and in the battle the refugees' shuttle is destroyed: ending 9 |
| `mertens-benyt-saved` | a weak phaser cuts the cable, the transporter takes it away, and Dr. Crusher wakes Dr. Benyt |
| `mertens-benyt-dies` | the phaser is set too high |
| `mertens-probe-chased` | the team leaves the station to chase the probe, and loses it |
| `mertens-core-medium` | with Dr. Benyt's code life support is secured, then the core is jettisoned: the middle end of the mission |
| `mertens-core-lost` | the core is jettisoned at once: the bad end of the mission |
| `ending-pulsar` | the dive to the black hole: ending 1, the ship is lost |
| `ending-ferengi` | in the nebula Picard fires first on a Ferengi who has done nothing: ending 6. The Ferengi comes in about one flight of seven, so the script tries up to 40 times |
| `ending-first-shot` | Picard fires first beside the Unity Device: ending 1 |
| `ending-surrender` | surrender in a battle: ending 4, shown as 1 |
| `allanor-firefight` | the team fires on the Chodak instead of surrendering, and is stunned |
| `ending-borg-fleet`, `ending-borg-race` | the two wrong choices at the Unity Device's panel: ending 10 |

A script that begins with `#after SECTION: COMMAND` continues the story: `playthrough.py` puts `story.txt` before it, up to that command of the section.
Not covered: ending 7 (firing first on a Klingon), because nothing in the game starts that battle; ending 2 (the team is lost on Allanor), for which no way was
found yet that a script can play; and the burnt scroll on Frigis.
What each ending needs is in [story-flow.md](engine/story-flow.md) §2.5. [The story tree](engine/story-flow.md#312-the-story-tree) shows every branch as a diagram, and which of them a script plays.

| Version | How it takes a script | Where the log goes |
|---|---|---|
| SDL | `trek CD --speed 100 --script FILE` | the console |
| Windows with GDI | `trekwin CD --speed 100 --script FILE` | `script.log` |
| Web | the links under "Watch the game play itself", or `?script=scripts/story.txt&speed=100&start` | the browser's console |
| ScummVM | `trek_script` and `trek_speed` in `scummvm.ini` | the console |
| `dos-modern` | `TREK --script FILE [--log FILE]` | `SCRIPT.LOG` |

**MS-DOS** has no `--speed`: the game reads the PC's own timer. DOSBox-X can run the whole PC faster (`turbo=true`), and `playthrough.py` does so. The story
then takes about 23 minutes. More `cycles` do not help: with 120000 it is slower than with 60000, because DOSBox has to do more for each second of the PC.
The driver reads the mouse and the keyboard as the game does: `dos-modern` is compiled with other names for the three functions that ask for them
([host.cpp](../src/platform/dos/modern/host.cpp)), and a key goes into the BIOS's buffer.

## Speed

`--speed N` (1 to 1000) makes the game's clock, its waits and its sound run N times as fast; the game itself does not know. Nothing is
skipped, so the game does the same work in less time. When the computer cannot keep up, the clock waits for the game: at 100 the real
speed is lower in battles. There is no sound above 1. `speed N` in a script changes it on the way.

## Commands

One command in a line; `#` starts a comment. A command waits until the game is ready for it.

| Command | What it does |
|---|---|
| `play on`, `play off` | while other commands wait: close talk boxes, answer questions, leave won battles, send a stopped ship on, press Engage again when damaged engines refuse the warp |
| `say TEXT` | take the next choice that contains TEXT, once |
| `prefer TEXT` | always take a choice that contains TEXT; the last wish goes first |
| `refuse TEXT` | take this choice only when nothing else is left |
| `forget` | drop these wishes. Without a wish, the choice that was taken least often is taken |
| `look`, `walk`, `talk`, `use`, `get` THING | an away mission; THING is an object's number (`060b02`) or its name; also `walk X Y` |
| `use ITEM on THING` | something of the inventory |
| ... `=> CONDITION` | after one of these: repeat it until the condition holds |
| `who N` | choose the member of the team: 0 Picard, 1 Riker, 2 Data, 3 Troi, 4 Worf, 5 Crusher, 6 La Forge |
| `phaser N` | the phaser's power, 0 to 15 |
| `bridge PLACE` | click a place of the bridge: `Turbolift`, `Astrogation`, `Conf. Lounge`, `Talk to Troi`, ...; with `=> CONDITION` again, with the last `say`, until it holds |
| `beam N ... ITEM ...` | in the transporter room: put these members on the pads (numbers as for `who`), pack these things (their ids), and beam down. Without any, only beam down |
| `course X Y Z` | choose a point on the star map: 20 * sector + cell, so sector 3-1-3, cell 9-14-16 is `69 34 76` |
| `warp N`, `engage` | the star map's speed and its Engage button |
| `target NAME` | in a battle: choose the ship whose name contains NAME, with the Tab key |
| `attack NAME` | in a battle: choose that ship and fire at it until it is destroyed or the battle has ended, also when the crew would leave it alone; with `=> CONDITION` until that holds, for example `=> disabled NAME` |
| `leave_battle` | press the tactical screen's Bridge button until the story lets the ship go |
| `difficulty easy`, `normal`, `hard` | the game's difficulty |
| `save N`, `load N` | the menu, slot 1 to 9 |
| `replay N` | up to N times after each `save`: when the game is lost, or a step fails, load the last `save` and go on behind it. When that did not help N times, the `save` before it is loaded, as a player would do: the Enterprise has about 260 torpedoes for the whole story, and a game saved without any can hardly be won |
| `settle` | wait until nobody walks or talks |
| `until CONDITION [within SECONDS]` | wait for the condition; the seconds are the game's, those of a battle do not count (it has 15 minutes of its own), and the time of a journey is added, for damaged engines make it slow |
| `await CONDITION [within SECONDS]` | the same, but goes on when it does not come. A recording has it for what somebody says and for the beginning of a battle, which can depend on chance |
| `expect CONDITION` | fail when it does not hold now |
| `state` | print where the game is and what is in the room |
| `beamto WW SS` | a shortcut for tests: sets the transporter's destination, as the story does. `say Transporter` and `bridge Turbolift => mode away` then go there. Some rooms are leftovers without a picture, or need the room before them: the game ends or crashes there (`NOT_TO_ENTER` in [story_scripts.py](../tools/story_scripts.py)) |
| `battle NN` | a shortcut for tests: from the bridge into the battle of screen NN of world 10 ([list](debug-monitor.md)), hexadecimal |
| `echo TEXT`, `seed N`, `speed N`, `wait MS`, `quit` | |
| `follow` | do not end at the end of the file: wait until somebody adds lines to it, with the game standing still. For trying things out |
| `watch DIR [MS]` | SDL only: from here on writes a picture every MS milliseconds of the game (250; 5000 in battles), and one whenever the script, the room or the words on the screen change, and logs every sound and film. DIR must exist. The format is in [watch.cpp](../src/platform/sdl/watch.cpp); `tools/compare_watch.py` of afinalunity-godot compares it with what the C# version shows |
| `click X Y`, `rclick X Y`, `move X Y`, `drag X Y X Y`, `key NAME`, `hold NAME`, `release NAME`, `shot FILE.bmp` | plain mouse, keyboard and screen |

Conditions, each also with `not`: `mode NAME` (bridge, away, astro, transporter, tactical, engineering, choice, talk, admin, busy), `world WW [SS]`
(numbers of world and screen, hexadecimal), `enemy NAME` (such a ship is in the battle), `disabled NAME`, `state ID N`, `active ID`, `gone ID`, `have ID`, `here ID`, `crew N`, `quiet`, `arrived`,
`said "TEXT"`, `won`.

[tools/playthrough](../tools/playthrough) has the script; [player.h](../src/platform/shared/script/player.h) is the interface of the code. What the numbers mean is in
[world-database.md](engine/world-database.md); the story's steps are in [story-flow.md](engine/story-flow.md).

## When a battle knocks out the engines

A battle can leave the warp core without power. The star map then gives at most warp 1 and refuses Engage ("warp unavailable"), as in 1995. Two things matter here:

- The ship repairs itself on the bridge, in the computer and in Engineering (`SHIPUNIT::update_power`), but not while the star map is open.
- Closing the star map without engaging loses the course that came with an order. The place stays in the list of destinations at the bottom of the bridge.

The script used to press Engage six times on the star map and then close it, so the ship never left. After the battle at Outpost 543 that meant the Bortas never
called, and every replay from that saved game ended the same way. Now it closes the map at once, waits on the bridge until the engines are repaired, clicks the first
of the destinations and engages again (`resume_flight` and `resume_course` in `src/platform/shared/script/player.cpp`). The command `state` prints the engines and the damaged units.
