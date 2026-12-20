# The galaxy (astrogation) and the ship's computer

Two databases sit beside the adventure logic. **Astrogation** is the starmap: sectors, star systems, planets, stations and special bodies, plus the Enterprise's position and journey. The **computer library** is the encyclopedia the player browses on the bridge; tricorder readings and story events unlock entries in it.

The byte layouts are in discully's [`vendor/afinalunity/ASTRO.md`](../../vendor/afinalunity/ASTRO.md) and `AFU/Astro*.py`, `AFU/Computer.py`. This page adds how the engine ties them to the script VM.

## Astrogation

### Data

| File | Contents |
|---|---|
| `astro.db` | 512 SECTORs (36 bytes), 2860 SYSTEMs (68 bytes), BODY records (40 bytes), STATIONs (36 bytes), then strings. String fields are offsets from 0x3e3e0, or -1. |
| `astromap.db` | The same data regrouped per sector: 512 offsets, then for each sector its SECTOR, SYSTEMs, BODYs and STATIONs |
| `sector.ast` | Sector names |
| `ast_stat.dat` | Initial astrogation state (`AstroState.readAstroState`): journey start time, total and progress, moving flag, speed, then current / origin / destination / previous / selected locations as `{sector, system, planet, moon, station, body}` indices |
| `astropnl.ast` | Panel background |

Planets, moons and asteroid belts are **not stored**. They are generated at run time from each system's `random_seed`, star class and scale. discully's `AFU/AstroGen.py` reproduces the generator, and `afu_astro.py` dumps its output. A new engine must use the same generator, or the scripted planets (whose ids the story uses) will not line up.

Sector alignment: 0 Federation, 1 Romulan, 2 Neutral Zone, 3 Z'Tarnis Nebula, 4 non-aligned. Object type codes: 32 system, 33 planet, 34 moon, 65 ion storm, 66 quasaroid, 68 black hole, 69 subspace vortex, 72/73 special (Unity device, alien device, Ruinore, USS Ayers, Singelea), 128 deep space station, 129 comm relay, 130 buoy, 131 starbase, 132 outpost.

### How it connects to the VM

- **Universe positions.** Every VM object has universe x, y, z (header +0x10). The Enterprise is object `0x5f0100`, and its universe position *is* the ship's position.
- **Laying in a course.** An ALTER result on `0x5f0100` with a universe position sets the destination. The player then engages from the starmap.
- **Arriving.** PROXIMITY triggers compare universe positions ([script-vm.md § Triggers](script-vm.md#6-triggers)). Arriving at a story location is detected that way: a trigger fires the USE list of a beam-down or hail object.
- **Special bodies.** BODY records carry a zone radius in light years and an encounter function pointer, filled in at run time. Entering the zone calls the function.
- **Dynamic triggers.** The starmap code (`astro\univrtns`) creates triggers at run time that carry a callback at payload +0x2c. They are saved whole in the save game.
- **Forced battles.** The starmap can start a battle itself: `astro_04fe29` sets combat screen 0x50 ([space-combat.md](space-combat.md)).
- **Journey time.** The journey time is measured on the game clock, so it is paused in menus like everything else.

The save game's "aststat" block holds the current astro state, and the "travel history" block holds the log of visited destinations ([save-games.md](save-games.md)).

### In the Godot engine

Open Astrogation from the Conn hotspot or press **A** on the bridge. The classic panel uses `ASTROPNL.AST` and
`ASTRO.MRG` for the navigation block, sector and system views. Use **Course → Set Dest → Engage** to fly a
selected course. An ALTER or a linked computer entry lays in the destination automatically. GENERAL action 2
reveals the chart entry selected by the table at `0x15a178` [data].

`tools/classic_data.py --only astro` runs AFU's seed algorithm during asset export and packages the resulting
orbits and location indices with the initial state. Both presentations use that chart. The VM advances the
Enterprise on the game clock, with the remaster's shortened warp times. Saves carry the active course,
progress, indexed locations, discoveries, pending zone callbacks and travel history. Hazard callbacks use the
original warning cues and apply system effects for black holes and subspace vortices. Starbase arrival selects
screen `0x50` and enables the docking trigger `t08` [dec `astro_04fe29`].

**Generator verification status.** The generator lives in `astro\universe.cpp` (`universe_05c20f`...`05e8xx`). Checked against the binary so far:
- `rand()` is `0xb1b57` (`seed = seed * 0x41c64e6d + 0x3039; return (seed >> 16) & 0x7fff`, seed at `*(0x1687f4)`), `srand` is `0xb1b79` [asm].
- `_random(n)` is `diff_0afc1c`: `((rand() & 0xff) * (u16)n + 0x80) >> 8` [asm].
- The binary-star routine `universe_05cc31` matches `AstroGen._systemGetBinaryStar` line for line; the magnitude table is at `0x160574` [dec, data].
- The orbit table `{4,7,10,16,28,52,100,196,388,772,1540}` (u16) is at `0x16053a`, used at `0x5db33` [data].
- The planet count `fractal_05ba01` @0x5ba01 matches `_systemSetNPlanets` [dec]; the C port agrees with the reference for all 2860 systems. The reference sets flag STATION (4) / STARBASE (8) on systems that own a station when loading `astro.db`; TrekSDL does the same, but the original loader has not been read [inf].
- `universe_05bada` (the system's planet setup: asteroid roll `0x45`, inhabited pass, story-planet bit `1 << (i+5)`) has the same structure as `_systemSetPlanets` [dec].
- Planet init `universe_05cf55`, class tree `universe_05d355`, class budget `05d78f`, moon orbit `05dbac`, moon class `05dee1`, inhabited roll `05dcce`, star value `05e73d` all read from the decompile and ported (`astro_generate` in `TrekSDL/src/astro/astro.c`) [dec].
- **Three places where the binary disagrees with `AFU/AstroGen.py`:** (1) the planet 0x3b "unknown" roll tests system flag 4 (STATION), not STARBASE (8); (2) the class tree at `05d355` re-rolls (`u2 = rand(99)`) before its `< 0x5a` test, where the reference compares a stale value; (3) planet class 15 has its own inhabited roll (`rand(99) > 0x31`) in `05dcce`. With these three fixed the C port gives the same planets and moons as the reference for all 2860 systems (class, flags, moon count, orbit, moon classes); the notable (story) planet branch of `05bada` is ported too.
- Not verified against a real run of the original: the state table (`DAT_00210758`, scanned/story bits) is not modelled (`astro_generate` takes it as an argument), and the planet/moon *names* beyond the roman suffix are not ported.

## Computer library

### `computer.db`

```
u32 n_entries
u32 offset[n_entries]
u32 eof
-- offsets below are relative to here --
entry:
    u16 n_subentries
    u16 data_flag          ; 0 none, 2 image, 4 astrogation link, 6 one special entry (unknown 8 bytes)
    u32 title, heading, text, data   ; offsets
    u32 subentry_offset[n_subentries]
```

An image entry holds `u16 w, h` and w×h palette indices. An astrogation entry holds a location string: choosing "Astrogation" while reading it sets the course to that place [discully `Computer.py`].

### `compstat` (and the save game's compstat block)

```
u8  hidden_bits[256]       ; 1 bit per entry, set = hidden (only ~44 bytes are used: 346 entries)
u32 n_tricorder
16 × { u32 0xffffffff; u32 reading }   ; tricorder readings taken (-1 = empty slot)
```

A tricorder reading number is `world × 10000 + N × 10 + k`. A hard-coded table of 35 `{s32 reading, s32 folder, s32 entry}` rows at `0x15a288` (CD build; `astgrid_054ba8`/`054c15`/`054cef` search it) maps each reading to a computer entry and its parent folder. For example, reading 40010 unlocks entry 246 under folder 245 [data; discully `_TRICORDER_READINGS_TO_ENTRIES` has the same rows]. `tools/re/exe_tables.py` copies it to `exe.json` as `tricorder_readings`.

### The tricorder screen (`objects\tricord.cpp`)

The talk string `~N` calls `tricord_04158d(world, N)` [asm 0xb0242].
- **Recording.** For k = 9 down to 0, each table reading `world × 10000 + |N| × 10 + k` goes through `computer_05760f` [dec]. A reading not yet taken is inserted at the front of the list at db `+0x22c` (count, then 8-byte slots), and its folder and entry lose their hidden bits (`computer_057279`). The screen opens on the last one recorded, which is the lowest k. `~3` on Horst III records 30030–30034. N = `0x8000` records nothing and opens on this world's first reading.
- **Showing.** A negative N records silently [dec `if (-1 < param_2)`]. Otherwise the modal screen runs until RESUME.
- **Layout** [dec `tricord_040d2c`]. The screen is TRICORD.SPR frame 32: 410 × 478, bottom-centre at (320, 478), so its origin is (115, 0). Window rectangles below are relative to that origin, inclusive:
  - Text pane (0x79,0x61)–(0x157,0x11f). Page 0 has the entry picture centred at the top (+6), then font-2 lines 20 px apart from +8 at x + 4. Lines are `computer_056d4e`'s: heading, then text, at most (width − 8) / 8 = 26 characters each and broken at the last space. Every CR is a line of its own.
  - PAGE up (48,118)–(74,156), MRG 2/3/4 (disabled/normal/pressed). PAGE down (48,192)–(74,230), MRG 5/6/7.
  - Reading ◀ (179,325)–(216,352), MRG 8/9/10. Reading ▶ (259,325)–(296,352), MRG 11/12/13.
  - RESUME (256,435)–(376,476), MRG 14/15.
  - A/B switch (49,298)–(72,361), MRG 0/1.
  - Counters, font 3, centred as `x0 + w/2 − len × 4`, `y0 + 3`: page (50,165), pages (50,260), reading (226,329), readings (334,329).
  - Sounds: the switch plays `beep14.mac`; the other buttons play `softbop.mac` (`univrtns_05f33c`).
- **Lists.** Switch A lists this world's readings (`reading / 10000 == world`) in list order, newest first. Switch B lists the conversation replay log (`converse_09d5f6` record i). With no records it shows "No available conversations." [dec `FUN_0004021c`].
- **Ours.** `ClassicTricorder` (`game/classic/modes/tricorder.gd`), `GameState.take_tricorder`. Esc/Enter also close it; that is not in the original. The sprite's animated `<ACCESSING>` strip (anim 0) is not drawn [inf: drawn under the pane in the original].

### How it connects to the VM

- The talk string `~N` records tricorder readings N×10+k and opens the tricorder screen (above; [conversations.md](conversations.md#5-talk-strings)).
- GENERAL results with action 8, 9 or 10 change the library's visibility. Our engine encodes these as `action_type × 1000 + arg` (`GameState.computer_action`).
- The holodeck and the computer need a working computer core ([engineering.md](engineering.md#reading-the-simulation)).

## Astrogation panel code size [obs]
`build/re/rest.c` holds 69 `astro_*` functions (0x44776-0x4f6f4 plus the generator in `universe.cpp`); the largest are `astro_044880` (410 lines), `astro_04828f` (365), `astro_047639` (299), `astro_04c29a` (283), `astro_04b746` (268), `astro_049335` (234). The interactive panel (SEE INFO / COURSE / DISPLAY tabs, direction pad, planet and moon views, course setting) is these functions; none is ported yet. Entry point to read first: the caller around `rest.c:33333-33581` (`astro_049d90`, `astro_04dd14`, `astro_048f70`, `astro_04920b`, `astro_049e6a`, `astro_04a040`).
