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
| WALK | 4 | No list. Plans a path to the object (or its transition object) and walks there; on arrival `FUN_000a9237` fires action squares and transitions ([away-mission.md](away-mission.md#2-pathfinding)) [dec `object_0a92ee` case 4] | Player Walk verb, COMMAND |
| TALK | 5 | No list. If the actor is farther than 180 px it first walks beside the target; then it runs the object's talk string ([conversations.md](conversations.md#5-talk-strings)). An empty talk string returns EMPTYTALK (0x4000) [dec case 5] | Player Talk verb |
| TALK, no approach | 6 | Same as 5 but never walks first [dec case 6] | COMMAND |

`object_0a92ee` accepts event numbers 0–6 and prints "Unknown event type %d" for anything larger [dec]. Space combat has its own entry points (`combat_event`, [space-combat.md](space-combat.md#combat-events-feed-back-into-the-vm)) and runs the PhaserData STUN / KILL lists directly. In the away mission, **phaser fire is a USE of the target with `other` = the phaser (0x7003)** ([away-mission.md §3](away-mission.md#3-phaser-fire-in-an-away-mission)).

Each list runs with a **context**: `{u8 action; obj* my; id other; id who; s16 x, y}` [dec, the context dump string `action %d / CTX: my %lx / other %x / who %x / x,y %hd,%hd`].

- `my` is the object that owns the list.
- `other` is the second object in "use X on Y". For example, it is the inventory item the player is holding.
- `who` is the crew member doing it.

The engine queues actions with `object_0a92ee(obj, action, who, other, x, y)` [dec]. Triggers queue `(target, 0 /*USE*/, who 0, other −1, −1, −1)` [asm 0xa6587–0xa6596], so **a trigger's lists run with Picard (0) as the acting member**: `<acting member>` and `who ==` tests in trigger targets mean Picard, even during an away mission. Timers queue `(obj, 3 /*TIMER*/, state+8)`. The save game stores two such queues ("walk queue 1" and "walk queue 2", entries `{object, event, ptr, other, who, x, y}`) [discully `SaveGame.py`]. A pending walk-then-act therefore survives a save.

### What a click does when nothing matches

If an action produced no `DIDSOMETHING` bit (0x8000), the engine falls back to a default [scummvm `handleLook/Use/Talk`]:

- **LOOK:** the acting crew member reads the object's description, if they have one. Otherwise they say a stock line from bridge conversation `@95,34,…`.
- **TALK:** the object's talk string is run ([conversations.md](conversations.md#5-talk-strings)).
- **USE / GET:** a stock "can't do that" line from `@95,34,…`.

### Special object ids

Ids below 0x10 are crew; the 0x7000 range are items the engine knows by number [dec `object_0a92ee` case 0, `awayteam_*`]:

| Id | Item | Special handling |
|---|---|---|
| 0x0–0x8 | Crew: Picard, Riker, Data, Troi, Worf, Crusher, La Forge, Carlstrom, Butler (ids as in `icon.map`; `0x168448` is only the order in which the first member of a team is picked) | |
| 0x10 | "Selected away-team member" | In a COMMAND `who` and in a condition: the member the player has chosen (`state+0x8`), not `ctx.who` |
| 0x20 | `ctx.who` | In a COMMAND `who` only: the acting member of this context |
| 0x7000 | Medical tricorder | Used on a crew member: health reply from `@95,34,N`; used on yourself: `@95,34,4` |
| 0x7001 | Tricorder | LOOK on it returns 1; USE plays `tricordr.rac`; clicking it in Look mode opens the scanner ([ui.md §8](ui.md#8-item-and-tricorder-use)) |
| 0x7002 | Combadge | Its USE list is the "contact the ship" path ([ui.md §6](ui.md#6-the-combadge)) |
| 0x7003 | Phaser | USE with it on a target fires ([away-mission.md](away-mission.md#3-phaser-fire-in-an-away-mission)); the transporter always gives it with the tricorder |
| 0x7004 | Medical kit | Revives: sets health to the stun level plus 2 or 4 |
| 0x5f0100 | The Enterprise | ALTER with a universe position lays in a course |

World 0x5f is the bridge crew's conversation world (`@5f,…` talk strings). World 0x10 is the combat world. World 0 holds the crew. In USE and LOOK, `object_0a92ee` lets a script act on an object when the object's world is the current world, or the current world is 0 or above 9 (the ship, the bridge, combat), or the object's world is 0 or 0x5f; on a planet (worlds 1–9) objects of other worlds are skipped [dec].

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

**Result order.** An entry's results do not run in file order. When `loader_09e2d1` loads an entry, it sorts the results with `lists_02b8eb` [asm 0x9e956], an exchange sort: each position swaps with any later node whose key is smaller. The comparator at 0x9e294 compares the header's `counter4` byte (record +0xa, signed) [asm]. CHOICE branches are separate lists, loaded and sorted the same way (`0x1126` / `0x1127`). Conversation results go through the same loader (`converse_09c05f` → `loader_09e983`).
- `run_results` (`screen_0a27a7`) then runs the sorted list until a handler returns non-zero, which is 0x800 for "stop here" [dec].
- 829 of 5421 entries are stored out of `counter4` order, 189 of them with a stop flag. Two examples:
  - `t13-do nothing timr` stores ALTER (counter4 3, stop), TRIGGER (2), COMMUNICATE (1). It runs the conversation, re-arms the trigger and only then stops.
  - `t5a 5S success set` USEs the reviewer (10) before setting its state to 2 (11), so Starfleet's line still follows the old state.
- discully's CONVERSATION reader drops that result's header. `tools/logic_export.py` keeps it.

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

Each result record has a slot byte at +0xb, which indexes the handler table at `0x1683ec` [dec]. The binary's handlers are listed in [internals §2.2](../sttng_ovl_internals.md#22-execution-model). The table describes the original handler behavior and calls out Godot implementation gaps.

| Slot | Record | Effect |
|---|---|---|
| 0 | **ALTER** | Changes an object. Flags: 0x100 activate, 0x80 deactivate (also removes it from inventory), 0x08 get into inventory, 0x04 drop, 0x10 unstun, 0x20 stun. Also: set position, name, talk string (a leading `1` means "say it now"), state, **timer** (re-arms the object's timer; 0 removes it, see [§5](#5-object-timers)), animation, play description, universe position. ALTER on the Enterprise (`0x5f0100`) with a universe position lays in a course. |
| 1 | **REACTION** | Acts on the acting officer, the away team, a given object, or a random awake member. It can stun, kill, injure or heal with PhaserData, or beam a target to x,y or to another screen. A destination world of 0 means beam back to the ship. Godot updates health and dispatches injury lists. The original casualty animation and roster behavior still need verification. |
| 2 | **COMMAND** | Queues an action on another object: target object (+0x14, −1 for none), action number (+0x24: 0 USE, 1 GET, 2 LOOK, 3 TIMER, 4 WALK, 5/6 TALK), `who` (+0x18: 0x10 = the selected away-team member, 0x20 = the acting member of this context, otherwise an object id), `other` (+0x1c) and a point (+0x20, +0x22). It calls `object_0a92ee` at once [dec `result_0a3ff5`]. |
| 3 | **SCREEN** | Changes the screen and entrance (entrance bits 0xC0 are flags), sets advice ids for one screen or for all, or returns to a world (back to the ship). With a world id (+0x14 ≠ 0xffff) the screen field names a screen of the world being returned to (`go to screen 0, END AWAY MISSION -> world 0`, usually right after REACTION BEAM TO SHIP): ours ends the away mission and does not change the away screen. The binary waits 0x61 clock units (⅓ s) around the change [dec `result_0a40ec`]. **Screen 254 ends the game**, and the entrance is the ending code; entrance 0xFF is not an ending ([story-flow.md § 2.5](story-flow.md#25-how-the-game-ends-screen-254)). Godot emits `game_over(code)` when a presenter is connected and reports an unimplemented ending otherwise. |
| 4 | **PATH** | Changes walk-region types by their screen IDs and can give the current object a sprite path [dec `result_0a45f0`]. Both Godot views update their walkable floor and saves preserve the overrides. The exported game records use region toggles. The fallback movement for paths with waypoints still uses approximate timing. |
| 5 | **GENERAL** | Plays a movie (`movie.map` id at +0x14), a sound (id at +0x16), then runs action `field / 1000` with argument `field % 1000` (field at +0x1a) [dec `result_0a471b`]. See [§4.1](#41-general-actions). The sound IDs come from the table at `0x102f88` ([sound.md §2](sound.md#2-the-vm-sound-id-table)). |
| 6 | **CONVERSATION** | Changes response states in a conversation (enable, disable and so on) [scummvm]. |
| 7 | **BEAMDOWN** | Records the destination for the transporter: world (word at +0x14) into `state+0x34`, screen (word at +0x26) into `state+0x30`, entrance 0 into `state+0x38`. **World 0 cancels it**: all three become −1, and the transporter room then shows `TMAPS` anim 0 ("NO BEAMDOWN LOCATIONS") and speaks `fe0900b0` ([transporter.md](transporter.md#scan-view-dec)). It does not beam anyone itself [dec `result_0a49bb`]. |
| 8 | **TRIGGER** | Trigger id (+0x14) and a mode byte (+0x18): 0 disables, 0xff leaves the trigger as it is, anything else enables it (and a TIMER trigger is re-armed from now). It marks the trigger dirty so the save game keeps it. An unknown id prints `*****Invalid trigger id in object*****` [strings, dec `result_0a4a86`]. |
| 9 | **COMMUNICATE** | Posts a pending hail: type (+0x1c), conversation and situation (+0x18, +0x1a), target (+0x14). For types −1, 7 and 8 these are stored as given. For the rest, the target object's own talk string `@conv,sit` (it must start with `@`, otherwise "Invalid talk string for a hail (ie; no '@')") supplies the conversation and situation. Then `sensor_0659b0` is called to refresh the bridge [dec `result_0a4b4f`]. There is one pending slot, and no shipped list holds two COMMUNICATE results [data]. Ours queues the hail and plays it when the outermost script returns (`_leave`), so the rest of the list and the conversation that posted it finish first: in `t85 Good Mertens`, Worf announces Daenub, Picard answers "On screen." (next situation), and only then does Daenub speak. The bridge loop acts on it later ([space-combat.md](space-combat.md#how-the-story-starts-a-battle), [conversations.md](conversations.md)). Types 4/5/6/8 play a conversation, 7 puts the caller on the viewscreen, and 0xa/0x10/0x11 select a battle. |
| 10 | PLANET | Debug print only. |
| 11 | **CHOICE** | A yes/no question with two result branches (0x1126 / 0x1127). It uses the choice window ([ui-windows.md](ui-windows.md#2-the-choice-list)). |
| 12 | ENCOUNTER | Not implemented in the shipped game: it prints `Oh fuck! Encounter react type not implemented`. |

In the original engine, a handler returns 0x800 if the result's "stop here" byte is set.

Godot implements GENERAL 1 as a flag consumed on the next warp departure. The first departure plays `warpout1.fvf`. Subsequent departures repeat the selected movie unless the flag is set, which advances the selection up to `warpout5.fvf` [dec `result_0a471b`, `astro_046566`]. The movie plays before navigation progresses. Saves preserve both the selection and the pending flag.

When the Godot VM encounters an unimplemented operation or screen, it stops running the script and returns `R_UNIMPLEMENTED` (0x100000) as the entire result. A GENERAL record with a field of 0xFFFF can still play its movie and skips the action. The VM logs errors with the world and screen, shows a dialog during graphical play, and exits with process code 2 after dismissal. Headless runs log the same error and exit without a dialog. Headless VM logic tests can simulate ordinary screen changes without a presenter.

### 4.1 GENERAL actions

`field = value / 1000` is the action, `value % 1000` the argument (`result_0a471b`). Any action number not listed prints "Unknown Misc result" and "Show KyleG or SteveT NOW", then aborts with an internal error [dec].

| Action | Does | Handler |
|---|---|---|
| 1 | Sets the "advance the warp-out movie" flag (`0x21066c`); consumed at the next warp departure ([above](#4-results)) | |
| 2 | **Reveal** a starmap entry: sets bit 0x10 in the star table entry `table[0x15a178 + arg×4]` | `astro_0505e4` |
| 3 | **Wait** `arg` seconds (`arg × 0x123` clock units) while pumping events | `bridge_0628e0` |
| 4 | Zero the start time of all enabled TIMER triggers (ZEROTIMERS, [§5](#5-object-timers)) | `object_0a76c9` |
| 7 | Repair the Enterprise: `mech_06ed42(0, 0x100e, 1)` then `damage_070173` | |
| 8 | **Show** computer-library entry `table[0x15a1f6 + arg×2]` (opens the page) | `computer_05732a` |
| 9 | Make that library entry visible (unlock) | `computer_0572f8` |
| 10 | Hide that library entry | `computer_0572c9` |

Before the action, a GENERAL result plays its **movie** (id at +0x14, from `movie.map`) if the ini switch `Movies` is on. The screen is repainted afterwards: fully in the bridge, the ship and the "world 0 / 0x5f" screens, otherwise with a partial repaint at a fade level of 0x80 (`sttng_014964`). It then plays the **sound** (id at +0x16; [sound.md §2](sound.md#2-the-vm-sound-id-table)), then runs the action. A byte at +0x18 is tested and then written back to itself, which does nothing.

### 4.2 Result-record fields

In-memory offsets of the fields I verified in the handlers [dec]. Every record has two "order" bytes (+8 and +0xa, printed in the trace; +0xa is `counter4`, [§2](#2-entries)) and the stop byte at +0xc.

| Result | Fields |
|---|---|
| COMMAND | +0x14 target object, +0x18 who, +0x1c other, +0x20 x, +0x22 y, +0x24 action |
| GENERAL | +0x14 movie, +0x16 sound, +0x1a action×1000 + argument |
| BEAMDOWN | +0x14 world, +0x26 screen |
| TRIGGER | +0x14 trigger id, +0x18 mode (0 off, 0xff keep, else on) |
| COMMUNICATE | +0x14 target object, +0x18 conversation, +0x1a situation, +0x1c hail type |
| CONVERSATION | +0x14 world (−1 = the state's current conversation world, `state+0x22`), +0x16 conversation, +0x18 situation, +0x1a response, +0x1c change-act kind; calls `converse_09cd76` |
| CHOICE | +0x14 x, +0x16 y, text at +0x18, two options at +0x7c and +0x8c, the answer-0 branch list at +0xa0 and the answer-1 branch at +0xa4. A cancelled choice runs no branch |

The remaining fields (ALTER, REACTION, SCREEN, PATH) are described in [sttng_ovl_internals.md §2](../sttng_ovl_internals.md#22-execution-model) and the loaders in [vm-functions.md](vm-functions.md).

### 4.3 Tracing a script in the original

Every handler prints a line to the "MonoPrint" channel, for example `> General result: order 1 2`, `> Misc result: type is 3, index 5`, `> Beam down result`, and `Stop Here`. The channel is compiled out in the shipped game; [debug-and-launch.md §5](debug-and-launch.md#5-the-debug-code) says how to switch it on and lists every trace string.

### Phaser lists

`p_WWSSNN.bst` gives an object three extra lists. They are **STUN** (0x1136), **GTP** (0x1137) and **KILL** (0x1138). The away-team phaser runs the target's USE list first, then tests PhaserData's signed power thresholds and remaining health [dec `object_0a92c3`, `loader_0a06b9`]. Ship combat calls the same lists when a ship is disabled or destroyed ([space-combat.md](space-combat.md)). Godot saves the selected power and accumulated damage.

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

The deadline is set to `now + timer × 0x123` when the object joins the list, so the first firing comes one full period after the object appears. An ALTER with timer 0 sets the field to 0xffff and removes the object from the list. GENERAL action 4 (ZEROTIMERS) resets the start time of enabled TIMER triggers [dec `object_0a76c9`]. Object timers continue independently. Bridge trigger deadlines pause while the away team is deployed [dec `trigger_0a7611`].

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
- TrekSDL's PROXIMITY (`newobj/trigger.c`, from `result_0a663c`): `from` at record +0x1c, `to` at +0x20 (-1 = fixed point u16 x,y,z at +0x12/+0x14/+0x16), radius u16 at +0x18, inside flag at +0x24, compared on squared universe distance. `astro_05060d` is `astro_at_location()` in `src/astro/astro.c`: the state block at 0x210764 is the raw `ast_stat.dat` (loaded by `phasanim_042f76`); the table at 0x159f38 is keyed `x*1e6+y*1e3+z` and its u16 at +8 is compared with the u16 at state+0x60; state+0xc (journey_is_moving) suppresses radius-0 inside firing [dec][data].

## 7. Screen startup

When the away team enters a screen, the engine runs that screen's `w_WWstrt.bst` record. The record performs one action on a target ([world-database.md](world-database.md#screen-startup-records)) and sets the advice id and its timer.

## 8. Implementing it

A faithful VM needs:

1. Object state that can change at run time: flags, state, position, screen, timer, talk string, name, animation. Keep it separately from the static definitions, as the save game's "diffs" do.
2. The entry-list loop above, with **all** passing entries running and the 0xa004 carry mask.
3. The condition evaluator, including how-close walk-and-retry and the probabilistic skill check.
4. An asynchronous result runner. Speech, choices, walking, movies and screen changes block the script until the presenter finishes.
5. A clock with 0x123 units per second, and timers and triggers driven from it, paused by modal menus.


## Verified details (TrekSDL port work)
- **Sprite TIME** is in 1/16 game-clock units: handler 0x2511a computes `deadline = (TIME >> 4) + clock` (clock 0x123 per second) [asm].
- **COMMAND record ids**: `loader_09f6da` @0x9f6da maps the file's command id at offset 31 to the in-memory action byte: 2 -> 2 (LOOK), 3 -> 1 (GET), 4 -> 4 (WALK), 5 -> 5 (TALK), 6 -> 0 (USE); any other value is a fatal "Unsupported command type". Action numbers per `object_0a92ee` cases: 0 USE, 1 GET, 2 LOOK, 3 TIMER, 4 WALK, 5/6 TALK [dec].
- **Object anim field** (u16 at object +0xc): 0xFFFF starts sprite anim 0, other negative values hide the sprite (`sprite_024090`), otherwise that anim runs (`vm_space.c` ~23945). 0x4e is the anim used while the object has no valid position or is blocked [dec].
- **Stock failure lines**: the click handler `awayteam_037263` calls `awayteam_0371f5(flags, action)`, which looks up table 0x168484 with `lib3d_0b0874` (16-byte entries {action, who, flags, string}; score action +0x200, flags exact +0x20, flags -1 +0x10, who +2, who -1 +1; identical for crew 0..8). LOOK -> `@95,34,1`, TALK -> `@95,34,2`, USE -> `@95,34,3`, flags == 2 -> `@95,34,4`, FAILPHASER (0x80000) -> `@95,34,5`, flags == 0x100000 -> `@5,15,23`. GET and WALK have no entry and say nothing. A result with DIDSOMETHING (0x8000), or no bits set, says nothing. In USE mode the handler clears bit 2 with no item selected and sets it with one (and 0x100000 for the tricorder 0x7001) [asm][data].
- **Sprite POSN** (handler 0x25d9c): stores the block's x,y into the sprite's own position words (+0x50/+0x52, or +0x68/+0x6a when sprite flag 0x10 is set) and marks the sprite dirty (`|= 0x1c`) if they changed, so it *replaces* the position that `sprite_02421e` set from the object's x,y; it is not an offset [asm]. TrekSDL now treats it as absolute (object x,y until a POSN, then the POSN point; RPOS adds to it). Of the 226 POSN blocks met in the smoke test all are nonzero and most equal or sit near the object's own x,y, which fits absolute screen coordinates [asm][obs].


### SCOM sprite handler (`0x253ac`) — partial read [asm]
Acts only when the sprite's field `+0x84` is non-zero. It copies the current image's `+8`/`+0xc` words into `+0x6c`/`+0x6e`, saves the current position block (`+0x50`, 8 bytes) from the block at `+0x74`, then adds the offsets held in `+0x7e` and `+0x80` (high words, i.e. `>> 16`) to the x and y of that block. When the sprite's flag `+0x38 & 2` is set (scaled) each offset is first multiplied by the scale at `+0x98` with rounding (`(v * scale + 0x80) >> 8`). The result is a second image (the mouth) drawn at an offset from the base sprite. The remainder of the handler (`0x254a9`...) copies the `+0x4a` word into `+0x54` and further fields; not yet read, so TrekSDL still draws no mouth overlays.

#### SCOM handler, continued (0x254a9-0x25656) [asm]
After the position block: the sprite's draw position `+0x54/+0x56` (x/y, 16-bit) is `(+0x4a>>16)` / `(+0x4c>>16)` scaled by `+0x98` as `(v*scale + 0x80) >> 8` when flag `+0x38 & 2` (scaling on), otherwise the same values unscaled (no flag: `+0x4c/+0x4e` copied as is). The block's x is also stored into the list node at `[ebp-0x10]+4`. Flag `+0x38 |= 0x10` (positioned) and `+0x14 |= 4` (redraw) are set and `0x1b2e2(sprite, 4, sprite+0x20, 0)` is called (an event/redraw hook). If the sprite has a linked parent (`+0x34`) and the parent's rect `+4/+6/+8/+0xa` equals the sprite's last rect `+0x74..+0x7e`, `+0x38 |= 0x80` (clean), else `+0x14 |= 0x18` (dirty). `+0x90` (frame counter) is incremented, `+0x58 = next-tick + 0x10`, the script cursor advances by the block length (`[ebp-8]`), and if the next block's tag is 'COMP' (0x434f4d50) or 'SCOM' (0x53434f4d) the handler stamps `+0x9c = now`, sets `+0x38 |= 0x20` (script block pending), stores the cursor in `+0x44` and returns to the dispatcher (0x26198). The mouth-overlay behaviour itself (which image is shown per phoneme) is still unread.
