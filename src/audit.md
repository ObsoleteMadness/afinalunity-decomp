# DOS binary audit of `trek/`

20 December 2026. Source ownership was checked against [MERGED.tsv](MERGED.tsv) and the current `trek/` tree. The assembly figures come from the 19 December [match report](MATCH.md) and its saved `build/w10/match_rows.tsv`. Link findings come from the saved `build/w10/round20_dos` hybrid build. The reference is the English CD `STTNG.OVL`. Addresses are original DOS LE virtual addresses and range ends are exclusive. The launcher, other overlays, and Mac build are outside this audit.

## Current function coverage

| Scope | Catalog entries | Measured entries | Measured span bytes | Normalized exact entries | Normalized exact span bytes | Span bytes at ≥95% similarity | Byte-weighted similarity |
|---|---:|---:|---:|---:|---:|---:|---:|
| Game code | 1,861 | 1,861 (100%) | 650,278 / 650,278 (100%) | 980 | 229,207 (35.2%) | 369,828 (56.9%) | 88.6% |
| Runtime library | 1,062 | 183 (17.2%) | 55,205 / 203,594 (27.1%) | 143 | 35,293 (17.3%) | 37,271 (18.3%) | 24.2% |

The byte percentages use original catalog spans. Exact coverage counts an entire span when its function passes the normalized byte comparison. Weighted similarity gives uncovered functions zero weight in the numerator and retains their spans in the denominator. Relocation masking and epilogue normalization can leave differences in call targets or operands outside the byte verdict. The 95% similarity column is distinct from exact coverage. The project applies a relaxed byte-match target to library code. `lib/fvf.c` and `platform/dos/fvflock.c` explicitly select Watcom 9.5. [Measurement details](MATCH.md) · [Build conventions](README.md)

The current index has 2,095 addresses in 90 existing translation units. Five saved rows still use earlier function names. `0x62be4` is now `energize_run_sprite_effect`, and the computer helpers at `0x57279`, `0x572c9`, `0x572f8`, and `0x5732a` also have descriptive names. Joining those five saved rows by original address and source file reproduces the published totals. Their current symbol spellings and any subsequent source edits remain outside that saved Watcom comparison. [Source index](MERGED.tsv)

## Status of the December 15 game code gaps

All 13 formerly unmeasured callable entries now have indexed source and saved assembly verdicts. Ten are normalized exact matches. The other three have measured bodies in astrogation and the transporter room.

| Address | Current source and function | Saved assembly verdict |
|---|---|---|
| `0x2b0a4`, `0x2b561`, `0x2b856` | `lists_validate_pools`, `lists_insert_after`, `lists_find_matching` in [lib/lists.cpp](lib/lists.cpp) | Exact |
| `0x2ec53` | `win_read_key_into_field` in [lib/win.cpp](lib/win.cpp) | Exact |
| `0x4af4e` | `astro_draw_sector_cursor` in [astro/astro.cpp](astro/astro.cpp) | 78.87% similarity |
| `0x4b746` | `astro_draw_sector_view` in [astro/astro.cpp](astro/astro.cpp) | 97.92% similarity |
| `0x696db` | `transporter_room_loop` in [bridge/transprm.cpp](bridge/transprm.cpp) | 96.19% similarity |
| `0x3d1f6` | `awaycurs_idle_chatter` in [objects/awaycurs.cpp](objects/awaycurs.cpp) | Exact |
| `0x7ca4d` | `fx_detonation_countdown` in [space/fx.cpp](space/fx.cpp) | Exact |
| `0x6773f` | `transprm_scroll_callback` in [bridge/transprm.cpp](bridge/transprm.cpp) | Exact |
| `0x276ec` | `mem_alloc` in [lib/util_opt.cpp](lib/util_opt.cpp) | Exact |
| `0x52338`, `0x52354` | `aststruc_return_first_pointer`, `aststruc_return_second_pointer` in [astro/aststruc.cpp](astro/aststruc.cpp) | Exact |

The old byte sweep also found the sprite allocation lookup at `0x2772c`, the heap check at `0x278cc`, and the allocation stub at `0x276e4`. All three are now indexed in `lib/util_opt.cpp`. The saved lookup is 69.57% similar. The 216-byte heap check body, its separately indexed one-byte return at `0x279a4`, and the six-byte stub are normalized exact. The 212-byte sprite dispatch table at `0x260ac` is excluded from the standalone function denominator and remains within a copied range in the saved hybrid. The original code-object lead-in and the astrogation type and constant records also appear in that build's range list. [Source index](MERGED.tsv) · [Catalog exclusions](MATCH.md#excluded-catalog-entries)

## Remaining verification gaps

- The largest differences by original size and similarity include the transporter sprite effect (54.47%), ambient track loading (51.90%), DOS movie opening (63.56%), and the sprite dispatch case at `0x253ac` (31.53%). The sprite case shares its caller's frame and branches back into the dispatcher. The sound and transporter notes record specific call or global-reference evidence, with runtime behavior still unverified. [Ranked differences](MATCH.md#largest-remaining-differences) · [Routine notes](GAPS.md#highest-drift-routines)
- The FVF PCM queue at `0x1746c` has 100% instruction similarity and a differing normalized byte verdict in the saved TSV. The runtime library has 879 unmeasured catalog entries spanning 148,389 bytes under the current report's grouping. [Match definitions](MATCH.md) · [FVF notes](GAPS.md#highest-drift-routines)
- Address-based function names remain in indexed code, including `sprite_253ac` and `sprite_25908`. The source index records ownership. Function, local-variable, and type documentation coverage has no repository-wide measurement in these artifacts. [Source index](MERGED.tsv) · [Sprite source](lib/sprite_opt.cpp)

## Latest saved hybrid link

The 19 December `build/w10/round20_dos/ranges.tsv` records original-copy ranges covering **1,034 game-band code bytes** and **178,567 library-band code bytes** by address union using the historical LE band boundaries. It also records the original data range from `0xf0000` through `0x2621b0`. These ranges measure what the hybrid carries. Function coverage measures compiled bodies, and the two can overlap.

The corresponding `undefined.tsv` and `link.log` each record **11 unresolved references**. Three are palette data symbols (`g_shade15`, `g_fog_table`, `g_light_table`). The other eight are constructors or destructors for `Computer`, `TitleSprite`, `FlightSprite`, `HailDialog`, and `MoviePromptWindow`. The saved executable establishes that WLINK emitted an artifact with those unresolved references. The saved evidence leaves runtime execution and a fresh link of today's source unverified.

## Historical audit of 15 December 2026

The following measurements and ledgers describe the earlier source, catalog, and hybrid build. The original file reference was `original/stunity/cd/STTNGINS/STTNG.OVL` (2,008,455 file bytes, SHA-256 `65b54cd24a5588ed5056685cf5687b8159c169e26c6835910546e97f047f0697`). The installed copy at `original/stunity/STTNG/STTNG.OVL` had the same hash. This snapshot covered the overlay's two LE objects, the DOS translation units, and the hybrid link made for that audit.

### Missing game code

**Thirteen catalogued routines or callable entries (8,914 original bytes) have no measured implementation.** Nine of those entries are supplied by copied original bytes in the fresh hybrid link, including both large astrogation routines and the transporter-room loop. Four entries totaling **497 bytes** also lack a fallback. The four are unreferenced in the available direct-call and LE fixup indexes, so their runtime reachability remains open. The separate sprite dispatch table adds 212 unmeasured catalog bytes.

| Original range | Bytes | Entry | Fresh link | Assembly or role |
|---|---|---|---|---|
| `0x2b0a4–0x2b1e3` | 319 | `lists_2b0a4` | **Absent** | Debug list-pool walk and diagnostics. Branches traverse the lists and call the print routine at 0x27eac. |
| `0x2b856–0x2b8a7` | 81 | `lists_2b856` | **Absent** | Walks the list via the next pointer at +8 and invokes a caller-supplied predicate. |
| `0x2b561–0x2b5a2` | 65 | `lists_2b561` | **Absent** | Allocates a list node through 0x2b000, then stores caller-supplied fields. |
| `0x2ec53–0x2ec73` | 32 | `win_2ec53` | **Absent** | Calls 0xb6fd1 and stores the return byte through the object field at +0x0c. |
| `0x4b746–0x4c29a` | 2900 | `astro_4b746` | Original copy | Astrogation routine called by 0x4d80b. Original has a 0xe4-byte frame and calls 0x4af4e on multiple paths. |
| `0x696db–0x6a0f9` | 2590 | `transporter_room_loop` | Original copy | Transporter-room mode handler. The original dispatch call at 0x135f6, inside the main loop rooted at 0x1319a, targets 0x696db. Setup allocates the screen and opens transp.mrg. |
| `0x4af4e–0x4b746` | 2040 | `astro_4af4e` | Original copy | Astrogation projection and clipping helper called by 0x4b746. The original projects offsets around the current coordinates and repeatedly tests them against the clip rectangle. |
| `0x3d1f6–0x3d371` | 379 | `awaycurs_3d1f6` | Original copy | Away cursor helper called by 0x3b06d. The original fallback also brings adjacent bytes through 0x3d380. |
| `0x7ca4d–0x7cb69` | 284 | `fx_7ca4d` | Original copy | Effect routine called by 0x94c83. The extent includes its relocated switch table. The older decompile covers a shorter body. |
| `0x260ac–0x26180` | 212 | `sprite_260ac` | Original copy | Sprite decoder dispatch data. FourCC keys are followed by relocated case addresses. The decoder starting at 0x25029 is split across several catalog entries. |
| `0x6773f–0x677bf` | 128 | `transprm_6773f` | Original copy | Transporter callback. The original takes its address at 0x68e93 and the draft retains the reference. |
| `0x276ec–0x27714` | 40 | `mem_alloc` | Original copy | Embedded allocation wrapper used by many game modules. The body starts by forwarding its stack arguments. This library-like wrapper sits inside the game address band. |
| `0x52338–0x52354` | 28 | `aststruc_52338` | Original copy | Identity helper returning its sole argument. The astromap draft references both entries. |
| `0x52354–0x52370` | 28 | `aststruc_52354` | Original copy | Second identity helper with an identical 28-byte body. |

The byte sweep and Binary Ninja review also identified code outside the function catalog.

| Original range | Bytes | Finding |
|---|---:|---|
| `0x2772c–0x27753` | 39 | Sprite-side lookup. Walks the list at `0x20fa4c`, compares a key at +0x20, and returns +0x1c or -1. Its success path uses the standalone debug entry at `0x2774c`, a single `ret` that compiles exactly. The other 38 bytes have no measured compiled counterpart or original-copy range. |
| `0x278cc–0x279a5` | 217 | Heap diagnostics check `HEAD` and `TAIL` guards, print pass/fail, and restore the saved registers. The first 216 bytes have no measured compiled counterpart or original-copy range. The final `ret` at `0x279a4` compiles exactly as a standalone sanity-check entry. |
| `0x276e4–0x276ea` | 6 | Uncatalogued stub, `mov eax, 1; ret`. Binary Ninja shows no incoming references. The hybrid includes all six bytes in `ORIGC276ca`. |
| `0x10000–0x10003` | 3 | LE code-object lead-in `cc eb fd` (`int3; jmp 0x10000`). The original LE entry point is `0xb2554`. The fresh link omits the lead-in. |
| `0x506a0–0x50900` | 608 | Astro constants and relocated type records. The fresh link copies the entire interval. In particular `0x508ec` is a type record that the legacy `astro_near_opt.cpp` disassembles as a routine. |
| `0x2619f–0x261bc` | 29 | Embedded helper bytes have a unique relocated-byte match to several emitted Watcom delete COMDATs. The byte match leaves the original symbol identity ambiguous. |

The sprite debug code and decoder gaps have different reachability evidence. Calls into the decoder at `0x25029` come from `0x23ed1`, `0x261af` and several sites in `0x2678a`. The decoder dispatch table has 26 FourCC keys at `0x260ac` and 27 relocated targets beginning at `0x26114`. The dispatcher at `0x26180` references that table and jumps back into the decoder. Compare the decoder blocks and table together. The heap diagnostic bodies have no confirmed external callers in the reference view. The [full gap ledger](#original-code-object-gap-ledger) includes undecided code/data intervals so that missing blocks can be tracked without treating every inter-function byte as an instruction.

### Function comparison

| Scope | Entries | Original span bytes | Measured entries / bytes | Normalized exact entries / bytes | Weighted instruction similarity |
|---|---:|---:|---:|---:|---:|
| Game band | 1,870 | 650,681 | 1,856 / 641,555 | 854 / 182,764 (28.1%) | 80.0% |
| Library band | 1,105 | 210,057 | 204 / 53,319 | 170 / 35,118 (16.7%) | 23.1% |

The game objective is **100%**. At present **182,764 of 650,681 catalog span bytes (28.1%)** belong to functions with a normalized exact match in the game band. Weighted instruction similarity is 80.0%. The denominator above retains the 212-byte sprite dispatch entry for continuity. On the same catalog with that entry removed, normalized exact coverage is **28.10%** and compiled coverage is **98.63%**. These are function-span metrics. An inexact function contributes zero to exact coverage even when portions match.

The game band includes game-facing sound, FVF audio, video and rendering callers. Those remain visible in the strict game view. The library band starts at `0xb0acc` and includes Watcom/DOS glue, HMI SOS, SciTech UVBELib, FVF, renderer code and unattributed routines. Use the family results below when applying the relaxed library target. Family labels are working address and cross-reference attributions.

Watcom compiled all 160 DOS translation units. The indexed run checked **2,163 entries** from 145 files, including **103 alternative implementations** at duplicate original VAs. The verifier reported **1,048 exact, 1,115 different and zero unchecked**. The unique-address results select `MERGED.tsv` first, then `EXACT.tsv`, then `NEAR.tsv`. Supplemental symbol matching compared 101 additional unindexed bodies or aliases (19 exact, 82 different), with zero new covered catalog VAs. Thirty emitted names have no unique catalog mapping, including 13 in UVBELib. Those names and the 15 unindexed translation units are listed below.

The verifier masks LE and OMF relocation operands and direct five-byte `call`/`jmp` displacements, treats compiler `leave` as `mov esp, ebp; pop ebp`, and trims matching adjacent alignment or table bytes under its usual rules. All normalized exact counts in this indexed run also match with `leave` expansion disabled. A second comparison of the raw object spans to original on-disk code pages, before masking or epilogue normalization, found 182 game entries (8,379 bytes) and 29 library entries (1,573 bytes) identical at the selected VAs. Raw object equality is sensitive to relocations and link layout. Normalized equality does not verify equivalent targets, and instruction similarity can equal 1.0000 while the bytes differ.

#### Game modules

| Scope | Entries | Original span bytes | Measured entries / bytes | Normalized exact entries / bytes | Weighted instruction similarity |
|---|---:|---:|---:|---:|---:|
| adminmnu | 24 | 9,440 | 24 / 9,440 | 9 / 691 (7.3%) | 79.3% |
| ai | 33 | 9,578 | 33 / 9,578 | 16 / 1,703 (17.8%) | 75.8% |
| anim | 36 | 8,132 | 36 / 8,132 | 6 / 326 (4.0%) | 80.7% |
| astgrid | 12 | 10,034 | 12 / 10,034 | 2 / 121 (1.2%) | 56.8% |
| astro | 103 | 55,604 | 101 / 50,664 | 86 / 28,892 (52.0%) | 88.1% |
| astromap | 27 | 6,020 | 27 / 6,020 | 15 / 1,416 (23.5%) | 70.9% |
| aststruc | 10 | 326 | 8 / 270 | 8 / 270 (82.8%) | 82.8% |
| audio | 11 | 2,418 | 11 / 2,418 | 3 / 235 (9.7%) | 76.7% |
| awaycurs | 32 | 11,988 | 31 / 11,609 | 5 / 295 (2.5%) | 74.6% |
| awayteam | 246 | 48,381 | 246 / 48,381 | 196 / 20,951 (43.3%) | 87.0% |
| bridge | 27 | 13,895 | 27 / 13,895 | 25 / 11,559 (83.2%) | 97.0% |
| camera | 44 | 12,134 | 44 / 12,134 | 6 / 847 (7.0%) | 83.3% |
| computer | 42 | 11,716 | 42 / 11,716 | 14 / 1,123 (9.6%) | 73.2% |
| config | 4 | 3,176 | 4 / 3,176 | 1 / 29 (0.9%) | 77.3% |
| converse | 16 | 13,992 | 16 / 13,992 | 16 / 13,992 (100.0%) | 100.0% |
| cpputils | 17 | 2,323 | 17 / 2,323 | 3 / 105 (4.5%) | 68.8% |
| damage | 23 | 8,699 | 23 / 8,699 | 1 / 128 (1.5%) | 66.3% |
| diff | 27 | 13,538 | 27 / 13,538 | 27 / 13,538 (100.0%) | 100.0% |
| dounzip | 21 | 6,880 | 21 / 6,880 | 16 / 4,456 (64.8%) | 96.9% |
| encountr | 13 | 3,386 | 13 / 3,386 | 2 / 143 (4.2%) | 65.2% |
| energize | 1 | 1,681 | 1 / 1,681 | 0 / 0 (0.0%) | 35.1% |
| exit | 4 | 2,255 | 4 / 2,255 | 0 / 0 (0.0%) | 84.4% |
| flight | 7 | 4,969 | 7 / 4,969 | 0 / 0 (0.0%) | 58.9% |
| fractal | 33 | 11,607 | 33 / 11,607 | 5 / 224 (1.9%) | 59.8% |
| fvfaudio | 31 | 6,358 | 31 / 6,358 | 5 / 698 (11.0%) | 58.6% |
| fx | 28 | 12,004 | 27 / 11,720 | 4 / 654 (5.4%) | 80.2% |
| geoload | 20 | 11,619 | 20 / 11,619 | 4 / 443 (3.8%) | 81.2% |
| gl | 40 | 17,552 | 40 / 17,552 | 14 / 2,115 (12.0%) | 74.7% |
| help | 25 | 10,471 | 25 / 10,471 | 9 / 961 (9.2%) | 75.0% |
| holodeck | 10 | 3,540 | 10 / 3,540 | 2 / 109 (3.1%) | 68.5% |
| inflate | 9 | 6,459 | 9 / 6,459 | 8 / 4,571 (70.8%) | 97.0% |
| lists | 19 | 3,034 | 16 / 2,569 | 3 / 285 (9.4%) | 57.0% |
| loader | 23 | 10,549 | 23 / 10,549 | 23 / 10,549 (100.0%) | 100.0% |
| mech | 18 | 11,981 | 18 / 11,981 | 0 / 0 (0.0%) | 75.3% |
| menu | 14 | 3,513 | 14 / 3,513 | 4 / 456 (13.0%) | 81.5% |
| movie | 10 | 3,768 | 10 / 3,768 | 1 / 61 (1.6%) | 67.8% |
| newwins | 71 | 26,347 | 71 / 26,347 | 17 / 802 (3.0%) | 76.2% |
| object | 49 | 20,563 | 49 / 20,563 | 46 / 13,722 (66.7%) | 99.8% |
| phasanim | 18 | 4,599 | 18 / 4,599 | 9 / 312 (6.8%) | 72.6% |
| regions | 8 | 1,620 | 8 / 1,620 | 3 / 126 (7.8%) | 76.7% |
| resmgr | 15 | 3,058 | 15 / 3,058 | 8 / 1,843 (60.3%) | 94.0% |
| result | 29 | 14,886 | 29 / 14,886 | 29 / 14,886 (100.0%) | 100.0% |
| scanner | 15 | 6,011 | 15 / 6,011 | 3 / 349 (5.8%) | 86.5% |
| screen | 10 | 7,341 | 10 / 7,341 | 10 / 7,341 (100.0%) | 100.0% |
| screenio | 20 | 6,095 | 20 / 6,095 | 0 / 0 (0.0%) | 61.9% |
| sensor | 2 | 1,249 | 2 / 1,249 | 1 / 600 (48.0%) | 96.9% |
| shields | 2 | 971 | 2 / 971 | 2 / 971 (100.0%) | 100.0% |
| shiploop | 13 | 2,283 | 13 / 2,283 | 12 / 459 (20.1%) | 70.6% |
| sounds | 33 | 8,142 | 33 / 8,142 | 3 / 100 (1.2%) | 43.1% |
| space | 18 | 10,206 | 18 / 10,206 | 3 / 1,286 (12.6%) | 76.6% |
| spcutil | 10 | 10,387 | 10 / 10,387 | 2 / 183 (1.8%) | 85.3% |
| speeches | 11 | 2,573 | 11 / 2,573 | 2 / 107 (4.2%) | 66.5% |
| sprite | 67 | 15,127 | 65 / 14,875 | 19 / 1,099 (7.3%) | 58.2% |
| stars | 6 | 837 | 6 / 837 | 6 / 837 (100.0%) | 100.0% |
| sttng | 5 | 1,535 | 5 / 1,535 | 4 / 288 (18.8%) | 89.4% |
| sttng3d | 15 | 1,226 | 15 / 1,226 | 12 / 591 (48.2%) | 86.6% |
| tactics | 45 | 12,408 | 45 / 12,408 | 16 / 1,503 (12.1%) | 74.9% |
| talk | 6 | 3,676 | 6 / 3,676 | 0 / 0 (0.0%) | 65.4% |
| texture | 33 | 20,380 | 33 / 20,380 | 6 / 564 (2.8%) | 66.8% |
| transprm | 33 | 17,126 | 31 / 14,408 | 3 / 240 (1.4%) | 67.7% |
| tricord | 14 | 6,442 | 14 / 6,442 | 3 / 111 (1.7%) | 82.3% |
| trigger | 16 | 4,581 | 16 / 4,581 | 16 / 4,581 (100.0%) | 100.0% |
| units | 15 | 4,672 | 15 / 4,672 | 3 / 230 (4.9%) | 62.3% |
| universe | 49 | 13,169 | 49 / 13,169 | 11 / 609 (4.6%) | 75.9% |
| univrtns | 7 | 1,818 | 7 / 1,818 | 6 / 1,124 (61.8%) | 96.0% |
| util | 52 | 7,617 | 52 / 7,617 | 20 / 1,282 (16.8%) | 82.1% |
| viewscr | 16 | 4,638 | 16 / 4,638 | 5 / 263 (5.7%) | 73.9% |
| weapons | 28 | 14,400 | 28 / 14,400 | 5 / 735 (5.1%) | 77.4% |
| win | 79 | 21,678 | 78 / 21,646 | 30 / 3,674 (16.9%) | 81.7% |

#### Library families

| Scope | Entries | Original span bytes | Measured entries / bytes | Normalized exact entries / bytes | Weighted instruction similarity |
|---|---:|---:|---:|---:|---:|
| catalog-data | 3 | 80 | 0 / 0 | 0 / 0 (0.0%) | 0.0% |
| dos-video-chipset | 2 | 1,363 | 2 / 1,363 | 1 / 707 (51.9%) | 97.8% |
| fvf-video-codec | 59 | 24,231 | 59 / 24,231 | 54 / 21,491 (88.7%) | 96.1% |
| hmi-sos | 76 | 11,237 | 0 / 0 | 0 / 0 (0.0%) | 0.0% |
| renderer-geometry-images | 166 | 35,606 | 137 / 26,258 | 112 / 12,754 (35.8%) | 65.4% |
| renderer-rasterizer | 222 | 87,899 | 1 / 9 | 1 / 9 (0.0%) | 0.0% |
| scitech-uvbelib | 12 | 2,282 | 2 / 1,173 | 0 / 0 (0.0%) | 13.5% |
| unattributed-runtime | 495 | 42,314 | 3 / 285 | 2 / 157 (0.4%) | 0.7% |
| watcom-identified | 70 | 5,045 | 0 / 0 | 0 / 0 (0.0%) | 0.0% |

The library band has 901 unmeasured catalog entries totaling 156,738 span bytes. All are covered by original-copy ranges in the fresh link. Much of HMI SOS, the rasterizer, parts of the geometry/image library, and the runtime still depend on the original overlay. `platform/dos/uvbelib.cpp` builds the two indexed public routines and also emits unindexed helpers. The original VBE entry ranges and the FVF source's `0xb41f0` extent can coexist with fallbacks in the link, so compiled coverage and link binding are separate measurements.

### Segments and fresh link

| Original range | Bytes | Finding |
|---|---|---|
| `0x0–0x352a4` | 217,764 | Outer DOS MZ program and bound extender. No corresponding source segment was measured. |
| File offset `0x352a4–0x38194` | 12,016 | Inner MZ and bound executable material before the LE header. LE headers, page maps, fixup records and file container layout are outside function matching. |
| `0x10000–0xb0acc` | 658,124 | Game-band portion of the executable LE object. Catalog spans cover 650,681 bytes. Full assembly checks account for another 222 bytes beyond those spans. The gap ledger accounts for the remaining 7,221 bytes. |
| `0xb0acc–0xe889a` | 228,814 | Library-band portion of that object. Catalog entries cover 209,346 distinct bytes. Full assembly checks add 396 bytes beyond those spans. The gap ledger accounts for the remaining 19,072 bytes. |
| `0xf0000–0x2621b0` | 1,515,952 | LE data through the stack boundary. 627,939 bytes are file-backed across the data pages and the rest are zero-initialized. The hybrid copies the whole range as ORIGDATA. |
| `0x2621b0–0x2721b0` | 65,536 | Stack represented by a fresh STACK segment of the original size. |

There are 711 overlapping library catalog bytes, chiefly `0xbc8e8–0xbcbcf` overlapping the entry at `0xbc908`. The layout totals use address unions. The function tables use catalog span sums. Thirteen zero-size overrides in `extra_funcs.tsv` mark switch cases or labels and are excluded from the function denominator. The memory interval `0xe889a–0xf0000` separates the two original LE objects.

The fresh [link_trek.py](../tools/src/link_trek.py) run used all 160 objects. Its source-only command sets `nodefaultlibs` and `undefsok`. Its warning output contains 3,817 distinct unresolved names and 39 duplicate-definition warnings. Rebuilding the hybrid with [image_obj.py](../tools/src/image_obj.py) reduces unresolved names to **three** with the same 39 duplicate warnings. The raw linker log names `image_get_ext` in `3d/load3d.c`, and the `ReplayMenu` constructor and destructor referenced by `bridge_near.cpp`. The summary counts two because the latter names both begin with `near`. The likely original `image_get_ext` body at `0xbeb60` is in a copied library range, but the call still lacks a binding in this build. WLINK returned zero with unresolved references permitted. Runtime execution was outside this audit.

The fresh hybrid copies **9,562 game-band bytes** and **185,082 library-band bytes** by original-address union. In the 152 copied segments checked against the linked map, data has **zero** differences outside original LE fixup sites. Code has **2,914** differences outside those sites. All 2,914 changed bytes are in rewritten relative branch displacements. Of these, 1,256 lead to the expected copied address and 1,658 lead outside copied ranges, where compiled destination identity remains unverified. All 10,279 original LE fixups with targets in copied ranges point to mapped copies in the fresh link. The binary audited here has SHA-256 `eb7ee254f85ffa1f947effd4ec417ce65349c6c120058d83fb8e7d694efa2db7`.

Copy ranges overlap compiled entries, including `0x104bd` (admin menu), `0x42d14` (inline data interpreted as code by the catalog), `0xbb504` / `0xbbbe8` (rendering), and `0xbd12c` / `0xbde24` / `0xbe0ac` (raster entries). The map also reports duplicate compiled symbols. A matched object body alone cannot establish which implementation the linker chose.

<details>
<summary>152 original-copy segments and linked addresses</summary>

| Segment | Original range | Linked VA | Bytes | Unequal bytes outside original LE fixups |
|---|---|---|---:|---:|
| `ORIGI104bd` | `0x104bd–0x10593` | `0x3d40c` | 214 | 21 |
| `ORIGC260aa` | `0x260aa–0x26180` | `0x3d4e2` | 214 | 0 |
| `ORIGC276ca` | `0x276ca–0x27714` | `0x3bf82` | 74 | 8 |
| `ORIGC3d1f6` | `0x3d1f6–0x3d380` | `0x3dfd6` | 394 | 14 |
| `ORIGI42d14` | `0x42d14–0x42d34` | `0x3bfcc` | 32 | 0 |
| `ORIGC4af4e` | `0x4af4e–0x4c29a` | `0x3bfec` | 4,940 | 357 |
| `ORIGC506a0` | `0x506a0–0x50900` | `0x3e27c` | 608 | 0 |
| `ORIGC5231c` | `0x5231c–0x52370` | `0x3d338` | 84 | 0 |
| `ORIGC6773f` | `0x6773f–0x677bf` | `0x3d38c` | 128 | 8 |
| `ORIGC696db` | `0x696db–0x6a0f9` | `0x3d5b8` | 2,590 | 271 |
| `ORIGC7ca4d` | `0x7ca4d–0x7cb69` | `0x3e160` | 284 | 15 |
| `ORIGLb0acc` | `0xb0acc–0xb2038` | `0x1091e` | 5,484 | 261 |
| `ORIGLb204e` | `0xb204e–0xb20b4` | `0x11e8a` | 102 | 0 |
| `ORIGLIB` | `0xb2533–0xb2e51` | `0x10000` | 2,334 | 51 |
| `ORIGLb322c` | `0xb322c–0xb3248` | `0x11ef0` | 28 | 0 |
| `ORIGLb379b` | `0xb379b–0xb41f0` | `0x11f0c` | 2,645 | 0 |
| `ORIGLb4811` | `0xb4811–0xb4820` | `0x12961` | 15 | 0 |
| `ORIGLb4889` | `0xb4889–0xb4890` | `0x12970` | 7 | 0 |
| `ORIGLb4a9a` | `0xb4a9a–0xb4aa0` | `0x12977` | 6 | 0 |
| `ORIGLb4b6a` | `0xb4b6a–0xb4b70` | `0x1297d` | 6 | 0 |
| `ORIGLb4c5a` | `0xb4c5a–0xb4c60` | `0x12983` | 6 | 0 |
| `ORIGLb4c68` | `0xb4c68–0xb4c70` | `0x12989` | 8 | 0 |
| `ORIGLb4ce4` | `0xb4ce4–0xb4cf0` | `0x12991` | 12 | 0 |
| `ORIGLb4f5b` | `0xb4f5b–0xb77d0` | `0x1299d` | 10,357 | 207 |
| `ORIGLb79a5` | `0xb79a5–0xb79a8` | `0x15212` | 3 | 0 |
| `ORIGLb7bef` | `0xb7bef–0xb7bf0` | `0x15215` | 1 | 0 |
| `ORIGLb7dc7` | `0xb7dc7–0xb7ee8` | `0x15216` | 289 | 0 |
| `ORIGLb7eff` | `0xb7eff–0xb7f00` | `0x15337` | 1 | 0 |
| `ORIGLb7f17` | `0xb7f17–0xb7f60` | `0x15338` | 73 | 4 |
| `ORIGLb8001` | `0xb8001–0xb8004` | `0x15381` | 3 | 0 |
| `ORIGLb80ba` | `0xb80ba–0xb80bc` | `0x15384` | 2 | 0 |
| `ORIGLb818f` | `0xb818f–0xb81ec` | `0x15386` | 93 | 8 |
| `ORIGLb8225` | `0xb8225–0xb8228` | `0x153e3` | 3 | 0 |
| `ORIGLb824d` | `0xb824d–0xb8250` | `0x153e6` | 3 | 0 |
| `ORIGLb83b6` | `0xb83b6–0xb83b8` | `0x153e9` | 2 | 0 |
| `ORIGLb84b6` | `0xb84b6–0xb84b8` | `0x153eb` | 2 | 0 |
| `ORIGLb850d` | `0xb850d–0xb8510` | `0x153ed` | 3 | 0 |
| `ORIGLb85f9` | `0xb85f9–0xb884c` | `0x153f0` | 595 | 20 |
| `ORIGLb88a7` | `0xb88a7–0xb88a8` | `0x15643` | 1 | 0 |
| `ORIGLb88a9` | `0xb88a9–0xb8910` | `0x15644` | 103 | 0 |
| `ORIGLb8911` | `0xb8911–0xb8934` | `0x156ab` | 35 | 0 |
| `ORIGLb8935` | `0xb8935–0xb8958` | `0x156ce` | 35 | 0 |
| `ORIGLb8959` | `0xb8959–0xb89dc` | `0x156f1` | 131 | 28 |
| `ORIGLb89dd` | `0xb89dd–0xb8a24` | `0x15774` | 71 | 0 |
| `ORIGLb8a25` | `0xb8a25–0xb8ab8` | `0x157bb` | 147 | 0 |
| `ORIGLb8ab9` | `0xb8ab9–0xb8ddc` | `0x1584e` | 803 | 0 |
| `ORIGLb8ddd` | `0xb8ddd–0xb8e30` | `0x15b71` | 83 | 0 |
| `ORIGLb8e31` | `0xb8e31–0xb8e64` | `0x15bc4` | 51 | 0 |
| `ORIGLb8e65` | `0xb8e65–0xb8f30` | `0x15bf7` | 203 | 0 |
| `ORIGLb8f31` | `0xb8f31–0xb922c` | `0x15cc2` | 763 | 61 |
| `ORIGLb9303` | `0xb9303–0xb9304` | `0x15fbd` | 1 | 0 |
| `ORIGLb93ed` | `0xb93ed–0xb93f0` | `0x15fbe` | 3 | 0 |
| `ORIGLb94c7` | `0xb94c7–0xb94d0` | `0x15fc1` | 9 | 0 |
| `ORIGLb94d6` | `0xb94d6–0xb94d8` | `0x15fca` | 2 | 0 |
| `ORIGLb9503` | `0xb9503–0xb9504` | `0x15fcc` | 1 | 0 |
| `ORIGLb966a` | `0xb966a–0xb966c` | `0x15fcd` | 2 | 0 |
| `ORIGLb968a` | `0xb968a–0xb968c` | `0x15fcf` | 2 | 0 |
| `ORIGLb96ad` | `0xb96ad–0xb96b0` | `0x15fd1` | 3 | 0 |
| `ORIGLb96d1` | `0xb96d1–0xb96f8` | `0x15fd4` | 39 | 0 |
| `ORIGLb9743` | `0xb9743–0xb9744` | `0x15ffb` | 1 | 0 |
| `ORIGLb97d9` | `0xb97d9–0xb97dc` | `0x15ffc` | 3 | 0 |
| `ORIGLb97dd` | `0xb97dd–0xb9860` | `0x15fff` | 131 | 0 |
| `ORIGLb9861` | `0xb9861–0xb98e8` | `0x16082` | 135 | 16 |
| `ORIGLb98e9` | `0xb98e9–0xb992c` | `0x16109` | 67 | 0 |
| `ORIGLb992d` | `0xb992d–0xb99b4` | `0x1614c` | 135 | 4 |
| `ORIGLb9b75` | `0xb9b75–0xb9b80` | `0x161d3` | 11 | 0 |
| `ORIGLb9b81` | `0xb9b81–0xb9bb0` | `0x161de` | 47 | 0 |
| `ORIGLb9c29` | `0xb9c29–0xb9dc8` | `0x1620d` | 415 | 62 |
| `ORIGLb9fad` | `0xb9fad–0xb9fc0` | `0x163ac` | 19 | 4 |
| `ORIGLb9fc1` | `0xb9fc1–0xba034` | `0x163bf` | 115 | 6 |
| `ORIGLba035` | `0xba035–0xba05c` | `0x16432` | 39 | 0 |
| `ORIGLba05d` | `0xba05d–0xba070` | `0x16459` | 19 | 4 |
| `ORIGLba095` | `0xba095–0xba098` | `0x1646c` | 3 | 0 |
| `ORIGLba221` | `0xba221–0xba3e4` | `0x1646f` | 451 | 113 |
| `ORIGLba3e5` | `0xba3e5–0xba444` | `0x16632` | 95 | 7 |
| `ORIGLba445` | `0xba445–0xba4a4` | `0x16691` | 95 | 28 |
| `ORIGLba96b` | `0xba96b–0xba96c` | `0x166f0` | 1 | 0 |
| `ORIGLba9f2` | `0xba9f2–0xba9f4` | `0x166f1` | 2 | 0 |
| `ORIGLbaa6e` | `0xbaa6e–0xbaa70` | `0x166f3` | 2 | 0 |
| `ORIGLbaa71` | `0xbaa71–0xbaaa0` | `0x166f5` | 47 | 4 |
| `ORIGLbaaa1` | `0xbaaa1–0xbaacc` | `0x16724` | 43 | 11 |
| `ORIGLbadb2` | `0xbadb2–0xbb0a0` | `0x1674f` | 750 | 174 |
| `ORIGLbb13d` | `0xbb13d–0xbb140` | `0x16a3d` | 3 | 0 |
| `ORIGLbb1c1` | `0xbb1c1–0xbb1c4` | `0x16a40` | 3 | 0 |
| `ORIGLbb1f3` | `0xbb1f3–0xbb1f4` | `0x16a43` | 1 | 0 |
| `ORIGLbb1f5` | `0xbb1f5–0xbb230` | `0x16a44` | 59 | 7 |
| `ORIGLbb231` | `0xbb231–0xbb24c` | `0x16a7f` | 27 | 0 |
| `ORIGLbb24d` | `0xbb24d–0xbb2b8` | `0x16a9a` | 107 | 6 |
| `ORIGLbb2b9` | `0xbb2b9–0xbb2fc` | `0x16b05` | 67 | 4 |
| `ORIGLbb383` | `0xbb383–0xbb384` | `0x16b48` | 1 | 0 |
| `ORIGLbb3fe` | `0xbb3fe–0xbb400` | `0x16b49` | 2 | 0 |
| `ORIGLbb42f` | `0xbb42f–0xbb430` | `0x16b4b` | 1 | 0 |
| `ORIGLbb431` | `0xbb431–0xbb45c` | `0x16b4c` | 43 | 12 |
| `ORIGLbb45d` | `0xbb45d–0xbb468` | `0x16b77` | 11 | 0 |
| `ORIGLbb469` | `0xbb469–0xbb480` | `0x16b82` | 23 | 0 |
| `ORIGLbb48b` | `0xbb48b–0xbb48c` | `0x16b99` | 1 | 0 |
| `ORIGLbb496` | `0xbb496–0xbb498` | `0x16b9a` | 2 | 0 |
| `ORIGLbb4ca` | `0xbb4ca–0xbb4cc` | `0x16b9c` | 2 | 0 |
| `ORIGLbb502` | `0xbb502–0xbb504` | `0x16b9e` | 2 | 0 |
| `ORIGIbb504` | `0xbb504–0xbb638` | `0x3e4dc` | 308 | 28 |
| `ORIGLbb655` | `0xbb655–0xbb658` | `0x16ba0` | 3 | 0 |
| `ORIGLbb675` | `0xbb675–0xbb678` | `0x16ba3` | 3 | 0 |
| `ORIGLbb679` | `0xbb679–0xbb69c` | `0x16ba6` | 35 | 0 |
| `ORIGLbb6c9` | `0xbb6c9–0xbb74c` | `0x16bc9` | 131 | 14 |
| `ORIGLbb7eb` | `0xbb7eb–0xbb7ec` | `0x16c4c` | 1 | 0 |
| `ORIGLbbbd3` | `0xbbbd3–0xbbbe8` | `0x16c4d` | 21 | 0 |
| `ORIGIbbbe8` | `0xbbbe8–0xbc8d3` | `0x3e610` | 3,307 | 75 |
| `ORIGLbc8d3` | `0xbc8d3–0xbc8e8` | `0x16c62` | 21 | 0 |
| `ORIGLbc8e9` | `0xbc8e9–0xbcbd0` | `0x16c77` | 743 | 28 |
| `ORIGLbcbd1` | `0xbcbd1–0xbcbdc` | `0x16f5e` | 11 | 0 |
| `ORIGLbcc67` | `0xbcc67–0xbcc68` | `0x16f69` | 1 | 0 |
| `ORIGLbccf6` | `0xbccf6–0xbccf8` | `0x16f6a` | 2 | 0 |
| `ORIGLbcd32` | `0xbcd32–0xbcd34` | `0x16f6c` | 2 | 0 |
| `ORIGLbcd66` | `0xbcd66–0xbcd68` | `0x16f6e` | 2 | 0 |
| `ORIGLbcd6d` | `0xbcd6d–0xbcd70` | `0x16f70` | 3 | 0 |
| `ORIGLbceb5` | `0xbceb5–0xbceb8` | `0x16f73` | 3 | 0 |
| `ORIGLbcfc5` | `0xbcfc5–0xbcfc8` | `0x16f76` | 3 | 0 |
| `ORIGLbd0fd` | `0xbd0fd–0xbd12c` | `0x16f79` | 47 | 0 |
| `ORIGIbd12c` | `0xbd12c–0xbd1d7` | `0x3f2fb` | 171 | 16 |
| `ORIGLbd1d7` | `0xbd1d7–0xbd1d8` | `0x16fa8` | 1 | 0 |
| `ORIGLbd487` | `0xbd487–0xbd488` | `0x16fa9` | 1 | 0 |
| `ORIGLbd589` | `0xbd589–0xbd58c` | `0x16faa` | 3 | 0 |
| `ORIGLbd7e6` | `0xbd7e6–0xbd7e8` | `0x16fad` | 2 | 0 |
| `ORIGLbd8a4` | `0xbd8a4–0xbd8b0` | `0x16faf` | 12 | 0 |
| `ORIGLbd8fa` | `0xbd8fa–0xbd8fc` | `0x16fbb` | 2 | 0 |
| `ORIGLbd967` | `0xbd967–0xbd968` | `0x16fbd` | 1 | 0 |
| `ORIGLbd969` | `0xbd969–0xbd9bc` | `0x16fbe` | 83 | 0 |
| `ORIGLbd9d2` | `0xbd9d2–0xbd9d4` | `0x17011` | 2 | 0 |
| `ORIGLbda55` | `0xbda55–0xbda58` | `0x17013` | 3 | 0 |
| `ORIGLbda59` | `0xbda59–0xbdac4` | `0x17016` | 107 | 4 |
| `ORIGLbdbce` | `0xbdbce–0xbdbd0` | `0x17081` | 2 | 0 |
| `ORIGLbdc5d` | `0xbdc5d–0xbdc60` | `0x17083` | 3 | 0 |
| `ORIGLbddf1` | `0xbddf1–0xbde24` | `0x17086` | 51 | 0 |
| `ORIGIbde24` | `0xbde24–0xbe07b` | `0x3f3a6` | 599 | 0 |
| `ORIGLbe07b` | `0xbe07b–0xbe0ac` | `0x170b9` | 49 | 0 |
| `ORIGIbe0ac` | `0xbe0ac–0xbe303` | `0x3f5fd` | 599 | 0 |
| `ORIGLbe303` | `0xbe303–0xbe304` | `0x170ea` | 1 | 0 |
| `ORIGLbe3a5` | `0xbe3a5–0xbe3a8` | `0x170eb` | 3 | 0 |
| `ORIGLbe439` | `0xbe439–0xbe43c` | `0x170ee` | 3 | 0 |
| `ORIGLbe502` | `0xbe502–0xbe504` | `0x170f1` | 2 | 0 |
| `ORIGLbe5c5` | `0xbe5c5–0xbe5c8` | `0x170f3` | 3 | 0 |
| `ORIGLbe65e` | `0xbe65e–0xbe660` | `0x170f6` | 2 | 0 |
| `ORIGLbe756` | `0xbe756–0xbe758` | `0x170f8` | 2 | 0 |
| `ORIGLbe7fa` | `0xbe7fa–0xbe7fc` | `0x170fa` | 2 | 0 |
| `ORIGLbe89e` | `0xbe89e–0xbe8a0` | `0x170fc` | 2 | 0 |
| `ORIGLbe8f2` | `0xbe8f2–0xbe8f4` | `0x170fe` | 2 | 0 |
| `ORIGLbe949` | `0xbe949–0xbe94c` | `0x17100` | 3 | 0 |
| `ORIGLbe981` | `0xbe981–0xbe984` | `0x17103` | 3 | 0 |
| `ORIGLbe9c6` | `0xbe9c6–0xbe9c8` | `0x17106` | 2 | 0 |
| `ORIGLbe9ed` | `0xbe9ed–0xc8670` | `0x17108` | 40,067 | 579 |
| `ORIGLc8679` | `0xc8679–0xe3870` | `0x20d8b` | 111,095 | 374 |
| `ORIGDATA` | `0xf0000–0x2621b0` | `0x110000` | 1,515,952 | 0 |

</details>

#### Full assembly sections

| Translation unit | Original range | Bytes | Indexed labels | Differences |
|---|---|---|---|---|
| [fvfcodec.asm](platform/dos/fvfcodec.asm) | `0xe3870–0xe889a` | 20,522 | 49 | 0 after relocation masking, 1,515 raw offset bytes |
| [lowlevel.asm](platform/dos/lowlevel.asm) | `0x329b0–0x36e54` | 17,572 | 162 | 0 after relocation masking, 2,610 raw offset bytes |

Every public label in each assembly file has the same object-to-original delta. The relocation byte locations also coincide. These two comparisons include data, filler and code between indexed labels, with no byte differences outside relocation sites. Targets have not been compared.

### Assembly differences

Each line identifies the first normalized byte difference and the instruction or bytes at that position. The two instruction offsets are relative to their own bodies. The original/compiled spans in the tables below are normalized lengths. A short initial edit can shift all later offsets, so this first difference records evidence rather than attributing the entire mismatch. Data embedded in code can decode as apparent instructions. Similarity is the existing verifier's normalized instruction score.

The static call/global comparison using [semantic_check.py](../tools/src/semantic_check.py) covers all 1,856 selected game addresses. It reports 1,484 matching fingerprints, 225 differences with resolved names and 147 entries with unresolved symbol names. Counts and call order are static evidence. The comparator uses the baseline catalog extents and can miss changes in operands or computed targets. Prioritize a missing/extra call or different global over raw stack-frame or register-allocation churn.
#### Largest game-code losses by original bytes × (1 − similarity)

| VA | Function | Original/compiled | Similarity | First change, original → compiled |
|---|---|---|---|---|
| `0x98384` | `help_polygonal_problems_attributed` | 4561/4859 | 0.5795 | +0x8 `+0x6 sub esp, 0x258 [81 ec 58 02 00 00]` → `+0x6 sub esp, 0x248 [81 ec 48 02 00 00]` |
| `0x8c86c` | `space_flight_keys` | 4868/4291 | 0.6245 | +0x8 `+0x6 sub esp, 0xec [81 ec ec 00 00 00]` → `+0x6 sub esp, 0xa0 [81 ec a0 00 00 00]` |
| `0x52fcc` | `astgrid_drawselgrids_screen_points` | 3621/3522 | 0.4985 | +0x8 `+0x6 sub esp, 0x58 [81 ec 58 00 00 00]` → `+0x6 sub esp, 0x64 [81 ec 64 00 00 00]` |
| `0x2678a` | `sprite_2678a` | 3522/3586 | 0.5140 | +0x8 `+0x6 sub esp, 0xa0 [81 ec a0 00 00 00]` → `+0x6 sub esp, 0xa4 [81 ec a4 00 00 00]` |
| `0x39e0a` | `awayteam_39e0a` | 4305/4249 | 0.6653 | +0x8 `+0x6 sub esp, 0x110 [81 ec 10 01 00 00]` → `+0x6 sub esp, 0x10c [81 ec 0c 01 00 00]` |
| `0x6c603` | `mech_6c603` | 2308/2195 | 0.4976 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` |
| `0x52454` | `astgrid_drawgrids_screen_points` | 2473/2488 | 0.5562 | +0x8 `+0x6 sub esp, 0x54 [81 ec 54 00 00 00]` → `+0x6 sub esp, 0x60 [81 ec 60 00 00 00]` |
| `0x50f54` | `astromap_50f54` | 2893/3177 | 0.6212 | +0x8 `+0x6 sub esp, 0x7c [81 ec 7c 00 00 00]` → `+0x6 sub esp, 0x98 [81 ec 98 00 00 00]` |
| `0x62be4` | `energize_teffect_spr` | 1681/1864 | 0.3507 | +0x8 `+0x6 sub esp, 0x54 [83 ec 54]` → `+0x6 sub esp, 0x74 [83 ec 74]` |
| `0x6d830` | `damage_apply_beam_hit` | 1735/1598 | 0.3975 | +0x8 `+0x6 sub esp, 0x8c [81 ec 8c 00 00 00]` → `+0x6 sub esp, 0x88 [81 ec 88 00 00 00]` |
| `0x8bc67` | `texture_8bc67` | 1950/2507 | 0.4882 | +0x8 `+0x6 sub esp, 0xac [81 ec ac 00 00 00]` → `+0x6 sub esp, 0xc0 [81 ec c0 00 00 00]` |
| `0x72df2` | `ship_reactor_tick` | 1470/1608 | 0.3624 | +0x8 `+0x6 sub esp, 0x48 [81 ec 48 00 00 00]` → `+0x6 sub esp, 0x54 [81 ec 54 00 00 00]` |

#### Game-band differences

<details>
<summary>1,076 indexed differences, including alternate builds</summary>

| VA | Function | Source | Original/compiled | Similarity | First change, original → compiled | Selection |
|---|---|---|---|---|---|---|
| `0x10003` | `adminmnu_10003` | [main/adminmnu_near_opt.cpp](main/adminmnu_near_opt.cpp) | 13/94 | 0.0000 | +0x0 `+0x0 nop [90]` → `+0x0 push ebx [53]` | alternate |
| `0x10081` | `load_savegame` | [main/adminmnu_near.cpp](main/adminmnu_near.cpp) | 484/515 | 0.8959 | +0x8 `+0x6 sub esp, 0x218 [81 ec 18 02 00 00]` → `+0x6 sub esp, 0x21c [81 ec 1c 02 00 00]` | alternate |
| `0x10265` | `write_savegame` | [main/adminmnu_near.cpp](main/adminmnu_near.cpp) | 600/643 | 0.9293 | +0x8 `+0x6 sub esp, 0x21c [81 ec 1c 02 00 00]` → `+0x6 sub esp, 0x220 [81 ec 20 02 00 00]` | alternate |
| `0x104bd` | `adminmnu_104bd` | [main/adminmnu_near.cpp](main/adminmnu_near.cpp) | 214/200 | 0.8095 | +0xc `+0xc mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0xc call 0x11 [e8 00 00 00 00]` | alternate |
| `0x10593` | `adminmnu_10593` | [main/adminmnu_near.cpp](main/adminmnu_near.cpp) | 299/253 | 0.7636 | +0xc `+0xc mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0xc call 0x11 [e8 00 00 00 00]` | alternate |
| `0x10793` | `adminmnu_select_sound_volume` | [main/adminmnu_near.cpp](main/adminmnu_near.cpp) | 126/129 | 0.9429 | +0x2a `+0x2a cmp byte ptr [0], 4 [80 3d 00 00 00 00 04]` → `+0x2a xor eax, eax [31 c0]` | alternate |
| `0x1093f` | `adminmnu_press_enter_save` | [main/adminmnu_near.cpp](main/adminmnu_near.cpp) | 1351/1326 | 0.6117 | +0x8 `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x10e86` | `adminmnu_10e86` | [main/adminmnu_near.cpp](main/adminmnu_near.cpp) | 217/223 | 0.8533 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x10f5f` | `adminmnu_10f5f` | [main/adminmnu_near.cpp](main/adminmnu_near.cpp) | 1083/1034 | 0.7362 | +0x8 `+0x6 sub esp, 0x5c [81 ec 5c 00 00 00]` → `+0x6 sub esp, 0x50 [81 ec 50 00 00 00]` | alternate |
| `0x1139a` | `adminmnu_1139a` | [main/adminmnu_near.cpp](main/adminmnu_near.cpp) | 612/628 | 0.8245 | +0xc `+0xc mov eax, 0x12 [b8 12 00 00 00]` → `+0xc push 0x12 [6a 12]` | alternate |
| `0x115fe` | `adminmnu_115fe` | [main/adminmnu_near.cpp](main/adminmnu_near.cpp) | 2056/1961 | 0.8270 | +0x8 `+0x6 sub esp, 0xb4 [81 ec b4 00 00 00]` → `+0x6 sub esp, 0xb0 [81 ec b0 00 00 00]` | alternate |
| `0x11e06` | `adminmnu_11e06` | [main/adminmnu_near.cpp](main/adminmnu_near.cpp) | 64/65 | 0.7556 | +0xc `+0xc mov eax, dword ptr [0] [a1 00 00 00 00]` → `+0xc xor eax, eax [31 c0]` | alternate |
| `0x11e46` | `adminmnu_11e46` | [main/adminmnu_near.cpp](main/adminmnu_near.cpp) | 455/489 | 0.5376 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x1200d` | `adminmnu_title` | [main/adminmnu_near.cpp](main/adminmnu_near.cpp) | 1148/1143 | 0.8278 | +0x8 `+0x6 sub esp, 0x178 [81 ec 78 01 00 00]` → `+0x6 sub esp, 0x16c [81 ec 6c 01 00 00]` | alternate |
| `0x124fc` | `adminmnu_bind_doubling_option` | [main/adminmnu_near.cpp](main/adminmnu_near.cpp) | 27/27 | 0.8800 | +0xc `+0xc mov dword ptr [0], 0 [c7 05 00 00 00 00 00 00 00 00]` → `+0xc mov eax, 0 [b8 00 00 00 00]` | alternate |
| `0x12517` | `config_read` | [main/config.cpp](main/config.cpp) | 1472/1275 | 0.6493 | +0x8 `+0x6 sub esp, 0x684 [81 ec 84 06 00 00]` → `+0x6 sub esp, 0x67c [81 ec 7c 06 00 00]` | alternate |
| `0x12ad7` | `config_write_defaults` | [main/config.cpp](main/config.cpp) | 893/889 | 0.9365 | +0x8 `+0x6 sub esp, 0xb4 [81 ec b4 00 00 00]` → `+0x6 sub esp, 0xb8 [81 ec b8 00 00 00]` | alternate |
| `0x12e8c` | `config_return_to_ship` | [main/config.cpp](main/config.cpp) | 782/749 | 0.8104 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x1319a` | `main_loop` | [main/shiploop.cpp](main/shiploop.cpp) | 1824/1711 | 0.6325 | +0x44 `+0x43 je 0x55 [74 10]` → `+0x43 je 0x56 [74 11]` | alternate |
| `0x13c99` | `startup_init` | [main/sttng.cpp](main/sttng.cpp) | 1247/1202 | 0.8691 | +0x24 `+0x22 lea eax, [ebp - 0xb8] [8d 85 48 ff ff ff]` → `+0x22 lea eax, [ebp - 0xd0] [8d 85 30 ff ff ff]` | alternate |
| `0x142e8` | `cpputils_show_credits` | [lib/cpputils_near.cpp](lib/cpputils_near.cpp) | 824/805 | 0.8600 | +0xa7 `+0xa7 mov eax, 8 [b8 08 00 00 00]` → `+0xa7 push 8 [6a 08]` | alternate |
| `0x14620` | `cpputils_end_game` | [lib/cpputils_near.cpp](lib/cpputils_near.cpp) | 152/149 | 0.9072 | +0x1c `+0x1c mov word ptr [0], 0x32 [66 c7 05 00 00 00 00 32 00]` → `+0x1c mov dword ptr [0], 0x1c70032 [c7 05 00 00 00 00 32 00 c7 01]` | alternate |
| `0x146b8` | `cpputils_run_ending` | [lib/cpputils_near.cpp](lib/cpputils_near.cpp) | 287/250 | 0.7865 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x14804` | `cpputils_14804` | [lib/cpputils_near_opt.cpp](lib/cpputils_near_opt.cpp) | 59/4 | 0.0000 | +0x0 `+0x0 push ebx [53]` → `+0x0 jmp 0 [eb fe]` | alternate |
| `0x14840` | `cpputils_14840` | [lib/cpputils_near_opt.cpp](lib/cpputils_near_opt.cpp) | 50/50 | 0.3333 | +0x0 `+0x0 mov eax, dword ptr [esp + 4] [8b 44 24 04]` → `+0x0 mov al, byte ptr [esp + 4] [8a 44 24 04]` | alternate |
| `0x14874` | `cpputils_14874` | [lib/cpputils_near_opt.cpp](lib/cpputils_near_opt.cpp) | 129/176 | 0.2883 | +0x3 `+0x3 push ebp [55]` → `+0x3 mov eax, dword ptr [esp + 0x10] [8b 44 24 10]` | alternate |
| `0x14910` | `cpputils_14910` | [lib/cpputils_near_opt.cpp](lib/cpputils_near_opt.cpp) | 81/80 | 0.6102 | +0x2 `+0x2 push edi [57]` → `+0x2 mov edx, dword ptr [0] [8b 15 00 00 00 00]` | alternate |
| `0x1499c` | `cpputils_1499c` | [lib/cpputils_near_opt.cpp](lib/cpputils_near_opt.cpp) | 217/328 | 0.4233 | +0x3 `+0x3 push ebp [55]` → `+0x3 sub esp, 4 [83 ec 04]` | alternate |
| `0x14a78` | `cpputils_14a78` | [lib/cpputils_near_opt.cpp](lib/cpputils_near_opt.cpp) | 26/28 | 0.1250 | +0x0 `+0x0 mov eax, dword ptr [0] [a1 00 00 00 00]` → `+0x0 mov eax, dword ptr [esp + 4] [8b 44 24 04]` | alternate |
| `0x14a94` | `cpputils_fill_rect` | [lib/cpputils_near_opt.cpp](lib/cpputils_near_opt.cpp) | 83/84 | 0.7059 | +0xd `+0xc mov ebx, dword ptr [esp + 0x18] [8b 5c 24 18]` → `+0xc mov esi, dword ptr [esp + 0x20] [8b 74 24 20]` | alternate |
| `0x14ae8` | `cpputils_14ae8` | [lib/cpputils_near_opt.cpp](lib/cpputils_near_opt.cpp) | 192/200 | 0.5263 | +0x5 `+0x4 mov esi, dword ptr [esp + 0x1c] [8b 74 24 1c]` → `+0x4 mov edi, dword ptr [esp + 0x1c] [8b 7c 24 1c]` | alternate |
| `0x14bb0` | `cpputils_14bb0` | [lib/cpputils_near_opt.cpp](lib/cpputils_near_opt.cpp) | 19/28 | 0.2857 | +0x0 `+0x0 mov edx, dword ptr [esp + 4] [8b 54 24 04]` → `+0x0 push ebx [53]` | alternate |
| `0x14bc4` | `cpputils_14bc4` | [lib/cpputils_near_opt.cpp](lib/cpputils_near_opt.cpp) | 44/44 | 0.5000 | +0xb `+0x9 mov bl, byte ptr [eax + 3] [8a 58 03]` → `+0x9 mov bl, byte ptr [eax + 2] [8a 58 02]` | alternate |
| `0x14bf0` | `cpputils_14bf0` | [lib/cpputils_near_opt.cpp](lib/cpputils_near_opt.cpp) | 55/45 | 0.6400 | +0x17 `+0x17 test eax, eax [85 c0]` → `+0x17 mov eax, dword ptr [0] [a1 00 00 00 00]` | alternate |
| `0x14c48` | `zip_open` | [lib/dounzip.cpp](lib/dounzip.cpp) | 1168/1156 | 0.9804 | +0x2e `+0x2d jne 0x76 [75 47]` → `+0x2d jne 0x74 [75 45]` | alternate |
| `0x15f90` | `zip_find` | [lib/dounzip.cpp](lib/dounzip.cpp) | 79/72 | 0.6486 | +0x2 `+0x2 push edi [57]` → `+0x2 mov esi, dword ptr [esp + 0x10] [8b 74 24 10]` | alternate |
| `0x1602c` | `zip_add_entry` | [lib/dounzip.cpp](lib/dounzip.cpp) | 644/624 | 0.8482 | +0x18 `+0x16 jl 0x141 [0f 8c 25 01 00 00]` → `+0x16 jl 0x144 [0f 8c 28 01 00 00]` | alternate |
| `0x162b0` | `zip_add_file` | [lib/dounzip.cpp](lib/dounzip.cpp) | 188/152 | 0.7051 | +0x19 `+0x18 mov edx, dword ptr [esp + 0x14] [8b 54 24 14]` → `+0x18 mov ebx, dword ptr [esp + 0x14] [8b 5c 24 14]` | alternate |
| `0x165e0` | `zip_fread` | [lib/dounzip.cpp](lib/dounzip.cpp) | 345/342 | 0.9720 | +0x60 `+0x5f je 0xc7 [74 66]` → `+0x5f je 0xc4 [74 63]` | alternate |
| `0x1673c` | `fonts_load` | [platform/dos/fvfaudio_near.cpp](platform/dos/fvfaudio_near.cpp) | 101/103 | 0.9730 | +0x0 `+0x0 push esi [56]` → `+0x0 push ebx [53]` | alternate |
| `0x167a1` | `fonts_free` | [platform/dos/fvfaudio_near.cpp](platform/dos/fvfaudio_near.cpp) | 73/75 | 0.8846 | +0x0 `+0x0 push esi [56]` → `+0x0 push ebx [53]` | alternate |
| `0x167ea` | `string_to_upper` | [platform/dos/fvfaudio_near.cpp](platform/dos/fvfaudio_near.cpp) | 58/64 | 0.8302 | +0x0 `+0x0 push esi [56]` → `+0x0 push ebx [53]` | alternate |
| `0x16824` | `string_fit_width` | [platform/dos/fvfaudio_near.cpp](platform/dos/fvfaudio_near.cpp) | 94/94 | 0.8219 | +0x22 `+0x20 mov eax, dword ptr [ebp - 8] [8b 45 f8]` → `+0x20 mov eax, dword ptr [ebp + 0x18] [8b 45 18]` | alternate |
| `0x16894` | `resource_size_unused` | [platform/dos/fvfaudio_near.cpp](platform/dos/fvfaudio_near.cpp) | 48/29 | 0.7179 | +0x1d `+0x1d add byte ptr [eax], al [00 00]` → `end of span` | alternate |
| `0x168c4` | `fvfaudio_168c4` | [platform/dos/fvfaudio_near_opt.cpp](platform/dos/fvfaudio_near_opt.cpp) | 386/376 | 0.7500 | +0x1e `+0x1c jle 0xd5 [0f 8e b3 00 00 00]` → `+0x1c jle 0xcb [0f 8e a9 00 00 00]` | alternate |
| `0x16a48` | `fvfaudio_16a48` | [platform/dos/fvfaudio_near_opt.cpp](platform/dos/fvfaudio_near_opt.cpp) | 94/94 | 0.6429 | +0x10 `+0xf mov ecx, dword ptr [ebx + 0x1b8] [8b 8b b8 01 00 00]` → `+0xf mov eax, dword ptr [ebx + 0x1b8] [8b 83 b8 01 00 00]` | alternate |
| `0x16cec` | `fvfaudio_16cec` | [platform/dos/fvfaudio_opt.cpp](platform/dos/fvfaudio_opt.cpp) | 363/272 | 0.3655 | +0x4 `+0x4 mov edi, dword ptr [0] [8b 3d 00 00 00 00]` → `+0x4 sub esp, 4 [83 ec 04]` | alternate |
| `0x16e58` | `fvfaudio_16e58` | [platform/dos/fvfaudio_near_opt.cpp](platform/dos/fvfaudio_near_opt.cpp) | 279/240 | 0.7613 | +0xe `+0xe jne 0x9b [0f 85 87 00 00 00]` → `+0xe jne 0x36 [75 26]` | alternate |
| `0x16fb4` | `fvfaudio_16fb4` | [platform/dos/fvfaudio_opt.cpp](platform/dos/fvfaudio_opt.cpp) | 200/192 | 0.4174 | +0x1 `+0x1 push edi [57]` → `+0x1 push esi [56]` | alternate |
| `0x17090` | `fvfaudio_17090` | [platform/dos/fvfaudio_near_opt.cpp](platform/dos/fvfaudio_near_opt.cpp) | 126/128 | 0.3714 | +0x1 `+0x1 push esi [56]` → `+0x1 push edi [57]` | alternate |
| `0x17110` | `fvfaudio_17110` | [platform/dos/fvfaudio_opt.cpp](platform/dos/fvfaudio_opt.cpp) | 73/72 | 0.6977 | +0x9 `+0x8 je 0x47 [74 3d]` → `+0x8 je 0x44 [74 3a]` | alternate |
| `0x17180` | `fvfaudio_17180` | [platform/dos/fvfaudio_near_opt.cpp](platform/dos/fvfaudio_near_opt.cpp) | 97/104 | 0.9508 | +0xc `+0xb je 0x5d [74 50]` → `+0xb je 0x61 [74 54]` | alternate |
| `0x171e4` | `fvfaudio_171e4` | [platform/dos/fvfaudio_near_opt.cpp](platform/dos/fvfaudio_near_opt.cpp) | 214/360 | 0.5350 | +0x1 `+0x1 push edi [57]` → `+0x1 push esi [56]` | alternate |
| `0x172bc` | `fvfaudio_172bc` | [platform/dos/fvfaudio_opt.cpp](platform/dos/fvfaudio_opt.cpp) | 44/44 | 0.7000 | +0x7 `+0x7 je 0x22 [74 19]` → `+0x7 jne 0x13 [75 0a]` | alternate |
| `0x172e8` | `fvfaudio_172e8` | [platform/dos/fvfaudio_opt.cpp](platform/dos/fvfaudio_opt.cpp) | 28/28 | 0.7143 | +0x14 `+0x14 jne 0xfffffefc [0f 85 e2 fe ff ff]` → `+0x14 je 0xffffffe6 [74 d0]` | alternate |
| `0x17304` | `fvf_pump_frame` | [platform/dos/fvfaudio_opt.cpp](platform/dos/fvfaudio_opt.cpp) | 117/121 | 0.6462 | +0x0 `+0x0 cmp byte ptr [0], 0 [80 3d 00 00 00 00 00]` → `+0x0 push ebx [53]` | alternate |
| `0x1737c` | `fvfaudio_1737c` | [platform/dos/fvfaudio_opt.cpp](platform/dos/fvfaudio_opt.cpp) | 237/168 | 0.2059 | +0x1 `+0x1 push esi [56]` → `+0x1 mov ecx, dword ptr [esp + 8] [8b 4c 24 08]` | alternate |
| `0x1746c` | `fvfaudio_1746c` | [platform/dos/fvfaudio_near_opt.cpp](platform/dos/fvfaudio_near_opt.cpp) | 556/860 | 0.1304 | +0x6 `+0x4 sub esp, 4 [83 ec 04]` → `+0x4 sub esp, 0x10 [83 ec 10]` | alternate |
| `0x17698` | `fvfaudio_17698` | [platform/dos/fvfaudio_opt.cpp](platform/dos/fvfaudio_opt.cpp) | 291/272 | 0.6303 | +0x1d `+0x1b je 0x11e [0f 84 fd 00 00 00]` → `+0x1b je 0x10b [0f 84 ea 00 00 00]` | alternate |
| `0x177bc` | `fvfaudio_177bc` | [platform/dos/fvfaudio_opt.cpp](platform/dos/fvfaudio_opt.cpp) | 249/216 | 0.3265 | +0x0 `+0x0 push esi [56]` → `+0x0 push ebx [53]` | alternate |
| `0x178b8` | `fvfaudio_178b8` | [platform/dos/fvfaudio_near_opt.cpp](platform/dos/fvfaudio_near_opt.cpp) | 51/44 | 0.8000 | +0x6 `+0x5 push 0x360 [68 60 03 00 00]` → `+0x5 push 0xf0f2b [68 2b 0f 0f 00]` | alternate |
| `0x178ec` | `fvfaudio_178ec` | [platform/dos/fvfaudio_near_opt.cpp](platform/dos/fvfaudio_near_opt.cpp) | 41/44 | 0.6452 | +0x2 `+0x1 mov eax, dword ptr [esp + 8] [8b 44 24 08]` → `+0x1 mov ebx, dword ptr [esp + 8] [8b 5c 24 08]` | alternate |
| `0x17918` | `fvfaudio_17918` | [platform/dos/fvfaudio_opt.cpp](platform/dos/fvfaudio_opt.cpp) | 133/140 | 0.5634 | +0x1 `+0x1 mov eax, dword ptr [0] [a1 00 00 00 00]` → `+0x1 push esi [56]` | alternate |
| `0x179a0` | `fvf_open` | [platform/dos/fvfaudio_near_opt.cpp](platform/dos/fvfaudio_near_opt.cpp) | 1582/1759 | 0.5450 | +0xd `+0xd mov ecx, 0x63 [b9 63 00 00 00]` → `+0xd mov edx, 0x63 [ba 63 00 00 00]` | alternate |
| `0x17fd0` | `fvfaudio_17fd0` | [platform/dos/fvfaudio_opt.cpp](platform/dos/fvfaudio_opt.cpp) | 125/112 | 0.8250 | +0x3 `+0x3 push ebp [55]` → `+0x3 cmp dword ptr [0], 0 [83 3d 00 00 00 00 00]` | alternate |
| `0x19024` | `inflate_dynamic` | [lib/inflate.cpp](lib/inflate.cpp) | 1888/1920 | 0.8977 | +0x6 `+0x4 sub esp, 0x2c [83 ec 2c]` → `+0x4 sub esp, 0x30 [83 ec 30]` | alternate |
| `0x19998` | `movie_table_load` | [lib/movie_near.cpp](lib/movie_near.cpp) | 821/1002 | 0.5521 | +0x8 `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` → `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` | alternate |
| `0x19d0a` | `saveio_videos` | [lib/movie_near.cpp](lib/movie_near.cpp) | 183/178 | 0.8264 | +0x11 `+0x10 je 0x6d [74 5b]` → `+0x10 je 0x69 [74 57]` | alternate |
| `0x19dc1` | `movie_filename_by_id` | [lib/movie_near.cpp](lib/movie_near.cpp) | 115/109 | 0.6420 | +0x13 `+0x13 jmp 0x18 [eb 03]` → `+0x13 mov eax, dword ptr [0] [a1 00 00 00 00]` | alternate |
| `0x19e34` | `movie_list_seen` | [lib/movie_near.cpp](lib/movie_near.cpp) | 141/130 | 0.7579 | +0x1c `+0x1c jmp 0x21 [eb 03]` → `+0x1c mov eax, dword ptr [ebp - 4] [8b 45 fc]` | alternate |
| `0x19ec1` | `movie_play_by_id` | [lib/movie_near.cpp](lib/movie_near.cpp) | 92/83 | 0.6875 | +0x13 `+0x13 jmp 0x18 [eb 03]` → `+0x13 mov eax, dword ptr [0] [a1 00 00 00 00]` | alternate |
| `0x19f1d` | `movie_mark_seen` | [lib/movie_near.cpp](lib/movie_near.cpp) | 97/88 | 0.7059 | +0x13 `+0x13 jmp 0x18 [eb 03]` → `+0x13 mov eax, dword ptr [0] [a1 00 00 00 00]` | alternate |
| `0x19f7e` | `movie_play_cinematic_sequence` | [lib/movie_near.cpp](lib/movie_near.cpp) | 584/599 | 0.7577 | +0x8 `+0x6 sub esp, 0x44 [81 ec 44 00 00 00]` → `+0x6 sub esp, 0x50 [81 ec 50 00 00 00]` | alternate |
| `0x1a1c6` | `movie_play` | [lib/movie_near.cpp](lib/movie_near.cpp) | 1590/1586 | 0.6685 | +0x36 `+0x36 je 0x62f [0f 84 f3 05 00 00]` → `+0x36 jne 0x47 [75 0f]` | alternate |
| `0x1a808` | `movie_static_init` | [lib/movie_near.cpp](lib/movie_near.cpp) | 84/70 | 0.8571 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x1a85c` | `newwins_icon_map` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 466/525 | 0.6923 | +0x8 `+0x6 sub esp, 0x12c [81 ec 2c 01 00 00]` → `+0x6 sub esp, 0x138 [81 ec 38 01 00 00]` | alternate |
| `0x1aa2e` | `newwins_1aa2e` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 130/122 | 0.8219 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x1aab0` | `newwins_1aab0` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 917/949 | 0.7832 | +0x8 `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` → `+0x6 sub esp, 0x40 [81 ec 40 00 00 00]` | alternate |
| `0x1ae45` | `newwins_1ae45` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 332/338 | 0.9347 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x1af91` | `newwins_1af91` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 405/402 | 0.9237 | +0x16 `+0x14 je 0x185 [0f 84 6b 01 00 00]` → `+0x14 je 0x182 [0f 84 68 01 00 00]` | alternate |
| `0x1b126` | `newwins_1b126` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 404/369 | 0.7454 | +0xe `+0xc mov eax, dword ptr [ebp + 0x18] [8b 45 18]` → `+0xc mov eax, dword ptr [ebp + 0x14] [8b 45 14]` | alternate |
| `0x1b2e2` | `newwins_1b2e2` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 694/746 | 0.6347 | +0x8 `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` → `+0x6 sub esp, 0x40 [81 ec 40 00 00 00]` | alternate |
| `0x1b598` | `newwins_1b598` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 69/70 | 0.6780 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x1b5dd` | `newwins_1b5dd` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 196/223 | 0.7832 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x1b6a1` | `newwins_1b6a1` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 230/319 | 0.6387 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x1b787` | `newwins_1b787` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 1635/1696 | 0.6556 | +0x8 `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` → `+0x6 sub esp, 0x44 [81 ec 44 00 00 00]` | alternate |
| `0x1bdea` | `newwins_1bdea` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 99/99 | 0.9706 | +0x21 `+0x21 jge 0x5c [7d 39]` → `+0x21 jae 0x5c [73 39]` | alternate |
| `0x1be4d` | `newwins_1be4d` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 2029/2034 | 0.5944 | +0x8 `+0x6 sub esp, 0x68 [81 ec 68 00 00 00]` → `+0x6 sub esp, 0x64 [81 ec 64 00 00 00]` | alternate |
| `0x1c63a` | `newwins_1c63a` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 194/254 | 0.6626 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x1c6fc` | `newwins_1c6fc` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 185/258 | 0.4815 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x1c7b5` | `newwins_1c7b5` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 212/205 | 0.9542 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x1c889` | `newwins_1c889` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 142/130 | 0.8654 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x1c917` | `newwins_1c917` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 66/60 | 0.8400 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x1c959` | `newwins_1c959` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 260/260 | 0.9432 | +0x36 `+0x34 mov dword ptr [ebp - 8], eax [89 45 f8]` → `+0x34 mov dword ptr [ebp - 0x10], eax [89 45 f0]` | alternate |
| `0x1cad6` | `newwins_1cad6` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 77/71 | 0.9677 | +0x3c `+0x3a mov dword ptr [ebp + 0x14], eax [89 45 14]` → `+0x3a mov dword ptr [ebp - 4], eax [89 45 fc]` | alternate |
| `0x1cb23` | `newwins_1cb23` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 97/90 | 0.6866 | +0x13 `+0x13 jmp 0x18 [eb 03]` → `+0x13 mov eax, dword ptr [0] [a1 00 00 00 00]` | alternate |
| `0x1cb84` | `newwins_1cb84` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 276/312 | 0.5934 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x1cc98` | `newwins_1cc98` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 133/127 | 0.9787 | +0x74 `+0x72 mov dword ptr [ebp + 0x14], eax [89 45 14]` → `+0x72 mov dword ptr [ebp - 8], eax [89 45 f8]` | alternate |
| `0x1cd1d` | `newwins_1cd1d` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 1086/1182 | 0.4087 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x1d15b` | `newwins_1d15b` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 478/474 | 0.8779 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x1d339` | `newwins_1d339` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 328/330 | 0.9593 | +0x83 `+0x83 cmp dword ptr [ebp - 4], 0 [83 7d fc 00]` → `+0x83 jmp 0x94 [eb 0f]` | alternate |
| `0x1d481` | `newwins_1d481` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 244/244 | 0.9500 | +0x1a `+0x18 mov dword ptr [ebp - 4], eax [89 45 fc]` → `+0x18 mov dword ptr [ebp - 0x10], eax [89 45 f0]` | alternate |
| `0x1d575` | `newwins_1d575` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 86/80 | 0.8621 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x1d5cb` | `newwins_1d5cb` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 847/847 | 0.8464 | +0x14 `+0x12 mov eax, dword ptr [ebp + 0x18] [8b 45 18]` → `+0x12 mov eax, dword ptr [ebp + 0x20] [8b 45 20]` | alternate |
| `0x1d91a` | `newwins_1d91a` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 220/220 | 0.9620 | +0x71 `+0x70 mov eax, dword ptr [eax + 0x5c] [8b 40 5c]` → `+0x70 mov edx, dword ptr [eax + 0x5c] [8b 50 5c]` | alternate |
| `0x1d9f6` | `newwins_1d9f6` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 66/60 | 0.6400 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x1da38` | `newwins_1da38` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 1174/1330 | 0.5487 | +0x8 `+0x6 sub esp, 0x5c [81 ec 5c 00 00 00]` → `+0x6 sub esp, 0x80 [81 ec 80 00 00 00]` | alternate |
| `0x1dece` | `newwins_1dece` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 124/118 | 0.8095 | +0x19 `+0x19 mov eax, dword ptr [eax + 0x8c] [8b 80 8c 00 00 00]` → `+0x19 cmp dword ptr [eax + 0x8c], 0 [83 b8 8c 00 00 00 00]` | alternate |
| `0x1df96` | `newwins_1df96` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 218/226 | 0.8199 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x1e070` | `newwins_1e070` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 134/129 | 0.8800 | +0x1e `+0x1e add eax, 0x3a [83 c0 3a]` → `+0x1e mov dword ptr [ebp - 8], eax [89 45 f8]` | alternate |
| `0x1e0f6` | `newwins_1e0f6` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 375/403 | 0.8378 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x1e26d` | `newwins_1e26d` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 163/151 | 0.6200 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x1e310` | `newwins_1e310` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 192/174 | 0.7048 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x1e3d0` | `newwins_1e3d0` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 2058/2149 | 0.7760 | +0x8 `+0x6 sub esp, 0x78 [81 ec 78 00 00 00]` → `+0x6 sub esp, 0x80 [81 ec 80 00 00 00]` | alternate |
| `0x1ebda` | `newwins_1ebda` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 494/474 | 0.8936 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x1ee85` | `newwins_1ee85` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 241/240 | 0.8936 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x1ef76` | `newwins_1ef76` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 211/197 | 0.8661 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x1f09b` | `newwins_1f09b` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 935/1018 | 0.6721 | +0x8 `+0x6 sub esp, 0x68 [81 ec 68 00 00 00]` → `+0x6 sub esp, 0x78 [81 ec 78 00 00 00]` | alternate |
| `0x1f442` | `newwins_1f442` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 48/42 | 0.7895 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x1f472` | `newwins_1f472` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 2292/2343 | 0.7859 | +0x8 `+0x6 sub esp, 0x88 [81 ec 88 00 00 00]` → `+0x6 sub esp, 0x94 [81 ec 94 00 00 00]` | alternate |
| `0x1fd66` | `newwins_1fd66` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 170/164 | 0.9818 | +0x99 `+0x97 mov dword ptr [ebp + 0x14], eax [89 45 14]` → `+0x97 mov dword ptr [ebp - 8], eax [89 45 f8]` | alternate |
| `0x1fe10` | `newwins_1fe10` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 418/412 | 0.8720 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x1ffb2` | `newwins_1ffb2` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 1699/1708 | 0.8705 | +0x55 `+0x55 sub eax, 0x8c [2d 8c 00 00 00]` → `+0x55 mov dword ptr [ebp - 0x6c], eax [89 45 94]` | alternate |
| `0x20655` | `newwins_20655` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 138/126 | 0.9286 | +0x4f `+0x4e push 0 [6a 00]` → `+0x4e push 1 [6a 01]` | alternate |
| `0x206df` | `newwins_206df` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 1358/1372 | 0.8884 | +0xe1 `+0xe1 mov eax, dword ptr [ebp - 0x30] [8b 45 d0]` → `+0xe1 jmp 0xe7 [eb 04]` | alternate |
| `0x20c2d` | `newwins_20c2d` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 72/66 | 0.9630 | +0x37 `+0x35 mov dword ptr [ebp + 0x14], eax [89 45 14]` → `+0x35 mov dword ptr [ebp - 4], eax [89 45 fc]` | alternate |
| `0x20cde` | `newwins_20cde` | [lib/newwins_near_opt.cpp](lib/newwins_near_opt.cpp) | 14/46 | 0.0000 | +0x0 `+0x0 add eax, dword ptr [eax] [03 00]` → `+0x0 push ebx [53]` | alternate |
| `0x20e1b` | `newwins_20e1b` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 246/237 | 0.7468 | +0x8 `+0x6 sub esp, 0x150 [81 ec 50 01 00 00]` → `+0x6 sub esp, 0xd8 [81 ec d8 00 00 00]` | alternate |
| `0x20f11` | `newwins_20f11` | [lib/newwins_near.cpp](lib/newwins_near.cpp) | 168/162 | 0.8596 | +0x8 `+0x6 sub esp, 0x1d8 [81 ec d8 01 00 00]` → `+0x6 sub esp, 0x130 [81 ec 30 01 00 00]` | alternate |
| `0x215b4` | `resmgr_exists` | [lib/resmgr_near.cpp](lib/resmgr_near.cpp) | 88/87 | 0.9565 | +0x2c `+0x2c mov eax, 0 [b8 00 00 00 00]` → `+0x2c push 0x18aafc [68 fc aa 18 00]` | alternate |
| `0x21699` | `resmgr_stream_open` | [lib/resmgr_near.cpp](lib/resmgr_near.cpp) | 57/53 | 0.9796 | +0x25 `+0x25 cmp dword ptr [ebp - 4], 0 [83 7d fc 00]` → `+0x25 mov eax, dword ptr [ebp - 4] [8b 45 fc]` | alternate |
| `0x216d2` | `resmgr_stream_read` | [lib/resmgr_near.cpp](lib/resmgr_near.cpp) | 61/57 | 0.9811 | +0x29 `+0x29 cmp dword ptr [ebp - 4], 0 [83 7d fc 00]` → `+0x29 mov eax, dword ptr [ebp - 4] [8b 45 fc]` | alternate |
| `0x2175d` | `resmgr_background_start` | [lib/resmgr_near.cpp](lib/resmgr_near.cpp) | 291/285 | 0.9048 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x21880` | `resmgr_background_read` | [lib/resmgr_near.cpp](lib/resmgr_near.cpp) | 506/519 | 0.8071 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x21aa9` | `resmgr_mrg_open` | [lib/resmgr_near.cpp](lib/resmgr_near.cpp) | 123/111 | 0.8293 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x21b52` | `resmgr_entry_ptr` | [lib/resmgr_near.cpp](lib/resmgr_near.cpp) | 89/86 | 0.6571 | +0xe `+0xc mov eax, dword ptr [ebp + 0x18] [8b 45 18]` → `+0xc mov eax, dword ptr [ebp + 0x14] [8b 45 14]` | alternate |
| `0x21bab` | `sounds_savegame_exists` | [lib/sounds_near.cpp](lib/sounds_near.cpp) | 101/119 | 0.6829 | +0x8 `+0x6 sub esp, 0x98 [81 ec 98 00 00 00]` → `+0x6 sub esp, 0xa0 [81 ec a0 00 00 00]` | alternate |
| `0x21c24` | `sounds_21c24` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 49/36 | 0.6087 | +0x0 `+0x0 mov eax, 0 [b8 00 00 00 00]` → `+0x0 push 0 [6a 00]` | alternate |
| `0x21c58` | `sounds_21c58` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 49/36 | 0.6087 | +0x0 `+0x0 mov eax, 0 [b8 00 00 00 00]` → `+0x0 push 0 [6a 00]` | alternate |
| `0x21c8c` | `sounds_21c8c` | [lib/sounds_opt.cpp](lib/sounds_opt.cpp) | 100/100 | 0.6742 | +0x14 `+0x14 lea esi, [ecx - 1] [8d 71 ff]` → `+0x14 mov esi, ecx [89 ce]` | alternate |
| `0x21cf0` | `sounds_21cf0` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 501/516 | 0.4103 | +0x6 `+0x4 sub esp, 0x5c [83 ec 5c]` → `+0x4 sub esp, 0x10 [83 ec 10]` | alternate |
| `0x21ee8` | `sounds_21ee8` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 107/160 | 0.7317 | +0xb `+0xb call 0x10 [e8 00 00 00 00]` → `+0xb push 0x14 [6a 14]` | alternate |
| `0x21f54` | `sound_load_sample` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 610/516 | 0.1910 | +0x6 `+0x4 sub esp, 0x30 [83 ec 30]` → `+0x4 sub esp, 0x18 [83 ec 18]` | alternate |
| `0x221b8` | `sound_free_sample` | [lib/sounds_opt.cpp](lib/sounds_opt.cpp) | 370/332 | 0.5096 | +0x4 `+0x4 mov eax, dword ptr [esp + 0x14] [8b 44 24 14]` → `+0x4 sub esp, 4 [83 ec 04]` | alternate |
| `0x2232c` | `sounds_2232c` | [lib/sounds_opt.cpp](lib/sounds_opt.cpp) | 36/8 | 0.3000 | +0x8 `+0x8 add byte ptr [eax], al [00 00]` → `end of span` | alternate |
| `0x22350` | `sounds_play_sample` | [lib/sounds_opt.cpp](lib/sounds_opt.cpp) | 289/248 | 0.4066 | +0x5 `+0x4 mov esi, dword ptr [esp + 0x14] [8b 74 24 14]` → `+0x4 mov eax, dword ptr [esp + 0x14] [8b 44 24 14]` | alternate |
| `0x22474` | `sounds_tried_stop_null` | [lib/sounds_opt.cpp](lib/sounds_opt.cpp) | 321/296 | 0.4624 | +0x4 `+0x4 mov ebx, dword ptr [esp + 0x14] [8b 5c 24 14]` → `+0x4 sub esp, 4 [83 ec 04]` | alternate |
| `0x225b8` | `sound_is_playing` | [lib/sounds_opt.cpp](lib/sounds_opt.cpp) | 194/200 | 0.6104 | +0x1f `+0x1f mov ebx, eax [89 c3]` → `+0x1f movzx esi, byte ptr [eax + 0x5c] [0f b6 70 5c]` | alternate |
| `0x226b0` | `sounds_226b0` | [lib/sounds_opt.cpp](lib/sounds_opt.cpp) | 86/114 | 0.5789 | +0x1 `+0x1 mov eax, dword ptr [esp + 8] [8b 44 24 08]` → `+0x1 push esi [56]` | alternate |
| `0x22708` | `sound_play_sample` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 285/276 | 0.2708 | +0x8 `+0x7 mov esi, dword ptr [esp + 0x1c] [8b 74 24 1c]` → `+0x7 mov ebx, dword ptr [esp + 0x1c] [8b 5c 24 1c]` | alternate |
| `0x22828` | `sounds_22828` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 1212/1196 | 0.3649 | +0x6 `+0x4 sub esp, 0x18 [83 ec 18]` → `+0x4 sub esp, 0x10 [83 ec 10]` | alternate |
| `0x22ce4` | `sounds_22ce4` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 362/316 | 0.3394 | +0x1 `+0x1 push esi [56]` → `+0x1 push edi [57]` | alternate |
| `0x22e50` | `sounds_22e50` | [lib/sounds_exact_opt.cpp](lib/sounds_exact_opt.cpp) | 32/24 | 0.6667 | +0x12 `+0x11 jne 0x16 [75 03]` → `+0x11 jne 0x19 [75 06]` | alternate |
| `0x22e70` | `sounds_22e70` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 954/1092 | 0.3385 | +0x6 `+0x4 sub esp, 0x1c [83 ec 1c]` → `+0x4 sub esp, 0x14 [83 ec 14]` | alternate |
| `0x2322c` | `sounds_2322c` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 632/848 | 0.4481 | +0x4 `+0x4 mov ebp, dword ptr [esp + 0x14] [8b 6c 24 14]` → `+0x4 sub esp, 8 [83 ec 08]` | alternate |
| `0x234a4` | `sounds_sound_confused` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 277/308 | 0.5900 | +0x10 `+0xe jne 0x3f [0f 85 2b 00 00 00]` → `+0xe jne 0x84 [0f 85 70 00 00 00]` | alternate |
| `0x235bc` | `sounds_235bc` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 357/412 | 0.3401 | +0x0 `+0x0 push esi [56]` → `+0x0 push ebx [53]` | alternate |
| `0x23724` | `sounds_23724` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 49/32 | 0.5217 | +0x0 `+0x0 mov eax, 0 [b8 00 00 00 00]` → `+0x0 push 0x14 [6a 14]` | alternate |
| `0x23758` | `sounds_23758` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 49/32 | 0.5217 | +0x0 `+0x0 mov eax, 0 [b8 00 00 00 00]` → `+0x0 push 0x14 [6a 14]` | alternate |
| `0x2378c` | `sounds_2378c` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 16/16 | 0.7500 | +0x8 `+0x7 je 0x10 [74 07]` → `+0x7 je 0xf [74 06]` | alternate |
| `0x2379c` | `sounds_2379c` | [lib/sounds_exact_opt.cpp](lib/sounds_exact_opt.cpp) | 1/12 | 0.2857 | +0x1 `end of span` → `+0x1 push edx [52]` | alternate |
| `0x237d8` | `sounds_237d8` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 177/144 | 0.7788 | +0x12 `+0x11 jne 0x20 [75 0d]` → `+0x11 jne 0x1d [75 0a]` | alternate |
| `0x2388c` | `sounds_2388c` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 177/156 | 0.7287 | +0x21 `+0x20 mov ebp, dword ptr [0] [8b 2d 00 00 00 00]` → `+0x20 mov esi, dword ptr [0] [8b 35 00 00 00 00]` | alternate |
| `0x23940` | `sounds_set_channel_mode` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 150/448 | 0.2874 | +0x4 `+0x4 mov eax, dword ptr [esp + 0x14] [8b 44 24 14]` → `+0x4 sub esp, 4 [83 ec 04]` | alternate |
| `0x239d8` | `sounds_239d8` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 383/372 | 0.4597 | +0x6 `+0x4 sub esp, 8 [83 ec 08]` → `+0x4 sub esp, 0xc [83 ec 0c]` | alternate |
| `0x23b58` | `sounds_futility_rac` | [lib/sounds_near_opt.cpp](lib/sounds_near_opt.cpp) | 116/134 | 0.6517 | +0x1 `+0x1 mov ebx, dword ptr [esp + 8] [8b 5c 24 08]` → `+0x1 push esi [56]` | alternate |
| `0x23bcc` | `sprite_sprite_lst` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 211/199 | 0.7328 | +0x2a `+0x2a mov dword ptr [ebp - 8], eax [89 45 f8]` → `+0x2a mov eax, dword ptr [eax] [8b 00]` | alternate |
| `0x23ce6` | `sprite_23ce6` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 645/659 | 0.8782 | +0x8 `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` → `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` | alternate |
| `0x23f6b` | `sprite_23f6b` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 186/178 | 0.8772 | +0x41 `+0x3f mov eax, dword ptr [ebp - 4] [8b 45 fc]` → `+0x3f mov eax, dword ptr [ebp + 0x14] [8b 45 14]` | alternate |
| `0x240f2` | `sprite_destroy` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 300/310 | 0.7872 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x2421e` | `sprite_2421e` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 628/634 | 0.8040 | +0x56 `+0x55 sar edx, 8 [c1 fa 08]` → `+0x55 shr edx, 8 [c1 ea 08]` | alternate |
| `0x24492` | `sprite_24492` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 695/607 | 0.6276 | +0x8 `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x24749` | `sprite_24749` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 192/192 | 0.9048 | +0x15 `+0x12 cmp dword ptr [ebp + 0x18], 0x100 [81 7d 18 00 01 00 00]` → `+0x12 cmp dword ptr [ebp + 0x18], 0xff [81 7d 18 ff 00 00 00]` | alternate |
| `0x24809` | `sprite_24809` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 684/669 | 0.9260 | +0x22 `+0x20 mov eax, dword ptr [ebp - 0xc] [8b 45 f4]` → `+0x20 mov eax, dword ptr [ebp + 0x18] [8b 45 18]` | alternate |
| `0x24ab5` | `sprite_24ab5` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 189/183 | 0.9138 | +0x11 `+0x10 je 0x51 [74 3f]` → `+0x10 je 0x4b [74 39]` | alternate |
| `0x24b72` | `sprite_24b72` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 546/552 | 0.8814 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x24e12` | `sprite_24e12` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 194/170 | 0.7937 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x25029` | `sprite_25029` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 220/203 | 0.6241 | +0x8 `+0x6 sub esp, 0xa8 [81 ec a8 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x25105` | `sprite_25105` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 21/24 | 0.1250 | +0x0 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 push ebx [53]` | alternate |
| `0x2511a` | `sprite_2511a` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 53/60 | 0.0556 | +0x0 `+0x0 mov eax, dword ptr [ebp - 0xc] [8b 45 f4]` → `+0x0 push ebx [53]` | alternate |
| `0x2514f` | `sprite_2514f` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 50/48 | 0.0606 | +0x0 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 push ebx [53]` | alternate |
| `0x25181` | `sprite_25181` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 53/52 | 0.0588 | +0x0 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 push ebx [53]` | alternate |
| `0x251b6` | `sprite_251b6` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 142/164 | 0.2626 | +0x0 `+0x0 mov eax, dword ptr [ebp - 0xc] [8b 45 f4]` → `+0x0 push esi [56]` | alternate |
| `0x25244` | `sprite_25244` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 140/160 | 0.2500 | +0x0 `+0x0 mov eax, dword ptr [ebp - 0xc] [8b 45 f4]` → `+0x0 push esi [56]` | alternate |
| `0x252d0` | `sprite_252d0` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 39/44 | 0.0000 | +0x0 `+0x0 mov eax, dword ptr [ebp - 0xc] [8b 45 f4]` → `+0x0 push ebx [53]` | alternate |
| `0x252f7` | `sprite_252f7` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 86/104 | 0.2373 | +0x0 `+0x0 mov eax, dword ptr [ebp - 0xc] [8b 45 f4]` → `+0x0 push esi [56]` | alternate |
| `0x2534d` | `sprite_2534d` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 27/40 | 0.0000 | +0x0 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 push ebx [53]` | alternate |
| `0x25368` | `sprite_25368` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 34/56 | 0.0000 | +0x0 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 push ebx [53]` | alternate |
| `0x2538a` | `sprite_2538a` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 34/56 | 0.0000 | +0x0 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 push ebx [53]` | alternate |
| `0x253ac` | `sprite_253ac` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 695/612 | 0.3153 | +0x0 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 push esi [56]` | alternate |
| `0x25663` | `sprite_25663` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 454/416 | 0.2370 | +0x0 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 push esi [56]` | alternate |
| `0x25829` | `sprite_25829` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 223/192 | 0.1353 | +0x0 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 push ebx [53]` | alternate |
| `0x25908` | `sprite_25908` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 480/404 | 0.1343 | +0x0 `+0x0 mov eax, dword ptr [ebp - 0xc] [8b 45 f4]` → `+0x0 push ebx [53]` | alternate |
| `0x25ae8` | `sprite_25ae8` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 127/128 | 0.3377 | +0x0 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 push edi [57]` | alternate |
| `0x25b67` | `sprite_25b67` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 264/244 | 0.4444 | +0x0 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 push esi [56]` | alternate |
| `0x25c6f` | `sprite_25c6f` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 46/44 | 0.4800 | +0x1 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 mov eax, dword ptr [ebx + 0x14] [8b 43 14]` | alternate |
| `0x25c9d` | `sprite_25c9d` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 53/44 | 0.4000 | +0x1 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 mov eax, dword ptr [ebx + 0x14] [8b 43 14]` | alternate |
| `0x25cd2` | `sprite_25cd2` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 36/40 | 0.5385 | +0x0 `+0x0 xor eax, eax [31 c0]` → `+0x0 push 0 [6a 00]` | alternate |
| `0x25cf6` | `sprite_25cf6` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 61/72 | 0.1951 | +0x0 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 push ebx [53]` | alternate |
| `0x25d33` | `sprite_25d33` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 105/112 | 0.0345 | +0x0 `+0x0 mov eax, dword ptr [ebp - 0xc] [8b 45 f4]` → `+0x0 push ebx [53]` | alternate |
| `0x25d9c` | `sprite_25d9c` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 160/168 | 0.0909 | +0x0 `+0x0 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x0 push ebx [53]` | alternate |
| `0x25e3c` | `sprite_25e3c` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 448/392 | 0.1101 | +0x0 `+0x0 mov eax, dword ptr [ebp - 0xc] [8b 45 f4]` → `+0x0 push ebx [53]` | alternate |
| `0x25ffc` | `sprite_25ffc` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 163/220 | 0.1091 | +0x0 `+0x0 mov edx, dword ptr [ebp - 0xc] [8b 55 f4]` → `+0x0 push ebx [53]` | alternate |
| `0x2609f` | `sprite_2609f` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 11/12 | 0.2857 | +0x1 `+0x0 mov eax, dword ptr [ebp - 8] [8b 45 f8]` → `+0x0 mov edx, dword ptr [eax - 8] [8b 50 f8]` | alternate |
| `0x26180` | `sprite_26180` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 19/224 | 0.0235 | +0x0 `+0x0 mov eax, dword ptr [ebp - 0x1c] [8b 45 e4]` → `+0x0 push ebx [53]` | alternate |
| `0x26193` | `sprite_26193` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 5/40 | 0.1538 | +0x0 `+0x0 jmp 5 [e9 00 00 00 00]` → `+0x0 push ebx [53]` | alternate |
| `0x26198` | `sprite_26198` | [lib/sprite_near_opt.cpp](lib/sprite_near_opt.cpp) | 7/1 | 0.2857 | +0x0 `+0x0 mov esp, ebp [89 ec]` → `+0x0 ret [c3]` | alternate |
| `0x261bc` | `sprite_261bc` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 412/415 | 0.8258 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x26358` | `sprite_26358` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 1074/1047 | 0.7939 | +0x8 `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` → `+0x6 sub esp, 0x40 [81 ec 40 00 00 00]` | alternate |
| `0x2678a` | `sprite_2678a` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 3522/3586 | 0.5140 | +0x8 `+0x6 sub esp, 0xa0 [81 ec a0 00 00 00]` → `+0x6 sub esp, 0xa4 [81 ec a4 00 00 00]` | alternate |
| `0x276b5` | `sprite_debug_stub_c` | [lib/sprite_near.cpp](lib/sprite_near.cpp) | 21/17 | 0.9565 | +0xc `+0xc cmp dword ptr [ebp + 0x14], 0 [83 7d 14 00]` → `+0xc pop ebp [5d]` | alternate |
| `0x27714` | `mem_free` | [lib/sprite_exact_opt.cpp](lib/sprite_exact_opt.cpp) | 21/20 | 0.9231 | +0x14 `+0x14 ret [c3]` → `end of span` | alternate |
| `0x27754` | `dbgmenu_tools_memory_usage` | [lib/util_exact_opt.cpp](lib/util_exact_opt.cpp) | 63/64 | 0.9444 | +0x3e `+0x3e ret [c3]` → `+0x3e mov eax, eax [8b c0]` | alternate |
| `0x27794` | `dbgmenu_tools_memory_avail` | [lib/util_near_opt.cpp](lib/util_near_opt.cpp) | 272/260 | 0.9615 | +0x21 `+0x21 mov eax, 0 [b8 00 00 00 00]` → `+0x21 lea eax, [esp + 0x1c] [8d 44 24 1c]` | alternate |
| `0x278a8` | `util_heap_print_header` | [lib/util_exact_opt.cpp](lib/util_exact_opt.cpp) | 34/36 | 0.9000 | +0x21 `+0x21 ret [c3]` → `+0x21 lea eax, [eax] [8d 40 00]` | alternate |
| `0x27a08` | `util_strdup` | [lib/util_near_opt.cpp](lib/util_near_opt.cpp) | 75/70 | 0.1231 | +0x0 `+0x0 push esi [56]` → `+0x0 push ebx [53]` | alternate |
| `0x27a54` | `mono_mouse_reset` | [lib/util_near.cpp](lib/util_near.cpp) | 160/156 | 0.8723 | +0x79 `+0x79 mov eax, 0x27f [b8 7f 02 00 00]` → `+0x79 push 0x27f [68 7f 02 00 00]` | alternate |
| `0x27af4` | `util_27af4` | [lib/util_near.cpp](lib/util_near.cpp) | 106/101 | 0.8571 | +0x19 `+0x19 lea eax, [ebp - 0x10] [8d 45 f0]` → `+0x19 cmp dword ptr [0], 0 [83 3d 00 00 00 00 00]` | alternate |
| `0x27b5e` | `util_27b5e` | [lib/util_near.cpp](lib/util_near.cpp) | 161/145 | 0.9600 | +0x26 `+0x26 and eax, 0xffff [25 ff ff 00 00]` → `+0x26 lea eax, [ebp - 0xc] [8d 45 f4]` | alternate |
| `0x27bff` | `mouse_poll` | [platform/dos/util_near.cpp](platform/dos/util_near.cpp) | 544/555 | 0.6796 | +0xc `+0xc mov byte ptr [ebp - 4], 0 [c6 45 fc 00]` → `+0xc mov eax, dword ptr [ebp + 0x14] [8b 45 14]` | alternate |
| `0x27eac` | `mono_print` | [lib/util_near.cpp](lib/util_near.cpp) | 347/351 | 0.7633 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x28007` | `util_28007` | [lib/util_near.cpp](lib/util_near.cpp) | 137/145 | 0.8090 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x281dd` | `util_random_below` | [lib/util_near.cpp](lib/util_near.cpp) | 139/134 | 0.8696 | +0x14 `+0x14 and dword ptr [ebp - 4], 0xff [81 65 fc ff 00 00 00]` → `+0x14 mov eax, dword ptr [ebp - 4] [8b 45 fc]` | alternate |
| `0x282b4` | `key_read_one` | [lib/util_near.cpp](lib/util_near.cpp) | 94/87 | 0.8358 | +0xc `+0xc mov dword ptr [ebp - 8], 0 [c7 45 f8 00 00 00 00]` → `+0xc push 1 [6a 01]` | alternate |
| `0x28312` | `key_read_last` | [lib/util_near.cpp](lib/util_near.cpp) | 87/87 | 0.9091 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x28369` | `key_read_scancode` | [lib/util_near.cpp](lib/util_near.cpp) | 103/88 | 0.7647 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x283d0` | `key_read` | [platform/dos/util_near.cpp](platform/dos/util_near.cpp) | 89/88 | 0.8750 | +0x1c `+0x1a mov dword ptr [ebp - 0xc], 0 [c7 45 f4 00 00 00 00]` → `+0x1a mov dword ptr [ebp - 8], 0 [c7 45 f8 00 00 00 00]` | alternate |
| `0x28429` | `key_read_struct` | [lib/util_near.cpp](lib/util_near.cpp) | 215/178 | 0.4211 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x28500` | `key_poll_raw` | [lib/util_near.cpp](lib/util_near.cpp) | 167/166 | 0.7379 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x285a7` | `key_to_command_code` | [lib/util_near.cpp](lib/util_near.cpp) | 178/184 | 0.8182 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x28659` | `cheat_word_matcher` | [lib/util_near.cpp](lib/util_near.cpp) | 461/470 | 0.8145 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x28956` | `util_28956` | [lib/util_near.cpp](lib/util_near.cpp) | 136/138 | 0.9130 | +0x18 `+0x18 test eax, eax [85 c0]` → `+0x18 cmp eax, 1 [83 f8 01]` | alternate |
| `0x289de` | `util_289de` | [lib/util_near.cpp](lib/util_near.cpp) | 136/138 | 0.9130 | +0x18 `+0x18 test eax, eax [85 c0]` → `+0x18 cmp eax, 1 [83 f8 01]` | alternate |
| `0x28a66` | `util_gauge_drag_percent` | [lib/util_near.cpp](lib/util_near.cpp) | 137/129 | 0.5517 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x28aef` | `util_gauge_drag_speed` | [lib/util_near.cpp](lib/util_near.cpp) | 137/129 | 0.5517 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x28b78` | `util_gauge_drag_impulse` | [lib/util_near.cpp](lib/util_near.cpp) | 137/129 | 0.5517 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x28c01` | `util_28c01` | [lib/util_near.cpp](lib/util_near.cpp) | 161/171 | 0.8545 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x28d24` | `util_28d24` | [lib/util_near.cpp](lib/util_near.cpp) | 277/276 | 0.7312 | +0x12 `+0x12 je 0xbd [0f 84 a5 00 00 00]` → `+0x12 jne 0x5c [75 48]` | alternate |
| `0x28e39` | `util_28e39` | [lib/util_near.cpp](lib/util_near.cpp) | 214/221 | 0.8750 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x28f0f` | `util_28f0f` | [lib/util_near.cpp](lib/util_near.cpp) | 255/256 | 0.9762 | +0x1a `+0x1a jle 0x2d [7e 11]` → `+0x1a jbe 0x2d [76 11]` | alternate |
| `0x2900e` | `util_2900e` | [lib/util_near.cpp](lib/util_near.cpp) | 702/702 | 0.8796 | +0x1a `+0x1a jle 0x2d [7e 11]` → `+0x1a jbe 0x2d [76 11]` | alternate |
| `0x292cc` | `util_292cc` | [lib/util_near.cpp](lib/util_near.cpp) | 143/150 | 0.8400 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x2944d` | `util_2944d` | [lib/util_near.cpp](lib/util_near.cpp) | 146/132 | 0.8211 | +0x38 `+0x37 je 0x5d [74 24]` → `+0x37 je 0x4f [74 16]` | alternate |
| `0x294df` | `util_294df` | [lib/util_near.cpp](lib/util_near.cpp) | 322/302 | 0.6354 | +0x22 `+0x20 ja 0x13b [0f 87 15 01 00 00]` → `+0x20 ja 0x127 [0f 87 01 01 00 00]` | alternate |
| `0x29621` | `screenio_debug_tristate` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 365/353 | 0.7265 | +0x22 `+0x20 ja 0x166 [0f 87 40 01 00 00]` → `+0x20 ja 0x15a [0f 87 34 01 00 00]` | alternate |
| `0x2978e` | `screenio_add_tristate` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 334/320 | 0.6863 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x298dc` | `screenio_other_screen_selection` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 338/314 | 0.6449 | +0x22 `+0x20 ja 0x14b [0f 87 25 01 00 00]` → `+0x20 ja 0x133 [0f 87 0d 01 00 00]` | alternate |
| `0x29a2e` | `screenio_debug_hilight` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 322/302 | 0.6354 | +0x22 `+0x20 ja 0x13b [0f 87 15 01 00 00]` → `+0x20 ja 0x127 [0f 87 01 01 00 00]` | alternate |
| `0x29b70` | `screenio_add_buttons` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 366/343 | 0.6545 | +0x13 `+0x12 jmp 0x1a [eb 06]` → `+0x12 jmp 0x17 [eb 03]` | alternate |
| `0x29cde` | `screenio_debug_txtbutton` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 396/370 | 0.5625 | +0x22 `+0x20 ja 0x185 [0f 87 5f 01 00 00]` → `+0x20 ja 0x16b [0f 87 45 01 00 00]` | alternate |
| `0x29e6a` | `screenio_add_texts` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 300/277 | 0.5810 | +0x22 `+0x20 ja 0x125 [0f 87 ff 00 00 00]` → `+0x20 ja 0x10e [0f 87 e8 00 00 00]` | alternate |
| `0x29f96` | `screenio_add_text` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 267/244 | 0.5283 | +0x10 `+0xf imul edx, dword ptr [eax], 0x54 [6b 10 54]` → `+0xf imul eax, dword ptr [eax], 0x54 [6b 00 54]` | alternate |
| `0x2a0a1` | `screenio_add_live_texts` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 300/277 | 0.5810 | +0x22 `+0x20 ja 0x125 [0f 87 ff 00 00 00]` → `+0x20 ja 0x10e [0f 87 e8 00 00 00]` | alternate |
| `0x2a1cd` | `screenio_add_live_text` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 267/244 | 0.5283 | +0x10 `+0xf imul edx, dword ptr [eax], 0x54 [6b 10 54]` → `+0xf imul eax, dword ptr [eax], 0x54 [6b 00 54]` | alternate |
| `0x2a2d8` | `screenio_debug_gauge` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 417/401 | 0.7500 | +0x22 `+0x20 ja 0x19a [0f 87 74 01 00 00]` → `+0x20 ja 0x18a [0f 87 64 01 00 00]` | alternate |
| `0x2a479` | `screenio_debug_toggle` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 291/271 | 0.5977 | +0x1c `+0x1b add edx, eax [01 c2]` → `+0x1b add eax, edx [01 d0]` | alternate |
| `0x2a59c` | `screenio_add_tag` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 307/283 | 0.6122 | +0x29 `+0x28 imul edx, dword ptr [eax], 0x54 [6b 10 54]` → `+0x28 imul eax, dword ptr [eax], 0x54 [6b 00 54]` | alternate |
| `0x2a6cf` | `screenio_debug_pic` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 252/229 | 0.5283 | +0x10 `+0xf imul edx, dword ptr [eax], 0x54 [6b 10 54]` → `+0xf imul eax, dword ptr [eax], 0x54 [6b 00 54]` | alternate |
| `0x2a7cb` | `screenio_add_button` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 335/315 | 0.6305 | +0x37 `+0x36 imul edx, dword ptr [eax], 0x54 [6b 10 54]` → `+0x36 imul eax, dword ptr [eax], 0x54 [6b 00 54]` | alternate |
| `0x2a91a` | `screenio_add_text_button` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 365/339 | 0.5243 | +0x5d `+0x5c imul edx, dword ptr [eax], 0x54 [6b 10 54]` → `+0x5c imul eax, dword ptr [eax], 0x54 [6b 00 54]` | alternate |
| `0x2aa87` | `screenio_debug_sensor` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 268/245 | 0.5283 | +0x10 `+0xf imul edx, dword ptr [eax], 0x54 [6b 10 54]` → `+0xf imul eax, dword ptr [eax], 0x54 [6b 00 54]` | alternate |
| `0x2ab93` | `screenio_link_ring` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 101/97 | 0.8780 | +0x22 `+0x21 jb 0x43 [72 20]` → `+0x21 jb 0x41 [72 1e]` | alternate |
| `0x2abf8` | `screenio_undefined_item_type` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 337/343 | 0.5556 | +0x14 `+0x12 mov dword ptr [ebp - 0x10], eax [89 45 f0]` → `+0x12 mov dword ptr [ebp - 0x14], eax [89 45 ec]` | alternate |
| `0x2ad49` | `screenio_toggle_delegate` | [platform/dos/screenio_near.cpp](platform/dos/screenio_near.cpp) | 167/150 | 0.8211 | +0x41 `+0x40 je 0x6c [74 2a]` → `+0x40 je 0x5b [74 19]` | alternate |
| `0x2adfc` | `lists_2adfc` | [lib/lists.cpp](lib/lists.cpp) | 121/86 | 0.6377 | +0xc `+0xc cmp dword ptr [0], 0 [83 3d 00 00 00 00 00]` → `+0xc call 0x11 [e8 00 00 00 00]` | alternate |
| `0x2ae75` | `lists_2ae75` | [lib/lists.cpp](lib/lists.cpp) | 395/353 | 0.6154 | +0xc `+0xc mov dword ptr [ebp - 8], 0 [c7 45 f8 00 00 00 00]` → `+0xc push 0xaa [68 aa 00 00 00]` | alternate |
| `0x2b1e3` | `lists_2b1e3` | [lib/lists.cpp](lib/lists.cpp) | 309/285 | 0.5747 | +0xc `+0xc mov dword ptr [ebp - 0x10], 0 [c7 45 f0 00 00 00 00]` → `+0xc call 0x11 [e8 00 00 00 00]` | alternate |
| `0x2b318` | `lists_2b318` | [lib/lists.cpp](lib/lists.cpp) | 429/297 | 0.6321 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x2b4fa` | `lists_append` | [lib/lists.cpp](lib/lists.cpp) | 103/103 | 0.8718 | +0x31 `+0x2f mov dword ptr [ebp + 0x14], eax [89 45 14]` → `+0x2f mov dword ptr [ebp - 0xc], eax [89 45 f4]` | alternate |
| `0x2b5a2` | `lists_2b5a2` | [lib/lists.cpp](lib/lists.cpp) | 91/83 | 0.5634 | +0x17 `+0x15 mov dword ptr [ebp - 8], eax [89 45 f8]` → `+0x15 mov dword ptr [ebp - 4], eax [89 45 fc]` | alternate |
| `0x2b5fd` | `lists_for_each` | [lib/lists.cpp](lib/lists.cpp) | 145/141 | 0.9216 | +0xc `+0xc cmp dword ptr [ebp + 0x14], 0 [83 7d 14 00]` → `+0xc mov eax, dword ptr [ebp + 0x14] [8b 45 14]` | alternate |
| `0x2b68e` | `lists_nth` | [lib/lists.cpp](lib/lists.cpp) | 76/73 | 0.5902 | +0x11 `+0xf mov dword ptr [ebp - 4], eax [89 45 fc]` → `+0xf mov dword ptr [ebp - 8], eax [89 45 f8]` | alternate |
| `0x2b6da` | `lists_2b6da` | [lib/lists.cpp](lib/lists.cpp) | 64/63 | 0.6923 | +0xe `+0xc mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` → `+0xc mov dword ptr [ebp - 8], 0 [c7 45 f8 00 00 00 00]` | alternate |
| `0x2b71a` | `lists_2b71a` | [lib/lists.cpp](lib/lists.cpp) | 85/82 | 0.7692 | +0xe `+0xc mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` → `+0xc mov dword ptr [ebp - 8], 0 [c7 45 f8 00 00 00 00]` | alternate |
| `0x2b76f` | `lists_remove` | [lib/lists.cpp](lib/lists.cpp) | 159/116 | 0.4902 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x2b80e` | `lists_find_node` | [lib/lists.cpp](lib/lists.cpp) | 72/63 | 0.7931 | +0x12 `+0x12 jmp 0x1d [eb 09]` → `+0x12 cmp dword ptr [ebp - 4], 0 [83 7d fc 00]` | alternate |
| `0x2b8eb` | `lists_2b8eb` | [lib/lists.cpp](lib/lists.cpp) | 235/252 | 0.4693 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x2b9e4` | `mono_debug_init` | [lib/win_near.cpp](lib/win_near.cpp) | 1333/1288 | 0.9458 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x2c091` | `win_2c091` | [lib/win_near.cpp](lib/win_near.cpp) | 212/194 | 0.7556 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x2c165` | `mono_redraw_all` | [lib/win_near.cpp](lib/win_near.cpp) | 229/231 | 0.9796 | +0x1c `+0x1a je 0xde [0f 84 be 00 00 00]` → `+0x1a je 0xe0 [0f 84 c0 00 00 00]` | alternate |
| `0x2c2ce` | `mono_menu_modal_loop` | [lib/win_near.cpp](lib/win_near.cpp) | 1529/1760 | 0.5941 | +0x8 `+0x6 sub esp, 0x50 [81 ec 50 00 00 00]` → `+0x6 sub esp, 0xc0 [81 ec c0 00 00 00]` | alternate |
| `0x2c8c7` | `win_2c8c7` | [lib/win_near.cpp](lib/win_near.cpp) | 110/110 | 0.9762 | +0x17 `+0x15 mov dword ptr [ebp - 8], 0 [c7 45 f8 00 00 00 00]` → `+0x15 mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` | alternate |
| `0x2c935` | `win_2c935` | [lib/win_near.cpp](lib/win_near.cpp) | 404/392 | 0.9558 | +0xd `+0xc push 0x413 [68 13 04 00 00]` → `+0xc push 0xf2e51 [68 51 2e 0f 00]` | alternate |
| `0x2cb56` | `win_2cb56` | [lib/win_near.cpp](lib/win_near.cpp) | 137/164 | 0.8785 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x2cd5d` | `win_2cd5d` | [lib/win_near.cpp](lib/win_near.cpp) | 1061/1068 | 0.5906 | +0x8 `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` → `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` | alternate |
| `0x2d182` | `mono_window_at_pointer` | [lib/win_near.cpp](lib/win_near.cpp) | 263/305 | 0.3553 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x2d33a` | `win_2d33a` | [lib/win_near.cpp](lib/win_near.cpp) | 651/688 | 0.8160 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x2d61c` | `win_2d61c` | [lib/win_near.cpp](lib/win_near.cpp) | 310/286 | 0.5000 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x2d752` | `win_2d752` | [lib/win_near.cpp](lib/win_near.cpp) | 601/641 | 0.6936 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x2d9ab` | `win_2d9ab` | [lib/win_near.cpp](lib/win_near.cpp) | 256/303 | 0.8639 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x2daab` | `win_2daab` | [lib/win_near.cpp](lib/win_near.cpp) | 321/421 | 0.6524 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0x2dbec` | `win_2dbec` | [lib/win_near.cpp](lib/win_near.cpp) | 573/602 | 0.8514 | +0x8 `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` → `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` | alternate |
| `0x2de29` | `win_2de29` | [lib/win_near.cpp](lib/win_near.cpp) | 489/518 | 0.8504 | +0x8 `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` → `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` | alternate |
| `0x2e012` | `mono_prompt` | [lib/win_near.cpp](lib/win_near.cpp) | 640/680 | 0.8750 | +0x8 `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` → `+0x6 sub esp, 0x4c [81 ec 4c 00 00 00]` | alternate |
| `0x2e292` | `win_2e292` | [lib/win_near.cpp](lib/win_near.cpp) | 361/372 | 0.8856 | +0x3c `+0x3b sar eax, 0x18 [c1 f8 18]` → `+0x3b shr eax, 0x18 [c1 e8 18]` | alternate |
| `0x2e3fb` | `win_label_too_large` | [lib/win_near.cpp](lib/win_near.cpp) | 352/341 | 0.8821 | +0xd `+0xc push 0x7c5 [68 c5 07 00 00]` → `+0xc push 0xf2f0f [68 0f 2f 0f 00]` | alternate |
| `0x2e583` | `win_2e583` | [lib/win_near.cpp](lib/win_near.cpp) | 588/581 | 0.8495 | +0x53 `+0x53 jge 0x245 [0f 8d ec 01 00 00]` → `+0x53 jge 0x6b [7d 16]` | alternate |
| `0x2e7cf` | `win_2e7cf` | [lib/win_near.cpp](lib/win_near.cpp) | 733/754 | 0.7389 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x2eb41` | `win_2eb41` | [lib/win_near.cpp](lib/win_near.cpp) | 274/274 | 0.9540 | +0x74 `+0x74 mov eax, dword ptr [ebp - 0x20] [8b 45 e0]` → `+0x74 imul edx, dword ptr [ebp - 0x1c], 0xa0 [69 55 e4 a0 00 00 00]` | alternate |
| `0x2ecbb` | `win_2ecbb` | [lib/win_near.cpp](lib/win_near.cpp) | 334/380 | 0.6883 | +0x8 `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` → `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` | alternate |
| `0x2ee09` | `mono_menu_add` | [lib/win_near.cpp](lib/win_near.cpp) | 348/336 | 0.9545 | +0x17 `+0x15 mov dword ptr [ebp - 8], 0 [c7 45 f8 00 00 00 00]` → `+0x15 mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` | alternate |
| `0x2f03c` | `win_2f03c` | [lib/win_near.cpp](lib/win_near.cpp) | 122/127 | 0.8864 | +0x26 `+0x25 jmp 0x73 [eb 4c]` → `+0x25 jmp 0x78 [eb 51]` | alternate |
| `0x2f0b6` | `mono_menubar_click` | [lib/win_near.cpp](lib/win_near.cpp) | 213/224 | 0.5395 | +0x22 `+0x22 jmp 0x2d [eb 09]` → `+0x22 cmp dword ptr [ebp - 8], 0 [83 7d f8 00]` | alternate |
| `0x2f18b` | `mono_dropdown` | [lib/win_near.cpp](lib/win_near.cpp) | 301/355 | 0.8491 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x2f2b8` | `win_2f2b8` | [lib/win_near.cpp](lib/win_near.cpp) | 570/551 | 0.8550 | +0x33 `+0x32 je 0x66 [74 32]` → `+0x32 je 0x62 [74 2e]` | alternate |
| `0x2f4f2` | `win_2f4f2` | [lib/win_near.cpp](lib/win_near.cpp) | 126/129 | 0.9663 | +0x38 `+0x37 jmp 0x77 [eb 3e]` → `+0x37 jmp 0x7a [eb 41]` | alternate |
| `0x2f570` | `win_2f570` | [lib/win_near.cpp](lib/win_near.cpp) | 95/108 | 0.7826 | +0xc `+0xc mov edx, dword ptr [ebp + 0x14] [8b 55 14]` → `+0xc imul edx, dword ptr [ebp + 0x18], 0xa0 [69 55 18 a0 00 00 00]` | alternate |
| `0x2f5cf` | `win_2f5cf` | [lib/win_near.cpp](lib/win_near.cpp) | 125/139 | 0.8539 | +0x22 `+0x21 jge 0x76 [7d 53]` → `+0x21 jge 0x84 [7d 61]` | alternate |
| `0x2f64c` | `win_2f64c` | [lib/win_near.cpp](lib/win_near.cpp) | 490/505 | 0.7273 | +0x8 `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` → `+0x6 sub esp, 0x40 [81 ec 40 00 00 00]` | alternate |
| `0x2f836` | `win_2f836` | [lib/win_near.cpp](lib/win_near.cpp) | 563/590 | 0.6250 | +0x8 `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` → `+0x6 sub esp, 0x4c [81 ec 4c 00 00 00]` | alternate |
| `0x2fa69` | `win_2fa69` | [lib/win_near.cpp](lib/win_near.cpp) | 428/431 | 0.8986 | +0x51 `+0x4f je 0xf1 [0f 84 9c 00 00 00]` → `+0x4f je 0xf3 [0f 84 9e 00 00 00]` | alternate |
| `0x2fc15` | `mono_poll_ui` | [lib/win_near.cpp](lib/win_near.cpp) | 329/398 | 0.6400 | +0x8 `+0x6 sub esp, 0 [81 ec 00 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x2fd5e` | `win_2fd5e` | [lib/win_near.cpp](lib/win_near.cpp) | 296/284 | 0.8197 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x2fe86` | `mono_text_entry` | [lib/win_near.cpp](lib/win_near.cpp) | 715/786 | 0.7406 | +0x8 `+0x6 sub esp, 0x80 [81 ec 80 00 00 00]` → `+0x6 sub esp, 0x94 [81 ec 94 00 00 00]` | alternate |
| `0x30256` | `dbgmenu_file_save_to_file` | [lib/win_near.cpp](lib/win_near.cpp) | 466/456 | 0.9320 | +0x28 `+0x28 mov byte ptr [ebp - 4], al [88 45 fc]` → `+0x28 mov dword ptr [ebp - 4], eax [89 45 fc]` | alternate |
| `0x3048d` | `dbgmenu_windows_refresh_data` | [lib/win_near.cpp](lib/win_near.cpp) | 97/99 | 0.9620 | +0x36 `+0x35 je 0x5a [74 23]` → `+0x35 je 0x40 [74 09]` | alternate |
| `0x304ee` | `dbgmenu_tools_memory_find_name` | [lib/win_near.cpp](lib/win_near.cpp) | 57/50 | 0.9388 | +0x25 `+0x24 je 0x32 [74 0c]` → `+0x24 je 0x2b [74 05]` | alternate |
| `0x30527` | `dbgmenu_tools_memory_find_min` | [lib/win_near.cpp](lib/win_near.cpp) | 66/62 | 0.9643 | +0x25 `+0x24 je 0x3b [74 15]` → `+0x24 je 0x37 [74 11]` | alternate |
| `0x30569` | `dbgmenu_tools_memory_find_max` | [lib/win_near.cpp](lib/win_near.cpp) | 66/62 | 0.9643 | +0x25 `+0x24 je 0x3b [74 15]` → `+0x24 je 0x37 [74 11]` | alternate |
| `0x30666` | `debug_load_world` | [lib/win_near.cpp](lib/win_near.cpp) | 69/68 | 0.9508 | +0x25 `+0x24 je 0x3e [74 18]` → `+0x24 je 0x3d [74 17]` | alternate |
| `0x30701` | `mono_debug_enabled` | [lib/win_near.cpp](lib/win_near.cpp) | 128/134 | 0.9070 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x30781` | `win_30781` | [lib/win_near.cpp](lib/win_near.cpp) | 66/64 | 0.8800 | +0x13 `+0x13 mov eax, 0 [b8 00 00 00 00]` → `+0x13 push 0x1034bc [68 bc 34 10 00]` | alternate |
| `0x307c3` | `dbgmenu_objects_display_object_name` | [lib/win_near.cpp](lib/win_near.cpp) | 131/129 | 0.9697 | +0x14 `+0x13 je 0x31 [74 1c]` → `+0x13 je 0x2f [74 1a]` | alternate |
| `0x30846` | `win_30846` | [lib/win_near.cpp](lib/win_near.cpp) | 237/197 | 0.6552 | +0x13 `+0x13 je 0xe8 [0f 84 cf 00 00 00]` → `+0x13 je 0x1b [74 06]` | alternate |
| `0x30933` | `win_30933` | [lib/win_near.cpp](lib/win_near.cpp) | 107/106 | 0.8267 | +0x1b `+0x1a je 0x64 [74 48]` → `+0x1a je 0x63 [74 47]` | alternate |
| `0x3105d` | `dbgmenu_combat_toggle_debug` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 187/187 | 0.8065 | +0x2c `+0x2a lea eax, [ebp - 0xc] [8d 45 f4]` → `+0x2a lea eax, [ebp - 0x10] [8d 45 f0]` | alternate |
| `0x31144` | `awayteam_undefined_type_item` | [objects/awayteam_exact.cpp](objects/awayteam_exact.cpp) | 550/552 | 0.9972 | +0x25 `+0x23 jae 0x21f [0f 83 f6 01 00 00]` → `+0x23 jae 0x221 [0f 83 f8 01 00 00]` | alternate |
| `0x314cc` | `awayteam_314cc` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 251/227 | 0.8902 | +0x37 `+0x37 jmp 0x3c [e9 00 00 00 00]` → `+0x37 cmp dword ptr [ebp - 4], 0 [83 7d fc 00]` | alternate |
| `0x319a4` | `awayteam_319a4` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 730/715 | 0.9127 | +0x4b `+0x4a jae 0xc2 [73 76]` → `+0x4a jae 0xbb [73 6f]` | alternate |
| `0x31c7e` | `awayteam_31c7e` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 444/440 | 0.9539 | +0x8c `+0x8b jae 0xd0 [73 43]` → `+0x8b jae 0xcc [73 3f]` | alternate |
| `0x31e3a` | `awayteam_31e3a` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 569/552 | 0.8092 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x32116` | `awayteam_32116` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 374/394 | 0.7240 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x3228c` | `awayteam_3228c` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 1520/1518 | 0.8861 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x36e54` | `awayteam_36e54` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 253/253 | 0.7836 | +0x8 `+0x6 sub esp, 0x114 [81 ec 14 01 00 00]` → `+0x6 sub esp, 0x118 [81 ec 18 01 00 00]` | alternate |
| `0x36f51` | `awayteam_current_person_set` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 676/669 | 0.8986 | +0x8 `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0x371f5` | `awayteam_say_fail_line` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 110/110 | 0.9722 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x37263` | `awayteam_37263` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 932/1040 | 0.6534 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0x37607` | `awayteam_37607` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 369/363 | 0.8245 | +0x8 `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x37778` | `awayteam_37778` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 332/376 | 0.8626 | +0x8 `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` → `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` | alternate |
| `0x378c4` | `awayteam_bad_verb_prep` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 326/373 | 0.6286 | +0x8 `+0x6 sub esp, 0x7c [81 ec 7c 00 00 00]` → `+0x6 sub esp, 0x88 [81 ec 88 00 00 00]` | alternate |
| `0x37a0a` | `awayteam_37a0a` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 346/356 | 0.6800 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x37b64` | `awayteam_37b64` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 613/626 | 0.8148 | +0xf `+0xf mov dword ptr [ebp - 4], eax [89 45 fc]` → `+0xf cmp dword ptr [eax + 0x10], 0x18f [81 78 10 8f 01 00 00]` | alternate |
| `0x37dc9` | `awayteam_37dc9` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 458/452 | 0.7889 | +0x8 `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` → `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` | alternate |
| `0x37f93` | `awayteam_37f93` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 2328/2455 | 0.7198 | +0x8 `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` → `+0x6 sub esp, 0x44 [81 ec 44 00 00 00]` | alternate |
| `0x38913` | `awayteam_38913` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 121/116 | 0.8571 | +0x11 `+0x10 je 0x36 [74 24]` → `+0x10 je 0x32 [74 20]` | alternate |
| `0x3898c` | `awayteam_3898c` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 116/120 | 0.8916 | +0xc `+0xc mov edx, dword ptr [0] [8b 15 00 00 00 00]` → `+0xc xor edx, edx [31 d2]` | alternate |
| `0x38a00` | `awayteam_38a00` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 340/378 | 0.6818 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x38b54` | `awayteam_38b54` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 164/156 | 0.8571 | +0x4f `+0x4f je 0x6b [74 1a]` → `+0x4f jne 0x7c [75 2b]` | alternate |
| `0x38bf8` | `awayteam_38bf8` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 358/342 | 0.7962 | +0x8 `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` → `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` | alternate |
| `0x38d5e` | `awayteam_38d5e` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 218/219 | 0.9173 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x38e38` | `awayteam_38e38` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 178/186 | 0.8870 | +0x1d `+0x1d cmp byte ptr [0], 1 [80 3d 00 00 00 00 01]` → `+0x1d xor eax, eax [31 c0]` | alternate |
| `0x38f7b` | `awayteam_38f7b` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 66/60 | 0.8400 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x38fbd` | `awayteam_38fbd` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 655/635 | 0.6383 | +0x8 `+0x6 sub esp, 0x4c [81 ec 4c 00 00 00]` → `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` | alternate |
| `0x3928c` | `awayteam_3928c` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 834/826 | 0.7009 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x395ce` | `awayteam_395ce` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 69/69 | 0.9565 | +0x13 `+0x13 jle 0x34 [7e 1f]` → `+0x13 jbe 0x34 [76 1f]` | alternate |
| `0x3965f` | `awayteam_3965f` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 528/516 | 0.9375 | +0x22 `+0x21 jge 0x135 [0f 8d 0e 01 00 00]` → `+0x21 jae 0x12d [0f 83 06 01 00 00]` | alternate |
| `0x3986f` | `awayteam_3986f` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 834/833 | 0.7820 | +0x8 `+0x6 sub esp, 0x48 [81 ec 48 00 00 00]` → `+0x6 sub esp, 0x50 [81 ec 50 00 00 00]` | alternate |
| `0x39bb1` | `awayteam_39bb1` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 56/56 | 0.9524 | +0x28 `+0x27 sar eax, 0x18 [c1 f8 18]` → `+0x27 shr eax, 0x18 [c1 e8 18]` | alternate |
| `0x39be9` | `awayteam_39be9` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 545/525 | 0.5811 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x39e0a` | `awayteam_39e0a` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 4305/4249 | 0.6653 | +0x8 `+0x6 sub esp, 0x110 [81 ec 10 01 00 00]` → `+0x6 sub esp, 0x10c [81 ec 0c 01 00 00]` | alternate |
| `0x3b06d` | `awayteam_3b06d` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 210/233 | 0.8254 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x3b13f` | `away_ui_build` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 589/587 | 0.9716 | +0x15 `+0x13 je 0x157 [0f 84 3e 01 00 00]` → `+0x13 je 0x155 [0f 84 3c 01 00 00]` | alternate |
| `0x3b486` | `awayteam_3b486` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 1793/1615 | 0.6978 | +0x8 `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x3bb87` | `awayteam_3bb87` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 108/110 | 0.9565 | +0x3a `+0x39 jmp 0x5d [eb 22]` → `+0x39 jmp 0x5f [eb 24]` | alternate |
| `0x3bc6a` | `awayteam_3bc6a` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 135/131 | 0.8267 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x3bcf1` | `away_mission_loop` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 1579/1525 | 0.7720 | +0x8 `+0x6 sub esp, 0x98 [81 ec 98 00 00 00]` → `+0x6 sub esp, 0xb0 [81 ec b0 00 00 00]` | alternate |
| `0x3c31c` | `awayteam_3c31c` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 233/284 | 0.3200 | +0x14 `+0x12 mov dword ptr [ebp - 0x18], eax [89 45 e8]` → `+0x12 mov dword ptr [ebp - 0x14], eax [89 45 ec]` | alternate |
| `0x3c405` | `awayteam_3c405` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 265/249 | 0.8313 | +0x8 `+0x6 sub esp, 0x408 [81 ec 08 04 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x3c50e` | `dbgmenu_objects_display_object` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 142/140 | 0.9714 | +0x14 `+0x13 je 0x31 [74 1c]` → `+0x13 je 0x2f [74 1a]` | alternate |
| `0x3c5d9` | `awayteam_3c5d9` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 331/336 | 0.8927 | +0x23 `+0x21 mov dword ptr [ebp - 0xc], 0xffffffff [c7 45 f4 ff ff ff ff]` → `+0x21 mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` | alternate |
| `0x3c724` | `awayteam_3c724` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 219/220 | 0.9804 | +0x2d `+0x2d mov eax, dword ptr [ebp - 0x10] [8b 45 f0]` → `+0x2d mov dword ptr [ebp - 0x14], 0 [c7 45 ec 00 00 00 00]` | alternate |
| `0x3c7ff` | `awayteam_3c7ff` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 411/430 | 0.6886 | +0x8 `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` → `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` | alternate |
| `0x3c99a` | `awayteam_3c99a` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 319/320 | 0.9865 | +0x34 `+0x34 mov eax, dword ptr [ebp - 0x28] [8b 45 d8]` → `+0x34 mov dword ptr [ebp - 0x2c], 0 [c7 45 d4 00 00 00 00]` | alternate |
| `0x3cad9` | `awayteam_3cad9` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 285/292 | 0.8528 | +0x34 `+0x34 mov eax, dword ptr [ebp - 0x28] [8b 45 d8]` → `+0x34 mov dword ptr [ebp - 0x2c], 0 [c7 45 d4 00 00 00 00]` | alternate |
| `0x3cc3c` | `awayteam_3cc3c` | [objects/awayteam_near.cpp](objects/awayteam_near.cpp) | 56/50 | 0.7143 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x3ccc4` | `awaycurs_set_hint_timer` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 273/220 | 0.7651 | +0x26 `+0x26 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x26 cmp dword ptr [ebp + 0x14], -2 [83 7d 14 fe]` | alternate |
| `0x3cdf3` | `awaycurs_3cdf3` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 99/106 | 0.7561 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x3ce56` | `awaycurs_3ce56` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 68/70 | 0.7333 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x3ce9a` | `awaycurs_3ce9a` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 271/266 | 0.8449 | +0x21 `+0x21 je 0xe2 [0f 84 bb 00 00 00]` → `+0x21 jne 0x4e [75 2b]` | alternate |
| `0x3cfa9` | `awaycurs_find_hint` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 589/620 | 0.8533 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x3d380` | `awaycurs_3d380` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 175/177 | 0.9592 | +0x53 `+0x53 mov dword ptr [0], eax [a3 00 00 00 00]` → `+0x53 mov word ptr [0], ax [66 a3 00 00 00 00]` | alternate |
| `0x3d483` | `awaycurs_3d483` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 407/387 | 0.8835 | +0xd `+0xc push 0x80 [68 80 00 00 00]` → `+0xc push 0xf463c [68 3c 46 0f 00]` | alternate |
| `0x3d691` | `awaycurs_3d691` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 256/214 | 0.5103 | +0x12 `+0x12 jmp 0x71 [eb 5d]` → `+0x12 cmp dword ptr [ebp + 0x14], 1 [83 7d 14 01]` | alternate |
| `0x3d791` | `awaycurs_3d791` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 268/274 | 0.8732 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x3d89d` | `awaycurs_3d89d` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 717/769 | 0.7621 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x3db6a` | `awaycurs_3db6a` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 280/249 | 0.6133 | +0xc `+0xc mov al, byte ptr [ebp + 0x14] [8a 45 14]` → `+0xc xor eax, eax [31 c0]` | alternate |
| `0x3dcd0` | `awaycurs_3dcd0` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 374/357 | 0.4941 | +0x8 `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x3de46` | `awaycurs_3de46` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 322/371 | 0.5301 | +0x1f `+0x1d mov edx, dword ptr [ebp + 0x20] [8b 55 20]` → `+0x1d mov edx, dword ptr [ebp + 0x2c] [8b 55 2c]` | alternate |
| `0x3df88` | `awaycurs_3df88` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 93/122 | 0.5455 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x3dfe5` | `awaycurs_snap_to_region_cell` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 283/282 | 0.4184 | +0x13 `+0x13 jmp 0x18 [eb 03]` → `+0x13 mov eax, dword ptr [ebp + 0x1c] [8b 45 1c]` | alternate |
| `0x3e100` | `awaycurs_3e100` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 425/420 | 0.8767 | +0x8 `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` → `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` | alternate |
| `0x3e2a9` | `awaycurs_avoid_walkers` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 947/1047 | 0.8266 | +0x8 `+0x6 sub esp, 0x58 [81 ec 58 00 00 00]` → `+0x6 sub esp, 0x70 [81 ec 70 00 00 00]` | alternate |
| `0x3e65c` | `awaycurs_3e65c` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 311/317 | 0.9083 | +0x13 `+0x12 jle 0x5c [7e 48]` → `+0x12 jle 0x27 [7e 13]` | alternate |
| `0x3e793` | `awaycurs_search_regions` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 2308/2318 | 0.7990 | +0x8 `+0x6 sub esp, 0x54 [81 ec 54 00 00 00]` → `+0x6 sub esp, 0x5c [81 ec 5c 00 00 00]` | alternate |
| `0x3f097` | `awaycurs_3f097` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 102/129 | 0.7907 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x3f0fd` | `awaycurs_plan_path` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 743/713 | 0.7767 | +0x15 `+0x14 lea eax, [ebp - 0x408] [8d 85 f8 fb ff ff]` → `+0x14 lea eax, [ebp - 0x14] [8d 45 ec]` | alternate |
| `0x3f3e4` | `awaycurs_3f3e4` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 301/295 | 0.8502 | +0xc `+0xc mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` → `+0xc mov byte ptr [ebp - 4], 0 [c6 45 fc 00]` | alternate |
| `0x3f511` | `awaycurs_find_region_at` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 676/662 | 0.7663 | +0x8 `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` → `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` | alternate |
| `0x3f7b5` | `awaycurs_entrance_position` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 211/201 | 0.7092 | +0x21 `+0x21 jmp 0x26 [eb 03]` → `+0x21 mov eax, dword ptr [ebp - 0xc] [8b 45 f4]` | alternate |
| `0x3f888` | `awaycurs_region_depth` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 473/368 | 0.5662 | +0x8 `+0x6 sub esp, 0x48 [81 ec 48 00 00 00]` → `+0x6 sub esp, 0x54 [81 ec 54 00 00 00]` | alternate |
| `0x3fa61` | `awaycurs_depth_scale_at` | [objects/awaycurs_near.cpp](objects/awaycurs_near.cpp) | 342/358 | 0.9099 | +0x8 `+0x6 sub esp, 0x74 [81 ec 74 00 00 00]` → `+0x6 sub esp, 0x78 [81 ec 78 00 00 00]` | alternate |
| `0x3fbb7` | `regions_load_screen` | [objects/regions.cpp](objects/regions.cpp) | 635/619 | 0.6961 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x3fe32` | `regions_find_index` | [objects/regions.cpp](objects/regions.cpp) | 108/99 | 0.6757 | +0x19 `+0x17 mov dword ptr [ebp - 4], eax [89 45 fc]` → `+0x17 mov dword ptr [ebp - 8], eax [89 45 f8]` | alternate |
| `0x3fe9e` | `regions_flag_ptr` | [objects/regions.cpp](objects/regions.cpp) | 162/191 | 0.7869 | +0x1a `+0x1a jmp 0x25 [eb 09]` → `+0x1a cmp dword ptr [ebp - 8], 0 [83 7d f8 00]` | alternate |
| `0x3ff9c` | `saveio_screen_regions` | [objects/regions.cpp](objects/regions.cpp) | 433/437 | 0.7925 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x40180` | `regions_count_replay_pages` | [objects/regions.cpp](objects/regions.cpp) | 156/152 | 0.8352 | +0x16 `+0x16 mov eax, dword ptr [0] [a1 00 00 00 00]` → `+0x16 mov dword ptr [0], 0 [c7 05 00 00 00 00 00 00 00 00]` | alternate |
| `0x4021c` | `tricord_mode_switch` | [objects/tricord_near.cpp](objects/tricord_near.cpp) | 529/518 | 0.8732 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x4042d` | `tricord_4042d` | [objects/tricord_near.cpp](objects/tricord_near.cpp) | 215/195 | 0.6349 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x40504` | `tricord_40504` | [objects/tricord_near.cpp](objects/tricord_near.cpp) | 200/180 | 0.8034 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x405cc` | `tricord_405cc` | [objects/tricord_near.cpp](objects/tricord_near.cpp) | 323/315 | 0.9231 | +0x13 `+0x13 jne 0x21 [75 0c]` → `+0x13 je 0x12a [0f 84 11 01 00 00]` | alternate |
| `0x4070f` | `tricord_4070f` | [objects/tricord_near.cpp](objects/tricord_near.cpp) | 319/319 | 0.9349 | +0x18 `+0x17 jge 0x12e [0f 8d 11 01 00 00]` → `+0x17 jae 0x12e [0f 83 11 01 00 00]` | alternate |
| `0x4086b` | `tricord_draw_page` | [objects/tricord_near.cpp](objects/tricord_near.cpp) | 1217/1243 | 0.8664 | +0x8 `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` → `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` | alternate |
| `0x40d2c` | `tricord_create_controls` | [objects/tricord_near.cpp](objects/tricord_near.cpp) | 1534/1532 | 0.7813 | +0x22 `+0x21 mov dword ptr [ebp - 0x80], eax [89 45 80]` → `+0x21 mov dword ptr [ebp - 0x84], eax [89 85 7c ff ff ff]` | alternate |
| `0x4132a` | `tricord_show_reading` | [objects/tricord_near.cpp](objects/tricord_near.cpp) | 611/676 | 0.8000 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x4158d` | `tricord_run` | [objects/tricord_near.cpp](objects/tricord_near.cpp) | 821/833 | 0.7457 | +0x8 `+0x6 sub esp, 0x48 [81 ec 48 00 00 00]` → `+0x6 sub esp, 0x58 [81 ec 58 00 00 00]` | alternate |
| `0x41ae0` | `tricord_static_init` | [objects/tricord_near.cpp](objects/tricord_near.cpp) | 66/52 | 0.8182 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x41b53` | `tricord_phaser_origin` | [objects/tricord_near.cpp](objects/tricord_near.cpp) | 496/487 | 0.8652 | +0x30 `+0x2e jg 0xd0 [0f 8f 9c 00 00 00]` → `+0x2e jg 0xc4 [0f 8f 90 00 00 00]` | alternate |
| `0x41d43` | `phasanim_41d43` | [movement/phasanim_near.cpp](movement/phasanim_near.cpp) | 374/406 | 0.7338 | +0x8 `+0x6 sub esp, 0x58 [81 ec 58 00 00 00]` → `+0x6 sub esp, 0x60 [81 ec 60 00 00 00]` | alternate |
| `0x41eb9` | `phasanim_41eb9` | [movement/phasanim_near.cpp](movement/phasanim_near.cpp) | 91/88 | 0.6087 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x41f14` | `phasanim_load_impact_images` | [movement/phasanim_near.cpp](movement/phasanim_near.cpp) | 266/260 | 0.8603 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x4201e` | `phasanim_4201e` | [movement/phasanim_near.cpp](movement/phasanim_near.cpp) | 907/897 | 0.8020 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x423a9` | `phasanim_423a9` | [movement/phasanim_near.cpp](movement/phasanim_near.cpp) | 2366/2486 | 0.6524 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x42d14` | `phasanim_42d14` | [movement/phasanim_near_opt.cpp](movement/phasanim_near_opt.cpp) | 32/144 | 0.0000 | +0x0 `+0x0 add eax, dword ptr [eax] [03 00]` → `+0x0 push ebx [53]` | alternate |
| `0x42d34` | `phasanim_42d34` | [movement/phasanim_near.cpp](movement/phasanim_near.cpp) | 74/59 | 0.8421 | +0xe `+0xe mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0xe push 0 [6a 00]` | alternate |
| `0x42e30` | `screen_point_get_x` | [movement/phasanim_near.cpp](movement/phasanim_near.cpp) | 31/45 | 0.7568 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x42ee4` | `phasanim_42ee4` | [movement/phasanim_near.cpp](movement/phasanim_near.cpp) | 146/108 | 0.7692 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x42f76` | `astro_load_state` | [astro/astro_near.cpp](astro/astro_near.cpp) | 105/105 | 0.8889 | +0x8 `+0x6 sub esp, 0 [81 ec 00 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x43197` | `voice_play` | [astro/astro_near.cpp](astro/astro_near.cpp) | 158/159 | 0.9375 | +0x2b `+0x2b xor eax, eax [31 c0]` → `+0x2b push 0 [6a 00]` | alternate |
| `0x43235` | `astro_43235` | [astro/astro_near.cpp](astro/astro_near.cpp) | 96/112 | 0.5846 | +0x8 `+0x6 sub esp, 0 [81 ec 00 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x43295` | `astro_open` | [astro/astro_near.cpp](astro/astro_near.cpp) | 1245/1250 | 0.6371 | +0x8 `+0x6 sub esp, 0x40 [81 ec 40 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x43772` | `astro_set_impulse_only` | [astro/astro_near.cpp](astro/astro_near.cpp) | 97/96 | 0.9492 | +0x14 `+0x14 cmp byte ptr [0], 0 [80 3d 00 00 00 00 00]` → `+0x14 movsx eax, byte ptr [ebp + 0x14] [0f be 45 14]` | alternate |
| `0x437d3` | `astro_idle_tick` | [astro/astro.cpp](astro/astro.cpp) | 674/676 | 0.9888 | +0x1c `+0x1a je 0x14f [0f 84 2f 01 00 00]` → `+0x1a je 0x151 [0f 84 31 01 00 00]` | alternate |
| `0x437d3` | `astro_idle_tick` | [astro/astro_near.cpp](astro/astro_near.cpp) | 674/682 | 0.4543 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x43a75` | `astro_43a75` | [astro/astro_near.cpp](astro/astro_near.cpp) | 162/149 | 0.6374 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x43b17` | `astro_draw_screen_tabs` | [astro/astro_near.cpp](astro/astro_near.cpp) | 247/245 | 0.9290 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x43c0e` | `astro_draw_tab_image` | [astro/astro_near.cpp](astro/astro_near.cpp) | 226/226 | 0.9881 | +0x58 `+0x58 jmp 0x81 [eb 27]` → `+0x58 mov eax, eax [8b c0]` | alternate |
| `0x43cf0` | `astro_43cf0` | [astro/astro_near.cpp](astro/astro_near.cpp) | 748/761 | 0.6174 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x43fdc` | `astro_43fdc` | [astro/astro_near.cpp](astro/astro_near.cpp) | 251/224 | 0.6825 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x440d7` | `astro_440d7` | [astro/astro_near.cpp](astro/astro_near.cpp) | 127/147 | 0.5250 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x44156` | `astro_44156` | [astro/astro_near.cpp](astro/astro_near.cpp) | 127/107 | 0.6000 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x441d5` | `astro_441d5` | [astro/astro_near.cpp](astro/astro_near.cpp) | 127/147 | 0.5250 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x44254` | `astro_44254` | [astro/astro_near.cpp](astro/astro_near.cpp) | 127/107 | 0.6000 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x442d3` | `astro_442d3` | [astro/astro_near.cpp](astro/astro_near.cpp) | 127/147 | 0.5250 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x44352` | `astro_44352` | [astro/astro_near.cpp](astro/astro_near.cpp) | 127/107 | 0.6000 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x443fd` | `astro_443fd` | [astro/astro_near.cpp](astro/astro_near.cpp) | 522/525 | 0.8207 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x4465e` | `astro_4465e` | [astro/astro_near.cpp](astro/astro_near.cpp) | 280/252 | 0.8529 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x44776` | `astro_44776` | [astro/astro_near.cpp](astro/astro_near.cpp) | 266/297 | 0.7215 | +0xc `+0xc mov dx, word ptr [0] [66 8b 15 00 00 00 00]` → `+0xc mov eax, dword ptr [ebp + 0x14] [8b 45 14]` | alternate |
| `0x44880` | `astro_plot_course` | [astro/astro.cpp](astro/astro.cpp) | 4306/4307 | 0.9683 | +0xe `+0xc mov dword ptr [ebp - 8], 0 [c7 45 f8 00 00 00 00]` → `+0xc mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` | alternate |
| `0x44880` | `astro_44880` | [astro/astro_near.cpp](astro/astro_near.cpp) | 4306/5222 | 0.4715 | +0x8 `+0x6 sub esp, 0x108 [81 ec 08 01 00 00]` → `+0x6 sub esp, 0x16c [81 ec 6c 01 00 00]` | alternate |
| `0x45a23` | `astro_45a23` | [astro/astro_near.cpp](astro/astro_near.cpp) | 1050/1242 | 0.7034 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x45e3d` | `astro_45e3d` | [astro/astro_near.cpp](astro/astro_near.cpp) | 198/202 | 0.9051 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x45f25` | `astro_45f25` | [astro/astro_near.cpp](astro/astro_near.cpp) | 309/294 | 0.8369 | +0x1a `+0x1a jge 0x26 [7d 0a]` → `+0x1a jae 0x26 [73 0a]` | alternate |
| `0x4605a` | `astro_4605a` | [astro/astro_near.cpp](astro/astro_near.cpp) | 306/291 | 0.8652 | +0x1a `+0x1a jge 0x26 [7d 0a]` → `+0x1a jae 0x26 [73 0a]` | alternate |
| `0x4618c` | `astro_can_engage` | [astro/astro_near.cpp](astro/astro_near.cpp) | 274/300 | 0.8727 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x4629e` | `astro_engage` | [astro/astro.cpp](astro/astro.cpp) | 712/712 | 0.9363 | +0x87 `+0x87 mov edx, dword ptr [0] [8b 15 00 00 00 00]` → `+0x87 mov eax, dword ptr [0] [a1 00 00 00 00]` | alternate |
| `0x4629e` | `astro_4629e` | [astro/astro_near.cpp](astro/astro_near.cpp) | 712/938 | 0.2516 | +0x8 `+0x6 sub esp, 0x44 [81 ec 44 00 00 00]` → `+0x6 sub esp, 0x58 [81 ec 58 00 00 00]` | alternate |
| `0x46566` | `astro_engage_pressed` | [astro/astro.cpp](astro/astro.cpp) | 737/744 | 0.8048 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x46566` | `astro_engage_pressed` | [astro/astro_near.cpp](astro/astro_near.cpp) | 737/741 | 0.7762 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x4688e` | `astro_open_course_panel` | [astro/astro.cpp](astro/astro.cpp) | 1215/1215 | 0.9909 | +0x479 `+0x479 jne 0x487 [75 0c]` → `+0x479 je 0x487 [74 0c]` | alternate |
| `0x4688e` | `astro_4688e` | [astro/astro_near.cpp](astro/astro_near.cpp) | 1215/1206 | 0.7742 | +0x15 `+0x13 jne 0x411 [0f 85 f8 03 00 00]` → `+0x13 jne 0x402 [0f 85 e9 03 00 00]` | alternate |
| `0x46d4d` | `astro_open_display_panel` | [astro/astro.cpp](astro/astro.cpp) | 2284/2287 | 0.7337 | +0x1c `+0x1a mov dword ptr [ebp - 0x10], eax [89 45 f0]` → `+0x1a mov dword ptr [ebp - 0x14], eax [89 45 ec]` | alternate |
| `0x46d4d` | `astro_46d4d` | [astro/astro_near.cpp](astro/astro_near.cpp) | 2284/2351 | 0.8198 | +0x8 `+0x6 sub esp, 0xa4 [81 ec a4 00 00 00]` → `+0x6 sub esp, 0xb0 [81 ec b0 00 00 00]` | alternate |
| `0x47639` | `astro_47639` | [astro/astro_near.cpp](astro/astro_near.cpp) | 2714/2714 | 0.9881 | +0x78 `+0x78 mov eax, dword ptr [ebp - 0x94] [8b 85 6c ff ff ff]` → `+0x78 mov al, byte ptr [ebp - 0x94] [8a 85 6c ff ff ff]` | alternate |
| `0x480d3` | `astro_480d3` | [astro/astro_near.cpp](astro/astro_near.cpp) | 296/296 | 0.7527 | +0x23 `+0x21 mov dword ptr [ebp - 0x18], eax [89 45 e8]` → `+0x21 mov dword ptr [ebp - 0x1c], eax [89 45 e4]` | alternate |
| `0x481fb` | `astro_481fb` | [astro/astro_near.cpp](astro/astro_near.cpp) | 148/132 | 0.7442 | +0x14 `+0x13 je 0x4f [74 3a]` → `+0x13 je 0x47 [74 32]` | alternate |
| `0x4828f` | `astro_run` | [astro/astro.cpp](astro/astro.cpp) | 3127/3157 | 0.8587 | +0x8 `+0x6 sub esp, 0xb4 [81 ec b4 00 00 00]` → `+0x6 sub esp, 0xb8 [81 ec b8 00 00 00]` | alternate |
| `0x4828f` | `astro_updating_records_per` | [astro/astro_near.cpp](astro/astro_near.cpp) | 3127/3129 | 0.7511 | +0x18 `+0x16 or byte ptr [ebp - 4], 1 [80 4d fc 01]` → `+0x16 or byte ptr [ebp - 0xc], 1 [80 4d f4 01]` | alternate |
| `0x48ec6` | `astro_sector_name` | [astro/astro_near.cpp](astro/astro_near.cpp) | 170/175 | 0.8926 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x48f70` | `astro_selection_to_cursor` | [astro/astro.cpp](astro/astro.cpp) | 667/666 | 0.9953 | +0xb5 `+0xb3 je 0x1b2 [0f 84 f9 00 00 00]` → `+0xb3 je 0x1b1 [0f 84 f8 00 00 00]` | alternate |
| `0x48f70` | `astro_48f70` | [astro/astro_near.cpp](astro/astro_near.cpp) | 667/655 | 0.6651 | +0x8 `+0x6 sub esp, 0x50 [81 ec 50 00 00 00]` → `+0x6 sub esp, 0x58 [81 ec 58 00 00 00]` | alternate |
| `0x4920b` | `astro_4920b` | [astro/astro_near.cpp](astro/astro_near.cpp) | 298/299 | 0.7094 | +0xe `+0xc lea edi, [ebp - 0x20] [8d 7d e0]` → `+0xc lea edi, [ebp - 0x14] [8d 7d ec]` | alternate |
| `0x49335` | `astro_this_sector_aligned` | [astro/astro_near.cpp](astro/astro_near.cpp) | 2059/2019 | 0.7223 | +0x97 `+0x96 sar eax, 0x18 [c1 f8 18]` → `+0x96 shr eax, 0x18 [c1 e8 18]` | alternate |
| `0x49b40` | `astro_49b40` | [astro/astro_near.cpp](astro/astro_near.cpp) | 592/654 | 0.5357 | +0x8 `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` → `+0x6 sub esp, 0x44 [81 ec 44 00 00 00]` | alternate |
| `0x49d90` | `astro_49d90` | [astro/astro_near.cpp](astro/astro_near.cpp) | 218/200 | 0.7152 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x49e6a` | `astro_49e6a` | [astro/astro_near.cpp](astro/astro_near.cpp) | 429/411 | 0.6134 | +0x8 `+0x6 sub esp, 0x44 [81 ec 44 00 00 00]` → `+0x6 sub esp, 0x48 [81 ec 48 00 00 00]` | alternate |
| `0x4a040` | `astro_4a040` | [astro/astro_near.cpp](astro/astro_near.cpp) | 257/251 | 0.9028 | +0x12 `+0x11 sar eax, 0x18 [c1 f8 18]` → `+0x11 shr eax, 0x18 [c1 e8 18]` | alternate |
| `0x4a141` | `astro_4a141` | [astro/astro_near.cpp](astro/astro_near.cpp) | 114/116 | 0.4176 | +0x1 `+0x1 push edi [57]` → `+0x1 push esi [56]` | alternate |
| `0x4a1b3` | `astro_4a1b3` | [astro/astro_near.cpp](astro/astro_near.cpp) | 140/120 | 0.5682 | +0x31 `+0x30 jmp 0x7f [eb 4d]` → `+0x30 jmp 0x5f [eb 2d]` | alternate |
| `0x4a23f` | `astro_4a23f` | [astro/astro_near.cpp](astro/astro_near.cpp) | 329/328 | 0.9519 | +0x16 `+0x15 jne 0x22 [75 0b]` → `+0x15 jne 0x26 [75 0f]` | alternate |
| `0x4a388` | `astro_4a388` | [astro/astro_near.cpp](astro/astro_near.cpp) | 1752/1963 | 0.6704 | +0x16 `+0x14 lea eax, [ebp - 0x5c] [8d 45 a4]` → `+0x14 lea eax, [ebp - 0x58] [8d 45 a8]` | alternate |
| `0x4aa60` | `astro_draw_distance_line` | [astro/astro.cpp](astro/astro.cpp) | 1181/1181 | 0.8927 | +0xe `+0xc lea eax, [ebp - 0x34] [8d 45 cc]` → `+0xc lea eax, [ebp - 0x2c] [8d 45 d4]` | alternate |
| `0x4aa60` | `astro_4aa60` | [astro/astro_near.cpp](astro/astro_near.cpp) | 1181/1287 | 0.8176 | +0x8 `+0x6 sub esp, 0xa4 [81 ec a4 00 00 00]` → `+0x6 sub esp, 0x98 [81 ec 98 00 00 00]` | alternate |
| `0x4aefd` | `astro_4aefd` | [astro/astro_near.cpp](astro/astro_near.cpp) | 81/81 | 0.6667 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x4c29a` | `astro_draw_system_view` | [astro/astro.cpp](astro/astro.cpp) | 2789/2790 | 0.9982 | +0x3ef `+0x3ed je 0xa60 [0f 84 6d 06 00 00]` → `+0x3ed je 0xa61 [0f 84 6e 06 00 00]` | alternate |
| `0x4c29a` | `astro_unscanned_star_system` | [astro/astro_near.cpp](astro/astro_near.cpp) | 2789/2781 | 0.7299 | +0x8 `+0x6 sub esp, 0x68 [81 ec 68 00 00 00]` → `+0x6 sub esp, 0x70 [81 ec 70 00 00 00]` | alternate |
| `0x4cd7f` | `astro_4cd7f` | [astro/astro_near.cpp](astro/astro_near.cpp) | 333/301 | 0.6904 | +0x58 `+0x57 sar eax, 0x10 [c1 f8 10]` → `+0x57 shr eax, 0x10 [c1 e8 10]` | alternate |
| `0x4cecc` | `astro_4cecc` | [astro/astro_near.cpp](astro/astro_near.cpp) | 403/425 | 0.6350 | +0xc `+0xc lea edi, [ebp - 0x20] [8d 7d e0]` → `+0xc mov eax, dword ptr [0] [a1 00 00 00 00]` | alternate |
| `0x4d05f` | `astro_4d05f` | [astro/astro_near.cpp](astro/astro_near.cpp) | 1964/2066 | 0.6053 | +0x8 `+0x6 sub esp, 0x88 [81 ec 88 00 00 00]` → `+0x6 sub esp, 0x80 [81 ec 80 00 00 00]` | alternate |
| `0x4d80b` | `astro_redraw_sector_grid` | [astro/astro.cpp](astro/astro.cpp) | 923/821 | 0.8636 | +0x8 `+0x6 sub esp, 0xfc [81 ec fc 00 00 00]` → `+0x6 sub esp, 0xec [81 ec ec 00 00 00]` | alternate |
| `0x4d80b` | `astro_redraw_sector_grid` | [astro/astro_near.cpp](astro/astro_near.cpp) | 923/816 | 0.8571 | +0x8 `+0x6 sub esp, 0xfc [81 ec fc 00 00 00]` → `+0x6 sub esp, 0xec [81 ec ec 00 00 00]` | alternate |
| `0x4dba6` | `astro_4dba6` | [astro/astro_near.cpp](astro/astro_near.cpp) | 366/342 | 0.6339 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x4dd14` | `astro_4dd14` | [astro/astro_near.cpp](astro/astro_near.cpp) | 173/164 | 0.6780 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x4ddc1` | `astro_4ddc1` | [astro/astro_near.cpp](astro/astro_near.cpp) | 231/224 | 0.7515 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x4dea8` | `astro_4dea8` | [astro/astro_near.cpp](astro/astro_near.cpp) | 227/224 | 0.8121 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x4df8b` | `astro_4df8b` | [astro/astro_near.cpp](astro/astro_near.cpp) | 394/396 | 0.9821 | +0x58 `+0x58 cmp byte ptr [0], 0 [80 3d 00 00 00 00 00]` → `+0x58 xor eax, eax [31 c0]` | alternate |
| `0x4e115` | `astro_4e115` | [astro/astro_near.cpp](astro/astro_near.cpp) | 532/560 | 0.6545 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x4e329` | `astro_asteroid_belt` | [astro/astro_near.cpp](astro/astro_near.cpp) | 447/448 | 0.8931 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x4e4e8` | `astro_4e4e8` | [astro/astro_near.cpp](astro/astro_near.cpp) | 55/77 | 0.6275 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x4e51f` | `astro_build_space_boxes` | [astro/astro.cpp](astro/astro.cpp) | 1743/1742 | 0.9769 | +0xc `+0xc mov byte ptr [ebp - 8], 0 [c6 45 f8 00]` → `+0xc or byte ptr [ebp - 4], 1 [80 4d fc 01]` | alternate |
| `0x4e51f` | `astro_4e51f` | [astro/astro_near.cpp](astro/astro_near.cpp) | 1743/1579 | 0.8127 | +0x8 `+0x6 sub esp, 0x78 [81 ec 78 00 00 00]` → `+0x6 sub esp, 0x60 [81 ec 60 00 00 00]` | alternate |
| `0x4ebee` | `astro_build_sector_boxes` | [astro/astro.cpp](astro/astro.cpp) | 1320/1322 | 0.9987 | +0x11b `+0x119 jge 0x307 [0f 8d e8 01 00 00]` → `+0x119 jge 0x309 [0f 8d ea 01 00 00]` | alternate |
| `0x4ebee` | `astro_4ebee` | [astro/astro_near.cpp](astro/astro_near.cpp) | 1320/1176 | 0.8390 | +0x8 `+0x6 sub esp, 0x5c [81 ec 5c 00 00 00]` → `+0x6 sub esp, 0x4c [81 ec 4c 00 00 00]` | alternate |
| `0x4f116` | `astro_build_system_boxes` | [astro/astro_near.cpp](astro/astro_near.cpp) | 1502/1467 | 0.4698 | +0x8 `+0x6 sub esp, 0x6c [81 ec 6c 00 00 00]` → `+0x6 sub esp, 0x74 [81 ec 74 00 00 00]` | alternate |
| `0x4f6f4` | `astro_4f6f4` | [astro/astro_near.cpp](astro/astro_near.cpp) | 248/239 | 0.5780 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x4f7ec` | `astro_set_ship_place` | [astro/astro_near.cpp](astro/astro_near.cpp) | 163/149 | 0.8506 | +0x13 `+0x13 jmp 0x1b [eb 06]` → `+0x13 cmp dword ptr [ebp - 4], 0x16 [83 7d fc 16]` | alternate |
| `0x4f88f` | `astro_its_current_destination` | [astro/astro_near.cpp](astro/astro_near.cpp) | 1162/1126 | 0.7330 | +0x8 `+0x6 sub esp, 0xc0 [81 ec c0 00 00 00]` → `+0x6 sub esp, 0xc8 [81 ec c8 00 00 00]` | alternate |
| `0x4fd19` | `astro_4fd19` | [astro/astro_near.cpp](astro/astro_near.cpp) | 272/264 | 0.6383 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x4fe29` | `astro_journey_tick` | [astro/astro_near.cpp](astro/astro_near.cpp) | 790/863 | 0.5766 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x5013f` | `astro_5013f` | [astro/astro_near.cpp](astro/astro_near.cpp) | 165/167 | 0.9630 | +0x18 `+0x18 cmp byte ptr [ebp + 0x14], 0 [80 7d 14 00]` → `+0x18 movsx edx, byte ptr [ebp + 0x14] [0f be 55 14]` | alternate |
| `0x5028f` | `astro_origin_kind` | [astro/astro_near.cpp](astro/astro_near.cpp) | 137/137 | 0.9130 | +0x2a `+0x2a je 0x52 [74 26]` → `+0x2a jne 0x37 [75 0b]` | alternate |
| `0x5036d` | `astro_pick_remark` | [astro/astro_near.cpp](astro/astro_near.cpp) | 631/647 | 0.7094 | +0x8 `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x505e4` | `astro_mark_body` | [astro/astro_near.cpp](astro/astro_near.cpp) | 41/50 | 0.6667 | +0x8 `+0x6 sub esp, 0 [81 ec 00 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x5060d` | `astro_at_location` | [astro/astro_near.cpp](astro/astro_near.cpp) | 147/176 | 0.6214 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x50998` | `astro_50998` | [astro/astro_near.cpp](astro/astro_near.cpp) | 45/39 | 0.9500 | +0x1c `+0x1a mov dword ptr [ebp + 0x14], eax [89 45 14]` → `+0x1a mov dword ptr [ebp - 4], eax [89 45 fc]` | alternate |
| `0x509c8` | `astro_509c8` | [astro/astro_near.cpp](astro/astro_near.cpp) | 49/43 | 0.9048 | +0x1a `+0x18 mov dword ptr [ebp + 0x14], eax [89 45 14]` → `+0x18 mov dword ptr [ebp - 4], eax [89 45 fc]` | alternate |
| `0x50b58` | `astromap_50b58` | [astro/astromap_near.cpp](astro/astromap_near.cpp) | 427/372 | 0.3175 | +0x8 `+0x6 sub esp, 0x138 [81 ec 38 01 00 00]` → `+0x6 sub esp, 0x128 [81 ec 28 01 00 00]` | alternate |
| `0x50d03` | `astromap_find_system_images` | [astro/astromap_near.cpp](astro/astromap_near.cpp) | 498/480 | 0.7917 | +0x15 `+0x12 cmp dword ptr [ebp + 0x14], 0xa0 [81 7d 14 a0 00 00 00]` → `+0x12 cmp dword ptr [ebp + 0x14], 0x9f [81 7d 14 9f 00 00 00]` | alternate |
| `0x50ef5` | `astromap_free_images` | [astro/astromap_near.cpp](astro/astromap_near.cpp) | 95/89 | 0.8056 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x50f54` | `astromap_50f54` | [astro/astromap_near.cpp](astro/astromap_near.cpp) | 2893/3177 | 0.6212 | +0x8 `+0x6 sub esp, 0x7c [81 ec 7c 00 00 00]` → `+0x6 sub esp, 0x98 [81 ec 98 00 00 00]` | alternate |
| `0x51b4d` | `astromap_copy_point_pair` | [astro/astromap_near.cpp](astro/astromap_near.cpp) | 52/78 | 0.5357 | +0xd `+0xc mov edi, dword ptr [ebp + 0x14] [8b 7d 14]` → `+0xc mov eax, dword ptr [ebp + 0x18] [8b 45 18]` | alternate |
| `0x51c4f` | `astromap_box_from_corner` | [astro/astromap_near.cpp](astro/astromap_near.cpp) | 91/88 | 0.8767 | +0x3e `+0x3e xor eax, eax [31 c0]` → `+0x3e push 0 [6a 00]` | alternate |
| `0x51caa` | `astromap_copy_point_pair_again` | [astro/astromap_near.cpp](astro/astromap_near.cpp) | 52/78 | 0.5357 | +0xd `+0xc mov edi, dword ptr [ebp + 0x14] [8b 7d 14]` → `+0xc mov eax, dword ptr [ebp + 0x18] [8b 45 18]` | alternate |
| `0x51cde` | `astromap_box_set_first` | [astro/astromap_near.cpp](astro/astromap_near.cpp) | 61/73 | 0.6557 | +0xd `+0xc mov edi, dword ptr [ebp + 0x14] [8b 7d 14]` → `+0xc mov eax, dword ptr [ebp + 0x18] [8b 45 18]` | alternate |
| `0x51d1b` | `astromap_box_set_second` | [astro/astromap_near.cpp](astro/astromap_near.cpp) | 61/71 | 0.6333 | +0xd `+0xc mov edi, dword ptr [ebp + 0x14] [8b 7d 14]` → `+0xc mov eax, dword ptr [ebp + 0x18] [8b 45 18]` | alternate |
| `0x51d58` | `astromap_boxes_equal` | [astro/astromap_near.cpp](astro/astromap_near.cpp) | 92/84 | 0.9014 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x51dc5` | `astromap_read_box` | [astro/astromap_near.cpp](astro/astromap_near.cpp) | 135/113 | 0.5977 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x521aa` | `astromap_ship_record_init` | [astro/astromap_near.cpp](astro/astromap_near.cpp) | 147/144 | 0.4946 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x52454` | `astgrid_drawgrids_screen_points` | [astro/astgrid_near.cpp](astro/astgrid_near.cpp) | 2473/2488 | 0.5562 | +0x8 `+0x6 sub esp, 0x54 [81 ec 54 00 00 00]` → `+0x6 sub esp, 0x60 [81 ec 60 00 00 00]` | alternate |
| `0x52dfd` | `astgrid_52dfd` | [astro/astgrid_near.cpp](astro/astgrid_near.cpp) | 463/527 | 0.7584 | +0x3e `+0x3b cmp dword ptr [ebp - 4], 7 [83 7d fc 07]` → `+0x3b cmp dword ptr [ebp - 4], 8 [83 7d fc 08]` | alternate |
| `0x52fcc` | `astgrid_drawselgrids_screen_points` | [astro/astgrid_near.cpp](astro/astgrid_near.cpp) | 3621/3522 | 0.4985 | +0x8 `+0x6 sub esp, 0x58 [81 ec 58 00 00 00]` → `+0x6 sub esp, 0x64 [81 ec 64 00 00 00]` | alternate |
| `0x53df1` | `astgrid_53df1` | [astro/astgrid_near.cpp](astro/astgrid_near.cpp) | 127/148 | 0.7451 | +0xf `+0xc movsx edx, word ptr [ebp + 0x14] [0f bf 55 14]` → `+0xc movsx edx, word ptr [ebp + 0x18] [0f bf 55 18]` | alternate |
| `0x53e70` | `astgrid_renderpoints_transformed_buffer` | [astro/astgrid_near.cpp](astro/astgrid_near.cpp) | 300/310 | 0.9072 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x53f9c` | `astgrid_53f9c` | [astro/astgrid_near.cpp](astro/astgrid_near.cpp) | 145/150 | 0.7327 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x5402d` | `astgrid_5402d` | [astro/astgrid_near.cpp](astro/astgrid_near.cpp) | 145/150 | 0.7184 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x540be` | `astgrid_540be` | [astro/astgrid_near.cpp](astro/astgrid_near.cpp) | 266/235 | 0.5096 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x541c8` | `astgrid_point_along_line` | [astro/astgrid_near.cpp](astro/astgrid_near.cpp) | 358/471 | 0.6992 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x54 [81 ec 54 00 00 00]` | alternate |
| `0x5432e` | `astgrid_5432e` | [astro/astgrid_near.cpp](astro/astgrid_near.cpp) | 2015/1805 | 0.5402 | +0x8 `+0x6 sub esp, 0x120 [81 ec 20 01 00 00]` → `+0x6 sub esp, 0x13c [81 ec 3c 01 00 00]` | alternate |
| `0x54ba8` | `computer_54ba8` | [astro/computer_near.cpp](astro/computer_near.cpp) | 109/99 | 0.6111 | +0x13 `+0x13 jmp 0x1b [eb 06]` → `+0x13 cmp dword ptr [ebp - 4], 0x22 [83 7d fc 22]` | alternate |
| `0x54c15` | `computer_54c15` | [astro/computer_near.cpp](astro/computer_near.cpp) | 109/99 | 0.6111 | +0x13 `+0x13 jmp 0x1b [eb 06]` → `+0x13 cmp dword ptr [ebp - 4], 0x22 [83 7d fc 22]` | alternate |
| `0x54c82` | `computer_54c82` | [astro/computer_near.cpp](astro/computer_near.cpp) | 109/99 | 0.6111 | +0x13 `+0x13 jmp 0x1b [eb 06]` → `+0x13 cmp dword ptr [ebp - 4], 0x22 [83 7d fc 22]` | alternate |
| `0x54cef` | `computer_has_reading` | [astro/computer_near.cpp](astro/computer_near.cpp) | 70/65 | 0.7308 | +0x13 `+0x13 jmp 0x1b [eb 06]` → `+0x13 cmp dword ptr [ebp - 8], 0x22 [83 7d f8 22]` | alternate |
| `0x54dbf` | `computer_54dbf` | [astro/computer_near.cpp](astro/computer_near.cpp) | 299/273 | 0.7826 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x54fe3` | `computer_54fe3` | [astro/computer_near.cpp](astro/computer_near.cpp) | 171/213 | 0.7928 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x5508e` | `computer_5508e` | [astro/computer_near.cpp](astro/computer_near.cpp) | 209/250 | 0.7634 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x5515f` | `computer_5515f` | [astro/computer_near.cpp](astro/computer_near.cpp) | 238/238 | 0.9770 | +0x55 `+0x54 add edx, eax [01 c2]` → `+0x54 add eax, edx [01 d0]` | alternate |
| `0x5524d` | `computer_5524d` | [astro/computer_near.cpp](astro/computer_near.cpp) | 1033/1031 | 0.8599 | +0x8 `+0x6 sub esp, 0x7c [81 ec 7c 00 00 00]` → `+0x6 sub esp, 0x78 [81 ec 78 00 00 00]` | alternate |
| `0x55656` | `computer_55656` | [astro/computer_near.cpp](astro/computer_near.cpp) | 100/161 | 0.6897 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x55723` | `computer_55723` | [astro/computer_near.cpp](astro/computer_near.cpp) | 677/698 | 0.8779 | +0x8 `+0x6 sub esp, 0x44 [81 ec 44 00 00 00]` → `+0x6 sub esp, 0x54 [81 ec 54 00 00 00]` | alternate |
| `0x559c8` | `computer_loadcomputerbitmaps_bmtable` | [astro/computer_near.cpp](astro/computer_near.cpp) | 262/272 | 0.9379 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x55ace` | `computer_55ace` | [astro/computer_near.cpp](astro/computer_near.cpp) | 129/123 | 0.8250 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x55b4f` | `computer_55b4f` | [astro/computer_near.cpp](astro/computer_near.cpp) | 166/167 | 0.8264 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x55c3e` | `computer_55c3e` | [astro/computer_near.cpp](astro/computer_near.cpp) | 979/685 | 0.4513 | +0x16 `+0x15 lea eax, [ebp - 0x80] [8d 45 80]` → `+0x15 lea eax, [ebp - 0x98] [8d 85 68 ff ff ff]` | alternate |
| `0x56011` | `computer_56011` | [astro/computer_near.cpp](astro/computer_near.cpp) | 353/370 | 0.8600 | +0x69 `+0x69 cmp word ptr [ebp - 8], 0xf [66 83 7d f8 0f]` → `+0x69 movsx eax, word ptr [ebp - 8] [0f bf 45 f8]` | alternate |
| `0x56172` | `computer_56172` | [astro/computer_near.cpp](astro/computer_near.cpp) | 583/575 | 0.9595 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x563b9` | `computer_563b9` | [astro/computer_near.cpp](astro/computer_near.cpp) | 1024/1113 | 0.7192 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x567b9` | `computer_567b9` | [astro/computer_near.cpp](astro/computer_near.cpp) | 749/832 | 0.6595 | +0x8 `+0x6 sub esp, 0x124 [81 ec 24 01 00 00]` → `+0x6 sub esp, 0x12c [81 ec 2c 01 00 00]` | alternate |
| `0x56aa6` | `computer_56aa6` | [astro/computer_near.cpp](astro/computer_near.cpp) | 680/615 | 0.3088 | +0x2f `+0x2d mov dword ptr [ebp - 0xc], eax [89 45 f4]` → `+0x2d mov dword ptr [ebp - 0x10], eax [89 45 f0]` | alternate |
| `0x56d4e` | `computer_56d4e` | [astro/computer_near.cpp](astro/computer_near.cpp) | 815/958 | 0.3441 | +0x8 `+0x6 sub esp, 0x628 [81 ec 28 06 00 00]` → `+0x6 sub esp, 0x654 [81 ec 54 06 00 00]` | alternate |
| `0x5707d` | `computer_5707d` | [astro/computer_near.cpp](astro/computer_near.cpp) | 98/86 | 0.8649 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x570df` | `computer_570df` | [astro/computer_near.cpp](astro/computer_near.cpp) | 410/432 | 0.8295 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x57279` | `computer_57279` | [astro/computer_near.cpp](astro/computer_near.cpp) | 80/81 | 0.8235 | +0x13 `+0x13 mov edx, eax [89 c2]` → `+0x13 mov edx, dword ptr [ebp + 0x14] [8b 55 14]` | alternate |
| `0x57381` | `computer_57381` | [astro/computer_near.cpp](astro/computer_near.cpp) | 365/354 | 0.6303 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x574ee` | `saveio_compstat` | [astro/computer_near.cpp](astro/computer_near.cpp) | 134/137 | 0.9362 | +0x44 `+0x43 jmp 0x76 [eb 31]` → `+0x43 jmp 0x79 [eb 34]` | alternate |
| `0x575d8` | `computer_575d8` | [astro/computer_near.cpp](astro/computer_near.cpp) | 55/47 | 0.5532 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x5760f` | `computer_5760f` | [astro/computer_near.cpp](astro/computer_near.cpp) | 587/633 | 0.8421 | +0x8 `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` → `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` | alternate |
| `0x57b80` | `encountr_57b80` | [astro/encountr_near.cpp](astro/encountr_near.cpp) | 1295/1265 | 0.5408 | +0x8 `+0x6 sub esp, 0x124 [81 ec 24 01 00 00]` → `+0x6 sub esp, 0x118 [81 ec 18 01 00 00]` | alternate |
| `0x5808f` | `encountr_5808f` | [astro/encountr_near.cpp](astro/encountr_near.cpp) | 76/76 | 0.8438 | +0x1f `+0x1f jle 0x35 [7e 14]` → `+0x1f jg 0x35 [7f 14]` | alternate |
| `0x580db` | `encountr_580db` | [astro/encountr_near.cpp](astro/encountr_near.cpp) | 167/169 | 0.8320 | +0xc `+0xc imul eax, dword ptr [ebp + 0x20], -1 [6b 45 20 ff]` → `+0xc mov eax, dword ptr [ebp + 0x20] [8b 45 20]` | alternate |
| `0x58182` | `encountr_58182` | [astro/encountr_near.cpp](astro/encountr_near.cpp) | 78/66 | 0.7419 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x581d0` | `encountr_581d0` | [astro/encountr_near.cpp](astro/encountr_near.cpp) | 251/292 | 0.6176 | +0x8 `+0x6 sub esp, 0x58 [81 ec 58 00 00 00]` → `+0x6 sub esp, 0x60 [81 ec 60 00 00 00]` | alternate |
| `0x582cb` | `encountr_bad_dot` | [astro/encountr_near.cpp](astro/encountr_near.cpp) | 206/218 | 0.6753 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` | alternate |
| `0x583dd` | `encountr_583dd` | [astro/encountr_near.cpp](astro/encountr_near.cpp) | 81/81 | 0.6333 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x5846c` | `encountr_5846c` | [astro/encountr_near.cpp](astro/encountr_near.cpp) | 41/73 | 0.5833 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x58498` | `encountr_58498` | [astro/encountr_near.cpp](astro/encountr_near.cpp) | 44/75 | 0.4074 | +0x1 `+0x1 push edi [57]` → `+0x1 push esi [56]` | alternate |
| `0x584c4` | `encountr_584c4` | [astro/encountr_near.cpp](astro/encountr_near.cpp) | 336/346 | 0.5847 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x58614` | `encountr_58614` | [astro/encountr_near.cpp](astro/encountr_near.cpp) | 668/643 | 0.7780 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x588fb` | `fractal_588fb` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 314/354 | 0.6184 | +0x8 `+0x6 sub esp, 0 [81 ec 00 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x58a35` | `fractal_58a35` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 873/944 | 0.5289 | +0x53 `+0x52 mov eax, dword ptr [eax + 6] [8b 40 06]` → `+0x52 mov ebx, dword ptr [eax + 6] [8b 58 06]` | alternate |
| `0x58de8` | `fractal_58de8` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 1084/1173 | 0.7053 | +0x8 `+0x6 sub esp, 0x40 [81 ec 40 00 00 00]` → `+0x6 sub esp, 0x48 [81 ec 48 00 00 00]` | alternate |
| `0x59224` | `fractal_59224` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 1054/1835 | 0.3376 | +0x8 `+0x6 sub esp, 0x1c4 [81 ec c4 01 00 00]` → `+0x6 sub esp, 0x240 [81 ec 40 02 00 00]` | alternate |
| `0x59642` | `fractal_59642` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 104/121 | 0.8140 | +0x1c `+0x1b jmp 0x23 [eb 06]` → `+0x1b jmp 0x20 [eb 03]` | alternate |
| `0x596aa` | `fractal_596aa` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 189/195 | 0.5507 | +0xe `+0xc movsx edx, word ptr [ebp + 0x20] [0f bf 55 20]` → `+0xc movsx eax, word ptr [ebp + 0x20] [0f bf 45 20]` | alternate |
| `0x59767` | `fractal_59767` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 281/318 | 0.6377 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x59880` | `fractal_59880` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 231/260 | 0.5065 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x59967` | `fractal_memset_wrapper` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 51/49 | 0.9302 | +0x1d `+0x1d mov edx, dword ptr [0] [8b 15 00 00 00 00]` → `+0x1d add eax, dword ptr [0] [03 05 00 00 00 00]` | alternate |
| `0x5999a` | `fractal_5999a` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 973/920 | 0.5784 | +0x8 `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` → `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` | alternate |
| `0x59d67` | `fractal_59d67` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 334/342 | 0.7111 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x59eb5` | `fractal_59eb5` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 278/261 | 0.6977 | +0x30 `+0x2e jle 0x107 [0f 8e d3 00 00 00]` → `+0x2e jle 0xf6 [0f 8e c2 00 00 00]` | alternate |
| `0x59fcb` | `fractal_59fcb` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 439/390 | 0.4397 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0x5a182` | `fractal_5a182` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 381/398 | 0.7216 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0x5a2ff` | `fractal_5a2ff` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 618/657 | 0.6384 | +0x8 `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` → `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` | alternate |
| `0x5a569` | `fractal_5a569` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 384/401 | 0.7216 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0x5a6e9` | `fractal_5a6e9` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 769/814 | 0.6174 | +0x8 `+0x6 sub esp, 0x1c0 [81 ec c0 01 00 00]` → `+0x6 sub esp, 0x1c4 [81 ec c4 01 00 00]` | alternate |
| `0x5a9ea` | `fractal_5a9ea` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 522/456 | 0.5193 | +0x8 `+0x6 sub esp, 0x48 [81 ec 48 00 00 00]` → `+0x6 sub esp, 0x4c [81 ec 4c 00 00 00]` | alternate |
| `0x5abf4` | `fractal_5abf4` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 844/819 | 0.5178 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x5af40` | `fractal_5af40` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 33/33 | 0.9333 | +0x13 `+0x12 sar edx, 4 [c1 fa 04]` → `+0x12 shr edx, 4 [c1 ea 04]` | alternate |
| `0x5af61` | `fractal_5af61` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 96/75 | 0.6230 | +0xc `+0xc mov dword ptr [ebp - 8], 0x10004 [c7 45 f8 04 00 01 00]` → `+0xc push 0xf6584 [68 84 65 0f 00]` | alternate |
| `0x5b03d` | `fractal_5b03d` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 399/357 | 0.3660 | +0x8 `+0x6 sub esp, 0xac [81 ec ac 00 00 00]` → `+0x6 sub esp, 0xa8 [81 ec a8 00 00 00]` | alternate |
| `0x5b20c` | `fractal_5b20c` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 238/232 | 0.8989 | +0x51 `+0x51 fstp dword ptr [ebp - 0x1c] [d9 5d e4]` → `+0x51 fmul dword ptr [ebp - 0x18] [d8 4d e8]` | alternate |
| `0x5b2fa` | `fractal_5b2fa` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 242/268 | 0.5890 | +0xc `+0xc and dword ptr [ebp + 0x1c], 0x3fff [81 65 1c ff 3f 00 00]` → `+0xc and word ptr [ebp + 0x1c], 0x3fff [66 81 65 1c ff 3f]` | alternate |
| `0x5b3ec` | `fractal_5b3ec` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 150/150 | 0.7966 | +0x11 `+0xf fld dword ptr [eax + 4] [d9 40 04]` → `+0xf fld dword ptr [eax + 8] [d9 40 08]` | alternate |
| `0x5b482` | `fractal_5b482` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 146/145 | 0.7547 | +0x13 `+0x12 jge 0x46 [7d 32]` → `+0x12 jge 0x48 [7d 34]` | alternate |
| `0x5b514` | `fractal_5b514` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 251/272 | 0.7059 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x5b60f` | `fractal_5b60f` | [astro/fractal_near.cpp](astro/fractal_near.cpp) | 105/102 | 0.8235 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x5b678` | `universe_5b678` | [astro/universe_near.cpp](astro/universe_near.cpp) | 847/792 | 0.7176 | +0x8 `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` → `+0x6 sub esp, 0x48 [81 ec 48 00 00 00]` | alternate |
| `0x5b9c7` | `universe_unpack_sector` | [astro/universe_near.cpp](astro/universe_near.cpp) | 58/56 | 0.6000 | +0x17 `+0x17 sar dword ptr [ebp + 0x14], 3 [c1 7d 14 03]` → `+0x17 mov edx, dword ptr [ebp + 0x14] [8b 55 14]` | alternate |
| `0x5ba01` | `universe_nplanets` | [astro/universe_near.cpp](astro/universe_near.cpp) | 217/227 | 0.6761 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x5bada` | `universe_gen_planets` | [astro/universe_near.cpp](astro/universe_near.cpp) | 889/899 | 0.7036 | +0x8 `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` → `+0x6 sub esp, 0x44 [81 ec 44 00 00 00]` | alternate |
| `0x5be53` | `universe_5be53` | [astro/universe_near.cpp](astro/universe_near.cpp) | 224/218 | 0.9855 | +0x15 `+0x13 je 0xd9 [0f 84 c0 00 00 00]` → `+0x13 je 0xd3 [0f 84 ba 00 00 00]` | alternate |
| `0x5bf33` | `universe_5bf33` | [astro/universe_near.cpp](astro/universe_near.cpp) | 58/50 | 0.7907 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x5bf6d` | `universe_system_uninhabited` | [astro/universe_near.cpp](astro/universe_near.cpp) | 61/67 | 0.9259 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x5bfaa` | `universe_describe_phenomenon` | [astro/universe_near.cpp](astro/universe_near.cpp) | 613/610 | 0.9642 | +0x15 `+0x13 jne 0x25e [0f 85 45 02 00 00]` → `+0x13 jne 0x25b [0f 85 42 02 00 00]` | alternate |
| `0x5c20f` | `universe_system_text` | [astro/universe_near.cpp](astro/universe_near.cpp) | 1191/1119 | 0.9194 | +0x15 `+0x13 jne 0x4a0 [0f 85 87 04 00 00]` → `+0x13 jne 0x458 [0f 85 3f 04 00 00]` | alternate |
| `0x5c6b6` | `universe_describe_planet` | [astro/universe_near.cpp](astro/universe_near.cpp) | 408/357 | 0.8368 | +0x13 `+0x13 jne 0x191 [0f 85 78 01 00 00]` → `+0x13 jne 0x2b [75 16]` | alternate |
| `0x5c84e` | `universe_describe_moon` | [astro/universe_near.cpp](astro/universe_near.cpp) | 179/187 | 0.9541 | +0x8 `+0x6 sub esp, 0 [81 ec 00 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x5c901` | `universe_describe_station` | [astro/universe_near.cpp](astro/universe_near.cpp) | 816/733 | 0.8445 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x5cc31` | `universe_binary_star` | [astro/universe_near.cpp](astro/universe_near.cpp) | 297/258 | 0.7514 | +0x15 `+0x13 je 0x124 [0f 84 0b 01 00 00]` → `+0x13 je 0xfd [0f 84 e4 00 00 00]` | alternate |
| `0x5ce05` | `universe_5ce05` | [astro/universe_near.cpp](astro/universe_near.cpp) | 117/157 | 0.6739 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x5ce7a` | `universe_count_inhabited` | [astro/universe_near.cpp](astro/universe_near.cpp) | 219/192 | 0.8092 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x5cf55` | `universe_planet_init` | [astro/universe_near.cpp](astro/universe_near.cpp) | 1024/1006 | 0.6931 | +0x8 `+0x6 sub esp, 0xac [81 ec ac 00 00 00]` → `+0x6 sub esp, 0xa0 [81 ec a0 00 00 00]` | alternate |
| `0x5d355` | `universe_planet_class` | [astro/universe_near.cpp](astro/universe_near.cpp) | 1082/1074 | 0.6158 | +0x8 `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x5d78f` | `universe_class_budget` | [astro/universe_near.cpp](astro/universe_near.cpp) | 341/359 | 0.6266 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x5d980` | `universe_combine_coords` | [astro/universe_near.cpp](astro/universe_near.cpp) | 74/56 | 0.6275 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x5d9ca` | `universe_5d9ca` | [astro/universe_near.cpp](astro/universe_near.cpp) | 128/140 | 0.7126 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x5da4a` | `universe_random_chance` | [astro/universe_near.cpp](astro/universe_near.cpp) | 210/294 | 0.3713 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x5db1c` | `universe_5db1c` | [astro/universe_near.cpp](astro/universe_near.cpp) | 141/138 | 0.8000 | +0x22 `+0x22 mov dword ptr [ebp - 4], edx [89 55 fc]` → `+0x22 mov ebx, 0xa [bb 0a 00 00 00]` | alternate |
| `0x5dbac` | `universe_moon_orbit` | [astro/universe_near.cpp](astro/universe_near.cpp) | 290/292 | 0.6633 | +0x1d `+0x1c jmp 0x7b [eb 5d]` → `+0x1c jmp 0x75 [eb 57]` | alternate |
| `0x5dcce` | `universe_set_inhabited` | [astro/universe_near.cpp](astro/universe_near.cpp) | 531/473 | 0.6144 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x5dee1` | `universe_moon_class` | [astro/universe_near.cpp](astro/universe_near.cpp) | 407/443 | 0.4961 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x5e078` | `universe_5e078` | [astro/universe_near.cpp](astro/universe_near.cpp) | 147/135 | 0.6337 | +0x1c `+0x19 cmp dword ptr [ebp - 0x14], 0x23 [83 7d ec 23]` → `+0x19 cmp dword ptr [ebp - 0x14], 0x22 [83 7d ec 22]` | alternate |
| `0x5e10b` | `universe_5e10b` | [astro/universe_near.cpp](astro/universe_near.cpp) | 62/68 | 0.8148 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x5e254` | `universe_hazard_damage` | [astro/universe_near.cpp](astro/universe_near.cpp) | 295/228 | 0.5526 | +0x8 `+0x6 sub esp, 0x21c [81 ec 1c 02 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x5e59c` | `universe_5e59c` | [astro/universe_near.cpp](astro/universe_near.cpp) | 109/143 | 0.7470 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x5e609` | `universe_5e609` | [astro/universe_near.cpp](astro/universe_near.cpp) | 108/84 | 0.5000 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x5e675` | `universe_5e675` | [astro/universe_near.cpp](astro/universe_near.cpp) | 89/87 | 0.8235 | +0xe `+0xc mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0xc mov eax, dword ptr [ebp + 0x18] [8b 45 18]` | alternate |
| `0x5e6ce` | `universe_5e6ce` | [astro/universe_near.cpp](astro/universe_near.cpp) | 32/59 | 0.7442 | +0xc `+0xc mov al, byte ptr [ebp + 0x14] [8a 45 14]` → `+0xc xor eax, eax [31 c0]` | alternate |
| `0x5e6ee` | `universe_5e6ee` | [astro/universe_near.cpp](astro/universe_near.cpp) | 79/72 | 0.9062 | +0x2c `+0x2c shl dword ptr [ebp - 4], 0xa [c1 65 fc 0a]` → `+0x2c mov eax, dword ptr [ebp - 4] [8b 45 fc]` | alternate |
| `0x5e73d` | `universe_star_value` | [astro/universe_near.cpp](astro/universe_near.cpp) | 187/187 | 0.9559 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x5e7f8` | `universe_5e7f8` | [astro/universe_near.cpp](astro/universe_near.cpp) | 64/56 | 0.7600 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x5e838` | `universe_5e838` | [astro/universe_near.cpp](astro/universe_near.cpp) | 103/93 | 0.5946 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x5e89f` | `univrtns_station_type_text` | [astro/universe_near.cpp](astro/universe_near.cpp) | 550/525 | 0.8387 | +0xc `+0xc xor eax, eax [31 c0]` → `+0xc movsx eax, byte ptr [ebp + 0x14] [0f be 45 14]` | alternate |
| `0x5eac5` | `universe_star_class_str` | [astro/universe_near.cpp](astro/universe_near.cpp) | 313/320 | 0.8835 | +0xf5 `+0xf5 imul eax, dword ptr [ebp - 8], 0xa [6b 45 f8 0a]` → `+0xf5 movsx edx, word ptr [ebp + 0x14] [0f bf 55 14]` | alternate |
| `0x5efac` | `univrtns_wrap_text` | [astro/univrtns.cpp](astro/univrtns.cpp) | 694/716 | 0.8961 | +0x64 `+0x64 test byte ptr [eax], 2 [f6 80 00 00 00 00 02]` → `+0x64 mov al, byte ptr [eax] [8a 80 00 00 00 00]` | alternate |
| `0x5fe31` | `bridge_choose_occupant` | [bridge/bridge_near.cpp](bridge/bridge.cpp) | 888/888 | 0.7548 | +0xe `+0xc mov dword ptr [ebp - 0x1c], 0 [c7 45 e4 00 00 00 00]` → `+0xc mov dword ptr [ebp - 0x14], 0 [c7 45 ec 00 00 00 00]` | alternate |
| `0x61d75` | `bridge_loop` | [bridge/bridge_near.cpp](bridge/bridge.cpp) | 1448/1448 | 0.8589 | +0x39 `+0x37 mov dword ptr [ebp - 0x54], eax [89 45 ac]` → `+0x37 mov dword ptr [ebp - 0x4c], eax [89 45 b4]` | alternate |
| `0x62be4` | `energize_teffect_spr` | [bridge/energize.cpp](bridge/energize.cpp) | 1681/1864 | 0.3507 | +0x8 `+0x6 sub esp, 0x54 [83 ec 54]` → `+0x6 sub esp, 0x74 [83 ec 74]` | alternate |
| `0x63278` | `bridge_viewscreen_session` | [bridge/viewscr_near.cpp](bridge/viewscr_near.cpp) | 630/615 | 0.8136 | +0x8 `+0x6 sub esp, 0x32c [81 ec 2c 03 00 00]` → `+0x6 sub esp, 0x328 [81 ec 28 03 00 00]` | alternate |
| `0x634ee` | `viewscr_pick_sprite` | [bridge/viewscr_near.cpp](bridge/viewscr_near.cpp) | 269/277 | 0.9617 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x635fb` | `viewscr_run_transmission` | [bridge/viewscr_near.cpp](bridge/viewscr_near.cpp) | 305/303 | 0.8744 | +0x26 `+0x24 mov dword ptr [ebp - 0x10], eax [89 45 f0]` → `+0x24 mov dword ptr [ebp - 0x14], eax [89 45 ec]` | alternate |
| `0x6372c` | `viewscr_hail` | [bridge/viewscr_near.cpp](bridge/viewscr_near.cpp) | 323/312 | 0.8796 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x63929` | `viewscr_63929` | [bridge/viewscr_near.cpp](bridge/viewscr_near.cpp) | 311/374 | 0.4078 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x63a60` | `viewscr_63a60` | [bridge/viewscr_near.cpp](bridge/viewscr_near.cpp) | 663/607 | 0.7548 | +0x8 `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x63d7d` | `viewscr_63d7d` | [bridge/viewscr_near.cpp](bridge/viewscr_near.cpp) | 653/828 | 0.3559 | +0x8 `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` → `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` | alternate |
| `0x6400a` | `viewscr_6400a` | [bridge/viewscr_near.cpp](bridge/viewscr_near.cpp) | 387/348 | 0.6862 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x6418d` | `viewscr_6418d` | [bridge/viewscr_near.cpp](bridge/viewscr_near.cpp) | 383/309 | 0.8304 | +0x8 `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x6430c` | `viewscr_6430c` | [bridge/viewscr_near.cpp](bridge/viewscr_near.cpp) | 287/284 | 0.8649 | +0x1f `+0x1e jle 0x39 [7e 19]` → `+0x1e jle 0x36 [7e 16]` | alternate |
| `0x6442b` | `viewscr_6442b` | [bridge/viewscr_near.cpp](bridge/viewscr_near.cpp) | 164/156 | 0.9333 | +0x5a `+0x59 jmp 0x8b [eb 30]` → `+0x59 jmp 0x83 [eb 28]` | alternate |
| `0x6451f` | `holodeck_6451f` | [bridge/holodeck_near.cpp](bridge/holodeck_near.cpp) | 381/352 | 0.6063 | +0x8 `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0x6469c` | `holodeck_6469c` | [bridge/holodeck_near.cpp](bridge/holodeck_near.cpp) | 145/150 | 0.7460 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x6472d` | `holodeck_6472d` | [bridge/holodeck_near.cpp](bridge/holodeck_near.cpp) | 186/194 | 0.9816 | +0x3e `+0x3d jg 0x43 [7f 04]` → `+0x3d jg 0x46 [7f 07]` | alternate |
| `0x647e7` | `holodeck_647e7` | [bridge/holodeck_near.cpp](bridge/holodeck_near.cpp) | 100/106 | 0.9429 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x6484b` | `holodeck_6484b` | [bridge/holodeck_near.cpp](bridge/holodeck_near.cpp) | 587/602 | 0.6055 | +0xc `+0xc mov dword ptr [ebp - 0x1c], 0 [c7 45 e4 00 00 00 00]` → `+0xc mov eax, dword ptr [ebp + 0x18] [8b 45 18]` | alternate |
| `0x64a96` | `holodeck_64a96` | [bridge/holodeck_near.cpp](bridge/holodeck_near.cpp) | 421/475 | 0.7301 | +0x8 `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` → `+0x6 sub esp, 0x48 [81 ec 48 00 00 00]` | alternate |
| `0x64c7d` | `holodeck_create_exit_button` | [bridge/holodeck.cpp](bridge/holodeck.cpp) | 151/152 | 0.9720 | +0x2c `+0x2b je 0x84 [74 57]` → `+0x2b je 0x85 [74 58]` | alternate |
| `0x64d14` | `holodeck_run` | [bridge/holodeck.cpp](bridge/holodeck.cpp) | 1460/1280 | 0.6107 | +0x8 `+0x6 sub esp, 0x2e4 [81 ec e4 02 00 00]` → `+0x6 sub esp, 0x2b0 [81 ec b0 02 00 00]` | alternate |
| `0x65544` | `saveio_travel_history` | [bridge/sensor.cpp](bridge/sensor.cpp) | 649/656 | 0.9409 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x659b0` | `speeches_announce_hail` | [bridge/speeches_near.cpp](bridge/speeches_near.cpp) | 957/849 | 0.3992 | +0x13 `+0x11 mov byte ptr [ebp - 4], al [88 45 fc]` → `+0x11 mov byte ptr [ebp - 8], al [88 45 f8]` | alternate |
| `0x65d98` | `speeches_confirm_dialog` | [bridge/speeches_near.cpp](bridge/speeches_near.cpp) | 223/214 | 0.7662 | +0x8 `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` → `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` | alternate |
| `0x66098` | `speeches_transporter_mode` | [bridge/speeches_near.cpp](bridge/speeches_near.cpp) | 188/195 | 0.9107 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x66154` | `speeches_transporter_open` | [bridge/speeches_near.cpp](bridge/speeches_near.cpp) | 158/147 | 0.9451 | +0x15 `+0x13 je 0x99 [0f 84 80 00 00 00]` → `+0x13 je 0x8e [0f 84 75 00 00 00]` | alternate |
| `0x661f2` | `speeches_transporter_close` | [bridge/speeches_near.cpp](bridge/speeches_near.cpp) | 176/165 | 0.9505 | +0x15 `+0x13 je 0xab [0f 84 92 00 00 00]` → `+0x13 je 0xa0 [0f 84 87 00 00 00]` | alternate |
| `0x662a2` | `speeches_item_take` | [bridge/speeches_near.cpp](bridge/speeches_near.cpp) | 323/331 | 0.7614 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x663e5` | `speeches_item_take_by_id` | [bridge/speeches_near.cpp](bridge/speeches_near.cpp) | 93/80 | 0.7536 | +0x1b `+0x1b jmp 0x26 [eb 09]` → `+0x1b cmp dword ptr [ebp - 0xc], 0 [83 7d f4 00]` | alternate |
| `0x66442` | `speeches_item_return` | [bridge/speeches_near.cpp](bridge/speeches_near.cpp) | 255/306 | 0.6914 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x66541` | `speeches_item_return_by_id` | [bridge/speeches_near.cpp](bridge/speeches_near.cpp) | 93/80 | 0.7536 | +0x1b `+0x1b jmp 0x26 [eb 09]` → `+0x1b cmp dword ptr [ebp - 8], 0 [83 7d f8 00]` | alternate |
| `0x6659e` | `transprm_pad_assign_crew` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 492/512 | 0.8803 | +0x24 `+0x24 mov dword ptr [ebp - 0xc], eax [89 45 f4]` → `+0x24 mov eax, dword ptr [eax] [8b 00]` | alternate |
| `0x6678a` | `transprm_pad_clear` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 363/408 | 0.7602 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x668f5` | `transprm_pads_update` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 160/172 | 0.9333 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x66995` | `transprm_walk_crew` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 584/540 | 0.7712 | +0x1b `+0x1b cmp byte ptr [ebp + 0x18], 0 [80 7d 18 00]` → `+0x1b movsx eax, byte ptr [ebp + 0x18] [0f be 45 18]` | alternate |
| `0x66bdd` | `transprm_draw_panels` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 1080/1072 | 0.9239 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x67015` | `transprm_selection_up` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 227/227 | 0.9661 | +0x33 `+0x33 jle 0x49 [7e 14]` → `+0x33 jbe 0x49 [76 14]` | alternate |
| `0x670f8` | `transprm_selection_down` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 277/277 | 0.9452 | +0x3b `+0x3b jle 0x51 [7e 14]` → `+0x3b jbe 0x51 [76 14]` | alternate |
| `0x6720d` | `transprm_6720d` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 427/420 | 0.8852 | +0x23 `+0x22 je 0x4e [74 2a]` → `+0x22 je 0x4d [74 29]` | alternate |
| `0x673b8` | `transprm_673b8` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 69/69 | 0.9565 | +0x13 `+0x13 jle 0x34 [7e 1f]` → `+0x13 jbe 0x34 [76 1f]` | alternate |
| `0x673fd` | `transprm_673fd` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 76/76 | 0.9600 | +0x1a `+0x1a jle 0x3b [7e 1f]` → `+0x1a jbe 0x3b [76 1f]` | alternate |
| `0x67449` | `transprm_equipment_clicked` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 288/286 | 0.7517 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x67569` | `transprm_crew_clicked` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 470/443 | 0.7837 | +0x8 `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` → `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` | alternate |
| `0x677bf` | `transprm_pad_clicked` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 257/245 | 0.7246 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x678c0` | `transprm_destination_clicked` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 345/330 | 0.7282 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x67a19` | `transprm_window_mouse` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 1109/1040 | 0.7184 | +0x8 `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` → `+0x6 sub esp, 0x50 [81 ec 50 00 00 00]` | alternate |
| `0x67e6e` | `transprm_energize_bar_mouse` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 456/464 | 0.6844 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x68036` | `transprm_exit_menu` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 212/191 | 0.7536 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0x6810a` | `transprm_map_tick` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 514/495 | 0.8490 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x6830c` | `transprm_map_swallow_click` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 73/65 | 0.8571 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x68355` | `transprm_toggle_map` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 1371/1354 | 0.8655 | +0x8 `+0x6 sub esp, 0x54 [81 ec 54 00 00 00]` → `+0x6 sub esp, 0x58 [81 ec 58 00 00 00]` | alternate |
| `0x688b0` | `transprm_688b0` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 3115/3094 | 0.7461 | +0x8 `+0x6 sub esp, 0x100 [81 ec 00 01 00 00]` → `+0x6 sub esp, 0xe8 [81 ec e8 00 00 00]` | alternate |
| `0x694db` | `transprm_beam_out` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 129/128 | 0.9451 | +0x4d `+0x4d inc dword ptr [ebp - 8] [ff 45 f8]` → `+0x4d shl edx, 2 [c1 e2 02]` | alternate |
| `0x6955c` | `transprm_animate_sliders` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 279/275 | 0.9682 | +0x44 `+0x42 jle 0xf7 [0f 8e af 00 00 00]` → `+0x42 jle 0xf3 [0f 8e ab 00 00 00]` | alternate |
| `0x69673` | `transprm_free_previews` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 104/99 | 0.6842 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x6a163` | `transprm_sprite_obj` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 876/879 | 0.7748 | +0x8 `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` → `+0x6 sub esp, 0x40 [81 ec 40 00 00 00]` | alternate |
| `0x6a4cf` | `transprm_equipment_name` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 69/69 | 0.9286 | +0x26 `+0x26 mov dword ptr [ebp - 8], eax [89 45 f8]` → `+0x26 add eax, 0x48 [83 c0 48]` | alternate |
| `0x6a514` | `transprm_crew_name` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 69/69 | 0.9286 | +0x26 `+0x26 mov dword ptr [ebp - 8], eax [89 45 f8]` → `+0x26 add eax, 0x48 [83 c0 48]` | alternate |
| `0x6a559` | `transprm_apply_mission_team` | [bridge/transprm_near.cpp](bridge/transprm_near.cpp) | 677/666 | 0.7003 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0x6a934` | `mech_engineering_create` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 205/193 | 0.9355 | +0xd `+0xc push 0x143 [68 43 01 00 00]` → `+0xc push 0xf7755 [68 55 77 0f 00]` | alternate |
| `0x6aa01` | `mech_engineering_close` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 81/80 | 0.7843 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x6aa52` | `mech_engineering_open` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 319/352 | 0.8513 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x6ab91` | `mech_engineering_destroy` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 90/108 | 0.7500 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x6abeb` | `mech_6abeb` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 303/297 | 0.7013 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x6ad1a` | `mech_6ad1a` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 2988/3068 | 0.7087 | +0x8 `+0x6 sub esp, 0x8c [81 ec 8c 00 00 00]` → `+0x6 sub esp, 0xa4 [81 ec a4 00 00 00]` | alternate |
| `0x6b8c6` | `mech_6b8c6` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 119/105 | 0.7848 | +0x16 `+0x15 je 0x3b [74 24]` → `+0x15 je 0x2d [74 16]` | alternate |
| `0x6b93d` | `mech_6b93d` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 134/117 | 0.7848 | +0x19 `+0x18 je 0x44 [74 2a]` → `+0x18 je 0x33 [74 19]` | alternate |
| `0x6b9c3` | `mech_toggle_tactical_delegate` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 541/481 | 0.9084 | +0x19 `+0x17 je 0x216 [0f 84 f9 01 00 00]` → `+0x17 je 0x1da [0f 84 bd 01 00 00]` | alternate |
| `0x6bbe0` | `mech_toggle_engineering_delegate` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 166/143 | 0.8817 | +0x15 `+0x13 je 0x9f [0f 84 86 00 00 00]` → `+0x13 je 0x88 [0f 84 6f 00 00 00]` | alternate |
| `0x6bc86` | `mech_build_controls` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 2429/2421 | 0.9093 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x6c603` | `mech_6c603` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 2308/2195 | 0.4976 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x6cf07` | `mech_6cf07` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 238/225 | 0.8088 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x6cff5` | `mech_load_bitmaps` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 327/308 | 0.6911 | +0x8 `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` → `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` | alternate |
| `0x6d13c` | `mech_6d13c` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 120/114 | 0.8767 | +0x20 `+0x1f jge 0x6a [7d 49]` → `+0x1f jge 0x64 [7d 43]` | alternate |
| `0x6d1b4` | `mech_6d1b4` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 120/114 | 0.8767 | +0x20 `+0x1f jge 0x6a [7d 49]` → `+0x1f jge 0x64 [7d 43]` | alternate |
| `0x6d22c` | `mech_draw_unit_info` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 1396/1438 | 0.8519 | +0x8 `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` → `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` | alternate |
| `0x6d7a0` | `mech_check_game_over` | [engineer/mech_near.cpp](engineer/mech_near.cpp) | 97/99 | 0.9091 | +0x2e `+0x2d je 0x51 [74 22]` → `+0x2d je 0x40 [74 11]` | alternate |
| `0x6d830` | `damage_apply_beam_hit` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 1735/1598 | 0.3975 | +0x8 `+0x6 sub esp, 0x8c [81 ec 8c 00 00 00]` → `+0x6 sub esp, 0x88 [81 ec 88 00 00 00]` | alternate |
| `0x6def7` | `damage_apply_torpedo_hit` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 1659/1672 | 0.7493 | +0x8 `+0x6 sub esp, 0x84 [81 ec 84 00 00 00]` → `+0x6 sub esp, 0x8c [81 ec 8c 00 00 00]` | alternate |
| `0x6e572` | `damage_unit_concussion` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 222/228 | 0.9028 | +0x8 `+0x6 sub esp, 0x5c [81 ec 5c 00 00 00]` → `+0x6 sub esp, 0x60 [81 ec 60 00 00 00]` | alternate |
| `0x6e650` | `damage_roll_system_failures` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 1617/1579 | 0.8540 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x6eca1` | `damage_leak_chance` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 161/68 | 0.4156 | +0xc `+0xc fild dword ptr [ebp + 0x18] [db 45 18]` → `+0xc push dword ptr [0] [ff 35 00 00 00 00]` | alternate |
| `0x6ed42` | `damage_modify_system` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 481/513 | 0.7574 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0x6ef23` | `damage_get_system_average` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 201/201 | 0.9524 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x6efec` | `damage_apply_command` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 127/342 | 0.4429 | +0x1a `+0x1a mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x1a imul edx, dword ptr [ebp + 0x18], 0x9c [69 55 18 9c 00 00 00]` | alternate |
| `0x6f06b` | `damage_6f06b` | [engineer/damage_near_opt.cpp](engineer/damage_near_opt.cpp) | 15/12 | 0.2857 | +0x1 `+0x0 mov eax, dword ptr [ebp - 4] [8b 45 fc]` → `+0x0 mov eax, dword ptr [eax - 4] [8b 40 fc]` | alternate |
| `0x6f07a` | `damage_6f07a` | [engineer/damage_near_opt.cpp](engineer/damage_near_opt.cpp) | 14/12 | 0.4000 | +0x1 `+0x0 mov eax, dword ptr [ebp - 4] [8b 45 fc]` → `+0x0 mov eax, dword ptr [eax - 4] [8b 40 fc]` | alternate |
| `0x6f088` | `damage_6f088` | [engineer/damage_near_opt.cpp](engineer/damage_near_opt.cpp) | 31/72 | 0.0588 | +0x0 `+0x0 mov eax, dword ptr [ebp - 4] [8b 45 fc]` → `+0x0 push ebx [53]` | alternate |
| `0x6f0a7` | `damage_6f0a7` | [engineer/damage_near_opt.cpp](engineer/damage_near_opt.cpp) | 75/72 | 0.0400 | +0x0 `+0x0 mov eax, dword ptr [ebp - 4] [8b 45 fc]` → `+0x0 push ebx [53]` | alternate |
| `0x6f0f2` | `damage_6f0f2` | [engineer/damage_near_opt.cpp](engineer/damage_near_opt.cpp) | 7/1 | 0.2857 | +0x0 `+0x0 mov esp, ebp [89 ec]` → `+0x0 ret [c3]` | alternate |
| `0x6f0f9` | `damage_get_unit_damage` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 120/122 | 0.7294 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x6f1f1` | `damage_unit_power_percent` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 50/62 | 0.6512 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x6f223` | `damage_propulsion_rating` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 576/557 | 0.7805 | +0x8 `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` → `+0x6 sub esp, 0x40 [81 ec 40 00 00 00]` | alternate |
| `0x6f463` | `damage_shield_rating` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 165/155 | 0.8288 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x6f508` | `damage_best_computer_core` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 177/161 | 0.7049 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x6f5b9` | `damage_6f5b9` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 474/355 | 0.3889 | +0x8 `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` → `+0x6 sub esp, 0x5c [81 ec 5c 00 00 00]` | alternate |
| `0x6f793` | `damage_play_unit_alert` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 318/304 | 0.7456 | +0x12 `+0x10 je 0x137 [0f 84 21 01 00 00]` → `+0x10 je 0x129 [0f 84 13 01 00 00]` | alternate |
| `0x6f8d1` | `damage_shield_power_percent` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 206/143 | 0.4906 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x6f99f` | `damage_reactor_power_percent` | [engineer/damage_near.cpp](engineer/damage_near.cpp) | 140/119 | 0.5610 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x6fa2b` | `gl_6fa2b` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 164/128 | 0.5333 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x6facf` | `gl_6facf` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 116/105 | 0.5000 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x6fb43` | `ship_shield_percent` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 268/175 | 0.4923 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x6fc4f` | `ship_power_percent` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 154/133 | 0.6000 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x6fce9` | `gl_6fce9` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 226/160 | 0.5263 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x6fdcb` | `gl_6fdcb` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 202/151 | 0.5472 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x6fe95` | `gl_6fe95` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 202/151 | 0.5472 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x6ff5f` | `gl_6ff5f` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 156/160 | 0.7143 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x6fffb` | `gl_6fffb` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 376/335 | 0.4757 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x70220` | `gl_70220` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 528/553 | 0.5103 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x70513` | `gl_ship_create` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 935/899 | 0.8821 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x708ba` | `gl_units_scale_power` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 162/200 | 0.7273 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x70a96` | `gl_build_zone_lists` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 3258/3132 | 0.9735 | +0x2f `+0x2d jne 0x7a3 [0f 85 70 07 00 00]` → `+0x2d jne 0x75b [0f 85 28 07 00 00]` | alternate |
| `0x71a4c` | `gl_71a4c` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 124/172 | 0.6737 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x71ac8` | `gl_71ac8` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 49/52 | 0.9444 | +0x29 `+0x29 mov byte ptr [eax], 0 [c6 00 00]` → `+0x29 mov dword ptr [eax], 0 [c7 00 00 00 00 00]` | alternate |
| `0x71af9` | `gl_palette_queue_init` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 45/44 | 0.8966 | +0x20 `+0x20 mov eax, dword ptr [0] [a1 00 00 00 00]` → `+0x20 mov byte ptr [0], 0 [c6 05 00 00 00 00 00]` | alternate |
| `0x71b26` | `gl_71b26` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 273/277 | 0.8705 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x71c37` | `gl_update_diagram_colors` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 246/266 | 0.9114 | +0x25 `+0x23 jae 0xdd [0f 83 b4 00 00 00]` → `+0x23 jae 0xf1 [0f 83 c8 00 00 00]` | alternate |
| `0x71d68` | `gl_71d68` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 267/267 | 0.8649 | +0xf `+0xc cmp dword ptr [ebp + 0x14], 1 [83 7d 14 01]` → `+0xc cmp dword ptr [ebp + 0x14], 0 [83 7d 14 00]` | alternate |
| `0x7205a` | `gl_draw_power_columns` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 998/1106 | 0.8960 | +0x29 `+0x28 jmp 0x38 [eb 0e]` → `+0x28 jmp 0x3c [eb 12]` | alternate |
| `0x72440` | `gauge_drag_gl_072440` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 902/906 | 0.6377 | +0x8 `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` → `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` | alternate |
| `0x727c6` | `gl_727c6` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 1580/1572 | 0.6884 | +0x8 `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` → `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` | alternate |
| `0x72df2` | `ship_reactor_tick` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 1470/1608 | 0.3624 | +0x8 `+0x6 sub esp, 0x48 [81 ec 48 00 00 00]` → `+0x6 sub esp, 0x54 [81 ec 54 00 00 00]` | alternate |
| `0x73452` | `gl_73452` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 988/1027 | 0.5530 | +0x8 `+0x6 sub esp, 0x40 [81 ec 40 00 00 00]` → `+0x6 sub esp, 0x5c [81 ec 5c 00 00 00]` | alternate |
| `0x7382e` | `gl_7382e` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 718/717 | 0.6383 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0x73afc` | `gl_unit_power_step` | [engineer/gl_near.cpp](engineer/gl_near.cpp) | 1030/1033 | 0.6297 | +0x8 `+0x6 sub esp, 0x40 [81 ec 40 00 00 00]` → `+0x6 sub esp, 0x44 [81 ec 44 00 00 00]` | alternate |
| `0x73f02` | `units_update_reactor` | [engineer/units_near.cpp](engineer/units_near.cpp) | 658/637 | 0.6806 | +0x8 `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` → `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` | alternate |
| `0x74194` | `units_command_power_by_type` | [engineer/units_near.cpp](engineer/units_near.cpp) | 239/236 | 0.7571 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x74283` | `units_set_target_by_type` | [engineer/units_near.cpp](engineer/units_near.cpp) | 216/244 | 0.6667 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x7435b` | `reactor_warning` | [engineer/units_near.cpp](engineer/units_near.cpp) | 760/641 | 0.4379 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x74653` | `units_update_power_gauge` | [engineer/units_near.cpp](engineer/units_near.cpp) | 176/217 | 0.4094 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x74703` | `units_update_request_gauge` | [engineer/units_near.cpp](engineer/units_near.cpp) | 176/217 | 0.4094 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x747c0` | `units_create` | [engineer/units_near.cpp](engineer/units_near.cpp) | 133/118 | 0.7500 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x74897` | `units_pick_random_target` | [engineer/units_near.cpp](engineer/units_near.cpp) | 275/277 | 0.8444 | +0x8 `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x749e7` | `units_filter_by_zone` | [engineer/units_near.cpp](engineer/units_near.cpp) | 98/93 | 0.8421 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x74aa0` | `units_74aa0` | [engineer/units_near.cpp](engineer/units_near.cpp) | 263/268 | 0.6289 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x74bb4` | `units_74bb4` | [engineer/units_near.cpp](engineer/units_near.cpp) | 1244/1247 | 0.5757 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x75090` | `sound_cue_play` | [engineer/units_near.cpp](engineer/units_near.cpp) | 204/234 | 0.6714 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x7515c` | `audio_cue_schedule` | [engineer/audio_near.cpp](engineer/audio_near.cpp) | 132/122 | 0.8506 | +0x14 `+0x13 je 0x7d [74 68]` → `+0x13 je 0x1b [74 06]` | alternate |
| `0x751e0` | `audio_cue_stop_speaker` | [engineer/audio_near.cpp](engineer/audio_near.cpp) | 55/44 | 0.8205 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x752e0` | `audio_delayed_cues_poll` | [engineer/audio_near.cpp](engineer/audio_near.cpp) | 163/212 | 0.7705 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x75383` | `sound_cue_queue` | [engineer/audio_near.cpp](engineer/audio_near.cpp) | 206/188 | 0.7458 | +0xc `+0xc mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` → `+0xc cmp byte ptr [0], 0 [80 3d 00 00 00 00 00]` | alternate |
| `0x75451` | `audio_channels_advance` | [engineer/audio_near.cpp](engineer/audio_near.cpp) | 561/591 | 0.8214 | +0x13 `+0x13 jmp 0x1b [eb 06]` → `+0x13 cmp dword ptr [ebp - 8], 2 [83 7d f8 02]` | alternate |
| `0x756a4` | `audio_update` | [engineer/audio_near.cpp](engineer/audio_near.cpp) | 117/121 | 0.8333 | +0x14 `+0x13 je 0x6e [74 59]` → `+0x13 je 0x54 [74 3f]` | alternate |
| `0x75719` | `audio_channel_find_free` | [engineer/audio_near.cpp](engineer/audio_near.cpp) | 704/713 | 0.5988 | +0x13 `+0x13 jmp 0x1b [eb 06]` → `+0x13 cmp dword ptr [ebp - 4], 2 [83 7d fc 02]` | alternate |
| `0x759d9` | `audio_speaker_is_busy` | [engineer/audio_near.cpp](engineer/audio_near.cpp) | 245/221 | 0.8276 | +0x44 `+0x44 je 0x4f [74 09]` → `+0x44 jne 0x54 [75 0e]` | alternate |
| `0x75adc` | `ai_update_ship_condition` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 348/346 | 0.8476 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x75c38` | `ai_enemy_condition` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 294/252 | 0.8103 | +0x8 `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x75d5e` | `ship_status_report` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 1250/1313 | 0.5156 | +0x8 `+0x6 sub esp, 0x54 [81 ec 54 00 00 00]` → `+0x6 sub esp, 0x58 [81 ec 58 00 00 00]` | alternate |
| `0x76705` | `ai_units_reduce_power` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 143/170 | 0.7021 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x76794` | `ai_units_raise_power` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 147/177 | 0.6531 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x76827` | `ai_units_hold_power` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 144/177 | 0.6598 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x768b7` | `ai_battle_report_number` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 183/187 | 0.7154 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x7696e` | `ai_use_object` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 63/64 | 0.8889 | +0x11 `+0x10 je 0x35 [74 23]` → `+0x10 je 0x1e [74 0c]` | alternate |
| `0x769ad` | `ai_run_ship_script` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 317/350 | 0.8821 | +0x8 `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` → `+0x6 sub esp, 0x48 [81 ec 48 00 00 00]` | alternate |
| `0x76b95` | `ai_ship_reports` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 211/213 | 0.9323 | +0x76 `+0x75 jne 0xae [75 37]` → `+0x75 jne 0x80 [75 09]` | alternate |
| `0x76ca6` | `ai_handle_pending_screen` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 787/828 | 0.8424 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x76fb9` | `ai_run_destroyed_script` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 129/127 | 0.8172 | +0x17 `+0x16 je 0x7a [74 62]` → `+0x16 je 0x27 [74 0f]` | alternate |
| `0x7703a` | `ai_run_damaged_script` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 120/108 | 0.8916 | +0x1a `+0x19 je 0x71 [74 56]` → `+0x19 je 0x27 [74 0c]` | alternate |
| `0x770b2` | `ai_run_battle_script` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 244/268 | 0.8859 | +0x25 `+0x23 je 0xed [0f 84 c4 00 00 00]` → `+0x23 je 0x105 [0f 84 dc 00 00 00]` | alternate |
| `0x771a6` | `ai_set_delegate` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 191/174 | 0.5472 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x77324` | `ai_77324` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 2955/2965 | 0.6905 | +0x8 `+0x6 sub esp, 0xb8 [81 ec b8 00 00 00]` → `+0x6 sub esp, 0xbc [81 ec bc 00 00 00]` | alternate |
| `0x77ee9` | `ai_aim_beside_target` | [engineer/ai_near.cpp](engineer/ai_near.cpp) | 349/388 | 0.5381 | +0x8 `+0x6 sub esp, 0x58 [81 ec 58 00 00 00]` → `+0x6 sub esp, 0x64 [81 ec 64 00 00 00]` | alternate |
| `0x78046` | `anim_weakest_shield` | [space/anim_near.cpp](space/anim_near.cpp) | 241/245 | 0.8917 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x78137` | `anim_face_strongest_shield` | [space/anim_near.cpp](space/anim_near.cpp) | 230/223 | 0.6562 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x7821d` | `anim_strongest_shield` | [space/anim_near.cpp](space/anim_near.cpp) | 256/260 | 0.8000 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x7831d` | `anim_sudden_impact` | [space/anim_near.cpp](space/anim_near.cpp) | 291/269 | 0.8712 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x78440` | `anim_78440` | [space/anim_near.cpp](space/anim_near.cpp) | 423/371 | 0.3051 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x785e7` | `anim_tactical_ai_enable` | [space/anim_near.cpp](space/anim_near.cpp) | 118/138 | 0.8052 | +0x14 `+0x13 jne 0x71 [75 5c]` → `+0x13 jne 0x3f [75 2a]` | alternate |
| `0x7865d` | `anim_tactical_ai_disable` | [space/anim_near.cpp](space/anim_near.cpp) | 80/94 | 0.8077 | +0x14 `+0x13 jne 0x4b [75 36]` → `+0x13 jne 0x59 [75 44]` | alternate |
| `0x786bc` | `anim_load` | [space/anim_near.cpp](space/anim_near.cpp) | 372/363 | 0.9658 | +0xc `+0xc push 0x31 [6a 31]` → `+0xc push 0xf900e [68 0e 90 0f 00]` | alternate |
| `0x78830` | `anim_parse_frames` | [space/anim_near.cpp](space/anim_near.cpp) | 347/323 | 0.7163 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x789b4` | `anim_free` | [space/anim_near.cpp](space/anim_near.cpp) | 257/263 | 0.9756 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x78ab5` | `anim_draw_frame` | [space/anim_near.cpp](space/anim_near.cpp) | 315/325 | 0.9083 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x78c0b` | `anim_get_frame` | [space/anim_near.cpp](space/anim_near.cpp) | 63/69 | 0.7778 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x78c4a` | `anim_decompress_frames` | [space/anim_near.cpp](space/anim_near.cpp) | 403/386 | 0.9048 | +0x15 `+0x13 je 0x18c [0f 84 73 01 00 00]` → `+0x13 je 0x17b [0f 84 62 01 00 00]` | alternate |
| `0x78ddd` | `anim_copy_frame` | [space/anim_near.cpp](space/anim_near.cpp) | 163/167 | 0.9310 | +0x37 `+0x36 jmp 0x9e [eb 66]` → `+0x36 jmp 0xa2 [eb 6a]` | alternate |
| `0x78e8c` | `anim_register_callbacks` | [space/anim_near.cpp](space/anim_near.cpp) | 728/727 | 0.8754 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x79164` | `anim_sliders_full` | [space/anim_near.cpp](space/anim_near.cpp) | 79/73 | 0.8889 | +0x1e `+0x1b cmp dword ptr [ebp - 8], 0x24 [83 7d f8 24]` → `+0x1b cmp dword ptr [ebp - 8], 0x25 [83 7d f8 25]` | alternate |
| `0x79251` | `anim_sliders_zero` | [space/anim_near.cpp](space/anim_near.cpp) | 79/73 | 0.8889 | +0x1e `+0x1b cmp dword ptr [ebp - 8], 0x24 [83 7d f8 24]` → `+0x1b cmp dword ptr [ebp - 8], 0x25 [83 7d f8 25]` | alternate |
| `0x792a0` | `anim_toggle_shields` | [space/anim_near.cpp](space/anim_near.cpp) | 99/86 | 0.8000 | +0x16 `+0x16 jne 0x28 [75 10]` → `+0x16 je 0x1e [74 06]` | alternate |
| `0x79303` | `anim_set_shields` | [space/anim_near.cpp](space/anim_near.cpp) | 413/404 | 0.7107 | +0x1c `+0x1a mov dword ptr [ebp - 4], eax [89 45 fc]` → `+0x1a mov dword ptr [ebp - 8], eax [89 45 f8]` | alternate |
| `0x794a0` | `anim_toggle_weapons` | [space/anim_near.cpp](space/anim_near.cpp) | 83/69 | 0.7692 | +0xc `+0xc xor eax, eax [31 c0]` → `+0xc cmp byte ptr [0], 0 [80 3d 00 00 00 00 00]` | alternate |
| `0x794f3` | `anim_set_weapons` | [space/anim_near.cpp](space/anim_near.cpp) | 469/430 | 0.8421 | +0x1d `+0x1d cmp byte ptr [ebp + 0x14], 0 [80 7d 14 00]` → `+0x1d movsx eax, byte ptr [ebp + 0x14] [0f be 45 14]` | alternate |
| `0x7970f` | `anim_fire_all` | [space/anim_near.cpp](space/anim_near.cpp) | 169/191 | 0.7679 | +0x11 `+0x11 mov edx, dword ptr [0] [8b 15 00 00 00 00]` → `+0x11 shl eax, 4 [c1 e0 04]` | alternate |
| `0x797b8` | `anim_speed_button` | [space/anim_near.cpp](space/anim_near.cpp) | 249/254 | 0.7665 | +0x39 `+0x39 jmp 0x41 [eb 06]` → `+0x39 cmp dword ptr [ebp - 8], 0x2a [83 7d f8 2a]` | alternate |
| `0x798ce` | `anim_engage_menu_item` | [space/anim_near.cpp](space/anim_near.cpp) | 304/290 | 0.7407 | +0x2c `+0x2b jne 0x49 [75 1c]` → `+0x2b jne 0x48 [75 1b]` | alternate |
| `0x799fe` | `anim_menu_scroll_up` | [space/anim_near.cpp](space/anim_near.cpp) | 157/146 | 0.7872 | +0x13 `+0x13 jle 0x1d [7e 08]` → `+0x13 jbe 0x1d [76 08]` | alternate |
| `0x79a9b` | `anim_menu_scroll_down` | [space/anim_near.cpp](space/anim_near.cpp) | 184/173 | 0.7593 | +0xc `+0xc mov ebx, dword ptr [0] [8b 1d 00 00 00 00]` → `+0xc push dword ptr [0] [ff 35 00 00 00 00]` | alternate |
| `0x79b53` | `anim_menu_row_clicked` | [space/anim_near.cpp](space/anim_near.cpp) | 161/161 | 0.9464 | +0x28 `+0x28 mov eax, dword ptr [ebp - 8] [8b 45 f8]` → `+0x28 mov eax, dword ptr [0] [a1 00 00 00 00]` | alternate |
| `0x79bf4` | `anim_toggle_full_view` | [space/anim_near.cpp](space/anim_near.cpp) | 648/638 | 0.8733 | +0x17 `+0x15 je 0xec [0f 84 d1 00 00 00]` → `+0x15 je 0xe7 [0f 84 cc 00 00 00]` | alternate |
| `0x79e7c` | `anim_hail_target` | [space/anim_near.cpp](space/anim_near.cpp) | 317/288 | 0.6919 | +0x2a `+0x29 jmp 0x4f [eb 24]` → `+0x29 jmp 0x39 [eb 0e]` | alternate |
| `0x79fb9` | `anim_alert_box_clicked` | [space/anim_near.cpp](space/anim_near.cpp) | 108/99 | 0.5195 | +0x1a `+0x1a jmp 0x22 [eb 06]` → `+0x1a cmp dword ptr [ebp - 8], 4 [83 7d f8 04]` | alternate |
| `0x7a025` | `fx_set_alert_level` | [space/fx_near.cpp](space/fx_near.cpp) | 679/658 | 0.9187 | +0xf `+0xc cmp dword ptr [ebp + 0x14], 0 [83 7d 14 00]` → `+0xc cmp dword ptr [ebp + 0x14], -1 [83 7d 14 ff]` | alternate |
| `0x7a2cc` | `fx_set_alert_level_quiet` | [space/fx_near.cpp](space/fx_near.cpp) | 459/453 | 0.9504 | +0xf `+0xc cmp dword ptr [ebp + 0x14], 0 [83 7d 14 00]` → `+0xc cmp dword ptr [ebp + 0x14], -1 [83 7d 14 ff]` | alternate |
| `0x7a4f4` | `fx_7a4f4` | [space/fx_near.cpp](space/fx_near.cpp) | 108/110 | 0.9744 | +0x26 `+0x26 movsx eax, al [0f be c0]` → `+0x26 and eax, 0xff [25 ff 00 00 00]` | alternate |
| `0x7a560` | `fx_raise_shields_full` | [space/fx_near.cpp](space/fx_near.cpp) | 371/371 | 0.9023 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x7a6e0` | `fx_explosion_start` | [space/fx_near.cpp](space/fx_near.cpp) | 326/312 | 0.8508 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x7a826` | `fx_explosion_step` | [space/fx_near.cpp](space/fx_near.cpp) | 283/285 | 0.9818 | +0xb6 `+0xb5 jne 0xe5 [75 2e]` → `+0xb5 jne 0xc3 [75 0c]` | alternate |
| `0x7a941` | `fx_load_explosions` | [space/fx_near.cpp](space/fx_near.cpp) | 146/152 | 0.9583 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x7a9d3` | `fx_free_explosions` | [space/fx_near.cpp](space/fx_near.cpp) | 98/116 | 0.8857 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x7aa35` | `fx_load_damage_textures` | [space/fx_near.cpp](space/fx_near.cpp) | 693/639 | 0.7953 | +0x4f `+0x4d mov dword ptr [ebp - 0x1c], 0 [c7 45 e4 00 00 00 00]` → `+0x4d mov dword ptr [ebp - 0x10], 0 [c7 45 f0 00 00 00 00]` | alternate |
| `0x7acea` | `fx_restore_textures` | [space/fx_near.cpp](space/fx_near.cpp) | 223/218 | 0.9733 | +0x18 `+0x16 je 0x8d [0f 84 71 00 00 00]` → `+0x16 je 0x8b [0f 84 6f 00 00 00]` | alternate |
| `0x7adc9` | `fx_apply_damage_textures` | [space/fx_near.cpp](space/fx_near.cpp) | 317/312 | 0.9804 | +0x18 `+0x16 je 0x8d [0f 84 71 00 00 00]` → `+0x16 je 0x8b [0f 84 6f 00 00 00]` | alternate |
| `0x7af06` | `fx_free_damage_textures` | [space/fx_near.cpp](space/fx_near.cpp) | 298/298 | 0.9700 | +0x16 `+0x16 cmp byte ptr [ebp + 0x18], 0 [80 7d 18 00]` → `+0x16 movsx eax, byte ptr [ebp + 0x18] [0f be 45 18]` | alternate |
| `0x7b030` | `fx_apply_damage_texture` | [space/fx_near.cpp](space/fx_near.cpp) | 407/380 | 0.8784 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x7b1c7` | `fx_ship_destroyed` | [space/fx_near.cpp](space/fx_near.cpp) | 3023/3245 | 0.7876 | +0x8 `+0x6 sub esp, 0xac [81 ec ac 00 00 00]` → `+0x6 sub esp, 0xd8 [81 ec d8 00 00 00]` | alternate |
| `0x7bd96` | `fx_7bd96` | [space/fx_near.cpp](space/fx_near.cpp) | 1735/1804 | 0.5464 | +0x8 `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` → `+0x6 sub esp, 0x60 [81 ec 60 00 00 00]` | alternate |
| `0x7c554` | `fx_cloak_begin` | [space/fx_near.cpp](space/fx_near.cpp) | 91/68 | 0.7778 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x7c5af` | `fx_decloak_begin` | [space/fx_near.cpp](space/fx_near.cpp) | 101/76 | 0.8070 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x7c614` | `fx_7c614` | [space/fx_near.cpp](space/fx_near.cpp) | 263/253 | 0.9552 | +0xc `+0xc mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` → `+0xc mov eax, dword ptr [ebp + 0x14] [8b 45 14]` | alternate |
| `0x7c71b` | `fx_7c71b` | [space/fx_near.cpp](space/fx_near.cpp) | 112/102 | 0.9730 | +0xc `+0xc mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` → `+0xc mov eax, dword ptr [ebp + 0x14] [8b 45 14]` | alternate |
| `0x7c78b` | `fx_cloak_expire` | [space/fx_near.cpp](space/fx_near.cpp) | 169/172 | 0.9735 | +0x1c `+0x1b jg 0xa2 [0f 8f 81 00 00 00]` → `+0x1b ja 0xa5 [0f 87 84 00 00 00]` | alternate |
| `0x7c834` | `fx_update_self_destruct` | [space/fx_near.cpp](space/fx_near.cpp) | 537/543 | 0.7784 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x7cb69` | `fx_morph_step` | [space/fx_near.cpp](space/fx_near.cpp) | 505/504 | 0.8362 | +0x18 `+0x16 jne 0x1f2 [0f 85 d6 01 00 00]` → `+0x16 jne 0x1f1 [0f 85 d5 01 00 00]` | alternate |
| `0x7cd62` | `fx_morph_reset` | [space/fx_near.cpp](space/fx_near.cpp) | 122/122 | 0.9535 | +0x1e `+0x1b cmp dword ptr [ebp - 4], 0x4a [83 7d fc 4a]` → `+0x1b cmp dword ptr [ebp - 4], 0x4b [83 7d fc 4b]` | alternate |
| `0x7cfdf` | `tactics_cannot_attach_tactic` | [space/tactics_near.cpp](space/tactics_near.cpp) | 145/143 | 0.8041 | +0x21 `+0x20 jmp 0x8a [eb 68]` → `+0x20 jmp 0x88 [eb 66]` | alternate |
| `0x7d0c1` | `tactics_7d0c1` | [space/tactics_near.cpp](space/tactics_near.cpp) | 919/872 | 0.7370 | +0xc `+0xc mov dword ptr [ebp - 8], 0 [c7 45 f8 00 00 00 00]` → `+0xc push 0xf9cd7 [68 d7 9c 0f 00]` | alternate |
| `0x7d458` | `tactics_tactic_source_buffer` | [space/tactics_near.cpp](space/tactics_near.cpp) | 262/264 | 0.9804 | +0x41 `+0x40 jne 0x52 [75 10]` → `+0x40 jne 0x4b [75 09]` | alternate |
| `0x7d59e` | `tactics_tactic_queue_empty` | [space/tactics_near.cpp](space/tactics_near.cpp) | 1044/991 | 0.6041 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x7d9b2` | `tactics_7d9b2` | [space/tactics_near.cpp](space/tactics_near.cpp) | 962/828 | 0.5240 | +0xe `+0xc mov dword ptr [ebp - 0x1c], 0 [c7 45 e4 00 00 00 00]` → `+0xc mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` | alternate |
| `0x7dd74` | `tactics_7dd74` | [space/tactics_near.cpp](space/tactics_near.cpp) | 874/755 | 0.5010 | +0x17 `+0x15 mov eax, dword ptr [ebp + 0x14] [8b 45 14]` → `+0x15 mov eax, dword ptr [ebp - 0x10] [8b 45 f0]` | alternate |
| `0x7e0de` | `tactics_push_return` | [space/tactics_near.cpp](space/tactics_near.cpp) | 107/99 | 0.8571 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x7e20e` | `tactics_do_retreat` | [space/tactics_near.cpp](space/tactics_near.cpp) | 128/108 | 0.8462 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x7e28e` | `tactics_do_flush` | [space/tactics_near.cpp](space/tactics_near.cpp) | 379/352 | 0.8087 | +0x20 `+0x20 jmp 0x25 [e9 00 00 00 00]` → `+0x20 cmp dword ptr [ebp - 4], 0 [83 7d fc 00]` | alternate |
| `0x7e443` | `tactics_do_idle` | [space/tactics_near.cpp](space/tactics_near.cpp) | 189/187 | 0.8819 | +0x12 `+0x12 add eax, 0xc [83 c0 0c]` → `+0x12 mov dword ptr [ebp - 8], eax [89 45 f8]` | alternate |
| `0x7e5d1` | `tactics_do_push` | [space/tactics_near.cpp](space/tactics_near.cpp) | 153/153 | 0.9592 | +0x35 `+0x32 cmp dword ptr [eax + 0x54], 9 [83 78 54 09]` → `+0x32 cmp dword ptr [eax + 0x54], 8 [83 78 54 08]` | alternate |
| `0x7e66a` | `tactics_do_return` | [space/tactics_near.cpp](space/tactics_near.cpp) | 175/175 | 0.9344 | +0x9d `+0x9c mov edx, dword ptr [eax + 4] [8b 50 04]` → `+0x9c mov eax, dword ptr [eax + 4] [8b 40 04]` | alternate |
| `0x7e85f` | `tactics_do_speed` | [space/tactics_near.cpp](space/tactics_near.cpp) | 444/476 | 0.7591 | +0xc `+0xc mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` → `+0xc cmp dword ptr [0], 0 [83 3d 00 00 00 00 00]` | alternate |
| `0x7ea1b` | `tactics_do_position` | [space/tactics_near.cpp](space/tactics_near.cpp) | 596/564 | 0.7089 | +0x8 `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` → `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` | alternate |
| `0x7ec6f` | `tactics_do_waypoint` | [space/tactics_near.cpp](space/tactics_near.cpp) | 695/659 | 0.7359 | +0x8 `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` → `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` | alternate |
| `0x7ef26` | `tactics_7ef26` | [space/tactics_near.cpp](space/tactics_near.cpp) | 160/161 | 0.8571 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x7efc6` | `tactics_do_orientation` | [space/tactics_near.cpp](space/tactics_near.cpp) | 747/794 | 0.7149 | +0x8 `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` → `+0x6 sub esp, 0x48 [81 ec 48 00 00 00]` | alternate |
| `0x7f2b1` | `tactics_do_system` | [space/tactics_near.cpp](space/tactics_near.cpp) | 546/518 | 0.6975 | +0x8 `+0x6 sub esp, 0x110 [81 ec 10 01 00 00]` → `+0x6 sub esp, 0x208 [81 ec 08 02 00 00]` | alternate |
| `0x7f53f` | `tactics_do_acquire` | [space/tactics_near.cpp](space/tactics_near.cpp) | 148/142 | 0.8367 | +0x2f `+0x2f jmp 0x37 [eb 06]` → `+0x2f mov eax, dword ptr [0] [a1 00 00 00 00]` | alternate |
| `0x7f653` | `tactics_do_fire` | [space/tactics_near.cpp](space/tactics_near.cpp) | 185/149 | 0.7719 | +0x45 `+0x44 jne 0x67 [75 21]` → `+0x44 jne 0x51 [75 0b]` | alternate |
| `0x7f70c` | `tactics_bad_tactic_branch` | [space/tactics_near.cpp](space/tactics_near.cpp) | 384/390 | 0.8583 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x7f8a7` | `tactics_do_button` | [space/tactics_near.cpp](space/tactics_near.cpp) | 216/219 | 0.9252 | +0x42 `+0x42 add eax, 0xc [83 c0 0c]` → `+0x42 mov dword ptr [ebp - 8], eax [89 45 f8]` | alternate |
| `0x7f9f5` | `tactics_do_engage` | [space/tactics_near.cpp](space/tactics_near.cpp) | 216/214 | 0.9929 | +0x15 `+0x13 je 0x96 [0f 84 7d 00 00 00]` → `+0x13 je 0x94 [0f 84 7b 00 00 00]` | alternate |
| `0x7facd` | `tactics_do_goto` | [space/tactics_near.cpp](space/tactics_near.cpp) | 185/183 | 0.9120 | +0x12 `+0x12 add eax, 0xc [83 c0 0c]` → `+0x12 mov dword ptr [ebp - 4], eax [89 45 fc]` | alternate |
| `0x7fb86` | `tactics_do_gosub` | [space/tactics_near.cpp](space/tactics_near.cpp) | 163/161 | 0.9009 | +0x1e `+0x1e add eax, 0xc [83 c0 0c]` → `+0x1e mov dword ptr [ebp - 4], eax [89 45 fc]` | alternate |
| `0x7fc29` | `tactics_when_fired_upon` | [space/tactics_near.cpp](space/tactics_near.cpp) | 88/72 | 0.8070 | +0x2d `+0x2c je 0x37 [74 09]` → `+0x2c je 0x34 [74 06]` | alternate |
| `0x7fc81` | `tactics_7fc81` | [space/tactics_near.cpp](space/tactics_near.cpp) | 40/44 | 0.7895 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x7fca9` | `tactics_when_story` | [space/tactics_near.cpp](space/tactics_near.cpp) | 49/53 | 0.8095 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x7fcda` | `tactics_when_system` | [space/tactics_near.cpp](space/tactics_near.cpp) | 706/723 | 0.5536 | +0x8 `+0x6 sub esp, 0x12c [81 ec 2c 01 00 00]` → `+0x6 sub esp, 0x224 [81 ec 24 02 00 00]` | alternate |
| `0x7ff9c` | `tactics_when_position` | [space/space_near.cpp](space/space_near.cpp) | 772/2189 | 0.3166 | +0x8 `+0x6 sub esp, 0x44 [81 ec 44 00 00 00]` → `+0x6 sub esp, 0x110 [81 ec 10 01 00 00]` | alternate |
| `0x802a0` | `tactics_when_waypoint` | [space/space_near.cpp](space/space_near.cpp) | 1120/1093 | 0.5950 | +0x8 `+0x6 sub esp, 0x70 [81 ec 70 00 00 00]` → `+0x6 sub esp, 0x6c [81 ec 6c 00 00 00]` | alternate |
| `0x80700` | `space_80700` | [space/space_near.cpp](space/space_near.cpp) | 672/734 | 0.6318 | +0x8 `+0x6 sub esp, 0x40 [81 ec 40 00 00 00]` → `+0x6 sub esp, 0x78 [81 ec 78 00 00 00]` | alternate |
| `0x809a0` | `space_809a0` | [space/space_near.cpp](space/space_near.cpp) | 49/53 | 0.8095 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x809d1` | `tactics_when_speed` | [space/space_near.cpp](space/space_near.cpp) | 531/1724 | 0.2939 | +0x8 `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` → `+0x6 sub esp, 0xd0 [81 ec d0 00 00 00]` | alternate |
| `0x80be4` | `tactics_when_proximity` | [space/space_near.cpp](space/space_near.cpp) | 472/1708 | 0.2226 | +0x8 `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` → `+0x6 sub esp, 0xd0 [81 ec d0 00 00 00]` | alternate |
| `0x80dbc` | `tactics_when_delay` | [space/space_near.cpp](space/space_near.cpp) | 123/141 | 0.8222 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x80e90` | `space_run_combat` | [space/space_near.cpp](space/space_near.cpp) | 747/681 | 0.8184 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x8117b` | `space_environment_create` | [space/space_near.cpp](space/space_near.cpp) | 299/287 | 0.9333 | +0xd `+0xc push 0x16d [68 6d 01 00 00]` → `+0xc push 0xfb063 [68 63 b0 0f 00]` | alternate |
| `0x812a6` | `space_environment_destroy` | [space/space_near.cpp](space/space_near.cpp) | 196/198 | 0.9123 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x8136a` | `space_combat_close` | [space/space_near.cpp](space/space_near.cpp) | 770/794 | 0.9129 | +0x8 `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` → `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` | alternate |
| `0x8166c` | `space_combat_open` | [space/space_near.cpp](space/space_near.cpp) | 1093/1088 | 0.9514 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x81f3e` | `space_load_block` | [space/space_near.cpp](space/space_near.cpp) | 1894/1883 | 0.9721 | +0x115 `+0x113 jne 0x4ba [0f 85 a1 03 00 00]` → `+0x113 jne 0x4c2 [0f 85 a9 03 00 00]` | alternate |
| `0x826a4` | `space_826a4` | [space/space_near.cpp](space/space_near.cpp) | 91/89 | 0.7742 | +0x20 `+0x1f jge 0x4d [7d 2c]` → `+0x1f jge 0x4b [7d 2a]` | alternate |
| `0x826ff` | `space_826ff` | [space/space_near.cpp](space/space_near.cpp) | 91/89 | 0.7742 | +0x20 `+0x1f jge 0x4d [7d 2c]` → `+0x1f jge 0x4b [7d 2a]` | alternate |
| `0x827c4` | `spcutil_combat_loop` | [space/spcutil_near.cpp](space/spcutil_near.cpp) | 1245/1159 | 0.7484 | +0x8 `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` → `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` | alternate |
| `0x82ca1` | `spcutil_combat_step` | [space/spcutil_near.cpp](space/spcutil_near.cpp) | 390/366 | 0.8995 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x82e27` | `spcutil_handle_input` | [space/spcutil_near.cpp](space/spcutil_near.cpp) | 1368/1324 | 0.7850 | +0x8 `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0x83436` | `spcutil_83436` | [space/spcutil_near.cpp](space/spcutil_near.cpp) | 6304/6279 | 0.8847 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x84cd6` | `spcutil_load_bitmaps` | [space/spcutil_near.cpp](space/spcutil_near.cpp) | 359/343 | 0.7814 | +0x14 `+0x13 je 0x4f [74 3a]` → `+0x13 je 0x47 [74 32]` | alternate |
| `0x84e3d` | `spcutil_free_bitmaps` | [space/spcutil_near.cpp](space/spcutil_near.cpp) | 136/130 | 0.8000 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x84ec5` | `spcutil_setup_screen` | [space/spcutil_near.cpp](space/spcutil_near.cpp) | 215/212 | 0.9796 | +0x8e `+0x8e mov dword ptr [0], 0x3abf [c7 05 00 00 00 00 bf 3a 00 00]` → `+0x8e mov byte ptr [0], 0xbf [c6 05 00 00 00 00 bf]` | alternate |
| `0x84f9c` | `spcutil_ship_at_mouse` | [space/spcutil_near.cpp](space/spcutil_near.cpp) | 187/185 | 0.7937 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x853ab` | `weapons_853ab` | [space/weapons_near.cpp](space/weapons_near.cpp) | 625/838 | 0.5078 | +0x8 `+0x6 sub esp, 0x50 [81 ec 50 00 00 00]` → `+0x6 sub esp, 0x70 [81 ec 70 00 00 00]` | alternate |
| `0x8561c` | `weapons_draw_star` | [space/weapons_near.cpp](space/weapons_near.cpp) | 650/651 | 0.9744 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x858a6` | `weapons_858a6` | [space/weapons_near.cpp](space/weapons_near.cpp) | 172/198 | 0.8281 | +0xc `+0xc lea edi, [ebp - 0xc] [8d 7d f4]` → `+0xc mov eax, dword ptr [0] [a1 00 00 00 00]` | alternate |
| `0x85952` | `weapons_85952` | [space/weapons_near.cpp](space/weapons_near.cpp) | 287/332 | 0.5818 | +0x8 `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` → `+0x6 sub esp, 0x44 [81 ec 44 00 00 00]` | alternate |
| `0x85b38` | `weapons_load_torpedo` | [space/weapons_near.cpp](space/weapons_near.cpp) | 548/531 | 0.8889 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x85e1a` | `weapons_fire_torpedo` | [space/weapons_near.cpp](space/weapons_near.cpp) | 2772/3303 | 0.7872 | +0x8 `+0x6 sub esp, 0x8c [81 ec 8c 00 00 00]` → `+0x6 sub esp, 0xc0 [81 ec c0 00 00 00]` | alternate |
| `0x868ee` | `weapons_torpedoes_update` | [space/weapons_near.cpp](space/weapons_near.cpp) | 1383/1388 | 0.8390 | +0x8 `+0x6 sub esp, 0x4c [81 ec 4c 00 00 00]` → `+0x6 sub esp, 0x44 [81 ec 44 00 00 00]` | alternate |
| `0x86e55` | `weapons_86e55` | [space/weapons_near.cpp](space/weapons_near.cpp) | 138/146 | 0.8913 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x86edf` | `weapons_86edf` | [space/weapons_near.cpp](space/weapons_near.cpp) | 90/87 | 0.9231 | +0x3b `+0x3b mov edx, dword ptr [ebp + 0x14] [8b 55 14]` → `+0x3b add eax, dword ptr [ebp + 0x14] [03 45 14]` | alternate |
| `0x86f39` | `weapons_86f39` | [space/weapons_near.cpp](space/weapons_near.cpp) | 115/107 | 0.7027 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x86fac` | `weapons_86fac` | [space/weapons_near.cpp](space/weapons_near.cpp) | 473/493 | 0.9370 | +0x6d `+0x6d add eax, 0x120 [05 20 01 00 00]` → `+0x6d mov dword ptr [ebp - 8], eax [89 45 f8]` | alternate |
| `0x87185` | `weapons_87185` | [space/weapons_near.cpp](space/weapons_near.cpp) | 267/265 | 0.7160 | +0x13 `+0x13 jmp 0x1b [eb 06]` → `+0x13 mov eax, dword ptr [0] [a1 00 00 00 00]` | alternate |
| `0x87290` | `weapons_87290` | [space/weapons_near.cpp](space/weapons_near.cpp) | 90/90 | 0.7826 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x872ea` | `weapons_872ea` | [space/weapons_near.cpp](space/weapons_near.cpp) | 138/130 | 0.9425 | +0x62 `+0x61 jge 0x83 [7d 20]` → `+0x61 jge 0x7b [7d 18]` | alternate |
| `0x87374` | `weapons_87374` | [space/weapons_near.cpp](space/weapons_near.cpp) | 201/198 | 0.7669 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x8743d` | `weapons_fire_phasers` | [space/weapons_near.cpp](space/weapons_near.cpp) | 1743/1868 | 0.7849 | +0x8 `+0x6 sub esp, 0x5c [81 ec 5c 00 00 00]` → `+0x6 sub esp, 0x7c [81 ec 7c 00 00 00]` | alternate |
| `0x87b0c` | `weapons_87b0c` | [space/weapons_near.cpp](space/weapons_near.cpp) | 955/961 | 0.8083 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x87ec7` | `weapons_87ec7` | [space/weapons_near.cpp](space/weapons_near.cpp) | 905/1015 | 0.5359 | +0x8 `+0x6 sub esp, 0x44 [81 ec 44 00 00 00]` → `+0x6 sub esp, 0x58 [81 ec 58 00 00 00]` | alternate |
| `0x882a1` | `weapons_load_phasers` | [space/weapons_near.cpp](space/weapons_near.cpp) | 1273/1164 | 0.7205 | +0x8 `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` → `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` | alternate |
| `0x888b2` | `weapons_888b2` | [space/weapons_near.cpp](space/weapons_near.cpp) | 103/101 | 0.7246 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x88919` | `weapons_88919` | [space/weapons_near.cpp](space/weapons_near.cpp) | 473/478 | 0.6232 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x88af2` | `weapons_88af2` | [space/weapons_near.cpp](space/weapons_near.cpp) | 139/82 | 0.5067 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x88b7d` | `weapons_88b7d` | [space/weapons_near.cpp](space/weapons_near.cpp) | 125/135 | 0.5000 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x88bfa` | `texture_88bfa` | [space/texture_near.cpp](space/texture_near.cpp) | 407/74 | 0.2514 | +0x8 `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x88da0` | `texture_load_file` | [space/texture_near.cpp](space/texture_near.cpp) | 432/425 | 0.8201 | +0x49 `+0x47 mov dword ptr [ebp - 0xc], 0 [c7 45 f4 00 00 00 00]` → `+0x47 mov dword ptr [ebp - 0x28], 0 [c7 45 d8 00 00 00 00]` | alternate |
| `0x88fa4` | `texture_find_slot` | [space/texture_near.cpp](space/texture_near.cpp) | 100/89 | 0.7945 | +0xc `+0xc mov dword ptr [ebp - 8], 0 [c7 45 f8 00 00 00 00]` → `+0xc mov eax, dword ptr [ebp + 0x14] [8b 45 14]` | alternate |
| `0x89008` | `texture_replace` | [space/texture_near.cpp](space/texture_near.cpp) | 88/75 | 0.8060 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x89060` | `texture_assign` | [space/texture_near.cpp](space/texture_near.cpp) | 79/66 | 0.7869 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x890c0` | `texture_anim_create` | [space/texture_near.cpp](space/texture_near.cpp) | 444/419 | 0.8154 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x8927c` | `texture_bind_animation` | [space/texture_near.cpp](space/texture_near.cpp) | 134/112 | 0.7333 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x89302` | `texture_anim_step` | [space/texture_near.cpp](space/texture_near.cpp) | 281/289 | 0.8923 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x894b4` | `texture_grid_init` | [space/texture_near.cpp](space/texture_near.cpp) | 167/188 | 0.8644 | +0x27 `+0x26 jae 0x6d [73 45]` → `+0x26 jae 0x82 [73 5a]` | alternate |
| `0x895f9` | `texture_grid_draw` | [space/texture_near.cpp](space/texture_near.cpp) | 425/458 | 0.8052 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x897a2` | `texture_897a2` | [space/texture_near.cpp](space/texture_near.cpp) | 1193/1461 | 0.6132 | +0x8 `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x89c4b` | `texture_89c4b` | [space/texture_near.cpp](space/texture_near.cpp) | 682/761 | 0.4286 | +0x8 `+0x6 sub esp, 0x54 [81 ec 54 00 00 00]` → `+0x6 sub esp, 0x44 [81 ec 44 00 00 00]` | alternate |
| `0x89ef5` | `texture_grid_plot_ships` | [space/texture_near.cpp](space/texture_near.cpp) | 1455/1456 | 0.9760 | +0x19 `+0x19 jle 0x2b [7e 10]` → `+0x19 ja 0x2e [77 13]` | alternate |
| `0x8a4a4` | `texture_grid_erase_ships` | [space/texture_near.cpp](space/texture_near.cpp) | 315/297 | 0.9724 | +0xc `+0xc mov eax, dword ptr [0] [a1 00 00 00 00]` → `+0xc mov dword ptr [ebp - 0xc], 0 [c7 45 f4 00 00 00 00]` | alternate |
| `0x8a5df` | `texture_8a5df` | [space/texture_near.cpp](space/texture_near.cpp) | 499/562 | 0.6403 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x8a7d2` | `texture_8a7d2` | [space/texture_near.cpp](space/texture_near.cpp) | 499/562 | 0.6403 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x8a9c5` | `texture_grid_erase_ship` | [space/texture_near.cpp](space/texture_near.cpp) | 252/230 | 0.9104 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x8aac1` | `texture_ship_side_of_point` | [space/texture_near.cpp](space/texture_near.cpp) | 430/352 | 0.5909 | +0x8 `+0x6 sub esp, 0x94 [81 ec 94 00 00 00]` → `+0x6 sub esp, 0x98 [81 ec 98 00 00 00]` | alternate |
| `0x8ac6f` | `texture_ship_is_cloaked` | [space/texture_near.cpp](space/texture_near.cpp) | 104/88 | 0.8986 | +0x20 `+0x1f jmp 0x5e [eb 3d]` → `+0x1f jmp 0x48 [eb 27]` | alternate |
| `0x8acd7` | `texture_8acd7` | [space/texture_near.cpp](space/texture_near.cpp) | 1781/2180 | 0.6469 | +0x8 `+0x6 sub esp, 0x90 [81 ec 90 00 00 00]` → `+0x6 sub esp, 0x98 [81 ec 98 00 00 00]` | alternate |
| `0x8b3cc` | `texture_8b3cc` | [space/texture_near.cpp](space/texture_near.cpp) | 603/652 | 0.4759 | +0x8 `+0x6 sub esp, 0x4c [81 ec 4c 00 00 00]` → `+0x6 sub esp, 0x74 [81 ec 74 00 00 00]` | alternate |
| `0x8b634` | `texture_avoid_collision` | [space/texture_near.cpp](space/texture_near.cpp) | 1587/1427 | 0.6599 | +0x8 `+0x6 sub esp, 0x48 [81 ec 48 00 00 00]` → `+0x6 sub esp, 0x50 [81 ec 50 00 00 00]` | alternate |
| `0x8bc67` | `texture_8bc67` | [space/texture_near.cpp](space/texture_near.cpp) | 1950/2507 | 0.4882 | +0x8 `+0x6 sub esp, 0xac [81 ec ac 00 00 00]` → `+0x6 sub esp, 0xc0 [81 ec c0 00 00 00]` | alternate |
| `0x8c405` | `texture_sync_ship_model` | [space/texture_near.cpp](space/texture_near.cpp) | 86/87 | 0.7119 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x8c4b1` | `texture_angles_to_point` | [space/texture_near.cpp](space/texture_near.cpp) | 170/142 | 0.6481 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x8c55b` | `texture_turn_towards` | [space/texture_near.cpp](space/texture_near.cpp) | 785/795 | 0.7222 | +0x16 `+0x14 mov dword ptr [ebp - 0xc], eax [89 45 f4]` → `+0x14 mov dword ptr [ebp - 4], eax [89 45 fc]` | alternate |
| `0x8c86c` | `space_flight_keys` | [space/texture_near.cpp](space/texture_near.cpp) | 4868/4291 | 0.6245 | +0x8 `+0x6 sub esp, 0xec [81 ec ec 00 00 00]` → `+0x6 sub esp, 0xa0 [81 ec a0 00 00 00]` | alternate |
| `0x8dbbf` | `flight_smooth_value` | [space/flight_near.cpp](space/flight_near.cpp) | 246/258 | 0.5970 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x8dcb5` | `flight_update_engine_draw` | [space/flight_near.cpp](space/flight_near.cpp) | 207/223 | 0.4444 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x8dd84` | `flight_update_max_speed` | [space/flight_near.cpp](space/flight_near.cpp) | 705/656 | 0.6040 | +0x8 `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` → `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` | alternate |
| `0x8e045` | `flight_smooth_controls` | [space/flight_near.cpp](space/flight_near.cpp) | 946/929 | 0.5798 | +0x8 `+0x6 sub esp, 0x60 [81 ec 60 00 00 00]` → `+0x6 sub esp, 0x40 [81 ec 40 00 00 00]` | alternate |
| `0x8e3f7` | `flight_apply_rotation` | [space/flight_near.cpp](space/flight_near.cpp) | 426/484 | 0.6620 | +0x8 `+0x6 sub esp, 0xc4 [81 ec c4 00 00 00]` → `+0x6 sub esp, 0xc8 [81 ec c8 00 00 00]` | alternate |
| `0x8e5a1` | `flight_ships_too_close` | [space/flight_near.cpp](space/flight_near.cpp) | 800/919 | 0.5250 | +0x8 `+0x6 sub esp, 0x64 [81 ec 64 00 00 00]` → `+0x6 sub esp, 0x78 [81 ec 78 00 00 00]` | alternate |
| `0x8e8c1` | `flight_combined_reactor_output` | [space/flight_near.cpp](space/flight_near.cpp) | 1639/1749 | 0.6182 | +0x8 `+0x6 sub esp, 0xa0 [81 ec a0 00 00 00]` → `+0x6 sub esp, 0xb8 [81 ec b8 00 00 00]` | alternate |
| `0x8ef28` | `camera_try_warp_out` | [space/camera_near.cpp](space/camera_near.cpp) | 716/728 | 0.7343 | +0x8 `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` → `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` | alternate |
| `0x8f210` | `camera_within_distance` | [space/camera_near.cpp](space/camera_near.cpp) | 62/96 | 0.6984 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x8f250` | `camera_create` | [space/camera_near.cpp](space/camera_near.cpp) | 285/261 | 0.9000 | +0x1b `+0x1a push 0x134 [68 34 01 00 00]` → `+0x1a push 0xfc5a4 [68 a4 c5 0f 00]` | alternate |
| `0x8f3d6` | `camera_cut_to` | [space/camera_near.cpp](space/camera_near.cpp) | 134/140 | 0.9011 | +0x19 `+0x18 jmp 0x7f [eb 65]` → `+0x18 jmp 0x20 [eb 06]` | alternate |
| `0x8f45c` | `camera_request` | [space/camera_near.cpp](space/camera_near.cpp) | 401/351 | 0.8230 | +0x1c `+0x1c je 0x18a [0f 84 68 01 00 00]` → `+0x1c je 0x24 [74 06]` | alternate |
| `0x8f692` | `camera_pick_from_stack` | [space/camera_near.cpp](space/camera_near.cpp) | 314/349 | 0.8148 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x8f7cc` | `camera_update` | [space/camera_near.cpp](space/camera_near.cpp) | 162/162 | 0.7692 | +0x1b `+0x1b je 0x72 [74 55]` → `+0x1b jne 0x48 [75 2b]` | alternate |
| `0x8f924` | `camera_auto_cycle` | [space/camera_near.cpp](space/camera_near.cpp) | 288/340 | 0.7647 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` | alternate |
| `0x8fa44` | `camera_ship_in_range` | [space/camera_near.cpp](space/camera_near.cpp) | 180/170 | 0.6000 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` | alternate |
| `0x8faf8` | `camera_push_out_of_ship` | [space/camera_near.cpp](space/camera_near.cpp) | 154/164 | 0.9423 | +0x18 `+0x18 je 0x93 [74 79]` → `+0x18 je 0x9d [0f 84 7f 00 00 00]` | alternate |
| `0x8fb92` | `camera_step_orbit` | [space/camera_near.cpp](space/camera_near.cpp) | 152/150 | 0.8837 | +0x17 `+0x17 test eax, eax [85 c0]` → `+0x17 cmp eax, 1 [83 f8 01]` | alternate |
| `0x8fc2a` | `camera_set_orbit` | [space/camera_near.cpp](space/camera_near.cpp) | 35/30 | 0.9286 | +0xf `+0xf mov dword ptr [0], eax [a3 00 00 00 00]` → `+0xf and eax, 0x3fff [25 ff 3f 00 00]` | alternate |
| `0x8fc4d` | `camera_aim_at_target` | [space/camera_near.cpp](space/camera_near.cpp) | 439/441 | 0.8689 | +0x9b `+0x9b fld dword ptr [ebp - 0x14] [d9 45 ec]` → `+0x9b fld qword ptr [0] [dd 05 00 00 00 00]` | alternate |
| `0x8fe04` | `camera_mode_rear_chase` | [space/camera_near.cpp](space/camera_near.cpp) | 113/114 | 0.8451 | +0x51 `+0x4f sub esp, 4 [83 ec 04]` → `+0x4f sub esp, 8 [83 ec 08]` | alternate |
| `0x8fe75` | `camera_mode_turret` | [space/camera_near.cpp](space/camera_near.cpp) | 124/132 | 0.8205 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x8fef1` | `camera_mode_front` | [space/camera_near.cpp](space/camera_near.cpp) | 111/118 | 0.7887 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x8ff60` | `camera_mode_port` | [space/camera_near.cpp](space/camera_near.cpp) | 123/123 | 0.7632 | +0x41 `+0x41 fld dword ptr [0] [d9 05 00 00 00 00]` → `+0x41 push 0 [6a 00]` | alternate |
| `0x8ffdb` | `camera_mode_starboard` | [space/camera_near.cpp](space/camera_near.cpp) | 126/123 | 0.7632 | +0x41 `+0x41 fld dword ptr [0] [d9 05 00 00 00 00]` → `+0x41 push 1 [6a 01]` | alternate |
| `0x90059` | `camera_mode_top` | [space/camera_near.cpp](space/camera_near.cpp) | 120/120 | 0.7632 | +0x41 `+0x41 fld dword ptr [0] [d9 05 00 00 00 00]` → `+0x41 push 0 [6a 00]` | alternate |
| `0x900d1` | `camera_mode_bottom` | [space/camera_near.cpp](space/camera_near.cpp) | 123/123 | 0.7632 | +0x41 `+0x41 fld dword ptr [0] [d9 05 00 00 00 00]` → `+0x41 push 0 [6a 00]` | alternate |
| `0x9014c` | `camera_place_vertical` | [space/camera_near.cpp](space/camera_near.cpp) | 466/464 | 0.8881 | +0xc `+0xc and dword ptr [ebp + 0x18], 0x3fff [81 65 18 ff 3f 00 00]` → `+0xc call 0x11 [e8 00 00 00 00]` | alternate |
| `0x9031e` | `camera_place_behind_turret` | [space/camera_near.cpp](space/camera_near.cpp) | 537/532 | 0.8167 | +0x8 `+0x6 sub esp, 0xb4 [81 ec b4 00 00 00]` → `+0x6 sub esp, 0xb8 [81 ec b8 00 00 00]` | alternate |
| `0x90537` | `camera_mode_torpedo` | [space/camera_near.cpp](space/camera_near.cpp) | 363/369 | 0.9000 | +0x8 `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` → `+0x6 sub esp, 0x3c [81 ec 3c 00 00 00]` | alternate |
| `0x907ae` | `camera_mode_fly_in` | [space/camera_near.cpp](space/camera_near.cpp) | 722/756 | 0.8219 | +0x8 `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` → `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` | alternate |
| `0x90a80` | `camera_mode_roll_orbit` | [space/camera_near.cpp](space/camera_near.cpp) | 231/247 | 0.8320 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x90b67` | `camera_mode_yaw_orbit` | [space/camera_near.cpp](space/camera_near.cpp) | 228/250 | 0.7805 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` | alternate |
| `0x90c4b` | `camera_mode_user_orbit` | [space/camera_near.cpp](space/camera_near.cpp) | 76/83 | 0.7458 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x90c97` | `camera_place_horizontal` | [space/camera_near.cpp](space/camera_near.cpp) | 456/454 | 0.7863 | +0xc `+0xc and dword ptr [ebp + 0x18], 0x3fff [81 65 18 ff 3f 00 00]` → `+0xc lea eax, [ebp - 0x48] [8d 45 b8]` | alternate |
| `0x90e5f` | `camera_mode_hold` | [space/camera_near.cpp](space/camera_near.cpp) | 75/76 | 0.9091 | +0x3d `+0x3d mov byte ptr [ebp - 4], 0 [c6 45 fc 00]` → `+0x3d xor al, al [30 c0]` | alternate |
| `0x90eaa` | `camera_mode_over_shoulder` | [space/camera_near.cpp](space/camera_near.cpp) | 565/565 | 0.8081 | +0x19 `+0x17 mov dword ptr [ebp - 8], eax [89 45 f8]` → `+0x17 mov dword ptr [ebp - 0xc], eax [89 45 f4]` | alternate |
| `0x910df` | `camera_mode_static_first` | [space/camera_near.cpp](space/camera_near.cpp) | 75/76 | 0.9091 | +0x3d `+0x3d mov byte ptr [ebp - 4], 0 [c6 45 fc 00]` → `+0x3d xor al, al [30 c0]` | alternate |
| `0x9112a` | `camera_mode_static_second` | [space/camera_near.cpp](space/camera_near.cpp) | 75/76 | 0.9091 | +0x3d `+0x3d mov byte ptr [ebp - 4], 0 [c6 45 fc 00]` → `+0x3d xor al, al [30 c0]` | alternate |
| `0x91175` | `camera_frame_all_ships` | [space/camera_near.cpp](space/camera_near.cpp) | 484/484 | 0.8421 | +0x8 `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` → `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` | alternate |
| `0x91368` | `camera_bind_scanner_ship` | [space/camera_near.cpp](space/camera_near.cpp) | 1032/1017 | 0.9600 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x91770` | `camera_map_scanner_units` | [space/camera_near.cpp](space/camera_near.cpp) | 281/229 | 0.8608 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x91889` | `camera_91889` | [space/camera_near.cpp](space/camera_near.cpp) | 542/542 | 0.6577 | +0x8 `+0x6 sub esp, 0x20 [81 ec 20 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x91aa7` | `camera_91aa7` | [space/camera_near.cpp](space/camera_near.cpp) | 465/465 | 0.7464 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x91cf7` | `camera_91cf7` | [space/camera_near.cpp](space/camera_near.cpp) | 452/380 | 0.7883 | +0x8 `+0x6 sub esp, 0x34 [81 ec 34 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x91ebb` | `scanner_draw_readout` | [space/scanner_near.cpp](space/scanner_near.cpp) | 2002/2240 | 0.7829 | +0x8 `+0x6 sub esp, 0x108 [81 ec 08 01 00 00]` → `+0x6 sub esp, 0x118 [81 ec 18 01 00 00]` | alternate |
| `0x9268d` | `scanner_draw_shields` | [space/scanner_near.cpp](space/scanner_near.cpp) | 1217/1223 | 0.9614 | +0xdd `+0xdb je 0x311 [0f 84 30 02 00 00]` → `+0xdb je 0x30b [0f 84 2a 02 00 00]` | alternate |
| `0x92b4e` | `scanner_messages_create` | [space/scanner_near.cpp](space/scanner_near.cpp) | 70/58 | 0.8261 | +0xd `+0xc push 0x3d6 [68 d6 03 00 00]` → `+0xc push 0xfc799 [68 99 c7 0f 00]` | alternate |
| `0x92bc8` | `scanner_add_message` | [space/scanner_near.cpp](space/scanner_near.cpp) | 183/197 | 0.8624 | +0x1d `+0x1d mov eax, 1 [b8 01 00 00 00]` → `+0x1d and cl, 0x1f [80 e1 1f]` | alternate |
| `0x92c7f` | `scanner_92c7f` | [space/scanner_near.cpp](space/scanner_near.cpp) | 33/35 | 0.7500 | +0xf `+0xf mov eax, 1 [b8 01 00 00 00]` → `+0xf and cl, 0x1f [80 e1 1f]` | alternate |
| `0x92ca0` | `scanner_92ca0` | [space/scanner_near.cpp](space/scanner_near.cpp) | 35/37 | 0.7059 | +0xf `+0xf mov eax, 1 [b8 01 00 00 00]` → `+0xf and cl, 0x1f [80 e1 1f]` | alternate |
| `0x92cc3` | `scanner_draw_messages` | [space/scanner_near.cpp](space/scanner_near.cpp) | 509/532 | 0.9118 | +0x15 `+0x13 je 0x1f6 [0f 84 dd 01 00 00]` → `+0x13 je 0x20d [0f 84 f4 01 00 00]` | alternate |
| `0x92fe9` | `scanner_show_target_side` | [space/scanner_near.cpp](space/scanner_near.cpp) | 754/741 | 0.9904 | +0x1a `+0x1a mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` → `+0x1a mov eax, dword ptr [0] [a1 00 00 00 00]` | alternate |
| `0x932db` | `scanner_queue_ship_texts` | [space/scanner_near.cpp](space/scanner_near.cpp) | 242/269 | 0.8187 | +0x8 `+0x6 sub esp, 0x110 [81 ec 10 01 00 00]` → `+0x6 sub esp, 0x114 [81 ec 14 01 00 00]` | alternate |
| `0x933cd` | `scanner_933cd` | [space/scanner_near.cpp](space/scanner_near.cpp) | 351/355 | 0.5764 | +0x8 `+0x6 sub esp, 0x6c [81 ec 6c 00 00 00]` → `+0x6 sub esp, 0x64 [81 ec 64 00 00 00]` | alternate |
| `0x93538` | `scanner_93538` | [space/scanner_near.cpp](space/scanner_near.cpp) | 184/184 | 0.8769 | +0x32 `+0x30 mov dword ptr [ebp - 8], 0 [c7 45 f8 00 00 00 00]` → `+0x30 mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` | alternate |
| `0x935f0` | `scanner_935f0` | [space/scanner_near.cpp](space/scanner_near.cpp) | 82/88 | 0.9375 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x93a0d` | `geoload_93a0d` | [space/geoload_near.cpp](space/geoload_near.cpp) | 122/128 | 0.8718 | +0x8 `+0x6 sub esp, 0 [81 ec 00 00 00 00]` → `+0x6 sub esp, 4 [81 ec 04 00 00 00]` | alternate |
| `0x93ac8` | `geoload_looks_friendly` | [space/geoload_near.cpp](space/geoload_near.cpp) | 2865/3511 | 0.7168 | +0x8 `+0x6 sub esp, 0xbc [81 ec bc 00 00 00]` → `+0x6 sub esp, 0xd4 [81 ec d4 00 00 00]` | alternate |
| `0x945f9` | `geoload_remove_ship` | [space/geoload_near.cpp](space/geoload_near.cpp) | 1483/1461 | 0.8886 | +0x8 `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0x94bc4` | `geoload_94bc4` | [space/geoload_near.cpp](space/geoload_near.cpp) | 109/109 | 0.8333 | +0xf `+0xf fld dword ptr [eax] [d9 00]` → `+0xf mov edx, dword ptr [eax] [8b 10]` | alternate |
| `0x94c83` | `geoload_94c83` | [space/geoload_near.cpp](space/geoload_near.cpp) | 982/959 | 0.8084 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0x95059` | `geoload_95059` | [space/geoload_near.cpp](space/geoload_near.cpp) | 307/313 | 0.9294 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x9518c` | `geoload_CONCAT31_wrapper` | [space/geoload_near.cpp](space/geoload_near.cpp) | 53/59 | 0.7727 | +0x1a `+0x19 jle 0x21 [7e 06]` → `+0x19 jle 0x24 [7e 09]` | alternate |
| `0x951c1` | `geoload_951c1` | [space/geoload_near.cpp](space/geoload_near.cpp) | 215/215 | 0.9841 | +0x52 `+0x51 mov edx, dword ptr [0] [8b 15 00 00 00 00]` → `+0x51 mov eax, dword ptr [ebp - 8] [8b 45 f8]` | alternate |
| `0x95298` | `geoload_base_name` | [space/geoload_near.cpp](space/geoload_near.cpp) | 616/592 | 0.9492 | +0x3c `+0x3c inc dword ptr [0] [ff 05 00 00 00 00]` → `+0x3c inc byte ptr [0] [fe 05 00 00 00 00]` | alternate |
| `0x95500` | `geoload_95500` | [space/geoload_near.cpp](space/geoload_near.cpp) | 149/149 | 0.9783 | +0x54 `+0x54 dec dword ptr [0] [ff 0d 00 00 00 00]` → `+0x54 dec byte ptr [0] [fe 0d 00 00 00 00]` | alternate |
| `0x95595` | `geoload_create_combat` | [space/geoload_near.cpp](space/geoload_near.cpp) | 337/325 | 0.9556 | +0x2f `+0x2e push 0x4eb [68 eb 04 00 00]` → `+0x2e push 0xfce77 [68 77 ce 0f 00]` | alternate |
| `0x95753` | `geoload_screen_contains_multiple` | [space/geoload_near.cpp](space/geoload_near.cpp) | 2836/3407 | 0.7255 | +0x8 `+0x6 sub esp, 0x88 [81 ec 88 00 00 00]` → `+0x6 sub esp, 0xd0 [81 ec d0 00 00 00]` | alternate |
| `0x96267` | `geoload_96267` | [space/geoload_near.cpp](space/geoload_near.cpp) | 131/127 | 0.9545 | +0x13 `+0x13 mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` → `+0x13 jmp 0x1b [eb 06]` | alternate |
| `0x962ea` | `geoload_962ea` | [space/geoload_near.cpp](space/geoload_near.cpp) | 288/373 | 0.6971 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x964d2` | `geoload_964d2` | [space/geoload_near.cpp](space/geoload_near.cpp) | 593/599 | 0.9888 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x96723` | `geoload_tybak_bin` | [space/geoload_near.cpp](space/geoload_near.cpp) | 90/96 | 0.8125 | +0x8 `+0x6 sub esp, 8 [81 ec 08 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x9677d` | `menu_update_pickup` | [space/menu_near.cpp](space/menu_near.cpp) | 463/469 | 0.8926 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x9694c` | `menu_draw_target_arrow` | [space/menu_near.cpp](space/menu_near.cpp) | 807/776 | 0.6681 | +0x23 `+0x23 je 0x320 [0f 84 f7 02 00 00]` → `+0x23 je 0x2e [74 09]` | alternate |
| `0x96d18` | `menu_find_heading` | [space/menu_near.cpp](space/menu_near.cpp) | 101/88 | 0.7606 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x96d7d` | `menu_find_heading_by_id` | [space/menu_near.cpp](space/menu_near.cpp) | 104/91 | 0.7671 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x96de5` | `menu_find_button` | [space/menu_near.cpp](space/menu_near.cpp) | 137/118 | 0.8000 | +0x8 `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` → `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` | alternate |
| `0x96eea` | `menu_add_button` | [space/menu_near.cpp](space/menu_near.cpp) | 163/157 | 0.9000 | +0x35 `+0x34 jmp 0x9c [eb 66]` → `+0x34 jmp 0x96 [eb 60]` | alternate |
| `0x96f8d` | `menu_remove_button` | [space/menu_near.cpp](space/menu_near.cpp) | 205/191 | 0.8921 | +0x1c `+0x1a je 0xc6 [0f 84 a6 00 00 00]` → `+0x1a je 0xb8 [0f 84 98 00 00 00]` | alternate |
| `0x9705a` | `menu_add_heading` | [space/menu_near.cpp](space/menu_near.cpp) | 123/124 | 0.8205 | +0xd `+0xc push 0x17a [68 7a 01 00 00]` → `+0xc push 0xfd33d [68 3d d3 0f 00]` | alternate |
| `0x970d5` | `menu_remove_heading` | [space/menu_near.cpp](space/menu_near.cpp) | 213/209 | 0.9645 | +0x15 `+0x13 je 0xce [0f 84 b5 00 00 00]` → `+0x13 je 0xca [0f 84 b1 00 00 00]` | alternate |
| `0x97260` | `menu_draw_list` | [space/menu_near.cpp](space/menu_near.cpp) | 741/724 | 0.7464 | +0x28 `+0x28 jmp 0x30 [eb 06]` → `+0x28 cmp dword ptr [ebp - 0x24], 6 [83 7d dc 06]` | alternate |
| `0x97545` | `exit_engage_command` | [space/exit.cpp](space/exit.cpp) | 613/613 | 1.0000 | +0x20 `+0x1e jne 0x25e [0f 85 3a 02 00 00]` → `+0x1e jne 0x113 [0f 85 ef 00 00 00]` | alternate |
| `0x977aa` | `exit_reset` | [space/exit.cpp](space/exit.cpp) | 301/301 | 0.9615 | +0x22 `+0x21 mov eax, dword ptr [ebp - 4] [8b 45 fc]` → `+0x21 mov edx, dword ptr [ebp - 4] [8b 55 fc]` | alternate |
| `0x978e4` | `exit_esc_menu` | [space/exit.cpp](space/exit.cpp) | 990/984 | 0.7184 | +0x8 `+0x6 sub esp, 0x58 [81 ec 58 00 00 00]` → `+0x6 sub esp, 0x60 [81 ec 60 00 00 00]` | alternate |
| `0x97cc2` | `exit_load_art` | [space/exit.cpp](space/exit.cpp) | 351/347 | 0.8279 | +0x14 `+0x13 je 0x4f [74 3a]` → `+0x13 je 0x50 [74 3b]` | alternate |
| `0x97e30` | `f1_help_screen` | [space/help_near.cpp](space/help_near.cpp) | 291/289 | 0.9176 | +0x15 `+0x13 je 0x11c [0f 84 03 01 00 00]` → `+0x13 je 0x11a [0f 84 01 01 00 00]` | alternate |
| `0x97f95` | `key_to_binding_slot` | [space/help_near.cpp](space/help_near.cpp) | 87/85 | 0.7636 | +0x16 `+0x16 jmp 0x1e [eb 06]` → `+0x16 cmp dword ptr [0], 0xf [83 3d 00 00 00 00 0f]` | alternate |
| `0x97fec` | `help_key_label` | [space/help_near.cpp](space/help_near.cpp) | 86/81 | 0.7667 | +0x13 `+0x13 jmp 0x1b [eb 06]` → `+0x13 cmp dword ptr [ebp - 4], 0x49 [83 7d fc 49]` | alternate |
| `0x98042` | `help_draw_screen` | [space/help_near.cpp](space/help_near.cpp) | 582/545 | 0.8763 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0x98288` | `help_draw_bindings` | [space/help_near.cpp](space/help_near.cpp) | 252/244 | 0.9079 | +0x20 `+0x1f jge 0x66 [7d 45]` → `+0x1f jge 0x5e [7d 3d]` | alternate |
| `0x98384` | `help_polygonal_problems_attributed` | [space/help_near.cpp](space/help_near.cpp) | 4561/4859 | 0.5795 | +0x8 `+0x6 sub esp, 0x258 [81 ec 58 02 00 00]` → `+0x6 sub esp, 0x248 [81 ec 48 02 00 00]` | alternate |
| `0x99555` | `help_draw_binding_row` | [space/help_near.cpp](space/help_near.cpp) | 404/387 | 0.7769 | +0x10 `+0x10 add eax, 0x74 [83 c0 74]` → `+0x10 mov dword ptr [ebp - 4], eax [89 45 fc]` | alternate |
| `0x996e9` | `help_restore_combat_view` | [space/help_near.cpp](space/help_near.cpp) | 294/285 | 0.9643 | +0x17 `+0x15 je 0x9e [0f 84 83 00 00 00]` → `+0x15 je 0x98 [0f 84 7d 00 00 00]` | alternate |
| `0x9980f` | `help_bottom_buttons` | [space/help_near.cpp](space/help_near.cpp) | 583/583 | 0.7871 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x99a56` | `help_find_duplicates` | [space/help_near.cpp](space/help_near.cpp) | 221/252 | 0.7582 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` | alternate |
| `0x99b33` | `help_mark_duplicate` | [space/help_near.cpp](space/help_near.cpp) | 228/204 | 0.7075 | +0x8 `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0x99c17` | `help_option_switches` | [space/help_near.cpp](space/help_near.cpp) | 861/834 | 0.8610 | +0x17 `+0x17 test eax, eax [85 c0]` → `+0x17 cmp eax, 1 [83 f8 01]` | alternate |
| `0x9a0cc` | `help_draw_detail_status` | [space/help_near.cpp](space/help_near.cpp) | 295/271 | 0.8442 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 0 [81 ec 00 00 00 00]` | alternate |
| `0x9a1f3` | `help_play_sound` | [space/help_near.cpp](space/help_near.cpp) | 132/131 | 0.9157 | +0x1e `+0x1e jge 0x58 [7d 38]` → `+0x1e jae 0x57 [73 37]` | alternate |
| `0x9a387` | `help_load_options` | [space/help_near.cpp](space/help_near.cpp) | 516/516 | 0.9936 | +0x1d9 `+0x1d8 mov edx, dword ptr [0] [8b 15 00 00 00 00]` → `+0x1d8 mov eax, dword ptr [ebp - 0x10] [8b 45 f0]` | alternate |
| `0x9a6cf` | `help_setup_viewport` | [space/help_near.cpp](space/help_near.cpp) | 117/115 | 0.8571 | +0x3e `+0x3e mov dword ptr [0], 0 [c7 05 00 00 00 00 00 00 00 00]` → `+0x3e mov byte ptr [0], 0 [c6 05 00 00 00 00 00]` | alternate |
| `0x9a7ed` | `sttng3d_open` | [3d/sttng3d.cpp](3d/sttng3d.cpp) | 270/273 | 0.9689 | +0x8 `+0x6 sub esp, 0xc [81 ec 0c 00 00 00]` → `+0x6 sub esp, 0x10 [81 ec 10 00 00 00]` | alternate |
| `0x9a9ce` | `sttng3d_read` | [3d/sttng3d.cpp](3d/sttng3d.cpp) | 234/235 | 0.4930 | +0x8 `+0x6 sub esp, 0x18 [81 ec 18 00 00 00]` → `+0x6 sub esp, 0x14 [81 ec 14 00 00 00]` | alternate |
| `0x9ab8b` | `sttng3d_9ab8b` | [3d/sttng3d_near.cpp](3d/sttng3d_near.cpp) | 131/147 | 0.7156 | +0x8 `+0x6 sub esp, 4 [81 ec 04 00 00 00]` → `+0x6 sub esp, 8 [81 ec 08 00 00 00]` | alternate |
| `0xa8ae4` | `Object::unload` | [newobj/object.cpp](newobj/object.cpp) | 1244/1244 | 0.9708 | +0x3b7 `+0x3b5 mov dword ptr [ebp - 4], eax [89 45 fc]` → `+0x3b5 mov dword ptr [ebp - 8], eax [89 45 f8]` | alternate |
| `0xa92ee` | `object_perform_action` | [newobj/object.cpp](newobj/object.cpp) | 4514/4517 | 0.9981 | +0xdbf `+0xdbd je 0xf83 [0f 84 c0 01 00 00]` → `+0xdbd je 0xf87 [0f 84 c4 01 00 00]` | alternate |
| `0xaa4bf` | `object_queue_op` | [newobj/object.cpp](newobj/object.cpp) | 1083/1080 | 0.9984 | +0x27 `+0x25 je 0x434 [0f 84 09 04 00 00]` → `+0x25 je 0x431 [0f 84 06 04 00 00]` | alternate |
| `0xafc64` | `talk_show_line` | [newobj/talk_near.cpp](newobj/talk_near.cpp) | 251/213 | 0.7081 | +0x8 `+0x6 sub esp, 0x1c [81 ec 1c 00 00 00]` → `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` | alternate |
| `0xafd5f` | `talk_dispatch_line` | [newobj/talk_near.cpp](newobj/talk_near.cpp) | 1948/2109 | 0.6146 | +0x8 `+0x6 sub esp, 0x2b4 [81 ec b4 02 00 00]` → `+0x6 sub esp, 0x2b0 [81 ec b0 02 00 00]` | alternate |
| `0xb04fb` | `talk_format_voice_name` | [newobj/talk_near.cpp](newobj/talk_near.cpp) | 329/319 | 0.8113 | +0x8 `+0x6 sub esp, 0x24 [81 ec 24 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0xb0644` | `talk_show_text_overlay` | [newobj/talk_near.cpp](newobj/talk_near.cpp) | 560/652 | 0.6298 | +0x8 `+0x6 sub esp, 0xfc [81 ec fc 00 00 00]` → `+0x6 sub esp, 0x10c [81 ec 0c 01 00 00]` | alternate |
| `0xb0874` | `lib3d_stock_fail_line` | [newobj/talk_near.cpp](newobj/talk_near.cpp) | 363/302 | 0.7513 | +0x8 `+0x6 sub esp, 0x28 [81 ec 28 00 00 00]` → `+0x6 sub esp, 0x2c [81 ec 2c 00 00 00]` | alternate |
| `0xb09df` | `talk_parse_reference` | [newobj/talk_near.cpp](newobj/talk_near.cpp) | 225/275 | 0.6047 | +0x8 `+0x6 sub esp, 0x30 [81 ec 30 00 00 00]` → `+0x6 sub esp, 0x38 [81 ec 38 00 00 00]` | alternate |

</details>

#### Library-band differences

<details>
<summary>39 indexed differences, including alternate builds</summary>

| VA | Function | Source | Original/compiled | Similarity | First change, original → compiled | Selection |
|---|---|---|---|---|---|---|
| `0xb2038` | `UV_exit` | [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | 22/156 | 0.1754 | +0x0 `+0x0 mov edx, dword ptr [0] [8b 15 00 00 00 00]` → `+0x0 push ebx [53]` | alternate |
| `0xb20b4` | `UV_install` | [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | 1151/2733 | 0.2645 | +0x0 `+0x0 push esi [56]` → `+0x0 push ebx [53]` | alternate |
| `0xb2ed1` | `dpmi_unlock_region` | [platform/dos/fvflock.c](platform/dos/fvflock.c) | 128/128 | 0.9302 | +0x68 `+0x66 mov dword ptr [ebp - 0xc], 0 [c7 45 f4 00 00 00 00]` → `+0x66 mov dword ptr [ebp - 4], 0 [c7 45 fc 00 00 00 00]` | alternate |
| `0xb350b` | `vesa_get_mode_info` | [platform/dos/fvflock.c](platform/dos/fvflock.c) | 656/651 | 0.9543 | +0x46 `+0x46 mov ax, word ptr [ebp - 0x44] [66 8b 45 bc]` → `+0x46 mov eax, dword ptr [ebp - 0x44] [8b 45 bc]` | alternate |
| `0xb41f0` | `fvf_open` | [lib/fvf.c](lib/fvf.c) | 1569/1536 | 0.5786 | +0x4 `+0x4 sub esp, 8 [83 ec 08]` → `+0x4 mov ebx, dword ptr [esp + 0x14] [8b 5c 24 14]` | alternate |
| `0xb4aa0` | `fvf_fill_luma_offsets` | [lib/fvf.c](lib/fvf.c) | 202/208 | 0.8750 | +0x29 `+0x28 je 0x35 [74 0b]` → `+0x28 je 0x39 [74 0f]` | alternate |
| `0xb4b70` | `fvf_fill_colour_offsets` | [lib/fvf.c](lib/fvf.c) | 234/240 | 0.8378 | +0xd `+0xb movsx ebx, word ptr [esp + 0x20] [0f bf 5c 24 20]` → `+0xb movsx eax, word ptr [esp + 0x20] [0f bf 44 24 20]` | alternate |
| `0xb4c70` | `fvf_free` | [lib/fvf.c](lib/fvf.c) | 116/112 | 0.8608 | +0x11 `+0x10 jl 0x34 [7c 22]` → `+0x10 jl 0x2e [7c 1c]` | alternate |
| `0xb4cf0` | `fvf_decode_frame` | [lib/fvf.c](lib/fvf.c) | 619/621 | 0.6706 | +0x3f `+0x3d je 0x20e [0f 84 cb 01 00 00]` → `+0x3d je 0x160 [0f 84 1d 01 00 00]` | alternate |
| `0xb77d0` | `matrix_from_dir` | [3d/math3d.c](3d/math3d.c) | 469/488 | 0.5430 | +0x6 `+0x4 sub esp, 0x78 [83 ec 78]` → `+0x4 sub esp, 0x6c [83 ec 6c]` | alternate |
| `0xb79a8` | `matrix_to_euler` | [3d/math3d.c](3d/math3d.c) | 583/592 | 0.7292 | +0x5f `+0x5d je 0x235 [0f 84 d2 01 00 00]` → `+0x5d je 0x23b [0f 84 d8 01 00 00]` | alternate |
| `0xb7bf0` | `matrix_from_dir_up` | [3d/math3d.c](3d/math3d.c) | 471/468 | 0.8313 | +0x6 `+0x4 sub esp, 0x70 [83 ec 70]` → `+0x4 sub esp, 0x60 [83 ec 60]` | alternate |
| `0xb8004` | `sin_cos` | [3d/math3d.c](3d/math3d.c) | 182/216 | 0.7130 | +0x1 `+0x1 sub esp, 8 [83 ec 08]` → `+0x1 push esi [56]` | alternate |
| `0xb82c0` | `euler_to_matrix` | [3d/math3d.c](3d/math3d.c) | 246/246 | 0.7738 | +0x30 `+0x2d fstp qword ptr [esp + 0x3c] [dd 5c 24 3c]` → `+0x2d fstp qword ptr [esp + 0x2c] [dd 5c 24 2c]` | alternate |
| `0xb83b8` | `euler_to_matrix_zxy` | [3d/math3d.c](3d/math3d.c) | 254/252 | 0.4509 | +0x3 `+0x1 sub esp, 0x48 [83 ec 48]` → `+0x1 sub esp, 0x40 [83 ec 40]` | alternate |
| `0xb8f30` | `rotate_axis` | [3d/math3d.c](3d/math3d.c) | 761/712 | 0.3514 | +0x4 `+0x2 sub esp, 0x74 [83 ec 74]` → `+0x2 sub esp, 0x58 [83 ec 58]` | alternate |
| `0xb9504` | `viewport_update` | [3d/camera.c](3d/camera.c) | 358/356 | 0.3438 | +0x8 `+0x7 mov edx, dword ptr [0] [8b 15 00 00 00 00]` → `+0x7 mov edi, dword ptr [0] [8b 3d 00 00 00 00]` | alternate |
| `0xb97dc` | `viewport_get` | [3d/camera.c](3d/camera.c) | 129/128 | 0.9157 | +0x9 `+0x9 fild dword ptr [0] [db 05 00 00 00 00]` → `+0x9 fld1 [d9 e8]` | alternate |
| `0xb992c` | `viewport_set_rect` | [3d/camera.c](3d/camera.c) | 136/132 | 0.1957 | +0x3 `+0x3 push ebp [55]` → `+0x3 mov ecx, dword ptr [esp + 0x10] [8b 4c 24 10]` | alternate |
| `0xb99b4` | `camera_set_fov` | [3d/camera.c](3d/camera.c) | 448/448 | 0.9115 | +0x21 `+0x1e mov dword ptr [esp + 0x14], eax [89 44 24 14]` → `+0x1e mov dword ptr [esp + 0x18], eax [89 44 24 18]` | alternate |
| `0xb9c28` | `texture_load` | [3d/load3d.c](3d/load3d.c) | 415/420 | 0.9559 | +0x2 `+0x2 sub esp, 0x70 [83 ec 70]` → `+0x2 push edi [57]` | alternate |
| `0xba070` | `lib3d_ba070` | [3d/lib3d_exact_opt.cpp](3d/lib3d_exact_opt.cpp) | 37/40 | 0.7500 | +0x20 `+0x20 jmp 0x25 [e9 00 00 00 00]` → `+0x20 mov dword ptr [0], edx [89 15 00 00 00 00]` | alternate |
| `0xba220` | `object_list_load` | [3d/load3d.c](3d/load3d.c) | 450/448 | 0.9213 | +0x104 `+0x103 mov edi, eax [89 c7]` → `+0x103 mov ebp, eax [89 c5]` | alternate |
| `0xba4a4` | `model_load` | [3d/load3d.c](3d/load3d.c) | 1223/1220 | 0.8254 | +0xb `+0xa mov ebp, dword ptr [esp + 0xc0] [8b ac 24 c0 00 00 00]` → `+0xa mov edi, dword ptr [esp + 0xc0] [8b bc 24 c0 00 00 00]` | alternate |
| `0xbaacc` | `material_load` | [3d/load3d.c](3d/load3d.c) | 742/744 | 0.9928 | +0x2a0 `+0x29f jle 0x2db [7e 3a]` → `+0x29f jle 0x2dd [7e 3c]` | alternate |
| `0xbb24c` | `model_material_set_texture` | [3d/load3d.c](3d/load3d.c) | 107/107 | 0.8605 | +0x24 `+0x24 je 0x62 [74 3c]` → `+0x24 jne 0x2f [75 09]` | alternate |
| `0xbb498` | `lib3d_bb498` | [3d/lib3d_near_opt.cpp](3d/lib3d_near_opt.cpp) | 50/50 | 0.8182 | +0x13 `+0x12 cmp edx, eax [39 c2]` → `+0x12 cmp eax, edx [39 d0]` | alternate |
| `0xbb504` | `object_draw` | [3d/load3d.c](3d/load3d.c) | 308/308 | 0.9368 | +0xdb `+0xda mov ebp, dword ptr [ebx + 8] [8b 6b 08]` → `+0xda mov eax, dword ptr [ebx + 8] [8b 43 08]` | alternate |
| `0xbbbe8` | `part_draw` | [3d/load3d.c](3d/load3d.c) | 3307/3307 | 0.8785 | +0x7b `+0x79 movsx edx, dx [0f bf d2]` → `+0x79 movsx esi, dx [0f bf f2]` | alternate |
| `0xbc8e8` | `poly_flush` | [3d/load3d.c](3d/load3d.c) | 743/743 | 0.9309 | +0xf6 `+0xf3 mov dword ptr [esp + 8], edi [89 7c 24 08]` → `+0xf3 mov dword ptr [esp + 4], edi [89 7c 24 04]` | alternate |
| `0xbcd70` | `lib3d_fill_polygon_depth` | [3d/render.c](3d/render.c) | 325/324 | 0.9231 | +0x24 `+0x22 je 0x13e [0f 84 16 01 00 00]` → `+0x22 je 0x13a [0f 84 12 01 00 00]` | alternate |
| `0xbceb8` | `lib3d_fill_polygon` | [3d/render.c](3d/render.c) | 269/269 | 0.9595 | +0xc4 `+0xc3 mov edi, dword ptr [0] [8b 3d 00 00 00 00]` → `+0xc3 mov ecx, dword ptr [0] [8b 0d 00 00 00 00]` | alternate |
| `0xbcfc8` | `tri_setup` | [3d/render.c](3d/render.c) | 309/309 | 0.1888 | +0x5 `+0x4 mov edx, dword ptr [0] [8b 15 00 00 00 00]` → `+0x4 mov ebx, dword ptr [0] [8b 1d 00 00 00 00]` | alternate |
| `0xbd12c` | `lib3d_bd12c` | [3d/lib3d_near_opt.cpp](3d/lib3d_near_opt.cpp) | 171/173 | 0.9053 | +0x6 `+0x6 mov edx, eax [89 c2]` → `+0x6 mov ebx, dword ptr [0] [8b 1d 00 00 00 00]` | alternate |
| `0xbd58c` | `tri_grad_uv` | [3d/render.c](3d/render.c) | 602/620 | 0.6624 | +0x6 `+0x4 sub esp, 0xc [83 ec 0c]` → `+0x4 sub esp, 0x10 [83 ec 10]` | alternate |
| `0xbdac4` | `light_colour` | [3d/light.c](3d/light.c) | 266/268 | 0.9186 | +0x2 `+0x2 sub esp, 0x14 [83 ec 14]` → `+0x2 push edi [57]` | alternate |
| `0xbdc60` | `screen_double` | [3d/raster.c](3d/raster.c) | 401/472 | 0.7082 | +0x6 `+0x4 sub esp, 0x10 [83 ec 10]` → `+0x4 sub esp, 0x18 [83 ec 18]` | alternate |
| `0xbe820` | `lib3d_be820` | [3d/lib3d_exact_opt.cpp](3d/lib3d_exact_opt.cpp) | 12/12 | 0.7500 | +0xb `+0xb ret [c3]` → `+0xb nop [90]` | alternate |
| `0xbe9ec` | `lib3d_be9ec` | [3d/lib3d_exact_opt.cpp](3d/lib3d_exact_opt.cpp) | 1/4 | 0.6667 | +0x1 `end of span` → `+0x1 lea eax, [eax] [8d 40 00]` | alternate |

</details>

#### Supplemental unindexed comparisons

<details>
<summary>82 differences in symbol-mapped unindexed builds</summary>

| VA | Function | Source | Original/compiled | Similarity | First change, original bytes → compiled bytes |
|---|---|---|---|---|---|
| `0x16894` | `resource_size_unused` | [platform/dos/fvfaudio_exact.cpp](platform/dos/fvfaudio_exact.cpp) | 48/29 | 0.7179 | +0x1d `00 00 00 00 00 00 00 00` → `end` |
| `0x3327b` | `awayteam_3327b` | [objects/awayteam_near_opt.cpp](objects/awayteam_near_opt.cpp) | 55/408 | 0.0241 | +0x0 `83 7d f8 00 0f 8e ed 00` → `53 56 57 55 83 ec 18 8b` |
| `0x3366a` | `awayteam_3366a` | [objects/awayteam_near_opt.cpp](objects/awayteam_near_opt.cpp) | 55/636 | 0.0264 | +0x0 `8b 45 f8 8b 5d f4 8b 75` → `56 55 83 ec 04 8b 73 f4` |
| `0x34ecf` | `line_draw_solid` | [objects/awayteam_near_opt.cpp](objects/awayteam_near_opt.cpp) | 37/10 | 0.0000 | +0x0 `55 53 56 57 66 8c da 66` → `a2 00 00 00 00 e9 00 00` |
| `0x9c05f` | `converse_load_situation` | [newobj/converse_near.cpp](newobj/converse_near.cpp) | 2462/2473 | 0.4663 | +0x8 `60 01 00 00 c7 45 f0 00` → `78 01 00 00 c7 45 a8 00` |
| `0x9c9fd` | `converse_free_situation` | [newobj/converse_near.cpp](newobj/converse_near.cpp) | 695/735 | 0.7619 | +0x8 `34 00 00 00 8b 45 14 8b` → `30 00 00 00 8b 45 14 8b` |
| `0x9ccb4` | `converse_open_situation` | [newobj/converse_near.cpp](newobj/converse_near.cpp) | 194/201 | 0.7826 | +0x8 `0c 00 00 00 c7 45 fc 00` → `10 00 00 00 c7 45 fc 00` |
| `0x9cd76` | `converse_apply_change_act` | [newobj/converse_near.cpp](newobj/converse_near.cpp) | 238/238 | 0.9778 | +0x93 `00 7d 20 8b 45 20 50 8b` → `ff 7f 20 8b 45 20 50 8b` |
| `0x9ce64` | `converse_replay_close` | [newobj/converse_near.cpp](newobj/converse_near.cpp) | 240/232 | 0.9343 | +0x8 `10 00 00 00 83 3d 00 00` → `0c 00 00 00 83 3d 00 00` |
| `0x9cf54` | `converse_replay_begin` | [newobj/converse_near.cpp](newobj/converse_near.cpp) | 94/84 | 0.8846 | +0xc `c7 05 00 00 00 00 00 00` → `c6 05 00 00 00 00 00 c7` |
| `0x9cfb2` | `converse_replay_add_line` | [newobj/converse_near.cpp](newobj/converse_near.cpp) | 330/325 | 0.8889 | +0x15 `2a 01 00 00 8b 45 14 83` → `25 01 00 00 8b 45 18 50` |
| `0x9d0fc` | `converse_run` | [newobj/converse_near.cpp](newobj/converse_near.cpp) | 884/875 | 0.7909 | +0x8 `14 00 00 00 c7 45 fc 01` → `18 00 00 00 c7 45 fc 01` |
| `0x9d4bc` | `converse_replay_last_voices` | [newobj/converse_near.cpp](newobj/converse_near.cpp) | 192/199 | 0.8226 | +0x8 `08 00 00 00 c7 45 f8 02` → `0c 00 00 00 c7 45 f8 02` |
| `0x9d57c` | `converse_copy_response_text` | [newobj/converse_near.cpp](newobj/converse_near.cpp) | 122/120 | 0.8454 | +0x8 `08 00 00 00 c7 45 fc 00` → `04 00 00 00 8b 45 14 50` |
| `0x9d5f6` | `converse_run_chorus` | [newobj/converse_near.cpp](newobj/converse_near.cpp) | 921/944 | 0.5499 | +0x8 `10 01 00 00 c7 45 f8 00` → `20 01 00 00 c7 45 dc 00` |
| `0x9d98f` | `saveio_conversations` | [newobj/converse_near.cpp](newobj/converse_near.cpp) | 1686/1685 | 0.8703 | +0x8 `1c 00 00 00 83 7d 18 00` → `24 00 00 00 83 7d 18 00` |
| `0x9e025` | `saveio_globals` | [newobj/converse_near.cpp](newobj/converse_near.cpp) | 610/626 | 0.9206 | +0x8 `0c 00 00 00 83 7d 18 00` → `10 00 00 00 83 7d 18 00` |
| `0xa0c14` | `load_world` | [newobj/screen_near.cpp](newobj/screen_near.cpp) | 400/397 | 0.9668 | +0x71 `2e a1 00 00 00 00 c7 40` → `29 a1 00 00 00 00 c7 40` |
| `0xa0da4` | `screen_load_world_tables` | [newobj/screen_near.cpp](newobj/screen_near.cpp) | 1526/1484 | 0.7717 | +0x8 `44 01 00 00 c7 45 f8 00` → `54 01 00 00 c7 45 f8 00` |
| `0xa139a` | `load_screen` | [newobj/screen_near.cpp](newobj/screen_near.cpp) | 1465/1603 | 0.8351 | +0x8 `44 00 00 00 c7 45 f8 00` → `50 00 00 00 c7 45 f0 00` |
| `0xa1953` | `screen_build_object_list` | [newobj/screen_near.cpp](newobj/screen_near.cpp) | 758/805 | 0.9076 | +0x8 `20 00 00 00 c7 45 f4 00` → `30 00 00 00 c7 45 f4 00` |
| `0xa1c49` | `screen_place_away_team` | [newobj/screen_near.cpp](newobj/screen_near.cpp) | 1577/1646 | 0.8581 | +0x8 `4c 00 00 00 b8 04 00 00` → `64 00 00 00 b8 04 00 00` |
| `0xa2272` | `screen_free_sprites` | [newobj/screen_near.cpp](newobj/screen_near.cpp) | 238/222 | 0.7704 | +0x8 `18 00 00 00 8b 45 14 89` → `08 00 00 00 eb 09 8b 45` |
| `0xa2360` | `screen_load_expected_objects` | [newobj/screen_near.cpp](newobj/screen_near.cpp) | 302/341 | 0.8990 | +0x8 `10 00 00 00 c7 45 f4 00` → `14 00 00 00 c7 45 fc 00` |
| `0xa28e6` | `result_alter` | [newobj/result_near.cpp](newobj/result_near.cpp) | 2532/2397 | 0.8264 | +0x8 `60 00 00 00 c7 45 fc 00` → `6c 00 00 00 c7 45 fc 00` |
| `0xa32ca` | `result_reaction` | [newobj/result_near.cpp](newobj/result_near.cpp) | 3371/3991 | 0.5530 | +0x8 `84 00 00 00 c7 45 e8 00` → `d0 00 00 00 c7 45 b0 00` |
| `0xa3ff5` | `result_command` | [newobj/result_near.cpp](newobj/result_near.cpp) | 247/253 | 0.9767 | +0x8 `0c 00 00 00 c7 45 f8 00` → `10 00 00 00 c7 45 f8 00` |
| `0xa40ec` | `result_screen` | [newobj/result_near.cpp](newobj/result_near.cpp) | 1284/1288 | 0.7766 | +0x8 `58 00 00 00 8b 45 18 8b` → `7c 00 00 00 8b 45 18 8b` |
| `0xa45f0` | `result_path` | [newobj/result_near.cpp](newobj/result_near.cpp) | 299/304 | 0.9612 | +0x8 `0c 00 00 00 8b 45 18 8b` → `10 00 00 00 8b 45 18 8b` |
| `0xa471b` | `result_general` | [newobj/result_near.cpp](newobj/result_near.cpp) | 672/680 | 0.8526 | +0x8 `14 00 00 00 8b 45 18 8b` → `20 00 00 00 8b 45 18 8b` |
| `0xa49bb` | `result_beamdown` | [newobj/result_near.cpp](newobj/result_near.cpp) | 203/212 | 0.9375 | +0x8 `04 00 00 00 8b 45 18 8b` → `08 00 00 00 8b 45 18 8b` |
| `0xa4a86` | `result_trigger` | [newobj/result_near.cpp](newobj/result_near.cpp) | 201/207 | 0.8824 | +0x8 `08 00 00 00 8b 45 18 8b` → `0c 00 00 00 8b 45 18 8b` |
| `0xa4b4f` | `result_communicate` | [newobj/result_near.cpp](newobj/result_near.cpp) | 389/405 | 0.9633 | +0x8 `14 00 00 00 8b 45 18 8b` → `1c 00 00 00 8b 45 18 8b` |
| `0xa4cd4` | `result_conversation` | [newobj/result_near.cpp](newobj/result_near.cpp) | 189/193 | 0.9496 | +0x8 `08 00 00 00 8b 45 18 8b` → `0c 00 00 00 8b 45 18 8b` |
| `0xa4d91` | `result_choice` | [newobj/result_near.cpp](newobj/result_near.cpp) | 407/424 | 0.9037 | +0x8 `30 00 00 00 c7 45 e4 00` → `38 00 00 00 c7 45 e4 00` |
| `0xa4f28` | `result_ship` | [newobj/result_near.cpp](newobj/result_near.cpp) | 192/185 | 0.8333 | +0x31 `8b 40 14 89 45 fc eb 46` → `83 78 14 00 75 34 8b 45` |
| `0xa4fe8` | `result_game` | [newobj/result_near.cpp](newobj/result_near.cpp) | 95/101 | 0.9444 | +0x8 `04 00 00 00 8b 45 18 8b` → `08 00 00 00 8b 45 18 8b` |
| `0xa5047` | `result_planet` | [newobj/result_near.cpp](newobj/result_near.cpp) | 95/101 | 0.9444 | +0x8 `04 00 00 00 8b 45 18 8b` → `08 00 00 00 8b 45 18 8b` |
| `0xa5193` | `result_alter_get_object` | [newobj/result_near.cpp](newobj/result_near.cpp) | 162/170 | 0.9541 | +0xf `f6 40 04 40 0f 85 84 00` → `8a 40 04 24 40 25 ff 00` |
| `0xa52f8` | `result_move_object` | [newobj/result_near.cpp](newobj/result_near.cpp) | 285/366 | 0.8079 | +0x8 `04 00 00 00 8b 45 14 83` → `10 00 00 00 8b 45 14 8a` |
| `0xa5415` | `result_reaction_beam` | [newobj/result_near.cpp](newobj/result_near.cpp) | 305/413 | 0.7965 | +0x8 `00 00 00 00 8b 45 14 83` → `10 00 00 00 8b 45 14 8a` |
| `0xa557d` | `result_alter_deactivate` | [newobj/result_near.cpp](newobj/result_near.cpp) | 294/286 | 0.9195 | +0xf `f6 40 04 40 74 06 c6 45` → `8a 40 04 88 45 fc 8b 45` |
| `0xa570c` | `result_alter_stun` | [newobj/result_near.cpp](newobj/result_near.cpp) | 161/163 | 0.9720 | +0x13 `52 8b 45 14 50 a1 00 00` → `54 8b 45 14 50 a1 00 00` |
| `0xa57ad` | `result_alter_unstun` | [newobj/result_near.cpp](newobj/result_near.cpp) | 214/216 | 0.9787 | +0x5f `3e 8b 45 14 50 a1 00 00` → `1b 8b 45 14 50 a1 00 00` |
| `0xa5883` | `result_queue_beam` | [newobj/result_near.cpp](newobj/result_near.cpp) | 95/74 | 0.8276 | +0x2f `66 83 7d 18 00 75 10 b8` → `0f bf 45 18 85 c0 75 0e` |
| `0xa58e2` | `result_within_distance` | [newobj/result_near.cpp](newobj/result_near.cpp) | 87/89 | 0.4412 | +0x8 `10 00 00 00 8b 45 14 0f` → `08 00 00 00 8b 55 1c 2b` |
| `0xa5939` | `result_check_condition` | [newobj/result_near.cpp](newobj/result_near.cpp) | 2515/2564 | 0.7374 | +0x8 `68 00 00 00 c7 45 ec 00` → `70 00 00 00 c7 45 ec 00` |
| `0xa64e4` | `trigger_tick` | [newobj/trigger_near.cpp](newobj/trigger_near.cpp) | 344/334 | 0.8700 | +0x8 `14 00 00 00 83 3d 00 00` → `1c 00 00 00 83 3d 00 00` |
| `0xa663c` | `trigger_test_proximity` | [newobj/trigger_near.cpp](newobj/trigger_near.cpp) | 455/452 | 0.7124 | +0x8 `28 00 00 00 c7 45 e4 00` → `2c 00 00 00 c7 45 e4 00` |
| `0xa6803` | `trigger_test_never` | [newobj/trigger_near.cpp](newobj/trigger_near.cpp) | 130/127 | 0.8222 | +0x1b `06 c6 45 fc 00 eb 56 8b` → `09 c7 45 14 ff ff ff ff` |
| `0xa6885` | `trigger_find_by_id` | [newobj/trigger_near.cpp](newobj/trigger_near.cpp) | 82/76 | 0.5625 | +0x8 `0c 00 00 00 a1 00 00 00` → `08 00 00 00 a1 00 00 00` |
| `0xa68f1` | `trigger_test_timer` | [newobj/trigger_near.cpp](newobj/trigger_near.cpp) | 129/144 | 0.7234 | +0x8 `08 00 00 00 a1 00 00 00` → `0c 00 00 00 a1 00 00 00` |
| `0xa6972` | `trigger_load_dat` | [newobj/trigger_near.cpp](newobj/trigger_near.cpp) | 183/176 | 0.9355 | +0x2a `a1 00 00 00 00 8b 55 fc` → `8b 45 fc 03 05 00 00 00` |
| `0xa6acf` | `trigger_load_saved` | [newobj/trigger_near.cpp](newobj/trigger_near.cpp) | 1140/1074 | 0.8354 | +0x20 `f8 50 e8 00 00 00 00 83` → `d8 50 e8 00 00 00 00 83` |
| `0xa6f43` | `trigger_write_static` | [newobj/trigger_near.cpp](newobj/trigger_near.cpp) | 471/452 | 0.9000 | +0x10 `0f 85 7e 00 00 00 68 35` → `75 72 68 14 02 10 00 68` |
| `0xa711a` | `trigger_write_dynamic` | [newobj/trigger_near.cpp](newobj/trigger_near.cpp) | 653/625 | 0.9526 | +0x10 `0f 85 7e 00 00 00 68 64` → `75 72 68 20 03 10 00 68` |
| `0xa73a7` | `trigger_create_dynamic` | [newobj/trigger_near.cpp](newobj/trigger_near.cpp) | 278/225 | 0.8047 | +0x1f `ad 02 00 00 b8 00 00 00` → `56 04 10 00 8b 45 18 83` |
| `0xa74bd` | `trigger_remove_dynamic` | [newobj/trigger_near.cpp](newobj/trigger_near.cpp) | 78/72 | 0.9286 | +0xf `8a 40 04 25 ff 00 00 00` → `80 78 04 00 74 2e 8b 45` |
| `0xa7573` | `trigger_free_all` | [newobj/trigger_near.cpp](newobj/trigger_near.cpp) | 158/153 | 0.9348 | +0x15 `7e 00 00 00 a1 00 00 00` → `79 00 00 00 a1 00 00 00` |
| `0xa7611` | `trigger_resume_after_pause` | [newobj/trigger_near.cpp](newobj/trigger_near.cpp) | 184/186 | 0.6777 | +0xc `8a 45 14 3a 05 00 00 00` → `0f be 55 14 31 c0 a0 00` |
| `0xa7748` | `object_alert_add` | [newobj/object_near.cpp](newobj/object_near.cpp) | 108/96 | 0.8919 | +0xd `bb 00 00 00 b8 00 00 00` → `fd 04 10 00 6a 0c e8 00` |
| `0xa77b4` | `object_alert_free` | [newobj/object_near.cpp](newobj/object_near.cpp) | 89/83 | 0.9706 | +0x24 `2d 8b 45 f8 8b 00 89 45` → `27 8b 45 f8 8b 00 8b 40` |
| `0xa780d` | `object_test_flags` | [newobj/object_near.cpp](newobj/object_near.cpp) | 152/176 | 0.7414 | +0x8 `14 00 00 00 c6 45 f8 00` → `1c 00 00 00 8b 45 14 50` |
| `0xa78a5` | `object_who_can` | [newobj/object_near.cpp](newobj/object_near.cpp) | 406/205 | 0.5731 | +0x8 `14 00 00 00 c7 45 fc 00` → `18 00 00 00 c7 45 fc 00` |
| `0xa7be9` | `object_timer_tick` | [newobj/object_near.cpp](newobj/object_near.cpp) | 196/190 | 0.8814 | +0x1a `9f 00 00 00 c7 45 fc 00` → `99 00 00 00 c7 45 fc 00` |
| `0xa7cad` | `object_move_in_galaxy` | [newobj/object_near.cpp](newobj/object_near.cpp) | 511/618 | 0.5805 | +0x8 `38 00 00 00 83 3d 00 00` → `24 00 00 00 83 3d 00 00` |
| `0xa7eac` | `object_rebuild_presence` | [newobj/object_near.cpp](newobj/object_near.cpp) | 2848/3772 | 0.7295 | +0x8 `68 00 00 00 8b 45 14 8b` → `c8 00 00 00 8b 45 14 8b` |
| `0xa89dd` | `object_create` | [newobj/object_near.cpp](newobj/object_near.cpp) | 157/145 | 0.9000 | +0x3d `f8 00 00 00 00 eb 4f 68` → `fc 00 00 00 00 eb 3d 68` |
| `0xa9143` | `object_any_has_flags` | [newobj/object_near.cpp](newobj/object_near.cpp) | 93/81 | 0.7941 | +0x8 `0c 00 00 00 83 3d 00 00` → `10 00 00 00 83 3d 00 00` |
| `0xa91a0` | `object_debug_message` | [newobj/object_near.cpp](newobj/object_near.cpp) | 59/55 | 0.9565 | +0x14 `14 8b 45 14 50 b8 00 00` → `1d 8b 45 14 50 b8 00 00` |
| `0xa91db` | `object_find_action_square` | [newobj/object_near.cpp](newobj/object_near.cpp) | 92/86 | 0.6061 | +0x8 `0c 00 00 00 a1 00 00 00` → `10 00 00 00 a1 00 00 00` |
| `0xa9237` | `object_walk_done` | [newobj/object_near.cpp](newobj/object_near.cpp) | 183/172 | 0.7619 | +0x8 `08 00 00 00 8b 45 14 89` → `04 00 00 00 6a 4e 8b 45` |
| `0xa92ee` | `object_perform_action` | [newobj/object_near.cpp](newobj/object_near.cpp) | 4514/4552 | 0.6865 | +0x8 `c0 00 00 00 c7 45 fc 00` → `f8 00 00 00 c7 45 e0 00` |
| `0xaa4bf` | `object_queue_op` | [newobj/object_near.cpp](newobj/object_near.cpp) | 1083/1207 | 0.7156 | +0x8 `20 00 00 00 c7 45 ec 00` → `38 00 00 00 c7 45 d8 00` |
| `0xaa8fa` | `object_queue_delayed` | [newobj/object_near.cpp](newobj/object_near.cpp) | 418/463 | 0.8897 | +0x8 `0c 00 00 00 c7 45 f8 00` → `18 00 00 00 c7 45 f8 00` |
| `0xaaa9c` | `vmstate_create` | [newobj/object_near.cpp](newobj/object_near.cpp) | 861/849 | 0.9742 | +0xd `72 07 00 00 b8 00 00 00` → `2d 0c 10 00 68 ec 00 00` |
| `0xaaf8e` | `object_talk_fallback` | [newobj/object_near.cpp](newobj/object_near.cpp) | 363/360 | 0.7196 | +0x8 `20 01 00 00 c7 45 fc 00` → `24 01 00 00 c7 45 f4 00` |
| `0xab0f9` | `object_first_crew` | [newobj/object_near.cpp](newobj/object_near.cpp) | 141/195 | 0.5763 | +0x8 `0c 00 00 00 c7 45 f8 00` → `18 00 00 00 c7 45 f8 00` |
| `0xab1b7` | `object_has_flags` | [newobj/object_near.cpp](newobj/object_near.cpp) | 64/70 | 0.6667 | +0x1a `f4 8b 45 f4 8b 40 04 85` → `f8 8b 45 18 8b 55 f8 85` |
| `0xab260` | `object_crew_hit_effect` | [newobj/object_near.cpp](newobj/object_near.cpp) | 297/296 | 0.9315 | +0x48 `26 8b 45 fc 8b 18 c1 fb` → `44 8b 45 fc 8b 18 c1 fb` |
| `0xab389` | `object_phaser_hit` | [newobj/object_near.cpp](newobj/object_near.cpp) | 469/507 | 0.8718 | +0x8 `18 00 00 00 83 7d 14 00` → `24 00 00 00 83 7d 14 00` |
| `0xab55e` | `object_fire_phaser` | [newobj/object_near.cpp](newobj/object_near.cpp) | 1816/2095 | 0.6881 | +0x8 `70 00 00 00 8d 45 dc 50` → `98 00 00 00 8d 45 dc 50` |

</details>

<details>
<summary>30 unindexed emitted names with ambiguous or unknown addresses</summary>

| Source | Emitted name | Candidate VA or evidence |
|---|---|---|
| [astro/astro_near_opt.cpp](astro/astro_near_opt.cpp) | `astro_508ec` | Original type data at 0x508ec |
| [bridge/energize.cpp](bridge/energize.cpp) | `drawEffect` | No unique catalog symbol |
| [bridge/energize.cpp](bridge/energize.cpp) | `prepareDraw` | No unique catalog symbol |
| [bridge/energize.cpp](bridge/energize.cpp) | `pumpEffect` | No unique catalog symbol |
| [bridge/energize.cpp](bridge/energize.cpp) | `spriteInt` | No unique catalog symbol |
| [bridge/energize.cpp](bridge/energize.cpp) | `spriteShort` | No unique catalog symbol |
| [bridge/energize.cpp](bridge/energize.cpp) | `spriteStatus` | No unique catalog symbol |
| [bridge/sensor.cpp](bridge/sensor.cpp) | `free_travel_entry` | No unique catalog symbol |
| [lib/sounds_opt.cpp](lib/sounds_opt.cpp) | `driverSampleAt` | No unique catalog symbol |
| [lib/sounds_opt.cpp](lib/sounds_opt.cpp) | `releaseSlot` | No unique catalog symbol |
| [newobj/converse_near.cpp](newobj/converse_near.cpp) | `converse_invalid_escape_code` | No unique catalog symbol |
| [objects/awayteam_near_opt.cpp](objects/awayteam_near_opt.cpp) | `caseD_0` | 0x332b2,0x336a1 |
| [objects/awayteam_near_opt.cpp](objects/awayteam_near_opt.cpp) | `caseD_4` | 0x332d4,0x336c2 |
| [objects/awayteam_near_opt.cpp](objects/awayteam_near_opt.cpp) | `caseD_8` | 0x332e7,0x336e9 |
| [objects/awayteam_near_opt.cpp](objects/awayteam_near_opt.cpp) | `caseD_c` | 0x33344,0x33718 |
| [objects/regions.cpp](objects/regions.cpp) | `free_region_flags` | No unique catalog symbol |
| [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | `allocateDosMemory` | No unique catalog symbol |
| [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | `disableLiteModes` | No unique catalog symbol |
| [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | `displayBanner` | No unique catalog symbol |
| [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | `driverWord` | No unique catalog symbol |
| [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | `fatalNoVbe` | No unique catalog symbol |
| [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | `getInt10Vector` | No unique catalog symbol |
| [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | `installedUniVbe` | No unique catalog symbol |
| [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | `readVbeInfo` | No unique catalog symbol |
| [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | `realPointer` | No unique catalog symbol |
| [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | `setDacWidth` | No unique catalog symbol |
| [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | `setInt10Vector` | No unique catalog symbol |
| [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | `simulateInterrupt` | No unique catalog symbol |
| [platform/dos/uvbelib.cpp](platform/dos/uvbelib.cpp) | `vbeVersion` | No unique catalog symbol |
| [space/exit.cpp](space/exit.cpp) | `free_exit_record` | No unique catalog symbol |

</details>

<details>
<summary>15 compiled translation units outside the three indexes</summary>

| Source | Bytes in parsed code sections | Public/COMDAT records |
|---|---|---|
| [astro/astro_near_opt.cpp](astro/astro_near_opt.cpp) | 91 | 1 |
| [engineer/mech_exact.cpp](engineer/mech_exact.cpp) | 253 | 2 |
| [newobj/converse_exact.cpp](newobj/converse_exact.cpp) | 76 | 1 |
| [newobj/converse_near.cpp](newobj/converse_near.cpp) | 13,980 | 14 |
| [newobj/object_exact.cpp](newobj/object_exact.cpp) | 564 | 6 |
| [newobj/object_near.cpp](newobj/object_near.cpp) | 16,273 | 22 |
| [newobj/result_exact.cpp](newobj/result_exact.cpp) | 592 | 6 |
| [newobj/result_near.cpp](newobj/result_near.cpp) | 15,082 | 23 |
| [newobj/screen_exact.cpp](newobj/screen_exact.cpp) | 569 | 1 |
| [newobj/screen_near.cpp](newobj/screen_near.cpp) | 6,498 | 7 |
| [newobj/trigger_exact.cpp](newobj/trigger_exact.cpp) | 296 | 3 |
| [newobj/trigger_near.cpp](newobj/trigger_near.cpp) | 4,096 | 13 |
| [objects/awayteam_exact_opt.cpp](objects/awayteam_exact_opt.cpp) | 0 | 0 |
| [objects/awayteam_near_opt.cpp](objects/awayteam_near_opt.cpp) | 1,266 | 7 |
| [platform/dos/fvfaudio_exact.cpp](platform/dos/fvfaudio_exact.cpp) | 29 | 1 |

</details>

The OMF segment search found unique relocated-byte matches for the full emitted `mech_exact.cpp`, `converse_exact.cpp` and `screen_exact.cpp` code sections at `0x6b8c6`, `0x9d470` and `0xa248e`, respectively. Astro emits a 45-byte `ScreenPoint` array-allocation COMDAT with a unique byte match at `0x50900`. The existing library matcher also finds the shared 29-byte COMDAT signature at `0x2619f`. Name-based coverage does not assign a new original address to an emitted helper solely from its size or name.

### Original code object gap ledger

The ledger subtracts every nonzero catalog span and both fully matched assembly intervals from the complete original LE code object. It includes every residual interval. A padding-only interval consists entirely of zeros, `int3`, `nop`, or common Watcom alignment NOPs with no LE relocation. All other rows show the original first bytes and cross-reference evidence. Some are mixed code/data or contain jump tables. The missing-function totals use the catalogued routines, with confirmed uncatalogued code reported separately.

| Scope | Padding-only spans / bytes | Other spans / bytes |
|---|---|---|
| Game | 156 / 337 | 83 / 6,884 |
| Library | 309 / 752 | 134 / 18,320 |

#### Binary Ninja gap review

The MCP's active `build/re/flat.elf` x86 view matches the relocated original byte for byte within both LE object extents. I checked the original bytes and LE fixups alongside Binary Ninja's function list, block ranges, disassembly and cross-references. The ELF embeds function symbols and uses synthetic segment boundaries, so a function record is evidence to review rather than proof of a new entry.

Seven Binary Ninja function starts fall in game-band gaps. Five correspond to the lead-in trap and jump, the six-byte stub at `0x276e4`, and the two bodies at `0x2772c` and `0x278cc`. The two remaining starts, `0x62937` and `0x6a86f`, decode a repeated numeric data pattern. The alleged call into the first block is at `0x5fa0a`. The original `call` displacement actually targets `0x62b7c`. These two blocks stay in the data/gap ledger. Binary Ninja also found no outside references to the three list omissions or `0x2ec53`. At `0x2772c`, the apparent debug-menu references at `0x2bc1f` and `0x2bc24` load and pass `0x2774c`, the one-byte debug entry.

In the library band, Binary Ninja reports 705 starts in the existing gaps. All 705 start inside copied ranges, and 703 of their reported spans are covered in full by the copy map. The two remaining reported spans cross single-byte copy seams at the compiled entries `0xb8f30` and `0xb9b80`. Those overlaps do not establish separate routine boundaries. The repeated interrupt tables alone account for 510 reported starts, predominantly at terminal `ret` instructions. The byte-checked slot boundaries are below. Catalog and match totals elsewhere in this report still use the original function catalog and its overrides.

| Original range | Bytes | Binary Ninja and byte evidence |
|---|---:|---|
| `0xb4f6c–0xb5167` | 507 | Five uncatalogued helper boundaries at `0xb4f6c`, `0xb4f93`, `0xb5016`, `0xb507d` and `0xb5100`. The code indexes HMI SOS tables and accesses far data through `gs`. `ORIGLb4f5b` covers the whole range. |
| `0xb51ca–0xb5231` and `0xb52b4–0xb5577` | 810 | Additional SOS gaps. Binary Ninja reports one entry in the first range and seven in the second. They sit between public sample-control functions. `ORIGLb4f5b` covers both. |
| `0xc291b–0xc2d18` | 1,021 | A leading alignment NOP, then 255 indexed interrupts. The first instruction of each slot is at `0xc291c + 4 × (vector − 1)` for vectors 1 through 255. Each executes `int imm8; ret`. One NOP separates neighboring slots. |
| `0xc75bb–0xc78b8` | 765 | 255 three-byte slots at `0xc75bb + 3 × (vector − 1)`. Each is `int imm8; ret`, with the vector 3 slot using `int3; nop; ret`. Both interrupt tables are fully copied by `ORIGLbe9ed`. |

#### Game ranges with non-padding bytes

<details>
<summary>83 intervals</summary>

| Original range | Bytes | Bytes copied | Original prefix | LE references into / fixup sites within |
|---|---|---|---|---|
| `0x10000–0x10003` | 3 | 0 | `cc eb fd` | 0 / 0 |
| `0x12489–0x124b8` | 47 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff 07 00 00` | 0 / 0 |
| `0x12e54–0x12e60` | 12 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x12e7d–0x12e8c` | 15 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x138ba–0x13ab4` | 506 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff 9c 00 00 00` | 0 / 0 |
| `0x1425a–0x142a8` | 78 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff 10 00 04 00` | 0 / 0 |
| `0x147d7–0x14804` | 45 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02 00 04` | 0 / 0 |
| `0x16882–0x16894` | 18 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff 0a 00 00 00` | 0 / 0 |
| `0x1a7fc–0x1a808` | 12 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x20c75–0x20cde` | 105 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02` | 0 / 0 |
| `0x21c10–0x21c24` | 20 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff 00 00 00 00 ff ff` | 0 / 0 |
| `0x275c1–0x275d0` | 15 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x2765e–0x2766c` | 14 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x276ca–0x276ec` | 34 | 34 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff 00 00 00 00` | 0 / 0 |
| `0x27729–0x2774c` | 35 | 0 | `8d 40 00 8b 54 24 04 a1 4c fa 20 00 85 c0 75 08 eb 12` | 0 / 0x27731 |
| `0x2774d–0x27754` | 7 | 0 | `b8 ff ff ff ff c3 90` | 0 / 0 |
| `0x278ca–0x279a4` | 218 | 0 | `8b c0 53 56 57 55 8b 74 24 14 8b 5c 24 18 8d 53 34 8b` | 0 / 0x27903, 0x2791c, 0x27937, 0x27942, 0x2796b, 0x2798e |
| `0x27e9e–0x27eac` | 14 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x28268–0x28274` | 12 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x28826–0x28834` | 14 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x2adf0–0x2adfc` | 12 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x2b9d6–0x2b9e4` | 14 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x31137–0x31144` | 13 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x3cbf6–0x3cc3c` | 70 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff 07 00 00 00` | 0 / 0 |
| `0x3d371–0x3d380` | 15 | 15 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x3dc82–0x3dc90` | 14 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x4014d–0x4015c` | 15 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x418c2–0x41abc` | 506 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff 07 00 00 00` | 0 / 0 |
| `0x42ce7–0x42d14` | 45 | 0 | `01 00 00 00 00 02 00 00 00 ff ff ff ff 10 00 04 00 cd` | 0 / 0 |
| `0x506a0–0x50900` | 608 | 608 | `01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02 00 04 00` | 8 / 0x508d4, 0x508d8, 0x508dc, 0x508e0, 0x508e4, 0x508e8, 0x508ed, 0x508f1 |
| `0x51aa1–0x51ad4` | 51 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02` | 0 / 0 |
| `0x5231c–0x52338` | 28 | 28 | `01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02 00 04 00` | 0 / 0 |
| `0x54b0d–0x54b2c` | 31 | 0 | `01 00 00 00 00 00 00 02 00 00 00 ff ff ff ff 01 00 02` | 0 / 0 |
| `0x5796c–0x57b80` | 532 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff 9c 00 00 00 9d 00` | 0 / 0 |
| `0x5842e–0x5846c` | 62 | 0 | `01 00 00 00 00 00 02 00 00 00 ff ff ff ff 01 00 02 00` | 0 / 0 |
| `0x5b1cc–0x5b1f0` | 36 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff 07 00 0e 00 03 00` | 0 / 0 |
| `0x5dba9–0x5dbac` | 3 | 0 | `00 3f 00` | 0 / 0 |
| `0x5e149–0x5e178` | 47 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02` | 0 / 0 |
| `0x5e37b–0x5e55c` | 481 | 0 | `00 01 00 02 00 04 00 08 00 10 00 01 00 02 00 e8 03 01` | 0 / 0 |
| `0x5f2f9–0x5f31c` | 35 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02` | 0 / 0 |
| `0x62929–0x62b7c` | 595 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02` | 0 / 0 |
| `0x62bda–0x62be4` | 10 | 0 | `00 00 00 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x6386f–0x638a8` | 57 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02 00 04` | 0 / 0 |
| `0x64c3b–0x64c60` | 37 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02 00 04` | 0 / 0 |
| `0x652c8–0x652ec` | 36 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02 00 04 00` | 0 / 0 |
| `0x657cd–0x659b0` | 483 | 0 | `01 00 00 00 00 00 00 02 00 00 00 ff ff ff ff 9c 00 00` | 0 / 0 |
| `0x65e77–0x66058` | 481 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff 9c 00 00 00 9d` | 0 / 0 |
| `0x6a862–0x6a910` | 174 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02 00` | 0 / 0 |
| `0x6d801–0x6d830` | 47 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff 07 00 00` | 0 / 0 |
| `0x701f4–0x70220` | 44 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff 10 00 04 00 cd 00` | 0 / 0 |
| `0x71a3f–0x71a4c` | 13 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x71ea6–0x71eb4` | 14 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x747b3–0x747c0` | 13 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x74ba7–0x74bb4` | 13 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x75ace–0x75adc` | 14 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x786ad–0x786bc` | 15 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x78e80–0x78e8c` | 12 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x7a6d3–0x7a6e0` | 13 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x7ce32–0x7ce40` | 14 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x80e73–0x80e90` | 29 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02 00 04` | 0 / 0 |
| `0x82797–0x827c4` | 45 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff 07 00 00 00 01` | 0 / 0 |
| `0x85201–0x85210` | 15 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x85a71–0x85a80` | 15 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x88d91–0x88da0` | 15 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x894a7–0x894b4` | 13 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x8b627–0x8b634` | 13 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x8f1f4–0x8f210` | 28 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02 00 04 00` | 0 / 0 |
| `0x91359–0x91368` | 15 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x9352c–0x93538` | 12 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x93abb–0x93ac8` | 13 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x96d09–0x96d18` | 15 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x978d7–0x978e4` | 13 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x97e21–0x97e30` | 15 | 0 | `00 00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x9a58b–0x9a5b8` | 45 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff 07 00 00 00 01` | 0 / 0 |
| `0x9ac0e–0x9ac1c` | 14 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0x9e287–0x9e294` | 13 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0xa0c06–0xa0c14` | 14 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0xa26c7–0xa26ec` | 37 | 0 | `00 01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02 00 04` | 0 / 0 |
| `0xa630c–0xa64e4` | 472 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02 00 04 00` | 0 / 0 |
| `0xa7724–0xa7748` | 36 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff 01 00 02 00 04 00` | 0 / 0 |
| `0xabc76–0xabca4` | 46 | 0 | `00 00 01 00 00 00 02 00 00 00 ff ff ff ff 10 00 04 00` | 0 / 0 |
| `0xafbe8–0xafbf4` | 12 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |
| `0xb0ac0–0xb0acc` | 12 | 0 | `01 00 00 00 02 00 00 00 ff ff ff ff` | 0 / 0 |

</details>

#### Library ranges with non-padding bytes

<details>
<summary>134 intervals</summary>

| Original range | Bytes | Bytes copied | Original prefix | LE references into / fixup sites within |
|---|---|---|---|---|
| `0xb0adc–0xb0aec` | 16 | 16 | `6a 01 68 cc 16 10 00 e8 d0 ff 00 00 83 c4 08 c3` | 0 / 0xb0adf |
| `0xb0d35–0xb0dcd` | 152 | 152 | `53 8b 5c 24 08 a1 98 04 26 00 85 c0 74 20 8b 50 04 39` | 0 / 0xb0d3b, 0xb0d64, 0xb0d79, 0xb0d7e |
| `0xb1582–0xb1595` | 19 | 19 | `55 89 e5 ff 75 0c ff 75 08 e8 05 00 00 00 83 c4 08 5d` | 0 / 0 |
| `0xb19e7–0xb19ea` | 3 | 3 | `53 6a 00` | 0 / 0 |
| `0xb2008–0xb2038` | 48 | 48 | `56 8b 74 24 08 6a 5c 56 e8 f9 0b 00 00 8d 58 01 83 c4` | 0 / 0 |
| `0xb2556–0xb25ca` | 116 | 116 | `57 41 54 43 4f 4d 20 43 2f 43 2b 2b 33 32 20 52 75 6e` | 2 / 0xb25c4 |
| `0xb2b28–0xb2b94` | 108 | 108 | `53 56 83 ec 04 8b 74 24 10 56 e8 1c 06 01 00 83 c4 04` | 0 / 0 |
| `0xb2d45–0xb2d5f` | 26 | 26 | `53 8b 54 24 10 52 8b 5c 24 10 53 8b 4c 24 10 51 e8 05` | 0 / 0 |
| `0xb2ddb–0xb2de9` | 14 | 14 | `8b 54 24 04 52 e8 04 00 00 00 83 c4 04 c3` | 0 / 0 |
| `0xb4811–0xb4820` | 15 | 15 | `8d 80 00 00 00 00 8d 92 00 00 00 00 8d 40 00` | 0 / 0 |
| `0xb4889–0xb4890` | 7 | 7 | `8d 80 00 00 00 00 90` | 0 / 0 |
| `0xb4a9a–0xb4aa0` | 6 | 6 | `8d 80 00 00 00 00` | 0 / 0 |
| `0xb4b6a–0xb4b70` | 6 | 6 | `8d 80 00 00 00 00` | 0 / 0 |
| `0xb4c5a–0xb4c60` | 6 | 6 | `8d 80 00 00 00 00` | 0 / 0 |
| `0xb4c68–0xb4c70` | 8 | 8 | `8d 80 00 00 00 00 8b d2` | 0 / 0 |
| `0xb4f6c–0xb5167` | 507 | 507 | `53 56 57 55 89 e5 81 ec 08 00 00 00 6b 45 14 06 0f b5` | 0 / 0xb4f7f, 0xb4faf, 0xb4fd0, 0xb4fef, 0xb5032, 0xb5053, 0xb5099, 0xb50ba |
| `0xb51ca–0xb5231` | 103 | 103 | `53 56 57 55 89 e5 81 ec 08 00 00 00 69 55 14 c0 00 00` | 0 / 0xb51e6, 0xb5207 |
| `0xb52b4–0xb5577` | 707 | 707 | `53 56 57 55 89 e5 81 ec 08 00 00 00 69 55 14 c0 00 00` | 0 / 0xb52d0, 0xb52f1, 0xb5337, 0xb5358, 0xb5377, 0xb53ba, 0xb53db, 0xb5421 |
| `0xb59b3–0xb59b6` | 3 | 3 | `31 c0 c3` | 0 / 0 |
| `0xb59fc–0xb5a0a` | 14 | 14 | `8b 54 24 04 52 e8 04 00 00 00 83 c4 04 c3` | 0 / 0 |
| `0xb6cc5–0xb6d3f` | 122 | 122 | `53 56 57 55 89 e5 81 ec 04 00 00 00 83 7d 18 20 73 57` | 0 / 0xb6ce7, 0xb6d0b |
| `0xb6d8a–0xb6d8c` | 2 | 2 | `b0 03` | 0 / 0 |
| `0xb7021–0xb7038` | 23 | 23 | `dd 44 24 0c dd 44 24 04 e8 db ff ff ff 83 ec 08 dd 1c` | 0 / 0 |
| `0xb70e4–0xb7100` | 28 | 28 | `53 8b 54 24 10 52 8b 5c 24 10 53 8b 4c 24 10 51 e8 b6` | 0 / 0 |
| `0xb7697–0xb769d` | 6 | 6 | `6a 01 ff 74 24 14` | 0 / 0 |
| `0xb76b2–0xb76b6` | 4 | 4 | `6a 02 eb e3` | 0 / 0 |
| `0xb770d–0xb7716` | 9 | 9 | `ff e8 0d 00 00 00 73 f7 c3` | 0 / 0 |
| `0xb7772–0xb778a` | 24 | 24 | `d9 f2 dd d8 c3 dd 44 24 04 e8 f2 ff ff ff 83 ec 08 dd` | 0 / 0 |
| `0xb7dc7–0xb7ee8` | 289 | 289 | `90 53 56 57 55 8b 6c 24 18 8b 5c 24 1c 53 e8 6e 00 00` | 0 / 0xb7e64, 0xb7e6d, 0xb7e81, 0xb7e92, 0xb7eb5, 0xb7ec4, 0xb7ed9, 0xb7ee2 |
| `0xb7f17–0xb7f60` | 73 | 73 | `90 83 ec 04 d9 44 24 08 dc 0d 88 1c 10 00 dc 05 90 1c` | 0 / 0xb7f21, 0xb7f27, 0xb7f45, 0xb7f4b |
| `0xb85f9–0xb884c` | 595 | 595 | `8d 40 00 53 56 83 ec 1c 8b 5c 24 28 8b 54 24 30 52 8d` | 0 / 0 |
| `0xb8f13–0xb8f30` | 29 | 29 | `90 be 8f 0b 00 d4 8f 0b 00 00 90 0b 00 ea 8f 0b 00 8f` | 1 / 0xb8f14, 0xb8f18, 0xb8f1c, 0xb8f20, 0xb8f24, 0xb8f28, 0xb8f2c |
| `0xb96d1–0xb96f8` | 39 | 39 | `8d 40 00 8b 54 24 04 a1 1c 1f 21 00 89 02 8b 54 24 08` | 0 / 0xb96d9, 0xb96e4, 0xb96ef |
| `0xbbbd3–0xbbbe8` | 21 | 21 | `90 9b c5 0b 00 19 bd 0b 00 ff bc 0b 00 5a c3 0b 00 04` | 1 / 0xbbbd4, 0xbbbd8, 0xbbbdc, 0xbbbe0, 0xbbbe4 |
| `0xbc8d3–0xbc8e8` | 21 | 21 | `90 96 c9 0b 00 18 c9 0b 00 08 c9 0b 00 5f c9 0b 00 83` | 1 / 0xbc8d4, 0xbc8d8, 0xbc8dc, 0xbc8e0, 0xbc8e4 |
| `0xbd0fd–0xbd12c` | 47 | 47 | `8d 40 00 ae d1 0b 00 ae d1 0b 00 cb d1 0b 00 d0 d1 0b` | 1 / 0xbd100, 0xbd104, 0xbd108, 0xbd10c, 0xbd110, 0xbd114, 0xbd118, 0xbd11c |
| `0xbddf1–0xbde24` | 51 | 51 | `8d 40 00 d1 df 0b 00 4f de 0b 00 4f de 0b 00 93 df 0b` | 1 / 0xbddf4, 0xbddf8, 0xbddfc, 0xbde00, 0xbde04, 0xbde08, 0xbde0c, 0xbde10 |
| `0xbe07b–0xbe0ac` | 49 | 49 | `90 59 e2 0b 00 d7 e0 0b 00 d7 e0 0b 00 1b e2 0b 00 59` | 1 / 0xbe07c, 0xbe080, 0xbe084, 0xbe088, 0xbe08c, 0xbe090, 0xbe094, 0xbe098 |
| `0xbe9ed–0xbeb60` | 371 | 371 | `00 00 00 53 56 57 8b 5c 24 10 8b 44 24 14 83 f8 01 72` | 0 / 0xbea6a, 0xbeab8, 0xbeae1, 0xbeb03 |
| `0xbf9c4–0xbfa1c` | 88 | 88 | `53 8b 44 24 08 89 c3 89 c2 81 e3 00 00 00 ff 81 e2 00` | 0 / 0 |
| `0xbfd59–0xbfff4` | 667 | 667 | `8d 40 00 53 56 57 8b 5c 24 10 83 3d bc 14 21 00 00 75` | 0 / 0xbfd65, 0xbfecb, 0xbfee8, 0xbfef1, 0xbfef6, 0xbff81, 0xbff8c, 0xbff9b |
| `0xc04a7–0xc04b8` | 17 | 17 | `90 d5 04 0c 00 75 05 0c 00 e7 05 0c 00 d5 04 0c 00` | 1 / 0xc04a8, 0xc04ac, 0xc04b0, 0xc04b4 |
| `0xc15c2–0xc15d2` | 16 | 16 | `6a 09 e8 09 00 00 00 b8 ff ff ff ff 83 c4 04 c3` | 0 / 0 |
| `0xc15e5–0xc15f0` | 11 | 11 | `50 ff 15 a9 cf 16 00 83 c4 04 c3` | 0 / 0xc15e8 |
| `0xc1ff6–0xc208c` | 150 | 150 | `8b c0 6a 49 e8 d1 ff ff ff 50 e8 2f 08 00 00 83 c4 08` | 0 / 0xc2016, 0xc2030, 0xc2035, 0xc203e, 0xc2058, 0xc205d, 0xc2066, 0xc2080 |
| `0xc21ff–0xc2240` | 65 | 65 | `90 53 83 ec 1c 8b 44 24 24 66 89 44 24 04 89 e0 50 50` | 0 / 0 |
| `0xc228b–0xc22e4` | 89 | 89 | `90 53 56 83 ec 0c 8b 54 24 1c 52 8b 5c 24 1c 53 e8 a4` | 0 / 0 |
| `0xc2387–0xc252c` | 421 | 421 | `90 53 83 ec 1c 8b 44 24 24 66 89 44 24 04 89 e0 50 50` | 0 / 0xc23bc, 0xc23c4, 0xc23c9, 0xc23ce, 0xc23d3, 0xc23e4, 0xc23ea, 0xc23f1 |
| `0xc25d6–0xc2600` | 42 | 42 | `8b c0 83 ec 1c 8b 44 24 20 66 89 44 24 0c 89 e0 50 50` | 0 / 0 |
| `0xc2823–0xc2859` | 54 | 54 | `90 8b 54 24 04 52 e8 5a fb ff ff 83 c4 04 c3 00 00 55` | 0 / 0 |
| `0xc286b–0xc2880` | 21 | 21 | `55 8b ec 1e 66 8b 45 08 8e d8 8b 55 0c 8a 45 10 88 02` | 0 / 0 |
| `0xc2897–0xc28ac` | 21 | 21 | `55 8b ec 1e 66 8b 45 08 8e d8 8b 55 0c 8b 45 10 89 02` | 0 / 0 |
| `0xc291b–0xc2d18` | 1021 | 1021 | `90 cd 01 c3 90 cd 02 c3 90 cd 03 c3 90 cd 04 c3 90 cd` | 0 / 0 |
| `0xc2dc8–0xc2dd0` | 8 | 8 | `2e 8e 1d 68 cf 16 00 c3` | 0 / 0xc2dcb |
| `0xc30ac–0xc30e3` | 55 | 55 | `8b 54 24 08 85 d2 75 03 31 c0 c3 52 8b 4c 24 08 51 e8` | 0 / 0 |
| `0xc3263–0xc3268` | 5 | 5 | `e9 06 01 00 00` | 0 / 0 |
| `0xc34c7–0xc352d` | 102 | 102 | `55 8b ec 33 c0 33 d2 66 8b 5d 10 66 b8 00 01 cd 31 0f` | 0 / 0 |
| `0xc35fc–0xc362c` | 48 | 48 | `7b 36 0c 00 76 36 0c 00 e8 36 0c 00 e8 36 0c 00 e8 36` | 1 / 0xc35fc, 0xc3600, 0xc3604, 0xc3608, 0xc360c, 0xc3610, 0xc3614, 0xc3618 |
| `0xc3788–0xc3793` | 11 | 11 | `6a 00 e8 19 00 00 00 83 c4 04 c3` | 0 / 0 |
| `0xc37a8–0xc37ac` | 4 | 4 | `6a 01 eb e9` | 0 / 0 |
| `0xc37df–0xc37ef` | 16 | 16 | `68 b4 04 26 00 e8 06 00 00 00 83 c4 04 50 eb e7` | 0 / 0xc37e0 |
| `0xc4468–0xc448d` | 37 | 37 | `53 56 57 55 89 e5 81 ec 04 00 00 00 8b 45 14 c1 e0 02` | 0 / 0xc447c |
| `0xc46a1–0xc46d6` | 53 | 53 | `55 8b ec 56 57 53 51 0f a0 0f a8 06 b8 08 00 00 00 0f` | 0 / 0 |
| `0xc4747–0xc482c` | 229 | 229 | `55 8b ec 56 57 53 51 0f a0 0f a8 06 b8 00 00 00 00 0f` | 0 / 0xc4784, 0xc478e, 0xc4798, 0xc479f |
| `0xc494d–0xc4977` | 42 | 42 | `55 8b ec 56 57 53 51 0f a0 0f a8 06 66 b8 00 16 cd 2f` | 0 / 0 |
| `0xc49e1–0xc4aa0` | 191 | 191 | `55 8b ec 56 57 53 51 0f a0 0f a8 06 0f b4 7d 10 b8 04` | 0 / 0xc49fb, 0xc4a01, 0xc4a0b, 0xc4a11, 0xc4a30, 0xc4a39, 0xc4a5b, 0xc4a78 |
| `0xc4ad5–0xc4b00` | 43 | 43 | `55 8b ec 56 57 53 51 0f a0 0f a8 06 66 b8 00 05 cd 31` | 0 / 0xc4aea, 0xc4af1 |
| `0xc4cef–0xc4cf7` | 8 | 8 | `66 8c d8 c3 66 8c c8 c3` | 0 / 0 |
| `0xc52e6–0xc5303` | 29 | 29 | `53 56 57 55 89 e5 81 ec 04 00 00 00 c7 45 fc 00 00 00` | 0 / 0 |
| `0xc5325–0xc5382` | 93 | 93 | `53 56 57 55 89 e5 81 ec 0c 00 00 00 c7 45 f8 00 00 00` | 0 / 0xc535c |
| `0xc53a4–0xc5400` | 92 | 92 | `53 56 57 55 89 e5 81 ec 0c 00 00 00 8b 45 14 c1 e0 02` | 0 / 0xc53b8, 0xc53d3, 0xc53de, 0xc53e8 |
| `0xc5422–0xc5aad` | 1675 | 1675 | `53 56 57 55 89 e5 81 ec 08 00 00 00 f6 45 18 02 74 09` | 0 / 0xc5436, 0xc543f, 0xc544c, 0xc5459, 0xc547a, 0xc54a5, 0xc54c6, 0xc54cc |
| `0xc5bab–0xc685f` | 3252 | 3252 | `53 56 57 55 89 e5 81 ec 0c 00 00 00 83 3d 08 78 18 00` | 0 / 0xc5bb9, 0xc5be5, 0xc5bf3, 0xc5bf9, 0xc5c09, 0xc5c0f, 0xc5c22, 0xc5c30 |
| `0xc68e3–0xc6ad4` | 497 | 497 | `60 1e 06 0f a0 0f a8 ff 1d 24 78 18 00 0f a9 0f a1 07` | 0 / 0xc68ec, 0xc6906, 0xc694f, 0xc6956, 0xc695d, 0xc6964, 0xc696a, 0xc697f |
| `0xc6ea3–0xc6ead` | 10 | 10 | `80 3d b9 8a 16 00 00 75 c8 c3` | 0 / 0xc6ea5 |
| `0xc6f8c–0xc70a6` | 282 | 282 | `53 56 57 55 83 ec 04 8b 74 24 18 e8 92 ff ff ff 8b 1d` | 0 / 0xc6f9e |
| `0xc7537–0xc75b8` | 129 | 129 | `60 0f a8 0f a0 06 1e 52 e8 40 00 00 00 53 1e 55 89 e5` | 0 / 0xc758f |
| `0xc75bb–0xc78b8` | 765 | 765 | `cd 01 c3 cd 02 c3 cc 90 c3 cd 04 c3 cd 05 c3 cd 06 c3` | 0 / 0 |
| `0xc7b87–0xc7ba8` | 33 | 33 | `00 cf 7b 0c 00 d6 7b 0c 00 df 7b 0c 00 c7 7b 0c 00 cf` | 1 / 0xc7b88, 0xc7b8c, 0xc7b90, 0xc7b94, 0xc7b98, 0xc7b9c, 0xc7ba0, 0xc7ba4 |
| `0xc7c61–0xc7c74` | 19 | 19 | `dd 44 24 04 e8 dc ff ff ff 83 ec 08 dd 1c 24 9b 58 5a` | 0 / 0 |
| `0xc7ca2–0xc7d84` | 226 | 226 | `dd 44 24 04 e8 d3 ff ff ff 83 ec 08 dd 1c 24 9b 58 5a` | 8 / 0xc7cc4, 0xc7cd2, 0xc7cd8, 0xc7ce4, 0xc7ce8, 0xc7cec, 0xc7cf0, 0xc7cf4 |
| `0xc8679–0xc86c0` | 71 | 71 | `8d 40 00 56 57 8b 15 a4 88 18 00 8b 44 24 0c 42 89 c6` | 0 / 0xc8680, 0xc868e, 0xc8694, 0xc86a4, 0xc86b0, 0xc86b6 |
| `0xc891a–0xc8a80` | 358 | 358 | `8b c0 56 55 83 ec 38 8b 54 24 44 c7 42 18 00 00 00 00` | 0 / 0xc8954, 0xc8978, 0xc8991, 0xc89af, 0xc89d6, 0xc89f7, 0xc8a01, 0xc8a07 |
| `0xc92be–0xc92ec` | 46 | 46 | `8b c0 25 95 0c 00 25 95 0c 00 9a 95 0c 00 ba 95 0c 00` | 1 / 0xc92c0, 0xc92c4, 0xc92c8, 0xc92cc, 0xc92d0, 0xc92d4, 0xc92d8, 0xc92dc |
| `0xc9669–0xc9698` | 47 | 47 | `8d 40 00 7b 99 0c 00 7b 99 0c 00 f2 99 0c 00 13 9a 0c` | 1 / 0xc966c, 0xc9670, 0xc9674, 0xc9678, 0xc967c, 0xc9680, 0xc9684, 0xc9688 |
| `0xc9ad2–0xc9b00` | 46 | 46 | `8b c0 e3 9d 0c 00 e3 9d 0c 00 5a 9e 0c 00 7b 9e 0c 00` | 1 / 0xc9ad4, 0xc9ad8, 0xc9adc, 0xc9ae0, 0xc9ae4, 0xc9ae8, 0xc9aec, 0xc9af0 |
| `0xc9f3a–0xc9f68` | 46 | 46 | `8b c0 51 a2 0c 00 51 a2 0c 00 c8 a2 0c 00 e9 a2 0c 00` | 1 / 0xc9f3c, 0xc9f40, 0xc9f44, 0xc9f48, 0xc9f4c, 0xc9f50, 0xc9f54, 0xc9f58 |
| `0xca3a8–0xca3d4` | 44 | 44 | `bd a6 0c 00 bd a6 0c 00 34 a7 0c 00 55 a7 0c 00 de a6` | 1 / 0xca3a8, 0xca3ac, 0xca3b0, 0xca3b4, 0xca3b8, 0xca3bc, 0xca3c0, 0xca3c4 |
| `0xca814–0xca840` | 44 | 44 | `91 aa 0c 00 91 aa 0c 00 06 ab 0c 00 26 ab 0c 00 b1 aa` | 1 / 0xca814, 0xca818, 0xca81c, 0xca820, 0xca824, 0xca828, 0xca82c, 0xca830 |
| `0xcabb4–0xcabe0` | 44 | 44 | `0f ae 0c 00 0f ae 0c 00 84 ae 0c 00 a4 ae 0c 00 2f ae` | 1 / 0xcabb4, 0xcabb8, 0xcabbc, 0xcabc0, 0xcabc4, 0xcabc8, 0xcabcc, 0xcabd0 |
| `0xcaf32–0xcaf60` | 46 | 46 | `8b c0 49 b1 0c 00 49 b1 0c 00 be b1 0c 00 de b1 0c 00` | 1 / 0xcaf34, 0xcaf38, 0xcaf3c, 0xcaf40, 0xcaf44, 0xcaf48, 0xcaf4c, 0xcaf50 |
| `0xcb26c–0xcb298` | 44 | 44 | `55 b4 0c 00 55 b4 0c 00 ca b4 0c 00 ea b4 0c 00 75 b4` | 1 / 0xcb26c, 0xcb270, 0xcb274, 0xcb278, 0xcb27c, 0xcb280, 0xcb284, 0xcb288 |
| `0xd3d25–0xd3d38` | 19 | 19 | `8d 40 00 5e 3d 0d 00 04 40 0d 00 8d 41 0d 00 25 43 0d` | 1 / 0xd3d28, 0xd3d2c, 0xd3d30, 0xd3d34 |
| `0xd44d2–0xd44e4` | 18 | 18 | `8b c0 0a 45 0d 00 5b 46 0d 00 ba 47 0d 00 1e 49 0d 00` | 1 / 0xd44d4, 0xd44d8, 0xd44dc, 0xd44e0 |
| `0xd4a8c–0xd4a9c` | 16 | 16 | `c2 4a 0d 00 70 4c 0d 00 3e 4e 0d 00 10 50 0d 00` | 1 / 0xd4a8c, 0xd4a90, 0xd4a94, 0xd4a98 |
| `0xd51fa–0xd520c` | 18 | 18 | `8b c0 32 52 0d 00 a3 53 0d 00 26 55 0d 00 ae 56 0d 00` | 1 / 0xd51fc, 0xd5200, 0xd5204, 0xd5208 |
| `0xdc12c–0xdc13c` | 16 | 16 | `56 c1 0d 00 13 c2 0d 00 e8 c2 0d 00 c7 c3 0d 00` | 1 / 0xdc12c, 0xdc130, 0xdc134, 0xdc138 |
| `0xdc4c6–0xdc4d8` | 18 | 18 | `8b c0 f2 c4 0d 00 b1 c5 0d 00 77 c6 0d 00 4a c7 0d 00` | 1 / 0xdc4c8, 0xdc4cc, 0xdc4d0, 0xdc4d4 |
| `0xdc82b–0xdc83c` | 17 | 17 | `90 56 c8 0d 00 53 c9 0d 00 68 ca 0d 00 8c cb 0d 00` | 1 / 0xdc82c, 0xdc830, 0xdc834, 0xdc838 |
| `0xdcccb–0xdccdc` | 17 | 17 | `90 f6 cc 0d 00 db cd 0d 00 ce ce 0d 00 c4 cf 0d 00` | 1 / 0xdcccc, 0xdccd0, 0xdccd4, 0xdccd8 |
| `0xdd9b6–0xdd9d5` | 31 | 31 | `8b 44 24 04 52 51 53 89 c3 b4 2a cd 21 66 89 4b 02 88` | 0 / 0 |
| `0xddb13–0xddb2d` | 26 | 26 | `53 8b 54 24 10 52 8b 5c 24 10 53 8b 4c 24 10 51 e8 b6` | 0 / 0 |
| `0xddbbd–0xddbc8` | 11 | 11 | `6a 05 e8 04 00 00 00 83 c4 04 c3` | 0 / 0 |
| `0xddcd0–0xddd01` | 49 | 49 | `87 44 24 04 e8 0a 00 00 00 8b 44 24 04 c2 04 00 c2 04` | 0 / 0xddced, 0xddcfa |
| `0xde40e–0xde40f` | 1 | 1 | `c3` | 0 / 0 |
| `0xde918–0xdeabc` | 420 | 420 | `53 56 57 55 83 ec 1c 8b 5c 24 30 8b 43 20 83 e0 01 8b` | 2 / 0xdea03, 0xdea48, 0xdea4c, 0xdea50, 0xdea54, 0xdea58, 0xdea5c, 0xdea60 |
| `0xdeb78–0xdeba0` | 40 | 40 | `8b 54 24 04 8b 6b 10 8d 70 12 03 57 06 8b 6d 04 89 d7` | 0 / 0xdeb9c |
| `0xdec02–0xded24` | 290 | 290 | `53 56 57 83 ec 10 8b 5c 24 20 83 7b 04 00 75 2b 8b 73` | 1 / 0xded08, 0xded0c, 0xded10, 0xded14, 0xded18, 0xded1c, 0xded20 |
| `0xded95–0xdeef7` | 354 | 354 | `53 56 83 ec 28 83 7c 24 38 00 0f 94 c0 c7 44 24 08 b4` | 0 / 0xdeda6, 0xdedba, 0xdedfe, 0xdee13 |
| `0xdef5f–0xdef87` | 40 | 40 | `6a 00 ff 74 24 0c ff 74 24 0c c7 05 d4 04 26 00 21 ef` | 0 / 0xdef6b, 0xdef6f |
| `0xdf114–0xdf11b` | 7 | 7 | `68 00 40 00 00 eb cc` | 0 / 0 |
| `0xdf41b–0xdf456` | 59 | 59 | `ff 10 00 00 00 20 00 30 00 3f ff 40 00 00 00 80 00 c0` | 0 / 0 |
| `0xdf745–0xdf794` | 79 | 79 | `87 db 90 fb 8b 44 24 0c 36 ff 70 14 36 ff 70 10 50 50` | 0 / 0 |
| `0xe02f1–0xe0319` | 40 | 40 | `2e ff 24 9d f9 02 0e 00 19 03 0e 00 ec 02 0e 00 ec 02` | 2 / 0xe02f5, 0xe02f9, 0xe02fd, 0xe0301, 0xe0305, 0xe0309, 0xe030d, 0xe0311 |
| `0xe0430–0xe0458` | 40 | 40 | `2e ff 24 9d 38 04 0e 00 58 04 0e 00 65 04 0e 00 ec 02` | 2 / 0xe0434, 0xe0438, 0xe043c, 0xe0440, 0xe0444, 0xe0448, 0xe044c, 0xe0450 |
| `0xe04b1–0xe04d9` | 40 | 40 | `2e ff 24 9d b9 04 0e 00 d9 04 0e 00 1c 05 0e 00 61 05` | 2 / 0xe04b5, 0xe04b9, 0xe04bd, 0xe04c1, 0xe04c5, 0xe04c9, 0xe04cd, 0xe04d1 |
| `0xe06cc–0xe06f4` | 40 | 40 | `2e ff 24 9d d4 06 0e 00 f4 06 0e 00 01 07 0e 00 48 07` | 2 / 0xe06d0, 0xe06d4, 0xe06d8, 0xe06dc, 0xe06e0, 0xe06e4, 0xe06e8, 0xe06ec |
| `0xe07d6–0xe07fe` | 40 | 40 | `2e ff 24 9d de 07 0e 00 fe 07 0e 00 28 08 0e 00 6f 08` | 2 / 0xe07da, 0xe07de, 0xe07e2, 0xe07e6, 0xe07ea, 0xe07ee, 0xe07f2, 0xe07f6 |
| `0xe0977–0xe099f` | 40 | 40 | `2e ff 24 9d 7f 09 0e 00 ec 02 0e 00 ec 02 0e 00 9f 09` | 2 / 0xe097b, 0xe097f, 0xe0983, 0xe0987, 0xe098b, 0xe098f, 0xe0993, 0xe0997 |
| `0xe1436–0xe148b` | 85 | 85 | `53 b3 a0 eb 58 53 8a 78 09 51 66 8b 48 08 66 81 e1 ff` | 0 / 0 |
| `0xe174b–0xe17cb` | 128 | 128 | `ff ff ff 7f ff ff ff 3f ff ff ff 1f ff ff ff 0f ff ff` | 2 / 0 |
| `0xe1cff–0xe1d18` | 25 | 25 | `ad 20 ca fe bf 09 65 7f b5 00 51 12 83 03 40 28 d2 ac` | 0 / 0 |
| `0xe1f78–0xe2034` | 188 | 188 | `8f f8 c0 9d 39 9f 3f d7 d6 bf e5 4b 68 43 9d 30 92 b0` | 2 / 0 |
| `0xe2256–0xe2278` | 34 | 34 | `aa 85 ff 3f e7 d6 8b ea e3 c1 95 8b ff 3f 6f a9 b8 8d` | 0 / 0 |
| `0xe2518–0xe2538` | 32 | 32 | `56 51 50 8b ca 66 8b 70 08 8b 50 04 8b 00 e8 0d 00 00` | 0 / 0 |
| `0xe2721–0xe27e3` | 194 | 194 | `53 56 57 8b 4c 24 10 80 3d 9e cf 16 00 01 75 09 80 3d` | 0 / 0xe272a, 0xe2733, 0xe273c, 0xe2754, 0xe27cc, 0xe27d2 |
| `0xe28a5–0xe2936` | 145 | 145 | `00 55 56 57 51 53 89 d6 89 c5 8b 45 00 8b 55 04 87 ee` | 0 / 0 |
| `0xe2b3f–0xe2bd7` | 152 | 152 | `00 e9 2b 09 00 00 8b 44 24 04 80 38 02 75 03 8b 40 01` | 0 / 0 |
| `0xe2c36–0xe2d48` | 274 | 274 | `00 00 6c 2d 0e 00 88 2d 0e 00 62 2d 0e 00 48 2d 0e 00` | 1 / 0xe2c38, 0xe2c3c, 0xe2c40, 0xe2c44, 0xe2c48, 0xe2c4c, 0xe2c50, 0xe2c54 |
| `0xe2dc4–0xe2de8` | 36 | 36 | `53 8b 54 24 08 8b 42 08 8b 18 89 5a 08 5b c3 53 8b 44` | 0 / 0 |
| `0xe2de9–0xe2df3` | 10 | 10 | `8b 44 24 04 a3 64 90 18 00 c3` | 0 / 0xe2dee |
| `0xe2e94–0xe2e9e` | 10 | 10 | `8b 44 24 04 a3 68 90 18 00 c3` | 0 / 0xe2e99 |
| `0xe3460–0xe346e` | 14 | 14 | `c7 8a 00 00 e8 89 ff ff ff ff ff ff ff ff` | 0 / 0 |
| `0xe34b3–0xe34e2` | 47 | 47 | `00 83 ec 04 a1 c4 04 26 00 89 04 24 85 c0 75 09 e8 a8` | 0 / 0xe34b8, 0xe34d2 |

</details>

<details>
<summary>465 padding-only ranges, all addresses</summary>

`0x124d9–0x124dc` · `0x124fa–0x124fc` · `0x13ad1–0x13ad4` · `0x13af1–0x13af4` · `0x13b11–0x13b14` · `0x13b31–0x13b34` · `0x13b51–0x13b54`
`0x13b71–0x13b74` · `0x13b92–0x13b94` · `0x13bb1–0x13bb4` · `0x13bd1–0x13bd4` · `0x142c7–0x142c8` · `0x142e7–0x142e8` · `0x1483f–0x14840`
`0x14872–0x14874` · `0x148f5–0x148f8` · `0x1490d–0x14910` · `0x14961–0x14964` · `0x1499b–0x1499c` · `0x14a75–0x14a78` · `0x14a92–0x14a94`
`0x14ae7–0x14ae8` · `0x14ba8–0x14bb0` · `0x14bc3–0x14bc4` · `0x14c27–0x14c28` · `0x14c45–0x14c48` · `0x154bb–0x154bc` · `0x157bb–0x157bc`
`0x1588f–0x15890` · `0x15951–0x15954` · `0x15cd9–0x15cdc` · `0x15e0b–0x15e0c` · `0x15f47–0x15f48` · `0x15f8f–0x15f90` · `0x15fdf–0x15fe0`
`0x1602b–0x1602c` · `0x16592–0x16594` · `0x165df–0x165e0` · `0x16739–0x1673c` · `0x16a46–0x16a48` · `0x16aa6–0x16aa8` · `0x16cd7–0x16cd8`
`0x16e57–0x16e58` · `0x16f6f–0x16f70` · `0x16fb2–0x16fb4` · `0x1708f–0x17090` · `0x1710e–0x17110` · `0x17159–0x1715c` · `0x1717e–0x17180`
`0x171e1–0x171e4` · `0x172ba–0x172bc` · `0x17379–0x1737c` · `0x17469–0x1746c` · `0x177bb–0x177bc` · `0x178b5–0x178b8` · `0x178eb–0x178ec`
`0x17915–0x17918` · `0x1799d–0x179a0` · `0x17fce–0x17fd0` · `0x1804d–0x18050` · `0x18711–0x18714` · `0x18742–0x18744` · `0x18edd–0x18ee0`
`0x19023–0x19024` · `0x198f3–0x198f4` · `0x19959–0x1995c` · `0x20d0e–0x20d10` · `0x20d2f–0x20d30` · `0x20d77–0x20d78` · `0x20d97–0x20d98`
`0x20db7–0x20db8` · `0x20dd7–0x20dd8` · `0x20df6–0x20df8` · `0x21c55–0x21c58` · `0x21c89–0x21c8c` · `0x21ee5–0x21ee8` · `0x21f53–0x21f54`
`0x221b6–0x221b8` · `0x2232a–0x2232c` · `0x22471–0x22474` · `0x225b5–0x225b8` · `0x2267a–0x2267c` · `0x22695–0x22698` · `0x226ae–0x226b0`
`0x22706–0x22708` · `0x22825–0x22828` · `0x22e4e–0x22e50` · `0x2322a–0x2322c` · `0x235b9–0x235bc` · `0x23721–0x23724` · `0x23755–0x23758`
`0x23789–0x2378c` · `0x2379d–0x237a0` · `0x237d5–0x237d8` · `0x23889–0x2388c` · `0x2393d–0x23940` · `0x239d6–0x239d8` · `0x23b57–0x23b58`
`0x260aa–0x260ac` · `0x275f2–0x275f4` · `0x27616–0x27618` · `0x2763a–0x2763c` · `0x27793–0x27794` · `0x278a5–0x278a8` · `0x279a5–0x279a8`
`0x279de–0x279e0` · `0x27a53–0x27a54` · `0x329af–0x329b0` · `0x3ccc1–0x3ccc4` · `0x3dcaf–0x3dcb0` · `0x3dccf–0x3dcd0` · `0x4017e–0x40180`
`0x41add–0x41ae0` · `0x42d7e–0x42d80` · `0x42dd6–0x42dd8` · `0x42df3–0x42df4` · `0x42e0e–0x42e10` · `0x42e4f–0x42e50` · `0x42e99–0x42e9c`
`0x42ebe–0x42ec0` · `0x42ee2–0x42ee4` · `0x5092d–0x50930` · `0x5095d–0x50960` · `0x50996–0x50998` · `0x509c5–0x509c8` · `0x509f9–0x509fc`
`0x50a16–0x50a18` · `0x50a37–0x50a38` · `0x50a55–0x50a58` · `0x50a79–0x50a7c` · `0x50a97–0x50a98` · `0x50ab3–0x50ab4` · `0x50ad1–0x50ad4`
`0x50aee–0x50af0` · `0x50b57–0x50b58` · `0x5238d–0x52390` · `0x523ad–0x523b0` · `0x523cd–0x523d0` · `0x523ed–0x523f0` · `0x5240d–0x52410`
`0x5242d–0x52430` · `0x54b59–0x54b5c` · `0x58495–0x58498` · `0x5b20a–0x5b20c` · `0x5e57b–0x5e57c` · `0x5e59b–0x5e59c` · `0x5f33b–0x5f33c`
`0x62b9b–0x62b9c` · `0x62bb9–0x62bbc` · `0x63275–0x63278` · `0x6a932–0x6a934` · `0x8f24e–0x8f250` · `0xabcc3–0xabcc4` · `0xabce3–0xabce4`
`0xabd05–0xabd08` · `0xafc61–0xafc64` · `0xb1557–0xb1560` · `0xb1e5f–0xb1e60` · `0xb1f47–0xb1f48` · `0xb204e–0xb2050` · `0xb20b3–0xb20b4`
`0xb2533–0xb2534` · `0xb253a–0xb253c` · `0xb2542–0xb2544` · `0xb254a–0xb254c` · `0xb2552–0xb2554` · `0xb2852–0xb2860` · `0xb41e6–0xb41f0`
`0xb4ce4–0xb4cf0` · `0xb5852–0xb5854` · `0xb5965–0xb5966` · `0xb6de7–0xb6de8` · `0xb7003–0xb7004` · `0xb75bb–0xb75bc` · `0xb76bf–0xb76c0`
`0xb77cf–0xb77d0` · `0xb79a5–0xb79a8` · `0xb7bef–0xb7bf0` · `0xb7eff–0xb7f00` · `0xb8001–0xb8004` · `0xb80ba–0xb80bc` · `0xb818f–0xb8190`
`0xb81eb–0xb81ec` · `0xb8225–0xb8228` · `0xb824d–0xb8250` · `0xb83b6–0xb83b8` · `0xb84b6–0xb84b8` · `0xb850d–0xb8510` · `0xb88a7–0xb88a8`
`0xb890d–0xb8910` · `0xb8933–0xb8934` · `0xb8957–0xb8958` · `0xb89da–0xb89dc` · `0xb8a23–0xb8a24` · `0xb8ab6–0xb8ab8` · `0xb8b35–0xb8b38`
`0xb8ddb–0xb8ddc` · `0xb8e2e–0xb8e30` · `0xb8e61–0xb8e64` · `0xb9229–0xb922c` · `0xb9303–0xb9304` · `0xb93ed–0xb93f0` · `0xb94c7–0xb94d0`
`0xb94d6–0xb94d8` · `0xb9503–0xb9504` · `0xb966a–0xb966c` · `0xb968a–0xb968c` · `0xb96ad–0xb96b0` · `0xb9743–0xb9744` · `0xb97d9–0xb97dc`
`0xb985d–0xb9860` · `0xb992b–0xb992c` · `0xb9b7a–0xb9b80` · `0xb9baf–0xb9bb0` · `0xb9dc7–0xb9dc8` · `0xb9fbf–0xb9fc0` · `0xba059–0xba05c`
`0xba06f–0xba070` · `0xba095–0xba098` · `0xba3e2–0xba3e4` · `0xba443–0xba444` · `0xba4a2–0xba4a4` · `0xba96b–0xba96c` · `0xba9f2–0xba9f4`
`0xbaa6e–0xbaa70` · `0xbaa9f–0xbaaa0` · `0xbaacb–0xbaacc` · `0xbadb2–0xbadb4` · `0xbb13d–0xbb140` · `0xbb1c1–0xbb1c4` · `0xbb1f3–0xbb1f4`
`0xbb22d–0xbb230` · `0xbb2b7–0xbb2b8` · `0xbb383–0xbb384` · `0xbb3fe–0xbb400` · `0xbb42f–0xbb430` · `0xbb467–0xbb468` · `0xbb47d–0xbb480`
`0xbb48b–0xbb48c` · `0xbb496–0xbb498` · `0xbb4ca–0xbb4cc` · `0xbb502–0xbb504` · `0xbb655–0xbb658` · `0xbb675–0xbb678` · `0xbb69a–0xbb69c`
`0xbb7eb–0xbb7ec` · `0xbcbcf–0xbcbd0` · `0xbcbda–0xbcbdc` · `0xbcc67–0xbcc68` · `0xbccf6–0xbccf8` · `0xbcd32–0xbcd34` · `0xbcd66–0xbcd68`
`0xbcd6d–0xbcd70` · `0xbceb5–0xbceb8` · `0xbcfc5–0xbcfc8` · `0xbd1d7–0xbd1d8` · `0xbd487–0xbd488` · `0xbd589–0xbd58c` · `0xbd7e6–0xbd7e8`
`0xbd8a4–0xbd8b0` · `0xbd8fa–0xbd8fc` · `0xbd967–0xbd968` · `0xbd9d2–0xbd9d4` · `0xbda55–0xbda58` · `0xbdac2–0xbdac4` · `0xbdbce–0xbdbd0`
`0xbdc5d–0xbdc60` · `0xbe303–0xbe304` · `0xbe3a5–0xbe3a8` · `0xbe439–0xbe43c` · `0xbe502–0xbe504` · `0xbe5c5–0xbe5c8` · `0xbe65e–0xbe660`
`0xbe756–0xbe758` · `0xbe7fa–0xbe7fc` · `0xbe89e–0xbe8a0` · `0xbe8f2–0xbe8f4` · `0xbe949–0xbe94c` · `0xbe981–0xbe984` · `0xbe9c6–0xbe9c8`
`0xbeb93–0xbeb94` · `0xbedf2–0xbedf4` · `0xbf427–0xbf428` · `0xbf4c2–0xbf4c4` · `0xbf885–0xbf888` · `0xbf91f–0xbf920` · `0xbfc95–0xbfca0`
`0xc00c5–0xc00c8` · `0xc0152–0xc0154` · `0xc0381–0xc0384` · `0xc065a–0xc065c` · `0xc1ab3–0xc1ac0` · `0xc1af1–0xc1af7` · `0xc1fc2–0xc1fd0`
`0xc2142–0xc2144` · `0xc21b1–0xc21b4` · `0xc26eb–0xc26ec` · `0xc280d–0xc2810` · `0xc31bf–0xc31c0` · `0xc33d3–0xc33e0` · `0xc357f–0xc3580`
`0xc4443–0xc4444` · `0xc449e–0xc44a0` · `0xc6c07–0xc6c08` · `0xc7b0d–0xc7b10` · `0xc866e–0xc8670` · `0xc87b6–0xc87b8` · `0xc8bbf–0xc8bc0`
`0xc8ded–0xc8df0` · `0xc8fb5–0xc8fb8` · `0xcb578–0xcb580` · `0xcb757–0xcb758` · `0xcb94a–0xcb94c` · `0xcbb3e–0xcbb40` · `0xcbd63–0xcbd64`
`0xcbf21–0xcbf24` · `0xcc106–0xcc108` · `0xcc2c2–0xcc2c4` · `0xcc4a3–0xcc4a4` · `0xcc645–0xcc648` · `0xcc816–0xcc818` · `0xcca0a–0xcca0c`
`0xccbfa–0xccbfc` · `0xcd1a3–0xcd1a4` · `0xcd355–0xcd358` · `0xcdba1–0xcdba4` · `0xce06a–0xce06c` · `0xce1ae–0xce1b0` · `0xce37e–0xce380`
`0xce507–0xce508` · `0xce726–0xce728` · `0xcea7e–0xcea80` · `0xcebf2–0xcebf4` · `0xced33–0xced34` · `0xceea3–0xceea4` · `0xcefcd–0xcefd0`
`0xcf329–0xcf32c` · `0xcf54e–0xcf550` · `0xcf703–0xcf704` · `0xcfa0f–0xcfa10` · `0xcfb4a–0xcfb4c` · `0xcfefa–0xcfefc` · `0xd004e–0xd0050`
`0xd035e–0xd0360` · `0xd046f–0xd0470` · `0xd059e–0xd05a0` · `0xd0694–0xd06a0` · `0xd0c0e–0xd0c10` · `0xd0e1b–0xd0e1c` · `0xd1183–0xd1184`
`0xd1321–0xd1324` · `0xd181f–0xd1820` · `0xd1a03–0xd1a04` · `0xd1bdb–0xd1bdc` · `0xd1f6f–0xd1f70` · `0xd2131–0xd2134` · `0xd2486–0xd2488`
`0xd2607–0xd2608` · `0xd2739–0xd273c` · `0xd28da–0xd28dc` · `0xd2a77–0xd2a78` · `0xd2c2f–0xd2c30` · `0xd2d61–0xd2d64` · `0xd2ee6–0xd2ee8`
`0xd300a–0xd3010` · `0xd31b6–0xd31b8` · `0xd3321–0xd3324` · `0xd351d–0xd3520` · `0xd36b3–0xd36b4` · `0xd3836–0xd3838` · `0xd398d–0xd3990`
`0xd3c0e–0xd3c10` · `0xd583e–0xd5840` · `0xd59ba–0xd59bc` · `0xd5d81–0xd5d84` · `0xd5e96–0xd5e98` · `0xd5fb5–0xd5fb8` · `0xd60ea–0xd60ec`
`0xd625d–0xd6260` · `0xd63b6–0xd63b8` · `0xd64c6–0xd64c8` · `0xd65dd–0xd65e0` · `0xd67f6–0xd67f8` · `0xd6959–0xd695c` · `0xd6c4e–0xd6c50`
`0xd6fc5–0xd6fc8` · `0xd710d–0xd7110` · `0xd7216–0xd7218` · `0xd7341–0xd7344` · `0xd74a2–0xd74a4` · `0xd7601–0xd7604` · `0xd778f–0xd7790`
`0xd79f5–0xd79f8` · `0xd7b15–0xd7b18` · `0xd7c5a–0xd7c5c` · `0xd7d67–0xd7d68` · `0xd7e37–0xd7e38` · `0xd7f47–0xd7f48` · `0xd81c2–0xd81c4`
`0xd8297–0xd8298` · `0xd8396–0xd8398` · `0xd8462–0xd8470` · `0xd85ad–0xd85b0` · `0xd86b3–0xd86b4` · `0xd8836–0xd8838` · `0xd8961–0xd8964`
`0xd8a91–0xd8a94` · `0xd8b99–0xd8b9c` · `0xd8c7a–0xd8c7c` · `0xd8d7e–0xd8d80` · `0xd8e4e–0xd8e50` · `0xd8f86–0xd8f88` · `0xd91ff–0xd9200`
`0xd9325–0xd9328` · `0xd944e–0xd9450` · `0xd9552–0xd9554` · `0xd962f–0xd9630` · `0xd972f–0xd9730` · `0xd98d2–0xd98d4` · `0xd9991–0xd9994`
`0xd9aa3–0xd9aa4` · `0xd9b8b–0xd9b8c` · `0xd9c5d–0xd9c60` · `0xd9dbf–0xd9dc0` · `0xda021–0xda024` · `0xda609–0xda60c` · `0xda739–0xda73c`
`0xda82d–0xda830` · `0xdaa79–0xdaa7c` · `0xdae29–0xdae2c` · `0xdb052–0xdb054` · `0xdb17d–0xdb180` · `0xdb26b–0xdb26c` · `0xdb421–0xdb424`
`0xdb517–0xdb518` · `0xdb6f6–0xdb6f8` · `0xdb7de–0xdb7e0` · `0xdb88a–0xdb890` · `0xdba85–0xdba88` · `0xdbdde–0xdbde0` · `0xdbeca–0xdbecc`
`0xdbf8b–0xdbf8c` · `0xdc073–0xdc074` · `0xdd0c7–0xdd0c8` · `0xdd1bf–0xdd1c0` · `0xdd2a6–0xdd2a8` · `0xdd363–0xdd364` · `0xdd447–0xdd448`
`0xdd4f9–0xdd4fc` · `0xdd5a2–0xdd5a4` · `0xdd646–0xdd648` · `0xdd723–0xdd724` · `0xdd7e9–0xdd7ec` · `0xdd925–0xdd928` · `0xddcc7–0xddcc8`
`0xde8e5–0xde8e8` · `0xdf095–0xdf096` · `0xdf3ac–0xdf3b6` · `0xdf7b7–0xdf7b8` · `0xe1cf9–0xe1cfa` · `0xe1f6d–0xe1f6e` · `0xe224f–0xe2250`
`0xe2b1d–0xe2b20` · `0xe32a9–0xe32aa` · `0xe386d–0xe3870`

</details>

### Unmeasured library catalog entries

<details>
<summary>901 entries supplied by original-copy ranges</summary>

| Original range | Bytes | Family | Catalog name |
|---|---|---|---|
| `0xb0acc–0xb0adc` | 16 | unattributed-runtime | `FUN_000b0acc` |
| `0xb0aec–0xb0b03` | 23 | unattributed-runtime | `FUN_000b0aec` |
| `0xb0b03–0xb0b36` | 51 | unattributed-runtime | `FUN_000b0b03` |
| `0xb0b36–0xb0bec` | 182 | unattributed-runtime | `FUN_000b0b36` |
| `0xb0bec–0xb0cef` | 259 | unattributed-runtime | `FUN_000b0bec` |
| `0xb0cef–0xb0d1e` | 47 | unattributed-runtime | `FUN_000b0cef` |
| `0xb0d1e–0xb0d35` | 23 | unattributed-runtime | `crt_fopen` |
| `0xb0dcd–0xb0f7e` | 433 | unattributed-runtime | `crt_fread` |
| `0xb0f7e–0xb0fab` | 45 | unattributed-runtime | `crt_fclose` |
| `0xb0fab–0xb0fd1` | 38 | watcom-identified | `__shutdown_stream` |
| `0xb0fd1–0xb0fe1` | 16 | unattributed-runtime | `FUN_000b0fd1` |
| `0xb0fe1–0xb105a` | 121 | unattributed-runtime | `FUN_000b0fe1` |
| `0xb105a–0xb1101` | 167 | unattributed-runtime | `FUN_000b105a` |
| `0xb1101–0xb1123` | 34 | unattributed-runtime | `FUN_000b1101` |
| `0xb1123–0xb1312` | 495 | unattributed-runtime | `FUN_000b1123` |
| `0xb1312–0xb1346` | 52 | watcom-identified | `ftell` |
| `0xb1346–0xb138d` | 71 | unattributed-runtime | `FUN_000b1346` |
| `0xb138d–0xb14e0` | 339 | unattributed-runtime | `crt_fseek` |
| `0xb14e0–0xb14f9` | 25 | watcom-identified | `strlen` |
| `0xb14f9–0xb151e` | 37 | watcom-identified | `strcpy` |
| `0xb151e–0xb1557` | 57 | watcom-identified | `strcat` |
| `0xb1560–0xb1582` | 34 | watcom-identified | `memset` |
| `0xb1595–0xb16c5` | 304 | unattributed-runtime | `FUN_000b1595` |
| `0xb16c5–0xb1739` | 116 | unattributed-runtime | `FUN_000b16c5` |
| `0xb1739–0xb1794` | 91 | unattributed-runtime | `crt_getenv` |
| `0xb1794–0xb1809` | 117 | unattributed-runtime | `FUN_000b1794` |
| `0xb1809–0xb186c` | 99 | unattributed-runtime | `FUN_000b1809` |
| `0xb186c–0xb18a1` | 53 | unattributed-runtime | `crt_strncmp` |
| `0xb18a1–0xb19e7` | 326 | unattributed-runtime | `FUN_000b18a1` |
| `0xb19ea–0xb1a03` | 25 | unattributed-runtime | `FUN_000b19ea` |
| `0xb1a03–0xb1a08` | 5 | unattributed-runtime | `FUN_000b1a03` |
| `0xb1a08–0xb1a60` | 88 | unattributed-runtime | `FUN_000b1a08` |
| `0xb1a60–0xb1af5` | 149 | unattributed-runtime | `fputs` |
| `0xb1af5–0xb1b1a` | 37 | unattributed-runtime | `FUN_000b1af5` |
| `0xb1b1a–0xb1b51` | 55 | watcom-identified | `time` |
| `0xb1b51–0xb1b57` | 6 | unattributed-runtime | `FUN_000b1b51` |
| `0xb1b57–0xb1b79` | 34 | watcom-identified | `crt_rand` |
| `0xb1b79–0xb1b89` | 16 | watcom-identified | `FUN_000b1b79` |
| `0xb1b89–0xb1bbc` | 51 | watcom-identified | `puts` |
| `0xb1bbc–0xb1bbd` | 1 | unattributed-runtime | `FUN_000b1bbc` |
| `0xb1bbd–0xb1bd7` | 26 | unattributed-runtime | `crt_exit` |
| `0xb1bd7–0xb1bf0` | 25 | unattributed-runtime | `FUN_000b1bd7` |
| `0xb1bf0–0xb1c2c` | 60 | unattributed-runtime | `FUN_000b1bf0` |
| `0xb1c2c–0xb1ccc` | 160 | scitech-uvbelib | `FUN_000b1c2c` |
| `0xb1ccc–0xb1e5f` | 403 | scitech-uvbelib | `FUN_000b1ccc` |
| `0xb1e60–0xb1f47` | 231 | scitech-uvbelib | `FUN_000b1e60` |
| `0xb1f48–0xb1fc8` | 128 | scitech-uvbelib | `FUN_000b1f48` |
| `0xb1fc8–0xb2008` | 64 | scitech-uvbelib | `FUN_000b1fc8` |
| `0xb2050–0xb20b3` | 99 | scitech-uvbelib | `FUN_000b2050` |
| `0xb2534–0xb253a` | 6 | scitech-uvbelib | `FUN_000b2534` |
| `0xb253c–0xb2542` | 6 | scitech-uvbelib | `FUN_000b253c` |
| `0xb2544–0xb254a` | 6 | scitech-uvbelib | `FUN_000b2544` |
| `0xb254c–0xb2552` | 6 | scitech-uvbelib | `FUN_000b254c` |
| `0xb2554–0xb2556` | 2 | watcom-identified | `_entry` |
| `0xb25ca–0xb25ce` | 4 | unattributed-runtime | `FUN_000b25ca` |
| `0xb25ce–0xb27e8` | 538 | unattributed-runtime | `FUN_000b25ce` |
| `0xb27e8–0xb2820` | 56 | watcom-identified | `__do_exit_with_msg__` |
| `0xb2820–0xb2829` | 9 | unattributed-runtime | `fvf_restore_ds` |
| `0xb2829–0xb2852` | 41 | watcom-identified | `memcpy` |
| `0xb2860–0xb290c` | 172 | unattributed-runtime | `FUN_000b2860` |
| `0xb290c–0xb292a` | 30 | unattributed-runtime | `FUN_000b290c` |
| `0xb292a–0xb294c` | 34 | unattributed-runtime | `crt_open` |
| `0xb294c–0xb2b28` | 476 | unattributed-runtime | `FUN_000b294c` |
| `0xb2b94–0xb2ba2` | 14 | unattributed-runtime | `crt_close` |
| `0xb2ba2–0xb2bb0` | 14 | unattributed-runtime | `crt_plib_free` |
| `0xb2bb0–0xb2c0e` | 94 | unattributed-runtime | `FUN_000b2bb0` |
| `0xb2c0e–0xb2c2c` | 30 | watcom-identified | `strrchr` |
| `0xb2c2c–0xb2d45` | 281 | unattributed-runtime | `crt_read` |
| `0xb2d5f–0xb2daa` | 75 | unattributed-runtime | `crt_lseek` |
| `0xb2daa–0xb2ddb` | 49 | unattributed-runtime | `crt_strncpy` |
| `0xb2de9–0xb2dfb` | 18 | watcom-identified | `toupper` |
| `0xb2dfb–0xb2e10` | 21 | unattributed-runtime | `FUN_000b2dfb` |
| `0xb2e10–0xb2e51` | 65 | unattributed-runtime | `FUN_000b2e10` |
| `0xb379b–0xb37ac` | 17 | hmi-sos | `sosDIGIStart_Start` |
| `0xb37ac–0xb3dc0` | 1556 | hmi-sos | `sosDIGIStartSample` |
| `0xb3dc0–0xb3e6d` | 173 | hmi-sos | `sosDIGIStopSample` |
| `0xb3e6d–0xb41d5` | 872 | hmi-sos | `sosDIGIContinueSample` |
| `0xb41d5–0xb41e6` | 17 | hmi-sos | `sosDIGIStart_End` |
| `0xb4f5b–0xb4f6c` | 17 | hmi-sos | `sosDIGICntl_Start` |
| `0xb5167–0xb51ca` | 99 | hmi-sos | `sosDIGIGetBytesProcessed` |
| `0xb5231–0xb52b4` | 131 | hmi-sos | `sosDIGISetSampleVolume` |
| `0xb5577–0xb55a7` | 48 | hmi-sos | `sosDIGISetMasterVolume` |
| `0xb55a7–0xb55b8` | 17 | hmi-sos | `sosDIGICntl_End` |
| `0xb55b8–0xb560f` | 87 | unattributed-runtime | `FUN_000b55b8` |
| `0xb560f–0xb569a` | 139 | unattributed-runtime | `FUN_000b560f` |
| `0xb569a–0xb56c9` | 47 | unattributed-runtime | `FUN_000b569a` |
| `0xb56c9–0xb5784` | 187 | unattributed-runtime | `FUN_000b56c9` |
| `0xb5784–0xb5852` | 206 | unattributed-runtime | `fputc` |
| `0xb5854–0xb588a` | 54 | unattributed-runtime | `FUN_000b5854` |
| `0xb588a–0xb5892` | 8 | unattributed-runtime | `FUN_000b588a` |
| `0xb5892–0xb58a1` | 15 | unattributed-runtime | `FUN_000b5892` |
| `0xb58a1–0xb58aa` | 9 | unattributed-runtime | `FUN_000b58a1` |
| `0xb58aa–0xb58b5` | 11 | unattributed-runtime | `FUN_000b58aa` |
| `0xb58b5–0xb58c7` | 18 | unattributed-runtime | `FUN_000b58b5` |
| `0xb58c7–0xb58f1` | 42 | unattributed-runtime | `FUN_000b58c7` |
| `0xb58f1–0xb58f9` | 8 | unattributed-runtime | `FUN_000b58f1` |
| `0xb58f9–0xb5935` | 60 | unattributed-runtime | `FUN_000b58f9` |
| `0xb5935–0xb595a` | 37 | unattributed-runtime | `FUN_000b5935` |
| `0xb595a–0xb5965` | 11 | unattributed-runtime | `FUN_000b595a` |
| `0xb5966–0xb5993` | 45 | unattributed-runtime | `FUN_000b5966` |
| `0xb5993–0xb59b3` | 32 | watcom-identified | `_dos_close` |
| `0xb59b6–0xb59d9` | 35 | unattributed-runtime | `FUN_000b59b6` |
| `0xb59d9–0xb59fc` | 35 | unattributed-runtime | `FUN_000b59d9` |
| `0xb5a0a–0xb5a1c` | 18 | watcom-identified | `tolower` |
| `0xb5a1c–0xb5a2d` | 17 | hmi-sos | `sosDIGIInit_Start` |
| `0xb5a2d–0xb5bd7` | 426 | hmi-sos | `FUN_000b5a2d` |
| `0xb5bd7–0xb5d81` | 426 | hmi-sos | `FUN_000b5bd7` |
| `0xb5d81–0xb5ded` | 108 | hmi-sos | `sosDIGIInitSystem` |
| `0xb5ded–0xb5e19` | 44 | hmi-sos | `sosDIGIUnInitSystem` |
| `0xb5e19–0xb66d2` | 2233 | hmi-sos | `sosDIGIInitDriver` |
| `0xb66d2–0xb6917` | 581 | hmi-sos | `sosDIGIUnInitDriver` |
| `0xb6917–0xb69ef` | 216 | hmi-sos | `FUN_000b6917` |
| `0xb69ef–0xb6b06` | 279 | hmi-sos | `FUN_000b69ef` |
| `0xb6b06–0xb6b7d` | 119 | hmi-sos | `FUN_000b6b06` |
| `0xb6b7d–0xb6b8e` | 17 | hmi-sos | `sosDIGIInit_End` |
| `0xb6b8e–0xb6b9f` | 17 | hmi-sos | `sosDIGICaps_Start` |
| `0xb6b9f–0xb6c4d` | 174 | hmi-sos | `FUN_000b6b9f` |
| `0xb6c4d–0xb6c5e` | 17 | hmi-sos | `sosDIGICaps_End` |
| `0xb6c5e–0xb6c6f` | 17 | hmi-sos | `sosDIGIDone_Start` |
| `0xb6c6f–0xb6cc5` | 86 | hmi-sos | `sosDIGISampleDone` |
| `0xb6d3f–0xb6d50` | 17 | hmi-sos | `sosDIGIDone_End` |
| `0xb6d50–0xb6d8a` | 58 | watcom-identified | `sqrt` |
| `0xb6d8c–0xb6dca` | 62 | watcom-identified | `__@DSQRT` |
| `0xb6dca–0xb6de7` | 29 | unattributed-runtime | `__CHP` |
| `0xb6de8–0xb6ded` | 5 | unattributed-runtime | `__sys_init_387_emulator` |
| `0xb6ded–0xb6df2` | 5 | unattributed-runtime | `thunk_FUN_000c6d8d` |
| `0xb6df2–0xb6e00` | 14 | unattributed-runtime | `crt_malloc` |
| `0xb6e00–0xb6eee` | 238 | unattributed-runtime | `FUN_000b6e00` |
| `0xb6eee–0xb6f11` | 35 | watcom-identified | `int386x` |
| `0xb6f11–0xb6f28` | 23 | unattributed-runtime | `FUN_000b6f11` |
| `0xb6f28–0xb6f4f` | 39 | unattributed-runtime | `FUN_000b6f28` |
| `0xb6f4f–0xb6fa1` | 82 | watcom-identified | `memmove` |
| `0xb6fa1–0xb6fd1` | 48 | unattributed-runtime | `FUN_000b6fa1` |
| `0xb6fd1–0xb6fec` | 27 | unattributed-runtime | `FUN_000b6fd1` |
| `0xb6fec–0xb6ff1` | 5 | unattributed-runtime | `thunk_FUN_000c7ad1` |
| `0xb6ff1–0xb6ffb` | 10 | unattributed-runtime | `FUN_000b6ff1` |
| `0xb6ffb–0xb7003` | 8 | unattributed-runtime | `FUN_000b6ffb` |
| `0xb7004–0xb7009` | 5 | unattributed-runtime | `FUN_000b7004` |
| `0xb7009–0xb700e` | 5 | unattributed-runtime | `FUN_000b7009` |
| `0xb700e–0xb7021` | 19 | unattributed-runtime | `FUN_000b700e` |
| `0xb7038–0xb705d` | 37 | catalog-data | `FUN_000b7038` |
| `0xb705d–0xb70af` | 82 | unattributed-runtime | `FUN_000b705d` |
| `0xb70af–0xb70e4` | 53 | unattributed-runtime | `FUN_000b70af` |
| `0xb7100–0xb715c` | 92 | unattributed-runtime | `FUN_000b7100` |
| `0xb715c–0xb7187` | 43 | unattributed-runtime | `FUN_000b715c` |
| `0xb7187–0xb71ad` | 38 | unattributed-runtime | `FUN_000b7187` |
| `0xb71ad–0xb720d` | 96 | unattributed-runtime | `FUN_000b71ad` |
| `0xb720d–0xb75bb` | 942 | unattributed-runtime | `FUN_000b720d` |
| `0xb75bc–0xb75f9` | 61 | unattributed-runtime | `FUN_000b75bc` |
| `0xb75f9–0xb7697` | 158 | unattributed-runtime | `FUN_000b75f9` |
| `0xb769d–0xb76b2` | 21 | unattributed-runtime | `FUN_000b769d` |
| `0xb76b6–0xb76bf` | 9 | unattributed-runtime | `FUN_000b76b6` |
| `0xb76c0–0xb7702` | 66 | unattributed-runtime | `crt_wcpp_2_dtor_array` |
| `0xb7702–0xb770d` | 11 | unattributed-runtime | `FUN_000b7702` |
| `0xb7716–0xb7720` | 10 | unattributed-runtime | `FUN_000b7716` |
| `0xb7720–0xb774c` | 44 | unattributed-runtime | `FUN_000b7720` |
| `0xb774c–0xb775f` | 19 | watcom-identified | `FUN_000b774c` |
| `0xb775f–0xb7772` | 19 | watcom-identified | `FUN_000b775f` |
| `0xb778a–0xb77cf` | 69 | watcom-identified | `strncat` |
| `0xb8190–0xb81eb` | 91 | renderer-geometry-images | `FUN_000b8190` |
| `0xb8b38–0xb8ddb` | 675 | renderer-geometry-images | `lib3d_b8b38` |
| `0xbadb4–0xbb0a0` | 748 | renderer-geometry-images | `gap_badb4` |
| `0xbc908–0xbc918` | 16 | renderer-geometry-images | `FUN_000bc908` |
| `0xbc918–0xbc95f` | 71 | renderer-geometry-images | `FUN_000bc918` |
| `0xbc95f–0xbc983` | 36 | renderer-geometry-images | `FUN_000bc95f` |
| `0xbc983–0xbc996` | 19 | renderer-geometry-images | `FUN_000bc983` |
| `0xbc996–0xbcbcf` | 569 | renderer-geometry-images | `FUN_000bc996` |
| `0xbeb60–0xbeb93` | 51 | renderer-geometry-images | `FUN_000beb60` |
| `0xbeb94–0xbedf2` | 606 | renderer-geometry-images | `FUN_000beb94` |
| `0xbedf4–0xbf2f0` | 1276 | renderer-geometry-images | `FUN_000bedf4` |
| `0xbf2f0–0xbf427` | 311 | renderer-geometry-images | `FUN_000bf2f0` |
| `0xbf428–0xbf4c2` | 154 | renderer-geometry-images | `FUN_000bf428` |
| `0xbf4c4–0xbf5e4` | 288 | renderer-geometry-images | `FUN_000bf4c4` |
| `0xbf5e4–0xbf6c0` | 220 | renderer-geometry-images | `FUN_000bf5e4` |
| `0xbf6c0–0xbf885` | 453 | renderer-geometry-images | `FUN_000bf6c0` |
| `0xbf888–0xbf91f` | 151 | renderer-geometry-images | `FUN_000bf888` |
| `0xbf920–0xbf9c4` | 164 | renderer-geometry-images | `FUN_000bf920` |
| `0xbfa1c–0xbfb70` | 340 | renderer-geometry-images | `FUN_000bfa1c` |
| `0xbfb70–0xbfbd0` | 96 | renderer-geometry-images | `FUN_000bfb70` |
| `0xbfbd0–0xbfc95` | 197 | renderer-geometry-images | `FUN_000bfbd0` |
| `0xbfca0–0xbfd59` | 185 | renderer-geometry-images | `FUN_000bfca0` |
| `0xbfff4–0xc00c5` | 209 | renderer-geometry-images | `FUN_000bfff4` |
| `0xc00c8–0xc0152` | 138 | renderer-geometry-images | `FUN_000c00c8` |
| `0xc0154–0xc01f4` | 160 | renderer-geometry-images | `FUN_000c0154` |
| `0xc01f4–0xc0381` | 397 | renderer-geometry-images | `FUN_000c01f4` |
| `0xc0384–0xc04a7` | 291 | renderer-geometry-images | `FUN_000c0384` |
| `0xc04b8–0xc065a` | 418 | renderer-geometry-images | `FUN_000c04b8` |
| `0xc065c–0xc0a56` | 1018 | renderer-geometry-images | `FUN_000c065c` |
| `0xc0a56–0xc0ab8` | 98 | unattributed-runtime | `FUN_000c0a56` |
| `0xc0ab8–0xc0adf` | 39 | unattributed-runtime | `FUN_000c0ab8` |
| `0xc0adf–0xc0d8e` | 687 | unattributed-runtime | `FUN_000c0adf` |
| `0xc0d8e–0xc0ece` | 320 | unattributed-runtime | `FUN_000c0d8e` |
| `0xc0ece–0xc0f31` | 99 | unattributed-runtime | `FUN_000c0ece` |
| `0xc0f31–0xc0f57` | 38 | unattributed-runtime | `FUN_000c0f31` |
| `0xc0f57–0xc0f88` | 49 | unattributed-runtime | `FUN_000c0f57` |
| `0xc0f88–0xc0fea` | 98 | unattributed-runtime | `FUN_000c0f88` |
| `0xc0fea–0xc10cd` | 227 | unattributed-runtime | `FUN_000c0fea` |
| `0xc10cd–0xc10e8` | 27 | unattributed-runtime | `FUN_000c10cd` |
| `0xc10e8–0xc1593` | 1195 | unattributed-runtime | `FUN_000c10e8` |
| `0xc1593–0xc15b3` | 32 | unattributed-runtime | `FUN_000c1593` |
| `0xc15b3–0xc15be` | 11 | unattributed-runtime | `FUN_000c15b3` |
| `0xc15be–0xc15c2` | 4 | unattributed-runtime | `FUN_000c15be` |
| `0xc15d2–0xc15de` | 12 | unattributed-runtime | `FUN_000c15d2` |
| `0xc15de–0xc15e5` | 7 | unattributed-runtime | `FUN_000c15de` |
| `0xc15f0–0xc1693` | 163 | unattributed-runtime | `FUN_000c15f0` |
| `0xc1693–0xc16ca` | 55 | watcom-identified | `__freefp` |
| `0xc16ca–0xc16e8` | 30 | unattributed-runtime | `FUN_000c16ca` |
| `0xc16e8–0xc171b` | 51 | watcom-identified | `__chktty` |
| `0xc171b–0xc179b` | 128 | unattributed-runtime | `FUN_000c171b` |
| `0xc179b–0xc17c6` | 43 | watcom-identified | `__qread` |
| `0xc17c6–0xc17cc` | 6 | unattributed-runtime | `FUN_000c17c6` |
| `0xc17cc–0xc1890` | 196 | unattributed-runtime | `FUN_000c17cc` |
| `0xc1890–0xc18c5` | 53 | unattributed-runtime | `FUN_000c1890` |
| `0xc18c5–0xc18d3` | 14 | unattributed-runtime | `FUN_000c18c5` |
| `0xc18d3–0xc1aa1` | 462 | unattributed-runtime | `FUN_000c18d3` |
| `0xc1aa1–0xc1ab3` | 18 | unattributed-runtime | `FUN_000c1aa1` |
| `0xc1ac0–0xc1af1` | 49 | watcom-identified | `__STOSB` |
| `0xc1af7–0xc1b63` | 108 | watcom-identified | `__STOSD` |
| `0xc1b63–0xc1bb8` | 85 | unattributed-runtime | `FUN_000c1b63` |
| `0xc1bb8–0xc1c5c` | 164 | unattributed-runtime | `FUN_000c1bb8` |
| `0xc1c5c–0xc1c7e` | 34 | unattributed-runtime | `FUN_000c1c5c` |
| `0xc1c7e–0xc1cf2` | 116 | unattributed-runtime | `FUN_000c1c7e` |
| `0xc1cf2–0xc1d12` | 32 | unattributed-runtime | `FUN_000c1cf2` |
| `0xc1d12–0xc1da9` | 151 | unattributed-runtime | `FUN_000c1d12` |
| `0xc1da9–0xc1e6a` | 193 | watcom-identified | `__getctime` |
| `0xc1e6a–0xc1fc2` | 344 | unattributed-runtime | `FUN_000c1e6a` |
| `0xc1fd0–0xc1ff6` | 38 | unattributed-runtime | `FUN_000c1fd0` |
| `0xc208c–0xc20b8` | 44 | unattributed-runtime | `FUN_000c208c` |
| `0xc20b8–0xc2100` | 72 | unattributed-runtime | `FUN_000c20b8` |
| `0xc2100–0xc2142` | 66 | unattributed-runtime | `FUN_000c2100` |
| `0xc2144–0xc21b1` | 109 | unattributed-runtime | `FUN_000c2144` |
| `0xc21b4–0xc21ff` | 75 | unattributed-runtime | `FUN_000c21b4` |
| `0xc2240–0xc228b` | 75 | unattributed-runtime | `FUN_000c2240` |
| `0xc22e4–0xc2387` | 163 | unattributed-runtime | `FUN_000c22e4` |
| `0xc252c–0xc2568` | 60 | unattributed-runtime | `FUN_000c252c` |
| `0xc2568–0xc25d6` | 110 | unattributed-runtime | `FUN_000c2568` |
| `0xc2600–0xc26eb` | 235 | unattributed-runtime | `FUN_000c2600` |
| `0xc26ec–0xc280d` | 289 | unattributed-runtime | `FUN_000c26ec` |
| `0xc2810–0xc2823` | 19 | unattributed-runtime | `FUN_000c2810` |
| `0xc2859–0xc286b` | 18 | unattributed-runtime | `FUN_000c2859` |
| `0xc2880–0xc2897` | 23 | unattributed-runtime | `FUN_000c2880` |
| `0xc28ac–0xc28d2` | 38 | unattributed-runtime | `FUN_000c28ac` |
| `0xc28d2–0xc28f8` | 38 | unattributed-runtime | `FUN_000c28d2` |
| `0xc28f8–0xc2918` | 32 | unattributed-runtime | `FUN_000c28f8` |
| `0xc2918–0xc291b` | 3 | unattributed-runtime | `FUN_000c2918` |
| `0xc2d18–0xc2d2e` | 22 | unattributed-runtime | `FUN_000c2d18` |
| `0xc2d2e–0xc2dc1` | 147 | unattributed-runtime | `FUN_000c2d2e` |
| `0xc2dc1–0xc2dc8` | 7 | unattributed-runtime | `FUN_000c2dc1` |
| `0xc2dd0–0xc2df3` | 35 | unattributed-runtime | `crt_printf` |
| `0xc2df3–0xc2e4c` | 89 | watcom-identified | `__CMain` |
| `0xc2e4c–0xc2e97` | 75 | unattributed-runtime | `FUN_000c2e4c` |
| `0xc2e97–0xc2ee6` | 79 | unattributed-runtime | `FUN_000c2e97` |
| `0xc2ee6–0xc2ee7` | 1 | unattributed-runtime | `FUN_000c2ee6` |
| `0xc2ee7–0xc2fab` | 196 | unattributed-runtime | `FUN_000c2ee7` |
| `0xc2fab–0xc3090` | 229 | unattributed-runtime | `FUN_000c2fab` |
| `0xc3090–0xc30ac` | 28 | watcom-identified | `isatty` |
| `0xc30e3–0xc3153` | 112 | watcom-identified | `__set_errno_dos` |
| `0xc3153–0xc31a9` | 86 | unattributed-runtime | `FUN_000c3153` |
| `0xc31a9–0xc31bf` | 22 | unattributed-runtime | `FUN_000c31a9` |
| `0xc31c0–0xc3263` | 163 | unattributed-runtime | `FUN_000c31c0` |
| `0xc3268–0xc3373` | 267 | unattributed-runtime | `FUN_000c3268` |
| `0xc3373–0xc33a1` | 46 | watcom-identified | `int386` |
| `0xc33a1–0xc33d3` | 50 | unattributed-runtime | `crt_fmemcpy` |
| `0xc33e0–0xc34aa` | 202 | unattributed-runtime | `FUN_000c33e0` |
| `0xc34aa–0xc34c7` | 29 | unattributed-runtime | `FUN_000c34aa` |
| `0xc352d–0xc3564` | 55 | watcom-identified | `__flushall` |
| `0xc3564–0xc357f` | 27 | unattributed-runtime | `FUN_000c3564` |
| `0xc3580–0xc35d4` | 84 | unattributed-runtime | `FUN_000c3580` |
| `0xc35d4–0xc35fc` | 40 | unattributed-runtime | `FUN_000c35d4` |
| `0xc362c–0xc3775` | 329 | unattributed-runtime | `FUN_000c362c` |
| `0xc3775–0xc377d` | 8 | unattributed-runtime | `FUN_000c3775` |
| `0xc377d–0xc3788` | 11 | unattributed-runtime | `FUN_000c377d` |
| `0xc3793–0xc37a8` | 21 | unattributed-runtime | `FUN_000c3793` |
| `0xc37ac–0xc37d1` | 37 | watcom-identified | `__wcpp_4_base_register` |
| `0xc37d1–0xc37df` | 14 | unattributed-runtime | `FUN_000c37d1` |
| `0xc37ef–0xc37fa` | 11 | unattributed-runtime | `FUN_000c37ef` |
| `0xc37fa–0xc3a12` | 536 | unattributed-runtime | `FUN_000c37fa` |
| `0xc3a12–0xc3aef` | 221 | unattributed-runtime | `FUN_000c3a12` |
| `0xc3aef–0xc3b26` | 55 | unattributed-runtime | `FUN_000c3aef` |
| `0xc3b26–0xc3bb3` | 141 | unattributed-runtime | `FUN_000c3b26` |
| `0xc3bb3–0xc3ccc` | 281 | unattributed-runtime | `FUN_000c3bb3` |
| `0xc3ccc–0xc3d37` | 107 | unattributed-runtime | `FUN_000c3ccc` |
| `0xc3d37–0xc3d7b` | 68 | unattributed-runtime | `FUN_000c3d37` |
| `0xc3d7b–0xc3e81` | 262 | unattributed-runtime | `FUN_000c3d7b` |
| `0xc3e81–0xc41c4` | 835 | unattributed-runtime | `FUN_000c3e81` |
| `0xc41c4–0xc43ed` | 553 | unattributed-runtime | `FUN_000c41c4` |
| `0xc43ed–0xc441c` | 47 | unattributed-runtime | `FUN_000c43ed` |
| `0xc441c–0xc4443` | 39 | unattributed-runtime | `FUN_000c441c` |
| `0xc4444–0xc4457` | 19 | unattributed-runtime | `__doserror` |
| `0xc4457–0xc4468` | 17 | hmi-sos | `sosDIGIErr_Start` |
| `0xc448d–0xc449e` | 17 | hmi-sos | `sosDIGIErr_End` |
| `0xc44a0–0xc44a1` | 1 | hmi-sos | `sosDIGIDrv_Start` |
| `0xc44a1–0xc44ce` | 45 | hmi-sos | `FUN_000c44a1` |
| `0xc44ce–0xc44fb` | 45 | hmi-sos | `FUN_000c44ce` |
| `0xc44fb–0xc457f` | 132 | hmi-sos | `FUN_000c44fb` |
| `0xc457f–0xc45b7` | 56 | hmi-sos | `FUN_000c457f` |
| `0xc45b7–0xc4610` | 89 | hmi-sos | `FUN_000c45b7` |
| `0xc4610–0xc4640` | 48 | hmi-sos | `FUN_000c4610` |
| `0xc4640–0xc4676` | 54 | hmi-sos | `FUN_000c4640` |
| `0xc4676–0xc46a1` | 43 | hmi-sos | `FUN_000c4676` |
| `0xc46d6–0xc4724` | 78 | hmi-sos | `FUN_000c46d6` |
| `0xc4724–0xc4747` | 35 | hmi-sos | `FUN_000c4724` |
| `0xc482c–0xc484f` | 35 | hmi-sos | `FUN_000c482c` |
| `0xc484f–0xc48a2` | 83 | hmi-sos | `FUN_000c484f` |
| `0xc48a2–0xc48d7` | 53 | hmi-sos | `FUN_000c48a2` |
| `0xc48d7–0xc4900` | 41 | hmi-sos | `FUN_000c48d7` |
| `0xc4900–0xc4926` | 38 | hmi-sos | `FUN_000c4900` |
| `0xc4926–0xc494d` | 39 | hmi-sos | `FUN_000c4926` |
| `0xc4977–0xc49ac` | 53 | hmi-sos | `FUN_000c4977` |
| `0xc49ac–0xc49e1` | 53 | hmi-sos | `FUN_000c49ac` |
| `0xc4aa0–0xc4ad5` | 53 | hmi-sos | `FUN_000c4aa0` |
| `0xc4b00–0xc4b1d` | 29 | hmi-sos | `FUN_000c4b00` |
| `0xc4b1d–0xc4b5e` | 65 | hmi-sos | `FUN_000c4b1d` |
| `0xc4b5e–0xc4b8c` | 46 | hmi-sos | `FUN_000c4b5e` |
| `0xc4b8c–0xc4bf8` | 108 | hmi-sos | `FUN_000c4b8c` |
| `0xc4bf8–0xc4c45` | 77 | hmi-sos | `FUN_000c4bf8` |
| `0xc4c45–0xc4cc5` | 128 | hmi-sos | `FUN_000c4c45` |
| `0xc4cc5–0xc4cef` | 42 | hmi-sos | `FUN_000c4cc5` |
| `0xc4cf7–0xc4d34` | 61 | hmi-sos | `FUN_000c4cf7` |
| `0xc4d34–0xc4d71` | 61 | hmi-sos | `FUN_000c4d34` |
| `0xc4d71–0xc4d72` | 1 | hmi-sos | `sosDIGIDrv_End` |
| `0xc4d72–0xc4d83` | 17 | hmi-sos | `sosDIGILoad_Start` |
| `0xc4d83–0xc4fa5` | 546 | hmi-sos | `FUN_000c4d83` |
| `0xc4fa5–0xc5077` | 210 | hmi-sos | `FUN_000c4fa5` |
| `0xc5077–0xc5251` | 474 | hmi-sos | `FUN_000c5077` |
| `0xc5251–0xc52e6` | 149 | hmi-sos | `sosDIGIUnLoadTimer` |
| `0xc5303–0xc5314` | 17 | hmi-sos | `sosDIGILoad_End` |
| `0xc5314–0xc5325` | 17 | hmi-sos | `sosDIGIPlyng_Start` |
| `0xc5382–0xc5393` | 17 | hmi-sos | `sosDIGIPlyng_End` |
| `0xc5393–0xc53a4` | 17 | hmi-sos | `sosDIGIRate_Start` |
| `0xc5400–0xc5411` | 17 | hmi-sos | `sosDIGIRate_End` |
| `0xc5411–0xc5422` | 17 | hmi-sos | `sosDIGITmr_Start` |
| `0xc5aad–0xc5b73` | 198 | hmi-sos | `sosTIMERHandler` |
| `0xc5b73–0xc5b89` | 22 | hmi-sos | `FUN_000c5b73` |
| `0xc5b89–0xc5b9a` | 17 | hmi-sos | `sosDIGITmr_End` |
| `0xc5b9a–0xc5bab` | 17 | hmi-sos | `sosDIGIDetec_Start` |
| `0xc685f–0xc6870` | 17 | hmi-sos | `sosDIGIDetec_End` |
| `0xc6870–0xc6871` | 1 | hmi-sos | `sosDIGITimer_Start` |
| `0xc6871–0xc68e3` | 114 | unattributed-runtime | `_sosTIMERDRVInterrupt` |
| `0xc6ad4–0xc6b16` | 66 | unattributed-runtime | `_sosTIMERDRVRestoreStack` |
| `0xc6b16–0xc6b17` | 1 | unattributed-runtime | `sosDIGITimer_End` |
| `0xc6b17–0xc6b5c` | 69 | watcom-identified | `_fstrcpy` |
| `0xc6b5c–0xc6bee` | 146 | unattributed-runtime | `FUN_000c6b5c` |
| `0xc6bee–0xc6c07` | 25 | unattributed-runtime | `FUN_000c6bee` |
| `0xc6c08–0xc6c38` | 48 | watcom-identified | `__sys_init_387_emulator` |
| `0xc6c38–0xc6d03` | 203 | unattributed-runtime | `FUN_000c6c38` |
| `0xc6d03–0xc6d20` | 29 | unattributed-runtime | `FUN_000c6d03` |
| `0xc6d20–0xc6d6d` | 77 | unattributed-runtime | `FUN_000c6d20` |
| `0xc6d6d–0xc6d8d` | 32 | unattributed-runtime | `FUN_000c6d6d` |
| `0xc6d8d–0xc6e07` | 122 | unattributed-runtime | `FUN_000c6d8d` |
| `0xc6e07–0xc6e42` | 59 | unattributed-runtime | `FUN_000c6e07` |
| `0xc6e42–0xc6e63` | 33 | unattributed-runtime | `FUN_000c6e42` |
| `0xc6e63–0xc6e6c` | 9 | unattributed-runtime | `FUN_000c6e63` |
| `0xc6e6c–0xc6e74` | 8 | unattributed-runtime | `FUN_000c6e6c` |
| `0xc6e74–0xc6ea3` | 47 | unattributed-runtime | `FUN_000c6e74` |
| `0xc6ead–0xc6eed` | 64 | unattributed-runtime | `FUN_000c6ead` |
| `0xc6eed–0xc6f2e` | 65 | unattributed-runtime | `FUN_000c6eed` |
| `0xc6f2e–0xc6f8c` | 94 | unattributed-runtime | `FUN_000c6f2e` |
| `0xc70a6–0xc711a` | 116 | unattributed-runtime | `FUN_000c70a6` |
| `0xc711a–0xc7165` | 75 | watcom-identified | `__LastFree` |
| `0xc7165–0xc7237` | 210 | unattributed-runtime | `FUN_000c7165` |
| `0xc7237–0xc7306` | 207 | unattributed-runtime | `FUN_000c7237` |
| `0xc7306–0xc7461` | 347 | unattributed-runtime | `FUN_000c7306` |
| `0xc7461–0xc74d7` | 118 | unattributed-runtime | `FUN_000c7461` |
| `0xc74d7–0xc74da` | 3 | unattributed-runtime | `FUN_000c74d7` |
| `0xc74da–0xc7512` | 56 | watcom-identified | `__int386x` |
| `0xc7512–0xc7537` | 37 | unattributed-runtime | `FUN_000c7512` |
| `0xc75b8–0xc75bb` | 3 | unattributed-runtime | `FUN_000c75b8` |
| `0xc78b8–0xc7aa3` | 491 | unattributed-runtime | `FUN_000c78b8` |
| `0xc7aa3–0xc7ad1` | 46 | unattributed-runtime | `FUN_000c7aa3` |
| `0xc7ad1–0xc7b0d` | 60 | unattributed-runtime | `FUN_000c7ad1` |
| `0xc7b10–0xc7b18` | 8 | unattributed-runtime | `FUN_000c7b10` |
| `0xc7b18–0xc7b3a` | 34 | unattributed-runtime | `FUN_000c7b18` |
| `0xc7b3a–0xc7b43` | 9 | unattributed-runtime | `FUN_000c7b3a` |
| `0xc7b43–0xc7b4e` | 11 | unattributed-runtime | `FUN_000c7b43` |
| `0xc7b4e–0xc7b87` | 57 | unattributed-runtime | `FUN_000c7b4e` |
| `0xc7ba8–0xc7be8` | 64 | unattributed-runtime | `FUN_000c7ba8` |
| `0xc7be8–0xc7c46` | 94 | unattributed-runtime | `FUN_000c7be8` |
| `0xc7c46–0xc7c61` | 27 | renderer-rasterizer | `IF@DASIN` |
| `0xc7c74–0xc7c7e` | 10 | renderer-rasterizer | `FUN_000c7c74` |
| `0xc7c7e–0xc7ca2` | 36 | renderer-rasterizer | `FUN_000c7c7e` |
| `0xc7d84–0xc866e` | 2282 | renderer-rasterizer | `FUN_000c7d84` |
| `0xc86c0–0xc87b6` | 246 | renderer-rasterizer | `FUN_000c86c0` |
| `0xc87b8–0xc891a` | 354 | renderer-rasterizer | `FUN_000c87b8` |
| `0xc8a80–0xc8bbf` | 319 | renderer-rasterizer | `FUN_000c8a80` |
| `0xc8bc0–0xc8ce4` | 292 | renderer-rasterizer | `FUN_000c8bc0` |
| `0xc8ce4–0xc8ded` | 265 | renderer-rasterizer | `FUN_000c8ce4` |
| `0xc8df0–0xc8edc` | 236 | renderer-rasterizer | `FUN_000c8df0` |
| `0xc8edc–0xc8fb5` | 217 | renderer-rasterizer | `FUN_000c8edc` |
| `0xc8fb8–0xc92be` | 774 | renderer-rasterizer | `FUN_000c8fb8` |
| `0xc92ec–0xc9669` | 893 | renderer-rasterizer | `FUN_000c92ec` |
| `0xc9698–0xc9ad2` | 1082 | renderer-rasterizer | `FUN_000c9698` |
| `0xc9b00–0xc9f3a` | 1082 | renderer-rasterizer | `FUN_000c9b00` |
| `0xc9f68–0xca3a8` | 1088 | renderer-rasterizer | `FUN_000c9f68` |
| `0xca3d4–0xca814` | 1088 | renderer-rasterizer | `FUN_000ca3d4` |
| `0xca840–0xcabb4` | 884 | renderer-rasterizer | `FUN_000ca840` |
| `0xcabe0–0xcaf32` | 850 | renderer-rasterizer | `FUN_000cabe0` |
| `0xcaf60–0xcb26c` | 780 | renderer-rasterizer | `FUN_000caf60` |
| `0xcb298–0xcb578` | 736 | renderer-rasterizer | `FUN_000cb298` |
| `0xcb580–0xcb757` | 471 | renderer-rasterizer | `FUN_000cb580` |
| `0xcb758–0xcb94a` | 498 | renderer-rasterizer | `FUN_000cb758` |
| `0xcb94c–0xcbb3e` | 498 | renderer-rasterizer | `FUN_000cb94c` |
| `0xcbb40–0xcbd63` | 547 | renderer-rasterizer | `FUN_000cbb40` |
| `0xcbd64–0xcbf21` | 445 | renderer-rasterizer | `FUN_000cbd64` |
| `0xcbf24–0xcc106` | 482 | renderer-rasterizer | `FUN_000cbf24` |
| `0xcc108–0xcc2c2` | 442 | renderer-rasterizer | `FUN_000cc108` |
| `0xcc2c4–0xcc4a3` | 479 | renderer-rasterizer | `FUN_000cc2c4` |
| `0xcc4a4–0xcc645` | 417 | renderer-rasterizer | `FUN_000cc4a4` |
| `0xcc648–0xcc816` | 462 | renderer-rasterizer | `FUN_000cc648` |
| `0xcc818–0xcca0a` | 498 | renderer-rasterizer | `FUN_000cc818` |
| `0xcca0c–0xccbfa` | 494 | renderer-rasterizer | `FUN_000cca0c` |
| `0xccbfc–0xcce14` | 536 | renderer-rasterizer | `FUN_000ccbfc` |
| `0xcce14–0xccfc8` | 436 | renderer-rasterizer | `FUN_000cce14` |
| `0xccfc8–0xcd1a3` | 475 | renderer-rasterizer | `FUN_000ccfc8` |
| `0xcd1a4–0xcd355` | 433 | renderer-rasterizer | `FUN_000cd1a4` |
| `0xcd358–0xcd530` | 472 | renderer-rasterizer | `FUN_000cd358` |
| `0xcd530–0xcd6c8` | 408 | renderer-rasterizer | `FUN_000cd530` |
| `0xcd6c8–0xcd834` | 364 | renderer-rasterizer | `FUN_000cd6c8` |
| `0xcd834–0xcd9f0` | 444 | renderer-rasterizer | `FUN_000cd834` |
| `0xcd9f0–0xcdba1` | 433 | renderer-rasterizer | `FUN_000cd9f0` |
| `0xcdba4–0xcdd7c` | 472 | renderer-rasterizer | `FUN_000cdba4` |
| `0xcdd7c–0xcded0` | 340 | renderer-rasterizer | `FUN_000cdd7c` |
| `0xcded0–0xce06a` | 410 | renderer-rasterizer | `FUN_000cded0` |
| `0xce06c–0xce1ae` | 322 | renderer-rasterizer | `FUN_000ce06c` |
| `0xce1b0–0xce37e` | 462 | renderer-rasterizer | `FUN_000ce1b0` |
| `0xce380–0xce507` | 391 | renderer-rasterizer | `FUN_000ce380` |
| `0xce508–0xce726` | 542 | renderer-rasterizer | `FUN_000ce508` |
| `0xce728–0xce8d8` | 432 | renderer-rasterizer | `FUN_000ce728` |
| `0xce8d8–0xcea7e` | 422 | renderer-rasterizer | `FUN_000ce8d8` |
| `0xcea80–0xcebf2` | 370 | renderer-rasterizer | `FUN_000cea80` |
| `0xcebf4–0xced33` | 319 | renderer-rasterizer | `FUN_000cebf4` |
| `0xced34–0xceea3` | 367 | renderer-rasterizer | `FUN_000ced34` |
| `0xceea4–0xcefcd` | 297 | renderer-rasterizer | `FUN_000ceea4` |
| `0xcefd0–0xcf194` | 452 | renderer-rasterizer | `FUN_000cefd0` |
| `0xcf194–0xcf329` | 405 | renderer-rasterizer | `FUN_000cf194` |
| `0xcf32c–0xcf54e` | 546 | renderer-rasterizer | `FUN_000cf32c` |
| `0xcf550–0xcf703` | 435 | renderer-rasterizer | `FUN_000cf550` |
| `0xcf704–0xcf8a0` | 412 | renderer-rasterizer | `FUN_000cf704` |
| `0xcf8a0–0xcfa0f` | 367 | renderer-rasterizer | `FUN_000cf8a0` |
| `0xcfa10–0xcfb4a` | 314 | renderer-rasterizer | `FUN_000cfa10` |
| `0xcfb4c–0xcfcb8` | 364 | renderer-rasterizer | `FUN_000cfb4c` |
| `0xcfcb8–0xcfddc` | 292 | renderer-rasterizer | `FUN_000cfcb8` |
| `0xcfddc–0xcfefa` | 286 | renderer-rasterizer | `FUN_000cfddc` |
| `0xcfefc–0xd004e` | 338 | renderer-rasterizer | `FUN_000cfefc` |
| `0xd0050–0xd01f0` | 416 | renderer-rasterizer | `FUN_000d0050` |
| `0xd01f0–0xd035e` | 366 | renderer-rasterizer | `FUN_000d01f0` |
| `0xd0360–0xd046f` | 271 | renderer-rasterizer | `FUN_000d0360` |
| `0xd0470–0xd059e` | 302 | renderer-rasterizer | `FUN_000d0470` |
| `0xd05a0–0xd0694` | 244 | renderer-rasterizer | `FUN_000d05a0` |
| `0xd06a0–0xd0854` | 436 | renderer-rasterizer | `FUN_000d06a0` |
| `0xd0854–0xd0a30` | 476 | renderer-rasterizer | `FUN_000d0854` |
| `0xd0a30–0xd0c0e` | 478 | renderer-rasterizer | `FUN_000d0a30` |
| `0xd0c10–0xd0e1b` | 523 | renderer-rasterizer | `FUN_000d0c10` |
| `0xd0e1c–0xd0fbc` | 416 | renderer-rasterizer | `FUN_000d0e1c` |
| `0xd0fbc–0xd1183` | 455 | renderer-rasterizer | `FUN_000d0fbc` |
| `0xd1184–0xd1321` | 413 | renderer-rasterizer | `FUN_000d1184` |
| `0xd1324–0xd14e8` | 452 | renderer-rasterizer | `FUN_000d1324` |
| `0xd14e8–0xd1670` | 392 | renderer-rasterizer | `FUN_000d14e8` |
| `0xd1670–0xd181f` | 431 | renderer-rasterizer | `FUN_000d1670` |
| `0xd1820–0xd1a03` | 483 | renderer-rasterizer | `FUN_000d1820` |
| `0xd1a04–0xd1bdb` | 471 | renderer-rasterizer | `FUN_000d1a04` |
| `0xd1bdc–0xd1dd8` | 508 | renderer-rasterizer | `FUN_000d1bdc` |
| `0xd1dd8–0xd1f6f` | 407 | renderer-rasterizer | `FUN_000d1dd8` |
| `0xd1f70–0xd2131` | 449 | renderer-rasterizer | `FUN_000d1f70` |
| `0xd2134–0xd22c8` | 404 | renderer-rasterizer | `FUN_000d2134` |
| `0xd22c8–0xd2486` | 446 | renderer-rasterizer | `FUN_000d22c8` |
| `0xd2488–0xd2607` | 383 | renderer-rasterizer | `FUN_000d2488` |
| `0xd2608–0xd2739` | 305 | renderer-rasterizer | `FUN_000d2608` |
| `0xd273c–0xd28da` | 414 | renderer-rasterizer | `FUN_000d273c` |
| `0xd28dc–0xd2a77` | 411 | renderer-rasterizer | `FUN_000d28dc` |
| `0xd2a78–0xd2c2f` | 439 | renderer-rasterizer | `FUN_000d2a78` |
| `0xd2c30–0xd2d61` | 305 | renderer-rasterizer | `FUN_000d2c30` |
| `0xd2d64–0xd2ee6` | 386 | renderer-rasterizer | `FUN_000d2d64` |
| `0xd2ee8–0xd300a` | 290 | renderer-rasterizer | `FUN_000d2ee8` |
| `0xd3010–0xd31b6` | 422 | renderer-rasterizer | `FUN_000d3010` |
| `0xd31b8–0xd3321` | 361 | renderer-rasterizer | `FUN_000d31b8` |
| `0xd3324–0xd351d` | 505 | renderer-rasterizer | `FUN_000d3324` |
| `0xd3520–0xd36b3` | 403 | renderer-rasterizer | `FUN_000d3520` |
| `0xd36b4–0xd3836` | 386 | renderer-rasterizer | `FUN_000d36b4` |
| `0xd3838–0xd398d` | 341 | renderer-rasterizer | `FUN_000d3838` |
| `0xd3990–0xd3abc` | 300 | renderer-rasterizer | `FUN_000d3990` |
| `0xd3abc–0xd3c0e` | 338 | renderer-rasterizer | `FUN_000d3abc` |
| `0xd3c10–0xd3d25` | 277 | renderer-rasterizer | `FUN_000d3c10` |
| `0xd3d38–0xd44d2` | 1946 | renderer-rasterizer | `FUN_000d3d38` |
| `0xd44e4–0xd4a8c` | 1448 | renderer-rasterizer | `FUN_000d44e4` |
| `0xd4a9c–0xd51fa` | 1886 | renderer-rasterizer | `FUN_000d4a9c` |
| `0xd520c–0xd583e` | 1586 | renderer-rasterizer | `FUN_000d520c` |
| `0xd5840–0xd59ba` | 378 | renderer-rasterizer | `FUN_000d5840` |
| `0xd59bc–0xd5b0c` | 336 | renderer-rasterizer | `FUN_000d59bc` |
| `0xd5b0c–0xd5c34` | 296 | renderer-rasterizer | `FUN_000d5b0c` |
| `0xd5c34–0xd5d81` | 333 | renderer-rasterizer | `FUN_000d5c34` |
| `0xd5d84–0xd5e96` | 274 | renderer-rasterizer | `FUN_000d5d84` |
| `0xd5e98–0xd5fb5` | 285 | renderer-rasterizer | `FUN_000d5e98` |
| `0xd5fb8–0xd60ea` | 306 | renderer-rasterizer | `FUN_000d5fb8` |
| `0xd60ec–0xd625d` | 369 | renderer-rasterizer | `FUN_000d60ec` |
| `0xd6260–0xd63b6` | 342 | renderer-rasterizer | `FUN_000d6260` |
| `0xd63b8–0xd64c6` | 270 | renderer-rasterizer | `FUN_000d63b8` |
| `0xd64c8–0xd65dd` | 277 | renderer-rasterizer | `FUN_000d64c8` |
| `0xd65e0–0xd66c0` | 224 | renderer-rasterizer | `FUN_000d65e0` |
| `0xd66c0–0xd67f6` | 310 | renderer-rasterizer | `FUN_000d66c0` |
| `0xd67f8–0xd6959` | 353 | renderer-rasterizer | `FUN_000d67f8` |
| `0xd695c–0xd6abc` | 352 | renderer-rasterizer | `FUN_000d695c` |
| `0xd6abc–0xd6c4e` | 402 | renderer-rasterizer | `FUN_000d6abc` |
| `0xd6c50–0xd6d68` | 280 | renderer-rasterizer | `FUN_000d6c50` |
| `0xd6d68–0xd6eb0` | 328 | renderer-rasterizer | `FUN_000d6d68` |
| `0xd6eb0–0xd6fc5` | 277 | renderer-rasterizer | `FUN_000d6eb0` |
| `0xd6fc8–0xd710d` | 325 | renderer-rasterizer | `FUN_000d6fc8` |
| `0xd7110–0xd7216` | 262 | renderer-rasterizer | `FUN_000d7110` |
| `0xd7218–0xd7341` | 297 | renderer-rasterizer | `FUN_000d7218` |
| `0xd7344–0xd74a2` | 350 | renderer-rasterizer | `FUN_000d7344` |
| `0xd74a4–0xd7601` | 349 | renderer-rasterizer | `FUN_000d74a4` |
| `0xd7604–0xd778f` | 395 | renderer-rasterizer | `FUN_000d7604` |
| `0xd7790–0xd78b0` | 288 | renderer-rasterizer | `FUN_000d7790` |
| `0xd78b0–0xd79f5` | 325 | renderer-rasterizer | `FUN_000d78b0` |
| `0xd79f8–0xd7b15` | 285 | renderer-rasterizer | `FUN_000d79f8` |
| `0xd7b18–0xd7c5a` | 322 | renderer-rasterizer | `FUN_000d7b18` |
| `0xd7c5c–0xd7d67` | 267 | renderer-rasterizer | `FUN_000d7c5c` |
| `0xd7d68–0xd7e37` | 207 | renderer-rasterizer | `FUN_000d7d68` |
| `0xd7e38–0xd7f47` | 271 | renderer-rasterizer | `FUN_000d7e38` |
| `0xd7f48–0xd8074` | 300 | renderer-rasterizer | `FUN_000d7f48` |
| `0xd8074–0xd81c2` | 334 | renderer-rasterizer | `FUN_000d8074` |
| `0xd81c4–0xd8297` | 211 | renderer-rasterizer | `FUN_000d81c4` |
| `0xd8298–0xd8396` | 254 | renderer-rasterizer | `FUN_000d8298` |
| `0xd8398–0xd8462` | 202 | renderer-rasterizer | `FUN_000d8398` |
| `0xd8470–0xd85ad` | 317 | renderer-rasterizer | `FUN_000d8470` |
| `0xd85b0–0xd86b3` | 259 | renderer-rasterizer | `FUN_000d85b0` |
| `0xd86b4–0xd8836` | 386 | renderer-rasterizer | `FUN_000d86b4` |
| `0xd8838–0xd8961` | 297 | renderer-rasterizer | `FUN_000d8838` |
| `0xd8964–0xd8a91` | 301 | renderer-rasterizer | `FUN_000d8964` |
| `0xd8a94–0xd8b99` | 261 | renderer-rasterizer | `FUN_000d8a94` |
| `0xd8b9c–0xd8c7a` | 222 | renderer-rasterizer | `FUN_000d8b9c` |
| `0xd8c7c–0xd8d7e` | 258 | renderer-rasterizer | `FUN_000d8c7c` |
| `0xd8d80–0xd8e4e` | 206 | renderer-rasterizer | `FUN_000d8d80` |
| `0xd8e50–0xd8f86` | 310 | renderer-rasterizer | `FUN_000d8e50` |
| `0xd8f88–0xd9088` | 256 | renderer-rasterizer | `FUN_000d8f88` |
| `0xd9088–0xd91ff` | 375 | renderer-rasterizer | `FUN_000d9088` |
| `0xd9200–0xd9325` | 293 | renderer-rasterizer | `FUN_000d9200` |
| `0xd9328–0xd944e` | 294 | renderer-rasterizer | `FUN_000d9328` |
| `0xd9450–0xd9552` | 258 | renderer-rasterizer | `FUN_000d9450` |
| `0xd9554–0xd962f` | 219 | renderer-rasterizer | `FUN_000d9554` |
| `0xd9630–0xd972f` | 255 | renderer-rasterizer | `FUN_000d9630` |
| `0xd9730–0xd97f8` | 200 | renderer-rasterizer | `FUN_000d9730` |
| `0xd97f8–0xd98d2` | 218 | renderer-rasterizer | `FUN_000d97f8` |
| `0xd98d4–0xd9991` | 189 | renderer-rasterizer | `FUN_000d98d4` |
| `0xd9994–0xd9aa3` | 271 | renderer-rasterizer | `FUN_000d9994` |
| `0xd9aa4–0xd9b8b` | 231 | renderer-rasterizer | `FUN_000d9aa4` |
| `0xd9b8c–0xd9c5d` | 209 | renderer-rasterizer | `FUN_000d9b8c` |
| `0xd9c60–0xd9d18` | 184 | renderer-rasterizer | `FUN_000d9c60` |
| `0xd9d18–0xd9dbf` | 167 | renderer-rasterizer | `FUN_000d9d18` |
| `0xd9dc0–0xd9ed8` | 280 | renderer-rasterizer | `FUN_000d9dc0` |
| `0xd9ed8–0xda021` | 329 | renderer-rasterizer | `FUN_000d9ed8` |
| `0xda024–0xda170` | 332 | renderer-rasterizer | `FUN_000da024` |
| `0xda170–0xda2e4` | 372 | renderer-rasterizer | `FUN_000da170` |
| `0xda2e4–0xda3e0` | 252 | renderer-rasterizer | `FUN_000da2e4` |
| `0xda3e0–0xda510` | 304 | renderer-rasterizer | `FUN_000da3e0` |
| `0xda510–0xda609` | 249 | renderer-rasterizer | `FUN_000da510` |
| `0xda60c–0xda739` | 301 | renderer-rasterizer | `FUN_000da60c` |
| `0xda73c–0xda82d` | 241 | renderer-rasterizer | `FUN_000da73c` |
| `0xda830–0xda93c` | 268 | renderer-rasterizer | `FUN_000da830` |
| `0xda93c–0xdaa79` | 317 | renderer-rasterizer | `FUN_000da93c` |
| `0xdaa7c–0xdabbc` | 320 | renderer-rasterizer | `FUN_000daa7c` |
| `0xdabbc–0xdad2c` | 368 | renderer-rasterizer | `FUN_000dabbc` |
| `0xdad2c–0xdae29` | 253 | renderer-rasterizer | `FUN_000dad2c` |
| `0xdae2c–0xdaf58` | 300 | renderer-rasterizer | `FUN_000dae2c` |
| `0xdaf58–0xdb052` | 250 | renderer-rasterizer | `FUN_000daf58` |
| `0xdb054–0xdb17d` | 297 | renderer-rasterizer | `FUN_000db054` |
| `0xdb180–0xdb26b` | 235 | renderer-rasterizer | `FUN_000db180` |
| `0xdb26c–0xdb32c` | 192 | renderer-rasterizer | `FUN_000db26c` |
| `0xdb32c–0xdb421` | 245 | renderer-rasterizer | `FUN_000db32c` |
| `0xdb424–0xdb517` | 243 | renderer-rasterizer | `FUN_000db424` |
| `0xdb518–0xdb64c` | 308 | renderer-rasterizer | `FUN_000db518` |
| `0xdb64c–0xdb6f6` | 170 | renderer-rasterizer | `FUN_000db64c` |
| `0xdb6f8–0xdb7de` | 230 | renderer-rasterizer | `FUN_000db6f8` |
| `0xdb7e0–0xdb88a` | 170 | renderer-rasterizer | `FUN_000db7e0` |
| `0xdb890–0xdb99c` | 268 | renderer-rasterizer | `FUN_000db890` |
| `0xdb99c–0xdba85` | 233 | renderer-rasterizer | `FUN_000db99c` |
| `0xdba88–0xdbbd4` | 332 | renderer-rasterizer | `FUN_000dba88` |
| `0xdbbd4–0xdbce0` | 268 | renderer-rasterizer | `FUN_000dbbd4` |
| `0xdbce0–0xdbdde` | 254 | renderer-rasterizer | `FUN_000dbce0` |
| `0xdbde0–0xdbeca` | 234 | renderer-rasterizer | `FUN_000dbde0` |
| `0xdbecc–0xdbf8b` | 191 | renderer-rasterizer | `FUN_000dbecc` |
| `0xdbf8c–0xdc073` | 231 | renderer-rasterizer | `FUN_000dbf8c` |
| `0xdc074–0xdc12c` | 184 | renderer-rasterizer | `FUN_000dc074` |
| `0xdc13c–0xdc4c6` | 906 | renderer-rasterizer | `FUN_000dc13c` |
| `0xdc4d8–0xdc82b` | 851 | renderer-rasterizer | `FUN_000dc4d8` |
| `0xdc83c–0xdcccb` | 1167 | renderer-rasterizer | `FUN_000dc83c` |
| `0xdccdc–0xdd0c7` | 1003 | renderer-rasterizer | `FUN_000dccdc` |
| `0xdd0c8–0xdd1bf` | 247 | renderer-rasterizer | `FUN_000dd0c8` |
| `0xdd1c0–0xdd2a6` | 230 | renderer-rasterizer | `FUN_000dd1c0` |
| `0xdd2a8–0xdd363` | 187 | renderer-rasterizer | `FUN_000dd2a8` |
| `0xdd364–0xdd447` | 227 | renderer-rasterizer | `FUN_000dd364` |
| `0xdd448–0xdd4f9` | 177 | renderer-rasterizer | `FUN_000dd448` |
| `0xdd4fc–0xdd5a2` | 166 | renderer-rasterizer | `FUN_000dd4fc` |
| `0xdd5a4–0xdd646` | 162 | renderer-rasterizer | `FUN_000dd5a4` |
| `0xdd648–0xdd723` | 219 | renderer-rasterizer | `FUN_000dd648` |
| `0xdd724–0xdd7e9` | 197 | renderer-rasterizer | `FUN_000dd724` |
| `0xdd7ec–0xdd884` | 152 | renderer-rasterizer | `FUN_000dd7ec` |
| `0xdd884–0xdd925` | 161 | renderer-rasterizer | `FUN_000dd884` |
| `0xdd928–0xdd9b6` | 142 | renderer-rasterizer | `FUN_000dd928` |
| `0xdd9d5–0xdd9f3` | 30 | unattributed-runtime | `FUN_000dd9d5` |
| `0xdd9f3–0xdda1e` | 43 | unattributed-runtime | `FUN_000dd9f3` |
| `0xdda1e–0xdda2b` | 13 | unattributed-runtime | `FUN_000dda1e` |
| `0xdda2b–0xdda59` | 46 | unattributed-runtime | `FUN_000dda2b` |
| `0xdda59–0xdda69` | 16 | unattributed-runtime | `FUN_000dda59` |
| `0xdda69–0xdda8e` | 37 | catalog-data | `FUN_000dda69` |
| `0xdda8e–0xddade` | 80 | unattributed-runtime | `FUN_000dda8e` |
| `0xddade–0xddb13` | 53 | unattributed-runtime | `FUN_000ddade` |
| `0xddb2d–0xddb33` | 6 | unattributed-runtime | `FUN_000ddb2d` |
| `0xddb33–0xddb39` | 6 | unattributed-runtime | `FUN_000ddb33` |
| `0xddb39–0xddbae` | 117 | unattributed-runtime | `FUN_000ddb39` |
| `0xddbae–0xddbbd` | 15 | unattributed-runtime | `FUN_000ddbae` |
| `0xddbc8–0xddc23` | 91 | unattributed-runtime | `FUN_000ddbc8` |
| `0xddc23–0xddc9c` | 121 | unattributed-runtime | `FUN_000ddc23` |
| `0xddc9c–0xddcbe` | 34 | unattributed-runtime | `FUN_000ddc9c` |
| `0xddcbe–0xddcc7` | 9 | unattributed-runtime | `FUN_000ddcbe` |
| `0xddcc8–0xddcd0` | 8 | unattributed-runtime | `FUN_000ddcc8` |
| `0xddd01–0xddd0d` | 12 | unattributed-runtime | `FUN_000ddd01` |
| `0xddd0d–0xddd4e` | 65 | watcom-identified | `__setbits` |
| `0xddd4e–0xdde2b` | 221 | unattributed-runtime | `FUN_000ddd4e` |
| `0xdde2b–0xdde64` | 57 | unattributed-runtime | `FUN_000dde2b` |
| `0xdde64–0xddf55` | 241 | unattributed-runtime | `FUN_000dde64` |
| `0xddf55–0xddf91` | 60 | unattributed-runtime | `FUN_000ddf55` |
| `0xddf91–0xde262` | 721 | unattributed-runtime | `FUN_000ddf91` |
| `0xde262–0xde298` | 54 | unattributed-runtime | `FUN_000de262` |
| `0xde298–0xde3d8` | 320 | unattributed-runtime | `__brktime` |
| `0xde3d8–0xde3fb` | 35 | watcom-identified | `_gmtime` |
| `0xde3fb–0xde40e` | 19 | watcom-identified | `gmtime` |
| `0xde40f–0xde42a` | 27 | unattributed-runtime | `FUN_000de40f` |
| `0xde42a–0xde454` | 42 | unattributed-runtime | `FUN_000de42a` |
| `0xde454–0xde56b` | 279 | unattributed-runtime | `FUN_000de454` |
| `0xde56b–0xde671` | 262 | unattributed-runtime | `FUN_000de56b` |
| `0xde671–0xde713` | 162 | unattributed-runtime | `FUN_000de671` |
| `0xde713–0xde71e` | 11 | unattributed-runtime | `FUN_000de713` |
| `0xde71e–0xde748` | 42 | watcom-identified | `segread` |
| `0xde748–0xde77c` | 52 | unattributed-runtime | `FUN_000de748` |
| `0xde77c–0xde7aa` | 46 | unattributed-runtime | `FUN_000de77c` |
| `0xde7aa–0xde7b3` | 9 | unattributed-runtime | `FUN_000de7aa` |
| `0xde7b3–0xde841` | 142 | unattributed-runtime | `FUN_000de7b3` |
| `0xde841–0xde8e5` | 164 | unattributed-runtime | `FUN_000de841` |
| `0xde8e8–0xde900` | 24 | unattributed-runtime | `FUN_000de8e8` |
| `0xde900–0xde918` | 24 | unattributed-runtime | `FUN_000de900` |
| `0xdeabc–0xdeaca` | 14 | unattributed-runtime | `FUN_000deabc` |
| `0xdeaca–0xdeae1` | 23 | unattributed-runtime | `FUN_000deaca` |
| `0xdeae1–0xdeaf9` | 24 | unattributed-runtime | `FUN_000deae1` |
| `0xdeaf9–0xdeb0f` | 22 | unattributed-runtime | `FUN_000deaf9` |
| `0xdeb0f–0xdeb19` | 10 | unattributed-runtime | `FUN_000deb0f` |
| `0xdeb19–0xdeb22` | 9 | unattributed-runtime | `FUN_000deb19` |
| `0xdeb22–0xdeb3e` | 28 | unattributed-runtime | `FUN_000deb22` |
| `0xdeb3e–0xdeb4e` | 16 | unattributed-runtime | `FUN_000deb3e` |
| `0xdeb4e–0xdeb55` | 7 | unattributed-runtime | `FUN_000deb4e` |
| `0xdeb55–0xdeb6e` | 25 | unattributed-runtime | `FUN_000deb55` |
| `0xdeb6e–0xdeb78` | 10 | unattributed-runtime | `FUN_000deb6e` |
| `0xdeba0–0xdebc0` | 32 | unattributed-runtime | `FUN_000deba0` |
| `0xdebc0–0xdec02` | 66 | unattributed-runtime | `FUN_000debc0` |
| `0xded24–0xded95` | 113 | unattributed-runtime | `FUN_000ded24` |
| `0xdeef7–0xdef21` | 42 | unattributed-runtime | `FUN_000deef7` |
| `0xdef21–0xdef5f` | 62 | unattributed-runtime | `FUN_000def21` |
| `0xdef87–0xdefe8` | 97 | unattributed-runtime | `FUN_000def87` |
| `0xdefe8–0xdf08a` | 162 | unattributed-runtime | `FUN_000defe8` |
| `0xdf08a–0xdf095` | 11 | unattributed-runtime | `FUN_000df08a` |
| `0xdf096–0xdf0e2` | 76 | watcom-identified | `__FDFS` |
| `0xdf0e2–0xdf114` | 50 | watcom-identified | `_dos_read` |
| `0xdf11b–0xdf14e` | 51 | unattributed-runtime | `FUN_000df11b` |
| `0xdf14e–0xdf24c` | 254 | unattributed-runtime | `FUN_000df14e` |
| `0xdf24c–0xdf334` | 232 | unattributed-runtime | `FUN_000df24c` |
| `0xdf334–0xdf380` | 76 | unattributed-runtime | `FUN_000df334` |
| `0xdf380–0xdf3ac` | 44 | unattributed-runtime | `FUN_000df380` |
| `0xdf3b6–0xdf3b8` | 2 | unattributed-runtime | `FUN_000df3b6` |
| `0xdf3b8–0xdf41b` | 99 | unattributed-runtime | `FUN_000df3b8` |
| `0xdf456–0xdf45a` | 4 | unattributed-runtime | `FUN_000df456` |
| `0xdf45a–0xdf724` | 714 | unattributed-runtime | `FUN_000df45a` |
| `0xdf724–0xdf745` | 33 | unattributed-runtime | `FUN_000df724` |
| `0xdf794–0xdf7b7` | 35 | unattributed-runtime | `FUN_000df794` |
| `0xdf7b8–0xdf8ec` | 308 | unattributed-runtime | `FUN_000df7b8` |
| `0xdf8ec–0xdf928` | 60 | unattributed-runtime | `FUN_000df8ec` |
| `0xdf928–0xdf95a` | 50 | unattributed-runtime | `FUN_000df928` |
| `0xdf95a–0xdf9ac` | 82 | unattributed-runtime | `FUN_000df95a` |
| `0xdf9ac–0xdf9c8` | 28 | unattributed-runtime | `FUN_000df9ac` |
| `0xdf9c8–0xdfa16` | 78 | unattributed-runtime | `FUN_000df9c8` |
| `0xdfa16–0xdfa1c` | 6 | unattributed-runtime | `FUN_000dfa16` |
| `0xdfa1c–0xdfa22` | 6 | unattributed-runtime | `FUN_000dfa1c` |
| `0xdfa22–0xdfa28` | 6 | unattributed-runtime | `FUN_000dfa22` |
| `0xdfa28–0xdfa2e` | 6 | unattributed-runtime | `FUN_000dfa28` |
| `0xdfa2e–0xdfa36` | 8 | unattributed-runtime | `FUN_000dfa2e` |
| `0xdfa36–0xdfa3c` | 6 | unattributed-runtime | `FUN_000dfa36` |
| `0xdfa3c–0xdfa42` | 6 | unattributed-runtime | `FUN_000dfa3c` |
| `0xdfa42–0xdfa48` | 6 | unattributed-runtime | `FUN_000dfa42` |
| `0xdfa48–0xdfa50` | 8 | unattributed-runtime | `FUN_000dfa48` |
| `0xdfa50–0xdfa58` | 8 | unattributed-runtime | `FUN_000dfa50` |
| `0xdfa58–0xdfa60` | 8 | unattributed-runtime | `FUN_000dfa58` |
| `0xdfa60–0xdfa68` | 8 | unattributed-runtime | `FUN_000dfa60` |
| `0xdfa68–0xdfa72` | 10 | unattributed-runtime | `FUN_000dfa68` |
| `0xdfa72–0xdfa7c` | 10 | unattributed-runtime | `FUN_000dfa72` |
| `0xdfa7c–0xdfa84` | 8 | unattributed-runtime | `FUN_000dfa7c` |
| `0xdfa84–0xdfa8c` | 8 | unattributed-runtime | `FUN_000dfa84` |
| `0xdfa8c–0xdfa95` | 9 | unattributed-runtime | `FUN_000dfa8c` |
| `0xdfa95–0xdfa9e` | 9 | unattributed-runtime | `FUN_000dfa95` |
| `0xdfa9e–0xdfaa7` | 9 | unattributed-runtime | `FUN_000dfa9e` |
| `0xdfaa7–0xdfab0` | 9 | unattributed-runtime | `FUN_000dfaa7` |
| `0xdfab0–0xdfabb` | 11 | unattributed-runtime | `FUN_000dfab0` |
| `0xdfabb–0xdfac6` | 11 | unattributed-runtime | `FUN_000dfabb` |
| `0xdfac6–0xdfacf` | 9 | unattributed-runtime | `FUN_000dfac6` |
| `0xdfacf–0xdfad8` | 9 | unattributed-runtime | `FUN_000dfacf` |
| `0xdfad8–0xdfb10` | 56 | unattributed-runtime | `FUN_000dfad8` |
| `0xdfb10–0xdfb15` | 5 | unattributed-runtime | `FUN_000dfb10` |
| `0xdfb15–0xdfb34` | 31 | unattributed-runtime | `caseD_0` |
| `0xdfb34–0xdfb53` | 31 | unattributed-runtime | `FUN_000dfb34` |
| `0xdfb53–0xdfb6f` | 28 | unattributed-runtime | `FUN_000dfb53` |
| `0xdfb6f–0xdfb8b` | 28 | unattributed-runtime | `FUN_000dfb6f` |
| `0xdfb8b–0xdfbaa` | 31 | unattributed-runtime | `FUN_000dfb8b` |
| `0xdfbaa–0xdfbc9` | 31 | unattributed-runtime | `FUN_000dfbaa` |
| `0xdfbc9–0xdfbe8` | 31 | unattributed-runtime | `FUN_000dfbc9` |
| `0xdfbe8–0xdfc07` | 31 | unattributed-runtime | `FUN_000dfbe8` |
| `0xdfc07–0xdfc41` | 58 | unattributed-runtime | `FUN_000dfc07` |
| `0xdfc41–0xdfc52` | 17 | unattributed-runtime | `FUN_000dfc41` |
| `0xdfc52–0xdfc63` | 17 | unattributed-runtime | `FUN_000dfc52` |
| `0xdfc63–0xdfc81` | 30 | unattributed-runtime | `FUN_000dfc63` |
| `0xdfc81–0xdfcc1` | 64 | unattributed-runtime | `FUN_000dfc81` |
| `0xdfcc1–0xdfcd5` | 20 | unattributed-runtime | `FUN_000dfcc1` |
| `0xdfcd5–0xdfce3` | 14 | unattributed-runtime | `FUN_000dfcd5` |
| `0xdfce3–0xdfd02` | 31 | unattributed-runtime | `FUN_000dfce3` |
| `0xdfd02–0xdfd21` | 31 | unattributed-runtime | `FUN_000dfd02` |
| `0xdfd21–0xdfd3d` | 28 | unattributed-runtime | `FUN_000dfd21` |
| `0xdfd3d–0xdfd59` | 28 | unattributed-runtime | `FUN_000dfd3d` |
| `0xdfd59–0xdfd78` | 31 | unattributed-runtime | `FUN_000dfd59` |
| `0xdfd78–0xdfd97` | 31 | unattributed-runtime | `FUN_000dfd78` |
| `0xdfd97–0xdfdb6` | 31 | unattributed-runtime | `FUN_000dfd97` |
| `0xdfdb6–0xdfdd5` | 31 | unattributed-runtime | `FUN_000dfdb6` |
| `0xdfdd5–0xdfe0f` | 58 | unattributed-runtime | `FUN_000dfdd5` |
| `0xdfe0f–0xdfe4b` | 60 | unattributed-runtime | `FUN_000dfe0f` |
| `0xdfe4b–0xdfe6f` | 36 | unattributed-runtime | `FUN_000dfe4b` |
| `0xdfe6f–0xdfe92` | 35 | unattributed-runtime | `FUN_000dfe6f` |
| `0xdfe92–0xdfeb5` | 35 | unattributed-runtime | `FUN_000dfe92` |
| `0xdfeb5–0xdfed5` | 32 | unattributed-runtime | `FUN_000dfeb5` |
| `0xdfed5–0xdfef5` | 32 | unattributed-runtime | `FUN_000dfed5` |
| `0xdfef5–0xdff18` | 35 | unattributed-runtime | `FUN_000dfef5` |
| `0xdff18–0xdff3b` | 35 | unattributed-runtime | `FUN_000dff18` |
| `0xdff3b–0xdff5e` | 35 | unattributed-runtime | `FUN_000dff3b` |
| `0xdff5e–0xdff81` | 35 | unattributed-runtime | `FUN_000dff5e` |
| `0xdff81–0xdffc8` | 71 | unattributed-runtime | `FUN_000dff81` |
| `0xdffc8–0xe0006` | 62 | unattributed-runtime | `FUN_000dffc8` |
| `0xe0006–0xe001b` | 21 | unattributed-runtime | `FUN_000e0006` |
| `0xe001b–0xe0039` | 30 | unattributed-runtime | `FUN_000e001b` |
| `0xe0039–0xe004e` | 21 | unattributed-runtime | `FUN_000e0039` |
| `0xe004e–0xe0095` | 71 | unattributed-runtime | `FUN_000e004e` |
| `0xe0095–0xe00c0` | 43 | unattributed-runtime | `FUN_000e0095` |
| `0xe00c0–0xe00ce` | 14 | unattributed-runtime | `FUN_000e00c0` |
| `0xe00ce–0xe00ef` | 33 | unattributed-runtime | `FUN_000e00ce` |
| `0xe00ef–0xe0110` | 33 | unattributed-runtime | `FUN_000e00ef` |
| `0xe0110–0xe012e` | 30 | unattributed-runtime | `FUN_000e0110` |
| `0xe012e–0xe014c` | 30 | unattributed-runtime | `FUN_000e012e` |
| `0xe014c–0xe016d` | 33 | unattributed-runtime | `FUN_000e014c` |
| `0xe016d–0xe018e` | 33 | unattributed-runtime | `FUN_000e016d` |
| `0xe018e–0xe01af` | 33 | unattributed-runtime | `FUN_000e018e` |
| `0xe01af–0xe01d0` | 33 | unattributed-runtime | `FUN_000e01af` |
| `0xe01d0–0xe020c` | 60 | unattributed-runtime | `FUN_000e01d0` |
| `0xe020c–0xe0254` | 72 | unattributed-runtime | `FUN_000e020c` |
| `0xe0254–0xe0284` | 48 | unattributed-runtime | `FUN_000e0254` |
| `0xe0284–0xe0289` | 5 | unattributed-runtime | `FUN_000e0284` |
| `0xe0289–0xe02c3` | 58 | unattributed-runtime | `FUN_000e0289` |
| `0xe02c3–0xe02c8` | 5 | unattributed-runtime | `FUN_000e02c3` |
| `0xe02c8–0xe02ec` | 36 | unattributed-runtime | `FUN_000e02c8` |
| `0xe02ec–0xe02f1` | 5 | unattributed-runtime | `caseD_42` |
| `0xe0319–0xe031e` | 5 | unattributed-runtime | `FUN_000e0319` |
| `0xe031e–0xe0333` | 21 | unattributed-runtime | `caseD_40` |
| `0xe0333–0xe0348` | 21 | unattributed-runtime | `FUN_000e0333` |
| `0xe0348–0xe035a` | 18 | unattributed-runtime | `FUN_000e0348` |
| `0xe035a–0xe036c` | 18 | unattributed-runtime | `FUN_000e035a` |
| `0xe036c–0xe0381` | 21 | unattributed-runtime | `FUN_000e036c` |
| `0xe0381–0xe0396` | 21 | unattributed-runtime | `FUN_000e0381` |
| `0xe0396–0xe03ab` | 21 | unattributed-runtime | `FUN_000e0396` |
| `0xe03ab–0xe03c0` | 21 | unattributed-runtime | `FUN_000e03ab` |
| `0xe03c0–0xe0408` | 72 | unattributed-runtime | `FUN_000e03c0` |
| `0xe0408–0xe0430` | 40 | unattributed-runtime | `FUN_000e0408` |
| `0xe0458–0xe0465` | 13 | unattributed-runtime | `FUN_000e0458` |
| `0xe0465–0xe0472` | 13 | unattributed-runtime | `FUN_000e0465` |
| `0xe0472–0xe04a3` | 49 | unattributed-runtime | `FUN_000e0472` |
| `0xe04a3–0xe04b1` | 14 | unattributed-runtime | `FUN_000e04a3` |
| `0xe04d9–0xe051c` | 67 | unattributed-runtime | `FUN_000e04d9` |
| `0xe051c–0xe0561` | 69 | unattributed-runtime | `FUN_000e051c` |
| `0xe0561–0xe05a6` | 69 | unattributed-runtime | `FUN_000e0561` |
| `0xe05a6–0xe05eb` | 69 | unattributed-runtime | `FUN_000e05a6` |
| `0xe05eb–0xe0630` | 69 | unattributed-runtime | `FUN_000e05eb` |
| `0xe0630–0xe0675` | 69 | unattributed-runtime | `FUN_000e0630` |
| `0xe0675–0xe06cc` | 87 | unattributed-runtime | `FUN_000e0675` |
| `0xe06f4–0xe0701` | 13 | unattributed-runtime | `FUN_000e06f4` |
| `0xe0701–0xe0748` | 71 | unattributed-runtime | `FUN_000e0701` |
| `0xe0748–0xe0794` | 76 | unattributed-runtime | `FUN_000e0748` |
| `0xe0794–0xe07b5` | 33 | unattributed-runtime | `FUN_000e0794` |
| `0xe07b5–0xe07d6` | 33 | unattributed-runtime | `FUN_000e07b5` |
| `0xe07fe–0xe0828` | 42 | unattributed-runtime | `FUN_000e07fe` |
| `0xe0828–0xe086f` | 71 | unattributed-runtime | `FUN_000e0828` |
| `0xe086f–0xe087c` | 13 | unattributed-runtime | `FUN_000e086f` |
| `0xe087c–0xe08d4` | 88 | unattributed-runtime | `FUN_000e087c` |
| `0xe08d4–0xe08e1` | 13 | unattributed-runtime | `FUN_000e08d4` |
| `0xe08e1–0xe0916` | 53 | unattributed-runtime | `FUN_000e08e1` |
| `0xe0916–0xe0977` | 97 | unattributed-runtime | `FUN_000e0916` |
| `0xe099f–0xe09ab` | 12 | unattributed-runtime | `FUN_000e099f` |
| `0xe09ab–0xe09d1` | 38 | unattributed-runtime | `caseD_3` |
| `0xe09d1–0xe09e6` | 21 | unattributed-runtime | `FUN_000e09d1` |
| `0xe09e6–0xe09fb` | 21 | unattributed-runtime | `FUN_000e09e6` |
| `0xe09fb–0xe0a10` | 21 | unattributed-runtime | `FUN_000e09fb` |
| `0xe0a10–0xe0a25` | 21 | unattributed-runtime | `FUN_000e0a10` |
| `0xe0a25–0xe0a3a` | 21 | unattributed-runtime | `FUN_000e0a25` |
| `0xe0a3a–0xe0a4f` | 21 | unattributed-runtime | `FUN_000e0a3a` |
| `0xe0a4f–0xe0a6e` | 31 | unattributed-runtime | `FUN_000e0a4f` |
| `0xe0a6e–0xe0a9a` | 44 | unattributed-runtime | `FUN_000e0a6e` |
| `0xe0a9a–0xe0aac` | 18 | unattributed-runtime | `FUN_000e0a9a` |
| `0xe0aac–0xe0abe` | 18 | unattributed-runtime | `FUN_000e0aac` |
| `0xe0abe–0xe0aea` | 44 | unattributed-runtime | `FUN_000e0abe` |
| `0xe0aea–0xe0b35` | 75 | unattributed-runtime | `FUN_000e0aea` |
| `0xe0b35–0xe0ba8` | 115 | unattributed-runtime | `FUN_000e0b35` |
| `0xe0ba8–0xe0c09` | 97 | unattributed-runtime | `FUN_000e0ba8` |
| `0xe0c09–0xe0c54` | 75 | unattributed-runtime | `FUN_000e0c09` |
| `0xe0c54–0xe0c9f` | 75 | unattributed-runtime | `FUN_000e0c54` |
| `0xe0c9f–0xe0cea` | 75 | unattributed-runtime | `FUN_000e0c9f` |
| `0xe0cea–0xe0d5d` | 115 | unattributed-runtime | `FUN_000e0cea` |
| `0xe0d5d–0xe0da6` | 73 | unattributed-runtime | `FUN_000e0d5d` |
| `0xe0da6–0xe0e0b` | 101 | unattributed-runtime | `FUN_000e0da6` |
| `0xe0e0b–0xe0e35` | 42 | unattributed-runtime | `FUN_000e0e0b` |
| `0xe0e35–0xe0e4d` | 24 | unattributed-runtime | `FUN_000e0e35` |
| `0xe0e4d–0xe0ebe` | 113 | unattributed-runtime | `FUN_000e0e4d` |
| `0xe0ebe–0xe0ece` | 16 | unattributed-runtime | `FUN_000e0ebe` |
| `0xe0ece–0xe0edc` | 14 | unattributed-runtime | `FUN_000e0ece` |
| `0xe0edc–0xe0f06` | 42 | watcom-identified | `__FLDA` |
| `0xe0f06–0xe0f36` | 48 | watcom-identified | `__FLDAC` |
| `0xe0f36–0xe10a2` | 364 | unattributed-runtime | `___LDA` |
| `0xe10a2–0xe113b` | 153 | watcom-identified | `__FLDC` |
| `0xe113b–0xe1165` | 42 | unattributed-runtime | `FUN_000e113b` |
| `0xe1165–0xe1310` | 427 | watcom-identified | `___LDD` |
| `0xe1310–0xe133a` | 42 | unattributed-runtime | `FUN_000e1310` |
| `0xe133a–0xe1436` | 252 | watcom-identified | `___LDM` |
| `0xe148b–0xe1490` | 5 | unattributed-runtime | `FUN_000e148b` |
| `0xe1490–0xe14fa` | 106 | watcom-identified | `__LDU4` |
| `0xe14fa–0xe150b` | 17 | watcom-identified | `__I4LD` |
| `0xe150b–0xe1540` | 53 | watcom-identified | `__U4LD` |
| `0xe1540–0xe15c0` | 128 | watcom-identified | `__iFDLD` |
| `0xe15c0–0xe163f` | 127 | watcom-identified | `__iLDFS` |
| `0xe163f–0xe1706` | 199 | watcom-identified | `__iLDFD` |
| `0xe1706–0xe174b` | 69 | watcom-identified | `__iFSLD` |
| `0xe17cb–0xe18fe` | 307 | unattributed-runtime | `FUN_000e17cb` |
| `0xe18fe–0xe1958` | 90 | unattributed-runtime | `FUN_000e18fe` |
| `0xe1958–0xe1a0e` | 182 | unattributed-runtime | `FUN_000e1958` |
| `0xe1a0e–0xe1b71` | 355 | unattributed-runtime | `FUN_000e1a0e` |
| `0xe1b71–0xe1bd7` | 102 | unattributed-runtime | `FUN_000e1b71` |
| `0xe1bd7–0xe1c52` | 123 | unattributed-runtime | `FUN_000e1bd7` |
| `0xe1c52–0xe1cf9` | 167 | unattributed-runtime | `FUN_000e1c52` |
| `0xe1cfa–0xe1cff` | 5 | unattributed-runtime | `thunk_EXT_FUN_9ac40645` |
| `0xe1d18–0xe1d40` | 40 | unattributed-runtime | `FUN_000e1d18` |
| `0xe1d40–0xe1d59` | 25 | unattributed-runtime | `FUN_000e1d40` |
| `0xe1d59–0xe1d9c` | 67 | unattributed-runtime | `FUN_000e1d59` |
| `0xe1d9c–0xe1f6d` | 465 | unattributed-runtime | `FUN_000e1d9c` |
| `0xe1f6e–0xe1f78` | 10 | unattributed-runtime | `FUN_000e1f6e` |
| `0xe2034–0xe222b` | 503 | unattributed-runtime | `FUN_000e2034` |
| `0xe222b–0xe2235` | 10 | unattributed-runtime | `FUN_000e222b` |
| `0xe2235–0xe2242` | 13 | unattributed-runtime | `FUN_000e2235` |
| `0xe2242–0xe224f` | 13 | unattributed-runtime | `FUN_000e2242` |
| `0xe2250–0xe2256` | 6 | catalog-data | `FUN_000e2250` |
| `0xe2278–0xe244c` | 468 | unattributed-runtime | `FUN_000e2278` |
| `0xe244c–0xe2518` | 204 | watcom-identified | `__sqrt` |
| `0xe2538–0xe258a` | 82 | unattributed-runtime | `FUN_000e2538` |
| `0xe258a–0xe25d2` | 72 | unattributed-runtime | `FUN_000e258a` |
| `0xe25d2–0xe26a3` | 209 | unattributed-runtime | `FUN_000e25d2` |
| `0xe26a3–0xe26f9` | 86 | unattributed-runtime | `FUN_000e26a3` |
| `0xe26f9–0xe26fa` | 1 | unattributed-runtime | `FUN_000e26f9` |
| `0xe26fa–0xe2721` | 39 | unattributed-runtime | `FUN_000e26fa` |
| `0xe27e3–0xe28a5` | 194 | unattributed-runtime | `FUN_000e27e3` |
| `0xe2936–0xe2981` | 75 | watcom-identified | `__ZBuf2F` |
| `0xe2981–0xe29d2` | 81 | unattributed-runtime | `FUN_000e2981` |
| `0xe29d2–0xe2a2a` | 88 | unattributed-runtime | `FUN_000e29d2` |
| `0xe2a2a–0xe2b1d` | 243 | unattributed-runtime | `FUN_000e2a2a` |
| `0xe2b20–0xe2b3f` | 31 | unattributed-runtime | `FUN_000e2b20` |
| `0xe2bd7–0xe2c36` | 95 | watcom-identified | `longjmp` |
| `0xe2d48–0xe2d62` | 26 | unattributed-runtime | `FUN_000e2d48` |
| `0xe2d62–0xe2d6c` | 10 | unattributed-runtime | `FUN_000e2d62` |
| `0xe2d6c–0xe2d79` | 13 | unattributed-runtime | `FUN_000e2d6c` |
| `0xe2d79–0xe2d88` | 15 | unattributed-runtime | `FUN_000e2d79` |
| `0xe2d88–0xe2d96` | 14 | unattributed-runtime | `FUN_000e2d88` |
| `0xe2d96–0xe2dc4` | 46 | unattributed-runtime | `FUN_000e2d96` |
| `0xe2de8–0xe2de9` | 1 | unattributed-runtime | `FUN_000e2de8` |
| `0xe2df3–0xe2e40` | 77 | watcom-identified | `__rterrmsg` |
| `0xe2e40–0xe2e94` | 84 | watcom-identified | `_matherr` |
| `0xe2e9e–0xe2f41` | 163 | unattributed-runtime | `FUN_000e2e9e` |
| `0xe2f41–0xe2fb4` | 115 | unattributed-runtime | `FUN_000e2f41` |
| `0xe2fb4–0xe3024` | 112 | unattributed-runtime | `FUN_000e2fb4` |
| `0xe3024–0xe3274` | 592 | unattributed-runtime | `FUN_000e3024` |
| `0xe3274–0xe32a9` | 53 | watcom-identified | `_dos_setvect` |
| `0xe32aa–0xe32e4` | 58 | watcom-identified | `__CmpBigInt` |
| `0xe32e4–0xe334f` | 107 | watcom-identified | `__Rnd2Int` |
| `0xe334f–0xe33b9` | 106 | watcom-identified | `__Bin2String` |
| `0xe33b9–0xe3460` | 167 | unattributed-runtime | `FUN_000e33b9` |
| `0xe346e–0xe3470` | 2 | unattributed-runtime | `FUN_000e346e` |
| `0xe3470–0xe34b3` | 67 | unattributed-runtime | `FUN_000e3470` |
| `0xe34e2–0xe34e7` | 5 | unattributed-runtime | `thunk_FUN_000e37cf` |
| `0xe34e7–0xe3507` | 32 | unattributed-runtime | `__get_std_stream` |
| `0xe3507–0xe358a` | 131 | unattributed-runtime | `FUN_000e3507` |
| `0xe358a–0xe35cf` | 69 | watcom-identified | `floor` |
| `0xe35cf–0xe37cf` | 512 | unattributed-runtime | `FUN_000e35cf` |
| `0xe37cf–0xe37d2` | 3 | unattributed-runtime | `FUN_000e37cf` |
| `0xe37d2–0xe37f2` | 32 | watcom-identified | `modf` |
| `0xe37f2–0xe386d` | 123 | watcom-identified | `frexp` |

</details>

### Historical measurement commands

The inputs are `build/dos/funcs.tsv`, `build/dos/func_modules.tsv`, [extra_funcs.tsv](../tools/src/extra_funcs.tsv), the three `trek` indexes, and the original English CD overlay. The library family annotations come from `build/re/runtime/inventory.tsv` with the same address bands applied to newly catalogued renderer and FVF entries. Run from the repository root with Capstone installed in the Python environment.

```powershell
New-Item -ItemType Directory -Force build/trek-audit | Out-Null
.venv/Scripts/python.exe -I tools/src/verify_trek.py --summary --verbose --report build/trek-audit/verify.tsv > build/trek-audit/verify.log
.venv/Scripts/python.exe tools/src/semantic_check.py --tsv build/trek-audit/semantic.tsv
```

The audit reused the verifier's Watcom flags, OMF parsing and byte normalization. [le_loader.py](../tools/re/le_loader.py) provided the relocated image and fixups. The interval sweep used the LE object boundaries and [libmatch.py](../tools/src/libmatch.py) supplied the supplemental OMF segment search. The hybrid link was built by running `link_trek.py --no-image`, `image_obj.py`, and `link_trek.py --no-compile` in sequence with both scripts' output paths pointed at `build/trek-audit/link`. The 15 December scratch evidence is under `build/trek-audit/`.
