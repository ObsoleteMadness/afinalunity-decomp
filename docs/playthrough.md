# Playing the game from a script

The SDL version can play itself: `--script FILE` reads commands from a file, and `--speed N` runs the game N times as fast.
[tools/playthrough/story.txt](../tools/playthrough/story.txt) plays the whole story, from the start to the credits.

```
trek.cmd release --speed 100 --script tools/playthrough/story.txt --save build/playthrough
```

The spoken lines, the choices and the steps are printed. The program ends with exit code 0 after the credits, and with 3 when a step
does not have the result that the script expects, again and again; then it prints where the game is and what is in the room.

- Use an empty `--save` directory: the script saves in slots 1 to 9 as it goes.
- Every step goes through the mouse and the keyboard, as a player's would. The script changes nothing in the game's state. There is one
  exception: a battle that does not end is closed before a saved game is loaded (see `replay`).
- `seed 1` makes the random numbers start alike, but the battles still differ from run to run, because they depend on the time.
  A battle can be lost, and a drone can catch the team; `replay` then goes on from the last saved game, and prints a line that starts with `--`.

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
| `course X Y Z` | choose a point on the star map: 20 * sector + cell, so sector 3-1-3, cell 9-14-16 is `69 34 76` |
| `warp N`, `engage` | the star map's speed and its Engage button |
| `leave_battle` | press the tactical screen's Bridge button until the story lets the ship go |
| `save N`, `load N` | the menu, slot 1 to 9 |
| `replay N` | up to N times after each `save`: when the game is lost, or a step fails, load the last `save` and go on behind it |
| `settle` | wait until nobody walks or talks |
| `until CONDITION [within SECONDS]` | wait for the condition; the seconds are the game's, and those of a battle do not count (it has 15 minutes of its own) |
| `expect CONDITION` | fail when it does not hold now |
| `state` | print where the game is and what is in the room |
| `echo TEXT`, `seed N`, `speed N`, `wait MS`, `quit` | |
| `follow` | do not end at the end of the file: wait until somebody adds lines to it, with the game standing still. For trying things out |
| `click X Y`, `rclick X Y`, `move X Y`, `key NAME`, `hold NAME`, `release NAME`, `shot FILE.bmp` | plain mouse, keyboard and screen |

Conditions, each also with `not`: `mode NAME` (bridge, away, astro, transporter, tactical, engineering, choice, talk, admin, busy), `world WW [SS]`
(numbers of world and screen, hexadecimal), `state ID N`, `active ID`, `gone ID`, `have ID`, `here ID`, `crew N`, `quiet`, `arrived`,
`said "TEXT"`, `won`.

[tools/playthrough](../tools/playthrough) has the script; [player.h](../src/platform/shared/modern/player.h) is the interface of the code. What the numbers mean is in
[world-database.md](engine/world-database.md); the story's steps are in [story-flow.md](engine/story-flow.md).

## When a battle knocks out the engines

A battle can leave the warp core without power. The star map then gives at most warp 1 and refuses Engage ("warp unavailable"), as in 1995. Two things matter here:

- The ship repairs itself on the bridge, in the computer and in Engineering (`SHIPUNIT::update_power`), but not while the star map is open.
- Closing the star map without engaging loses the course that came with an order. The place stays in the list of destinations at the bottom of the bridge.

The script used to press Engage six times on the star map and then close it, so the ship never left. After the battle at Outpost 543 that meant the Bortas never
called, and every replay from that saved game ended the same way. Now it closes the map at once, waits on the bridge until the engines are repaired, clicks the first
of the destinations and engages again (`resume_flight` and `resume_course` in `src/platform/shared/modern/player.cpp`). The command `state` prints the engines and the damaged units.
