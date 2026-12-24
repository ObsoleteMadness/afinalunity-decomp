# Star Trek: A Final Unity — engine reference for implementors

These documents describe how the original DOS engine (`STTNG.OVL`) works. They are written so that someone can build a new engine that runs the original data and behaves the same way. They cover the data the game loads, the rules the engine applies to it, and the timing and UI behaviour a player notices.

The sources are:
- The binary, reverse-engineered with Ghidra and Capstone (see [`.claude/skills/reverse-engineering/SKILL.md`](../../.claude/skills/reverse-engineering/SKILL.md) for how to set that up).
- The ScummVM `unity` engine (`vendor/unity`), an incomplete open-source reimplementation.
- discully's file-format tools (`vendor/afinalunity`).
- Our Godot engine (`game/core/script_vm.gd`, `game/core/game_state.gd`).

Where these sources disagree, the binary wins. Each place where ScummVM or our engine differs from the binary is called out under the heading **Differences**.

## How each claim is known

| Tag | Meaning |
|---|---|
| **[asm]** | Confirmed in the disassembly |
| **[dec]** | Read in Ghidra's decompiled C |
| **[data]** | Checked against the shipped data files |
| **[scummvm]** | Taken from ScummVM and not re-checked in the binary |
| **[inf]** | Inferred; not directly verified |

Addresses are virtual addresses in the flat image made by `tools/re/le_loader.py`: code at 0x10000, data at 0xf0000. A name such as `talk_0afd5f` means the function at 0xafd5f, inside the source module `newobj\talk.cpp`. Module names come from the assert strings in the binary.

## Documents

| Document | Covers |
|---|---|
| [file-formats.md](file-formats.md) | Every shipped file type, what loads it, and where its layout is documented |
| [world-database.md](world-database.md) | Worlds, screens, objects, startup records, walk polygons, advice, `trigger.dat` |
| [script-vm.md](script-vm.md) | The .bst record VM: entries, conditions, results, timers, triggers, the action queue |
| [../debug-monitor.md](../debug-monitor.md) | Manual of the original's debug monitor in the SDL build, with the worlds, screens and [all objects](../debug-monitor-objects.md) |
| [../debug-tools.md](../debug-tools.md) | F10 debug menu, the map editor and the screen-data overrides for fixing polygons against HD plates |
| [vm-functions.md](vm-functions.md) | Every function in the VM modules (converse, loader, screen, result, trigger, object, diff, talk): address, purpose, Godot counterpart |
| [conversations.md](conversations.md) | The conversation runner, response states, talk strings, voice selection |
| [ui-windows.md](ui-windows.md) | The window toolkit, speech bubbles, the dialogue choice list, menus (turbolift, hail, replay) |
| [astro-and-computer.md](astro-and-computer.md) | The galaxy database, astrogation state, the ship's computer library |
| [save-games.md](save-games.md) | The `SAVEGAME.n` block layout |
| [space-combat.md](space-combat.md) | Battles: world 0x10, ship entities, TACTICS AI, combat hails |
| [engineering.md](engineering.md) | The ship-systems simulation: units, power, damage, hit zones, alert levels |
| [fvf-codec.md](fvf-codec.md) | The FVF movie codec: block decoder opcodes, palettes, blitters, SVGA bank switching; trek `lib/fvf.c`, `platform/dos/fvflock.c` (Watcom C 9.5) + `platform/dos/fvfcodec.asm` |
| [3d-assets.md](3d-assets.md) | `.3dv/.3dr/.pcN/.mtl/.mtr/.dmg` formats and the glTF converter for Blender and Godot |
| [ui.md](ui.md) | Screen layouts, the cursor sheet and modes, the away-mission panel, item cursor, tricorder and admin rects, and an index of which sprite/MRG each function opens |
| [away-mission.md](away-mission.md) | Walk regions, the portal-graph path search, heading codes, walking around objects, phaser fire and the beam animation |
| [sound.md](sound.md) | Sound file kinds, the VM sound-id table (500–559), every direct sound call, voices and the away-mission ambience tables |
| [debug-and-launch.md](debug-and-launch.md) | `STTNG.EXE` stub, `STTNG.INI` keys, absence of command-line switches, the dormant mono-monitor debug menu and how to patch it on, and ways to reach a scene in the original |
| [transporter.md](transporter.md) | The transporter room: controls, pads, walk paths, scan view, auto-assembly |
| [story-flow.md](story-flow.md) | How the story is stored and run (triggers, controllers, flags), every mission, branch and ending, and a test plan |
| [puzzles.md](puzzles.md) | Each away mission's puzzle chain: steps, objects, failure states and the flags they leave |

The deeper evidence for the VM and combat, with record-by-record addresses, is in [`docs/sttng_ovl_internals.md`](../sttng_ovl_internals.md). These documents summarise it and add what was found later.

## Architecture in one page

`STTNG.EXE` is a 16-bit launcher. It sets up DOS/4GW virtual memory and runs `STTNG.OVL`, which contains the whole game. The game is a single-threaded loop. Each **mode** owns the screen and runs its own loop until it returns the number of the next mode:

| Mode | Loop | Notes |
|---|---|---|
| 0 | Bridge | Hails, viewscreen, crew stations, turbolift. Consumes pending hails (see [space-combat.md](space-combat.md)). |
| 1 | Transporter room / away team | The away mission runs inside this loop. |
| 7 | Space combat | Returned by the bridge when a hail of type 0xa or 0x10 is pending. |
| 9 | Engineering | The systems screen. In this mode, the pause flag stops the simulation. |
| 10 | Holodeck | Save / load / options. Needs a working computer core (see [engineering.md](engineering.md)). |

The turbolift and transporter menus return these numbers directly ([ui-windows.md](ui-windows.md)). The starmap (astrogation) and the computer library are panels opened from the bridge.

All game logic, on the ship and on away missions, is data. It is stored in `.bst` record trees that the **script VM** interprets ([script-vm.md](script-vm.md)). Battles are also VM data: world 0x10 holds one screen per battle ([space-combat.md](space-combat.md)).

### Object ids

Every scriptable thing is an **object** with a 24-bit id `0xWWSSNN` (world, screen, index). File names use it: `o_WWSSNN.bst`.

| Id | Meaning |
|---|---|
| `0x0000NN` | Crew: 0 Picard, 1 Riker, 2 Data, 3 Troi, 4 Worf, 5 Crusher, 6 La Forge, 7 Carlstrom, 8 Butler |
| `0x0070NN` | Inventory items |
| `0x5fSSNN` | Enterprise (bridge, transporter room, and similar) |
| `0x10SSNN` | Combat world: SS = battle, NN = participant |
| `0x10` (as a condition or target) | "Any away-team member" / "the current speaker" (context dependent) |
| `0x2n` / `0x3n` (conversation targets) | Crew n aboard / crew n only if on the away team |

World numbers: 2 Allanor, 3 Morassia, 4 Mertens Orbital (Cymkoe IV), 5 Frigis, 6 Unity Device, 7 Horst III, 8 Frigis 2, 0x10 combat, 0x5f Enterprise [data].

### The clock: 0x123 units = 1 second

The global clock `0x159554` drives every timer in the game. The engine reprograms PIT channel 0 with divisor 0x4000, which gives 72.83 interrupts per second (`win_0358be(0x4000)` at startup; divisor 0, the 18.2 Hz BIOS default, at exit) [dec]. The interrupt handler at 0x358e7 adds **4** to the clock on each interrupt. It chains to the BIOS handler on every 4th interrupt [asm]:

```
0x358f1  add dword ptr [0x159554], 4
0x358f8  inc dword ptr [0x159558]
0x358fe  and dword ptr [0x159558], 3     ; every 4th tick -> old INT 8
```

So the clock runs at 72.83 × 4 ≈ **291.3 units per second**, and the constant **0x123 (291) that appears everywhere is one second**. The FVF movie player confirms it: frame = `(now − start) × 15 / 0x123`, which is 15 fps [dec `fvfaudio_017fd0`].

ScummVM treats 0x123 as milliseconds. It is not. Useful conversions:

| Clock units | Seconds | Where |
|---|---|---|
| 0x12 | 0.06 | TACTICS script tick per ship |
| 0x48 | 0.25 | Key repeat, "Time Paused" blink |
| 0x61 | 0.33 | Screen-change delay in the SCREEN result |
| 0x123 | 1.0 | Object timers, trigger timers, engineering damage ticks |
| 0x451 | 3.8 | Admin-menu timeout loop |
| 0x5af | 5.0 | AI re-think, engineering report interval |
| 0x110d | 15.0 | Trigger type 3 delay |
| 0x16bc | 20.0 | Life-support failure countdown before game over |

Modal menus freeze game time. The admin menu saves the clock before it opens and writes it back afterwards. The elapsed time is passed to `sprite_02754c`, probably to shift sprite animation timers [dec `adminmnu_01200d`; the sprite call is inf].

## Known differences in our Godot engine

These are places where `game/core/script_vm.gd` did not, or still does not, match the binary. Each is described in the linked document.

1. **Fixed 2026-12-11. Object timers** used to count down in 0.291 s steps and fire once. They now run the TIMER list every `timer` **seconds** and repeat while the object is active on the current screen, as `object_0a7be9` does. See [script-vm.md § Timers](script-vm.md#5-object-timers).
2. **Fixed 2026-12-11. Conversation replies** used to play every TEXT block. Now one is picked **at random**, as the binary does (`rand % count`). The exception is a 0xfd-character first block ending in `>`, which continues into the second. See [conversations.md § Replies](conversations.md#4-the-reply).

   Both fixes have regression tests in `game/dev/vm_rules_test.tscn`.
3. **Still open. Proximity triggers** with no `to` object use fixed coordinates in the binary; ours needs both objects. See [script-vm.md § Triggers](script-vm.md#6-triggers).
4. **Still open. GENERAL action 2** (reveal a starmap entry: sets bit 0x10 of the star table entry) raises an unimplemented VM error. In the binary, it marks a starmap entry as known [dec `result_0a471b`]. Godot implements actions 1 (advance the warp-out movie on the next departure) and 7 (repair the Enterprise). See [script-vm.md § Results](script-vm.md#4-results).
5. **Partly done. Screen 254** (the end of the game) raises `game_over(code)` when a presenter is connected. `ScriptVM.ending_kind(code)` gives the credits or Admiral's-log response to show. The game currently raises an unimplemented screen error for these endings. See [story-flow.md § 2.5](story-flow.md#25-how-the-game-ends-screen-254). `game/dev/story_test.gd` checks every ending script.

The earlier list of VM fixes (DO UNTIL, how-close, skill, stunned, occupancy, hails) is in [`sttng_ovl_internals.md` §2.4](../sttng_ovl_internals.md#24-validation-of-gamecorescript_vmgd); those are already fixed.

6. **Found 2026-12-12 (UI, not yet fixed). Right-click mode order.** The original cycles Look → Use → Walk → Talk and skips Walk when the screen forbids walking; `away.gd` cycles Look → Use → Talk → Walk. See [ui.md §3](ui.md#3-the-four-modes).
7. **Found 2026-12-12 (UI, not yet fixed). Busy cursor speed.** The original advances the 15 wait frames at most once per 100 clock units (about 3 fps); `engine.gd` uses 12 fps. See [ui.md §2](ui.md#2-cursors).
8. **Found 2026-12-12. Pathfinding.** The original walks a portal graph of region polygons and keeps the shortest complete route, snapping off-floor clicks to the nearest region edge. See [away-mission.md](away-mission.md#2-pathfinding); our planner was not compared.
