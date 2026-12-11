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

A tricorder reading number is `world × 10000 + n`. A hard-coded table at `0x159348` maps each reading to a computer entry and its parent folder. For example, reading 40010 unlocks entry 246 under folder 245 [data, discully `_TRICORDER_READINGS_TO_ENTRIES`].

### How it connects to the VM

- The talk string `~N` shows tricorder reading N, which records the reading and unlocks its entry ([conversations.md](conversations.md#5-talk-strings)).
- GENERAL results with action 8, 9 or 10 change the library's visibility. Our engine encodes these as `action_type × 1000 + arg` (`GameState.computer_action`).
- The holodeck and the computer need a working computer core ([engineering.md](engineering.md#reading-the-simulation)).
