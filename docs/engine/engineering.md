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

## Reproducing

```bash
python tools/re/ship_units.py build/re/flat.bin
```

`flat.bin` comes from `tools/re/le_loader.py` (see [`sttng_ovl_internals.md` §4](../sttng_ovl_internals.md#4-reproducing)). The script prints every non-zero field of each unit record, and the zone lists transcribed from `gl_070a96`.
