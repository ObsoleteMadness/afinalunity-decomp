# The Mac build of A Final Unity (`original/macos/`)

A second, independent compile of the same C++ source. It has no symbols, but its strings and segment names give names to things that the DOS binary only shows as addresses. Evidence tags: [data] read from the files; [inf] inferred.

## 1. What the files are

| File | What | Evidence |
|---|---|---|
| `_A Final Unity_` | **Data fork**: PowerPC PEF container (`Joy!peffpwpc`), 3 sections, fragment name `TrekGame.ppc` (from `cfrg`). Code 873,464 B, data 964,340 B (142,812 unpacked), loader 4,452 B | [data] |
| `.__A Final Unity_` | **AppleDouble** (magic 0x00051607). Entry 9 = Finder info, entry 2 = the 802,509 B **resource fork**, at file offset 307 | [data] |
| `sttng.prefs.68k`, `sttng.prefs.ppc` | The Mac `STTNG.INI`; the two differ only in `SpriteSounds` (OFF on 68k, ON on PPC) | [data] |

The resource fork holds a **68k build** of the same program (so the app is "fat"): 12 `CODE` resources (666,649 B) plus `DATA` 0 (111,767 B), `cfrg`, `vers` ("Star Trek: The Next Generation "A Final Unity" version 1.0.0"), SoundMusicSys pieces (`MDRV`, `SMOD`, `TMPL`), icons and one dialog. A short Python resource-map walker over the AppleDouble entry lists them (the fork starts at file offset 307).

## 2. 68k CODE segment names

Segment names survive in the `CODE` resource names. They are the original linker segments and group the source files into the engine's major parts [data]:

| id | name | bytes | Likely content [inf] |
|---|---|---|---|
| 1 | MacLibraries | 44,512 | Mac glue (sound, resource, file I/O) |
| 2 | astro | 89,223 | Astrogation, computer, `universe`, `univrtns` |
| 3 | movement | 3,389 | Away-team movement/pathing |
| 4 | engineer | 49,440 | Engineering (`mech`, `damage`, `shields`) |
| 5 | objects | 36,959 | `object`, `loader`, `result`, `diff` (script records) |
| 6 | space | 129,539 | Space combat (`space`, `tactics`, `weapons`, `ai`, `sttng3d`) |
| 7 | newobj | 75,288 | The script VM (the DOS binary's `newobj` module, see `labels.txt`) |
| 8 | main | 15,661 | Startup, config, main loop |
| 9 | bridge | 36,768 | Bridge mode |
| 10 | lib | 66,616 | Shared library (lists, sprites, screens, menus) |
| 11 | compatability | 119,230 | Mac shims for the DOS/DOS4GW calls |

This matches the DOS binary's own module prefixes (`astro_`, `bridge_`, `newobj`, `lists_`, `sprite_`, `univrtns_`): the module split is the source layout, not a Ghidra guess.

## 3. Source files (from `__FILE__` strings in the PPC data)

`ai anim astro aststruc audio awaycurs awayteam bridge camera computer config converse cpputils damage diff dounzip exit fractal fx geoload gl help inflate lists loader mech menu movie newwins object regions resmgr result scanner screen screenio sensor shields space spcutil speeches sprite stars sttng sttng3d tactics texture transprm tricord trigger universe univrtns util weapons` (+ `sounds.mac.cpp`, `compat.mac.cpp`) [data].

Useful names that the DOS labels do not have: `converse.cpp` (conversations), `diff.cpp` (save-game differentials), `result.cpp` (result handlers), `loader.cpp` (record loader), `regions.cpp` (entrances/walk regions), `speeches.cpp` (hails), `sensor.cpp` (viewscreen/sensor log), `tricord.cpp`, `awayteam.cpp`/`awaycurs.cpp` (away-team verbs and cursors), `transprm.cpp` (transporter).

## 4. The VM, as the Mac binary names it

The loader prints a debug string per record kind ([data], PPC `0xe97xx`-`0xe98xx`). These are the **source names of the record types**:

`desc`, `cond`, `alterR`, `reactR`, `commandR`, `screenR`, `pathR`, `generalR`, `convR`, `beamR`, `triggerR`, `commR`, `choiceR`, `planetR`, `object`, `PhaserData`

They map one-to-one onto the result table in [script-vm.md §4](script-vm.md): ALTER, REACTION, COMMAND, SCREEN, PATH, GENERAL, CONVERSATION, BEAMDOWN, TRIGGER, COMMUNICATE, CHOICE, PLANET (and the ENCOUNTER stub: "Encounter react type not implemented" is present here too). The strings `Confused whocansay`, `Confused changeact`, `Confused textlist`, `Unknown record` (in `converse.cpp`, with the file name format `w%03xc%03d.bst`) name the conversation record parts.

Other confirmations of what the docs already say:

- User action names: `USE`, `GET`, `LOOK`, `WALK`, `TALK`, `TIMER` (`"%s USE %d"` and so on). Six actions plus the dispatch matches script-vm.md §1.
- Condition failure reasons ([data], in order): `Other object`, `Other object loc`, `Who can`, `skill level`, `Counter value`, `Obj not active`, `Obj stunned`, `awayteam check`, `inventory check`, `world pos x/y`, `univ pos x/y/z`, `screen check`, `state %x %x`, DO WHEN / DO UNTIL, `BLANK CONDITION CHECK`.
- Trace strings for the VM are present and live in the Mac build. They are the same set listed in [debug-and-launch.md §5](debug-and-launch.md). The Mac build keeps the `DebugLevel` prefs key (see §5) that most likely gates them [inf].
- File-name formats that the loader builds: `o_%06x.bst` (objects), `p_%06x.bst` (phaser data), `w_%02xstrt.bst` (screen startup), `w_%02xscrn.bst` (screen entry), `w%02x%02xobj.bst` (screen objects), `t_%02x%02x00.bst` (attext), `w%03da000.dat` (advice), `sl%03d.scr`, `fe%02x%04x.vac`, `%02x%02x%02x%02x.vac`, `%02x%c%1x%02x%02x.vac`, `fe09%04x.vac` (crew-voiced stock lines), `level%d.dat`. All the `.bst` forms are the same names as the DOS data tree.
- Saves: `diff_obj`, `diff_core`, `diff_phas`, `diff_scrn`, `diff_start` are the five differential chunk kinds (`diff.cpp`). They are **per-object, per-screen and per-phaser diffs applied over the loaded `.bst` data**; a save is "base data + diffs + dynamic triggers (`DynTrggr`, `TRIGGER.DAT`)". Block IDs are `STTNG_GAME`, `savegame.idx`, `savegame.N`. This is the same model as [save-games.md](save-games.md); the names are new.

## 5. Game modes

Modes seen as distinct code and screens in the Mac build [data/inf]:

| Mode | Evidence |
|---|---|
| **Bridge / ship** | `bridge.cpp`, `brdgtitl.spr`, `bridge.rm`, `endgame.rm`, `holodeck.rm`, `sensor.mrg` + `sensor.cpp` (the "Captain, we are being hailed" log, "Open Channels", "On Screen", "Ignore That") |
| **Away mission** | `awayteam.cpp`, `awaycurs.cpp`, `regions.cpp`, `tricord.cpp`, verbs "Look at / Walk to / Talk to" ("Bad verb/prep string"), phaser settings low/medium/high ("Phaser on low setting"), "Do you wish to contact the ship?" |
| **Astrogation / computer** | `astro.cpp`, `aststruc.cpp`, `computer.cpp`, `astro.mrg`, `astropnl.ast`, `sector.ast`, `compupnl.ast`, `computer.db`, `astro.db`, `ast_stat.dat`, `universe.cpp`, `univrtns.cpp` |
| **Engineering** | `mech.cpp`, `damage.cpp`, `shields.cpp`, `eng00a.pic`/`eng01b.mrg`, a ship-system table with 12+ deck systems, "%3.4f minutes to repair" |
| **Space combat** | `space.cpp`, `tactics.cpp`, `weapons.cpp`, `ai.cpp`, `spcutil.cpp`, `sttng3d.cpp`, `geoload.cpp`, `texture.cpp`, `spc00a.pic`, `SPACE.MRG`, `.3dv`/`.mtl`/`.LBM` ship files, "Space combat settings", "Combat world not found in current beast data", "Screen %d contains multiple enterprise aliases" |
| **Transporter** | `transprm.cpp`, `transp.mrg`, `transp.rm`, `tmaps.spr`, "Interworld beaming now supported yet" |
| **Admin / pause menu** | `adminmnu.cpp` (named in "Load game error in ADMINMNU.CPP"), `adminmnu.mrg`, `adminmnu.spr`, "Start new game / Quit game / Select sound volume / Game paused / Select game to load / Select slot to save" |
| **Credits / ending** | `credit1.txt`, `theme.rac`, `endgame.rm` |

Other pointers: `FATAL ERROR IN FILE: %s LINE: %d` is probably the Mac equivalent of `sttng_01422c` [inf]; `level%d.dat` and `EXIT.MRG` sit next to the `exit.cpp` strings (purpose not checked); `camera.cpp` keeps a camera stack ("Try increasing camera stack size"), which is the 3D side of space combat.

Prefs / ini keys [data] (`config.cpp`, written by the Mac build to `sttng.prefs.*`):
`Sound Music Voices Movies Advice VolMusic VolSound Dialogs Scale DebugLevel Path Output16 SpriteSounds TestCD macsuck force8 largesprites quitfinder` plus `CD=`. `Advice` is the same difficulty key as `STTNG.INI` (0 = Ensign, see [debug-and-launch.md](debug-and-launch.md)). `DebugLevel`, `Scale`, `TestCD` (CD read-speed test, "%f K per second read"), `macsuck`, `force8` (8-bit video), `largesprites` and `quitfinder` are Mac-only or undocumented for DOS.

## 6. Packaging differences from DOS

- Sound effects use the same `.mac`/`.rac` names as DOS (`beep14.mac`, `hphaser.rac`, `c_phaser.mac`), so the sound-id table in [sound.md](sound.md) likely applies unchanged [inf]; the file contents were not compared.
- Game data comes from `sttng.zip` on the CD (`%ssttng.zip`, `dounzip.cpp`, `inflate.cpp`): the Mac port reads the data tree out of a zip. The tree inside is still the `.bst`/`.dat`/`.vac`/`.fvf` set, so extraction tools apply once the zip is on disk.
- The 3D combat code is a software renderer on both builds (`gl.cpp`, `texture.cpp`, `fractal.cpp` for planets); the PPC build links the same ship model files.

## 7. Open items / not verified

- **No debug menu in the Mac build (checked 2026-12-13).** `tools/mac/rsrc_dump.py` dumps the resource fork (`build/mac/rsrc/`): no `MENU`, `MBAR`, `STR#`, `ALRT` or `WIND`; only `CODE`/`DATA`/`cfrg`/`vers`/`SIZE`, sound-driver pieces, icons, one `DLOG`/`DITL` 100 ("I'm Sorry Ensign, but ... had the following problem:") and `crsr`/`cicn`. None of the DOS mono-menu strings (`winSCREEN`, `winPOOL`, `MonoPrint`, `Load World`, `Load Screen`, `Sanity Check`, `Memory Dump`, `Exit through mono windows`, `Display Object`) occurs in the PPC data, the 68k `CODE` or the 68k `DATA`. Only the trace strings (`Show KyleG or SteveT NOW`, `Misc result`) and the prefs key `DebugLevel` remain. `monoprint` (PPC 0x196ee0) is an empty function, so the trace output is compiled out.
- **`DebugLevel` consumer [dec].** The prefs table at PPC 0x1001a3f8.. maps `DebugLevel` to the int at 0x100be2f4 (TOC slot 0x10001ecc). Its only reader is the sprite draw routine `FUN_00195c5c` (sprite.cpp): when `2 < DebugLevel < 5` it calls `FUN_00197b50` / `FUN_0019a068` / `FUN_001876f4` on each drawn sprite's rectangle (dirty-rect flash/flush for debugging redraws). It does not enable traces or any menu.
- **68k symbol scan (2026-12-13): nothing to recover.** The 12 `CODE` resources have no MacsBug name trailers after RTS and no identifier strings. `CODE` 0 (jump table header) is 24 bytes, with no names. Neither binary has any mangled C++ names (`__ct__`, `__dt__`, `__vt__` and so on), so the CodeWarrior demangler has nothing to work on. `DATA` 0 is CodeWarrior-compressed (header `0001b27e`; plain-text strings come out garbled, e.g. `A l.  Rights`), so `__FILE__`/line strings are not readable from it without unpacking. The PPC data already has them. The only names in the 68k build are the 11 segment names (§2).
- **68k `DATA` 0 unpacked (2026-12-13).** `tools/mac/data0_unpack.py` decodes the Metrowerks packed format (u32 CODE-1-xref offset; up to three `A5 offset + RLE stream + 00` blocks; xref tail; opcodes 0x80 literal, 0x40 zeros, 0x20 repeat, 0x10 0xFF-run, 0x01-0x04 fixed patterns; format from the PalmOS PRC docs, confirmed on this file). Result: block 0 = 3,832 B below A5 (A5-0xEF8), block 2 = 124,880 B above A5 (A5+0x28). The strings are identical to the PPC build's: no debug-menu text, `DebugLevel`, `Show KyleG...` and `Misc result` only. The 2,032-byte xref tail is not decoded.
- **68k code addresses data by absolute 32-bit A5 offsets** (`pea $xxxxxxxx.l` = `48 79`, `move.l #imm,-(sp)` = `2F 3C`), not `d16(A5)`. A string at A5+v is block 2 offset v-0x28 (the `__FILE__` strings are Pascal strings). `tools/mac/file_segments_68k.py` uses that to map the 56 `.cpp` names to segments (`build/mac/file_segments_68k.tsv`): e.g. `loader/converse/diff/trigger/object/result/screen` are in `newobj`; `sprite/lists/resmgr/dounzip` in `lib`; `space/fx/geoload/texture/weapons/tactics/anim` in `space`; `mech/gl/audio/ai/damage` in `engineer`; `sttng3d` and `compat.mac` in `compatability`.
- `vendor/macrecomp` (sp00nznet, MIT, pinned in `vendor/VERSIONS.md`) is a 68k/PPC static-recompilation toolkit aimed at THINK C apps (CREL/DREL relocation resources, copy-protection `unprotect.py`). This app is CodeWarrior with no CREL/DREL, so its resource and relocation tools do not apply as-is. Its `disasm_code.py` and `lift68k.py` (68k to C) are the parts that may help.
- I did not disassemble the 68k code; the 68k conclusions come from string searches of `CODE`/`DATA` only.
- Whether the Mac build's trace strings are reachable without a debug build is unknown.
- `sttng.zip` is not in `original/`, so the Mac data tree could not be compared with the DOS one.
- Ghidra has a PPC32 (big-endian) language and a 68000 language. The PEF would need a small loader (the `.cfrg`-less container) to import; the 68k CODE segments need the A5 jump table resolved. Neither was attempted.

## 8. Decompiled source tree (`src_mac/`, gitignored)

Reproduce with:

```
python tools/mac/pef.py                      # PEF -> build/mac/ppc_code.bin, ppc_data.bin (relocated), imports.txt
python tools/re/ghidra.py macppc -import build/mac/ppc_code.bin -overwrite -loader BinaryLoader \
    -loader-baseAddr 0x100000 -processor "PowerPC:BE:32:default" -postScript MacLoad.java build/mac
python tools/re/ghidra.py macppc -process ppc_code.bin -noanalysis -postScript ExportMac.java build/mac
python tools/mac/partition.py                # build/mac/all.c -> src_mac/<dir>/<module>.c
```

- `pef.py` unpacks the pattern-initialised data section and runs the PEF relocation program (skip counts are in words). Data is at 0x10000000, code at 0x100000, the 194 Toolbox/QuickTime/MathLib imports at 0x70000000. TOC (r2) = 0x10008000; entry `main` = 0x1ae910 [data].
- `MacLoad.java` adds the blocks, sets r2 on the code, seeds 540 function descriptors plus `main`, and names the 194 import glue stubs `glue_<Toolbox name>` (all 194 matched) [dec]. Ghidra finds 2,418 functions.
- **Module split (revised 2026-12-13).** The binary has no symbols and names only 49 of the 70 source files (a function must pass its `__FILE__` string to the allocator). Placement now has three tiers (`tools/mac/partition.py`): (1) a function that references exactly one `__FILE__` string is in that file (169 functions); (2) `tools/mac/align_dos.py` matches Mac functions to DOS functions that come from the same source (shared string literals, integer constants, decompiled size and call count, the heaviest strictly in-order chain; 347 pairs) and takes the DOS module of the partner; (3) the functions between two fixed ones go to a monotone Viterbi over the modules that lie between the two labels in Mac link order, voted by the TOC slot region and by the DOS gap alignment. Mac link order is the 68k segment order (`astro movement engineer objects space newobj main bridge lib`), **alphabetical inside a directory** (the TOC slots of the `__FILE__` strings show it; the DOS link order is not alphabetical, so the DOS module list is re-sorted before aligning). Check: the 178 string-matched pairs of `crossmatch.tsv` agree with the final module in 164 cases [inf]; the 14 that do not sit at module edges, where the DOS partition itself is by position only.
- **Files with no PPC code (5, stubs with the evidence in the comment):** `astro/astgrid`, `astro/astromap`, `astro/encountr`, `lib/sounds` (the Mac uses `sounds.mac.cpp`) and `lib/win`. No Mac function matches any of their DOS functions, and their DOS strings (e.g. `DRAWGRIDS() - SCREEN_POINTS`, present in the PPC data at TOC slot 0x598) are referenced by no PPC code, so the code was compiled out or replaced [inf].
- **One DOS module can be two blocks on the Mac side.** DOS `anim.cpp` (0x78046-0x79fb9) matches Mac 0x1375e4-0x137a50 *and* 0x13a3e0-0x13b78c, with `camera.cpp` between them. Aligned labels are never moved, so `anim` holds both blocks.
- **The tail of the image (after `util.cpp`, 1,074 functions)** is split by TOC slot cluster [inf]: `compat/compat.mac.cpp` (slots up to 0x1fb4, file slot 0x1f3c), `3d/sttng3d.cpp` (the four anchored functions at 0x19ada4-0x19af3c and what follows up to the first function using a slot >= 0x2030; the DOS counterpart is the 13-function 3DALLOC glue), `3d/lib3d.cpp` (the software 3D renderer, 750 functions, no source name in either build) and `compat/toolbox_glue.cpp` (the 194 `glue_*` PEF import stubs).
- Function names are `<module>_<hex VA>`; only names in `tools/mac/labels.txt` and the `glue_*` imports are real. Add a line there whenever you identify one, as with the DOS `labels.txt`.
- The first identified function is the ALTER result handler (`result_16aea0`), which matches the DOS ALTER handler: same offsets (`+0x14` target, `+0x20..0x28` position) as in [script-vm.md](script-vm.md) [dec].
- Not done: the 68k build (CODE segments need the A5 jump table), signatures/structs, and cross-matching Mac functions to the DOS `labels.txt` by shared strings.

## 9. Source file list and DOS cross-match

- `python tools/mac/sources.py` writes [source-files.tsv](source-files.tsv): the 70 source files named in the two binaries (54 in both, 14 DOS only, 2 Mac only), each with its directory (from the DOS `..\dir\file.cpp` strings), the Mac TOC slot of its `__FILE__` string and the DOS string address [data]. `partition.py` makes one file in `src_mac/` for each of them. Files with no PPC code are stubs that say so (see §8); the others now hold their own functions.
- `python tools/mac/crossmatch.py` matches Mac functions to DOS functions by shared string literals (strings used by few functions on each side, score = Σ 1/√(n_mac·n_dos), kept when the best match is mutual). Result: 182 pairs, 15 of which hit a DOS function already named in `tools/re/labels.txt` [inf]. Those names are now in `tools/mac/labels.txt` and appear in `src_mac/`. Each matched function also gets a `DOS STTNG.OVL: 0x…` comment line.
- Checks that agree with the DOS docs: the Mac result handlers sit in the same order as the DOS ones (Mac `result_16aea0` ↔ DOS `0xa28e6`, ALTER; `result_16c4d0` ↔ `0xa3ff5`, COMMAND), and `startup_init`, `boot_sequence`, `main_loop` and `bridge_loop` match their DOS counterparts.
- Doubtful pairs: `transporter_room_loop` landed in `cpputils` and `load_savegame`/`adminmnu_title` in `config`. Both are fixed by the DOS alignment (§8): `transporter_room_loop` is now in `bridge/transprm.cpp` and `adminmnu_title` in `main/adminmnu.cpp`. `cheat_word_matcher` and `f1_help_screen` rest on a single string each.

## 10. Toolbox usage and TrekSDL

`python tools/mac/toolbox_usage.py` counts calls to the 194 imports per module (`TrekSDL/docs/toolbox-usage.md`). 797 of about 860 call sites are in the block that `partition.py` calls `sttng3d.c` (1,072 functions at the tail of the image); the game modules call the Toolbox rarely. That block is therefore the Mac shim layer (the 68k segments `MacLibraries` and `compatability`, 44 KB and 119 KB), and it is the seam TrekSDL reimplements in `TrekSDL/src/platform/` [inf, from call counts].
