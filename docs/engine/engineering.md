# Engineering: the ship-systems simulation

Every ship in a battle, including the Enterprise, runs a small real-time simulation of its systems ("units"). It covers power distribution, charging, damage, decay and repair. The engineering screen (mode 9) is a view onto the Enterprise's copy, and combat reads the same numbers to decide what works. The code is in `engineer\` (`gl`, `mech`, `damage`, `audio`, `ai`, `units`), at 0x6a934–0x77fff.

## Ship and unit structures

`gl_070513` builds a ship's system block (0xf8 bytes, allocation tag "SHIP UNIT") [dec]:

| Offset | Field |
|---|---|
| +0x20 | Pointer to the unit array (0x9c bytes per unit) |
| +0x24 | Number of units: **35** for the Enterprise, **20** for every other ship |
| +0x28 … +0x44 | 8 hit-zone lists (see below) |
| +0x5c, +0x78, +0x90 | Damage-pending and power pools (see the tick below); +0x90 is the free power pool |

The units are copied from two templates in the data section: the Enterprise at `0x162a28` (35 entries) and the generic ship at `0x163f7c` (20 entries).

### Unit fields

| Offset | Field | Notes |
|---|---|---|
| +0x00 | name[32] | e.g. "Dorsal fore shield" |
| +0x20 | **type** | 1 phaser, 2 torpedo, 3 impulse, 4 warp, 5 fusion reactor, 6 M/AM reactor, 7 shield, 8 sensor, 9 tractor, 10 life support, 11 computer, 13 EPS grid / batteries |
| +0x28 | class 0 / 1 / 2 | Probably the repair or criticality class [inf] |
| +0x2c | index within its type | Shield 1–8 = facing, phaser 1–6 = mount |
| +0x30 | current power / charge | |
| +0x34 | target power | |
| +0x38 | maximum | |
| +0x3c | draw per recharge | |
| +0x40 | **recharge interval** in clock units | 0x48 = ¼ s, 0x91 = ½ s, **0x246 = 2 s (torpedo reload)**; the next tick is stored at +0x58 = now + interval |
| +0x48 / +0x4c | drain timer | |
| +0x5c | damage tick timer | |
| +0x60 | health % | |
| +0x64 | displayed health | Eases toward +0x94 for the gauges |
| +0x70 | 1 / 24 / 48 / 180 by type | Probably a repair-time scale [inf] |
| +0x88 / +0x8c | UI gauge pointers | |
| +0x90 | cap | |
| +0x98 | requested power | |

Not decoded yet: +0x44, +0x50, +0x54, +0x68, +0x6c, +0x78, +0x7c, +0x80, +0x84.

### The Enterprise's 35 units

Dumped from the template at `0x162a28` [data]. The fields shown are +0x2c (index), +0x30 (current), +0x38 (max) and +0x40 (recharge interval):

| # | Unit | Type | Idx | Cur | Max | Interval |
|---|---|---|---|---|---|---|
| 0 | Dorsal fore shield | shield | 1 | 600 | 800 | 72 |
| 1 | Ventral fore shield | shield | 3 | 600 | 800 | 72 |
| 2 | Nacelle port shield | shield | 6 | 200 | 400 | 72 |
| 3 | Lateral shield | shield | 8 | 100 | 200 | 72 |
| 4 | Nacelle starboard shield | shield | 5 | 200 | 400 | 72 |
| 5 | Engineering hull shield | shield | 7 | 200 | 400 | 72 |
| 6 | Dorsal aft shield | shield | 2 | 200 | 400 | 72 |
| 7 | Ventral aft shield | shield | 4 | 50 | 200 | 72 |
| 8 | Lateral sensor | sensor | 1 | 100 | 200 | 18 |
| 9 | Long range sensor | sensor | 2 | 300 | 500 | 9 |
| 10 | E. hull lateral sensor | sensor | 3 | 50 | 100 | 72 |
| 11 | Lower platform sensor | sensor | 4 | 50 | 100 | 72 |
| 12 | Aft lateral sensor | sensor | 5 | 50 | 100 | 72 |
| 13 | Dorsal phaser array | phaser | 2 | 30 | 90 | 72 |
| 14 | Ventral phaser array | phaser | 3 | 30 | 90 | 72 |
| 15 | Fore phaser array | phaser | 4 | 65 | 125 | 18 |
| 16 | Aft phaser array | phaser | 1 | 30 | 50 | 72 |
| 17 | Port phaser array | phaser | 6 | 30 | 50 | 108 |
| 18 | Starboard phaser array | phaser | 5 | 30 | 50 | 108 |
| 19 | Fore torpedo | torpedo | 7 | 2 | 10 | 582 |
| 20 | Aft torpedo | torpedo | 8 | 2 | 10 | 582 |
| 21 | Main tractor | tractor | 1 | 0 | 1000 | 18 |
| 22 | Fore tractor | tractor | 2 | 0 | 500 | 18 |
| 23 | Life support | life support | 3 | 250 | 250 | 145 |
| 24 | Engineering computer core | computer | 4 | 100 | 100 | 145 |
| 25 | Port computer core | computer | 5 | 100 | 100 | 145 |
| 26 | Starboard computer core | computer | 6 | 100 | 100 | 145 |
| 27 | Port warp engine | warp | 6 | 1000 | 1000 | 18 |
| 28 | Starboard warp engine | warp | 7 | 1000 | 1000 | 18 |
| 29 | Main impulse engine | impulse | 1 | 765 | 765 | 18 |
| 30 | Port impulse engine | impulse | 2 | 255 | 255 | 72 |
| 31 | Starboard impulse engine | impulse | 3 | 255 | 255 | 72 |
| 32 | EPS power grid | EPS | 8 | 1625 | 1625 | 72 |
| 33 | Fusion reactor | fusion | 4 | 20 | 25 | 145 |
| 34 | Matter/antimatter reactor | M/AM | 9 | 60 | 100 | 108 |

The generic 20-unit ship has six shields (fore, port, dorsal, aft, starboard, ventral, each 200–800), short- and long-range sensors, fore and aft phasers (90), fore and aft torpedoes (10), a tractor, life support, one computer core, warp and impulse engines, batteries (1625), and the fusion (25) and M/AM (100) reactors. The table comes from [`tools/re/ship_units.py`](../../tools/re/ship_units.py).

### Hit zones

`gl_070a96` builds 8 lists of unit indices, one per hull zone. A hit on a zone damages the units in its list. For the Enterprise [data]:

| Zone | Units |
|---|---|
| +0x28 | 22, 8, 13, 15, 19, 0, 25, 26, 32, 33, 34, 23 |
| +0x2c | 1, 21, 9, 14, 15, 19, 25, 26, 32, 33, 34, 23 |
| +0x30 | 2, 27, 17, 25, 24, 10 |
| +0x34 | 3, 8, 12, 16, 20, 32 |
| +0x38 | 4, 28, 18, 26, 24, 10 |
| +0x3c | 5, 10, 11, 12, 21, 24, 33, 34, 23 |
| +0x40 | 8, 29, 30, 31, 13, 16, 20, 25, 26, 32, 33, 34, 23 |
| +0x44 | 7, 9, 20, 16, 25, 26, 32, 33, 34, 23 |

Zone *n* is the area behind shield unit *n*. For example, the +0x30 zone, behind the port nacelle shield (unit 2), holds the port warp engine (27) and the port phasers (17). Zone +0x40 starts with unit 8 where shield 6 would be expected; that is how the binary has it. Deep systems (cores, reactors, EPS, life support) appear in most zones. Other ships use a different set of lists, in the else branch of `gl_070a96`.

## The simulation tick

`gl_0727c6(ship)` runs every frame for every live ship [dec]:

1. **Power transfer** (`gl_073afc`). Each unit moves 1–5 power per tick between the ship's free pool (+0x90) and itself, toward its target power. When a non-player ship's unit reaches health 0, its target becomes its maximum.
2. **Damage decay** (`gl_073452`). While the ship's pending-damage values (+0x90 / +0x5c / +0x78) are above 0, then once per second (0x123) a unit loses 1–5 health and the pending pool drains.
3. **Totals** per unit type, used by the readouts and by combat.
4. **Hull warnings** (player only): voice cues `audio_075383(0x5c / 0x5d / 0x5e)` at about 50 %, 25 % and 2 % hull.
5. **Life support** (unit 23, ship +0xe34): when it drops below 1, a **20 s** (0x16bc) countdown starts. If it runs out, the game is over (`0x210ae8 = 0x1fe`), with voice 0x5f.
6. **Pause:** in engineering mode (`0x167744 == 9`) with the pause flag set, the simulation stops and "Time Paused" blinks every ¼ s (0x48).
7. **Reports:** every 5 s (0x5af), `audio_075d5e` / `audio_075adc` run the AI and the status reports.
8. **Reactor stability** (`gl_072df2`, every 145 units ≈ ½ s per reactor) [dec, data 0xf8559–0xf85dd]. Each reactor has a stability counter (0–95) at unit `+0x78`: M/AM (unit 34; other ships 19), then fusion (unit 33; other ships 18).
   - Load is `+0x30 / +0x38` (output / maximum). Above 0.95 it becomes `(load − 0.95) × k + 1`, with k = 8 for M/AM and 16 for fusion.
   - If load ≤ counter/100, the reactor recovers. When load × 2 < counter/100, the free pool (+0x90) is over 25 and the unit's timer has passed, the counter goes up by 1 (at most 95). The next step is 0x110d units (≈ 15 s) later.
   - Otherwise it degrades. The first time, the ship's +0x6c / +0x88 flag goes from 100 to 99 and gives a 5 s grace. After that, the counter goes down by 1 every `0x5af − (100 − counter) × 4` units for M/AM (faster as it falls), and every 0x5af less a computed amount for fusion.
   - On the player's ship each decrease below 0x33 calls `gl_07435b(reactor, level, counter)`. Counters 3, 5–6, 9–11, 14–16, 19–21 and 29–31 play warning voices (`audio_075383` 0x47 with 0x48–0x4e). **At counter 1 the core breaches: the game is over (`0x210ae8 = 0x1fe`, `0x210df8 = 1`)**, which is ending code 1. The level argument picks the bridge-light cues (`gl_075090` 0x63–0x6b).
   - This replaces the old note of an untraced "20 s countdown" in `gl_07435b`: there is no timer, only the counter.
   - **Output** [asm 0x72efa-0x72f15, 0x730f0-0x7310b]: each tick the reactor's output (ship `+0x5c` M/AM, `+0x78` fusion) is effective load × **25** (M/AM, 0xf8585) or × **100** (fusion, 0xf85c5) × counter/100 × min(elapsed s, 1). Between ticks it is 0. Every frame the free pool `+0x90` gains (M/AM + fusion) >> 1, capped at the EPS unit's maximum × health, and the EPS unit's `+0x30` mirrors the pool. The output level passed to `gl_07435b` is load × counter/100 × 100.
   - Counter cues: 1 → 0x6b `breach.mac`, 0x47, 0x4e; 3 → 0x47, 0x4d; 5–6 → 0x4c; 9–11 → 0x48; 14–16 → 0x4b; 19–21 → 0x49; 29–31 → 0x4a (fusion only), each after 0x6b and 0x47. Level cues: 48–52 → 0x63 (fusion) / 0x67 (M/AM); 11–13 → 0x65 / 0x69; ≤ 0 → 0x66 / 0x6a. A third range (`level < 0x17 and level > 0x1b`) can never hold. The cues are `fe09xxxx.vac` / `cm_24x.vac` in the sound table 0x164c4c (`tools/classic_data.py` → `combat.json` `cues`, `cue_delay`).
   - **Sound table** (`gl_075090`) [dec]: 20-byte records `{kind, name, alt name, next allowed, extra delay}`. A cue plays only when the clock has passed `next allowed`. It then sets `next allowed` to now + 0x5af + the extra delay, so the same cue repeats at most every 5 s (cm_24x: +10 s).
   - In the remake: `ShipSystems._reactors` / `_reactor_warning` (stability in `unit.stability`, `ship.breach`). Engineering and Tactical play `ShipSystems.take_cues` through `SpaceBattle.cue`. A breach or an explosion ends the game with code 1. The Engineering efficiency row shows `unit.stability`. Tested by `space_combat_test` (an overloaded M/AM breaches after about 7 minutes).
9. **Crippled-ship check** (`audio_075d5e`, in the 5 s report) [asm 0x75ff8–0x7605f]. Its inputs are the shields (units 0–7, `damage_06fb43`), power (units 32–34, `damage_06fc4f`), weapons (13–18, `damage_06fce9`) and engines (27–31, `damage_06fdcb`).
   - Shields below 10 % and power below 5 % (with the second power figure, `+0xf0`, below 5) arm a timer at the 3D object's `+0x7d4`.
   - If the timer is unset or not yet due, it is set to now + 20 s (0x16bc). If it is already past due, the ship explodes (`fx_07b1c7`); with no 3D object, the game is over with 0x1fe.
   - The timer is never cleared, so a ship that stays crippled keeps pushing it forward. Only a ship that is crippled again more than 20 s after the last check blows up at once.
   - Power % gets +35 (at most 100) while the EPS, fusion and M/AM charges are all above 20 [asm 0x75ec6-0x75f29]. The check runs only when shields are below 10 [asm 0x75fd1].
   - In the remake: `ShipSystems._crippled_check` every 5 s; `ship.explode` destroys the ship in Tactical and ends the game in Engineering. The `+0xf0` figure (ship `+0xc0` block, `+0x30`) is not identified; the free pool stands in for it [inf].

## Reading the simulation

Other parts of the game ask the simulation what works [dec]:

- `damage_06ef23(ship, type)`: average health of all units of one type, e.g. "how good are my shields".
- `damage_06f508`: the best computer-core health (units 24–26). **The holodeck (save/load) needs at least 0x50 (80 %).** Otherwise it plays `fe090098.vac` and refuses.
- `damage_06f223`: propulsion capability:
  ```
  warp    = avg(health 27, 28) × (health 34 [M/AM] × 1.375) / 100
  impulse = max(health 29, 30, 31) × (health 33 [fusion] × 1.375) / 100
  result  = (impulse / 2 + warp × 3.5) / 4
  ```
  "Warp engage failed. Combined reactor output inadequate." comes from this check.

UI strings from this module: `%3.4f minutes to repair`, `100% OPERATIONAL`, `Shield %s holding at %4.2f`, `Shield %s penetrated.`, `Unit %s damaged`, `Photon penetration of deck %d.`, `Warp reactor down`, `Fusion reactor down`.

## Alert levels

`level0.dat` … `level4.dat` each hold 35 u32 values, one per Enterprise unit, in the order above [data, discully `Data.alert`]. Changing the alert level loads that file's values as the units' power settings. The current alert level is saved in the enterprise save block ([save-games.md](save-games.md#the-enterprise-block)).

## Engineering screen assets

`eng00a.pic` (background), `eng01b.mrg` (gauges and buttons), `ENGAMB.RAC` (ambient loop), `spc00a.pic`.

There are two copies of `eng00a.pic`. The one in `STTNG/` has German labels baked in ("MASCHINENRAUM", "ENERGIE", "BRÜCKE"). The English copy is `ENG00A.PIC` in the CD root, and that is the one the English game shows [data, DOSBox `eng1`]. `tools/classic_data.py` prefers a CD-root file of the same name and size.

## The engineering screen (mech.cpp)

`mech_06ad1a` runs the screen. `mech_06bc86` loads `eng01b.mrg` and points the screen at seven tables in the data segment. `mech_06c603` then builds a widget list for each of the five pages [dec]. Every page switch clears (254,27)-(635,357) and (245,20)-(248,196) to colour 0 (`win_03287c`) and redraws the widgets (`win_031144`). So the labels, row frames and gauges on every page, Power included, are drawn, not taken from the picture.

### Frames in eng01b.mrg [data]

| Frames | Use |
|---|---|
| 0 / 1 | red (repair) / yellow (power) gauge, 119×16 |
| 3 / 4 | DELEGATE panel, normal / pressed, at (358,389) |
| 11 / 12 | ON / OFF, at (368,423) |
| 10, 7 / 9, 5 | BRIDGE at (490,390) / TACTICAL at (490,424), normal and pressed |
| 8, 6 / 38, 39 | HAIL buttons / disabled HAIL and BRIDGE (not shown on the screens checked) |
| 13–17 / 18–22 | tabs OTHER…POWER: selected / unselected. Tab *i* (0 = Power) uses 17−*i* / 22−*i* at (139, 20/54/89/124/159) |
| 25–34 | ship diagrams: Power 27, 28; Weapons 33, 34; Shields 31, 32; Sensors 29, 30; Other 25, 26, at (15,34) and (15,195) |
| 35 / 36 | fusion reactors (448,241) / M/AM reactor (259,241), Power page only |
| 37 | torpedo slots, 101×19 |
| 40 | unit-info box at (5,393) |

### Tables [data]

| Address | Records | Content |
|---|---|---|
| 0x162084 | 3 × 0x40 | buttons: rect at +0x20, frames at +0x38 / +0x3c |
| 0x162144 | 1 | delegate: hit rect (358,389)-(448,459), switch at (368,423) |
| 0x1627b4 | 5 × 0x40 | tabs: frame position at +0x10, hit rect at +0x28 |
| 0x1621ac | 59 × 0x14 | labels: x1, y1, x2, y2, text. Drawn in font 2 at (x1+1, y1+2) |
| 0x1628f4 | 38 × 8 | row frames: inclusive rectangles in colour 0x84 |
| 0x161364 | 70 × 0x30 | gauges: +0 target, +4 current (both 0–100), +0x10 x, +0x14 y, +0x18 flags, +0x28 frame, +0x2c unit |
| 0x162648 | 13 × 0x1c | images (the frames above) |

Pages (`mech_06c603` arguments) as inclusive ranges of labels / frames / gauges: Power 0x2d–0x3a / 0x1c–0x25 / 0x36–0x45; Weapons 0x14–0x22 / 0xd–0x15 / 0x1a–0x29; Shields 0–0xb / 0–7 / 0–0xf; Sensors 0xc–0x13 / 8–0xc / 0x10–0x19; Other 0x23–0x2c / 0x16–0x1b / 0x2a–0x35.

Gauge 2*i* is a repair gauge and 2*i*+1 a power gauge, both for unit *i*. The first eight pairs are the shields in the unit order (0,6,1,7,2,4,5,3) from 0x164bac (`damage_070220`) [dec].

Gauge flags [dec]:
- 0x10: repair (red).
- 0x20: power (yellow).
- 0x1000: torpedo slots (`win_031e3a`).
- 0x200: adds the reactor-efficiency row under the gauge (unit +0x78, at most 0x5f).
- 0x800: read-only (EPS).
- Low nibble non-zero: the player can drag the gauge.

### Drawing a gauge (win_03228c) [dec]

- Blue edge: columns x−4 and x−3, rows y..y+15, colour 0xad.
- The gauge frame is drawn at (x,y). The unfilled part is then painted over in grey (0x84), in 5-pixel segments every 6 pixels: 20 segments for 0–100.
- When current is 0, columns x−2 and x−1 are blacked out.
- Target bracket: u = x + target·1.19. Rows y..y+6 from x−2 to u are filled with 0xad, row y+6 up to u−5 with 0xa9, and a 4-pixel slant at the end. Then a column at u, rows y..y+10, in colour 0xae.

### Total Power panel (gl_07205a) [dec]

The panel spans (148,238)-(238,356). Each column is drawn with every other row filled, up from y=0x163, with its value printed in font 0 above it:
- Blue (0x9d–0xb1, colour 0xd): power requested, the sum of target − charge.
- Red (0xb4–0xcf, colour 0x10): free power in the EPS grid.
- Green (0xd2–0xe6, colour 0x23): power in use.

Measured against DOSBox, the red column's height is value/16.25 rows. The green column's scale is [inf].

### Unit info (mech_06d22c) [dec]

Hovering over a gauge prints its unit's details in font 0:
- The name at (100,0x18d), colour 0xad.
- Max and current charge ÷ 1.334, as "%3.2f MW".
- Charge time = max · interval / 291, and discharge time = max · (+0x44) / 291, as "%3.3f sec".
- For torpedoes, the counts "torps" and "loaded" replace the charges.
- Status at (100,0x1d3): "100% OPERATIONAL" in colour 0xa3, or "%3.4f minutes to repair" (damage ÷ 60) in colour 0xff.

### Dragging and palette effects

- Dragging a gauge (`gl_072440`) maps x−bar.x over 119 pixels to 0–100. Torpedo gauges use 10-pixel slots.
- Ship diagrams: palette entries 1–12 hold the colour for each unit's mount on the page's diagram. They are green (palette 0x23) for undamaged units and red (palette 0x10) for damaged ones (`gl_071c37`). The hovered unit's entry blinks to grey (`gl_071d68`).
- Colour cycles: palette ranges 0x77→0x7f, 0x72→0x68 and 0x48→0x52 rotate every 0x12 clock units (`gl_071b26`).
- While time is paused, "Time Paused" blinks in a box at (0x94,0xe6)-(0xed,0xf4).

## Reproducing

```bash
python tools/re/ship_units.py build/re/flat.bin
```

`flat.bin` comes from `tools/re/le_loader.py` (see [`sttng_ovl_internals.md` §4](../sttng_ovl_internals.md#4-reproducing)). The script prints every non-zero field of each unit record, and the zone lists transcribed from `gl_070a96`.


## Decompiler note: `lib3d_0b6dca` is a truncation, not a random call [asm]
`0xb6dca` sets the x87 control word's rounding mode to *chop* and executes `frndint`: it is Watcom's float-to-int truncation. In the decompile, `(int)ROUND(fVar)` after `lib3d_0b6dca()` therefore truncates the float expression computed just before it; there is no randomness in these functions. In `gl_073afc` (unit power transfer) [asm 0x73dc7-0x73deb] the charge step is
`step = trunc((now - unit.next_tick(+0x58)) / unit.interval(+0x40) + 0.5) + 1`, capped at 5, where `0.5` is the double at `0xf862d`; the drain rate divides an elapsed time by the double `291.3` at `0xf8625` (0x123 clock units = 1 s). This unblocks a faithful port of the tick; the remaining unknowns are the ship fields listed under "Not decoded yet".


## Correction: unit `+0x60` is damage, not health [dec]
`gl_0708ba` initialises `+0x60` to 0 and `gl_073afc` runs its charge logic only while `+0x60 < 1`; `gl_073452` (damage decay) reduces `+0x60` by 1-5 per second, clamps it to `[0, +0x70]` and never lets `+0x64` (displayed) exceed it. So a unit with `+0x60 == 0` is fully working; the earlier "health %" label in the field table above is inverted or means "remaining damage budget" and should be re-checked before the simulation is trusted. `gl_071eb4` (ship init) only clears the drain timers (`+0x48/+0x4c`) and fills the 3 reactor/battery counters; it sets no health or power.

TrekSDL ports the power-transfer step (`TrekSDL/src/ship/sim.c`, `tests/ship_sim_test.c`): charge toward target from the free pool, drain, battery return, request clamp. Not ported: damage decay, totals, reactor stability, life support, the crippled-ship check, pause and the reports.

## Per-frame tick order (`gl_0727c6`) and `gl_073452` [dec]
Read this session, not yet ported to `TrekSDL/src/ship/sim.c`:
- Per unit (stride 0x9c): add `+0x70`/`+0x60` into ship `+0xe0`/`+0xdc` and `+0x38`/`+0x30` into `+0xe8`/`+0xe4`; then the type handler (`gl_07382e` for type 2 below 5, `gl_073f02` for types 5-6, `gl_073afc` otherwise, none for 0xd); then `gl_073452` for every unit.
- `gl_073452`: when unit `+0x94` (target) differs from `+0x60`, `+0x64` steps by 1 towards it, clamped to 0..`+0x70`; `+0x64` is then clamped to `+0x60` and `+0x60` to `+0x70`. For non-player ships `+0x64 = +0x60`. Every 0x123 units (`+0x5c`), if `+0x64 > 0` and the ship has power in `+0x90`, `+0x5c` or `+0x78`, a step of `trunc(...)+1` (max 5) is subtracted from `+0x64`, `+0x60` and the first non-zero of those three ship pools. The ship total `+0xbc`/`+0xb8` accumulates `+0x64`.
- NOTE: this treats `+0x60` as a quantity that is capped by `+0x70` (max), which conflicts with the "+0x60 is damage" reading above; resolve before porting.

## `gl_072df2` reactor stability: constants read [data]
Floats at 0xf8559/0xf8599 = 145.0 (f32, the tick spacing in clock units); 0xf8565/0xf85a5 = 100.0 (f64); 0xf856d/0xf85ad = 0.95; 0xf8575/0xf85b5 = -0.95; 0xf857d = 8.0 and 0xf85bd = 16.0 (f64, the two halves differ); 0xf858d/0xf85dd = 2.0 (f32).
Per half (units 0x22 then 0x21 for the player, 0x13/0x12 otherwise): ratio = unit.power/unit.max; if ratio >= 0.95 then ratio = (ratio-0.95)*8(or 16)+1. Stability unit+0x78 (0..0x5f) / 100 is compared with it: below -> +1 (cooldown 0x110d, needs pool > 0x19); above -> -1 (cooldown 0x5af, with a 100->99 first step) and a warning via `gl_07435b`.
Not portable yet: the results the decompiler lost behind `lib3d_0b6dca` (extraout_ST0: stores into ship +0x5c/+0x78 and the cap for a damaged grid) have to be recovered from the assembly.

## `gl_072df2` fully read from the disassembly [asm]
`lib3d_0b6dca` returns its argument (the ship+0x58 block), so the decompiled `*(iVar+4)=ROUND(...)` lines are `fistp` stores into the ship: half A (unit 0x22, type 6) writes ship+0x5c = round(r*25*stab/100*dt), half B (unit 0x21, type 5) writes ship+0x78 = round(r*100*stab/100*dt), with dt = min((now - ship.+0x64/+0x80)/291.3, 1) and r = power/max, r = (r-0.95)*8 (A) or *16 (B) + 1 above 0.95. Both are zeroed when under 145 units since the last tick. Down-step cooldown: A `0x5af - (100-stab)*4`... sign as in the code; B `0x5af - (100-stab)*10`. The EPS grid (unit 0x20, type 0xd, template power 1625) is capped at max, or (dmgmax-damage)/dmgmax*max when damaged. Template stability (+0x78) is 95 for units 0x21/0x22 and 40 for most others. Ported: `sim_reactor_step`. Type 0xd units get no charge step.

## Engineering-active flag [dec]
`mech_06a934` (0x6a934, creates the EngEnv object) and `mech_06abeb` (0x6abeb, the mode-9 entry) set `EngEnv+0xac` = 1 when the difficulty (`DAT_0018955c`) is 0 or 1 and 0 when it is 2. The unit steps (`gl_073afc/07382e/073f02/073452`) only change a player-ship unit's request/target when this flag is set, so at difficulty 2 the player's units are not user-driven. TrekSDL: `simp->engineering_active = (g_difficulty != 2)`. `mech_06abeb` order: `mech_06aa52` (load eng00a.pic, `damage_070220`), `mech_06b93d`, `anim_07a2cc`, `audio_0756a4`, AI (`ai_07865d`/`ai_0785e7`), `mech_06ad1a` (the screen loop), `mech_06aa01` ("ENGINEERING REDUCED", `damage_070430`).

## `mech_06ad1a` screen loop (0x6ad1a) [dec]
Starts the ambient loop `ENGAMB.RAC` (channel 0, volume 8). Per frame: the ship's `gl_07205a(+0x58)` and `gl_0727c6` (the unit tick above), widgets redrawn by `gl_0733b0`; on page 1 the text from the format at 0xf7926 with the ship's `+0xa0` (free power slots) is drawn at (0x15e,0x150)-(0x1a4,0x15e). Widgets are 0x54-byte records in pages of `{count, ptr}` at `EngEnv+0x34+page*0x10`: kind 4 = select a unit (`gl_072440`), kind 5 = change page (`util_0288ff`), kind 1 = BRIDGE (index 0, exits with mode 0) and TACTICAL (index 1: `tactics_080e90`, or the `spc00a.pic` space screen when `DAT_00210df4&4`; returns to `eng00a.pic` + ENGAMB), kind 7 index 3 = the DELEGATE toggle (`mech_06bbe0`, `ai_0771a6(9, flag)`). Esc opens the admin menu (`menu_0978e4`). A countdown `DAT_00210d8c` (set elsewhere) announces voices 0x58/0x57/0x59 at 15/10/5 seconds left and ends the game (0x1fe) at zero. Not ported: the widget pages and their callbacks.

## Widget construction `mech_06bc86` (0x6bc86) [dec]
Loads `eng01b.mrg` (EngEnv+0x84, via `mech_06cff5`), points the EngEnv tables at static data: `+0xc8` -> 0x162144, `+0xc4` -> 0x162084, `+0xbc` -> 0x1621ac, `+0xc0` -> 0x161364 (0x46 records of 0x30 bytes; flag bits 0x20/0x10 at +0x18 and 0x10 at +0x19 pick which mrg image they use), `+0xb8` -> 0x1628f4, `+0xb4` -> 0x1627b4, `+0xb0` -> 0x162648. Five widget pages `{count, array}` at EngEnv+0x34+page*0x10 with counts 0x36, 0x34, 0x30, 0x23, 0x28 (each widget 0x54 bytes, allocated as "Screen" and initialised by `util_028834`); `mech_06c603(page, a, b, ...)` then fills the pages. The `eng01b.mrg` image numbers are copied into those static tables at fixed offsets (the long list of `+0x84 -> +0x..` copies). Next step for a faithful screen: dump the five pages' widget records (rects, kind at +0x1c, callbacks at +0x34..+0x40) from the heap-building code `mech_06c603` and the static tables.

## Real layout (seen in a TrekSDL screenshot of `eng00a.pic`) [data/obs]
`eng00a.pic` is page 0 of five: its tab column reads POWER (selected) / WEAPONS / SHIELDS / SENSORS / OTHER, i.e. page order = the `mech_06c603` call order (page 0 labels g45-58, page 1 g20-34, page 2 g0-11, page 3 g12-19, page 4 g35-44 of the 59-record table at 0x1621ac, extracted to `TrekSDL/src/ship/layout.c` by `tools/re/gen_eng_layout.py`). The text and gauge frames are baked into the picture; the label table gives each row's y (x 260 label, 370 Repair gauge, 506 Power gauge). Tab rects (0x1627b4+0x28): x 139-239, y 20-48, 54-82, 89-117, 124-152, 159-187. Pages 1-4 come from `eng01b.mrg` images. TrekSDL now draws page 0's power fills over the baked frames from the live simulation; the other pages, the repair/reactor gauges and the lower-left readout are not drawn.

## `eng01b.mrg` contents [obs]
41 images, no page backgrounds: 0-1 119x16, 2 11x21, 3-4 86x71, 5-10 121x34/36 (buttons), 11-12 63x24, 13-22 114x34, 23 119x17, 24 119x9, 25-34 103x135 (ten frames of a tall gauge/animation), 35 55x112, 36 56x113, 37 101x19, 38-39 121x34, 40 239x87. Pages 1-4 are therefore built from these pieces over a backdrop that is not `eng00a.pic` (candidates in the data directory: `engine.spr`, `engines.img`, `engineb.img`; not yet opened).

Data files [obs, Mac data dir]: `engines.img` (1536 B) and `engineb.img` (2560 B) are tiny GIF87a images (23x37 header for `engines.img`), not page backdrops; `engine.spr` (137 815 B) is the only large candidate for pages 1-4 and is what `sprite` code in `mech_06b9c3`/`mech_06bbe0` should be checked against next. (Only `engine.spr`, `eng00a.pic`, `eng01b.mrg` are referenced by name in the OVL strings.)

`engine.spr` [obs]: 13 images, 0-1 are 256x342 (the two ship-view panels on the left of the screen, saucer and secondary hull) and 2-12 are eleven 243x141 frames (the reactor/animation panels at the bottom of page 0). It holds no page backdrops either, so pages 1-4 are composed from `eng01b.mrg` pieces plus text from the label table (g0-g44) drawn by code over a cleared page area; the page-clear and per-page composition live in `mech_06b9c3` / `mech_06bbe0` and are the next functions to read.

## `gl_072440` power-slider drag (0x72440) [dec, partial]
Called for widget kind 4 (a unit's Power or Repair gauge) while the mouse button is held (`DAT_00158394` = button down, `DAT_00158384` = mouse x). `local_1c` = the power available to take: for the EPS grid unit (0x20 / 0x11) it is the reactor outputs `ship+0x78 + ship+0x5c`, otherwise `ship+0x90 - ship+0xb8` (pool minus current draw). The pointer's distance from the gauge's left edge (`widget+0x10`) is mapped to a 0-100 level (`local_24`: 10 when more than 100 px away on a 0x1000-flag gauge, 0 when at/below the edge, else a float scaling hidden behind `lib3d_0b6dca`), capped by `widget+4`; the result is written to `widget+0` and then to the unit's request, limited by the available power. Not yet ported: the float scaling (read the `fistp` operand constants from the disassembly) and the Repair-gauge variant (flag 0x10 vs 0x1000).

## `gl_07205a` Total Power meter (0x7205a) [dec, partial]
Called every frame with `ship+0x58`. When any of `DAT_00164bd0/d4/d8` differs from `block+0x60` (= ship+0xb8, the summed draw), `block+0x38` (= ship+0x90, the pool) or `block+0x64` (= ship+0xbc), it clears the meter rectangle (0x94,0xee)-(0xee,0x164) and redraws three coloured columns: column 1 (colour 0xd) = draw (`+0x60`, capped 0x960 and scaled by a float to a pixel height, text at (0xa0, 0x159-h)), column 2 (colour 0x10) = pool minus draw (`+0x38 - +0x60`, capped 0x960, text at (0xb8, ...)), column 3 (colour 0x23) = `+0x64`. Bars are drawn as 0xb1-wide / 0xcf-wide strips at every second pixel row from the bottom (y 0x163). Not yet ported; the request field (`unit+0x98`) writer is still unlocated: the gauge drag writes `unit+0x34` directly, and `gl_073afc/07382e` steer `+0x34` towards `+0x98`.

Total Power meter constants [data]: 1.334 (value divisor for the printed number), 2400.0 (columns 1 and 2: height = min(v, 0x960)/2400*100), 10380.0 (column 3: v/10380*100); strips are `win_035106(y, x1, x2, colour)` horizontal lines on odd rows k < 100 at y = 0x163-k; columns x 0x9d-0xb1 (colour 0xd), 0xb4-0xcf (0x10), 0xd2-0xe6 (0x23); number printed at (x, 0x159-h). Ported in `engineering_screen()` (screenshot-checked: red/green columns draw over the baked panel). Which ship fields feed the columns in TrekSDL (`sum_deficit`, `pool - sum_deficit`, `sum_power`) is not yet matched to the original's `+0xb8/+0x90/+0xbc` accounting.

## Ship-diagram colouring `gl_071c37` / `gl_071d68` [dec]
The two ship outlines on the left of the screen are drawn by palette: each unit owns a palette slot (`DAT_0020f6e8 + 3*slot`, slots 1..12, stored in the unit at `+0x2c`). `gl_071c37` (every frame) copies palette entry 0x23 into the unit's slot when the unit's damage (`+0x60`) is < 1 and entry 0x10 otherwise, for every kind-4 widget with the repair-gauge flag (0x10 at widget `+0x18`) - so a damaged unit's region of the diagram changes colour. `gl_071d68(slot, on)` is the hover/selection highlight: it saves the slot's RGB in `DAT_00210b34..36` and blanks it to 0x20 (or restores it) so the selected unit's region flashes; the half-second toggle is the `local_30`/`local_38` timer in `mech_06ad1a` (0x24 units). TrekSDL needs the diagram's per-region palette indices from `eng00a.pic`/`engine.spr` to do this; not done.

`eng00a.pic` diagram pixels [obs]: in the left column (x<140, y 40-360) the palette indices used are 0 (background), 132 (outline), 175/173/128, 35 (0x23, ~425 px: the green "working" outline), 16 (0x10, ~50 px) and eleven indices 72-82 (0x48-0x52, ~150 px each) which are the per-unit regions (`mech_06ad1a` calls `gl_071b26(0x48,0x52)`, `(0x72,0x68)` and `(0x77,0x7f)` each 0x12 units: palette-range cycling for the highlight). TrekSDL shows the picture's static colours; the per-frame palette writes (`gl_071a4c`) are the missing step.
