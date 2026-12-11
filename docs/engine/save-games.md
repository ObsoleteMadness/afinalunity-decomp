# Save games

`SAVEGAME.0`–`SAVEGAME.9` are written next to the game. Each file is exactly **9 blocks**, and each block starts with `char type[4]` ("GNT" or "ONT", NUL-terminated) and `u32 size`, which counts the size field itself. Inside the blocks, sections are marked with repeated-byte chunk ids such as `0x01010101`. The engine checks those ids when it loads and prints errors such as `Expected trigger chunk id` [dec `trigger_0a6acf`].

The full reader is discully's `AFU/SaveGame.py`. The block order:

| # | Block | Contents |
|---|---|---|
| 0 | compstat | Computer library visibility and tricorder readings ([astro-and-computer.md](astro-and-computer.md#compstat-and-the-save-games-compstat-block)) |
| 1 | aststat | Astrogation state: journey, current / origin / destination location |
| 2 | videos | One visibility byte per movie (which movies have been seen) |
| 3 | screen regions | Per world and screen: region types (tile / inactive / scene) as changed during play |
| 4 | conversations | Response-state change buffers, conversation history (the replay transcript), the last 3 voice files |
| 5 | travel history | Visited destinations with names and descriptions |
| 6 | objects | The VM state; see below |
| 7 | enterprise | Combat screen, ship systems and tactical state ([engineering.md](engineering.md)) |
| 8 | globals | Tagged values: 0 choice-list position, 1 speech-bubble position, 2 (0x20 bytes, unknown), 3 astrogation updated, 4 warp-out video state, 5 phaser setting. -1 ends the list. |

## The objects block

The game does not save whole objects. It saves **diffs** against the static `.bst` data, in sections:

| Chunk id | Contents |
|---|---|
| `0x01010101` | `u32 current time` (the game clock), then diffs: `{u32 type; target; type; u32; next}` + data. Types: 1 CORE (0x24 bytes), 2 OBJ (0xd4), 4 PHASER (0x14), 8 SCREEN (0x0c), 0x10 START (0x28), 0x20 result counter. -1 ends the list. |
| `0x10101010` | World: phaser level, team leader, exit, screen, world, entrance, mission screen / world / entrance |
| `0x40404040` | Walk / action queue 1: `{object, event, ptr, other, who, x, y}` |
| `0x04040404` | Walk / action queue 2 |
| `0x02020202` | Object diffs for the away crew, stunned crew and one other list. Each holds flags, state, anim, sprite, coordinates, screen, cursor, voice, size, name, talk string, region, walk type, transition, skills, timer, and the time of the next timer firing. |
| `0x20202020` | Object lists as `(list, id)` pairs up to list 0x11: crew aboard, away team, stunned, away inventory, ship inventory, …, the original away team. Then world2 (including **difficulty**), triggers (`0x30303030` … `0x06060606` static, `0x03030303` … `0x06060606` dynamic, see [script-vm.md](script-vm.md#6-triggers)) and queued developer commands. |

The clock is saved and restored, so timers and trigger deadlines stay valid. An object's timer deadline is saved relative to the clock: when loading, `diff_0acb8c` restores `deadline = saved(+0xe0) + now` [dec]. The matching write in `diff_0ac8ab` did not decompile cleanly.

## The enterprise block

`0x08080808`: an unknown u32 and the **combat screen** (-1 when none). `0x0a0a0a0a`: the ship's name[30], the number of systems (35) and the type, then:

- 2 power generators `{?, free power, ?, last power update, normal-operation update, ?, system ptr}`;
- the pool totals (free, requested, applied), the repair timer and the battery pointer;
- 14 unknown words;
- one record per system: charge current and target, usage, damage, requested power, readouts for power and repair.

`0x0b0b0b0b` holds the tactical state: weapons lock, torpedo spread (stored ×46), shields raised, delegate on, **alert level**. It ends with `0xb0b0b0b0 0x80808080`.

See [engineering.md](engineering.md) for what those system fields mean at run time.

A new engine does not need to read or write this format unless it wants to import original saves. It must persist the same *set* of state, though: object diffs, lists, response states, trigger states, timers relative to the clock, queues, astro and computer state, ship systems, and window positions.
