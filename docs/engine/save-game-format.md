# DOS save file format

[Save games](save-games.md) describes how the engine tracks and restores state. This reference gives the byte layout for a DOS parser or writer. [Objects, queues and generation](save-game-objects.md) covers block 6 and shows how to build a playable save from a template. DOS sizes and byte order apply throughout this page.

## Container and slot index

All integer fields are little-endian. `u8`, `u16`, `u32` and `i8`, `i16`, `i32` specify exact widths. `f32` and `f64` are IEEE floating-point values. Lay out fields consecutively unless an explicit offset or padding says otherwise. Keep fixed-width text fields at their full byte width. Read through the first NUL for display and retain the original bytes for a lossless round trip. DOS slot names in the repository's generator use CP437.

1. Read 11 bytes and check for `STTNG_GAME\0`.
2. For each block in the table below, read the four-byte tag and a `u32 size`. The payload starts at `block_start + 8`, its byte count is `size - 4`, and the next block starts at `block_start + 4 + size`.
3. Give each decoder a slice bounded by that block. Validate lengths, counts, markers and terminators within the slice. A container-only reader can retain the entire slice as bytes. Re-encode a block as `tag + u32(len(payload) + 4) + payload`. The ninth block ends the file.

| Index | Tag | Payload |
|---|---|---|
| 0 | `GNT\0` | [Computer](#0-computer) |
| 1 | `GNT\0` | [Astrogation](#1-astrogation) |
| 2 | `GNT\0` | [Movies](#2-movies) |
| 3 | `GNT\0` | [Screen regions](#3-screen-regions) |
| 4 | `GNT\0` | [Conversations](#4-conversations) |
| 5 | `GNT\0` | [Travel history](#5-travel-history) |
| 6 | `GNT\0` | [Objects and world state](save-game-objects.md#block-6-layout) |
| 7 | `ONT\0` | [Enterprise](#7-enterprise) |
| 8 | `ONT\0` | [Globals](#8-globals) |

`SAVEGAME.IDX` is a separate 279-byte file with nine consecutive 31-byte names. `SAVEGAME.n` uses the name at byte offset `31 * (n - 1)` for `n` from 1 to 9. Encode up to 30 bytes followed by NUL and pad the rest of that name with zeros. Empty slots can have zero-filled names. `SAVEGAME.0` is the restart snapshot and has no index entry. [Engine slot I/O](../../trek/main/adminmnu.cpp) · [Python slot writer](../../tools/world_saves.py)

## 0. Computer

The payload is `0x21c` bytes. At `0x000` are 256 bytes of hidden-entry bits, with entry `i` at bit `i & 7` of byte `i >> 3`. A set bit hides the entry. At `0x100` is a `u32` reading count. At `0x104` begin 35 eight-byte slots, each `i32 arg, i32 reading_id` in the current `ComputerReading` layout. Use the count to interpret active entries. The legacy data reader exposes the first 16 slots and treats the final 152 bytes as surplus. Preserve those bytes from the target build's template when editing an existing save. The reading ID is a game database key. [Computer definitions](../../trek/include/computer.h) · [Computer I/O](../../trek/astro/computer.cpp) · [Computer and tricorder behavior](astro-and-computer.md#compstat-and-the-save-games-compstat-block)

## 1. Astrogation

The payload is the in-memory `ast_stat.dat` image. Its length must match the resource loaded by the target build. The local DOS files have a `0x257c`-byte payload. A location is six `i16` values in the order sector, system, planet, moon, station, body, with `-1` for an unspecified component. A position is three `i32` values in x, y, z order.

| Offset | Layout |
|---|---|
| `0x000` | `u32` journey start clock, `f32` journey duration, `f32` progress, `u8` moving, 3 padding bytes, `i32` speed |
| `0x014` | Six positions in order, current/origin/destination in space, then current/origin/destination within the system |
| `0x05c` | Origin location, `i16` origin system ID, `i16` origin kind |
| `0x06c` | Destination location, `i16` reserved, `i16` destination kind |
| `0x07c` | 64-byte destination name |
| `0x0bc` | 384-byte planet palette (128 RGB triples) |
| `0x23c` | Two status bytes, `i8` impulse, one more flag byte |
| `0x240` | `i32` journey distance, then the selected location at `0x244` |
| `0x250` | One reserved byte, one flag byte, five reserved `i16` values |
| `0x25c` | `AstroScreenSaved`, detailed below |
| `0x2e0` | One reserved `u16`, then 512 `u16` exclusive end indices. Sector `s` starts at the previous sector's end, or zero for sector 0. |
| `0x6e2` | One `u16` state per system/body up to the final sector end index, followed by the station state words (64 in the DOS data). State bits include charted (`0x01`), inhabitants charted (`0x02`), story unlock (`0x04`), scanned (`0x08`) and story marker (`0x10`). |

Offsets below are relative to `0x25c`. Preserve reserved bytes and retain the full image when generating a start on a different screen.

| Relative offset | Layout |
|---|---|
| `0x00` | `u8` view, `i8` panel, `i8` speed mode, 1 padding byte |
| `0x04` | Three `i32` settings for warp (hundredths), impulse and maximum warp (hundredths) |
| `0x10` | Six `i32` distance components in light years, months, days, hours, minutes, seconds |
| `0x28` | `f64` scaled distance and `f64` distance in galaxy units |
| `0x38` | `i32` impulse power, `i32` warp power |
| `0x40` | Three positions for the space cursor cell, sector cursor cell and selected system |
| `0x64` | `i16` azimuth and `i16` elevation in degrees, `i16` zero and 10 unused bytes |
| `0x74` | `i16` filter, `i16` system bits, `i16` feature bits |
| `0x7a` | `i8` rotating, 1 padding byte, `i8` fresh, 3 padding bytes, `i32` selected sector |

The engine copies the selected location and screen settings out of the image on load. [Astrogation structure definitions](../../trek/include/astro.h) · [Astrogation save I/O](../../trek/astro/astro.cpp) · [Universe data](astro-and-computer.md)

## 2. Movies

One `u8 seen` per movie in the installed movie table's order. The handler requires the payload length to equal the target build's movie count (27 in the local DOS saves). [Movie I/O](../../trek/lib/movie.cpp)

## 3. Screen regions

Repeat `u32 length` and `length` record bytes until `length == 0xffffffff`. Each record body is `u32 world, u32 screen, u32 count`, followed by `count` flag bytes and three trailing bytes. The writer sets `length = count + 0x0f`. An empty block consists of the four-byte terminator. Region flags index the corresponding screen's region data. [Region I/O](../../trek/objects/regions.cpp) · [Screen resources](world-database.md#screens)

## 4. Conversations

The block starts with `u8 version = 0`, then six `u32` values in this order. Conversation count and capacity, situation count and capacity, response-state byte count and capacity. Counts determine how much data is on disk. Capacities are allocation sizes in records or bytes and must cover the respective counts.

| Array in file order | One element |
|---|---|
| Conversations | `i8 world, i8 id, i16 situation_count, i16 first_situation, u16 reserved, u32 saved_situations_link` (12 bytes) |
| Situations | `i16 response_count, i16 state_offset, u32 saved_states_link, u32 saved_responses_link` (12 bytes) |
| Response states | One `u8` per response. 1 set, 2 enabled, 3 disabled, 4 locked. |

`first_situation` and `state_offset` index the saved arrays. Preserve the indices and table order when editing. `first_situation == -1` denotes an unshelved conversation in the runtime representation. Use resource-backed IDs and existing table records for edits. The saved link words are runtime data and should be treated as opaque by a parser.

After the arrays is `u32 replay_count`. Each entry is `u32 length` followed by exactly `length` bytes. The entry starts with a second `u32` equal to `length`, then a stream of lines. `ff ff` terminates that stream. `00 ff` prefixes NUL-terminated literal dialogue. A resource reference is six `u8` values in the order world, conversation ID, situation, response, speaker (`0xff` for non-crew), reserved. Three fixed 14-byte recent voice names close the block. A fresh block can have zero counts and capacities, zero replays, and three empty voice names (71 bytes total). [Conversation I/O](../../trek/newobj/converse.cpp) · [Conversation resources](conversations.md)

## 5. Travel history

Start with `u8 0`. Read entries until the payload is exhausted. Each starts with `u32 length`, which counts the bytes after the length word. The entry begins with this `0x28`-byte header.

| Offset | Layout |
|---|---|
| `0x00` | `u32` saved name link, `u32` saved text link (zero means no second string) |
| `0x08` | `u16` reserved, `u16 kind` (`0x10` means a state copy follows) |
| `0x0c` | `u32` shown text link, `u32` shown name link, `u32` reserved, `u32` state link |
| `0x1c` | Six `i16` fields in the order sector, system, planet, destination flags, body/station index, reserved |

If `kind == 0x10`, read `0x30` bytes of state before the strings. Preserve the state copy verbatim unless editing that destination's engine data. A NUL-terminated name follows, then a NUL-terminated description when the saved text link is nonzero. To generate an empty history, emit just the initial zero byte. [Travel history I/O](../../trek/bridge/sensor.cpp) · [Travel entry structure](../../trek/include/astro.h)

## 7. Enterprise

Start with `u32 0x08080808, i32 ai_active, i32 viewscreen_trigger_arg`. The engine uses `-1` for an absent script argument. A normal save with a ship systems object then has this sequence.

1. `u32 0x0a0a0a0a`, 30 bytes of ship name, `u32 unit_count` (35 for the Enterprise), `i32 ship_class`.
2. `0x68` bytes of `ShipPower`. Two `0x1c`-byte reactors each have seven 32-bit words in order, reserved, delta, reserved, tick, step tick, override level, unit link. At `0x38` within `ShipPower` follow 12 words, reserve, reserved, grid tick, battery link, torpedo count, five reserved words, used, surplus. The loader keeps the new ship's reactor and battery links.
3. `0x38` bytes of `ShipReport`. Fourteen 32-bit words in order, state, reserved, reported events bitset, four unused words, total damage, damage capacity, power, maximum power, damage percent, power percent, health.
4. `unit_count` records of 18 `i32` values (72 bytes each). In order they are power, power setting, max power, nominal draw, drain rate, damage, damage shown, unused, minimum damage, damage capacity, weight, power limit, requested power, repair target, power gauge marker, power gauge value, damage gauge marker, damage gauge value. `-1` marks an absent gauge field. Use the [engine's unit order](../../trek/include/codes.h) and retain the target build's actual unit count.
5. `u32 0xa0a0a0a0` ends the systems section.

The tactical section is packed and follows immediately. Its 25 bytes are `u32 0x0b0b0b0b, u8 weapons_armed, i32 torpedo_spread, u8 shields_raised, u8 engineering_delegate, u8 space_delegate, u8 full_view, i32 alert_level, u32 0xb0b0b0b0, u32 0x80808080`. The UI displays torpedo spread divided by 46. The loader reads the two delegation bytes and derives the active settings from the current difficulty.

With 35 units the payload is 2763 bytes. The writer conditionally omits the systems section if `g_player_systems` is null. A parser can handle a tactical marker immediately after the initial 12 bytes. The current loader consumes that marker as its systems probe and then reads another marker, so a generator targeting the loader should keep the systems section from a compatible template. [Enterprise writer and loader](../../trek/space/space.cpp) · [Ship structure definitions](../../trek/include/combat.h)

## 8. Globals

Read a `u32 tag` followed by the corresponding value. There is no per-tag length. The writer emits the tags in the order below. Use the listed widths even when the value fits in one byte.

| Tag | Value |
|---|---|
| `0` | Four bytes of choice-window position (`i16 x, i16 y`) |
| `1` | Four bytes of speech-window position (`i16 x, i16 y`) |
| `2` | 32 opaque bytes |
| `3` | `i32` pending course flag |
| `4` | `u8` warp-out video state |
| `5` | `i32` away-team phaser row |
| `0xffffffff` | End, no value |

A complete block with all six values is 77 bytes. [Globals I/O](../../trek/newobj/converse.cpp) · [Window placement](../../trek/lib/newwins.cpp)
