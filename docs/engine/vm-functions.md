# Script VM: every function

This page lists every function in the script-VM part of STTNG.OVL, which runs from 0x9c05f to 0xb2000. The original source files are named by the assert strings: `..\newobj\converse.cpp`, `loader.cpp`, `screen.cpp`, `result.cpp`, `trigger.cpp`, `object.cpp`, `diff.cpp` and `talk.cpp`. Read [script-vm.md](script-vm.md) first: it explains how these pieces fit together. This page is the address index.

Names follow the Ghidra export (`build/re/*.c`): a module prefix and the address. `FUN_` marks a function that Ghidra could not tie to a module. Each purpose comes from the decompiled code [dec] and the strings the function prints [strings]. `[inf]` marks an inference.

The Godot equivalent column points into `game/core/script_vm.gd` (the VM) or `game/core/game_state.gd` (object state and saves). "—" means the function is memory management, or debugging that the remake does not need.

Regenerate the call graph, sizes and strings with:

```bash
python -I tools/re/vm_catalog.py              # 0x9c000-0xac773, with callers/callees/strings
python -I tools/re/vm_catalog.py --lo ac773 --hi b2000   # diff.cpp and talk.cpp
```

## Dispatch tables [data]

| Address | Content |
|---|---|
| `0x1683ec` | 13 result handlers, indexed by the slot byte at result +0xb: ALTER `0xa28e6`, REACTION `0xa32ca`, COMMAND `0xa3ff5`, SCREEN `0xa40ec`, PATH `0xa45f0`, GENERAL `0xa471b`, CONVERSATION `0xa4cd4`, BEAMDOWN `0xa49bb`, TRIGGER `0xa4a86`, COMMUNICATE `0xa4b4f`, PLANET `0xa5047`, CHOICE `0xa4d91`, ENCOUNTER `0xa50a6`. |
| `0x168420` | 4 trigger tests, indexed by trigger type: `0xa68d7` NORMAL, `0xa68f1` TIMER, `0xa663c` PROXIMITY, `0xa6803` type 3 (never fires). The entry after them points into string data. |
| `0x168448` | 9 crew ids (0,1,2,6,5,4,3,7,8): the order in which `object_0ab0f9` picks the first crew member from a team list. |

Two functions are written like result handlers but are in neither table, so nothing can call them:
- `FUN_000a4f28` prints "Computer Show not supported yet" after playing a movie.
- `FUN_000a4fe8` prints "> Game result".

`FUN_000a5883` ("Beam Single not supported yet") is not called either.

## converse.cpp: conversations

| Address | Name | Purpose | Godot |
|---|---|---|---|
| `0x9c05f` | converse_09c05f | Loads one situation of a conversation from `w_%03xc%03d.bst`: its responses, text lists, who-can-say records and change-acts. It prints "Confused changeact / textlist / whocansay" on bad records. | `run_conversation` reads `assets/logic` JSON |
| `0x9c9fd` | converse_09c9fd | Frees a situation: its `Sitbuffer` and `action_buffer`, and every response's result list (`result_0a50f3`). | — |
| `0x9ccb4` | converse_09ccb4 | Opens a situation: loads it (`09c05f`), runs it through the conversation UI (`sttng3d_09ac1c`), then frees it. | `run_conversation` |
| `0x9cd76` | converse_09cd76 | Applies a change-act to response (world, conversation, situation, response). It prints "Situation not found" or "Bad ACTIONID" on failure. A response in state 4 (locked) is never changed. | `_set_resp_state` |
| `0x9ce64` | converse_09ce64 | Closes the current replay record: marks its end (0xffff), drops all but the nine newest records (`lists_02b68e(list, 9)`) and puts it at the head of the list. | `_replay_close` (`GameState.replays`) |
| `0x9cf54` | converse_09cf54 | Starts a new replay record. | `run_conversation` (`_replay_depth`) |
| `0x9cfb2` | converse_09cfb2 | Appends a spoken line ("%s: %s", the speaker's name and the text) to the replay record; with no record open, the line becomes a record of its own. Called from `talk_0afd5f`. | `_replay_line` |
| `0x9d0fc` | converse_09d0fc | Runs a conversation from a situation: finds the situation, records the replay, opens it (`09ccb4`) and waits for the UI. The entry point for TALK, CONVERSATION results and sensors. | `run_conversation` |
| `0x9d470` | converse_09d470 | Frees all replay records. | — |
| `0x9d4bc` | converse_09d4bc | Backspace: plays the last three voice files (slots 2..0 of `0x1683b4`, oldest first), each until it ends or a key/click [dec]. Called from the bridge (FUN_00060fac), the away screen (FUN_00038fbd) and the speech/choice windows (FUN_0001e26d, FUN_0001f442) on key 8. | `ClassicVoiceReplay` |
| `0x9d57c` | converse_09d57c | Copies a response's text into `rep_buffer`. | — |
| `0x9d5f6` | converse_09d5f6 | Plays a "Chorus": a situation in which several people speak in turn without a choice list. Used by the bridge (`bridge_060d19`) and the computer. | `run_conversation` (no-choice path) |
| `0x9d98f` | converse_09d98f | Saves or loads the conversation state blocks `convmem`, `sitmem`, `actmem` and `replay`. | `GameState.conv_states` in saves |
| `0x9e025` | converse_09e025 | Saves or loads the window globals as tagged records: tag 0 the choice-list origin `0x102f14`, 1 the bubble origin `0x102f18`, 2 a 0x20-byte block at `0x211568`, 3 `0x210350`, 4 `0x159ebc`, 5 `0x20fdc8`. The list ends with tag -1. | Saves, tag by tag: 0/1 `ClassicDialog.offsets` (`windows`); 2 the bridge's pending hail, `0x211568`..`0x211587`, which holds the hail type `0x211584`, conversation `0x211580` and target `0x21157c` read by `bridge_0616d9` [asm] (ours: `pending_battle`; viewscreen hails run at once); 3 `0x210350` "open astrogation on the laid-in course", set by ALTER (0xa2ac5) and at the end of a battle (`flight_08ef28`, 0x8f19f), cleared by `astro_04828f` [asm] (ours: `course_pending`); 4 byte 3 of `0x159eb9`, the next WARPOUT movie index into the table at `0x159ea4` (`astro_046566`) [asm] (ours: `VM._warp_movie_index`); 5 the away-team phaser setting, slots 0-15 (`awayteam_038a00`: <4 stun, <8 low, <12 medium, else high) [dec] (ours: `GameState.phaser_setting` 0-3) |

## loader.cpp: reading .bst records

| Address | Name | Purpose | Godot |
|---|---|---|---|
| `0x9e2d1` | loader_09e2d1 | Reads one entry: its optional CONDITION, then each result record, by type (0x1110…). It prints "Wasn't expecting a condition", "Unknown choice type" or "Bad record". | `tools/logic_export.py` |
| `0x9e983` | loader_09e983 | Reads an entry list until its end record. Prints "bad result record". | as above |
| `0x9ea9c` | loader_09ea9c | Allocates an entry node (`MajorOrd`). | — |
| `0x9eb39` | loader_09eb39 | Loads an object file `o_%06x.bst`: its header (`0a0328`), description, and the USE / GET / LOOK / TIMER lists. Prints "Couldn't load object" or "Unknown record". | `logic_export.py` → `assets/logic/*.json` |
| `0x9ef55` | loader_09ef55 | Allocates and reads the object's description block. | as above |
| `0x9f02e` | loader_09f02e | Reads a CONDITION record (target, distance, who, skill, counter, the four object checks, tricorder). | `_check` |
| `0x9f315` | loader_09f315 | Reads an ALTER result (`alterR`). | `_alter` |
| `0x9f582` | loader_09f582 | Reads a REACTION result (`reactR`). | `_reaction` |
| `0x9f6da` | loader_09f6da | Reads a COMMAND result (`commandR`). Prints "Unsupported command type". | `_command` |
| `0x9f8a1` | loader_09f8a1 | Reads a SCREEN result (`screenR`). | `_screen` |
| `0x9fa69` | loader_09fa69 | Reads a PATH result (`pathR`). | `_exec` PATH |
| `0x9fc1c` | loader_09fc1c | Reads a GENERAL result (`generalR`). | `_general` |
| `0x9fd23` | loader_09fd23 | Reads a CONVERSATION result (`convR`). | `_exec` CONVERSATION |
| `0x9fe2c` | loader_09fe2c | Reads a BEAMDOWN result (`beamR`). | `_exec` BEAMDOWN |
| `0x9ff0d` | loader_09ff0d | Reads a TRIGGER result (`triggerR`). | `_exec` TRIGGER |
| `0x9ffea` | loader_09ffea | Reads a COMMUNICATE result (`commR`). | `_communicate` |
| `0xa00e3` | loader_0a00e3 | Reads a CHOICE result (`choiceR`) and its two branches. | `_exec` CHOICE |
| `0xa021f` | loader_0a021f | Reads a PLANET result (`planetR`). | debug only |
| `0xa02ee` | loader_0a02ee | Stub that returns 0. It stands in for the record types the loader skips (ENCOUNTER and the unused ones). | — |
| `0xa030b` | loader_0a030b | Stub that returns 0, as above. | — |
| `0xa0328` | loader_0a0328 | Reads an object header (`object`): id, name, flags, state, screen, position, timer, talk string, sprite. | `GameState.obj` |
| `0xa06b9` | loader_0a06b9 | Loads `p_%06x.bst` (`PhaserData`): signed stun and kill thresholds and the STUN / GTP / KILL lists. Prints "unexpected stun/gtp/kill record". | `_phaser_data` / `_phaser_list` |
| `0xa0a45` | loader_0a0a45 | Loads the phaser map (`PhaserTable`): which objects have a `p_` file. | `logic_export.py` |
| `0xa0c14` | loader_0a0c14 | Loads a world's manifest: its screens and their object lists. Prints "No world manifest found for this world". Then enters the screen (`screen_0a139a`). | `screen_entered` |

## screen.cpp: screens and running lists

| Address | Name | Purpose | Godot |
|---|---|---|---|
| `0xa0da4` | screen_0a0da4 | Loads a world's screen tables: entrances `sl_%03d.scr`, advice `w_%03da000.dat`, startup records `w_%02xstrt.bst`. | `CData` / `logic_export.py` |
| `0xa139a` | screen_0a139a | Changes screen: flushes queues, saves diffs of the objects leaving, loads the new screen's objects, places the team at the entrance, then runs the startup record ("START UP on %d"). | `screen_entered` + `ClassicAway` |
| `0xa1953` | screen_0a1953 | Builds the screen's object list: loads each object, applies its diff and creates its sprite. Prints "Invalid screen id". | as above |
| `0xa1c49` | screen_0a1c49 | Places the away team on the screen: sprites, walk boxes, followers. | `ClassicAway` |
| `0xa2272` | screen_0a2272 | Frees the screen's sprites. | — |
| `0xa2360` | screen_0a2360 | Loads the objects that a screen expects but which are not yet in memory. Prints "Couldn't find expected object". | `GameState` |
| `0xa248e` | screen_0a248e | Loads the crew (world 0) and inventory objects. Prints "Couldn't load crew or inventory". | `GameState.new_game` |
| `0xa26ec` | screen_0a26ec | **Runs an entry list** with the 0xa004 carry mask and stop-here. | `run_list` |
| `0xa27a7` | screen_0a27a7 | Runs an entry's results through the handler table `0x1683ec`. Prints the context ("CTX: my … action … other … who … x,y") and "Synchronization lost". | `_exec` |
| `0xa28e6` | screen_0a28e6 | **ALTER** (result slot 0): flags, position, name, talk string, state, timer, animation, description, universe position. | `_alter` |

## result.cpp: result handlers and helpers

| Address | Name | Purpose | Godot |
|---|---|---|---|
| `0xa32ca` | result_0a32ca | **REACTION** (slot 1): stuns, kills, injures or heals, or beams the target to x,y or to a screen. Prints "Stun object %s" and "Kill object %s"; "This beam react type is not supported" on a bad type. | `_reaction` |
| `0xa3ff5` | result_0a3ff5 | **COMMAND** (slot 2): queues an action on an object, with its own who / other. | `_command` |
| `0xa40ec` | result_0a40ec | **SCREEN** (slot 3): changes screen and entrance, sets advice ids for one screen or all ("DoChangeAdvice"), returns to a world. Screen 254 ends the game. | `_screen` |
| `0xa45f0` | result_0a45f0 | **PATH** (slot 4): switches walk regions by id; gives an object a sprite path. | `_exec` PATH |
| `0xa471b` | result_0a471b | **GENERAL** (slot 5): movie, sound, then action `field/1000` with argument `field%1000` (warp movie, starmap entry, wait, trigger reset `object_0a76c9`, repair `damage_070173`, computer library changes). | `_general` |
| `0xa49bb` | result_0a49bb | **BEAMDOWN** (slot 7): stores the transporter destination at `state+0x30..0x38`. A screen of 0 clears it. | `_exec` BEAMDOWN |
| `0xa4a86` | result_0a4a86 | **TRIGGER** (slot 8): enables or disables a trigger by id. Prints "Invalid trigger id in object". | `_exec` TRIGGER |
| `0xa4b4f` | result_0a4b4f | **COMMUNICATE** (slot 9): posts a pending hail (`sensor_0659b0`). Prints "Invalid talk string for a hail". | `_communicate` |
| `0xa4cd4` | result_0a4cd4 | **CONVERSATION** (slot 6): applies change-acts through `converse_09cd76`. | `_exec` CONVERSATION |
| `0xa4d91` | result_0a4d91 | **CHOICE** (slot 11): yes/no window, then runs branch 0x1126 or 0x1127. | `_exec` CHOICE |
| `0xa4f28` | FUN_000a4f28 | Unused handler: plays a movie, then prints "Computer Show not supported yet". | — |
| `0xa4fe8` | FUN_000a4fe8 | Unused handler: prints "> Game result". | — |
| `0xa5047` | result_0a5047 | **PLANET** (slot 10): prints "> Planet result" and does nothing else. | — |
| `0xa50a6` | result_0a50a6 | **ENCOUNTER** (slot 12): prints "Encounter react type not implemented" and returns 0. | — |
| `0xa50f3` | result_0a50f3 | Frees an entry list and its results. | — |
| `0xa5193` | result_0a5193 | ALTER flag 0x08: puts the object into the inventory (list `state+0x7c`) and records the diff ("Got object %x"). | `_alter` |
| `0xa5235` | result_0a5235 | ALTER flag 0x04: drops the object onto the current screen ("Object %x is Dropped"). | `_alter` |
| `0xa52f8` | result_0a52f8 | Moves an object to a screen and position, and rebuilds its sprite and diff. Used by ALTER, REACTION and screen loading. | `_alter` / `_reaction` |
| `0xa5415` | result_0a5415 | REACTION beam: moves the target object to another screen, flushing its action queue. | `_reaction` |
| `0xa5546` | result_0a5546 | ALTER flag 0x100: activates the object ("Object %x is Activated"). | `_alter` |
| `0xa557d` | result_0a557d | ALTER flag 0x80: deactivates the object, removing it from the inventory and the away team ("Object %x is Deactivated"). | `_alter` |
| `0xa56a3` | result_0a56a3 | ALTER walk: prints "Walk Object not supported yet". | — |
| `0xa56c2` | result_0a56c2 | Stops an object that is walking: clears its queue (`object_0aa4bf(obj, 2)`) and its sprite path. | `_alter` |
| `0xa570c` | result_0a570c | ALTER flag 0x20: **stun**. A crew member (id < 0x10) moves to the stunned list `state+0x7c`; any other object gets flag 0x80 at +5 and its sprite is rebuilt. | `_alter` |
| `0xa57ad` | result_0a57ad | ALTER flag 0x10: **unstun**, the reverse of the above. | `_alter` |
| `0xa5883` | FUN_000a5883 | Unused: prints "Beam Single not supported yet". | — |
| `0xa58e2` | result_0a58e2 | `(x2−x1)² + (y2−y1)² <= d²`: the "how close" test. | `_how_close` |
| `0xa5939` | result_0a5939 | **The condition evaluator** ([internals §2.3](../sttng_ovl_internals.md#23-the-condition-evaluator-result_0a5939-dec-key-branches-asm)). | `_check` |
| `0xa64e4` | result_0a64e4 | **Trigger tick**: tests enabled triggers whose on-mission byte matches the argument, and fires the first one that passes. | `_tick_triggers` |
| `0xa663c` | result_0a663c | Trigger type 2, PROXIMITY. | as above |
| `0xa6803` | result_0a6803 | Trigger type 3: never fires. | as above |
| `0xa6885` | result_0a6885 | Finds a trigger by id in the list `0x2115a4`. | as above |
| `0xa68d7` | result_0a68d7 | Trigger type 0, NORMAL: always true. | as above |
| `0xa68f1` | result_0a68f1 | Trigger type 1, TIMER: arms itself on the first call, then fires every `period × 0x123` clock units. | as above |
| `0xa6972` | result_0a6972 | Loads `TRIGGER.DAT` into the trigger list. | `GameState.triggers` |
| `0xa6a29` | result_0a6a29 | Saves the triggers: static ones as (id, enabled) when dirty (`trigger_0a6f43`), dynamic ones whole (`trigger_0a711a`). | `GameState.save_game` / `load_game` |

## trigger.cpp

| Address | Name | Purpose | Godot |
|---|---|---|---|
| `0xa6acf` | trigger_0a6acf | Loads the triggers from a save ("Reading %d saved triggers", "Couldn't find trigger id %d"). | `GameState.save_game` / `load_game` |
| `0xa6f43` | trigger_0a6f43 | Writes the static trigger states. | as above |
| `0xa711a` | trigger_0a711a | Writes the dynamic triggers ("Unknown trigger type %d"). | as above |
| `0xa73a7` | trigger_0a73a7 | Creates a dynamic trigger (`DynTrggr`). Its only caller is `computer_057b80` (astro_encountr.cpp), which, when a course is plotted, clears them all and adds a type-2 trigger on the Enterprise (`0x5f0100`) for each encounter on the path, with a callback that `univrtns_05f2c1` calls through +0x2c [dec]. | `AstroChart.encounters` → `GameState.astro_triggers` (`_tick_navigation` fires them in order of progress) |
| `0xa74bd` | trigger_0a74bd | Removes and frees a dynamic trigger once it has fired (from the trigger tick). | popped from `astro_triggers` |
| `0xa750b` | trigger_0a750b | Removes all dynamic triggers (a new course). | `astro_triggers` replaced / cleared |
| `0xa7573` | trigger_0a7573 | Frees the whole trigger list. | — |
| `0xa7611` | trigger_0a7611 | Pause bookkeeping: on resume, pushes every enabled ship TIMER trigger's deadline back by the time spent paused. | `_tick_triggers` paused flag |

## object.cpp: objects, queues and actions

| Address | Name | Purpose | Godot |
|---|---|---|---|
| `0xa76c9` | object_0a76c9 | GENERAL 4: restarts every enabled TIMER trigger (clears its arm time). | `_general` |
| `0xa77b4` | FUN_000a77b4 | Frees the cached object records of a world. | — |
| `0xa780d` | FUN_000a780d | Looks up or loads an object and applies its diff. Prints "Invalid object id %lx". | `GameState.obj` |
| `0xa78a5` | object_0a78a5 | Collects the away-team members that have a given skill or crew bit (the "who can" test, 0x10 meaning anyone). | `_check` |
| `0xa7a3b` | object_0a7a3b | Loads object `o_%06x.bst` and its phaser data, then applies the saved diffs ("Applying diff to object", "Applying result counter diff"). | `GameState.obj` |
| `0xa7be9` | object_0a7be9 | **Object timer tick**: queues TIMER on each timed object whose deadline has passed ("Executing timed result on object"). | `_tick_timers` |
| `0xa7cad` | object_0a7cad | Moves objects through the galaxy. ALTER with a universe position on any object but the Enterprise (`screen_0a28e6`) queues a mover {id, start, 0x19938 units = 360 s, from, to}; this interpolates it linearly every frame and lands it on `to` at the end; positions must stay within 0..0x9f [dec]. No shipped script ALTERs a universe position on anything but the Enterprise [data], so this never runs in the shipped game. | `_start_mover` / `_tick_movers` (`GameState.movers`) |
| `0xa7eac` | object_0a7eac | Rebuilds an object's on-screen presence after a change: an active walk_type-3 object on the current screen joins the action-square list ("Object %lx added to action square") and its region is taken from its x,y (mode 1); if a walker already stands in that region the square fires at once. Also the timed list and the sprite [dec]. | `ClassicAway._action_square` (walk ends) and `_squares_changed` (activation) |
| `0xa89cc` | FUN_000a89cc | Empty. | — |
| `0xa89dd` | FUN_000a89dd | Allocates a new object record (`OBJECT`). | — |
| `0xa8a7a` | object_0a8a7a | Saves the diff of every object in the current world ("Saving diff for object"). | `GameState.save_game` / `load_game` |
| `0xa8ae4` | object_0a8ae4 | Unloads an object: saves its diff and phaser diff, then frees its lists and sprite. | — |
| `0xa8fc0` | object_0a8fc0 | Unloads all objects. | — |
| `0xa9023` | object_0a9023 | Finds a loaded object by id (hash list). | `GameState.obj` |
| `0xa908e` | object_0a908e | **ObjectFind**: finds the object, loading it if needed. Prints "ObjectFind(%lx) incorrect", "Object id … ERROR", "required file". | `GameState.obj` |
| `0xa9143` | FUN_000a9143 | True if any away-team member has one of the given crew bits. | `_check` |
| `0xa91a0` | FUN_000a91a0 | Debug: dumps `OBJECT STRUCT` to the debug window. | — |
| `0xa91db` | object_0a91db | Finds the action square standing in a region: walks the action-square list (`DAT_002115b8+0x88`) for the first object whose region (+0xc4, set by `awaycurs_03fa61`) equals the argument [dec]. | `ClassicAway._action_square` |
| `0xa9237` | FUN_000a9237 | **End-of-walk callback** for every walker (player walks, followers, COMMAND WALK): plays anim 0x4e, finds the walkable region under its feet (`awaycurs_03fa61` mode 2), USEs the action square in that region with the walker as `who` (`object_0a91db`, `object_0a92ee`), then runs the walker's queued actions (`object_0aa4bf`) [dec]. | `ClassicAway._action_square` (crew and `npc_walks`) |
| `0xa92ee` | object_0a92ee | **Performs an action** (USE / GET / LOOK / TIMER / WALK / TALK / combat) on an object with who / other / x,y: picks the list, runs it, and falls back to the defaults when nothing happened ("Executing (%x,%d,%x,%x,%d)", "Unknown event type"). | `player_action` / `_perform` |
| `0xaa490` | object_0aa490 | True when the action queue `0x2115c4` is non-empty. | `busy` |
| `0xaa4bf` | object_0aa4bf | Action-queue operations: add (`_QUEUE_`), flush (`_QUEUE_FLUSH_`), clear (`_QUEUE_CLEARED_`). | `_queue` (deferred jobs) |
| `0xaa8fa` | object_0aa8fa | Queues a delayed action (walk there, then do it): "Delay (%x,%d,%x,%x,%d,%d)". | `_how_close` (walk, then retry) |
| `0xaaa9c` | object_0aaa9c | Creates the world object tables (`WorldObj`) and loads crew and inventory. | `GameState.new_game` |
| `0xaadf9` | object_0aadf9 | Frees the VM state block `0x2115b8` and all its lists. | — |
| `0xaaf8e` | object_0aaf8e | TALK fallback: runs the object's talk string (`talk_0afd5f`). | `_say` / `_run_hail` (talk strings) |
| `0xab0f9` | object_0ab0f9 | Picks the first crew member of a team list in the order from `0x168448`. | `_stand_in` |
| `0xab186` | object_0ab186 | Tests a flag bit in an object's flags (+4). | — |
| `0xab1b7` | FUN_000ab1b7 | ObjectFind, then tests a flag bit. | — |
| `0xab1f7` | object_0ab1f7 | True if an id is in the "required objects" list `state+0x14`. | — |
| `0xab260` | object_0ab260 | **Crew hit effect**, from the damage handler `object_0ab389` when a crew member (id < 0x10) is newly stunned or killed without being stunned first: snaps the sprite to its spot, plays anim `param + 0x3c` (default 6, so 0x42) and the cry `fe%02x%04x.vac` (crew index, short at `0x16846c + 2*index`, -1 = none) [dec]. | `_crew_hit_effect` |
| `0xab389` | object_0ab389 | Phaser hit on an object: runs its STUN / GTP / KILL lists against the PhaserData thresholds and records the damage diff. | `_phaser_data` / `_phaser_list` |
| `0xab55e` | object_0ab55e | Fires the away-team phaser: checks that the user has the phaser ("User of phaser does not have correct …"), plays `hphaser.rac` / `c_phaser.mac` and the beam animation, then hits (`0ab389`). | `_fire_phaser` |
| `0xabca4` | object_0abca4 | Accessor: byte +0x1a. | — |
| `0xabcc4` | object_0abcc4 | Accessor: address of +0x70. | — |
| `0xabce4` | object_0abce4 | Accessor: address of +0xa8. | — |
| `0xabd08` | object_0abd08 | Allocates from the diff pool (`diffpool`). Prints "Cannot allocate diff pool". | — |
| `0xabe0c` | object_0abe0c | Applies an object's saved diffs (`diff_0acb8c` core, `diff_0acdde` phaser). | `GameState.from_dict` |
| `0xabe6a` | object_0abe6a | Records all diffs of a changed object: core, screen, phaser and result counters. | `GameState.to_dict` |
| `0xabf14` | object_0abf14 | Writes an object's diff to the save ("Diff file updated for obj"). | `GameState.save_game` / `load_game` |
| `0xac08c` | object_0ac08c | Reads the diff chunks from a save: `diff_core`, `diff_obj`, `diff_phas`, `diff_scrn`, `diff_start`. | `GameState.save_game` / `load_game` |
| `0xac2ed` | object_0ac2ed | Saves DO WHEN / DO UNTIL counters (`Counter`) as diffs. | `GameState` counters |
| `0xac492` | object_0ac492 | Restores the result counters of an object. | as above |
| `0xac599` | object_0ac599 | True if an object has a counter diff. | — |
| `0xac5cb` | object_0ac5cb | Finds a counter by (object, entry, result). | — |
| `0xac623` | object_0ac623 | Frees the diff lists. | — |
| `0xac665` | object_0ac665 | Appends a diff to the chain ("Diff added"). | — |
| `0xac6e5` | object_0ac6e5 | Removes a diff from the chain ("Couldn't find diff in chain"). | — |

## diff.cpp: save-game deltas

| Address | Name | Purpose |
|---|---|---|
| `0xac773` | diff_0ac773 | Records an object's core diff (flags, state, position, timer). |
| `0xac8ab` | diff_0ac8ab | Updates an existing core diff. |
| `0xacb8c` | diff_0acb8c | Applies a core diff to a loaded object. |
| `0xacdde` | diff_0acdde | Applies a phaser diff. |
| `0xaced6` | diff_0aced6 | Records a phaser diff (`Diff_Phaser`): accumulated damage and selected power. |
| `0xad042` | diff_0ad042 | Applies a screen-membership diff. |
| `0xad13a` | FUN_000ad13a | Looks up a diff of a given kind for an object. |
| `0xad1a8` | diff_0ad1a8 | Removes an object's screen diff. |
| `0xad1e7` | diff_0ad1e7 | Adds an object to a screen's list ("Adding object %lx to screen %d"). |
| `0xad301` | diff_0ad301 | Records moving an object between screens (`DiffScrn`). |
| `0xad435` | diff_0ad435 | Records a screen-startup / advice change (`DiffSS`). |
| `0xad6d4` | diff_0ad6d4 | Applies a screen-startup diff when a screen is entered. |
| `0xad79a` | diff_0ad79a | True if an object has any diff. |
| `0xad7e4` | diff_0ad7e4 | Finds an object's screen diff. |
| `0xad823` | diff_0ad823 | Finds a screen's startup diff. |
| `0xad84a` | diff_0ad84a | Finds a diff by (object, kind): the lookup used by every function above. |
| `0xad94e` | diff_0ad94e | **Save**: writes objects, diffs, triggers and lists. |
| `0xadf3d` | diff_0adf3d | Writes one list member ("Writing list member %lx"). |
| `0xadfc6` | diff_0adfc6 | Before a load: unloads the current world's objects and the away team. |
| `0xae294` | diff_0ae294 | **Load**: reads the chunks back, reloads objects, screens, triggers (`trigger_0a6acf`) and the talk window (`txtdraw`). |
| `0xaf290` | diff_0af290 | Save / load switch: calls `0ad94e` or `0ae294`. |
| `0xaf2cd` | diff_0af2cd | Writes the diff chain. |
| `0xaf53a` | diff_0af53a | Reads the object lists (team, inventory, stunned). |
| `0xaf75b` | diff_0af75b | Writes the object lists. |
| `0xaf938` | diff_0af938 | Rebuilds the list pointers after a load. |
| `0xafc1c` | diff_0afc1c | Bit test on a 16-bit starmap "known" mask (used by the universe code, not the VM). |
| `0xafc64` | diff_0afc64 | Shows one talk-string line in a bubble and waits (used by `talk_0afd5f`). |

The format these write is described in [save-games.md](save-games.md).

## talk.cpp

| Address | Name | Purpose | Godot |
|---|---|---|---|
| `0xafd5f` | talk_0afd5f | **Talk strings**: interprets an object's talk string. It shows bubbles, runs conversations (`converse_09d0fc`), records replays (`09cfb2`), and handles advice ("Fire Advice %d Level %d by %05x") with the stock fallback `@95,34,42`. | `_say` / `_run_hail` (talk strings) ([conversations.md](conversations.md#5-talk-strings)) |

## tricord.cpp: the tricorder screen

Reached from `talk_0afd5f`'s `~N` branch (0xb0242: `tricord_04158d(world, atoi(s + 1))`).

| Address | Name | Purpose | Godot |
|---|---|---|---|
| `0x4158d` | tricord_04158d | Records readings `world×10000 + |N|×10 + k` (k 9..0, those in the 0x15a288 table) and, for N ≥ 0, runs the modal screen. | `GameState.take_tricorder`, `ClassicTricorder` |
| `0x40d2c` | tricord_040d2c | Builds the screen's windows: page and reading buttons, RESUME, the A/B switch, counters and the text pane. | `ClassicTricorder` constants |
| `0x4132a` | tricord_04132a | Loads a reading's computer entry (`computer_05760f`), refreshes this world's list and wraps the text (`computer_056d4e`). | `_show` |
| `0x40180` | tricord_040180 | Counts the text pages. | `_pages` |
| `0x4021c` | FUN_0004021c | The A/B switch: readings or the conversation replay log ("No available conversations."). | `toggle` |
| `0x4042d` / `0x40504` | FUN_0004042d / FUN_00040504 | Page up / down. | `page_up` / `page_down` |
| `0x405cc` / `0x4070f` | FUN_000405cc / FUN_0004070f | Previous / next reading or record. | `prev` / `next` |
| `0x4086b` | FUN_0004086b | Draws the pane: picture on page 0, 20 px font-2 lines, font-3 counters; disables buttons at the ends. | `draw` |
| `0x5760f` | computer_05760f | Records a reading (once; newest first at db `+0x22c`), unhides its folder and entry, and loads the entry. | `take_tricorder` |
| `0x54cef` | astgrid_054cef | Is this number in the readings table? | `tricorder_entry` |

## Coverage

Gaps found while writing this page:
- **Conversation replay log**: done. `GameState.replays` (saved) holds the records, and the bridge's "Replay Conv" button shows them (`bridge_060d19`, [ui-windows.md](ui-windows.md#replay-conversation)). Our records store the finished lines; the original stores (conversation, response, speaker) references and rebuilds the text in `converse_09d5f6` ("%s:" + choice, "%s:" + reply, "Chorus" for speakers 0x10 and above), which gives the same transcript. Backspace replays the last three voices (`converse_09d4bc`) on the bridge, the away screen and speech/choice windows: the voice-name builder (0xb05fd) rotates the three 14-byte slots at `0x1683b4` so slot 0 is the newest, and the replay plays slots 2..0, oldest first; a key or click skips to the next [asm]. Ours: `GameState.replay_voices` (saved), `ClassicVoiceReplay`.
- **Tricorder readings**: done (tricord.cpp table above).
- **Window globals in saves** (`converse_09e025`): done. All six tagged blocks are identified (see the table) and saved.

Every result slot, condition test, trigger type, timer and queue function above has a Godot counterpart. `res://dev/story_test.tscn` reports no GAP lines (it passed on 2026-12-11). The only VM behaviours the remake leaves out are the ones the shipped game does not perform either:
- PLANET and ENCOUNTER, which only print.
- Trigger type 3, which never fires.
- The ALTER "walk object" and "beam single" stubs.
- The unreachable "Computer Show" and "Game result" handlers.
