# Space combat

The battles are driven by the same script data as the adventure, plus a native 3D flight engine and a small AI bytecode, TACTICS. The full address-level reference is [`sttng_ovl_internals.md` §3](../sttng_ovl_internals.md#3-space-combat-space-engineer-the-3d-library). This page is the implementor's summary. It links to [engineering.md](engineering.md) for ship systems and [3d-assets.md](3d-assets.md) for models.

## How the story starts a battle

1. A COMMUNICATE result posts a pending hail: type, `(conversation, situation)` and target ([script-vm.md](script-vm.md#4-results)). Nothing happens straight away, and the script keeps running.
2. The bridge loop consumes the hail (`bridge_0616d9`):
   - Types **0xa** and **0x10** set `combat_screen = conversation` and return **mode 7**.
   - Type **0x11** only selects the battle.
   - For these types, the "conversation" field is a **screen number in world 0x10**.
3. The starmap can also force a battle: `astro_04fe29` selects screen 0x50.

The combat screen is saved in the enterprise save block, so a pending battle survives a save.

## World 0x10: one screen per battle

Each screen of world 0x10 is a battle, and each object on it is a participant. Participants are ordinary VM objects, with lists, state and PhaserData. `geoload_095753` builds the battle [dec]. For each object:

1. **Class from the name prefix**, compared case-insensitively:

   | Prefix | Class | Prefix | Class |
   |---|---|---|---|
   | chodak | 0 | ferengi | 5 |
   | romulan | 1 | starbase | 6 |
   | enterprise | 2 | garidian | 7 |
   | klingon | 3 | shuttle | 8 |
   | probe | 4 | mother | 9 |

   There is also class 10 (`bx`). `enter`, `exit` and `warp` are invisible marker objects. The Enter marker's USE list runs when the battle is built.
2. **Only active objects (flag 0x20) spawn.** Scripts choose the line-up by activating and deactivating objects.
3. **Exactly one class-2 object is the player.** If there is none, the error is "Screen has no enterprise alias".
4. Every other ship targets the Enterprise first.
5. **Strength** comes from PhaserData (object +0x44), scaled by **difficulty** (`0x18955c`): 0 halves it and 2 doubles it. The Enterprise is never scaled. The object's state (1–5) sets its alert or shield state, and its timer schedules events.
6. **Music** is chosen by the hostile class (`gl_075090(0x38–0x3d)`).

The capability bits per class pick the assets and behaviour:

| Bit | Meaning |
|---|---|
| 0x200 | Has phasers |
| 0x400 | Has torpedoes |
| 0x800 | Has a damaged-texture set |
| 0x1000 | Has its own debris pieces |
| 0x4000 | Has a TACTICS script (`<cls>.bin`) |
| 0x8000 | Has a low-detail model |
| 0x8000000 | Starts friendly: Klingon, mother, Ferengi, starbase and shuttle |

Every ship is a 0x7ec-byte ENTITY, and every ship runs the [engineering simulation](engineering.md): the Enterprise with its 35 units, the others with the generic 20.

## TACTICS AI

`<cls>.bin` files, plus per-object overrides (`tybak.bin`, `pentara.bin`, `pentara2.bin`, `brodnack.bin`, `romulan2.bin`, selected by object id from table `0x1680b8`), are scripts compiled to a token stream:

- a `"TACTICS"` header of 0x6b bytes;
- then tokens of the form `{u32 kind, u32 subtype, u32 len, payload[len]}`.

| Kind | Meaning |
|---|---|
| 0 TEST | Pushed onto the ship's event queue as a persistent watcher (10 slots). When it passes, the token after it runs. |
| 1 ACTION | |
| 2 BRANCH | GOTO, GOSUB, SWITCH, ONCE forms, SET_IDLE, OPPOSE |
| 3 PAGE | The end of a named page. The page named `kernel` is the default target. |

The subtype numbers follow the lexer table at `0x165b6c` (BUTTON, PUSH, POP, GOTO, …, WARP, OPPOSE = 1–0x2d). discully's `Tactic.py` uses the same numbering. Many subtypes are not implemented in the shipped game; they print `TACTIC> ERROR: Unknown or unimplemented`. The implemented list is in [internals §3.5](../sttng_ovl_internals.md#35-the-tactics-bytecode-vm-spacetacticscpp).

**The hybrid AI.** While a ship has no live target, its TACTICS script ticks every 0x12 clock units (60 ms). Once it is engaged, native code takes over the dogfight. That code works on distance and timers, re-thinks every 0x5af (5 s), and is randomised by difficulty. Scripts therefore direct the approach, hails, cloaking and story beats, and C code does the fighting. For the Enterprise, either its own `enterprs.bin` or the native AI runs, depending on two control-mode flags.

## The frame loop

`geoload_094c83(ship)` runs for each live ship. It calls the engineering tick `gl_0727c6`, then the effects, then the AI for that ship's class. The starbase (class 6) and the mother ship (class 9) have extra hooks.

## Combat events feed back into the VM

Battle events run the participant's PhaserData lists with context `{action 6, my = object}`:

| Event | List |
|---|---|
| Disabled: hull below its threshold but above 0 | **STUN**, once |
| Destroyed | **KILL**; the object is deactivated |
| Battle start / end markers | Enter / Exit **USE** |

Those lists issue COMMUNICATE hails that combat handles itself:

| Hail | In combat |
|---|---|
| 7 | Hail on the viewscreen, repeated until answered |
| 8 | Audio cue 0x5a |
| 0xb | Chain to another battle screen |
| 0xc | Release the story combat lock through `ai_07865d` |
| 0xd | End combat, back to the bridge |
| 0xf | Set the story combat lock through `ai_0785e7`, which sets `0x210dc0` |
| 0x10 | Every ship warps out on staggered timers |

Objects named "*First shot", "Unlock Check" and "*Force Bridge" are script-only participants that use this mechanism.

## How a battle can end the game

When the Enterprise loses a battle, the game always ends with **code 1** ("We have lost contact with the Enterprise…"). Combat sets the exit code `0x210ae8 = 0x1fe` when the Enterprise is destroyed, life support stays at 0 for 20 s, or the auto-destruct countdown runs out [dec].

A participant's KILL or USE list can also send SCREEN 254. `audio_076ca6` turns that into the script's own code: 6 and 7 for firing first on Ferengi or Klingons, 9 for destroying the Garidian shuttle.

The log texts for codes 5, 8 and 11–14 ("destroyed by a Bird of Prey…") exist, but nothing in the binary or the scripts produces them. Details and addresses: [story-flow.md § 2.5](story-flow.md#25-how-the-game-ends-screen-254).

The Klingon first-shot record `104504` places its stop flag on the state reset preceding the ending or the
unlock. The Godot VM applies that stop after the entry's remaining result to preserve both scripted outcomes.

## Battle list (world 0x10)

```
01 test arena   02 Klingon   03 Romulan   04 Probe   07/08 mixed fleets   10 Shuttle + Garidian
20–29, 33, 40, 41, 46, 47, 53  Romulan encounters    30–32 Ferengi (30: *First shot)
34–39, 44 Chodak / probes     42, 43 Garidian (+ Chodak)   45 Klingon (*First shot)   50 Starbase
51 three Romulans (+ Unlock Check)                    52 Mother + Klingon (finale)
```

## Open questions

These are listed in [internals §5](../sttng_ovl_internals.md#5-not-verified--open):

- the two LOD distances;
- the per-class value in `0x16808c`;
- capability bit 0x2000;
- how callers use the pending state left by hail 0xe;
- the exact handling of some TACTICS payload fields, including OPPOSE.

Bit 0x1000 is now resolved as "own debris models" ([3d-assets.md](3d-assets.md#debris)).

## In the Godot engine

Open **Tactical** on the bridge or wait for a story encounter. The tactical console uses `SPC00A.PIC` and the
extracted ship, weapon and debris models. Click a contact on the scanner or in the camera view to select it.
The Engineering button shows the Enterprise's unit readouts and power targets.

| Control | Action |
|---|---|
| **WASD**, **Q/E**, **+/−**, **X** | Turn, roll, adjust impulse speed or stop |
| **T**, **V** | Cycle targets or change the camera |
| **Space** or right-click the camera | Fire the selected weapons |
| **H** or **Enter** | Answer a pending hail or hail the target |
| **Z**, **L**, **C** | Shields, weapons lock and delegated control |
| **F1–F5**, **1–3** | Alert level and torpedo spread |
| **G**, **B**, **Esc** | Request warp, return to the bridge when the encounter allows, or open the admin menu |
| **Shift+Delete** | Start or cancel the auto-destruct countdown |

`tools/classic_data.py --only combat` decodes all 17 TACTICS programs, the engineering templates, alert
presets and combat cues. The shared VM runs the battle's object lists and ending codes. Active combat saves
include the participants, flight state, projectiles, script watchers and pending hails. The Enterprise's
systems also persist outside battle, where they affect warp and receive starbase repairs.

**Units.** TACTICS distances (PROXIMITY, WAY tests), waypoint offsets and SPEED values are in the same raw units as the participants' object x/y/z: entity positions live at +300 and are compared raw, for example by the collision check (`lib3d_0b81ec(ship+300, target+300)`) [dec]; PROXIMITY is assumed to use the same distance [inf], SPEED stores the raw value at entity +0x190 (`tactics_07e85f`) [dec], and the native AI sets raw speeds of 500, 700 and 999 [dec `rest.c` ~59133]. The Godot battle scales positions by 0.1, so TACTICS values use the same 0.1 (`SpaceBattle.TACTICS_SCALE`).

The flight controls, native dogfighting and damage rates are approximations. The tactical console has a
playable layout using the original art. DOSBox frame and timing comparisons remain open.

## `tactics_080e90` entry sequence (0x80e90) [dec, read this session]
`space_08166c`; sync the SpcEnv `+0x75` flag with the difficulty (`DAT_0018955c`: 0 -> 1, 1/2 -> 0, tracked in `DAT_0016642c`); `mech_06b8c6(SpcEnv+0x90)` when `SpcEnv[0]==0`; when `+0x75` is set and any enemy in the contact list `DAT_00211380` (entry flag `+0x2b & 8` clear) exists: `anim_07a560`, `anim_0794a0`, `anim_079164`, set unit 0xe3c/0xe90 `+4` to 100, switch the anim set to 4 (`anim_07a2cc`). Then `camera_08f5ed`, mode `DAT_00210ae8 = 7`, AI (`ai_07865d`, or `ai_0785e7` when `DAT_00210dc0`), `geoload_095059(count-1)` (load enemy geometry), `scanner_0932db`, `camera_08f86e`, `camera_08f3d6(player,0)`, draw (`mech_06b8c6`, `anim_0794f3/079303/07a025`, `ai_078440`), `space_0827c4` (the main combat loop), `mech_06aa01` when engineering is flagged, `space_08136a`, `DAT_00167744 = mode`. Returns the next mode. The combat loop (`space_0827c4`), the 3D camera/geometry (`camera_*`, `geoload_*`, `scanner_*`) and the AI (`ai_*`) are not ported; this is the largest unported subsystem.
