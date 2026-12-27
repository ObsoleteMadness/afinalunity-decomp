# DOS object saves and save generation

[DOS save file format](save-game-format.md) defines the container and the other eight blocks. [Save games](save-games.md#rebuilding-the-world-on-load) explains when the engine applies the records below. Use little-endian fields of the stated width and treat `0xffffffff` as the 32-bit `-1` sentinel where shown.

## Block 6 layout

Read these sections in order. Sizes exclude the chunk marker unless specified. All chunk markers are `u32` words.

| Marker | Bytes after marker |
|---|---|
| `0x01010101` | `u32` game clock. Repeat `u32 kind` and the corresponding [record](#diff-records). A bare kind of `0xffffffff` ends the chain. |
| `0x10101010` | `u8 leaving_screen`, then ten 32-bit fields in order, phaser setting, selected ID, team lead ID, screen, world, next entrance, entrance, beam screen, beam world, beam entrance. 41 bytes total. |
| `0x40404040` | [Delayed walk queue](#action-queues) |
| `0x04040404` | [Ready action queue](#action-queues) |
| `0x02020202` | Three separate lists of `0xe4`-byte [core records](#creation-and-core-records) in order, away team, stunned crew and original team. Each list, including an empty one, ends with a full `0xe4`-byte record whose first word is `0xffffffff`. An encoder can zero the rest of a terminator. Ordinary records use kind `2` in their own header, with no preceding kind word. |
| `0x20202020` | [Object membership pairs](#membership-lists), then the [VM tail](#vm-tail-and-triggers) through the block end |

### Diff records

Record offsets are relative to the start of the record body. Every record has four `u32` header words, ID at `0x00`, kind at `0x04`, value at `0x08`, saved link at `0x0c`. The file chain adds a separate copy of the kind before that header. The loader replaces the saved link word as it builds the chain. Use zero for the value and link when writing a new core record, and retain existing bytes during lossless edits. The first matching record in file order wins for each lookup. Screen and startup lookups also match the world. [Definitions](../../src/include/diff.h) · [Reader and writer](../../src/newobj/diff.cpp)

| Kind | Record bytes | Meaning |
|---|---|---|
| `1` | `0x34` | `DIFF_CREATED`, compact object changes through the position fields |
| `2` | `0xe4` | `DIFF_CORE`, full saved object fields |
| `4` | `0x24` | `DIFF_PHASER`, phaser state |
| `8` | `0x1c` | `DIFF_SCREEN`, screen movement |
| `0x10` | `0x38` | `DIFF_STARTUP`, overrides for a screen's startup parameters |

`0x20` is the engine's in-memory result-counter kind. It has no on-disk record in this writer. A parser cannot skip an unknown kind within the chain by length because the record carries no length field. It can retain block 6 as an opaque payload when its decoder encounters an unsupported kind.

#### Creation and core records

The compact record ends at `0x34`. A core record starts with the same fields and continues to `0xe4`. For a generated object override, use kind `2`. The `DIFF_CREATED` branch in the current loader looks up kind `2` during application, so emitting kind `1` alone does not apply its fields.

| Offset | Type | Field |
|---|---|---|
| `0x10` | `u32` | Packed flags |
| `0x14` | `i8`, padding byte | State |
| `0x16` | `3 × i16` | Layer, animation, sprite ID |
| `0x1c` | `6 × i32` | Local x/y/z then universe x/y/z |
| `0x34` | `2 × i32` | `unused_value_a`, `unused_value_b` |
| `0x3c` | `4 × u8` | Screen, exit cursor, exit flags, reserved |
| `0x40` | `2 × i32` | Voice ID, voice group |
| `0x48` | `3 × i16` | Voice subgroup, width, height |
| `0x4e` | 20 bytes | Name |
| `0x62` | 100 bytes | Talk text |
| `0xc6` | `2 × u8` | `unused_exit_byte_a`, `unused_exit_byte_b` |
| `0xc8` | `u32` | Region |
| `0xcc` | `i8`, `u8`, 2 padding bytes | `unused_byte`, walk type |
| `0xd0` | `u32` | Transition object ID |
| `0xd4` | `2 × i16` | Skills, timer |
| `0xd8` | 4 reserved bytes | Preserve when editing |
| `0xdc` | `i16`, 2 padding bytes | `unused_short` |
| `0xe0` | `u32` | Relative timer word. Loader adds this to the restored clock modulo 2³². |

For a byte-equivalent writer, the current engine puts `timer - clock` in `0xe0`. To target a specific absolute deadline through the reader, encode `(desired_deadline - saved_clock) & 0xffffffff`. The timer period at `0xd6` is a separate field. A generator can use zero at `0xe0` for the loader's default deadline of the current clock. [Core and crew read/write paths](../../src/newobj/diff.cpp) · [Timer execution](../../src/newobj/object.cpp)

#### Phaser, screen and startup records

| Kind | Offset | Layout |
|---|---|---|
| Phaser | `0x10` | `u16 unused_value`, then seven `u8` fields in order, max health, health, initial stun health, stun health, stunned, maximum damage setting, maximum GTP setting |
| Phaser | `0x19` | Three reserved bytes, then `u32` relative deadline for `last_recovery_time` at `0x1c`, and `u32` relative deadline for `last_heal_time` at `0x20`. Encode each as deadline minus saved clock. |
| Screen | `0x10` | `i32 world, i32 new_screen, i32 original_screen`. The header ID is the object's ID. |
| Startup | `0x10` | `i32 world, i32 screen, i32 target, i8 action`, three padding bytes. The header ID is the screen ID. |
| Startup | `0x20` | `i32 actor, i32 other, i32 x, i32 y` |
| Startup | `0x30` | `i16 advice_id, i16 advice_timer, i8 no_walking, i8 can_call_ship, i8 events_hidden`, one padding byte. `no_walking` controls walking availability. |

### Action queues

Each queue has a `u32 count` followed by `count` 24-byte records. The fields are `u8 action`, three padding bytes, `u32 target_object_id`, `u32 other_id`, `u32 actor_id`, `i32 x`, `i32 y`. The action is the VM event number (0 use, 1 get, 2 look, 3 timer, 4 walk, 5 talk, 6 talk without walking). The loader resolves the target ID to an object and prepends each record to the corresponding list. Retain disk order for a lossless rewrite, or reverse the desired list order when generating a new queue. `0xffffffff` represents a missing target in the walk queue. Give a generated ready action an existing target ID. [Queue I/O](../../src/newobj/diff.cpp) · [Action context](../../src/include/results.h) · [Event execution](../../src/newobj/object.cpp)

### Membership lists

Write zero or more `u32 list_kind, u32 object_id` pairs, then `u32 0x11, u32 0xffffffff`. Emit pairs in desired list order. The loader appends objects to the lists and skips duplicates. Crew on the away team, stunned crew and the original team use the snapshot lists above. The stunned-object list below is a separate list. A carried item starts from its `.bst` definition even when it has no diff. [List writer and reconstruction](../../src/newobj/diff.cpp)

| Kind | List | Kind | List |
|---|---|---|---|
| `0x00` | Crew aboard | `0x09` | `L_NEVER_FILLED` |
| `0x03` | Away inventory | `0x0a` | Sprites |
| `0x04` | Ship inventory | `0x0b` | Scaled objects |
| `0x05` | Action squares | `0x0d` | Timed objects |
| `0x06` | Stunned objects | `0x0e` | `L_UNUSED_AC` |
| `0x07` | On-screen objects | `0x0f` | Beam queue |
| `0x08` | Voiced ship objects | `0x10` | `unused_list` |

### VM tail and triggers

Immediately after the membership terminator is a 42-byte VM tail. Offsets are relative to the first byte after the pair `0x11, 0xffffffff`.

| Offset | Layout |
|---|---|
| `0x00` | `u8 unused_kind`, `u32 unused_id`, 12 bytes of `unused_ids` |
| `0x11` | `unused_action`: `u8 kind`, `u32` object ID (`0xffffffff` for none) |
| `0x16` | the four parameters of `unused_action`, the second one first |
| `0x26` | `u32 hintLevel`, the away-mission hint level |

Next come the static trigger marker `0x30303030`, `u32 count`, `count` pairs of `u32 trigger_id, u32 enabled`, then the end marker `0x06060606`. The loader reloads `TRIGGER.DAT` and applies the low byte of each saved `enabled` word to that trigger ID. Write a zero count to use the resource defaults.

The dynamic trigger marker `0x03030303` follows, then `u32 byte_count`, that many bytes of concatenated trigger records, and `0x06060606`. Common fields are `i32 id`, `u8 payload_size`, `u8 changed`, `u8 on_mission`, one padding byte, `i32 kind`, `i32 target`, `u8 enabled`, `u8 chance`, `i16 x`. For each record, add `payload_size` to the base size below to find the next record. Keep handler payload bytes opaque and tied to the matching build. Use an empty dynamic chunk for a fresh mission template.

| Kind | Base size | Fields after common header at `0x14` |
|---|---|---|
| `0` normal | `0x18` | 4 bytes of kind-specific storage |
| `1` timer | `0x20` | `i32 period` in seconds, `u32 last, u32 next` in absolute game-clock units |
| `2` proximity | `0x28` | `i16 y, i16 z, i16 radius, i16 reserved, i32 from_id, i32 to_id, u8 inside`, 3 padding bytes |
| `3` never | `0x1c` | `u32 deadline, u32 last` |

Finally read `u32 length` and `length` bytes of NUL-terminated talk-log text repeatedly until a bare `0xffffffff`. Each length includes the NUL. The sentinel ends block 6. [VM tail I/O](../../src/newobj/diff.cpp) · [Trigger definitions](../../src/include/trigger.h) · [Trigger I/O](../../src/newobj/trigger.cpp)

## Generate an away-mission save

A fresh `SAVEGAME.0` from the target executable and resource set makes a complete baseline. The repository's generator keeps the other eight blocks byte-for-byte and replaces block 6, including its size field. Starting with a template retains the computer database flags, astrogation tables, installed movie count and ship systems required by the same build. For an edit to a mid-game save, also preserve its clock and untouched trigger, dialogue and region state. [Working generator](../../tools/world_saves.py)

1. Choose a real world, screen and entrance from the [world database](world-database.md#screens). Object IDs generally have the form `0xWWSSNN`, and crew and shared equipment have their own IDs. Use the actual resource filename `o_%06x.bst`. The active world for Frigis II is `5`, with beam world `8`. For ship starts, keep the template's world `0x5f` and ship screen fields. [Object IDs](README.md#object-ids) · [Ship loop](../../src/main/shiploop.cpp)
2. Build a full crew snapshot per away member from the resource's object header. Set its screen, x and y using the chosen entrance's vertices in `sl%03d.scr`. Set `selectedId` to a member of the generated away team. The fixture generator uses `0xffffffff` for `teamLeadId`, sets both entrance values to 0, and sets the beam destination fields to the mission's entry point. For a handoff that depends on the team leader or a later beam destination, take those values from a real save of the intended mission. [Crew snapshot writer](../../src/newobj/diff.cpp) · [Screen and entrance loading](../../src/newobj/screen.cpp)
3. Put remaining crew IDs in list 0, issued equipment in list 3, and the remaining ship inventory in list 4. For the fresh ship roster, crew IDs are 0 through 8. Shared equipment IDs `0x7000` through `0x7004` are medical tricorder, tricorder, communicator, phaser and medical kit respectively. Use a core diff for an object whose default fields need an override, and a screen diff when an object must appear on a different screen from its resource placement. [Inventory operations](../../src/newobj/result.cpp) · [Mission equipment example](../../tools/world_saves.py)
4. For a new mission entry that should run its startup script, enqueue the startup action in the ready queue. Loading the saved screen with `reload = 1` bypasses normal startup enqueueing. `w_%02xstrt.bst` has 45-byte records indexed by screen ID. At `screen * 45 + 8`, read `u32 target, u8 startup_action, u32 actor, u32 other, i16 x, i16 y`. A target of `0xffffffff` means there is no action. The engine's startup action table maps indices 0–6 to VM events `0, 1, 2, 1, 4, 5, 0`. Translate actor `0x10` to the selected member, widen x and y to signed 32 bits, and write the queue record in its own field order. When editing a save already inside a mission, keep its pending queue and startup progress. [Screen startup loading](../../src/newobj/screen.cpp) · [Fixture startup action](../../tools/world_saves.py)
5. Write the three snapshot terminators and the membership terminator, then append the template's VM tail for a fresh start or serialize the edited tail. Replace block 6's payload and update its size to payload length plus four. Write the result to a menu slot with a corresponding [index entry](save-game-format.md#container-and-slot-index).

### Initialize a core record from a BST object

This mapping uses offsets within the object record body. The resource begins with `u16 0x1100, u16 length`; the body starts four bytes into the file. Initialize the save record to zero, set header ID and kind, then copy or convert the fields below. Use the byte ranges in [creation and core records](#creation-and-core-records) when applying overrides. [Resource object loader](../../src/newobj/loader.cpp) · [Generator's object mapping](../../tools/world_saves.py)

| BST body offset | `CoreDiff` offset | Conversion |
|---|---|---|
| `0x04` | `0x3c` | Default screen byte |
| `0x06` | `0x4a` | Two `i16` sizes. Convert `1` to `-1`. |
| `0x0a` | `0x1c` | Sign-extend six `i16` coordinates to `i32`. |
| `0x16` | `0x16` | Three 16-bit fields for layer, animation and sprite |
| `0x1c` | `0xc8` | Region word |
| `0x20`, `0x21` | `0x10`, `0x14` | Sign-extend the flags byte as the loader does and copy the state byte. |
| `0x25` | `0xcc` | Two bytes for `unused_byte` and walk type |
| `0x28`, `0x58` | `0x4e`, `0x62` | Copy name and talk text into NUL-terminated fields of 20 and 100 bytes. |
| `0x40` | `0xd0` | Transition ID, from `ObjectRecord::transition` in the engine loader. |
| `0x54` | `0xd4` | Skills and timer (two `i16`) |
| `0xbc` | `0x34` | Sign-extend two `i16` values to `i32`. |
| `0xc4` | `0x40` | Voice ID, group and subgroup (10 bytes) |
| `0xce`, `0xd0` | `0x3d`, `0xc6` | Two bytes for exit cursor/flags, then two for `unused_exit_byte_a`/`unused_exit_byte_b`. |

`tools/world_saves.py` currently copies the transition word from BST offset `0x3c`. The table follows `loader_read_object_header()`, which reads `0x40`. Use the engine's mapping when generating records from resources. [Resource object loader](../../src/newobj/loader.cpp) · [Fixture generator](../../tools/world_saves.py)

### Worked inventory edit

To issue the standard tricorder from the ship locker in an away-mission save, find `(4, 0x7001)` in block 6's membership list. Remove that pair and add `(3, 0x7001)` to the away inventory entries. The new pair is `03 00 00 00 01 70 00 00`. Both pairs are eight bytes, so a one-for-one move leaves the block's size unchanged. The load path sets the carried flag and rebuilds the inventory entry for the tricorder. For edits that remove an item from the away inventory, also review any saved carried flag, screen and position for the item so its destination is consistent with its new list. [Inventory restoration](../../src/newobj/diff.cpp)

For a new mission state, validate that objects and screen resources can be resolved, parse the generated file back, and verify all nine payloads end on their declared boundaries. Then load the new slot in a copy of the target installation and check that the screen, crew, equipment and any queued startup action appear as intended.
