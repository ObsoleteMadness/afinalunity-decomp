# Script VM: every function

This page lists every function in the script-VM part of STTNG.OVL, which runs from 0x9c05f to 0xb2000. The original source files are named by the assert strings: `..\newobj\converse.cpp`, `loader.cpp`, `screen.cpp`, `result.cpp`, `trigger.cpp`, `object.cpp`, `diff.cpp` and `talk.cpp`. Read [script-vm.md](script-vm.md) first: it explains how these pieces fit together. This page is the address index.

The names are those of [`src/`](../../src/README.md) (`src/MERGED.tsv`). Each purpose comes from the decompiled code [dec] and the strings the function prints [strings]. `[inf]` marks an inference.

## Dispatch tables [data]

| Address | Content |
|---|---|
| `0x1683ec` | 13 result handlers, indexed by the slot byte at result +0xb: ALTER `0xa28e6`, REACTION `0xa32ca`, COMMAND `0xa3ff5`, SCREEN `0xa40ec`, PATH `0xa45f0`, GENERAL `0xa471b`, CONVERSATION `0xa4cd4`, BEAMDOWN `0xa49bb`, TRIGGER `0xa4a86`, COMMUNICATE `0xa4b4f`, PLANET `0xa5047`, CHOICE `0xa4d91`, ENCOUNTER `0xa50a6`. |
| `0x168420` | 4 trigger tests, indexed by trigger type: `0xa68d7` NORMAL, `0xa68f1` TIMER, `0xa663c` PROXIMITY, `0xa6803` type 3 (never fires). The entry after them points into string data. |
| `0x168448` | 9 crew ids (0,1,2,6,5,4,3,7,8): the order in which `object_first_crew` picks the first crew member from a team list. |

Two functions are written like result handlers but are in neither table, so nothing can call them:
- `result_ship` prints "Computer Show not supported yet" after playing a movie.
- `result_game` prints "> Game result".

`Object::queue_beam` ("Beam Single not supported yet") is not called either.

## converse.cpp: conversations

| Address | Name | Purpose |
|---|---|---|
| `0x9c05f` | converse_load | Loads a conversation from w%03xc%03d.bst with all its situations: responses, text lists, who-can-say, change-acts. |
| `0x9c9fd` | converse_free | Stores the states of a conversation in the shared tables, the first time, and frees the rest of it. |
| `0x9ccb4` | converse_hold | Loads a conversation, holds it from one situation until it ends (or only loads its states), frees it. |
| `0x9cd76` | converse_apply_change_act | Applies a change-act to response (world, conversation, situation, response). It prints "Situation not found" or "Bad ACTIONID" on failure. A response in state 4 (locked) is never changed. |
| `0x9ce64` | converse_replay_close | Closes the current replay record; ten are kept, this one included. |
| `0x9cf54` | converse_replay_begin | Starts a new replay record. |
| `0x9cfb2` | converse_replay_add_line | Appends a spoken line ("%s: %s", the speaker's name and the text) to the replay record; with no record open, the line becomes a record of its own. Called from `talk_dispatch_line`. |
| `0x9d0fc` | converse_run | Runs a conversation from a situation: finds the situation, records the replay, opens it (`09ccb4`) and waits for the UI. The entry point for TALK, CONVERSATION results and sensors. |
| `0x9d470` | converse_replay_free_all | Frees all replay records. |
| `0x9d4bc` | converse_replay_last_voices | Backspace: plays the last three voice files (slots 2..0 of `0x1683b4`, oldest first), each until it ends or a key/click [dec]. Called from the bridge (bridge_key_pressed), the away screen (awayteam_key) and the speech/choice windows (newwins_dialog_event, newwins_scroll_key) on key 8. |
| `0x9d57c` | converse_copy_response_text | Copies a response's text into `rep_buffer`. |
| `0x9d5f6` | converse_replay_text | Plays a "Chorus": a situation in which several people speak in turn without a choice list. Used by the bridge (`bridge_previous_conversation`) and the computer. |
| `0x9d98f` | saveio_conversations | Saves or loads the conversation state blocks `convmem`, `sitmem`, `actmem` and `replay`. |
| `0x9e025` | saveio_globals | Saves or loads the window globals as tagged records: tag 0 the choice-list origin `0x102f14`, 1 the bubble origin `0x102f18`, 2 a 0x20-byte block at `0x211568`, 3 `0x210350`, 4 `0x159ebc`, 5 `0x20fdc8`. The list ends with tag -1. |

## loader.cpp: reading .bst records

| Address | Name | Purpose |
|---|---|---|
| `0x9e2d1` | MajorOrd::loader_read_entry | Reads one entry: its optional CONDITION, then each result record, by type (0x1110…). It prints "Wasn't expecting a condition", "Unknown choice type" or "Bad record". |
| `0x9e983` | loader_read_entry_list | Reads an entry list until its end record. Prints "bad result record". |
| `0x9ea9c` | loader_alloc_entry | Allocates an entry node (`MajorOrd`). |
| `0x9eb39` | loader_load_object_file | Loads an object file `o_%06x.bst`: its header (`0a0328`), description, and the USE / GET / LOOK / TIMER lists. Prints "Couldn't load object" or "Unknown record". |
| `0x9ef55` | loader_read_descriptions | Allocates and reads the object's description block. |
| `0x9f02e` | loader_read_condition | Reads a CONDITION record (target, distance, who, skill, counter, the four object checks, tricorder). |
| `0x9f315` | loader_read_alter | Reads an ALTER result (`alterR`). |
| `0x9f582` | loader_read_reaction | Reads a REACTION result (`reactR`). |
| `0x9f6da` | loader_command_record | Reads a COMMAND result (`commandR`). Prints "Unsupported command type". |
| `0x9f8a1` | loader_read_screen | Reads a SCREEN result (`screenR`). |
| `0x9fa69` | loader_read_path | Reads a PATH result (`pathR`). |
| `0x9fc1c` | loader_read_general | Reads a GENERAL result (`generalR`). |
| `0x9fd23` | loader_read_conversation | Reads a CONVERSATION result (`convR`). |
| `0x9fe2c` | loader_read_beamdown | Reads a BEAMDOWN result (`beamR`). |
| `0x9ff0d` | loader_read_trigger | Reads a TRIGGER result (`triggerR`). |
| `0x9ffea` | loader_read_communicate | Reads a COMMUNICATE result (`commR`). |
| `0xa00e3` | loader_read_choice | Reads a CHOICE result (`choiceR`) and its two branches. |
| `0xa021f` | loader_read_planet | Reads a PLANET result (`planetR`). |
| `0xa02ee` | loader_skip_result_1119 | Stub that returns 0. It stands in for the record types the loader skips (ENCOUNTER and the unused ones). |
| `0xa030b` | loader_skip_result_1121 | Stub that returns 0, as above. |
| `0xa0328` | loader_read_object_header | Reads an object header (`object`): id, name, flags, state, screen, position, timer, talk string, sprite. |
| `0xa06b9` | loader_load_phaser_file | Loads `p_%06x.bst` (`PhaserData`): signed stun and kill thresholds and the STUN / GTP / KILL lists. Prints "unexpected stun/gtp/kill record". |
| `0xa0a45` | loader_load_phaser_map | Loads the phaser map (`PhaserTable`): which objects have a `p_` file. |
| `0xa0c14` | load_world | Loads a world's manifest: its screens and their object lists. Prints "No world manifest found for this world". Then enters the screen (`load_screen`). |

## screen.cpp: screens and running lists

| Address | Name | Purpose |
|---|---|---|
| `0xa0da4` | screen_load_world_tables | Loads a world's screen tables: entrances `sl_%03d.scr`, advice `w_%03da000.dat`, startup records `w_%02xstrt.bst`. |
| `0xa139a` | load_screen | Changes screen: flushes queues, saves diffs of the objects leaving, loads the new screen's objects, places the team at the entrance, then runs the startup record ("START UP on %d"). |
| `0xa1953` | screen_build_object_list | Builds the screen's object list: loads each object, applies its diff and creates its sprite. Prints "Invalid screen id". |
| `0xa1c49` | screen_place_away_team | Places the away team on the screen: sprites, walk boxes, followers. |
| `0xa2272` | screen_free_sprites | Frees the screen's sprites. |
| `0xa2360` | screen_unload_objects | Loads the objects that a screen expects but which are not yet in memory. Prints "Couldn't find expected object". |
| `0xa248e` | screen_load_crew_and_inventory | Loads the crew (world 0) and inventory objects. Prints "Couldn't load crew or inventory". |
| `0xa26ec` | result_run_entries | **Runs an entry list** with the 0xa004 carry mask and stop-here. |
| `0xa27a7` | result_run_list | Runs an entry's results through the handler table `0x1683ec`. Prints the context ("CTX: my … action … other … who … x,y") and "Synchronization lost". |
| `0xa28e6` | result_alter | **ALTER** (result slot 0): flags, position, name, talk string, state, timer, animation, description, universe position. |

## result.cpp: result handlers and helpers

| Address | Name | Purpose |
|---|---|---|
| `0xa32ca` | result_reaction | **REACTION** (slot 1): stuns, kills, injures or heals, or beams the target to x,y or to a screen. Prints "Stun object %s" and "Kill object %s"; "This beam react type is not supported" on a bad type. |
| `0xa3ff5` | result_command | **COMMAND** (slot 2): queues an action on an object, with its own who / other. |
| `0xa40ec` | result_screen | **SCREEN** (slot 3): changes screen and entrance, sets advice ids for one screen or all ("DoChangeAdvice"), returns to a world. Screen 254 ends the game. |
| `0xa45f0` | result_path | **PATH** (slot 4): switches walk regions by id; gives an object a sprite path. |
| `0xa471b` | result_general | **GENERAL** (slot 5): movie, sound, then action `field/1000` with argument `field%1000` (warp movie, starmap entry, wait, trigger reset `trigger_restart_timers`, repair `gl_reset_all_damage`, computer library changes). |
| `0xa49bb` | result_beamdown | **BEAMDOWN** (slot 7): stores the transporter destination at `state+0x30..0x38`. A screen of 0 clears it. |
| `0xa4a86` | result_trigger | **TRIGGER** (slot 8): enables or disables a trigger by id. Prints "Invalid trigger id in object". |
| `0xa4b4f` | result_communicate | **COMMUNICATE** (slot 9): posts a pending hail (`speeches_announce_hail`). Prints "Invalid talk string for a hail". |
| `0xa4cd4` | result_conversation | **CONVERSATION** (slot 6): applies change-acts through `converse_apply_change_act`. |
| `0xa4d91` | result_choice | **CHOICE** (slot 11): yes/no window, then runs branch 0x1126 or 0x1127. |
| `0xa4f28` | result_ship | Unused handler: plays a movie, then prints "Computer Show not supported yet". |
| `0xa4fe8` | result_game | Unused handler: prints "> Game result". |
| `0xa5047` | result_planet | **PLANET** (slot 10): prints "> Planet result" and does nothing else. |
| `0xa50a6` | result_encounter | **ENCOUNTER** (slot 12): prints "Encounter react type not implemented" and returns 0. |
| `0xa50f3` | result_free_entry_list | Frees an entry list and its results. |
| `0xa5193` | Object::alter_get | ALTER flag 0x08: puts the object into the inventory (list `state+0x7c`) and records the diff ("Got object %x"). |
| `0xa5235` | Object::alter_drop | ALTER flag 0x04: drops the object onto the current screen ("Object %x is Dropped"). |
| `0xa52f8` | Object::rejoin_team | Puts a crew member back into the away team, on their feet when asked. |
| `0xa5415` | Object::fall_stunned | A crew member falls stunned: out of the away team, into the stunned crew. |
| `0xa5546` | Object::alter_activate | ALTER flag 0x100: activates the object ("Object %x is Activated"). |
| `0xa557d` | Object::alter_deactivate | ALTER flag 0x80: deactivates the object, removing it from the inventory and the away team ("Object %x is Deactivated"). |
| `0xa56a3` | Object::alter_walk_unsupported | ALTER walk: prints "Walk Object not supported yet". |
| `0xa56c2` | Object::stop_walking | Stops an object that is walking: clears its queue (`Object::queue_op(obj, 2)`) and its sprite path. |
| `0xa570c` | Object::alter_rejoin_or_stun | ALTER flag 0x20: puts a crew member whom flag 0x10 took out back into the away team; sets the stunned flag of anything else. |
| `0xa57ad` | Object::alter_leave_or_unstun | ALTER flag 0x10: takes a crew member out of the away team and remembers them in L_ORIGINAL_TEAM; clears the stunned flag of anything else. |
| `0xa5883` | Object::queue_beam | Unused: prints "Beam Single not supported yet". |
| `0xa58e2` | result_within_distance | `(x2−x1)² + (y2−y1)² <= d²`: the "how close" test. |
| `0xa5939` | result_check_condition | **The condition evaluator** ([internals §2.3](../sttng_ovl_internals.md#23-the-condition-evaluator-result_check_condition-dec-key-branches-asm)). |
| `0xa64e4` | trigger_tick | **Trigger tick**: tests enabled triggers whose on-mission byte matches the argument, and fires the first one that passes. |
| `0xa663c` | trigger_test_proximity | Trigger type 2, PROXIMITY. |
| `0xa6803` | trigger_test_never | Trigger type 3: never fires. |
| `0xa6885` | trigger_find_by_id | Finds a trigger by id in the list `0x2115a4`. |
| `0xa68d7` | trigger_test_normal | Trigger type 0, NORMAL: always true. |
| `0xa68f1` | trigger_test_timer | Trigger type 1, TIMER: arms itself on the first call, then fires every `period × 0x123` clock units. |
| `0xa6972` | trigger_load_dat | Loads `TRIGGER.DAT` into the trigger list. |
| `0xa6a29` | trigger_save | Saves the triggers: static ones as (id, enabled) when dirty (`trigger_write_static`), dynamic ones whole (`trigger_write_dynamic`). |

## trigger.cpp

| Address | Name | Purpose |
|---|---|---|
| `0xa6acf` | trigger_load_saved | Loads the triggers from a save ("Reading %d saved triggers", "Couldn't find trigger id %d"). |
| `0xa6f43` | trigger_write_static | Writes the static trigger states. |
| `0xa711a` | trigger_write_dynamic | Writes the dynamic triggers ("Unknown trigger type %d"). |
| `0xa73a7` | trigger_create_dynamic | Creates a dynamic trigger (`DynTrggr`). Its only caller is `encountr_schedule_route_triggers` (astro_encountr.cpp), which, when a course is plotted, clears them all and adds a type-2 trigger on the Enterprise (`0x5f0100`) for each encounter on the path, with a callback that `univrtns_call_handler` calls through +0x2c [dec]. |
| `0xa74bd` | trigger_remove_dynamic | Removes and frees a dynamic trigger once it has fired (from the trigger tick). |
| `0xa750b` | trigger_remove_all_dynamic | Removes all dynamic triggers (a new course). |
| `0xa7573` | trigger_free_all | Frees the whole trigger list. |
| `0xa7611` | trigger_resume_after_pause | Pause bookkeeping: on resume, pushes every enabled ship TIMER trigger's deadline back by the time spent paused. |

## object.cpp: objects, queues and actions

| Address | Name | Purpose |
|---|---|---|
| `0xa76c9` | trigger_restart_timers | GENERAL 4: restarts every enabled TIMER trigger (clears its arm time). |
| `0xa77b4` | object_alert_free | Frees the cached object records of a world. |
| `0xa780d` | object_test_flags | Looks up or loads an object and applies its diff. Prints "Invalid object id %lx". |
| `0xa78a5` | object_who_can | Collects the away-team members that have a given skill or crew bit (the "who can" test, 0x10 meaning anyone). |
| `0xa7a3b` | object_load | Loads object `o_%06x.bst` and its phaser data, then applies the saved diffs ("Applying diff to object", "Applying result counter diff"). |
| `0xa7be9` | object_timer_tick | **Object timer tick**: queues TIMER on each timed object whose deadline has passed ("Executing timed result on object"). |
| `0xa7cad` | object_move_in_galaxy | Moves objects through the galaxy. ALTER with a universe position on any object but the Enterprise (`result_alter`) queues a mover {id, start, 0x19938 units = 360 s, from, to}; this interpolates it linearly every frame and lands it on `to` at the end; positions must stay within 0..0x9f [dec]. No shipped script ALTERs a universe position on anything but the Enterprise [data], so this never runs in the shipped game. |
| `0xa7eac` | Object::rebuild_presence | Rebuilds an object's on-screen presence after a change: an active walk_type-3 object on the current screen joins the action-square list ("Object %lx added to action square") and its region is taken from its x,y (mode 1); if a walker already stands in that region the square fires at once. Also the timed list and the sprite [dec]. |
| `0xa89cc` | object_empty_stub | Empty. |
| `0xa89dd` | object_create | Allocates a new object record (`OBJECT`). |
| `0xa8a7a` | object_save_all_diffs | Saves the diff of every object in the current world ("Saving diff for object"). |
| `0xa8ae4` | Object::unload | Unloads an object: saves its diff and phaser diff, then frees its lists and sprite. |
| `0xa8fc0` | object_unload_all | Unloads all objects. |
| `0xa9023` | object_find_loaded | Finds a loaded object by id (hash list). |
| `0xa908e` | object_find | **ObjectFind**: finds the object, loading it if needed. Prints "ObjectFind(%lx) incorrect", "Object id … ERROR", "required file". |
| `0xa9143` | object_any_has_flags | True if any away-team member has one of the given crew bits. |
| `0xa91a0` | object_debug_message | Debug: dumps `OBJECT STRUCT` to the debug window. |
| `0xa91db` | object_find_action_square | Finds the action square standing in a region: walks the action-square list (`g_vmstate+0x88`) for the first object whose region (+0xc4, set by `awaycurs_depth_scale_at`) equals the argument [dec]. |
| `0xa9237` | object_walk_done | **End-of-walk callback** for every walker (player walks, followers, COMMAND WALK): plays anim 0x4e, finds the walkable region under its feet (`awaycurs_depth_scale_at` mode 2), USEs the action square in that region with the walker as `who` (`object_find_action_square`, `object_perform_action`), then runs the walker's queued actions (`Object::queue_op`) [dec]. |
| `0xa92ee` | object_perform_action | **Performs an action** (USE / GET / LOOK / TIMER / WALK / TALK / combat) on an object with who / other / x,y: picks the list, runs it, and falls back to the defaults when nothing happened ("Executing (%x,%d,%x,%x,%d)", "Unknown event type"). |
| `0xaa490` | object_queue_nonempty | True when the action queue `0x2115c4` is non-empty. |
| `0xaa4bf` | Object::queue_op | Action-queue operations: add (`_QUEUE_`), flush (`_QUEUE_FLUSH_`), clear (`_QUEUE_CLEARED_`). |
| `0xaa8fa` | object_queue_delayed | Queues a delayed action (walk there, then do it): "Delay (%x,%d,%x,%x,%d,%d)". |
| `0xaaa9c` | vmstate_create | Creates the world object tables (`WorldObj`) and loads crew and inventory. |
| `0xaadf9` | vmstate_free | Frees the VM state block `0x2115b8` and all its lists. |
| `0xaaf8e` | object_talk_fallback | TALK fallback: runs the object's talk string (`talk_dispatch_line`). |
| `0xab0f9` | object_first_crew | Picks the first crew member of a team list in the order from `0x168448`. |
| `0xab186` | Object::test_flag | Tests a flag bit in an object's flags (+4). |
| `0xab1b7` | object_has_flags | ObjectFind, then tests a flag bit. |
| `0xab1f7` | object_is_required | True if an id is in the "required objects" list `state+0x14`. |
| `0xab260` | object_crew_hit_effect | **Crew hit effect**, from the damage handler `Object::phaser_hit` when a crew member (id < 0x10) is newly stunned or killed without being stunned first: snaps the sprite to its spot, plays anim `param + 0x3c` (default 6, so 0x42) and the cry `fe%02x%04x.vac` (crew index, short at `0x16846c + 2*index`, -1 = none) [dec]. |
| `0xab389` | Object::phaser_hit | Phaser hit on an object: runs its STUN / GTP / KILL lists against the PhaserData thresholds and records the damage diff. |
| `0xab55e` | Object::fire_phaser | Fires the away-team phaser: checks that the user has the phaser ("User of phaser does not have correct …"), plays `hphaser.rac` / `c_phaser.mac` and the beam animation, then hits (`0ab389`). |
| `0xabca4` | PhaserBeam::is_active | Accessor: byte +0x1a. |
| `0xabcc4` | Sprite::get_frame_offset | Accessor: address of +0x70. |
| `0xabce4` | Sprite::get_last_position | Accessor: address of +0xa8. |
| `0xabd08` | object_diff_alloc | Allocates from the diff pool (`diffpool`). Prints "Cannot allocate diff pool". |
| `0xabe0c` | Object::apply_diffs | Applies an object's saved diffs (`Object::diff_apply_core` with a core record; `Object::diff_apply_looks` with a creation record, which finds nothing to restore). |
| `0xabe6a` | Object::record_diffs | Records all diffs of a changed object: core, screen, phaser and result counters. |
| `0xabf14` | object_write_diff | Writes an object's diff to the save ("Diff file updated for obj"). |
| `0xac08c` | object_read_diff_chunks | Reads the diff chunks from a save: `diff_core`, `diff_obj`, `diff_phas`, `diff_scrn`, `diff_start`. |
| `0xac2ed` | Object::save_counters | Saves DO WHEN / DO UNTIL counters (`Counter`) as diffs. |
| `0xac492` | Object::restore_counters | Restores the result counters of an object. |
| `0xac599` | object_has_counter_diff | True if an object has a counter diff. |
| `0xac5cb` | object_find_counter | Finds a counter by (object, entry, result). |
| `0xac623` | object_free_diffs | Frees the diff lists. |
| `0xac665` | object_diff_chain_add | Appends a diff to the chain ("Diff added"). |
| `0xac6e5` | object_diff_chain_remove | Removes a diff from the chain ("Couldn't find diff in chain"). |

## diff.cpp: save-game deltas

| Address | Name | Purpose |
|---|---|---|
| `0xac773` | Object::diff_record_created | Records an object's looks and place in a creation record. |
| `0xac8ab` | Object::diff_record_core | Records an object's full state in a core record, in place of its creation record. |
| `0xacb8c` | Object::diff_apply_core | Restores an object's full state and its phaser state. |
| `0xacdde` | Object::diff_apply_looks | Restores only an object's looks, place and timer, and its phaser state. |
| `0xaced6` | Object::diff_record_phaser | Records an object's phaser state: health, stun and the two deadlines. |
| `0xad042` | Object::diff_apply_phaser | Restores an object's phaser state. |
| `0xad13a` | diff_screen_move_direction | Looks up a diff of a given kind for an object. |
| `0xad1a8` | diff_remove_screen | Removes an object's screen diff. |
| `0xad1e7` | diff_next_arrival | Returns the next object that was moved to a screen, -1 after the last. |
| `0xad301` | Object::diff_record_screen_move | Records moving an object between screens (`DiffScrn`). |
| `0xad435` | diff_record_startup | Records a screen-startup / advice change (`DiffSS`). |
| `0xad6d4` | diff_apply_startup | Applies a screen-startup diff when a screen is entered. |
| `0xad79a` | diff_object_has_any | True if an object has any diff. |
| `0xad7e4` | diff_find_screen | Finds an object's screen diff. |
| `0xad823` | diff_find_startup | Finds a screen's startup diff. |
| `0xad84a` | diff_find | Finds a diff by (object, kind): the lookup used by every function above. |
| `0xad94e` | diff_save | **Save**: writes objects, diffs, triggers and lists. |
| `0xadf3d` | diff_write_members | Writes the members of one object list, as pairs of list and id. |
| `0xadfc6` | diff_unload_before_load | Before a load: unloads the current world's objects and the away team. |
| `0xae294` | diff_load | **Load**: reads the chunks back, reloads objects, screens, triggers (`trigger_load_saved`) and the talk window (`txtdraw`). |
| `0xaf290` | saveio_objects | Save / load switch: calls `0ad94e` or `0ae294`. |
| `0xaf2cd` | Object::diff_store_person | Fills the core record of a member of the team for a saved game, and drops its earlier record. |
| `0xaf53a` | Object::diff_load_person | Restores a member of the team from a saved game's core record. |
| `0xaf75b` | diff_write_queues | Writes the two queues of waiting actions. |
| `0xaf938` | diff_read_queues | Reads the two queues of waiting actions, which turns their order round. |
| `0xafc1c` | diff_random | Bit test on a 16-bit starmap "known" mask (used by the universe code, not the VM). |
| `0xafc64` | Object::show_line | Shows one talk-string line in a bubble and waits (used by `talk_dispatch_line`). |

The format these write is described in [save-games.md](save-games.md).

## talk.cpp

| Address | Name | Purpose |
|---|---|---|
| `0xafd5f` | talk_dispatch_line | **Talk strings**: interprets an object's talk string. It shows bubbles, runs conversations (`converse_run`), records replays (`09cfb2`), and handles advice ("Fire Advice %d Level %d by %05x") with the stock fallback `@95,34,42`. |

## tricord.cpp: the tricorder screen

Reached from `talk_dispatch_line`'s `~N` branch (0xb0242: `tricord_run(world, atoi(s + 1))`).

| Address | Name | Purpose |
|---|---|---|
| `0x4158d` | tricord_run | Records readings `world×10000 + |N|×10 + k` (k 9..0, those in the 0x15a288 table) and, for N ≥ 0, runs the modal screen. |
| `0x40d2c` | tricord_create_controls | Builds the screen's windows: page and reading buttons, RESUME, the A/B switch, counters and the text pane. |
| `0x4132a` | tricord_show_reading | Loads a reading's computer entry (`Computer::record_reading`), refreshes this world's list and wraps the text (`Computer::wrap_tricorder_text`). |
| `0x40180` | regions_count_replay_pages | Counts the text pages. |
| `0x4021c` | tricord_mode_switch | The A/B switch: readings or the conversation replay log ("No available conversations."). |
| `0x4042d` / `0x40504` | tricord_page_up / tricord_page_down | Page up / down. |
| `0x405cc` / `0x4070f` | tricord_log_prev / tricord_log_next | Previous / next reading or record. |
| `0x4086b` | tricord_draw_page | Draws the pane: picture on page 0, 20 px font-2 lines, font-3 counters; disables buttons at the ends. |
| `0x5760f` | Computer::record_reading | Records a reading (once; newest first at db `+0x22c`), unhides its folder and entry, and loads the entry. |
| `0x54cef` | Computer::has_reading | Is this number in the readings table? |
