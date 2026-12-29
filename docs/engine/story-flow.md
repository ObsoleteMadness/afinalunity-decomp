# Story flow: how the game plays out

This page explains how *A Final Unity*'s story is stored in the game files, how the engine reads and runs it, and how a playthrough unfolds: the missions, the branches and every outcome.

Read [script-vm.md](script-vm.md) first. This page assumes you know entries, conditions, results, triggers and timers.

Provenance tags, as elsewhere: **[data]** read from the game's scripts (`.bst`, `trigger.dat`), **[dec]** read in the decompiled binary, **[asm]** confirmed in assembly, **[inf]** inferred. Most of this page is [data]: the story is data, and the binary only runs it.

Object ids are written as six hex digits `WWSSNN` (world, screen, index). Conversations are written `@world,conversation` in hex world (`@5f,22`). Talk strings in the data use **decimal** worlds (`@95,7,9` is world 0x5f). A conversation response is addressed as *situation.response* (`sit 4.12`).

---

## 1. Where the story lives

### 1.1 There is no story script

No file holds "the plot". The story is a **state machine** spread across five kinds of data, all ordinary VM records:

| Piece | Files | What it holds |
|---|---|---|
| **Triggers** | `trigger.dat` | 226 watchers. Each one fires the USE list of one object when its condition holds: always (NORMAL), every N seconds (TIMER), or when the Enterprise is inside or outside a radius of a place (PROXIMITY). Each has an *enabled* bit. ([script-vm.md §6](script-vm.md#6-triggers)) |
| **Story controllers** | `o_5f03NN.bst` | One object per trigger, in the bridge world, that the designers named after it (`t40 - Lab prox`, `t83 Bad Mertens end`). Its USE list is the beat: it plays hails and movies, sets the transporter target, and turns other triggers on and off. |
| **Story flags** | `o_5f06NN.bst` | Invisible objects whose **state byte is a story variable** (`5f0613 '-Mertens completed-'` = 0 not done, 1 good, 2 medium, 3 bad). Conditions test them; ALTER sets them. |
| **Conversation response states** | `w05fcNNN.bst` and the away worlds' `wWWcNNN.bst` | Whether each dialogue line can be offered (SET, ENABLED, DISABLED or LOCKED). Scripts and responses switch lines on and off. That is how menus such as Riker's **orders** list grow and shrink. |
| **Object flags** | every `o_*.bst` | The active bit (0x20) shows and hides people, ships and props. The inventory bit tracks what the team carries. |

Away missions, battles and conversations hold the rest of the story's logic: their scripts set the same flags and enable the same triggers. The **phaser lists** (`p_WWSSNN.bst`: STUN, GTP, KILL) of combat ships carry battle outcomes.

All of it is saved: object state and flags in the "diffs" block, triggers as `(id, enabled)` pairs, conversation states in the "conversations" block ([save-games.md](save-games.md)). A test can therefore set up any point in the story by writing those values.

### 1.2 From the files to the running game

1. **Load.** At start the engine reads `trigger.dat` and builds the trigger list ([world-database.md § Triggers](world-database.md#triggers)). Object `.bst` files are loaded per world as linked lists of records ([script-vm.md](script-vm.md)); the bridge world 0x5f, which holds every controller and flag, is always loaded.
2. **Tick.** The bridge loop calls the trigger tick with `on_mission = 0`; the away-team loop calls it with 1 [dec `trigger_tick`]. Only one trigger fires per tick.
3. **Fire.** A firing trigger queues **USE on its target object**, which is always the matching `5f03NN` controller.
4. **Run.** The controller's USE list runs like any entry list: every entry whose condition passes runs its results, until one is flagged *stop here*.
5. **Chain.** The results enable the next trigger or triggers, disable this one, set flags, lay in a course, set the beam-down target, play a movie or post a hail. The hail opens a conversation whose responses run more results.

Most controllers disable their own trigger, so a beat runs once. Pairs of PROXIMITY triggers re-arm each other to make an "arrive / leave" switch: `t7a Horst gnrl prx` (inside: set the beam target to Horst III) and `t7b Horst gnrl rprx` (outside: clear it).

### 1.3 Worked example: the first minutes

The trigger table starts with these enabled [data]:

| Trigger | Type | Controller | Effect |
|---|---|---|---|
| 3 | NORMAL | `t03 Bootup trigger` | Picard's log `@8,4`; the viewscreen is turned off. Disables itself. |
| 16 | NORMAL | `t10-Initial Log` | Only disables itself. Its stop-flagged TRIGGER result sorts before the ALTER that would play the log (counter4 1 < 2), so the log never plays from here [asm 0x9e294; dec result_trigger]. |

Trigger 3 must stay enabled in a new game. The results of the log's sit `@8,4` give the bridge crew their first talk strings: Riker `@23,0`, Data `@24,0`, Troi `@25,0`, Worf `@26,0`. Data's `@24,0` is the opening advice: maneuver the Enterprise between the ships to disrupt the tractor beam. Without it, Data's file string `@24,3` gives "I do not currently have any suggestions" [data].
| 19 | TIMER 180 s | `t13-do nothing timr` | If the player does nothing for 3 minutes, Worf reports the warbird towing the scout away (`@5f,8` sit 3). |
| 20 / 21 | PROXIMITY, outside `-Origin` r=1 / r=0 | `t14` / `t15` | Leaving the start point ends the scout encounter (sets `Evil Pentara`, runs `Scout enctr done`, or plays `@5f,8` sit 3). |
| 64 | PROXIMITY, inside `Chancellor Daenub` r=0 | `t40 - Lab prox` | Reaching Mertens Station sets the beam-down target to world 4. |
| 74 | PROXIMITY, outside `-Origin` r=10 | `t4a-init Mrtns hail` | Ten units from the start, Picard hears the Mertens distress call `@7,1`. |
| 179, 181, 194–199, 225–234 | PROXIMITY | Pulsar, Ruinore and `tc2`–`tea` | Optional flavour: crew logs and news (`@5f,13`) as the ship passes marker points. |

So the opening plays like this: the game boots into the Garidian encounter (`@5f,8`); each choice there runs results; and one way or another, trigger **24** (`t18 - orders`) is enabled. It fires one second later and has Riker ask "What are your orders, Captain?" (`@5f,22` sit 5). That hands control to the **orders menu**, which drives the rest of the game (§2.3).

## 2. Story state

### 2.1 Flags (`0x5f06NN`)

All of them start at state 0 unless marked otherwise [data]. The writers are taken from `xref obj`.

| Flag | Name | Values | Set by |
|---|---|---|---|
| `5f0628` | Garidians onboard | 1 after the scout crew is beamed aboard | `5f0129 'Beam crew aboard'` |
| `5f0629` | Scout escape type | starts at **3**. 1/2 = how the scout's crew escaped (life pod) | `@5f,20` sit 2 |
| `5f0607` | Evil Pentara | 1 = Pentara is hostile | `t14`, `@5f,5` sit 7, combat |
| `5f060c` | Pentara destroyed | 1 | Garidian warbird KILL list `p_101002` |
| `5f0612` | Mertens intro'd | 1 | `@5f,7` sit 0.15 |
| `5f0611` | Mrtens hail rec'd | 1 = relayed to Starfleet; 2 = ignored | `@5f,7` sit 1.3, `@5f,21` |
| `5f0613` | **Mertens completed** | 1 good, 2 medium, 3 bad | `t85` / `t84` / `t83` |
| `5f0609` | Talked to Shanok | 1, 2 | `@5f,11` |
| `5f0619` | **Frigis I complete** | 1 success (scroll recovered), 2 failure (scroll destroyed) | `t5a` / `t5b`, `@5f,5` sit 6 |
| `5f0605` | **Did Rom. Invasion** | 1 | `@5f,16` sit 0.3, `Rom Invade ending` |
| `5f062d` | Rom Invade ending | 0/1 = which Starfleet hail follows | `tac-Ayers done` |
| `5f060a` | Frigis II away team | 1 = beam to world 8 instead of 5 | `t71-mid Laraq hail` |
| `5f0602` | **Frigis II completed** | 1 | `t75 Post Frigis II` |
| `5f0600` | Time Standard | 1 = the Chodak time standard was taken on Horst III | `070307 'instrument'` |
| `5f0601` | Star Chart | 1 = the Chodak star chart was read on Horst III | `070403 'screen'` |
| `5f0606` | **Did Chdk Invasion** | 1 | `Post ChodakInvasion` |
| `5f060d` | Inva Drednot dstryd | 1 = the invading dreadnought was destroyed | combat |
| `5f0624` | Starchart Analyzed | 1 | `@5f,37` sit 4 |
| `5f0625` | Chodak Time Analyzd | 1 | `@5f,30` |
| `5f0626` | Chodak left Allanor | 1 | `020b1f 'Ts - Deact Chodak'`, `@2,6` |
| `5f0627` / `5f0632` | Admin Warbird killd / Allanor Warbrd pend | Allanor's Romulan warbird | `p_105301`, `@5f,2` |
| `5f0620` | **Allanor completed** | 1 | `t22 Admin success` |
| `5f0623` | **UD introduced** | 1 = the Unity Device has been found | `@5f,6` sit 0 |
| `5f060b` | NO fedSP/NZ encntrs | 1 suppresses random encounters 4, 5, 7, 9 and 14 | `@5f,37`, `@5f,2` |
| `5f062b` | **Starfleet reviewer** | 0–9: which Starfleet report Picard gets (§2.2) | mission endings |
| `5f0631` | Major kludge | 1 while a viewscreen hail is open (§2.4) | several conversations; `tb` resets it after 8 s |

The flags `5f060f '-Opening completed-'`, `5f0610 '-Quest accepted-'`, `5f0616 '-Zoo completed-'`, `5f0617 '-Aramut completed-'`, `5f061d '-Horst III cmpletd-'` and `5f0622 '-Pulsar completed-'` exist but **nothing in the shipped data writes them** [data]. Do not build tests on them.

### 2.2 The Starfleet reviewer

`5f062b '-Starfleet rviewer-'` is a selector. Each mission ending sets its state and then USEs it. Its USE list disables every response of `@5f,17` situation 3 and enables the one for the current state, so the next time Picard hails Starfleet (Admiral Williams, `@5f,17`), the admiral's opening comment matches the last thing that happened [data].

| State | Enables `@5f,17` | Set by |
|---|---|---|
| 0 | sit 3.0 | start of game |
| 1 | sit 3.1 | (no writer found) |
| 2 | sit 3.3 | Frigis I ending (`t5a` / `t5b`) |
| 3 | sit 3.6 | Romulan invasion ending |
| 4 | sit 3.7 | (no writer found) |
| 5 | sit 3.8 | Chodak invasion begins |
| 6 | sit 3.10 | Star chart analysed (`@5f,37` sit 4) |
| 7 | sit 3.12 | Allanor success |
| 8 | sit 3.13 | Frigis II ending |
| 9 | sit 3.15 | Romulan invasion begins |

Other endings write their own lines straight into `@5f,17`: Mertens uses situations 18 and 34, Morassia 16 and 32, and Frigis I 15 and 31.

### 2.3 The orders menu (`@5f,22` situation 4)

Trigger 24 (`t18 - orders`) asks "What are your orders?". The answers are the responses of situation 4, and each one lays in a course (an ALTER on the Enterprise, `0x5f0100`, with a universe position). **Unlocking a mission means enabling its response here**, so this table is the game's mission list [data]:

| Response | Destination | Enabled by | Disabled by |
|---|---|---|---|
| 4.0 | Morassia | `@5f,22` sit 0 | `@5f,4` sit 0 |
| 4.1 | Horst III | `@5f,22` sit 1, `Rom Invade ending`, `@5f,16` sit 15 | `@5f,11`, `@5f,6`, `@5f,31` |
| 4.2 | Shonoisho Epsilon Six | `@5f,22` sit 2, `t9c-Post Aramut`, `Rom Invade ending` | Frigis endings, `@5f,12` |
| 4.3 | Ruinore sector (patrol) | enabled at start | `tb5 - Ruinore scan` |
| 4.4 | Cymkoe IV (Mertens) | `@5f,7` sit 0 | `@5f,7` sits 9, 11 and 12 (Daenub's later hails) |
| 4.5 | Frigis, warp 8 | `@5f,12` sit 0 | `t75` |
| 4.6 | Sector 3-1-3 | `@5f,31` sit 6 | `@5f,6` |
| 4.11 | Yajj system | `@5f,32` sit 7 | `@5f,32` sit 0 |
| 4.12 | Allanor | `@5f,37` sit 6 | `t22 Admin success` |
| 4.13 | Unity Device | `@5f,2` sit 14, `@5f,6` | n/a |
| 4.14 | Gombara Pulsar | `@5f,30` | `@5f,31` sit 6 |
| 4.15 / 4.16 | Joward / Nigold (Aramut) | `@5f,4` sits 2 and 3 | `@5f,28` sit 0 |
| 4.17 | "consider the situation further" | always | n/a |

Nothing in the shipped data enables responses 4.7–4.10 (Beremar, Paxanona, Balis, Goldur Delta) [data]. The Romulan-invasion conversation `@5f,16` offers the same courses as its own responses (sits 20–23).

### 2.4 Arrival and the "Major kludge"

Most missions are entered the same way:

1. Lay in a course and press Engage.
2. A **PROXIMITY trigger** on the destination fires as the ship arrives. It plays the arrival movie and a hail, and runs a **BEAMDOWN** result that sets the transporter's target world and screen.
3. The player then walks to the transporter room. BEAMDOWN only *records* where the team will go ([transporter.md](transporter.md)).
4. A paired "reverse proximity" trigger fires when the ship leaves. It sets the beam target back to world 0 (nowhere) and re-arms the arrival trigger.

Arrival controllers test `5f0631 'Major kludge'.state == 0` before doing anything. Conversations that open a viewscreen hail set it to 1, and trigger 11 (`tb - Major kludge`, TIMER 8 s, enabled by the same conversations) clears it again. This stops an arrival beat from firing in the middle of a hail [data; purpose inf].

### 2.5 How the game ends: screen 254

A SCREEN result that sends the team to **screen 254 (0xFE)** in world 0 ends the game. The **entrance number is the ending code** [data]. The away loop returns `code << 8 | 0xfe` [dec `awayteam_world_tick`]. The main loop (`main_loop`) passes the code to `cpputils_run_ending` [dec], which works as follows:

- **3** (and 0x20, "Credits" in the main menu) roll the credits (`credit1.txt`, `theme.rac`).
- **4** is shown as 1.
- Any other code loads `endgame.rm`, enables response *code−1* of `@5f,34` situation 43 (Admiral Reddreck's log), plays it, and returns to the menu.

| Code | Admiral's log (summary) | Raised by [data] |
|---|---|---|
| 1 | "We have lost contact with the Enterprise… several days overdue." | Destroyed by the Unity Device's discharge (`@5f,6` sits 5.8 and 12.0); ordering the pulsar dive (`@5f,31` sit 1.4); surrendering in any battle (code 4, `@5f,29`). **Every loss in space combat** also gives code 1 (see below). |
| 2 | "Recalled for a formal inquiry into the loss of Starfleet personnel." | Allanor: `away team all stund`, the `Injury` objects, `They took the rod.`, `Endgame` (`021116`), the phaser KILL lists of `p_020c06`/`07`/`08` |
| 3 | **Win**: credits | `061003 'Startup & End'` after `finale1.fvf` and `finale2.fvf` |
| 5 | "Distress call… surprise attack by an unidentified vessel." | **Nothing.** No script and no code in the binary sends it. |
| 6 | "The Ferengi Alliance has demanded reparation…" | `103004 '*First shot'`: firing first on the Ferengi |
| 7 | "The Klingon Empire has accused Captain Picard…" | `104504 '*First shot'`: firing first on the Klingons. Only `@5f,35` starts this battle (screen 69), a list of all battles for the developers that no script opens [data]: it cannot happen in the shipped game [inf] |
| 8 | "Formal protest for the destruction of the Asiram." | **Nothing** (as for 5) |
| 9 | "The thanks of the Garidian and Romulan governments…" | `p_101001`: KILL list of the Garidian **shuttle** (the refugees' ship) |
| 10 | "A large temporal anomaly… the Chodak or the Romulans have control of the Unity Device." | Unity Device: `060a0b 'Bad ending ts'`, `060619 'end of game'`, `060e15 'Walk to tower -AS'` |
| 11–14 | Enterprise destroyed by a renegade Bird of Prey / a Romulan warbird / a Ferengi marauder / Pentara | **Nothing** (as for 5). The Enterprise's own combat object `102000` sends screen 254 with entrance 0xFF, which is not an ending (see below). |

**Codes 5, 8 and 11–14 can't happen in the shipped game.** The admiral's log has text for them, but nothing sets them:
- No script sends them. All 19 screen-254 results in the scripts were checked [data].
- The binary never builds them. Every write to the combat exit code `0x210ae8` stores 0, 7, 9, 0x104, the constant `0x1fe`, or a script's `+0x28` entrance. There is no `0x5fe`, `0x8fe` or `0xbfe`–`0xefe`, and no other `<< 8 | 0xfe` [dec, all of `rest.c` / `vm_space.c`].

**How space combat ends the game** [dec]: when the Enterprise loses in battle, the combat code sets `0x210ae8 = 0x1fe` (screen 254, code **1**) and `0x210df8 = 1` (leave combat). That happens when:
- the Enterprise's KILL path runs (`fx_update_ship_explosions`, ship class 2);
- life support (unit 23, ship `+0xe34`) stays below 1 for a 20 s countdown (`SHIPUNIT::update_power`; see [engineering.md](engineering.md));
- the auto-destruct countdown `0x210d8c` (`anim_toggle_self_destruct` toggles it; 0x16bc = 20 s) expires (the engineering loop `mech_run_engineering_panels`);
- the player ship is already dead when the engineering loop exits, or when the tactical loop's menu item 1 is picked (`mech_run_engineering_panels`, `spcutil_handle_input`);
- a reactor breaches: its stability counter reaches 1 after running overloaded (`SHIPUNIT::reactor_tick` → `reactor_warning`), or the crippled-ship check fires (`SHIPUNIT::status_report`: shields < 10 % and power < 5 %, re-armed more than 20 s after the last check). See [engineering.md](engineering.md) items 8–9.

On the way out, `mech_check_game_over` forces `0x1fe` again if the auto-destruct is armed or life support is at 0.

A script can also end the game **inside** a battle. A battle object's KILL or USE list (`p_101001`, `103004`, `104504`) runs a SCREEN 254 result. Each frame `ai_handle_pending_screen` sees `+0x20 == 0xfe` with world 0 or 0x5f and copies `+0x28 << 8 | 0xfe` into the exit code. That is how codes 6, 7 and 9 reach `cpputils_run_ending`.

An entrance of 0xFF (only `102000`) is stored as −1. The main loop then reads code byte 0xff as "no entrance" and doesn't call `cpputils_run_ending` [dec `main_loop`]. Nothing reaches `102000`'s USE list [dec, asm]. The engine USEs a battle object in only a few places:
- `ai_use_object` USEs the Enter marker when the battle is built (the Exit marker only from the developers' menu).
- After Tactical or Engineering the main loop USEs `state+0xc` on return to the bridge (`bridge_loop` param 2, rest.c `shiploop`). `geoload_load_combat_screen` only ever stores the **exit** marker there (and `flight_warp_out` / `camera_try_warp_out` the **warp** marker). Names come from `geoload_classify_combat_model`: `exit` 0x10000, `warp` 0x20000, `enter` 0x40000. "Enterprise" is ship class 2, not a marker.
- Timers (`object_timer_tick`) and triggers. `102000` has no timer (0xffff), and no trigger or script names it.

So its screen-254 / 0xFF list is dead data.


Killing a crew member does **not** end the game by itself. `Object::fall_stunned` removes the member from the away team and plays their death line [dec]. The scripts then decide: Mertens has a `-death checker-`, and Allanor turns injuries into code 2.

---

## 3. The missions

The order below is the one the data enforces. Where the player has a free choice, the text says so. Each mission lists:

- **Start**: what unlocks it.
- **Arrive**: the arrival trigger and the beam-down target.
- **Play**: the main beats.
- **Outcomes**: each ending and the flags it leaves.
- **Next**: what it unlocks.

### 3.0 Opening: the Garidian scout (bridge only)

- **Start:** boot, see §1.3. Conversation `@5f,8`: a Garidian warbird has crossed the Neutral Zone chasing a scout ship.
- **Play:** the player can inform Starfleet, hail the ships, raise shields and so on. The key beat is situation 3: the scout prepares to self-destruct.
- **Outcomes** [data]:

| Choice | Result |
|---|---|
| "We'll have to take that risk. Make it so." (3.12: drop the shields and beam them out) | `scoutblo.fvf`, then sit 3.6: `Beam crew aboard` → `Garidians onboard = 1`, the warbird leaves, Pentara hails (`@5f,18`), and the guests Lucana, T'Bak and Avakar come aboard (`@5f,8` sit 5). The Fifth Scroll quest becomes available. |
| "I'm not willing to take that risk." (3.13) | The scout self-destructs. Trigger 30 is enabled, so later, near Daenub, Admiral Reddreck reprimands Picard (`t1e`, `@5f,8` sit 1). The life-pod rescue (`@5f,20`, triggers 26–29) can still save the crew. |
| "Evasive maneuvers" when the warbird fires (`@5f,8` sit 2.1) | Battle `w10` screen 10. |
| Defy Pentara (`@5f,18` sits 2.5, 3.3, 4.5, 6.4, 7.4) | Battle `w10` screen 16 against the warbird. Destroying it sets `Pentara destroyed`. |
| Destroy the refugees' shuttle | **Game over, code 9.** The shuttle is in battle 16 only until the crew is beamed aboard: `Beam crew aboard` takes it out [data]. One way: Riker's advice, "Let's give it a try. Lock phasers on the Warbird", then "Ignore that" [obs]. |
| Do nothing for 3 minutes, or warp away | `t13` / `t14` / `t15`: the scout is towed off or explodes, and the encounter closes through `Scout enctr done`. |

- **Next:** trigger 24 opens the orders menu.

### 3.1 Mertens Orbital Station (Cymkoe IV, world 04)

- **Start:** leaving the start area fires `t4a`, which plays Mertens' distress call (`@7,1`). Answering Daenub (`@5f,7` sit 0) enables menu entry 4.4 and trigger 76.
  - Relaying the call to Starfleet instead (sit 1.3) sets `Mrtens hail rec'd = 1`. That starts `t4e`, which has Starfleet hail every 2 minutes with more and more pointed lines (`@5f,17` sit 2).
- **Arrive:** `t4c - Lab Log` plays `labarriv.fvf` and the log. `t4d` gives the station report. `@5f,7` sit 4.21 enables `t40 - Lab prox`, which runs **BEAMDOWN world 4, screen 1** while Mertens is not completed.
- **Play:** a timed crisis. Beaming down arms a chain of TIMER triggers that keep ticking whether the player is on the station or the bridge [data]:

| Trigger | Period | Does |
|---|---|---|
| 65 `t41 -Lifsupprt timr` | 1800 s | Life support fails (`040900`). Arms t42 and t44. |
| 66 `t42 - lifspprt fail` | 900 s | Runs t46. |
| 67 `t43 - Lab LS fails` | 1800 s | Picard's warning `@7,5`. |
| 68 `t44 - Lab LS pt. 2` | 900 s | Runs t45. |
| 69 `t45 - Lab core dump` | 7200 s | The core is dumped. Plays `@7,16` (probe seen) or `@7,8`. |
| 70 `t46 - core timer` | 5400 s | Forces `040901 '-jettison/beamout-'`. |

  - Leaving orbit early (`tc0 Lab Wd rev prox`) stops all six timers and re-arms the arrival. That is not an ending.
  - `t47 - Lab cowardice` forces the core dump.
  - Seven `-probe&jett timer-` objects, one per screen, carry the jettison sequence across screens. The probe escapes (`probesc.fvf`), and the player may chase it (`@5f,7` sits 16 and 17).
- **Outcomes** (all three beam the team out, set the Starfleet report and close the timers) [data]:

| Ending | How | Controller | `5f0613` |
|---|---|---|---|
| **Good** | Repair the core: `040617` / `040902 '-core repair-'` | `t85 Good Mertens` (Picard `@95,7,11`) | 1 |
| **Medium** | The core is jettisoned after life support was taken off the failing main power (`040b04 'power redirect'` sets `040b01 'status' = 1`; panel text `^40`: "Life support disconnected from main power… stable at minimum levels") | `t84 Medium Mertens` (`@95,7,12`) | 2 |
| **Bad** | The core is jettisoned with `status = 0` | `t83 Bad Mertens end` (`@95,7,9`) | 3 |

  The jettison is either `040901`'s GET list or the bridge report `@5f,7` sit 8. In both, the `status` flag chooses medium or bad.
- **Next** (the last entries of t83/t84/t85):
  - If `Scout escape type` is 3 and Frigis I is not done: the orders menu. 3 is the flag's starting value; only the life-pod rescue (`@5f,20` sit 2) sets 1 or 2.
  - Else, if Frigis I is not done: the Garidian rescue timer (trigger 27).
  - Otherwise: the orders menu and trigger 160 (`ta0 Rom Inv begin`, 20 s).
  - The Romulan invasion therefore starts only once **both** Mertens and Frigis I are done (see also §3.3).

### 3.2 The Fifth Scroll: Shanok → Morassia → Aramut → Frigis I (world 05)

This chain only exists if the Garidian guests are aboard [inf from `@5f,8` sit 5 and `@5f,27`].

1. **Lucana's request** (`@5f,27`): T'Bak asks for help finding the Lawgiver's Fifth Scroll, and suggests Shanok. "Inform Starfleet that we will be assisting" (sit 2.4 / 8.3) commits to the quest.
2. **Shanok** (Horst III orbit, no beam-down). The computer query `@5f,22` sit 1 enables menu 4.1 and trigger 144 (`t90 Horst II Prox.`), which activates Shanok. Talking to him (`@5f,11`) sets `Talked to Shanok`. Sit 3.0 enables trigger 48 (`t30 Zoo Hail 1st`, 30 s).
3. **Morassia, world 03.** `t30`: Reddreck asks Picard to find Dr. Hyunh-Foertsch on Morassia (`@5f,3`).
   - `t33` plays the arrival (`zooarriv.fvf`), and Constable LLiksze demands that the away team go **unarmed** (`@5f,3` sit 4).
   - Agreeing (4.3) runs **BEAMDOWN world 3, screen 3**. `t35 - prox no phasr` deactivates the phaser (`007003`), and `t36` gives it back when the ship leaves.
   - `t39 - Zoo map` and the `t38` / `t3a` map triggers re-target the beam-down to screens 2, 3 and 4.
   - **End:** Dr. Hyunh-Foertsch's `@3,9` sit 0.80, "Beam us up.", clears the mission items, beams the team out, ends the away mission and enables `t3b Morassia Ending`. (`030312 'FINISH WORLD'` has the same results, but nothing in the scripts uses it.) That plays the log `@5f,4`, unlocks computer entries, returns the phaser, and enables trigger 152 (Tybok, `t98`).
4. **Aramut.** `@5f,4` sends the ship to the Joward system (4.15, trigger 157), then to Nigold (4.16, trigger 155), where `t9b` plays Aramut's hail `@28,0`.
   - The player may threaten him or ask for help (`@5f,28` sit 4).
   - "Let him go. We have what we came for." (sit 15.1) enables `t9c-Post Aramut`, which re-enables menu 4.2.
   - Sit 12.3 enables `t50`, which arms `t51 - frigis arr`.
5. **Frigis I, world 05** (Shonoisho Epsilon VI). `t51` plays `5tharriv.fvf`. Laraq at first hides the planet (`@5f,5`: the "chameleon" cloak, `Lrq admits chamleon`). Sit 5.6 ("I want you to lead the Away Team") enables `t58`, which runs **BEAMDOWN world 5, screen 1**.
- **Outcomes** [data]:

| Ending | Objects | Controller | `5f0619` | Afterwards |
|---|---|---|---|---|
| **Success**: the scroll is recovered | `050511 '**good finish'` (taking the manuscript, see [puzzles.md](puzzles.md#frigis-i-world-05)) | `t5a 5S success set` | 1 | Laraq hails (`@5f,5` sit 7). The guests beam to the Asiram and leave (sit 11). |
| **Failure**: the scroll is destroyed | `050512 '**bad finish'` (the manuscript burns) | `t5b: 5th sc failure` | 2 | The same, with the failure lines |
| Story variants while on the planet | `t5d` (fire destroys it), `t5e` (key destroys it), `t5f` (recovery) | | | These choose Pentara's and Laraq's follow-up lines (`@5f,5` sits 6, 7, 10; `@5f,6` sit 10). |

  `050119 '**FINISH - GOOD'` and `050124 '** FINISH - BAD'` hold similar finishes, but nothing in the scripts uses them [data].

  Both endings set the reviewer to 2. `@5f,5` sit 11.3 enables `ta0 Rom Inv begin` **only if Mertens is completed**; otherwise it disables it [data].

### 3.3 The Romulan invasion (bridge and battles only)

- **Start:** trigger 160 `ta0 Rom Inv begin` (TIMER 20 s), enabled by whichever of Mertens or Frigis I finishes second. It plays `romvade.fvf`, sets reviewer 9 and starts `@5f,16`.
- **Play** (`@5f,16`): Starfleet's emergency broadcast sets `Did Rom. Invasion = 1`.
  - Reddreck orders the ship to the Neutral Zone outposts. Course choices are 16.20–16.23.
  - Commander Chan (`ta5`, `t93` / `t94` corral) and Comm relay 543 (`ta6`) follow. The relay offers "Let them go" (7.7) or "intercept" (7.8, battle 71). The run-away timers `t95` / `t96` and the late timer `t97` (1800 s) push the player along.
  - The U.S.S. Ayers (`taa`, battle 70) and Ky'Dra's Klingons (`tab`, `tae`, `@5f,14`) follow.
- **Outcomes:**

| Ending | How | Effect |
|---|---|---|
| Ayers battle won (`@5f,16` sit 19.0) | `tac-Ayers done` | Sets `Rom Invade ending = 1`, then runs it |
| Ayers battle fled (19.1) | `tad` | Ky'Dra's conversation |
| Outpost destroyed (12.1), or Chan's report (15.7) | `5f062d 'Rom Invade ending'` | Reviewer 3, `Did Rom. Invasion = 1`. Starfleet's 2-minute hail (state 2 or 3, from the `Rom Invade ending` state). Enables menu 4.1 and 4.2, and trigger 112 (`t70-Laraq help hail`, 17 s). |

- **Next:** Frigis II.

### 3.4 Frigis II (world 05 data, beamed as world 8)

- **Start:** `t70` → `@5f,12`: Laraq reports that a Romulan warbird has invaded Frigis. Menu 4.5 replaces 4.2.
- **Arrive:** `t71` sets `Frigis II away team = 1`. `t72` runs Laraq's planet-side setup, then `t73 - Frigis fight` (Worf: "Sensors are picking up a vessel") starts battle 51.
- **Battle:** the Romulan's script (`p_103301`) enables `t74`. Laraq hails, the ovoids are switched, and `t58` is re-armed. Because the flag is now 1, `t58` runs **BEAMDOWN world 8, screen 1**.
  - The transporter loads world **5** when the target is world 8 [dec `main_loop`: `load_world(state+0x34 == 8 ? 5 : …)`].
- **End:** the away conversations `w005c002` sit 4 and `w005c007` sit 0 enable `t75 Post Frigis II`. That sets `Frigis II completed = 1` and reviewer 8, and enables:
  - `t76 Horst III v.2`;
  - `t28 Pre Chod Inv` (140 s);
  - Data's analysis triggers 124 and 125;
  - the orders menu.

### 3.5 Horst III (world 07)

- **Arrive:** `t76` plays `ho3arriv.fvf` and activates Shanok. Then come `t77` (`@5f,33` sit 1) and `t78` (sit 2), where Picard decides to send a team. `t7a` / `t7b` set and clear **BEAMDOWN world 7, screen 1**.
- **Play:** the Chodak site. Two items matter later:
  - the time standard: `070307 'instrument'` sets `Time Standard = 1`;
  - the star chart: `070403 'screen'` sets `Star Chart = 1`.
- **After:** `t79 - Post Horst 2` checks the star chart and enables `t2a`, which chooses the next beat:
  - Allanor done and the time standard taken → time analysis (`@5f,30` sit 1).
  - Allanor not done and no Chodak invasion yet → the Chodak invasion.
  - The star chart taken but not analysed → Data's star-chart analysis (`@5f,37` sit 4).

### 3.6 The Chodak invasion (bridge and battles only)

- **Start:** `t28 Pre Chod Inv` (140 s after Frigis II), or `t2a`. It runs `Do Chodak Invasion` (reviewer 5, `@5f,21` sit 2).
- **Play:** `@5f,32`, "Unidentified alien vessel ahead":
  - evade (battle 52), flee or engage (battle 34);
  - then `t29` → `Post ChodakInvasion` sets `Did Chdk Invasion = 1`;
  - the report differs on whether the dreadnought was destroyed (`Inva Drednot dstryd`, `@5f,32` sit 1 or 2);
  - menu 4.11 (Yajj) leads to Outpost D08 (`t09`, `@5f,32`).

### 3.7 Data's analyses: the route to Allanor and the pulsar

- **Star chart** (`@5f,37`): sit 4 sets `Starchart Analyzed` and reviewer 6. Sit 6.7 lays in a course for Allanor, enables menu 4.12 and `t20 Admin Arrival`, and, if the time standard is held but not analysed, `t7e`.
- **Time standard** (`@5f,30`): sets `Chodak Time Analyzd`, enables menu 4.14, and enables trigger 176 (`tb0 - Pulsar Prox.`) when the player chooses the course.

### 3.8 Allanor (world 02)

- **Arrive:** `t20` plays `admarriv.fvf` and unlocks computer entries 49 and 50. After 4 s, `t24 Admin intro` runs **BEAMDOWN world 2, screen 1** and plays the log `@5f,2` sit 1.
  - `t21` / `t27` set and clear the beam target.
  - If `Allanor Warbrd pend` is set and the warbird is alive, a Romulan warbird arrives (`@5f,2` sits 6, 9, 11, 18; battle 83).
- **Outcomes:**

| Ending | How | Effect |
|---|---|---|
| **Success** | `02011f 'TS-Schedule'`, `020f19 'star chart'` or `@2,6` sit 2 enables `t22 Admin success` | `Allanor completed = 1`, reviewer 7, next-warp movie, Data's analysis (`t25` / `t26` → `Post Admin Analysis` → `@5f,2` sit 13 and on). Menu 4.12 closes. |
| Failure (not fatal) | `020114 'arrival comments'` / `020133 'Start-up'` enable `t23 Admin Failure` | Different follow-up lines (`@5f,2` sit 15). |
| **Game over, code 2** | The team is all stunned (`020708`), an `Injury` object fires, Brodnack takes the rod (`020c19`), the `Endgame` object (`021116`), or a phaser kill on `020c06`–`08` | "Recalled for… the loss of Starfleet personnel." |

  `020b1f 'Ts - Deact Chodak'` plays `chodesc.fvf` (Brodnack departs) and sets `Chodak left Allanor = 1`. That flag enables random encounters 15–19.
- **Next:** `@5f,2` sit 14, "The Unity Device is in sector 3-1-3", enables menu 4.13 and `t65 UD Chat prox`. Choosing "Make it so" (14.2) enables `t60 UFD prox`.

### 3.9 The Gombara Pulsar (bridge only)

- **Start:** menu 4.14, then trigger 176 (`tb0 - Pulsar Prox.`) on arrival, then `@5f,31`. `tb1` / `tb2` are the observation point, `tb3` / `tb4` an encounter for flying too far, and `tb6` / `tb7` Data's hints.
- **Outcomes:**

| Choice | Result |
|---|---|
| The pulsar dive (`@5f,31` sit 1.4, "All right, Data. Make it so.") | **Game over, code 1** |
| Measure from the observation point (sit 6) | Enables `t65 UD Chat prox`. "Our best guess will have to be sufficient" (6.3) enables menu 4.6 (sector 3-1-3) and `t0f UD prox (2 LY)`. |

### 3.10 The Unity Device (world 06): the finale

- **Arrive** (`@5f,6`): `UD introduced = 1`; the found-the-device movies `udarriv1` and `udarriv2`.
  - Brodnack hails: firing first or evading (sit 4) branches through `t69`–`t6f`.
  - Pentara appears (sit 6–7).
  - Picard insists on going himself (sit 8.8: **BEAMDOWN world 6, screen 1**).
  - `t06 - UD beam down` would beam to screen 2, but nothing enables trigger 6 in the shipped data.
- **Outcomes** [data]:

| Ending | How | Code |
|---|---|---|
| **Win** | `061003 'Startup & End'`: `finale1.fvf`, then `finale2.fvf`, then screen 254 entrance 3 | 3 (credits) |
| The Chodak or the Romulans take the device | The Guardian's bad ending `060a0b` (from `@6,26`, `@6,28`, `@6,37`), `060619 'end of game'` (after `060603 'Turn'`, unless Picard is hurt: `060610`), `060e15 'Walk to tower -AS'` | 10 |
| The device's discharge destroys the Enterprise | `@5f,6` sits 5.8 and 12.0 | 1 |

### 3.11 Things that can happen at any time

- **Random encounters:** triggers 207 and 209–223 (`tcf`, `td1`–`tdf`, TIMER 3–120 s), switched on by `astro_pick_remark`. Trigger 208 (`td0 - Encounter 2`) is in none of its tables, so it never comes [asm]. Each plays Picard's red-alert line `@36,10` and starts a battle. Story flags gate them: `NO fedSP/NZ encntrs`, `Chodak left Allanor`, `UD introduced`. `t60 UFD prox` disables them all.
- **Starbase:** `t8 Generic Starbase` docks (`basarriv.fvf`), hails the starbase (`@5f,10`), and **repairs the ship** (GENERAL 7).
- **Crew advice:** `t7-generic advice` alternates the crew's talk strings between two sets. `t16` / `t17` are Data's and Riker's advice timers.
- **Battles:** surrendering (`@5f,29`, "We will surrender") gives code 4, shown as 1. Firing first on a neutral Ferengi or Klingon gives codes 6 or 7. The Ferengi (trigger 215) is one of the six encounters from which `astro_pick_remark` chooses when the ship enters the Z'Tarnis Nebula after the Chodak invasion [asm]; the Klingon's battle never starts (§2.5).

### 3.12 The story tree

The first diagram shows the whole story, the others one part each with all its choices. They sum up §2.5, §3.0 to §3.11 and [puzzles.md](puzzles.md), where the evidence stands.

- **Red**: the game is over; the number is the ending code of §2.5. **Green**: the ending with the credits.
- **Thick blue frame**: a script plays it, `story.txt` or one of the [branch scripts](../playthrough.md#other-endings-and-side-stories).
- **Dotted line**: the connection is not traced in full.

**The whole story**

```mermaid
flowchart TD
    start([New game]) --> scout["The scout ship (3.0)"]
    scout --> mertens["Mertens Station (3.1)"]
    scout -->|refugees aboard| scroll["The Fifth Scroll (3.2):<br/>Shanok, Morassia,<br/>Aramut, Frigis I"]
    mertens --> both{{"both done"}}
    scroll --> both
    both --> romulan["The Romulan<br/>invasion (3.3)"]
    romulan --> frigis2["Frigis II (3.4)"]
    frigis2 --> chodak["The Chodak<br/>invasion (3.6)"]
    chodak --> horst["Horst III (3.5)"]
    horst -->|star chart| allanor["Allanor (3.8)"]
    horst -->|time standard| pulsar["The Gombara<br/>Pulsar (3.9)"]
    allanor --> device["The Unity Device (3.10)"]
    pulsar --> device
    device --> win(["3: the credits"])

    classDef played stroke:#1f6feb,stroke-width:3px
    classDef won fill:#1e6b3a,stroke:#124726,color:#ffffff
    class scout,mertens,scroll,romulan,frigis2,chodak,horst,allanor,pulsar,device played
    class win won
```

**The scout ship**

```mermaid
flowchart TD
    scout{"The scout is about<br/>to destroy itself"}
    scout -->|"We'll have to take that risk"| aboard["The refugees<br/>come aboard"]
    scout -->|"Not willing to take that risk"| lost["The scout is lost;<br/>Reddreck reprimands Picard"]
    scout -->|wait 3 minutes,<br/>or warp away| closed["The scout is towed off<br/>or explodes"]
    scout -->|"Lock phasers on the<br/>Warbird"| early["Battle beside the<br/>refugees' shuttle"]
    early -->|destroy the shuttle| e9(["9: game over"])
    early -.->|beat the warbird| closed
    aboard --> pentara{"Pentara hails"}
    pentara -->|answer her| leaves["Her warbird leaves"]
    pentara -->|ignore or defy her| battle["Battle: her warbird<br/>is destroyed"]
    leaves --> quest["The Fifth Scroll"]
    battle --> quest
    lost -.-> pod["The crew is rescued<br/>from a life pod"]
    pod -.-> quest

    classDef over fill:#8b1e1e,stroke:#5c1010,color:#ffffff
    classDef played stroke:#1f6feb,stroke-width:3px
    class e9 over
    class aboard,lost,leaves,battle,quest,early played
    style e9 stroke:#1f6feb,stroke-width:3px
```

**Mertens Station**

```mermaid
flowchart TD
    distress{"Mertens calls for help"} -->|"On screen"| station["The team beams over"]
    distress -->|relay it to Starfleet| nag["Starfleet hails every<br/>2 minutes to insist"]
    nag --> station
    station --> cable{"Dr. Benyt lies<br/>under a cable"}
    cable -->|cut it with a weak phaser,<br/>beam it away, treat her| saved["She wakes and<br/>gives her code"]
    cable -->|phaser on kill,<br/>or beam her instead| dies["She dies"]
    cable -->|leave her| probe
    saved --> probe{"The probe"}
    dies --> probe
    probe -->|chase it with the ship| chased["It gets away;<br/>the team comes back"]
    probe -->|stay| core{"The failing core"}
    chased --> core
    core -->|repair it| good["Good: 5f0613 = 1"]
    core -->|with her code take life support<br/>off it, then jettison| medium["Medium: 5f0613 = 2"]
    core -->|jettison at once| bad["Bad: 5f0613 = 3"]
    core -->|time runs out| forced{"The core is<br/>jettisoned by itself"}
    forced -->|life support secured| medium
    forced -->|not secured| bad

    classDef played stroke:#1f6feb,stroke-width:3px
    class station,saved,dies,chased,good,medium,bad played
```

**The Fifth Scroll**

```mermaid
flowchart TD
    lucana["The refugees ask for<br/>the Fifth Scroll"] --> shanok["Shanok, at Horst III"]
    shanok --> morassia["Morassia: go unarmed,<br/>find Dr. Hyunh-Foertsch"]
    morassia --> aramut{"Aramut"}
    aramut -->|threaten him| goon["He gives up Iydia and<br/>his shipping records"]
    aramut -->|ask for help| goon
    goon --> temple["Frigis I: the leaders,<br/>the Gatekeeper, the platforms"]
    temple --> door{"Which talisman<br/>opens the door?"}
    door -->|blue| manuscript["The manuscript"]
    door -->|yellow| fuse{"It burns<br/>in 5 seconds"}
    manuscript -->|take it| good["Scroll recovered:<br/>5f0619 = 1"]
    fuse -->|take it in time| good
    fuse -->|too late| bad["Scroll destroyed:<br/>5f0619 = 2"]

    classDef played stroke:#1f6feb,stroke-width:3px
    class lucana,shanok,morassia,goon,temple,manuscript,good played
```

**The Romulan invasion and Frigis II**

```mermaid
flowchart TD
    war["War: Outpost 543<br/>calls for help"] --> relay{"Three warbirds<br/>turn away"}
    relay -->|"Let them go"| ayers
    relay -->|intercept| tyralak["Battle: Tyralak<br/>destroys his ship"]
    tyralak --> ayers{"The Ayers<br/>needs help"}
    ayers -->|battle won| report["Starfleet's report"]
    ayers -->|battle fled| kydra["Ky'Dra's Klingons"]
    kydra -.-> report
    war -->|too late| outpost["The outpost is destroyed"]
    outpost --> report
    report --> laraq["Frigis II: Laraq calls;<br/>battle with a warbird"]
    laraq --> crystal["Laraq gives a rod<br/>and a data crystal"]

    classDef played stroke:#1f6feb,stroke-width:3px
    class war,tyralak,report,laraq,crystal played
```

**From the Chodak invasion to the pulsar**

```mermaid
flowchart TD
    invasion{"Chodak dreadnought"} -->|evade or flee| alive["It flies on"]
    invasion -->|destroy it| dead["Starfleet hears<br/>that it is destroyed"]
    alive --> site["Horst III: the Chodak site"]
    dead --> site
    site -->|star chart| allanor{"Allanor"}
    site -->|time standard| pulsar{"The Gombara Pulsar"}
    allanor -->|surrender to the Chodak| captive["The team is taken along"]
    allanor -->|shoot at them| stunned["The team is stunned<br/>and taken along"]
    captive --> inside{"In the installation"}
    stunned --> inside
    inside -->|star chart read, or the<br/>schedule understood| success["Success: 5f0620 = 1"]
    inside -->|nothing found,<br/>or the lens is set off| failure["Failure: the story goes on<br/>with other words"]
    inside -->|the whole team hurt, or<br/>a Chodak leader killed| e2(["2: game over"])
    pulsar -->|find the place of its old light| found["The place of<br/>the Unity Device"]
    pulsar -->|"All right, Data": dive| e1(["1: game over"])
    success --> found

    classDef over fill:#8b1e1e,stroke:#5c1010,color:#ffffff
    classDef played stroke:#1f6feb,stroke-width:3px
    class e2 over
    class e1 over
    class alive,site,captive,stunned,success,found played
    style e1 stroke:#1f6feb,stroke-width:3px
```

**The Unity Device**

```mermaid
flowchart TD
    hail{"Brodnack's ship<br/>beside the device"} -->|fire first| e1(["1: game over"])
    hail -->|hold fire| bays["Picard beams down;<br/>Pentara and Brodnack too"]
    bays --> turns{"The forcefields and<br/>the test of turns"}
    turns -->|Picard is the victim| e10a(["10: game over"])
    turns -->|a leader is hurt<br/>too often| fewer["Pentara or<br/>Brodnack dies"]
    turns -->|solved in time| tower
    fewer --> tower{"The way to the tower"}
    tower -->|Picard goes alone| e10a
    tower -->|with a leader| panel{"The Guardian's panel:<br/>the Borg are coming"}
    panel -->|destroy their fleet| e10(["10: game over"])
    panel -->|wipe out their race| e10
    panel -->|switch it off| farewell{"Who is still alive?"}
    farewell -->|both leaders,<br/>or Brodnack| win(["3: the credits"])
    farewell -.->|only Pentara,<br/>or nobody| e10

    classDef over fill:#8b1e1e,stroke:#5c1010,color:#ffffff
    classDef won fill:#1e6b3a,stroke:#124726,color:#ffffff
    classDef played stroke:#1f6feb,stroke-width:3px
    class e10a over
    class e1,e10 over
    class win won
    class bays played
    style e1 stroke:#1f6feb,stroke-width:3px
    style e10 stroke:#1f6feb,stroke-width:3px
```

**At any time in space**

```mermaid
flowchart LR
    space{"In space"} -->|a battle is lost| e1(["1: game over"])
    space -->|surrender in a battle| e4(["4, shown as 1:<br/>game over"])
    space -->|in the nebula, fire first<br/>on a Ferengi| e6(["6: game over"])

    classDef over fill:#8b1e1e,stroke:#5c1010,color:#ffffff
    class e1,e4,e6 over
    style e4 stroke:#1f6feb,stroke-width:3px
    style e6 stroke:#1f6feb,stroke-width:3px
```

The log also has words for the endings 5, 7, 8 and 11 to 14, but nothing in the game leads to them (§2.5).

---

## 4. Outcomes at a glance

| Mission | Endings | Recorded in |
|---|---|---|
| Garidian scout | crew beamed aboard / scout destroyed / life pod / shuttle destroyed (code 9) | `5f0628`, `5f0629`, `5f060c`, `5f0607` |
| Mertens | good / medium / bad | `5f0613` = 1 / 2 / 3; `@5f,17` sit 18.5 / 18.3 / 18.1 |
| Morassia | finished | `t3b` ran (trigger 59 disabled); `@5f,17` sit 16.1 |
| Frigis I | scroll recovered / destroyed | `5f0619` = 1 / 2 |
| Romulan invasion | Ayers won / fled; outpost lost | `5f062d`, `5f0605` |
| Frigis II | done | `5f0602` = 1 |
| Horst III | time standard and/or star chart found | `5f0600`, `5f0601` |
| Chodak invasion | dreadnought destroyed or not | `5f0606`, `5f060d` |
| Allanor | success / failure / personnel lost (code 2) | `5f0620`, `5f0626`, `5f0627` |
| Pulsar | measured / dive (code 1) | `@5f,22` 4.6 enabled |
| Unity Device | win (code 3) / lost (code 10) / destroyed (code 1) | game ends |
| Any battle | surrender (4→1), first shot on neutrals (6, 7), Enterprise lost (1) | game ends |

---

## 5. Building tests from this

Each row of §3 is a test. A test needs three things:

1. **Set up.** Load a save, or write the state directly: flag states, the `enabled` bit of each trigger, conversation states, the Enterprise's universe position.
2. **Act.** Fire a trigger, move the ship into a proximity radius, USE an object, or pick conversation answers.
3. **Expect.** Check the flags, triggers, conversation states, beam target and spoken lines listed in this page.

A plan of tests, cheapest first (not implemented in this repository). They need no pictures, only the VM:

| # | Test | Set up | Act | Expect |
|---|---|---|---|---|
| T1 | Boot | new game | tick | `@8,4` said; triggers 3 and 16 off; 74 and 64 on |
| T2 | Orders menu | trigger 24 on | tick ≥ 1 s | `@5f,22` sit 5 runs; responses 4.3 and 4.17 offered |
| T3 | Mertens hail | Enterprise beyond r=10 of `-Origin` | tick | `@7,1` said; trigger 74 off |
| T4 | Mertens arrival | trigger 64 on; Enterprise at Daenub; `Major kludge = 0` | tick | `beam_world = 4`, `beam_screen = 1`; trigger 192 on |
| T5–T7 | Mertens endings | enable 133 / 132 / 131 | tick | `5f0613` = 1 / 2 / 3; triggers 65–70 off; `@5f,17` sit 18.5 / 18.3 / 18.1 enabled; `beam_world = 0` |
| T8 | Rom. invasion gate | `5f0619 = 0`; run t85, with `Scout escape type` 3 (the default) and then 1 | tick | 3: trigger 24 on, 27 and 160 off. 1: trigger 27 on, 24 and 160 off |
| T9 | Rom. invasion gate (both done) | `5f0613 = 1`, `5f0619 = 1`; run t85 | tick | triggers 24 and 160 on |
| T10 | Frigis I outcomes | USE `050511` / `050512`, fire 90 / 91 | run | `5f0619` = 1 / 2; reviewer 2; `@5f,17` sit 3.3 enabled |
| T11 | Frigis II beam target | `5f060a = 1`; trigger 88 on; at Shonoisho | tick | `beam_world = 8`; the transporter loads world 5 |
| T12 | Ending codes | run the screen-254 block of each object in the §2.5 table | run | the game ends with that entrance as its code; `@5f,34` sit 43 response code−1 (credits for 3 and 0x20, log 1 for 4); `102000` (0xFF) ends nothing |
| T13 | Morassia unarmed | trigger 53 on; at Zoo World | tick | phaser `007003` inactive; `beam_world = 3`, `beam_screen = 3` |
| T14 | Reviewer | set `5f062b = N`; USE it | run | exactly the `@5f,17` sit 3 response from the §2.2 table enabled |

Full playthroughs should then follow §3 in order, with one plan per ending.

---

## 6. Open questions

- ~~When the engine USEs `102000 'Enterprise'`~~: never; see §2.5.
- ~~The two 20 s countdowns~~: life support without power (`g_life_support_timer`: 20 s later the crew is dead, ending 1) and the crippled ship ([engineering.md](engineering.md) item 9) [dec].
- ~~SCREEN results without a screen or world~~: the bytes from +0x40 on change the present screen instead: whether the team may walk, whether the ship can be called (`g_away_can_call_ship`, the combadge), whether the room takes clicks at all (`awayteam_set_combadge_state`), and the time to the next advice [dec].
- The life-pod rescue (`@5f,20`, triggers 26–29) and the chase of the Mertens probe (`@5f,7` sits 16 and 17, trigger 14) are only summarised here.
- The away-mission puzzles are in [puzzles.md](puzzles.md), at the level of each world's puzzle chain.
