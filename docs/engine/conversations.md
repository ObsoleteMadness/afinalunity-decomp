# Conversations and talk strings

Conversations are separate `.bst` files: `wWWcNNN.bst`, conversation NNN of world WW. World 0x5f holds the bridge crew's conversations, including the stock lines in conversation 34. A conversation is started in one of three ways:

- by a talk string `@w,c,s` on an object;
- by a COMMUNICATE hail of type 4, 5, 6 or 8;
- by the engine itself (advice, fallbacks).

Each start runs **situation** `s` with a **speaker**.

The runner is `sttng3d_09ac1c` (it sits in the `3d\sttng3d` address range, but it is the conversation runner) together with the helpers `converse_09c05f`…`converse_09e025` [dec].

## 1. File layout

A conversation file is a list of RESPONSE records (tag 0x1128). Each response is followed by its sub-blocks, up to an END block [scummvm `Response::readFrom`]:

| Field | Meaning |
|---|---|
| u16 id | **Situation** number this response belongs to |
| u16 state | Response number within the situation |
| char text[255] | The line shown in the choice list (the player's line). Empty or a single space means an *automatic* response. |
| u8 response_state | Initial state: 1 SET, 2 ENABLED, 3 DISABLED, 4 LOCKED |
| u16 next_situation | Situation to continue with afterwards (0xffff: end) |
| object id target | Who answers (see [§4](#4-the-reply)) |
| voice id / group / subgroup | Voice of the choice line |

Sub-blocks:

| Tag | Block | Contents |
|---|---|---|
| 0x1129 | WHOCANSAY | `{u16 8; object id}`. The response is offered only when the speaker matches. 0x10 means anyone. |
| 0x1134 | TEXT | `{u16 0x10d; char text[255]; 4 bytes; voice id, group, subgroup}`: one possible reply |
| 0x1130 | CHANGEACT DISABLE | `{u16 8; u16 response; u16 state; …}`: set that response's state to 3 |
| 0x1131 | CHANGEACT SET | set to 1 |
| 0x1132 | CHANGEACT ENABLE | set to 2 |
| 0x1133 | CHANGEACT (lock) | set to 4 |
| 0x1135 | RESULT | An ordinary VM entry list ([script-vm.md](script-vm.md)) |

## 2. Response states

| Value | State | Rule |
|---|---|---|
| 1 | SET | Becomes ENABLED (2) the first time the conversation is entered |
| 2 | ENABLED | Can be offered |
| 3 | DISABLED | Hidden |
| 4 | LOCKED | Hidden for good. `converse_09cd76` never overwrites a 4, so a later ENABLE does nothing [dec]. |

States persist for the whole game. They are stored in the "conversations" save block as `{world, conversation, response, state}` changes ([save-games.md](save-games.md)).

## 3. Running a situation

```
run(world, conv, situation, speaker):
    candidates = responses where id == situation
                 and state == ENABLED
                 and (no WHOCANSAY, or one matches speaker, or 0x10)
                 and the target object (if any) is active
    auto = candidates with empty text            # run without asking
    if more than one candidate with text: show the choice list (ui-windows.md §2)
    if exactly one: run it without asking
    run the chosen response (§4); then if next_situation != 0xffff: run(world, conv, next_situation, speaker)
```

Speaker ids are matched with the bit layout from the internals doc: 0x10 means "anyone". Crew members map to their own ids.

## 4. The reply

When a response runs, the steps are as follows.

1. **Choose the reply text.** The binary counts the TEXT blocks and **picks one at random**: `(rand() >> 3) % count` [dec `sttng3d_09ac1c`, vm_space.c around the `'>'` test]. The exception is a first TEXT block that is 253 characters or longer with `>` at index 0xfd. That marks a continuation: the second block is appended in place of the `>` and the two are spoken as one line. **Bug in the original:** after picking a block, the binary copies the *first* block's text into the reply buffer, not the picked one's. Only the voice (`.vac`) comes from the picked block. So a response with several TEXT blocks always shows its first text, while a random one of the voices plays [asm 0x9ac1c `converse_run_situation`, `trek/newobj/converse.cpp`, byte-identical].
2. **Find the responder** from the response's `target`:
   - 0x20–0x30: crew member `n − 0x20`, wherever they are.
   - 0x30–0x40: crew member `n − 0x30`, **only if they are on the away team**. If they are not and the speaker is a crew member, the reply is skipped.
   - Anything else: that object id. 0x10 means the current speaker. -1 prints `Responder for ACTIONID %x is EMPTY`.
3. **Turn to face each other.** If the responder's sprite is a crew sprite, both characters turn toward each other, using anims 0x29/0x2a, chosen by whether the other is to the left or right. Their idle anims (0x21, 0x1b and so on) are restored afterwards. Voice groups 0xfb and 0xfc force the turn.
4. **Speak** with the speech bubble ([ui-windows.md §1](ui-windows.md#1-the-speech-bubble)). The responder's talk animation (anim 2) plays, and the `.vac` is panned in stereo by screen position: `pan = (x − 320) × 0x4c + 0x8000`.
5. **Record** the line in the replay history (6-byte records at `0x2114e8`: conversation, response, speaker), which the bridge's "Replay Conv" menu shows.
6. **Apply change-acts.** These are the four in-memory lists at response +0x20, +0x24, +0x28 and +0x2c, run in that order. They hold record kinds 0x1130 DISABLE (state 3), 0x1131 SET (state 1), 0x1132 ENABLE (state 2) and 0x1133 LOCK (state 4) [asm 0x9c05f `converse_load_situation`, 0x9ac1c]. After each one, the conversation pointer is fetched again, because applying a change-act can grow the shared tables.
7. **Run the RESULT lists** through the normal VM entry runner, with context `{action 0, my = 0x2115c0 or the speaker object, who = speaker}`.

The `@…@` escape at the start of a choice text holds per-speaker voice codes. It is stripped before display.

**Differences.**
- ScummVM asserts that there is exactly one TEXT block.
- Ours (`script_vm.gd`, `_reply_texts`) used to play *every* TEXT block. Since 2026-12-11 it picks one at random, like the binary, and since 2026-12-14 it also keeps the binary's bug: the first block's text with the picked block's voice. Each block has its own voice id, so picking a block also picks the matching `.vac`. Only one response in the shipped data has more than one reply: `w006c035` situation 8, four Garidian battle taunts (`feff007e`–`feff0081.vac`).

## 5. Talk strings

Every object has a 100-character talk string (header +0x58). ALTER can replace it. `talk_0afd5f` interprets it when the player talks to the object, or when an ALTER sets it with the "say now" prefix [dec]:

| Form | Meaning |
|---|---|
| leading `1` | "Immediate": say it now instead of storing it. If the engine wasn't expecting that, it prints `Wasn't expecting an immediate`. The speaker passed to `talk_0afd5f` (and on to `converse_09d0fc` for `@…`) is the ALTER context's `who` when it is a crew id (< 0x10), otherwise the selected member `state+8` [asm `screen_0a28e6` 0xa3025–0xa3080]. Because triggers run with who 0 ([script-vm.md](script-vm.md)), `ALTER Picard: talk='1@95,7,11'` in `t85 Good Mertens` is spoken as Picard even though La Forge did the last action. |
| `!N` | Advice at level N (one digit). It uses the away team's advice for this screen ([world-database.md](world-database.md#advice)). With no advice it falls back to `@95,34,42`. |
| `@w,c,s` | Conversation c of world w, situation s |
| `@c,s` | Conversation c of the current world |
| `…,?N` (as s) | A random situation from 0 to N |
| `^N` | Show terminal/panel text N (`t_WWSSNN.bst`) |
| `\|text` | Speech bubble with voice |
| `~N` | Tricorder readings `world×10000 + N×10 + k`: recorded, then the tricorder screen opens until RESUME. A negative N records without the screen [asm 0xb0242 → `tricord_04158d`; [astro-and-computer.md](astro-and-computer.md#the-tricorder-screen-objectstricordcpp)] |
| anything else | A plain speech bubble at the screen centre (modal mode 1) |

After a conversation, a `!` that produced no response falls back to the object's description.

## 6. Voice files

`.vac` names are built from the voice fields of the line [scummvm `voiceFileFor`]. The speaker byte is the crew id 0–9; any speaker that is not crew (world or screen ≠ 0, or id > 9) becomes 0xff:

| Case | Name |
|---|---|
| group 0xfe | `%02x(group) %02x(speaker) %02x(subgroup) %02x(id).vac` |
| with a type letter (`l` description, `t` triggered speech) | `%02x(group) %c(type) %1x(subgroup) %02x(speaker) %02x(id).vac` |
| otherwise | `%02x(group) %02x(subgroup) %02x(speaker) %02x(id).vac` |

Conversation lines usually take the `fe` form.
