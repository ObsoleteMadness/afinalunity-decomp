# Save games

Use the [DOS save file format](save-game-format.md) for the container, slot index and block layouts. [DOS object saves and save generation](save-game-objects.md) defines the object records, resource mappings and steps for generating a playable save.

The game stores saves under the installation's `SAVEGAME` directory. The nine menu slots map to `SAVEGAME.1` through `SAVEGAME.9`. `SAVEGAME.0` is the restart snapshot, created by the ship loop when it is missing and loaded by the New Game action. `SAVEGAME.IDX` holds nine 31-byte slot names and is written after a successful menu-slot save. [Slot I/O](../../src/main/adminmnu.cpp) · [Ship loop](../../src/main/shiploop.cpp)

In the DOS format, each save starts with the 11 bytes `STTNG_GAME\0`, followed by nine blocks in fixed order. A block has a four-byte tag (`GNT\0` for blocks 0–6, `ONT\0` for blocks 7–8), a little-endian 32-bit size, and the payload. The size includes its own four bytes. `write_savegame()` calls each handler with `0` to write the payload and then fills in the size. `load_savegame()` checks the header and expected tags and calls each handler with `size - 4`. Handlers such as `saveio_objects()` also check markers within the payload. [Save and load dispatch](../../src/main/adminmnu.cpp) · [Python reader](https://github.com/discully/afinalunity) (`AFU/SaveGame.py`)

| # | Handler | Contents |
|---|---|---|
| 0 | `saveio_compstat` | Computer library visibility and tricorder readings ([COMPSTAT](astro-and-computer.md#compstat-and-the-save-games-compstat-block)) |
| 1 | `saveio_aststat` | Astrogation status, including the journey, locations, current selection and astrogation screen settings |
| 2 | `saveio_videos` | One seen byte per movie |
| 3 | `saveio_screen_regions` | Stored region flags by world and screen |
| 4 | `saveio_conversations` | Conversation, situation and response-state tables, replay history and the last three voice names |
| 5 | `saveio_travel_history` | Visited destinations with names and descriptions |
| 6 | `saveio_objects` | [Script VM and world state](#the-objects-block) |
| 7 | `saveio_enterprise` | [Ship systems and combat state](#the-enterprise-block) |
| 8 | `saveio_globals` | Tagged values for the choice-list position (0), speech-bubble position (1), 32 reserved bytes (2), pending course flag (3), warp-out video state (4) and away phaser row (5). `-1` ends the list. |

## The objects block

### Tracking changes and inventory

`object_load()` loads the base definition from `o_%06x.bst` using the object ID. Script results and movement set dirty bits on live objects. `Object::unload()` records pending changes when an object leaves memory, and `object_save_all_diffs()` flushes dirty objects still loaded before a save. Both feed `g_diff_chain`, so changes to objects on previously visited screens can still be written. `Object::record_diffs()` uses a compact creation record on its first pass without a core dirty bit or an existing full record. A core change replaces the creation record with a full record of the saved fields. The regular recording path skips IDs below `0x10`. [Object lifetime](../../src/newobj/object.cpp) · [Change records](../../src/newobj/diff.cpp) · [Script results](../../src/newobj/result.cpp)

The VM keeps carried items in `L_INVENTORY` and ship equipment in `L_SHIP_INVENTORY`. Picking up or dropping an item changes its away-inventory membership, and dropping it on another screen records a screen move. The save writes list membership as `(list kind, object ID)` pairs, so an item can be saved as carried even when it has no core diff. Away-team, stunned-crew and original-team members have dedicated snapshots of their live fields. [Inventory changes](../../src/newobj/result.cpp) · [Object block writer](../../src/newobj/diff.cpp)

### On-disk chunks

| Chunk id | Contents |
|---|---|
| `0x01010101` | 32-bit game clock, then change records. Each has a 32-bit kind followed by the record, whose 16-byte header holds the ID, kind again, value and a link word. Record sizes including that header are `1` `DIFF_CREATED` (`0x34`), `2` `DIFF_CORE` (`0xe4`), `4` `DIFF_PHASER` (`0x24`), `8` `DIFF_SCREEN` (`0x1c`) and `0x10` `DIFF_STARTUP` (`0x38`). A kind of `0xffffffff` ends the chain. |
| `0x10101010` | One flag byte, then ten 32-bit fields in order. Phaser setting, selected object ID, team leader ID, screen, world, next entrance, current entrance, beam destination screen, world and entrance. |
| `0x40404040` | Walk queue (`g_delayed_actions`). A 32-bit count followed by 24-byte records. Each holds a one-byte action kind, three padding bytes, a 32-bit object ID and four 32-bit parameters. |
| `0x04040404` | Action queue (`g_action_queue`), with the same record format. |
| `0x02020202` | Three lists of `0xe4`-byte `CoreDiff` snapshots in order. Away team, stunned crew and original away team. Each ends with a full record whose ID is `0xffffffff`. Snapshots include flags, state, animation, sprite ID, position, screen, voice, name, talk text and timer fields. |
| `0x20202020` | `(list kind, object ID)` pairs, eight bytes each, ending with `(0x11, 0xffffffff)`. Includes crew aboard (0), away inventory (3), ship inventory (4), action squares (5), stunned objects (6), on-screen objects (7), voiced ship objects (8), sprites (`0x0a`), scaled objects (`0x0b`), timed objects (`0x0d`), the beam queue (`0x0f`) and reserved lists. After the terminator come additional VM fields including `hintLevel`, the trigger chunks, then length-prefixed NUL-terminated talk-log lines ending with a length of `0xffffffff`. |

`hintLevel` is the away-mission hint setting derived at beam-down from difficulty and crew selection. `DIFF_COUNTERS` (`0x20`) keeps `DO WHEN` / `DO UNTIL` counts in the live diff chain across object unloads. The file writer only emits the five kinds above, and the file reader has no counter-record case. [Record definitions](../../src/include/diff.h) · [Object block I/O](../../src/newobj/diff.cpp) · [Beam-down setup](../../src/bridge/transprm.cpp)

### Rebuilding the world on load

1. `diff_load()` frees the current crew sprites, clears the old lists, and unloads the objects. It reads the saved clock and rebuilds the change chain in file order, replacing the link words with fresh pointers. It then restores the world fields and reloads the saved screen.
2. The screen loader starts from the world resource's object IDs, accounts for objects moved in or out by screen diffs, and applies saved startup changes. `object_load()` recreates objects from their `.bst` definitions and applies their recorded state through `Object::apply_diffs()`. The current implementation's `DIFF_CREATED` branch calls `diff_apply_phaser()`, which looks up `DIFF_CORE`, so a creation record by itself does not overlay its fields.
3. `diff_fix_list_pointers()` replaces both queues and resolves saved object IDs to live pointers. `diff_load()` restores the selected crew member and applies the three crew snapshots. It then calls `object_load()` for each membership ID and populates the corresponding VM list. For an away-inventory item it sets the carried flag and moves its coordinates off-screen. It also calls `awayteam_inventory_add()` to rebuild the UI entry, with a special case for ID `0x7002`. Finally it rebuilds the team's presentation and restores triggers and the talk log.

Full object records and crew snapshots restore `timerDeadline` by adding the saved timer field at `+0xe0` to the current clock. The write expression in both `diff_update_core()` and `diff_write_chain()` is `timer - diff_game_clock()`. Phaser records subtract the clock from each of their two deadlines on write and add it back on restore. [Object block loader](../../src/newobj/diff.cpp) · [Screen reconstruction](../../src/newobj/screen.cpp) · [Object loading](../../src/newobj/object.cpp)

The static trigger chunk (`0x30303030` … `0x06060606`) stores only changed triggers as `(ID, enabled)` records. Loading rereads `TRIGGER.DAT` and applies those states by ID. The dynamic chunk (`0x03030303` … `0x06060606`) stores full trigger records, including any timer fields, and the loader appends them to the trigger list. After all nine blocks load, the ship loop uses the saved world and screen to resume the ship screen or re-enter the away mission. [Trigger save and load](../../src/newobj/trigger.cpp) · [Ship loop](../../src/main/shiploop.cpp)

## DOS world saves for testing

Run `python tools/world_saves.py` after DOSBox has created a fresh Ensign
`build/dos_run/STTNG/SAVEGAME/SAVEGAME.0`. The script writes
`build/world_saves/SAVEGAME.1` through `SAVEGAME.8` and the matching
`SAVEGAME.IDX`. Pass `--template` to use a fresh restart save from another
installation.

`python tools/src/dos_load_save.py --world "World Mertens Orbital Station"`
stages the named save in the automation guest, loads it in the current DOS
build, and captures `build/dos_run/scene.png`. The seven away-mission saves
start at their scripted beam-down destinations with Ensign crews and equipment.
Frigis II uses its second-visit crew on the Frigis world data. The Enterprise
slot uses the fresh bridge state. Space combat is entered via story encounters
and has no Ensign away-team preset.

## The enterprise block

`0x08080808` precedes `g_ai_active` and `g_viewscr_trigger_arg`, the script argument used to select a combat screen. `0x0a0a0a0a` introduces the ship systems when present. The writer stores 30 bytes of the ship name, the system count, ship class, power and report structures, then a record for each system. The records include power, drain, damage, repair targets and gauge readings. Loading creates fresh ship systems, restores their saved state and keeps the reactor and battery pointers from the newly created ship. The loader resets the per-system drain and repair ticks. [Enterprise block I/O](../../src/space/space.cpp) · [Engineering systems](engineering.md)

The systems section ends with `0xa0a0a0a0`. The tactical section starts with `0x0b0b0b0b` and writes weapons armed, torpedo spread in engine units, shields raised, engineering and space delegation, full-view state and alert level. The loader reads past the two delegation bytes and sets delegation from the current difficulty. The block ends with `0xb0b0b0b0 0x80808080`. [Tactical state I/O](../../src/space/space.cpp)
