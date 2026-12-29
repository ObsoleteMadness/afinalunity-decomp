# STTNG.EXE / .OVL internals: the script VM and space combat

This is the address-level evidence behind `src/`. It covers three things:

1. How the shipped program files fit together.
2. How the game's script interpreter (the "VM") runs .bst game logic.
3. How the 3D space battles are built and run.

Every address below is a virtual address in the image produced by `tools/re/le_loader.py`. The image is loaded at its preferred bases: code at 0x10000, data at 0xf0000. Function names such as `result_check_condition` mean the function at 0xa5939, which the linker placed inside `newobj\result.cpp`. Source file names come from the `__FILE__` strings in the binary's assert messages.

How each claim is known:
- **[asm]**: confirmed in the disassembly.
- **[dec]**: read in Ghidra's decompiled C.
- **[data]**: checked against the game's own data files.
- **[inf]**: inferred, not directly verified.

---

## 1. The program files

| File | Format | What it is |
|---|---|---|
| `STTNG.EXE` (24 KB) | 16-bit DOS, Watcom C/C++16 1994 | Launcher only. It runs `MEMCHECK.OVL` first, which prints XMS/EMS/int15 memory reports. It then writes `DOS4GVM` settings for a 16 MB swap file (`VIRTUALSIZE#16384`, or the contents of `VMM.INI` if present) and execs `STTNG.OVL`. It warns "Running under Windows -NOT RECOMMENDED-". [strings] |
| `STTNG.OVL` (2 MB) | DOS/4GW-bound LE, Watcom C/C++32 | **The entire game.** It has two objects. Code is at 0x10000 (0xd889a bytes) and data at 0xf0000 (0x1821b0 bytes). There are 29,680 internal fixups. The entry point 0xb2554 is Watcom `cstart`, which is a `jmp` over the runtime copyright banner. [asm] |
| `MEMCHECK.OVL` | DOS/4GW-bound LE | Tiny memory probe that `STTNG.EXE` runs before the game. [strings] |
| `PLAYER.OVL` | DOS/4GW-bound LE | HMI SOS sound-test player. Only `SETUP.EXE` uses it, to play `AUDIO.TST` through `hmidrv.386`/`hmidet.386`. The game never loads it. [strings] |

These .OVL files are not overlays in the DOS sense. Each is a complete, separate protected-mode program that gets exec'd.

**Gotcha when loading the LE.** `STTNG.OVL` starts with a 0x352a4-byte DOS/4GW stub, followed by a second (inner) MZ header. The LE "data pages offset" field (0x42e00) counts from that **inner** MZ at 0x352a4, not from the start of the file. If you get this wrong, the image is shifted and string cross-references stop resolving. That was the first failure mode during this work. `tools/re/le_loader.py` handles it: it finds the MZ whose `e_lfanew` points at the LE header.

### Module map of STTNG.OVL

Address ranges below are derived from the assert strings. Watcom links whole object files contiguously, so each range is one source file.

| Range | Module | Role |
|---|---|---|
| 0x115fe–0x14ae8 | `main\` adminmnu, config, shiploop, sttng | Startup, menus, main loop |
| 0x14ae8–0x36f51 | `lib\` dounzip/inflate, fvfaudio, movie, newwins, resmgr, sounds, sprite, win, lists | Engine services. FVF movies, `.MRG` resource manager, windows, sprites |
| 0x36f51–0x4201e | `objects\` awayteam, awaycurs, regions, tricord; `movement\` phasanim | Away-team mode |
| 0x44776–0x5f262 | `astro\` astro, astgrid, computer, fractal, universe… | Starmap and ship's computer |
| 0x5f5b1–0x6a1ed | `bridge\` bridge, viewscr, holodeck, sensor, speeches, transprm | Bridge mode |
| 0x6a934–0x77fff | `engineer\` mech, damage, gl, audio, ai, units | Ship systems, power and damage simulation, combat event hooks |
| 0x78830–0x9a387 | `space\` tactics, space, spcutil, weapons, texture, flight, camera, scanner, shields, geoload, menu, exit, help, anim, fx, stars | **Space combat** |
| 0x9a789–0x9a8fb | `3d\sttng3d` | Glue to the 3D library (`3DALLOC` allocator) |
| 0x9c05f–0xafd5f | `newobj\` converse, loader, screen, result, trigger, object, diff, talk | **The script VM** |
| 0xb0acc–0xe889a (exclusive) | Linked library region | Watcom runtime, 3D renderer and image loaders, UVBELib and DOS video support, HMI SOS, and the FVF video decoder. |

### Linked library source

The library region is in `src/` too; [`src/README.md`](../src/README.md#match-target-and-measurement) has the figures of how much of it matches.

| Code | Where it is | Built with |
|---|---|---|
| 3D library (lib3d) | `src/3d/*.c` | [asm] The game's own compiler with its optimised flags (Watcom 10.0 `-5s -oneatx -s`) |
| FVF movies | `src/lib/fvf.c`, `src/platform/dos/fvflock.c`, `src/platform/dos/fvfcodec.asm`; see [fvf-codec.md](engine/fvf-codec.md) | Watcom C 9.5 |
| HMI SOS sound | `src/platform/dos/sos*.c`, `sosdrv.asm`, `sostimer.asm`; see [sound.md](engine/sound.md) | Watcom 10.0 `-5s -od -s` |
| SciTech UVBELib/Lite and PM/Lite | `src/platform/dos/uvbelib.c`, `pmlite.c`, `_pmlite.asm` | Watcom 10.0 `-onatx -5s -s` |
| Watcom C runtime | not in `src/`: linked from the compiler's own libraries | |

### SciTech video and window code

The DOS overlay contains **UVBELib/Lite 5.1a**, dated May 06 1995. The SciTech copyright at `0x101714`, the driver signature at `0x101778`, and the invalid-driver diagnostic at `0x101a5c` match `UVCONFIG.EXE` in SciTech's `uvbe51a/BIN.001` byte for byte. The vendor utility identifies its own library as UVBELib/Ultra and is dated May 02 1995. The two fatal messages in `main/sttng.cpp` belong to the game's startup code.

SciTech's `SVTEST.C` identifies the install and cleanup entry points as `UV_install` (`0xb20b4`) and `UV_exit` (`0xb2038`). The SNAP source contains the same Lite banner and shows how the loader validates `UNIVBE.DRV`, moves it into real-mode memory and filters the Lite mode list. The archived source uses the 6.70 version header, a three-argument install API with `UV_ok == 0`, and hooks both INT 10h and INT 2Fh. The 5.1a overlay uses two arguments, returns 1 on installation success and restores only INT 10h. Use the SNAP implementation to identify operations, with the 5.1a binary as the reference for the driver layout, ABI and behavior.

The DOS startup and shutdown call the reconstructed [`uvbelib.c`](../src/platform/dos/uvbelib.c). [asm] The 5.1a installer uploads the driver at `0xb23c1`, then sets the Lite flags and filters modes in the temporary buffer at `0xb2486`–`0xb24a2`. The overlay makes no second upload. After installing the INT 10h handler, a successful six-bit DAC request sets bit 0 of the resident word at driver offset `0x15a`.

The SNAP DOS Lite installer packages prebuilt Watcom 10 DOS32 `UVBE_LT.LIB` and `SUVBE_LT.LIB` as `UVBELIB.LIB` and `SUVBELIB.LIB`, alongside their DOS/4GW PMODE libraries. `mklib.bat` runs Wise to produce the installer. The archive's UVBELib 7 build instead builds the SNAP/Nucleus compatibility library from `src/vbecore` with Watcom 11. The archived legacy `src/univbe/makefile` builds UniVBE tools and has no standalone Lite library target.

The DOS mode and bank routines in [`lowlevel.asm`](../src/platform/dos/lowlevel.asm) use the mode IDs from `CHIPSETS.H` and the BIOS calls and packed field offsets from `VESAVBE.C` and `VESAVBE.H`. Those interfaces explain the shared mode values and register conventions. The game's scanline bank tables and DPMI setup are specific to its assembly path.

The linked helpers used by UVBELib match interfaces and implementations in SciTech's original PM/Lite 2.1 C source and assembly. [asm] Examples include `PM_allocRealSeg` at `0xc2568`, `PM_int86x` at `0xc26ec`, `PM_memcpynf` at `0xc28ac`, and `PM_memcpyfn` at `0xc28d2`. The archived DOS/4GW `PMODE.LIB` linked with Watcom 10.0a using the register C runtime, and its DOSBox probe obtained a VBE 2.0 controller block and read the real-mode INT 10h vector. This covers the protected-mode support library. The exact UVBELib/Lite 5.1a installer source remains missing.

The window comparison found no MegaVision source match. MegaVision's `TWindow` derives from `TGroup`, which dispatches virtual `TView` events through pre-process, focus and post-process phases. The game's `newwins_dispatch` walks child and sibling pointers, calls per-window handler tables and uses frames from `dialog.mrg`. The separate `lib/win` module manages the monochrome debug display. MegaVision class names and distinctive dialog strings were absent from the overlay string scan.

---

## 2. The script VM (`newobj\`)

The VM has no instruction pointer, registers or opcodes. Each .bst file is a tree of typed records. The engine loads that tree into linked lists of structs once, then *interprets the lists*. There is one condition evaluator, and a 13-entry function-pointer table dispatches the result records.

### 2.1 Record encoding (loader.cpp)

Every record begins with a 16-bit tag `0x11TT`. discully's `Block.py` reads this as two bytes, `type` then `0x11`. The engine compares the whole word [asm `loader_load_object_file` subtracts 0x1101; `MajorOrd::loader_read_entry` compares 0x1106–0x1127].

| Tag | Record | Loader | Runtime slot (byte at +0xb) | Alloc size |
|---|---|---|---|---|
| 0x1100 | OBJECT | `loader_read_object_header` | n/a | 0x108 |
| 0x1101 | DESCRIPTION list (+ 0x1140 VOICE) | → object +0xd4 | n/a | |
| 0x1102 / 03 / 04 / 05 | USE / GET / LOOK / TIMER entry lists | → object +0xd8 / +0xdc / +0xe0 / +0xe4 | n/a | |
| 0x1124 … 0x1123 | entry begin … entry end (`loader_read_entry_list`) | | | |
| 0x1106 | CONDITION (at most one per entry) | `loader_read_condition` | condition | |
| 0x1107 | ALTER (repeats until 0x1125) | `loader_read_alter` "alterR" | 0 | 0xc4 |
| 0x1108 | REACTION (repeats) | `loader_read_reaction` "reactR" | 1 | 0x30 |
| 0x1109 | COMMAND (repeats) | `loader_command_record` "commandR" | 2 | 0x28 |
| 0x1110 | SCREEN | `loader_read_screen` "screenR" | 3 | 0x48 |
| 0x1111 | PATH | `loader_read_path` "pathR" | 4 | 0x11c |
| 0x1113 | GENERAL | `loader_read_general` "generalR" | 5 | 0x1c |
| 0x1114 | CONVERSATION (repeats) | `loader_read_conversation` "convR" | 6 | 0x20 |
| 0x1115 | BEAMDOWN | `loader_read_beamdown` "beamR" | 7 | 0x58 |
| 0x1116 | TRIGGER (repeats) | `loader_read_trigger` "triggerR" | 8 | 0x1c |
| 0x1117 | COMMUNICATE | `loader_read_communicate` "commR" | 9 | 0x20 |
| 0x1118 | CHOICE (+ 0x1126 / 0x1127 branches) | `loader_read_choice` "choiceR" | 11 | 0xac |
| 0x1119 | (type 0x19) | `loader_skip_result_1119`, **returns NULL** (stub) | n/a | |
| 0x1120 | (type 0x20) | skipped by length | n/a | |
| 0x1121 | ENCOUNTER | `loader_skip_result_1121`, **returns NULL** (stub) | 12 | |
| 0x1122 | PLANET | `loader_read_planet` "planetR" | 10 | 0x24 |
| 0x1136 / 37 / 38 | PHASER STUN / GTP / KILL lists (`p_%06x.bst`) | `loader_load_phaser_file` "PhaserData" → +0x10 / +0x14 / +0x18 | n/a | 0x28 |

Discully's "unused" types are explained by this table:
- **0x19** and **0x21** have loaders that return NULL.
- **0x20** is skipped by its length field.
- The result handler for type 12, ENCOUNTER, only prints `"> Oh fuck! Encounter react type not implemented"` [dec `result_encounter`].

### 2.2 Execution model

**`result_run_entries(ctx, entryList)`** is EntryList::execute [dec]. It is confirmed in asm at the `and 0xa004` / `test 0x800` sites. It loops over each entry until the result has the 0x800 (stop) bit:
- An entry with no condition always fires.
- Otherwise it calls `r = result_check_condition(ctx, cond)`, the condition evaluator.
- The bits carried from one entry to the next are `r & 0xa004`, meaning WALKING, MATCHOTHER and DIDSOMETHING.
- The entry fires only if `r & ~0xA000 == 0`.

**`result_run_list(ctx, results)`** walks the result list. Each result's slot byte at +0xb indexes `fnptr[0x1683ec]`:

| Slot | Handler | |
|---|---|---|
| 0 | `result_alter` | ALTER |
| 1 | `result_reaction` | REACTION |
| 2 | `result_command` | COMMAND (`[COMMAND]` trace) |
| 3 | `result_screen` | SCREEN |
| 4 | `result_path` | PATH |
| 5 | `result_general` | GENERAL |
| 6 | `result_conversation` | CONVERSATION |
| 7 | `result_beamdown` | BEAMDOWN |
| 8 | `result_trigger` | TRIGGER |
| 9 | `result_communicate` | COMMUNICATE |
| 10 | `result_planet` | PLANET (prints only) |
| 11 | `result_choice` | CHOICE |
| 12 | `result_encounter` | ENCOUNTER (unimplemented) |

A slot outside 0–12 prints "ERROR: Synchronization lost" and dumps the ctx. Every handler finishes the same way: if the "stop here" byte at +0xc is set, it prints `Stop Here` and returns 0x800.

The **ctx** passed everywhere is `{u8 action; obj* my; id other; id who; x; y}`. That layout is visible in the dump: `action %d / CTX: my %lx / other %x / who %x / x,y %hd,%hd`. Space combat calls the VM with `action = 6` (§3.6).

### 2.3 The condition evaluator: `result_check_condition` [dec, key branches asm]

These are the in-memory offsets. The 0xda-byte file record is widened by `loader_read_condition`.

| Order | Field | Test | Failure bits |
|---|---|---|---|
| 1 | target `+0x18` | -1 skip. -2 means no "other" object allowed. Otherwise it must equal `ctx.other`, and a match sets 0x2000. | 0x2 |
| 2 | | `ctx.other` must resolve to an object | 0x10 |
| 3 | **how-close** s16 at `+0xc8` (dist; read as `[+0xc6]>>16`), `+0xbc/+0xc0` (x,y) | Distance² from the `who` object to the point (or to the target) must be ≤ dist². On failure **the engine queues a walk** (`object_perform_action(…,4,who,…,x,y)`) and returns `4 \| 0x8000`, so the actor walks over and the action is retried. | 0x4 |
| 4 | who-can `+0x1c` | -1, or 0x10 (any away-team member), or must equal `ctx.who` | 0x80 |
| 5 | **skill** s16 at `+0xca` | `sprintf("%04x")` of the requirement and of `who`'s skills (object `+0xd0`, the OBJECT header `skills`: four hex digits, one for each skill). For each of the first 4 chars where the requirement is higher, roll `util_random_below(gap)` = `(rand8·gap+0x80)>>8`; a roll of exactly 1 fails. The gap is taken between the two characters, so from 9 to a it is 40, not 1. A shortfall fails only sometimes [asm 0xa5c18–0xa5cf6] | 0x8 |
| 6 | **counter** `+0xcc` (s16), when `+0xce` | DO WHEN (1): if the counter is not 0, decrement and fail (0x10000); when it reaches 0, pass once. DO UNTIL (0): if the counter is greater than 0, decrement and pass; otherwise fail (0x20000). See [asm 0xa5ddd `test eax,eax / jg`]. | 0x10000 / 0x20000 |
| 7 | 4 × check, stride 0x24 at `+0x20` | **object = -1 with x,y set**: fail if *any* object on the current screen stands at x,y. **object = 0x10**: the currently selected away member (global, not `ctx.who`). state ≠ → 0x1000. Inactive: screen byte 0xFE means pass immediately; with no state check it fails 0x200. **Stunned crew → 0x40000.** status: away-team membership (0x80) or inventory flag (0x100). Position / universe position → 0x40. Screen → 0x400. | various |
| 8 | | If `ctx.other == 0x7001`, play `tricordr.rac`. Return `bits \| 0x8000`. | |

## 3. Space combat (`space\`, `engineer\`, the 3D library)

### 3.1 How the story starts a battle

1. A .bst **COMMUNICATE** result (`result_communicate`) never starts anything directly. It posts a *pending hail* into three globals:
   - `0x211584` = hail_type
   - `0x211580` = (conversation_id, situation_id)
   - `0x21157c` = target object
2. The bridge loop consumes the hail in `bridge_dispatch_pending` [dec]. If hail_type is **0xa or 0x10**, the bridge sets `combat_screen (0x167f8c) = conversation_id` and returns mode **7**, which means enter space combat. Hail **0x11** sets the screen without switching yet.

   The other codes:
   - **4, 5, 8**: play bridge-crew conversation `@95,conv,sit` (world 0x5f).
   - **7**: caller on the viewscreen.
   - **9**: returns 1.
   - **0xb–0xf**: used only during combat (§3.6).
3. For hail type 10, the "conversation_id" field is **a screen number in world 0x10**. The exported data shows type-10 records with IDs 0x22–0x53, which are exactly the battle screens below [data].
4. Starmap code can also force a battle (`astro_journey_tick` sets screen 0x50).

### 3.2 World 0x10 is the combat world

`geoload_create_combat` loads it with `screen_load_world_tables(0x10)` ("Combat world not found in current beast data"). Each **screen** of world 0x10 is one battle. Each **object** on it is one participant, and it is an ordinary VM object with lists, state and PhaserData. [dec + data]

```
01 test arena: Enterprise Chodak Romulan Probe Ferengi Starbase Shuttle
02 Klingon   03 Romulan   04 Probe   07/08 mixed fleets   10 Shuttle+Garidian (+Enter/Exit, *Force Bridge)
20–29, 33, 40, 41, 46, 47, 53  Romulan encounters        30–32 Ferengi (30 has *First shot)
34–39, 44 Chodak / probes   42, 43 Garidian (+Chodak)    45 Klingon (*First shot)   50 Starbase
51 three Romulans (+Unlock Check)                          52 Mother + Klingon (finale)
```

`space_combat_open` (combat init) calls `geoload_load_combat_screen(screen)`. When the selector is -1, it uses screen 8.

### 3.3 Building the battle: `geoload_load_combat_screen` [dec]

For each object on the screen:
1. **Class from name prefix** (`geoload_classify_combat_model`). The data names are capitalised and the compare strings are lower case, and they are compared with `strcmpi`, which ignores case, over the whole name after it is cut to ten characters [dec]. The class also sets capability bits.

   | Name prefix | Class | Name prefix | Class |
   |---|---|---|---|
   | chodak | 0 | ferengi | 5 |
   | romulan | 1 | starbase | 6 |
   | enterprise | 2 | garidian | 7 |
   | klingon | 3 | shuttle | 8 |
   | probe | 4 | mother | 9 (klingon2 assets) |

   Class 10 (`bx`) also exists. The names `enter`, `exit` and `warp` are invisible **markers**, not ships. The "Enter" object's USE list runs when the battle is built [dec]. The "Exit" object is stored as the object that the bridge USEs when the team is back from the battle (`state+0xc`, [story-flow.md](engine/story-flow.md)); `ai_use_object(exit_marker)` itself is called by the developers' menu only [dec].

2. **Only active objects (flag 0x20) spawn.** Story scripts therefore pick which ships appear by activating or deactivating objects.
3. **Exactly one class-2 object is the player's Enterprise.** If none exists: "Screen has no enterprise alias". Note that screen 0x03's object is spelled "Enterpise" in the data.
4. Each other ship gets `+0x548 = Enterprise` as its initial target, and `+0xcc = its VM object`.
5. **Strength comes from PhaserData** (`obj+0x44`), scaled by difficulty `0x18955c`: 0 halves it, 2 doubles it. The Enterprise is never scaled. The object's state 1–5 sets the alert or shield state. A timer field schedules auto-events in ticks of 0x123.
6. **Music** is chosen by hostile class: `sound_cue_play(0x38–0x3d)`.

### 3.4 Ship entities and 3D assets: `geoload_create_combat_ship` [dec]

Each ship is a 0x7ec-byte `ENTITY`. Assets come from the class name in table `0x167ff0`: `chodak romulan enterprs klingon probe ferengi starbase garidian shuttle klingon2 bx`. The constructor appends these extensions:

| File | Use |
|---|---|
| `<cls>.3dv` + `<cls>.mtl` | Full-detail model and materials (`model_load` load, `material_load` materials) |
| `<cls>.3dr` + `<cls>.mtr` | Low-detail model and materials, used when capability bit **0x8000** is set. See the levels below. |
| `<cls>.dmg` | Damaged-hull textures (bit **0x800**) |
| `<cls>.bin` | TACTICS script, attached when bit **0x4000** is set and no override exists |
| `bboard`, `shield_?`, `__SHIELD.SPR`, `__PHASER.SPR`, `__PHOTON.SPR` | Billboards and effects. The first character is replaced with a per-class letter (C, R, E, K, P, F, B, S). |
| `PHOTON.3DV/.MTL/.LBM`, `PHASER.3DV/.MTL`, `PHASER1.LBM` | Weapon geometry (`weapons_load_torpedo` / `weapons_load_phasers`), created only with bits **0x400** / **0x200** |

Other capability bits: **0x8000000** means the ship "Looks friendly" (klingon, mother, ferengi, starbase and shuttle start non-hostile). Probes have no 0x4000 bit, so they have no script AI unless they get an override.

**Tactic overrides by object id** (table `0x1680b8`):

| Object id | Tactic |
|---|---|
| 0x101001 | tybak.bin |
| 0x101002 | pentara.bin |
| 0x104301 | brodnack.bin |
| 0x104302 | pentara2.bin |
| 0x105102 | romulan2.bin |
| 0x105103 | romulan2.bin |

**Levels of detail** (`object_draw` 0xbb504) [dec]. `ship_model_ranges` (0x167f98) holds two distances for each class. The first level whose distance is greater than that of the camera is drawn:

1. up to the near range: the full model (`.3dv`);
2. up to the far range: the small model (`.3dr`), for a class with bit 0x8000; the others keep the full one;
3. up to 0x3e800: the same model once more, flat, without textures or light.

| Class | Near, far range [data] | Class | Near, far range |
|---|---|---|---|
| chodak, romulan, garidian | 13,000, 128,000 | ferengi | 5,500, 128,000 |
| enterprs | 10,000, 128,000 | shuttle | 1,300, 128,000 |
| klingon | 1,800, 128,000 | probe | 250, 128,000 |
| starbase, klingon2, bx | 220,000, 250,000 | | |

**Speed.** `ship_default_speed` (0x16808c) is the speed and the greatest speed that a ship starts with (`motion.default_speed`, `motion.max_speed`) [dec, data]: chodak 820, romulan 910, enterprs 997, klingon 1200, probe 650, ferengi 770, starbase 0, garidian 921, shuttle 680, klingon2 1200, bx 1200.

**Bit 0x2000** is `SHIP_HAS_CLOAK`: chodak, romulan, klingon and garidian have it [dec, data]. Bit 0x1000: the class has its own debris models `<cls>.pc1`–`.pc6` ([3d-assets.md](engine/3d-assets.md)).

The renderer is the unnamed library at 0xb0000+. Its own resource folders are `TEXTURE\` and `OBJECT\`, and it loads LBM, PCX, GIF and PBM. `geoload_create_billboard` creates billboards (`.3dv` + `.mtl` with a 0xb4-byte "board"). The whole library, with its rasteriser, is decompiled in [src/3d](../src/3d). Who made it is not known: it has no text that names it.

### 3.5 The TACTICS bytecode VM (`space\tactics.cpp`)

This one **is** a real bytecode interpreter.

**File layout.** The file starts with `"TACTICS"` and a 0x6b-byte header, followed by tokens of the form `{u32 kind, u32 subtype, u32 len, u8 payload[len]}`. The next token is at `+0xc+len`. All 17 `.bin` files were walked: 6,618 instructions, and each file ends exactly behind its last one [data]. They use 5 of the tests (DELTA, PROXIMITY, WAY, SPEED, FIRED), 19 of the actions and 8 of the branches. Loading is done by `tactics_load`. It scans for PAGE tokens and remembers the page named **`kernel`** as the delegation target.

**Kinds** (`SCRIPT::step_instruction`):
- **0 TEST**: the test token is pushed onto the ship's **event queue** (+0x2c, 10 slots, index +0x54), which makes it a persistent watcher. It is evaluated through `fnptr[0x1662bc]`. On pass, the *following* ACTION or BRANCH runs; GOTO_ONCE and GOSUB_ONCE also remove the watcher. On fail, the next token is skipped.
- **1 ACTION**: dispatched through `fnptr[0x166374]`.
- **2 BRANCH**: BUTTON, GOTO/GOTO_ONCE, SWITCH_ONE/RAND/SWITCH_SKILL, GOSUB/GOSUB_ONCE, SET_IDLE, OPPOSE.
- **3 PAGE**: the end of a page. It returns through the call stack (+0x6c) or idles.

`SCRIPT::run_script` is the per-ship tick. While the event queue is non-empty it services the queue ("Source is queue"). Otherwise it runs the buffer ("Source is buffer").

**Subtype numbers.** The binary contains the original lexer token table (`0x165b6c`, 24-byte entries): `BUTTON PUSH POP GOTO ONCE ONE PRINT FIRE FOLLOW FLUSH HEADING CLIMB BANK SPEED POS PHASER PHOTON SYSTEM STORY THIS ALL RAND PROXIMITY FOE FRIEND TARGET BEARING FIRED DELTA SKILL PAGE DEBUG GOSUB ONCE WAY CLEAR MESSAGE ACQUIRE CLOAK MENU ENGAGE RETURN IDLE WARP OPPOSE`. Those are subtypes 1–0x2d in order. It also contains the operators `> >= = < <= !=` (1–6), `+ - / * ( ) >> << ^ = += -= *= /= >>= <<=` (1–16), and the measures `X Y Z ANY ALL DISTANCE DAMAGE POWER`. **discully's `Tactic.py` numbering matches exactly.**

**Implemented in this build:**
- **ACTION**: PUSH, POP, PRINT, FIRE, FLUSH, ORIENT_HEADING/CLIMB/BANK, SPEED, POS, SYSTEM, STORY, BEARING, DEBUG, WAY, WAY_CLEAR, MESSAGE, ACQUIRE, CLOAK, MENU, ENGAGE, RETURN, SET_IDLE, WARP, OPPOSE.
- **TEST**: ORIENT_*, SPEED, POS, SYSTEM, STORY, RAND, PROXIMITY, BEARING, FIRED, DELTA, WAY.
- Everything else (FOLLOW, PHASER, PHOTON, THIS, FOE, FRIEND, TARGET as an action, and others) hits `"TACTIC> ERROR: Unknown or unimplemented"` (`tactics_do_unknown` / `tactics_when_unknown`).

### 3.6 Per-frame loop and the hybrid AI

`geoload_update_ship(ship)` runs for each live ship (`+0x24 == 0`):
- `SHIPUNIT::update_power`: the ship-systems simulation (engineer `gl`/`mech`/`damage`: power, reactor/drive output, damage).
- Effects.
- Then AI by class (`ship+0x18`):
  - **Enterprise (class 2):** with no target, acquire one (`anim_select_target`). When Tactical is handed to the computer (`g_space_env->delegate_on`, +0x75) and that is allowed (`g_tactic_unlocked`, set by ENGAGE UNLOCK), `ai_update_combat_tactics` fights. Otherwise the player does; its tactic (`enterprs.bin`) then runs only while the ship is on autopilot [dec].
  - **Others:** `ai_update_combat_tactics`. **While a ship has no live target, or the battle is screen 0x43, its TACTICS script ticks every 0x12 clock units. Once it is engaged with a live target, hard-coded C takes over.** That code is distance- and timer-based (`0x5af` re-think interval) and randomized by difficulty. So scripts direct approach, hailing, cloaking and story beats, and the dogfight itself is native code.
  - Class 6 (starbase) and class 9 (mother) have extra hooks.

**Combat events feed back into the VM**, using ctx `{action 6, my=obj}`:
- **Disabled:** when hull (+0x44) drops below threshold (+0x40) but stays above 0, the object's PhaserData **STUN** list runs once (`ai_ship_reports` → `ai_run_damaged_script`).
- **Destroyed:** the **KILL** list runs and the object is deactivated (`fx_update_ship_explosions` / `space_combat_close` → `ai_run_destroyed_script`).
- **Enter marker:** its USE list runs when the battle is built. The exit marker's runs back on the bridge (3.3).

Those lists issue COMMUNICATE hails that `ai_handle_pending_screen` acts on *inside* combat:

| Hail | Effect inside combat |
|---|---|
| 7 | Hail on the viewscreen, repeated until answered |
| 8 | The cue 0x5a, "being hailed"; the hail waits |
| 0xa | The hail is cleared |
| 0xb | Chain to a different battle screen |
| 0xc | HAIL_AI_OFF: `anim_tactical_battle_off`; the computer stops fighting and the hail is cleared |
| 0xd | End combat and return to the bridge |
| 0xe | Nothing by itself: it waits. When the player hails the target, a waiting 7, 8 or 0xe becomes 7, the conversation on the viewscreen (`anim.cpp`) |
| 0xf | HAIL_AI_ON: `anim_tactical_battle_on`, and sets `g_fight_on` (0x210dc0): ships are fighting, so the battle cannot be left with its close button. `space_combat_open` sets it too, for battles that the story starts |
| 0x10 | The battle is off, and the ships warp out, 5 s apart |

The objects named "*First shot", "Unlock Check" and "*Force Bridge" are script-only objects that use this mechanism.

A developer console (around 0x30a62–0x31008) exposes these hooks directly: "stun target", "kill target", "use exit object" and "use enter object". Its error text names the asset owner: "Seems that Steve Tsai has not updated PHASER.MAP".

---

## 4. Reproducing

To look at the program with **our names**, types and notes, import them with [tools/re/ImportSymbols.java](../tools/re/README.md). First make sure that the file is the one all addresses belong to: `python tools/re/checksums.py`.

```bash
pip install capstone                          # only for funcs.txt
python -I tools/re/le_loader.py original/stunity/cd/STTNGINS/STTNG.OVL out/
# Ghidra 12 headless: raw import at 0x10000, seed functions, decompile a range
analyzeHeadless.bat proj sttng -import out/flat.bin -loader BinaryLoader -loader-baseAddr 0x10000 \
  -processor x86:LE:32:default -scriptPath tools/re \
  -postScript SeedExport.java out/funcs.txt names.txt out/vm_space.c 78000-b0000
```

`SeedExport.java` arguments, in order:
1. The seed list.
2. An optional `addr name` rename file.
3. The output C file.
4. Hex ranges.

Seed functions from real `call` instructions, as `le_loader.py` does. A raw byte scan for `E8` creates false function starts and leaves `unaff_EBP` fragments in the decompile. Ghidra has no Watcom register calling convention, so some call arguments are missing in the decompiled C. Check those calls in the disassembly.

## 5. Not verified / open

What this section listed is answered above, from the source and the data (2026-12-30). One question is left:

- **Who made the 3D library.** Its code is complete in [src/3d](../src/3d), but it has no name, no version and no copyright text. Whether Spectrum HoloByte wrote it or bought it is not known.
