# The script VM

All adventure logic lives in `.bst` record trees. The VM has no bytecode, instruction pointer or registers. It loads each record tree into linked lists of structs once, then interprets those lists. Its parts are:

- **one condition evaluator**, which returns failure bits;
- **13 result handlers**, chosen by a slot byte stored in each result record;
- **an action queue**, so that a script can make an actor walk somewhere first and then retry the action;
- **timers and triggers**, which start actions without any player input.

The record table, the in-memory offsets and the condition evaluator are documented address by address in [`sttng_ovl_internals.md` §2](../sttng_ovl_internals.md#2-the-script-vm-newobj). This page explains how the parts fit together for someone writing a new engine.

## 1. Actions and the context

An **action** is something done *to* an object. Each object has one entry list per action:

| Action | Number | List | Started by |
|---|---|---|---|
| USE | 0 | USE (0x1102) | Player Use verb, triggers, startup records, COMMAND |
| GET | 1 | GET (0x1103) | Player Get verb |
| LOOK | 2 | LOOK (0x1104) | Player Look verb |
| TIMER | 3 | TIMER (0x1105) | The object's timer ([§5](#5-object-timers)) |
| WALK | 4 | USE list, with walk semantics [scummvm] | Walking onto the object |
| TALK | 5 | USE list; then the talk string [scummvm] | Player Talk verb |
| combat | 6 | PhaserData STUN / KILL lists | Space combat ([space-combat.md](space-combat.md#combat-events-feed-back-into-the-vm)) |

Each list runs with a **context**: `{u8 action; obj* my; id other; id who; s16 x, y}` [dec, the context dump string `action %d / CTX: my %lx / other %x / who %x / x,y %hd,%hd`].

- `my` is the object that owns the list.
- `other` is the second object in "use X on Y". For example, it is the inventory item the player is holding.
- `who` is the crew member doing it.

The engine queues actions with `object_0a92ee(obj, action, who, other, x, y)` [dec]. Triggers queue `(target, 0 /*USE*/)`, and timers queue `(obj, 3 /*TIMER*/, state+8)`. The save game stores two such queues ("walk queue 1" and "walk queue 2", entries `{object, event, ptr, other, who, x, y}`) [discully `SaveGame.py`]. A pending walk-then-act therefore survives a save.

### What a click does when nothing matches

If an action produced no `DIDSOMETHING` bit (0x8000), the engine falls back to a default [scummvm `handleLook/Use/Talk`]:

- **LOOK:** the acting crew member reads the object's description, if they have one. Otherwise they say a stock line from bridge conversation `@95,34,…`.
- **TALK:** the object's talk string is run ([conversations.md](conversations.md#5-talk-strings)).
- **USE / GET:** a stock "can't do that" line from `@95,34,…`.

## 2. Entries

A list is a sequence of **entries**. Each entry has at most one CONDITION and any number of results. `screen_0a26ec` runs an entry list as follows [dec + asm]:

```
carry = 0
for entry in list:
    if entry.condition:
        r = evaluate(ctx, entry.condition) | carry
    else:
        r = carry                          # no condition: always fires
    if (r & ~0xA000) == 0:                 # only MATCHOTHER / DIDSOMETHING may be set
        r |= run_results(ctx, entry.results)
    if r & 0x800: break                    # a result with "stop here"
    carry = r & 0xA004                     # WALKING, MATCHOTHER, DIDSOMETHING
return r
```

Every entry that passes runs. The list does not stop at the first match; only a result flagged **stop here** (byte +0xc) ends it, with 0x800.

Result bits: 0x2 FAILOTHER, 0x4 WALKING, 0x8 FAILSKILL, 0x10 NOTARGET, 0x40 FAILPOS, 0x80 AWAYTEAM, 0x100 INVENTORY, 0x200 INACTIVE, 0x400 FAILSCREEN, 0x800 STOPPED, 0x1000 FAILSTATE, 0x2000 MATCHOTHER, 0x4000 EMPTYTALK, 0x8000 DIDSOMETHING, 0x10000 DO WHEN not yet, 0x20000 DO UNTIL done, 0x40000 STUNNED, 0x80000 FAILPHASER.

## 3. Conditions

The evaluator is `result_0a5939`. It applies these tests in order, and every failing test ORs in its bit. Full detail, with asm addresses, is in [internals §2.3](../sttng_ovl_internals.md#23-the-condition-evaluator-result_0a5939-dec-key-branches-asm).

1. **Target:** `other` must match. The value -1 means "don't care", and -2 means "no other object allowed". A match sets MATCHOTHER.
2. **How close:** `who` must be within `dist` of a point or of the object. If it is not, the engine **queues a walk there and retries the action** (it returns WALKING | DIDSOMETHING). This is how "Use door" makes the crew member walk over first.
3. **Who can:** the actor must be a given crew member, or 0x10 (any away-team member).
4. **Skill:** each of 4 hex digits of the requirement is compared with the actor's skills. For each digit where the actor falls short, the engine rolls `(rand8 × gap + 0x80) >> 8`, and a roll of exactly 1 fails. Being short of the skill therefore fails only sometimes.
5. **Counter:** DO WHEN (fail N times, then pass once) or DO UNTIL (pass while the counter is above 0, decrementing it each time).
6. **Four object checks:**
   - state;
   - active / inactive (screen byte 0xFE: "pass if inactive");
   - in the away team or in inventory;
   - screen position, universe position, current screen;
   - stunned;
   - "nobody stands at x,y" (object = -1).
7. If `other` is the tricorder (0x7001), play `tricordr.rac`.

## 4. Results

Each result record has a slot byte at +0xb, which indexes the handler table at `0x1683ec` [dec]. The binary's handlers are listed in [internals §2.2](../sttng_ovl_internals.md#22-execution-model). What each one does, as implemented in ScummVM and in our engine (`game/core/script_vm.gd`):

| Slot | Record | Effect |
|---|---|---|
| 0 | **ALTER** | Changes an object. Flags: 0x100 activate, 0x80 deactivate (also removes it from inventory), 0x08 get into inventory, 0x04 drop, 0x10 unstun, 0x20 stun. Also: set position, name, talk string (a leading `1` means "say it now"), state, **timer** (re-arms the object's timer; 0 removes it, see [§5](#5-object-timers)), animation, play description, universe position. ALTER on the Enterprise (`0x5f0100`) with a universe position lays in a course. |
| 1 | **REACTION** | Acts on a target: `who`, the whole away team, a given object, or a random member. It can stun, kill, injure or heal, or beam the target to x,y or to another screen; a destination world of 0 means beam back to the ship. |
| 2 | **COMMAND** | Makes an object perform an action: walk (4), look (2), get (3), talk (5) or use (6), with its own who/other. |
| 3 | **SCREEN** | Changes the screen and entrance (entrance bits 0xC0 are flags), sets advice ids for one screen or for all, or returns to a world (back to the ship). The binary waits 0x61 clock units (⅓ s) around the change [dec `result_0a40ec`]. **Screen 254 ends the game**, and the entrance is the ending code; entrance 0xFF is not an ending ([story-flow.md § 2.5](story-flow.md#25-how-the-game-ends-screen-254)). Our VM emits `game_over(code)`. |
| 4 | **PATH** | Walk path data (0x11c bytes). Not implemented in ScummVM. |
| 5 | **GENERAL** | Plays a movie (`movie.map`) and a sound, then runs action `field / 1000` with argument `field % 1000` [dec `result_0a471b`]: 1 the next warp plays the next `warpoutN.fvf`; 2 mark a starmap entry as known (bit 0x10, via table `0x15a178`); 3 wait N seconds (`bridge_0628e0`, N × 0x123 clock units); 4 ZEROTIMERS (stop every timer on the screen); 7 repair the Enterprise (`damage_070173`); 8/9/10 computer-library changes. Any other value raises "Internal Error". |
| 6 | **CONVERSATION** | Changes response states in a conversation (enable, disable and so on) [scummvm]. |
| 7 | **BEAMDOWN** | Records the destination world and screen for the transporter. It does not beam anyone itself [dec]. |
| 8 | **TRIGGER** | Enables or disables a trigger by id. An unknown id prints `*****Invalid trigger id in object*****` [strings]. |
| 9 | **COMMUNICATE** | Posts a pending hail: type, conversation, situation, target. The bridge loop acts on it later ([space-combat.md](space-combat.md#how-the-story-starts-a-battle), [conversations.md](conversations.md)). Types 4/5/6/8 play a conversation, 7 puts the caller on the viewscreen, and 0xa/0x10/0x11 select a battle. |
| 10 | PLANET | Debug print only. |
| 11 | **CHOICE** | A yes/no question with two result branches (0x1126 / 0x1127). It uses the choice window ([ui-windows.md](ui-windows.md#2-the-choice-list)). |
| 12 | ENCOUNTER | Not implemented in the shipped game: it prints `Oh fuck! Encounter react type not implemented`. |

Every handler finishes the same way: if the result's "stop here" byte is set, it returns 0x800.

### Phaser lists

`p_WWSSNN.bst` gives an object three extra lists: **STUN** (0x1136), **GTP** (0x1137) and **KILL** (0x1138). They run when the away team fires a phaser at the object at that setting, or when the object's ship is disabled or destroyed in combat. The PhaserData header (0x7e bytes) also holds the object's hit strength for battles ([space-combat.md](space-combat.md)).

## 5. Object timers

An object with a non-zero timer (header +0x56, or set by ALTER) runs its **TIMER list every `timer` seconds, for as long as it is active and on the current screen.**

The binary keeps a list of timed objects at `state+0xa8`. An object is on that list only while it is active (flag 0x20), its current screen equals the screen being shown (`state+0x20`), and its timer is not 0 [dec `object_0a7eac`, `screen_0a28e6`]. Its deadline is stored at object +0x100.

```
object_0a7be9 (every frame):
  for obj in timed_objects:
      if obj.deadline <= now:
          obj.deadline = now + obj.timer * 0x123        # 0x123 = 1 second
          queue(obj, TIMER, who = state+8)
```

The deadline is set to `now + timer × 0x123` when the object joins the list, so the first firing comes one full period after the object appears. An ALTER with timer 0 sets the field to 0xffff and removes the object from the list. GENERAL action 4 (ZEROTIMERS) stops every timer on the screen.

**Differences:**
- **ScummVM** (`processTimers`) decrements each timer by one every 0x123 *milliseconds* and fires once when it reaches 0. This is wrong in two ways: it runs at about 3.4× speed, and the timer never fires again.
- **Ours** (`script_vm.gd`, `_tick_timers`) used to copy ScummVM. Since 2026-12-11 it keeps a per-object deadline of `timer` seconds that re-arms after each firing, matching the binary.
  - ALTER re-arms the deadline, and ALTER with timer 0 stops the timer.
  - Leaving the screen or deactivating the object drops the deadline.
  - The remaining time is kept in `VM.save_state()`.

## 6. Triggers

`trigger.dat` ([world-database.md](world-database.md#triggers)) gives global watchers that fire an object's USE list. The binary ticks them with `result_0a64e4(on_mission)`:

- The bridge and ship loops call it with 0.
- The away-team loop calls it with 1.
- Only **enabled** triggers whose `on_mission` byte matches are tested [dec].

The test function comes from table `0x168420`, indexed by trigger type [data]:

| Type | Function | Fires when |
|---|---|---|
| 0 NORMAL | `result_0a68d7` | Always. An enabled NORMAL trigger fires on the next tick, which makes it a "run this once enabled" switch; scripts disable it again in the USE list. |
| 1 TIMER | `result_0a68f1` | The first call arms it: `next = now + period × 0x123`. It fires when `now >= next`, then re-arms itself. The period is in **seconds**. |
| 2 PROXIMITY | `result_0a663c` | The galaxy distance between `from` and `to` (or a fixed point, when `to` = -1) compared with `radius`. If the "inside" flag (+0x24) is set, it fires when inside the radius. If it is clear, it fires when outside. With radius 0 and a `to` object, the result depends on `astro_05060d`, which checks whether `to` is at the ship's location; a global flag at `0x210764+0xc` suppresses radius-0 "inside" firing. |
| 3 | `result_0a6803` | **Never fires**: the function always returns 0. It only stamps a time 15 s ahead. |

When a trigger fires:
- A **static trigger** (payload size 0) queues **USE on its target** (`object_0a92ee(target, 0, 0, -1, -1, -1)`). **Only one trigger fires per tick**: the function returns straight after it.
- A **dynamic trigger** (one created at run time by the starmap code, with a payload) calls the callback pointer stored at payload +0x2c (`univrtns_05f2c1`), then frees itself.

**Pausing.** `trigger_0a7611(paused)` remembers when the game was paused. On resume it adds the paused time to the deadline of every enabled TIMER trigger whose on_mission byte is 0. Ship timers therefore do not expire while you are in a menu [dec].

**Saving.** Static triggers are saved as `(id, enabled)` pairs, and only for those whose dirty byte (+5) is set. Dynamic triggers are saved whole. Both go in the "objects" save block between the `0x30303030` and `0x06060606` markers ([save-games.md](save-games.md)) [dec `result_0a6a29`, `trigger_0a6acf`].

**Differences.**
- ScummVM's TIMER uses `timer_start × 1000` ms. That is the right period, but from the wrong field.
- Ours uses `duration × 1000` ms, which matches.
- Ours requires both `from` and `to` for PROXIMITY. The binary falls back to the fixed point at +0x12 when `to` is -1.

## 7. Screen startup

When the away team enters a screen, the engine runs that screen's `w_WWstrt.bst` record. The record performs one action on a target ([world-database.md](world-database.md#screen-startup-records)) and sets the advice id and its timer.

## 8. Implementing it

A faithful VM needs:

1. Object state that can change at run time: flags, state, position, screen, timer, talk string, name, animation. Keep it separately from the static definitions, as the save game's "diffs" do.
2. The entry-list loop above, with **all** passing entries running and the 0xa004 carry mask.
3. The condition evaluator, including how-close walk-and-retry and the probabilistic skill check.
4. An asynchronous result runner. Speech, choices, walking, movies and screen changes block the script until the presenter finishes.
5. A clock with 0x123 units per second, and timers and triggers driven from it, paused by modal menus.
