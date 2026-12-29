# Where src/ does not yet match STTNG.OVL, and why

This is a log, newest first: where two entries disagree, the upper one holds. Older entries name tools and directories that are not in this
repository, because their work is done: the drafting tools (`draft_trek.py`, `draft_lib3d.py`, `assemble_module.py`, `ninja_draft.py` and others),
`trekNinja/`, and other Watcom versions under `vendor/`.

## 2026-12-25: the cast in `weapons_fire_beams`

`weapons_fire_beams` calls `weapons_beam_hit_roll` through a cast to a function that returns `int`. The cast is ours, not a finding about the original's source: it is the
only form found that gives the original's bytes in both functions. Measured, everything else unchanged:

| In the MS-DOS build | Identical | What differs then |
|---|---|---|
| the cast | 2448 of 2459 | |
| plain call, returns `short` | 2447 | `weapons_fire_beams`: 906 bytes in place of 905 |
| plain call, returns `int` | 2447 | `weapons_beam_hit_roll`: the same size, other code |

- The caller tests all of EAX (`test eax,eax`), and the function matches only as `short`. Perhaps the 1995 caller saw another declaration [inf].
- **Not a 1995 bug:** the function loads all 32 bits of EAX with 0 or 1, so a miss is never taken for a hit.
- Only the MS-DOS build has the cast. WebAssembly traps a call through another function type, so the other builds call the function plainly.

## 2026-12-25: what the optimiser hides

- **`tools/src/mix_try.py`** makes such combined changes by itself. `light_tables_build` (its outer loop is a `while`) and `fvf_audio_callback` were exact within
  seconds; `fog_set` and `screen_double` followed, `pal_fade` .906 -> .944.
- **`mono_debug_init` depends on the compiler's state.** One store takes one register or another with the length of the paths (2026-12-24 below), so its bytes do not
  prove a source form. One `do { } while (0);` (an empty debug macro ends the block) gives the original's bytes at every path length tried; whether the original had
  such a macro is [inf]. The ten other functions that still differ are stable: 180 to 276 changes in front of each never changed a byte, so their source differs.
- **The comparison masks addresses: look at the globals too.** `fog_set` was two registers short because its text added the colour tables in the wrong order. With
  red + green + blue, as the original has it, it is exact.
- **`matrix_from_dir` is exact.** Two listings side by side showed `1 / length` in the stack slot of `c`: the original reuses that variable, not `k`. The rest came from
  forms with the same instructions but another number of values: `h = b < 0 ? -a : a` in place of `h = a; if (b < 0) h = -h`, and `v[2] = v[0]`. Search such
  forms together with the declaration order, not one after the other: alone each one looks like no gain or a loss.
- **Write a function's local macros out before a search**: the search cannot change one use of a macro alone. `model_commands_run` went from .971 to .984 when two
  of the uses of `RIGHT_VALUE` became conditional expressions. The base and index of three reads and the registers of the last two stores are left.
- **An inline accessor counts as a held value.** `energize_run_sprite_effect` went from .932 to .949 with `get_animation(sprite)` for `sprite->animation` (a real
  method of the game, 0x275d0) and a `while` loop. When a search asks for a held value, look for an accessor first. Stack slots, the registers of a few arguments
  and one load of `deadline` are left; 1,008 forms of the deadline and phase statements gave nothing.
- **Casts decide registers far away, in unoptimised code too.** Which of two equal registers a statement gets depends on the number of temporaries in its basic
  block, not on the statement: take one earlier assignment out of `awayteam_phaser_slide` and its structure copy changes from EAX/ESI to ESI/EDI. A cast or a
  folded constant (`24.0 * 60.0`) makes a temporary without an instruction. `astro_engage` (.936) became exact with `(float)` on the five numbers that it converts
  to days, 60 instructions after the registers that were wrong. So vary the casts of the whole block, not the statement that differs.
- `mix_try.py` now varies casts as well, and compiles a file without its other functions (the same code, faster). Nine minutes each on `poly_flush`, `pal_fade`,
  `model_commands_run`, `FvdInit`, `inverse_build` and `sounds_load_ambient_track` gave nothing to keep.
- **Cases with the same code can still be two groups.** `camera_map_scanner_units` is exact: ships 4 to 9 have a label apart from ships 0, 1 and 3, though both run the
  same code. The compiler joins neighbouring values of one label into a range, so the compares and dead jumps after a `switch` show the groups: a third jump after
  the last compare is the "below" exit of a range whose lower end was already known. `goto`, `{ }` or `0;` between the groups all give these bytes; which one the
  original had is not known. A bare `;` makes no label.
- **`astro_plot_course`** differs in the two registers of one structure copy, the first statement of such a block. About 11,000 wordings of that block failed.
Eight more functions are exact. The lessons, for optimised code:
- **A variable that is read before it is set.** `zip_open` computes `n + 30` where `n` has no value yet. Watcom clears the register and has nothing
  to move into it: `xor eax,eax; add eax,0x1e`. Our `n = 0` gave the constant 30. It is a bug of the original without effect; other systems set `n`.
- **The same statement in both branches of an `if`.** The optimiser merges the two copies, but they were a block of their own, so an instruction
  stays on its side of the call: `cpputils_show_picture`, `sounds_stream_callback`. `tools/src/forms_try.py --branches` tries this.
- **How many values are held in variables decides the registers** of the others, even far away: `shades = g_shade_near; g_fill.screen_shades = shades;`
  and `zrow` made `lib3d_fill_polygon_depth` exact. Which value is held often does not matter, and the pattern comes back after seven more
  (`fog_set`), so a form that matches does not prove which one the original had. `forms_try.py --hold SECS` searches for it. The order of the
  declarations did nothing in `fog_set`, but it does in `gif_decode`.
- **`gif_decode`** (0.83 to 0.89) now has the original's instructions but for the order of two and one register: its set-up comes in another order, the row step goes
  through a variable (`k = g_gif_step[pass]; y = y + k; if (y >= img->height)`), and the size is used in the expression that increments it. Reading
  both listings side by side found this; the searches had not. Mostly stack slots are left.
- **`fvf_queue_pcm`** needs `mov cl,al` in its other encoding (`8a c8`), written as `db`. `dpmi_unlock_region` has two `short` locals it never uses, and
  `vesa_get_mode_info` masks with a `long`: `(r.w.ax & 0xffffL) << 4`.
- **`astro_draw_sector_view`** (0.994): one pair of stack slots is left. Its three hidden temporaries hold results of constructors, and each comes right
  after its object in the compiler's list of locals (newest first), so the constructors run in the order `screen_pt`, `floor_tri`, `temporary_box`.

## 2026-12-24: the game's compiler is Watcom 10.0, not 10.0a

With the first release of Watcom C/C++ 10.0 (`vendor/WATCOM10`), everything that 10.0a could not reproduce is explained:
- **`x = -y`** compiles to the original's `neg eax; mov [x],eax`. 10.0a stores first and negates in memory.
- **Constants and the tables of destructors** lie in the code segment, as in the original (0x508d0, 0x20cde); 10.0a puts them in `CONST2`.
- **The C runtime**: seven modules of 10.0's `clib3s`/`plib3s` are in the game byte for byte that 10.0a's libraries do not have: `cstrt386`, `nmalloc`,
  `qsort`, `prtf`, `scnf`, `grownear`, `timeutil` (and `stabthrw`). No module speaks for 10.0a. This corrects the entry of 2026-12-23 that saw 10.0a's.
- **Workarounds that are gone**: the 16-bit form of `PERCENT_CHANCE` (`universe.cpp`), `const int galaxy_edge` (`astgrid.cpp`), two blocks in
  `PhaserBeam::start`, `const` on two floats. The plain source is exact.
- **SciTech's UVBELib and PM/Lite** are exact with 10.0 too, so 10.0a is no longer in `vendor/`. UVBELib needs an `(int)` on each 16-bit value that
  is compared with a constant (9 of 14 functions are exact without it): 10.0 otherwise compares the 16 bits in memory. 10.0a gives the original's
  code from the plain source, so SciTech may well have used that; the bytes do not prove it.
- **DOS or Windows compiler**: no difference. The programs in `BINNT` are 7 KB loaders of the same file in `BINB` that DOS runs.

- **The C runtime by its own names.** The sources call `sprintf`, `fopen` and `rand`, and `crt.h` includes Watcom's headers; the `crt_` names and their
  aliases in `watcom.lnk` are gone. `sosDIGIDetectInit` copies the driver's name with a cast to HMI's `PSTR`, without which 10.0 inlines `strcpy`.
- **`_cdecl`**: `fonts_load`, `fonts_free` and `string_to_upper` leave EBX alone, as the original does; with the keyword they are exact.
- **A discarded one-byte result moves stack slots.** `Object::unload` is exact when it calls `mem_free` with its real prototype (`bool`): the unused
  byte is one more name in the compiler's list of locals, and the two `delete`s' temporaries change places. `astro_draw_sector_view` has the original's
  instructions since its locals `screen_pt`, `floor_tri` and `temporary_box` are declared in that order; only stack slots differ.
- **Byte tests:** `g_cheat_ship_letter` is a `signed char`; `*filename == (char)0` in `sounds_load_ambient_track`.
- **`int` or `unsigned` index:** `g_combat_state->ships[i]` loads the pointer first with an `int` index, the index first with an `unsigned` one. An `int`
  compared with an `unsigned` count still gives `jae`. With that, `help_run_flight_preview` is exact (its cheat test is two nested `if`s).
- **More 10.0a workarounds that hid the answer:** `short xz_end` in `astgrid_draw_selected_slices` is an `int`.
- **`(float)(double)detail`** in `texture_grid_zoom_in` and `_out`: an extra conversion makes an operand "harder", so the compiler evaluates it first.
- **lib3d and its globals:** `viewport_update` and `viewport_set_rect` are exact as plain statements on the globals, without locals; a clamp is
  `if (x0 < 0) g_view_x0 = 0; else g_view_x0 = x0;`. `viewport_get` divides by `(float)width`. The scale in `sin_cos` is a literal: the compiler loads
  a named variable once, a literal each time.
- **`energize_run_sprite_effect`** (0.65 to 0.93): accessors inlined, the dissolve inside the wait loop, `beamOut == (char)0`. Stack slots are left.
- **FVF codec** (`lib/fvf.c`): `FvdProcessVideoFrame` returns a `short` and leaves early on an error; the counters of the offset tables are unsigned.
  That function was a file of its own (`lib/fvfframe.c`): zeros lie before it, not the compiler's filler.
  `FvdInit` (0.84 to 0.98) returns a `short` too, and stores each allocation before it copies it: `p = g_fvf->allocs[n] = fvf_locked_alloc(size, r)`.
- **Named doubles in the 3D maths** (`math3d.c`: `euler_to_matrix`, `rotate_axis`, `matrix_to_euler`, `matrix_from_dir_up` now exact): the
  frame size tells how many variables the original had. Each product used twice is a `double` of its own (`sbsa`, `xx`, `n2`), a rotation matrix
  is `float m[12]` (3 x 4, the last row unused), and a sign test is `if (a >= 0) { if (b < 0) ... } else ...`, not `if (a < 0) ... else if`.
- **Now**: 2,448 of 2,465 functions; 1,821 of the game's 1,825 and 97.2% of its bytes.
- **A register can depend on a type elsewhere**: in the unoptimised game code the choice of `eax` or `edx` in one statement can change with a `float`
  or `double` cast in a later one (`SHIPUNIT::link_gauges`: one ratio is `(double)power_setting / max_power`). That cast also showed that the SDL
  build saved the gauge's marker as 51 where the original saves 52.
- **Stored through a variable**: `offset = -f->where; entry->offset = offset;` and `n = &z->entries[z->count]; *pp = n;` give other registers than the
  one-statement forms (`zip_add_file`). A result nobody looks at is not assigned or tested (`inflate_dynamic`).
`zip_find` and `zip_add_file` test `z->hash[hash]` before they take its address, and `zip_add_entry` counts through the hash table with an index.
- **`model_commands_run` missed two stores**: the original ends with `g_model_setting_count = 0` and keeps the stack depth in `g_model_stack_top` (0x1888a4, which nothing reads). Ours left the count at -1.
  `emu_compare.py` now compares both. Popping with `n--; b = stack[n];` and one variable for the value of `OP_SET` took it from 0.73 to 0.96.
- **One temporary for every relocation**: `q = p->x; if (q != 0) { q = q + base; p->x = q; }` with the same `q` throughout keeps it in one register. `p->x += base` takes a new register each time.
  `model_load` went from 0.85 to exact this way. A `push 0` where we had `push eax` showed that the inline `memset` clobbers `eax`.
- **A frame 4 bytes too large** means that one named variable is an unnamed expression in the original (`camera_set_fov`).
- **One inline-assembly block, several pragma bodies**: a body holds at most 127 bytes. Only the first part takes arguments, the others go on in its registers (`INV_RUN` in `3d/palette.c`).
  Passing the arguments to each part counts as eight uses and changes the register priorities: `inverse_build` went from 0.76 to 0.79 (0.96 with registers masked).

## 2026-12-24: a match that depends on a path

`mono_debug_init` (lib/win.cpp, 1,333 bytes) compiles to the original's bytes or not depending on the length of the paths given to Watcom, with the
same source. `verify_trek.py` therefore gives the compilers paths relative to the repository, so the figures are the same wherever it lies.

## 2026-12-23, tenth round: tables, travel times, movie headers

- **Named:** loose-file directories (`CD_*`, `BASE_*`), trigger record sizes, unit indexes of the two unit tables, shield sides, the clock of a journey (`warp.cpp`), beam and torpedo limits, star class limits, the galaxy grid, hues.
- **Movie headers:** all 27 `.FVF` files were read. The first word of each header is its own size, the audio header's second word is the sample format (we had called it the channels), and a chunk also holds the size of the one before it. [data]
- **Wrong names corrected:** `BridgeCrewSprite::animation` is the sprite's layer, and the two numbers before it a place on the screen; a torpedo's `launch_offset` is its speed; the `font` that the star map passes to the text wrapper is a margin, which the wrapper ignores.
- **Not a struct:** `g_computer_reading_table` is a plain int table. Indexing a struct of three ints compiles differently.
- **Unknown fields:** the last `reserved_NN` are now `untouched_after_x` (or `untouched_at_start`): the name says where the gap is, because no code reads or writes it and the binary cannot say what it was for. Four that the code does set to 0 are `unused_zero`.
- **Plain numbers:** every drawing call was read too: about 170 button, window and text places have names, and the key list, grid, gauges and list rows are built from named sizes. What is left are small offsets inside a widget (`left + 1`), one-off places, buffer sizes, loop counts, bit packing, random ranges and tuning values.
- **Reviewed:** the line above and the older counts below are superseded. No `case` label is a plain number any more, and about 1,300 more numbers got names. `src/NUMBERS.md` lists every number of 3 or more that is left in the game code by class, with the reason it stays; the ones no rule explains were looked at one by one. `tools/src/number_review.py` makes that file and fails when a number has no reason. The rules read the code around a number: they explain what kind of number it is, not that each value was checked against the original's intent.
- **Tools:** `assemble_module`, `draft_lib3d`, `draft_trek`, `methodize`, `put_funcs`, `rename_syms`, `seed_trek` and `structify` still mention `NOPROTO` or `protos_loose.h`, which are gone from `src/`.

## 2026-12-23, ninth round: unused fields, pictures, animations
Same figures: 1764 of 1832 (90.3% of the bytes), with 10.0a.
- **Pictures:** the numbers of the pictures in the screens' archives are named after what each picture shows: `combat_art.h` (SPACE.MRG),
  `engineering_art.h` (eng01b.mrg), `astro_art.h` (astro.mrg), and an enum in the .cpp file for the smaller archives.
- **`unused_NN` fields** are named after what they hold (`unused_flag`, `unused_timer`, `always_one`): they are set or saved, and nothing acts on them.
  `WorldObj` +0xb8 is a `DelayedAction` (24 bytes) that the game saves and never uses.
- **Codes:** the animations of a conversation, the directions of a step, the battle scripts 0 and 11, and `SCREEN_CODE`/`SCREEN_ARG_BITS` for the packed next screen.
- **Played in DOSBox** (full build, the world saves): menu, away screen with a crew that walks, bridge, star map panels, tactical with an enemy, engineering, a hail.
  Not played: a phaser shot on foot, the tricorder, the transporter, the system view, the credits.
- **Unknown fields:** 92 `reserved_NN` are left. No code in `src/` touches them, so their number is their offset and nothing more is claimed.

## 2026-12-23, eighth round: one prototype per function, codes.h split
Same figures: 1764 of 1832 (90.3% of the bytes), with 10.0a.
- **Prototypes:** every function has one prototype, in `include/<module>.h`. `protos_loose.h`, the 1228 `NOPROTO_` guards and 1186 prototypes inside
  .cpp files are gone. Only prototypes with a different argument count stay in a .cpp file (a struct passed whole where the function takes three ints).
- **What the callers' code says about a parameter:** a constant for an `int` parameter is `push 0x14`; for a `short`, `char` or enum parameter it is
  `mov eax,0x14; push eax`, and a cast at the call does not change that. So the font, width and phrase arguments of `universe_describe_*` are `short`.
- **Two calls keep a cast** (the first now only in `saveio_conversations`) because the original's callers saw another prototype than the definition: `MEM_FREE_NO_RESULT` (`include/util.h`) and
  `weapons_beam_hit_roll` in `weapons_fire_beams`.
- **Names:** `codes.h` keeps the screens, the hotspots and the difficulty; the other groups moved to the header of the module they describe.
  `lib/win.cpp` includes `colors.h` and `cues.h` only for the register choice in `mono_debug_init`.
- **`sounds_load_ambient_track` is game code** (`lib/sounds_opt.cpp`), although it lies in `lib/`; the figures have always counted it so.
- **No class hierarchy with virtual functions in `object.cpp`:** the evidence is in `include/object.h`.
- **Played in DOSBox** (full build): boot movie, bridge, computer, star map, engineering, combat, pause, saving and loading; the original was run beside it for the star map.
  Not played: the transporter, plotting a course by hand, the system view, the credits.
- **Unknown fields:** 92 `reserved_NN` and 85 `unused_NN` are left. Their values in the game's files are noted where they say something.

## 2026-12-23, seventh round: structs, macros, literals
- **`PanelRect`** (`include/panel.h`): the place, click area and size of every panel control are one struct of six ints. The 8 bytes after each rectangle
  were `reserved_NN`; the original's static tables show that they are its width and height [data: 0x166f04, 0x166934, 0x166b1c, 0x166664, 0x167604].
  The static tables are worth reading for other unnamed fields as well.
- **`SpriteTable`** is a class nobody had identified (`g_sprite_table`, 0x20fa10). Partial copies of `CombatShip`, `Object`, `ShipMotion`, `Material`
  and others in single files are replaced by the real types.
- **Pooled literals:** 111 "globals" at 0xf0000-0x102a00 were the compiler's constant pool; they are named values now. `debris_inherited_speed` stays an
  extern: as a literal it changes the order of one sum in `fx_ship_destroyed`.
- **`energize.cpp` had two bodies**, one per platform; the second did not compile. It has one body now, by the merge rule.
- **Wrong names fixed:** the planet's "size" is its class; "has a ring" is an asteroid belt beyond the planet (the game's own string says so); planets,
  moons and systems were tested with window flags; `screenio_debug_*` build panels.
- **`mono_debug_init`** reads only `classes.h`, `string_casts.h` and `mono_needs.h`, so most headers can grow freely. `combat.h`, `object.h`, `newwins.h`,
  `lists.h` and `codes.h` still reach it.
- **Out of place:** 52 functions carry a note. None was moved: their addresses lie among the functions of the file they are in.
- **Played in DOSBox** (full build of `5cfb4614`): boot movie, bridge, star map panels, tactical, a hail, engineering with its delegate switch and WEAPONS page.
  Not played: the transporter, plotting a course by hand, the star map's system view, the computer, the credits, saving and loading.

## 2026-12-23, sixth round: magic numbers and placeholder fields

- **New headers:** `include/astro_codes.h` (kinds of place, body states, system flags, angles, warp factors) and `include/object_codes.h`
  (walk types, sprite kinds, the marks of a saved game). Values of one file are `#define`d at the top of that file.
- **`g_main_window_flags` was not a variable** but the second byte of `g_main_window.flags`; its 0x40 is `WIN_SORT`. `energize.cpp` still
  reads the byte, because its one unmatched function is closer to the original that way.
- **Padding:** 65 `reserved_NN` members that only fill up to the next aligned member are now `_padNN`.
- **Numbers left** (counted by a script that skips 0, 1 and 2): about 1500 screen positions, 1290 call arguments, 1030 indexes,
  690 source line numbers (the original's `__LINE__`, which must stay), 770 comparisons and 840 assignments.
- **Fields left:** 139 `reserved_NN` (nothing in `src/` touches them) and 66 `unused_NN` (set, copied or saved, but nothing in `src/` acts on them).
  The code gives no evidence of what they are for.
- **Limits that do not mirror each other:** a torpedo's lock is tested against 0x564 and 0x3b4c, not 0x3a9c. The bytes say so [asm].

## 2026-12-23, fifth round: magic numbers
Same figures: 1763 of 1832 (90.1% of the bytes), with 10.0a.
- **Colours and fonts** (`include/colors.h`) are named after the ramps of STANDARD.PAL and the FONTn.FON files; `ENG_*` are colours of eng00a.pic's own palette.
- **Ship flags** (`ShipFlag`, `combat.h`) are named from the code that sets and tests each bit. Bits 8 and 0x10 are set and never tested. 0x10000000 is the
  mother ship opening or closing (it was called "torpedo refused"), 0x8000000 a ship that is not hostile until it fires.
- **Screen rectangles** used more than once are `#define`s at the top of their file. The other coordinates are the layout of one picture and stay numbers.
- **Every cast was tested alone**, none left out: the 2362 that remain change the code when removed or are needed by the types.
- **Header size changes code.** Watcom's register choice in `mono_debug_init` (`lib/win.cpp`) flips when enough declarations are added to the headers it
  reads. Put new enums in the narrowest header, and look at the exact *count* after a header change (2178 / 2137 of 2245 functions, libraries included).
- **Played in DOSBox** (full recompile of `d3628f12`): menu, quit question and its NO, bridge, star map with its three panels, tactical damage and sensor pages,
  engineering with a unit's data and the power graph, the computer and one of its topics. Not played: plotting a course by hand, beaming back up.

## 2026-12-23, fourth round: declarations, one type per record
Same figures as below: 1763 of 1832 (90.1% of the bytes), with 10.0a. No function lost its match.
- **Every pointer cast was tested on its own** (`tidy_try.py casts`; `build/w10/tidy_why.tsv` says why each remaining one stays: `bytes` = the code changes
  without it, `error` = the types need it). Most of those that go away do so after a declaration is corrected, so run it again after each such change.
- **One record, one type.** Seven private copies of `ListNode`, `MousePollState` (= `MouseState`) and six loose globals inside `g_space_mouse` are gone.
- **A ship's event scripts are story entries.** `CombatShip::scripts[16]` holds `MajorOrd` (a condition and its results, from the LOOK entries of the ship's
  story object), not the tactics class `SCRIPT`: `ai_run_ship_script` and the destruction code hand the two members to the story's condition and result functions.
- **0x7003 is the phaser, 0x7001 the tricorder [data]**: the transporter keeps the phaser off Morassia.
- **Audio cues** (`include/cues.h`) are named after a transcript of each recording.
- **Methods:** a function that accepts a null ship (null = the Enterprise: `DEFAULT_SHIP`) stays a plain function; the rest that take a class first are methods.
- **Played in DOSBox** (full recompile of `ddc7640a`): boot movies, menu, the opening fight to the enemy ship's destruction, sensors and damage pages, back to
  the bridge, a dialog choice that sets a course, the warp movie, warp flight, the distress call on the view screen, arrival at Cymkoe IV, the turbolift menu,
  the transporter room (the recommended team walks onto the pads), energizing with its effect, and on the station walking, the tricorder on a person, the
  paused menu and its RESUME. Not played: plotting a course by hand on the star map, beaming back up, engineering and the computer since this round's changes.

## 2026-12-24: clipping and the row fillers
`3d/clip.c` is exact (17 of 17), and so are all 200 row fillers, with either compiler. What the bytes say about the original:
- **The fillers were eight object files, one per table**, from shared macros or include files: `spans_*.c` here, with the body in `span_function.h`, `span_rows.h`
  and `span_row.h`. Watcom gives up on one file with all 200.
- **Each function has its own order of local variables.** That order decides registers and stack slots, so it is written out in each file (`LOCALS`).
- **The textured, lit and faded ones without blending, at single pixels, have a loop for each kind of texel step.** With the depth buffer, a steady light and a
  steady fade there is a fifth loop for a row on one texel: it looks the colour up once.
- The order of an addition matters (`screen + fill` or `fill + screen`), and so does where the depth is read (`Z_LATE`).
- The last three (`span_z_x2_texture_light_fade`, `_light_fade_step` and `_light_step_fade`) are exact since all of them declare
  `zbuf, light_row, fade_row, texel, dst, z, dz, count, x`, most likely the original's own order. Climbing from the old orders got stuck: start such a search from random orders.

## 2026-12-23, third round: classes, macros and tables
1763 of 1832 game functions (90.1% of the code bytes) are exact with 10.0a. What the bytes confirm about the original source:
- **`MIN` and `MAX` were macros** (`minmax.h`): written with them the functions are exact. `camera_unit_group_gauge` is four of them in a row.
- **The fatal error block was a macro** (`FATAL_ERROR` in `fatal.h`), with each use's own file and line.
- **Constructors are real constructors.** `self = base_init(self, ...); self_ref = &self; return self;` in a decompile is what Watcom makes of `X::X(...) : Base(...)`.
  Windows, sprites, `AstroBox`, `AstroCoordPair`, `AstroCourse`, `Computer`, `PlanetGlobe` and `WarpFuelState` have theirs; static objects still call them by address
  (start-up table 0x18946e; the compiler makes the same calls).
- `'\0'` and `0` compile differently in about 50 comparisons of a `char`: do not swap them without a byte check.
- `energize_run_sprite_effect`: `delete beam->overlay` scores lower (0.69) than the explicit destructor call (0.717), so the call stays.
- **Played in DOSBox** (full recompile of `17b6f5cd`): boot movies, menu, bridge, dialog choice, computer, star map (all three views and tabs), engineering, tactical in a
  fight (phasers, sensors, damage, tactics), a hail, and an away room with a four-man crew: walking, scaling, the tricorder and its RESUME. The original was run through the same
  opening fight as a control: the SENSORS range, heading and closure boxes start blank there too. Not played: the transporter effect, a beam-down, plotting and flying a course.
- **When a type changes, check with `verify_trek.py`, not only that it compiles:** `*(int *)(i * 4 + p)` with `p` retyped to `int *` still compiles and is wrong.

## 2026-12-23, second round: the functions with the most differing bytes
Six more library functions are exact (`palette_set`, `palette_load`, `blend_build`, `shade15_build`, `texture_load`, `euler_to_matrix_zxy`): 2177 of 2245
checked functions, 2136 with 10.0a. The game code figures below do not change (these are all lib3d).
| function | before | now | | function | before | now |
|---|---|---|---|---|---|---|
| `FvdInit` | 0.58 | 0.84 | | `tri_setup` | 0.19 | 0.91 |
| `energize_run_sprite_effect` | 0.60 | 0.72 | | `fog_set` | 0.44 | 0.84 |
| `rotate_axis` | 0.35 | 0.69 | | `pal_fade` | 0.46 | 0.88 |
| `viewport_update` | 0.34 | 0.60 | | `light_tables_build` | 0.36 | 0.95 |
| `viewport_set_rect` | 0.20 | 0.61 | | `tri_grad_uv` | 0.66 | 0.78 |

What the original's source looked like, seen from these:
- **lib3d works on its globals directly.** The compiler caches them in registers and writes them back before a call or at the end; a reload after the call gives it away.
- **`x / len` twice becomes `x * (1 / len)`** (`-on`): the source divides. Doubles go straight into `float` parameters, without a `float` local.
- **`*pal++`** three times becomes `[eax]`, `[eax+1]`, `[eax+2]`, `add eax,3`. Fill loops walk one pointer per table.
- **`T *p = &table[i]` declared inside the loop** gives a walking pointer and a copy of it.
- `sounds_load_ambient_track` has the original's instructions; most of what differs is `ebx` and `ebp` swapped. `gif_decode` was 0.53 and is 0.83: the original
  returns through a result variable (`err = 3; goto done;`), and the two short-data tests of each refill share one failure exit. `emu_compare.py` runs it on whole and damaged GIF data.
- Tools: `tools/src/climb_match.py` (climbs over declaration order, independent statements, operands and comparisons) and `tools/src/variant_try.py` (scores rewrites).
- Tested in DOSBox after a full rebuild: boot movies, away room, new game, bridge, view screen, tactical with phasers and a ship exploding. The transporter effect was not run.

## 2026-12-23: 90.1% of the code bytes with Watcom 10.0a
1763 of 1832 functions were exact. (The game's compiler is 10.0: see the entry of 2026-12-24.)

- **Watcom 10.0b is not the game's compiler** (checked 2026-12-23, `vendor/WATCOM10b`, C/C++ compilers of 1995-01-11). It gives exactly
  the same matches as 10.0a (2130 of 2245 checked functions, none gained, none lost), and its rule for `x = -y` is the same bytes.
  The runtime rules it out too: the game contains 10.0a's `atan387`, `trig387` and `strtod` modules byte for byte (0xb7004, 0xb7702,
  0xc78b8); 10.0b rebuilt all three for the Pentium FDIV fix, and its versions do not occur in the game.
- **Classes** (checked 2026-12-23): each of the 46 class names in the game's allocator tags (`build/dos/classes.h`) has a real type in `src/`, some under a
  clearer name (board = `ShipBillboard`, SndPtr = `AudioSample`, OBJLIST = `ObjectRec`, OBJECT = `Object3D`, win* = `Mono*`).
- **Functions that seem out of place** (53) carry a comment and were not moved: their addresses lie inside the block of the file they are in, so the
  original compiled them there.
- **Played in DOSBox** (2026-12-23, full recompile): away room from a save, new game to the bridge, computer, astrogation, engineering, tactical (phasers,
  torpedoes, all six pages, a hail). Not played: tricorder, a beam-down (the transporter
  room opens), walking with a crew.
- **Library code is C again** (2026-12-23): 116 functions that src/ carried as disassembly (HMI SOS 78, UVBELib 14, PM/Lite 24) are C, all byte-exact with
  Watcom 10.0a, not 9.5. Only what the vendors wrote in assembly is left as assembly: `sosdrv.asm`, `sostimer.asm`, `_pmlite.asm`, `fvfcodec.asm`,
  and the game's own `lowlevel.asm`. 9.5 is the compiler of the FVF library only.
- **What the assembly block 0x329b0-0x36e53 is** (2026-12-24). 16 KB in one block, 0x329b0-0x36e53: images and their unpacking, palette, text, VESA and the cursor, lines,
  mouse, timer, DPMI locking, ADPCM, doubling of movie pixels, keyboard. All labels are named and every function is described.
  - It was not inline code of the C++ files: it is one contiguous block with its own data tables; functions jump into each other, share locals of
    one frame, return values in registers and the carry flag, and are used as jump tables. The compilers here inline assembly only as `#pragma aux`,
    which the 3D library does (fixed point steps, fills).
  - Three functions were C: `adpcm_decode_mono`, `adpcm_decode_stereo`, `screen_draw_transparent`. [asm] They alone in the whole game save EDI, ESI,
    EBX in this order and test with `sete al / test al, al`; [inf] GCC 2 output pasted as assembly. The Mac version has the same ADPCM decoder as
    compiled C (Mac 0x18281c, 0x182b24: same state structure, same loops for 16 and 8 bits, same signed halving), so its source was shared C.
    On DOS they are inline assembly for the bytes; the other builds compile the C.
  - Hidden in the data: `cd_first_drive`, `cd_driver_request` (MSCDEX, not called).
  - **What has a C version on the Mac** [dec]: one run of cpputils.cpp, Mac 0x181cc8-0x183cfc, compiled C with the same arguments in the same order:
    `image_unpack` and `screen_draw_packed` with their fixed and plain variants, both ADPCM decoders, `screen_draw_hline`, `_vline`, `_line`,
    `_image`, `_image_clipped`, `_scaled`, `_transparent`, `screen_put_pixel`, `blit_set_transparent_color`. (Names in tools/mac/labels.txt.) The
    unpackers fit best: on DOS too they are three routines with complete C-like entries, of which two are never entered at the top. The line
    and scaling algorithms are written differently, so those are two implementations of one interface, not one source compiled twice.
    Which came first, the C or the assembly, the binaries do not tell; on DOS these are assembly (register arguments, shared frames, carry results).
  - No sign of C: VESA, cursor, mouse, timer, DPMI, keyboard and critical error handlers (interrupts, ports), the doubling of movie pixels. The text
    routines were not looked for on the Mac.
- **The part that draws, unpacks and decodes is in shared C files** (2026-12-24): `lib/draw_image.c`, `draw_line.c`, `draw_text.c`, `unpack.c`, `adpcm.c`.
  42 functions; the MS-DOS build has them as inline assembly, the other builds as C. `lowlevel.asm` keeps the hardware and a few drawing routines, most of which nothing calls.
  - Watcom's `#pragma aux` takes 128 bytes, so a function is a row of pieces. Plain C cannot give these bytes: the original's assembler wrote register
    moves as `8B /r`, Watcom as `89 /r`. `push offset label` is the stack argument of the next piece, which Watcom pushes itself.
  - Two functions of a file that end in the same pieces: `-s` merges the ends (seen with `screen_draw_packed`). Cut one of them differently.
  - `screen_draw_string` is `jmp short` to the next function: Watcom drops its own tail call and runs on into `screen_draw_text`.
  - The two "fixed" unpackers are one function each. The catalog had their code branches as ten functions (now size 0 in `extra_funcs.tsv`), and
    counted the ADPCM tables to `dpmi_restore_interrupts`.
  - **The original's quirks, found by running both** (`emu_portable.py`) and kept in the C: `screen_draw_scaled` leaves out the lowest row at the clip
    edge and restarts its error term behind the hidden pixels; `screen_draw_line` leaves out the last pixel of a level line of 5 pixels or more;
    `image_unpack` does nothing for a reference to a plain picture. Our SDL code had none of these, and wrote a header in `image_to_masked_words` that
    shifted the pointer's picture.
- **Bug fixed: the build skipped the boot movies** since the value type search (3bf6391b). `retype.py` had turned `x = x * 120 / 100` into
  `x *= 120 / 100` (times 1), so the archive directory in `zip_add_entry` never grew; `sounds_load_ambient_track` had the same error in the
  music volume. The tool now refuses such rewrites. Every other compound assignment of this shape is in a byte-exact function.
- **Stack slots:** locals and hidden temporaries share one list in creation order, so declaring a local at its first use, mid-function, fixes most slot
  differences (`tools/src/slotplace.py`, `declscope.py`). `if (0) return` in five functions (astro ×2, universe, newwins, adminmnu) only places the return slot
  or temporaries; what the original had there is not known.
- **`volatile`:** `fvf_open` matches only with the game clock, which the timer interrupt advances, read as volatile.
- Left, 30 functions; the largest: `help_run_flight_preview` (one load order), `astro_plot_course` (registers of a struct copy), `astgrid_draw_selected_slices`,
  `astro_draw_sector_view` (stack slots), `inflate_dynamic`, `astro_build_space_boxes` (one loop exit), `energize_run_sprite_effect` (0.61).
- Tested in DOSBox: teaser with sound, title, bridge with voices, admin menu, new game, loading a save into an away room, star map,
  sector view, computer, tactical with an enemy ship, engineering, a hail. Not tested: the tricorder, the transporter, firing weapons, ship destruction,
  walking with a crew.

## Sprites, 2026-12-22: 1606 of 1832 exact (66.9% of the bytes, weighted similarity 98.0%)
`lib/sprite.cpp` went from 18 to 34 of 34 exact, on a real `Sprite` class (`include/sprite.h`) with `SpritePath`, `SpriteWaypoint` and
`SpriteCache`. The four stubs 0x2767d, 0x2768e, 0x2769f and 0x276b5 are not named yet.
- Since 2026-12-23 nothing of the original image is linked: all code and data come from `src/` and Watcom's libraries.
- Bugs of our draft, found by matching: `sprite_run_script` went on after EXIT, PAUS, TIME, RAND, OBJS and SETI, where the original returns;
  `sprite_destroy` called `Object::fall_stunned` instead of `Sprite::free_path`.
- **`if (s->width)`** compiles to `cmp word ptr [..],0`; `s->width != 0` loads and sign-extends first.
- **`if (a) if (b && c) { ..; break; }`** followed by the other branch differs from `if (a && b && c) {..} else {..}` in one jump target only.
- `(char *)list - 0xc + list[n]` fixes the order of the operands; `list[n] - 0xc + (char *)list` does not match.
- Tested in DOSBox, all sprite code from src/: the away screen of world 4 (looping animations), the bridge after NEW (speech image over Picard,
  idle animations). Not tested: scaled sprites walking a path (needs a save with a crew; see `todo.md`).

## Windows and dialogs, 2026-12-22: 1590 of 1832 exact (64.8% of the bytes, weighted similarity 97.7%)
`lib/newwins.cpp` went from 45 to 64 of 70 exact, with one class hierarchy in `include/newwins.h`: `NewwinsWindow`, `FramedWindow`, and on it
`TalkWindow`, `QuestionFrame`, `ScrollTextWindow` and `PopupMenuWindow`. Every function has a name and a brief.
- **All files now compile with `-bt=dos`.** The compiler runs on NT and otherwise defines `__NT__`, which made `struct find_t` 0x120 bytes
  instead of 0x2c in `newwins_register_directory`.
- **`a = new X(..)`** has two stack slots of its own. Declare the locals that lie above them after the `new`, at their first use.
- **`if (a && b) {} else {..}`** compiles differently from `if (!a || !b) {..}`; an empty `if (x == N) {}` leaves a bare `cmp` (the F1 key test in
  `newwins_run_window_events`).
- `newwins_register_resource` ignores the result of `stat`, as the original does; our draft had added a test.
- Left: `newwins_frame_drag` .988 (`-x`, as in `util.cpp`), `newwins_draw_themed_frame` .995 (operands of one sum swapped), and the position of
  one stack slot in `newwins_button_init`, `newwins_create_scrolling_text`, `newwins_run_window_events` and `NewwinsWindow::mark_overlapped`.
- Tested in DOSBox: the "contact the ship" question (drawing, dragging, hover, answer, background put back), admin menu, away screen. Not tested:
  talk boxes, scrolling texts and popup menus (they need a save with a crew; see `todo.md`).

## The away screen, 2026-12-22: 1571 of 1832 exact (62.7% of the bytes, weighted similarity 97.4%)
`objects/awayteam.cpp` went from 38 to 80 of 84 exact, rewritten with real structs (`include/away.h`), names and comments.
- **Small enums are one byte.** Watcom 10.0a stores an enum of small values in a byte: `cmp byte ptr [g],N` for compares and a `switch` with
  unsigned byte compares, but `mov eax,[g-3]; sar eax,24` when passed as an int. `AwayVerb` and `WinEventType` (`WinHandler::event`) are such enums.
- `i++` on an int as a loop step loads the old value first; `++i` is a bare `inc`. The original uses both.
- `if (a) if (b) {..}` and `if (a && b) {..}` compile differently, and so does a loop bound written as `sizeof(a) / sizeof(a[0])` (unsigned).
- **Crash fixed:** loading any away screen wiped the data segment. lib3d's canvas size (0x2114c4/c8) and the display size (0x105340/44) were both
  called `g_screen_width/_height`, so `load_screen` read 0. The 3D pair is now `g_canvas_*`; `tools/src/check_globals.py` (run by
  `build_trek_dos.py`) refuses a name with two addresses.
- Left: `dbgmenu_combat_toggle_debug` .90 and `away_mission_loop` .98 (order of temporaries), `awayteam_load_room_ambience` .99, and
  `awayteam_inventory_add`, whose code is equal but four bytes shorter.
- Tested in DOSBox: boot, bridge, admin menu, LOAD, away screen of world 4 screen 1, verb button, cursors. Not tested: anything that needs a crew
  or an inventory (the generated saves have neither; see `todo.md`).

## Movie player and sound mixer, 2026-12-22: 1529 of 1832 exact (59.3% of the bytes, weighted similarity 96.9%)

`platform/dos/fvfaudio_opt.cpp` and `lib/sounds_opt.cpp` were rewritten from the asm with HMI's own headers (`include/hmi`). Nothing of
either comes from the original image any more. Checked in DOSBox by recording: the movies and the bridge ambience
sound, and the recorded bridge dialogue correlates 0.97 and 0.985 with `fe000125.vac` and `fe020002.vac`.

- **`lib/sounds.cpp` was built with `-5s -onatx -s -j`**: `-j` makes plain `char` signed (`movsx`), which no other file has shown so far.
- **Empty functions mark the code ranges that are DPMI-locked.** The compiler folds them into a neighbouring `ret`, so they have no
  address of their own (0x23788, 0x234ec). Name them `*_code_start` / `*_code_end`: the compare tools then leave them out.
- **A handle and a typed pointer** (`handle = alloc(); sample = (AudioSample *)handle;`) give the two registers with the same value.
- Left: `sounds_load_ambient_track` (0.52: same calls, globals and structure, but `ebp` and `ebx` are assigned the other way round and
  the locals have other slots), `sounds_init` (0.88, order of the stores), and four others at 0.99.
- **Permuter error, fixed.** `permute.py` could turn `x -= n;` into `x -= n != 0;`. It had done that twice, both in `sounds_opt.cpp`;
  a search of the tree found no other harmful case. It no longer adds or drops a comparison outside a condition.

## Second pass of 2026-12-22: 1504 of 1832 game functions exact (58.2% of the bytes, weighted similarity 96.5%)

Rewritten from the original's code with real structs: `lib/lists.cpp` (19/19), `lib/win.cpp` (78/79), `main/adminmnu.cpp`
(21/22), `lib/util.cpp` (33/41), `lib/cpputils_opt.cpp` (13/14), `movement/phasanim.cpp` (15/17), `astro/encountr.cpp` (10/13).
The older sections below keep their text; where they call a function of these files a near miss, this section wins.

- **Negation.** Seven of the eight functions left in `util.cpp` differ only in `neg eax; mov [t],eax` (original) against
  `mov [t],eax; neg [t]` (ours). 30 flag sets and about 30 spellings gave the same result; the cause is unknown.
- **`lib/cpputils_opt.cpp` was built with `-5s -onatx -s`**, without `e` (inline expansion). `lib3d` does need `-oneatx`.
- **Window callbacks return `short`** (`adminmnu_draw_lights`, `key_read_one`): the return value then has a slot above the locals.
- **Case labels in the source's order.** The compare tree of `adminmnu_key` depends on the order of its `case` labels.
- `adminmnu_run` (0.99): only the slot of the return value. `mono_debug_init` (0.99): one store uses edx for eax.
- `cpputils_show_picture` (0.99): `mov ebx,esp` is scheduled before a call instead of after it.

Logic errors of the decompiled text that this pass fixed: the frame characters of the debug windows were read from
wrong addresses, `makeitso` was compared with and copied over a string literal, the memory-find commands passed no
argument, and the saved-game section table was read from a string.

## Pass of 2026-12-22 (lowest-match first, 3-5 variants per round, stop after two rounds)

Method: `build/w10/_rank_low.py` ranks `build/w10/match_rows.tsv` by similarity; each function was rebuilt from the
original asm (`verify_trek.py --show`, `build/re/showdiff.py`) with 3-5 variants per compile round.
Game-code weighted similarity went from 93.01% to 93.5% (`match_report.py`); exact functions 1147 -> 1199.

Made exact (byte-identical after normalisation):
- `screenio.cpp`, all 20 functions (0x29621-0x2ad49). The decompiler's `*(int *)(*(int *)(p + 4) + *cur * 0x54 + k)`
  form loads the base before the index; the original computes the index first, which only a typed struct
  array (`win->items[*cur].a1c`, `g->r84[i].w[0]`) produces. One table of item/record structs and a generated
  builder per item kind fixed 19 functions. `sound_is_playing` must return `char` (a `bool` prototype adds a store).
- `lists_remove` 0x2b76f (two-return form, `prev` declared before `node`), `lists_sort` 0x2b8eb (the swap
  temporaries are block-scoped inside the `if`, which puts the return temp above them).
- `damage_leak_chance` 0x6eca1, `SHIPUNIT::shield_power_percent` 0x6f8d1, `astro_course_init_default`, `AstroCoordPair::AstroCoordPair`, `AstroCoordPair::operator=`
  (6-byte `#pragma pack(1)` records copied member-wise give `movsd; movsw`), `MonoWindow::store_values` (a `switch` with the
  cases in code order 7, 3-4, 0, 5, 8; `atof` declared `double`), `win mono_menubar_click`, `anim_alert_box_clicked`
  (typed `recs[i + 0x23]`), `universe_random_chance` (returns `char`, one block-scoped bool per branch),
  `ai_set_delegate` (a `switch` with case 9 before case 7), `util_gauge_drag_percent/28aef/28b78`.

Later in the pass, also exact: `lists_concat`, `SHIPUNIT::reactor_power_percent`, `damage_unit_power_percent`, `ai_units_reduce_power/76794/76827`,
`SHIPUNIT::command_power_by_type/74283` (typed `UnitRec74` array; declaration order found by experiment), `SHIPUNIT::update_reactor`
(nested `if`s instead of `&&` on the clock/level tests, `step` declared after `gauge`).

Tried two rounds and moved on: `lists_free_node` (307 vs 309, the `do/while` trampoline), `Computer::entry_ptr` (53 vs 55),
`adminmnu_key` (437 vs 455, compare tree), `cpputils_set_palette` (register scheduling).

Near misses left, with the reason (each had two or more rounds):
- `units_update_power_gauge`, `units_update_request_gauge` (now ~99%), `awaycurs_find_region_at` (678 vs 676 bytes), `ai_aim_beside_target` (351 vs 349):
  the only difference is `-x` stored through a temp. The original negates in a register (`mov eax,x; neg eax;
  mov [t],eax`); Watcom 10.0a emits `mov [t],eax; neg [t]` for `-x`, `0 - x`, `~x + 1`, and a block-scoped copy.
  `x * -1` emits `imul`. No source spelling found.
- `ai_aim_beside_target` also: the original tests `b == 0` then `!texture_ship_is_cloaked()` with a `je/jmp` trampoline that
  neither `&&` nor nested ifs reproduced.
- `adminmnu_key` (437 vs 455): the key filter's compare tree (`jb/jbe` pairs on 0x7c..0x7e) is not what a
  `switch` with the nine reject cases gives. Probably an `if` chain on a byte copy; not found.
- `cpputils_set_palette`, `cpputils_show_picture` (optimised `-oneatx` code): register choice and the order of the two
  `count * 3` products differ; four variants each, no match.
- Signed vs unsigned (the recurring cause): Watcom `char` is unsigned. A `movsx` load in the original means
  `signed char` (`screenio_release_other_items` flag bytes, `awaycurs_find_region_at` region flags, the `adminmnu_key`
  key buffer); a plain `cmp byte ptr [x], k` needs `x == (char)k`; a `jb/jbe` pair means an unsigned
  switch/parameter (`damage_leak_chance`, `ai_set_delegate`); `jl/jg` after a `movzx`-free load means `int`.

## Highest-drift routines

The computer database line indexer at `0x56aa6` improved from 30.88% to
95.76%. It builds separate heading and body line indexes and bounds each
backward word-wrap scan to the current line.

The tactical grid redraw at `0x897a2` improved from 61.32% to 97.42%.
It uses floating-point camera offsets and retains the previous projection
position and the depth lines needed for the next redraw.

The sprite dispatch case at `0x253ac` uses the dispatcher's existing EBP
frame. It reaches `0x26198` to unwind that frame or `0x26193` to continue at
`0x2504a` inside the dispatcher entry at `0x25029`. Reconstructing the
dispatcher together with its jump table preserves these shared branches.

The engineering power update at `0x727c6` improved from 68.84% to 95.79%.
It restores the paused display, power totals by unit category, and the
life-support percentage used for the warning thresholds.

The scrolling text constructor at `0x1f472` improved from 78.59% to 95.94%.
It restores the fixed and automatic layout paths, including arrow allocation
and paragraph measurement.

The FVF PCM queue at `0x1746c` improved from 13.04% to 100% normalized
instruction similarity in the DOS assembly module. The ring split, byte
copy, and 16-bit expansion follow the original instruction sequence.

The tactics position trigger at `0x7ff9c` improved from 31.66% to 95.27%.
It compares the selected axis as a floating-point coordinate and restores the
debug arguments. It also handles literal zero coordinates and invalid axes.

The administration menu click handler at `0x1093f` improved from 61.17%
to 96.36%. It restores the save-slot hit bounds and keeps the ambience
volume preview separate from the stored effects volume.

The resident sound sample loader at `0x21f54` improved from 19.10% to
87.75%. It passes the original allocation arguments and uses the shared DOS
sample record. Register allocation and decoder setup still differ.

The away-mission ambience selector at `0x3b486` improved from 69.85%
to 98.26%. It follows the DOS world and room dispatch tables, including
the alternate track for the activated probe room and the fallback loop point.

The popup menu constructor at `0x1da38` improved from 54.87% to 97.19%.
It restores the DOS allocation and callback registration sequence for the
backdrop and each menu row.

The unit audio dispatcher at `0x74bb4` improved from 57.47% to 97.20%.
It uses the same channel record as the queue processor and preserves
the DOS playback and release order.

The collision avoidance routine at `0x8b634` improved from 65.99% to 96.77%.
It restores the DOS steering and impact branches and reads separation
from the distance routine's floating-point return bits.

The computer database heading renderer at `0x55c3e` improved from 45.13%
to 95.13%. It restores the DOS glyph mappings, underline geometry, and
clipping order.

The tricorder text wrapper at `0x56d4e` improved from 34.41% to 95.56%.
It wraps the heading and description separately and takes the full pixel
width from the caller. The reconstruction bounds the temporary line array
and prevents a long heading word from backing up past the current line.

The transporter room loop at `0x696db` improved from 77.19% to 96.19%.
It passes the briefing flag in the window event record, reads the mission
crew table by address, and preserves the DOS resource teardown sequence.
The sound loader reads the signed flag byte directly.

The torpedo launch routine at `0x85e1a` improved from 78.72% to 95.46%.
It writes the computed launch offsets and flight range to the torpedo pool,
preserves the random launch jitter, and passes integer sound attenuation
to the unit audio routine. The call sequence matches the DOS binary.

The window refresh routine at `0x1b787` improved from 65.56% to 98.72%.
It suppresses paint events for covered windows and refreshes saved
backgrounds using the original rectangle and capture order. Newly allocated
backgrounds start with explicit invalid prior coordinates.

The ship status report at `0x75d5e` improved from 51.56% to 98.32%.
It restores the reactor readiness ratios and the engineering indicator
scaling. A missing combat ship follows the exit path before the timer read.

The astrogation display panel at `0x46d4d` improved from 73.37% to 90.66%.
The reconstruction restores the DOS allocation and constructor sequence for
the filter windows. Most remaining differences concern callback storage.

The route encounter scan at `0x57b80` improved from 54.08% to 89.36%.
It reads the course endpoint and restores the closest-point calculation
before registering proximity triggers. The destination, normalization,
and projection helpers now match exactly.

The tactical track renderer at `0x8acd7` improved from 64.69% to 96.72%.
It restores the original numeric projection for the track points and heading
marker. Its call sequence and global references match.

The monochrome modal loop at `0x2c2ce` improved from 59.41% to 96.62%.
It restores the DOS hit positions for window controls and uses the shared
mouse polling record. Its call sequence and global references match.

The sound-buffer loader at `0x22e70` improved from 33.85% to 54.35%.
It uses the shared DOS sample record, saves decoder state at the loop
boundary, and refills the next block using the remaining resource length.

The themed window frame renderer at `0x1cd1d` improved from 40.87% to 96.98%.
It uses the DOS corner and edge tile layout, and computes each loop's end
before drawing. Its calls and global references match.

The ship-destruction routine at `0x7b1c7` improved from 78.76% to 96.62%.
It shares the debris layout with the explosion updater and preserves the
floating-point fragment positions and the DOS shockwave distance calculation.

The DOS movie opener at `0x179a0` improved from 59.34% to 63.56%.
The playback setup shares its parameter layout with the movie player and
passes the full palette pointer to the DOS video driver.

The planet terrain shader at `0x59224` improved from 33.76% to 97.38%.
It builds five palette bands and shades the output using byte-sized terrain
samples at the DOS map stride. The call sequence and global references match.

The away-team action handler at `0x37f93` improved from 72.04% to 98.37%.
It reads click coordinates from the input record and stores the drag origin
as two words. The call sequence and global references match.

The combat screen loader at `0x95753` improved from 72.67% to 95.37%.
It restores marker headings, hull scaling, and the decimal-to-hex room ID
fallback. The rebuilt routine has the original call sequence.

The combat panel initializer at `0x83436` improved from 88.47% to 96.24%.
The panel and control records preserve their DOS sizes. The rebuilt routine
has the original call sequence and global references.

The ambient track loader at `0x22828` improved from 36.49% to 51.90%.
It shares the DOS sample record with the playback routines and supplies the
data selector when starting a resident sample. Its call sequence and global
references match. Register allocation and control flow still differ.

The shield-hit routine at `0x6d830` improved from 39.75% to 97.23%.
It preserves the shield and unit record layouts, restores the damage
calculation after penetration, and supplies the names in scanner messages.

The DOS transporter effect at `0x62be4` improved from 35.07% to 54.47%.
It uses the original direction-specific sound lookups, overlay table,
and tile traversal. All 14 global references match. Allocation-failure
cleanup, loop layout, and register allocation contribute to the remaining gap.

The system-map image builder at `0x50f54` improved from 62.12% to 96.47%
instruction similarity. It restores the orbital distance calculations, writes
the projected coordinates into the planet and moon image records, and passes
the full palette remap arguments. The remaining differences include temporary
storage for trigonometric results and register allocation.

The galaxy-bounds outline at `0x5432e` improved from 40.62% instruction
similarity to an exact match. It projects eight corners and draws the
selected faces using their actual screen coordinates.

The engineering panel item builder at `0x6c603` improved from 49.76% to
99.54%. Typed controls preserve the DOS item layout and activation callbacks.
Three register choices remain in the packed hotspot address calculation.

The three-plane grid renderer at `0x52454` improved from 55.62% to 98.95%.
It lays out each pair of line endpoints in separate bands and projects
12-byte world points into 4-byte screen points. The remaining instruction
differences are the saved array-constructor count and the plane-mask tests.

The sprite update at `0x2678a` improved from 51.40% to 98.47% instruction
similarity. The waypoint record restores distance-based scaling, and path
completion passes the current object to its callback. The remaining differences
include dimension loads and branch layout.

The away-team HUD builder at `0x39e0a` improved from 66.53% to 93.94%.
It registers the complete window event record, stores full-width cursor art
pointers, and uses the DOS scroll-window flag offset. Watcom still loads
several constructor arguments through registers before pushing them.

The sector renderer at `0x4b746` improved from 65.91% to 97.92%. It
restores the projection frame, screen-point construction and copy, and
signed coordinate loads for depth-sorted sprites and grid drop lines.

The ship motion update at `0x8bc67` improved from 48.82% to 98.01%. It
restores the fixed-point steering angles, rotation of the acceleration
vector, and speed blending with the original timing and curve constants.

The reactor update at `0x72df2` improved from 36.24% to 96.48%. It
restores the two feeds' elapsed-time scaling, efficiency and condition
calculations, damage-adjusted reserve capacity, and output gauge update.

The combat tactics update at `0x77324` improved from 69.05% to 95.73%.
It restores the distance and aim calculations, signed tick comparisons,
and spread controls. Its call targets follow the original sequence.

The engineering panel loop at `0x6ad1a` improved from 70.87% to 95.40%.
It restores the countdown calculation and the original panel dispatch,
including input callbacks and the transition back from the combat view.
The call sequence matches, with two additional reads of the engineering
environment pointer during mouse cleanup.

The window event loop at `0x1be4d` improved from 59.44% to 96.92%. It
uses the original signed event argument and separate mouse snapshots
for motion tracking and Enter-key activation. All 36 call targets and
97 global references match the original.

The phaser beam renderer at `0x423a9` improved from 65.24% to 88.19%.
It restores signed point reads, the original frame calculation for the
impact sprite, and the draw-state flags. The call sequence and global
references match, with register selection and coordinate load order
still contributing to the difference.

The combat ship loader at `0x93ac8` improved from 71.68% to 99.09%. The
original allocator arguments, near and far model records, and field
widths are restored. All 69 call targets match the original sequence.

The transporter room controls at `0x688b0` improved from 74.61% to
96.24%. The typed window event record keeps the callback and its argument
inside the same object. The DOS constructor stack layout and signed
resource indexes restore the original call sequence and global references.

The ship explosion update at `0x7bd96` improved from 54.86% to 96.84%.
It applies per-fragment spin and motion, restores the billboard update and
cleanup sequence, and matches all 24 call targets and 25 global references.

The flight-help preview at DOS address `0x98384` improved from 57.95% to 98.76%
instruction similarity. It now has the original 0x258-byte stack frame, a shared
mouse poll record, and the DOS rotation calculation. The remaining differences
are load ordering, integer negation, and two flag arguments. See the ranked list
in [MATCH.md](MATCH.md) for the next routines by original size and similarity.

The flight keyboard handler at `0x8c86c` improved from 62.45% to 99.02%.
The typed control state keeps the original field offsets. The Watcom build
uses the original 0xec-byte frame and matches the restored double-precision
clamps, camera rotation calculation, and command dispatch.

The selected grid slices at `0x52fcc` improved from 49.85% to 99.87%.
The point arrays use the original 12-byte world coordinates and 4-byte
screen coordinates. The remaining difference is how Watcom pushes the saved
count for the screen-point array constructor.

## Match verification on 2026-12-16

All sixteen routines in `astro/warp.cpp` match after normalization, including trip commit
and both power-table helpers. The Watcom comparison also confirms exact matches for the
typed planet cleanup, space backdrop loader, cloak update and cloak setter. Fifteen caller
relocations use the same typed symbols exported by those four routines.

The combat engage routine's switch table starts one byte later when the routine opens the
translation unit. Placing its definition after `exit_reset` restores the table alignment
and the 613-byte match.

The current report excludes catalog entries identified as padding, compiler records,
and embedded switch tables or case blocks in `tools/src/extra_funcs.tsv`. It lists those
addresses separately so the function count tracks standalone routines.

## Consolidation on 2026-12-15

The active comparison is in [MATCH.md](MATCH.md). The consolidated tree retains all 2,103 previously indexed
addresses. Five more functions match after normalization, and all prior byte matches are intact.

In `lib/sounds_opt.cpp`, compiling the playback helpers together changes inlining. The call/global comparison
sees `releaseSlot` as an out-of-line helper in `sound_free_sample` and `sound_stop`. Those two routines
still differ in assembly and need runtime verification.

## Warp planning on 2026-12-15

The seven warp routines previously indexed under `bridge/holodeck.cpp` now live in `astro/warp.cpp`.
That pass gained six normalized byte matches and preserved all earlier matches.

The call/global checker flags the fuel routine because it classifies the original table as a string
and the rebuilt floating-point constants as anonymous data. The rebuilt object's table relocation
resolves to DOS address `0x160d3c`, and all ten relocated floating-point constants match the original bytes.

The travel-time and power calculations subsequently moved from `bridge/viewscr.cpp` into
`astro/warp.cpp`. The three calls from the astrogation screen now share declarations with their
definitions, and their Watcom object symbols match. The original travel-time routine loads the warp
table at `0x160d3c`, which the decompiler had rendered as a string. The rebuilt routine uses that table,
and its four data relocations match the original addresses.

At the end of that pass, thirteen of the sixteen warp routines matched after normalization.

## Earlier measurements

Historical baseline measured 2026-12-14 with `tools/src/match_report.py`. The catalog has 1,870 game functions totaling 650,691 bytes,
excluding the Watcom runtime. [MATCH.md](MATCH.md) has the per-module results and all uncovered addresses.

| | share of game-code bytes |
|---|---|
| Weighted similarity (the match figure) | **78.4%** |
| Covered by src/ (compiles, measured) | 98.6% |
| Similarity ≥ 0.9999 | 24.3% |
| Close (similarity ≥ 0.90) | 35.4% |

The verifier measured 1,941 indexed entries at 1,855 unique addresses, with zero unchecked entries. At 86 astro addresses,
both `astro.cpp` and an older draft are indexed. The report now uses the `MERGED.tsv` entry for those addresses. Applying
that rule to the same verifier run raised the reported weighted similarity from 77.6% to 78.4%. The similarity cutoff
includes `exit_engage_command` (0x97545), which has a score of 1.0000 but differs in the verifier's byte comparison.
By count, 1,855 of the 1,870 catalog entries are covered (99.2%). The 95% function coverage threshold is 1,777 entries.

The catalog includes 15 uncovered addresses totaling 9,205 bytes. The three largest are `astro_draw_sector_view` (2,900 bytes),
`transporter_room_loop` (2,590 bytes), and `astro_draw_sector_cursor` (2,040 bytes). The two astro addresses are marked missing in
`astro/astro.cpp`. The saved draft error log lists five failed draft entries at four distinct addresses, including
`transporter_room_loop`. The uncovered catalog also includes 0x260ac, identified below as a sprite jump table.
The only relocation to 0x260ac loads its address into a register. The first six entries are unrelocated four-character
tags. The catalog count still includes this entry while the surrounding split function extents remain unresolved.

A targeted `semantic_check.py` run on `viewscr_near.cpp`, `viewscr_exact.cpp`, `sensor.cpp` and `audio_near.cpp` flagged
seven of 26 checked functions. Four had fully resolved symbols in the comparison: `bridge_viewscreen_session` and
`audio_channels_advance` differed in globals, `sound_cue_queue` differed in reference counts, and `audio_channel_find_free` differed in call order
and reference counts. The flags describe the static fingerprints. They need runtime evidence to establish a behavior difference.

The hand-merged [energize.cpp](bridge/energize.cpp) scores 35.1% for the transporter effect at DOS 0x62be4.
The DOS disassembly at 0x6304c–0x63064 computes the destination pixel from the row and column. The old draft lost
that assignment. The call at 0x62d6b clears the sprite's movement path through 0x24d94. The reconstructed
[sprite routine](lib/sprite.cpp) matches all 79 bytes after normalization. A DOSBox harness with stubbed sprite and
sound services checked both phase orders, clipping at the bitmap end, and animation and allocation cleanup.

The weighted similarity target in [README.md](README.md) is 90–95%. The breakdown below was measured at 73.8%; the
remaining 26.2% of the bytes were lost in these places:

| Where the bytes are lost | share of game code | what closes it |
|---|---|---|
| Instruction selection, statement order, block layout (differs even comparing mnemonics only) | 14.7% | hand merge: source structure (loops, if/else nesting, temporaries) |
| Stack frame offsets and constant forms | 5.9% | frame layout (see "Stack frame" below); `orig_consts` for constants |
| Other operand forms (memory vs register operands, widths) | 2.9% | types: access widths of globals and struct fields |
| Register allocation | 2.1% | mostly the floor below (a different compiler build) |
| Decompiles that do not compile | 1.4% | hand work; the causes are listed below |

Measured by `tools/src/loss_breakdown.py`: it scores the 1,228 differing functions (575,839 bytes) four ways, each masking more of the
operands.  Measured: 71.0%; stack offsets and immediates masked: 77.7%; registers masked too: 80.1%; mnemonics only: 83.4%.  So even an
ideal frame and register allocator would leave these functions at about 83%: the rest of the gap is in the shape of the source, which only
reading each function against its disassembly closes.  Generic source rewrites in `draft_trek.py` have stopped paying (the last round, five
new rules, moved the total by less than 0.1 point).

**Behaviour** (`tools/src/semantic_check.py`, README "Behaviour, not only bytes"): of the drafts that differ in bytes, 618 (213 KB) make the
same calls in the same order and touch the same globals as the original: their difference is codegen only.  66 differ in their calls
(missing, extra or different callee), 38 call the same functions in another order, 42 touch a different set of globals and 104 read the same
globals a different number of times; ~90 more use a symbol with no known address yet (`?`).  Those are the drafts to read first.


Progress, ninth pass on 2026-12-14: the astro module (`astro/astro.cpp`, 0x42f76 to 0x506a0, assembled from the drafts by
`tools/src/assemble_module.py`): 11 to 36 of 86 byte-identical. Findings:
- **Stack slots.** Among locals of the same size, the one declared last gets the top slot (-4). Sizes sort ascending with
  Watcom's Shell sort (`draft_trek.watcom_sort` applied to the reversed declaration list), which is not stable. A local class
  object adds a hidden 1-byte construction flag and a 4-byte slot for the constructor's return value. To find a declaration
  order for a given frame, enumerate the size arrangements and invert the sort (each arrangement fixes the permutation).
- **Array new and delete.** `new (__FILE__, __LINE__) AstroBox[n]` and `delete[]` produce the original's `__wcpp_*` array calls
  and its type signature (0x508ec: constructor 0x51f64, destructor 0x50af0, size 0x20) only when the destructor is non-trivial:
  `~AstroBox();` plus `inline AstroBox::~AstroBox() {}` outside the class. An empty `{}` inside the class counts as trivial,
  which drops the destructor call and the 4-byte count cookie. The out-of-line inline destructors are emitted after the
  module's code: 0x50af0 (AstroBox) and 0x50b0c (AstroCoordPair).
- **Test shapes.** A byte flag test (`test byte [p+off],imm`) is `(bool)(p->flags & imm)`. A test whose value goes through a
  0/1 temporary is `cond ? 1 : 0`. A 16-bit compare (`cmp ax,1`) is `(short)(x & 1) == (short)1`. A one-byte enum field
  compares as `cmp byte [g],imm` (`AstroView`).
- **Jump-table padding.** A jump table's padding depends on the module offset, so `astro_build_sector_boxes` differs only in
  its two padding bytes until the functions before it match.
- **Remaining gaps.** `astro_idle_tick` (0.94) negates through memory (`neg [tmp]`) where the original negates in a register,
  in two ternaries; no source form tried reproduces it. `astro_engage` (0.94): one statement's register pair is mirrored.
  `astro_plot_course` needs `AstroCoordPair` locals (three of them, with the construction flags) before it can be matched.

Tenth pass, 2026-12-14: astro at 73 of 86 byte-identical, size-weighted similarity 0.931 (was 0.877). Findings:
- **Shorts are stored with dword ops.** Watcom 10.0a writes a `short` local with `mov dword [x],imm` / `inc dword [x]` and
  reads it with `movsx`/`cmp ax`, so a local that Ghidra types `int` and reads through `(short)` casts is a `short`. The type
  sets its size class in the slot sort (this solved `astro_draw_space_map`).
- **A trivial in-class destructor can be needed too.** `ScreenPoint` needs `~ScreenPoint() {}` in the class: with it Watcom keeps each
  constructor's returned `this` in a frame temp and builds arrays through `__wcpp` array construction (0xb7100, type signature 0x42d20),
  as the original does (`astro_draw_course_line` is now exact).
- **Frame order.** In `{ decls; stmt; { rest } }` the function-scope locals are sorted at the top of the frame, and the inner
  block's locals and the compiler's temps follow in the order they are met (`astro_ship_text`). A `signed char` parameter
  puts the whole frame in first-use order. A call nested in another call's arguments that the original evaluates into a
  local is a block-scoped local: `{ int tw = f(); g(mx - tw - 4, ...); }` (`astro_draw_distance_line`).
- **Compare and index shapes.** `(int)s.short_field & N` loads the dword at the field's address minus 2 and gives
  `sar 16; test al,N`. `(char)(kind & 0x90) == (char)0x80` is a byte compare. `? (signed char)1 : (signed char)0` gives a byte temp.
  `(long)a + 0x3c > (long)g_game_clock` is signed (`jle`). An `unsigned n` index into a table of 8-byte entries gives
  `add eax,eax; shl eax,2`; an `int` folds it to `shl 3`. `switch ((unsigned long)x)` gives `jb`/`jbe` compare chains.
- **An original bug kept.** `astro_plot_course` passes `&station` (the address of its own local) to
  `universe_describe_station`, which takes an `AstroStation *` [asm 0x44e57].
- **Remaining gaps.** `astro_plot_course` (0.968): two slots swapped (-4/-8) and an esi/edx choice in the `origin_space`
  copy. `astro_draw_distance_line` (0.89): slot ties among its `ScreenPoint`s and their constructor temps.
  `astro_selection_to_cursor` (0.995): jump-table padding only. `astro_engage`, `astro_build_space_boxes`, `astro_idle_tick`
  are as above.

Compiler check, 2026-12-14: Watcom 9.5 (`vendor/WATCOM95/WATCOM`) against 10.0a on astro.cpp, same flags
(`TREK_WATCOM=<dir> verify_trek.py ...`). 10.0a: 34 of 86 exact, mean similarity 0.841. 9.5: 17 of 86, mean 0.749. 9.5 does not
make three things the original has: a one-byte enum compared as `cmp byte [g],imm`, a short compared as `cmp ax,imm`, and 10.0a's
local-slot order. The four functions that score higher under 9.5 still differ in the same places as under 10.0a (`astro_idle_tick`'s
`neg [tmp]` and `movsx eax,dx`, `astro_point_key`'s evaluation order), so those gaps come from the source, not the compiler. Watcom 10.5 (`vendor/WATCOM10.5/INSTALL`) gives the same 34 exact, mean 0.839. It gains a little in about ten
functions (a different zero-extend, e.g. `and eax,0xffff; cmp eax,1` where the original has `cmp ax,1`, which neither version
produces from the current source) but compiles `sqrt` inline as `fsqrt`. The original calls the library `sqrt` at 0xb6d50 with its
argument on the stack (`astro_engage`: 0.94 under 10.0a, 0.70 under 10.5). The game was built with 10.0a. 9.5's C++ also rejects 64-bit literals and needs `size_t`, not `unsigned`, in
`operator new`; the headers now use `size_t`, which is the same type.

Binary Ninja check, 2026-12-14 (`trekNinja/`): Binary Ninja's Pseudo C of the 86 astro functions (from `build/re/flat.elf`, made by
`tools/src/flat_elf.py` with our function names; BN's MCP server) translated mechanically to C by `tools/src/ninja_draft.py` (one
file per function in `trekNinja/astro/ninja_astro/`, `wcc386`, same flags) and scored with
`TREK_ROOT=trekNinja verify_trek.py --report build/ninja/astro.tsv`. 77 of 86 compile; 9 are stubs.

| astro, 86 functions | exact | mean | size-weighted |
|---|---|---|---|
| trekNinja (Binary Ninja) | 5 | 0.507 | 0.366 |
| Ghidra draft (`build/w10/draft_report.tsv`) | 10 | 0.758 | 0.716 |
| src/ (current) | 36 | 0.856 | 0.784 |

Over the 77 that compile, Binary Ninja beats the Ghidra draft on 3 functions and src/ on 1 (`astro_limit_speed` 0.658 against 0.657).
Its five exact functions are 29–44-byte leaf functions that src/ already matches. It does not help with any open gap, for these reasons:
- Pseudo C does not print access widths. `*(p + n)` is a byte offset of unknown width, and a byte or word read of a global
  prints as `*(data_X + n)`.
- Globals and stack objects have no structure types.
- Watcom's saved-register prologue and `[ebp-4]` return slot appear as locals (`ebp_1[-1]`, `var_10`).
- Calls to functions it has not typed get register garbage as arguments (`sound_play(esi, edi, ...)`).

The open gaps are local slot order, C++ object idioms, short/char types and evaluation order. The Ghidra-typed pipeline plus hand work is
the better base, and trekNinja is not developed further.

Progress, eighth pass on 2026-12-14: the converse module (0x9ac1c–0x9e294); two idioms that were thought to be compiler-build gaps.
- **newobj/converse.cpp: 15 of 15 byte-identical.**  It replaces the drafts in converse_near.cpp/converse_exact.cpp.  The records are
  typed (`Conversation`, `ConvSituation`, `Response`, `ConvText`, `ChangeAct`, `ResponseRecord`, `TextRecord`), and the speech and
  choice windows are the classes `TalkWindow` (0x158) and `ScrollTextWindow` (0xa4) of `newwins.h` with inline `new`/`delete`.  0x9d5f6 was mislabelled
  `converse_run_chorus`.  It is `converse_replay_text`: it builds the transcript of one replay record ("Chorus" is the name used when the
  speaker is not a crew member).  0x9ac1c is `converse_run_situation`.
- **`dec [n]` is `while (n--)`.**  Watcom 10.0a turns `while (n--)` (and `n-- != 0`) into `dec [n]; cmp [n],-1; je`, the original's
  sequence; `--n != -1` gives `add [n],-1`.  This fixed `loader_read_entry_list`, `saveio_conversations` and the pick loop in
  `converse_run_situation`.  It is not a compiler-build difference, as the third pass said.
- **ctype macros in a condition are `(bool)`.**  `if ((bool)isdigit(c))` gives the original's `test byte [__IsTable+c+1],0x20`; a bare
  `isdigit(c)` loads, masks and tests.  This fixed `loader_load_phaser_map` (`isspace`).
- **Frame order of a large function.** `converse_run_situation`'s eight function-scope variables take the top slots, and all its other
  variables and temporaries follow in the order they are met.  That only happens when the body after the first checks is a nested block.
  In the same function scope, the variables declared mid-block are sorted together with the ones at the top.
- **Mixed conditions.** `A && (B && C)` gives the original's jumps where `A && B && C` and nested `if`s do not (three places).  A call
  that passes a constant as `push imm` takes an `int` parameter (`converse_apply_change_act`'s `state`; a `signed char` parameter makes
  `mov eax,imm; push eax`).  A statement `conv->situations[situation];` reproduces a discarded `imul` in `converse_load`.
- One byte of difference in a function moves every later jump table in the module: `saveio_globals` and `converse_load`
  matched only once `converse_run_situation` and `saveio_conversations` had their exact size.
- loader.cpp: **24 of 24** (also `int more; int size;` declaration order in `loader_load_object_file`).

Progress, seventh pass on 2026-12-14: the diff module (0xabd08–0xafc61) and link order.
- **newobj/diff.cpp: 39 of 39 byte-identical** (was 17 of 25).  The module starts at 0xabd08, not 0xac773: the diff pool
  (`object_diff_alloc`), `Object::apply_diffs`/`record_diffs`, the chain read/write, the counter save/restore and the chain add/remove
  moved there from object.cpp, and `diff_load` was rewritten against its disassembly.  Two functions nothing calls were added for the
  layout: `diff_screen_move_direction` (0xad13a) and `diff_run_triggers` (0xafbf4).  A static `free_queue` wrapper that the
  original does not have was removed (it passes `mem_free` straight to `lists_free`).
- **Link order matters.** A jump table's alignment is relative to the start of the object file, so the functions must come in the
  original's address order, with no extra and no missing functions before the switch.  diff.cpp and object.cpp are now in address
  order (declarations first, then a forward-declaration block, then the functions).  `diff_random` needed an `unsigned short` return.
- **Code-segment data.** Each module's code ends with a few dwords of data (trigger.cpp, object.cpp and diff.cpp all end with
  `1, 2, -1`, then module-specific shorts).  Their source is not identified yet; they do not affect the functions before them.
- object.cpp keeps 36 functions (0xa7748–0xabd08), 33 byte-identical; the three that differ are listed in the sixth pass.  In address order,
  `object_perform_action` is 3 bytes longer (its alignment filler shrinks) and `object_queue_op`'s table follows it: both differences
  come only from the 4-byte `neg` below.  `(short)-w`, `-(long)w`, `-(unsigned)w` and `~w + 1` were also tried.

Progress, sixth pass on 2026-12-14: the object module (0xa7748–0xabd08).
- **newobj/object.cpp**: all 48 of the module's functions are in the file, and **45 are byte-identical** (it was 13 of 19).
  New: the alert list, `object_create`, the flag tests, `object_rebuild_presence`, `object_perform_action` (the VM's USE/GET/LOOK/
  TIMER/WALK/TALK entry point), the action queue (`object_queue_op`, `object_queue_delayed`), the phaser (`Object::fire_phaser`,
  `Object::phaser_hit`, `object_crew_hit_effect`), `vmstate_create`/`vmstate_free` and the small accessors.  The three that differ:
  - `object_perform_action` (0.997): one instruction.  The original negates in a register before it stores the TALK walk offset
    (`neg eax; mov [t],eax`); 10.0a stores and then negates the slot. The same instruction separated `tactics_when_speed` (0x809d1) and
    `tactics_when_orientation` (0x80700) from the original. All three are exact with 10.0.
  - `object_queue_op` (0.998): byte-identical code; its switch jump table sits one byte later because `object_perform_action`, just
    before it, is one byte longer.
  - `Object::unload` (0.97): the two `delete`s' temporaries (pointer, result) take their stack slots in the opposite order.  The same
    `delete` pair in `object_rebuild_presence` matches; a free-function `object_unload`, a `switch` and separate variables do not help.
- Types the module fixed: `Object::screen` and `Object::walkType` are `signed char` (loaded `mov r,[p+off-3]; sar r,24`);
  `PhaserData::field_06`, `field_0c`, `field_0d` and `field_0e` are signed; `WorldObj::field_18` is an `int`.  result.cpp's screen check
  now compares `(byte)` on both sides to keep its byte compare.
- Source-shape findings: a class with a trivial inline destructor (`~ScreenPoint() {}`) makes the compiler keep each constructor's
  return value in a slot beside the object, as `Object::fire_phaser` does; a conditional whose last test jumps straight to the end is a
  nested `if` (six places in `object_rebuild_presence`); the debug trace of an action context (`TRACE_CTX`) is a block macro with its
  own `CTX *` copy.
- The strings between 0xabd08 and the end of the object module name `..\newobj\diff.cpp`: `object_diff_alloc` and the counter
  save/restore are probably diff.cpp's first functions.

Progress, fifth pass on 2026-12-14: 75.3% → 75.6%; 716 functions byte-identical.
- **newobj/screen.cpp**: 8 of 8 byte-identical (the module was 0.87).  `WorldScreen`/`ScreenStartup` are typed in include/diff.h.
- **newobj/trigger.cpp**: 17 of 17 byte-identical.  The record is `Trigger` in include/trigger.h (a union for the timer, proximity and
  never kinds); result.cpp uses it too.  Notes: a signed `short` field loads as `mov r,[p+off-2]; sar r,16` in this compiler; a jump
  table's place depends on the sizes of the functions before it, so a too-short function can make the next one differ.

Progress, fourth pass on 2026-12-14: 74.8% → 75.3%; 695 functions byte-identical.
- **newobj/result.cpp** was rewritten against its disassembly: **31 of 31 byte-identical** (the module was 0.77).  The records are typed in
  include/results.h (`Cond`, `AlterR`, `ReactR`, `ScreenR`, `PathR` …, `CTX`, `MajorOrd`).  The module starts at 0xa26ec
  (`result_run_entries`, formerly counted in screen.cpp): its switch jump tables are aligned relative to the object's start, and only
  matched once that function was in the file.  `result_check_condition` needed block-scoped locals (README, "Stack frame").
- **verify_trek.py** no longer masks the FIXUPPs of COMDAT/LIDATA records (inline `operator new`/`delete`) onto _TEXT.

Progress, third pass on 2026-12-14: 73.8% → 74.8%; 671 functions byte-identical.
- **newobj/loader.cpp** was rewritten against its disassembly: 21 of 24 functions byte-identical (the module was 0.38).  The packed file
  records (`RecordHeader`, `ConditionRecord`, `AlterRecord` … `ObjectRecord`) are now real structs.  The list comparator 0x9e294 (formerly
  `loader_compare_results`) is the module's first function, `loader_compare_results`.  The three that differed (all fixed in the eighth pass:
  `while (n--)`, `(bool)isspace`, and the declaration order):
  - `loader_read_entry_list` (0.99): the original has `dec [count]` where this compiler emits `add [count],-1` for `--count != -1`.
  - `loader_load_phaser_map` (0.98): the original has `test byte [__IsTable+c],2` for `isspace(c)`, but this compiler loads, masks and tests.
  - `loader_load_object_file` (0.97): its switch jump table sits one byte later, because the alignment filler follows the function's start.
  Both were differences between 10.0a and 10.0.
- **Sprite fragments.** The `lib/sprite_near_opt.cpp` "functions" 0x25105…0x2619f (about 4 KB, scoring about 0.2) are the case bodies of
  one debug-built function at 0x25029 (frame 0xa8, jump table of 4-character tags at 0x260ac).  Ghidra split it at the case labels.
  damage 0x6f06b…0x6f0a7 is the same kind of split.  They need one hand-written function each.

Progress later on 2026-12-14: 72.9% → 73.8% (73.4% after the inflate module alone); 652 functions byte-identical.  Two library modules were identified and rebuilt by hand:
- **lib/inflate.cpp** is Mark Adler's Info-ZIP `inflate.c` (public domain), c14i or later, built optimised with 4-byte packing.
  8 of 9 functions byte-identical; inflate_dynamic is 0.90 (register allocation in the NEEDBITS expansions, frame 0x30 vs 0x2c).
- **lib/dounzip.cpp** is the game's archive layer (STTNG.ZIP read through its `.dir` index, loose files on CD and disk) on pieces of
  Info-ZIP UnZip: readbuf, readbyte, flush, do_string, find_end_central_dir, get_cdir_file_hdr, the extract method switch.
  16 of 21 byte-identical, 96.9% weighted (was ~55%).  The rest are register allocation: zip_find 0.65 and zip_add_file 0.71 (the
  original keeps an extra pointer in edi/ebp), zip_add_entry 0.85 (growth loops rotate differently), zip_fread 0.97, zip_open 0.98.
  Source-shape details that mattered: UnZip's LSEEK as a block with its own locals; `char sig[5]`; the empty cases of the method switch
  as separate labels (they make the jump table); `ush` counts.
- **Calls use the real names.** A function hand-written in src/ (MERGED.tsv) is called by that name from the drafts (`fun_names` maps
  the tree's `module_<hex>` placeholder; the module's header gets its prototype).
- **Function list.** Gaps that start with Watcom's alignment filler (`8d 40 00`, `8b c0`) now start after it (0x15951 is 0x15954; four more).
- **verify_trek.py** ignores up to 3 bytes of alignment filler after a function when the original has the same bytes there.
- **Next module:** `newobj/loader.cpp` (10.5 KB at 0.38) is a readable rewrite rather than the original's code (it checks the record
  type before allocating, the original allocates first); rewriting each function against its disassembly would recover about 6 KB.

Progress on 2026-12-14: 67.9% → 72.9%; coverage 91.2% → 98.6% as more decompiles compile (compile errors 58 → 5).
- **Function list, again.** Two Ghidra "functions" are address tables (0x42d20: the code starts at 0x42d34; 0x508d0); `func_extents.py` drops
  any start with three relocations 4 bytes apart, and finds functions after such a table by Watcom's `push ebx/esi/edi/ebp; mov ebp,esp`
  (9 more).  ExportNew.java decompiles a seed that lies inside a dropped table.
- **BIOS keyboard.** bios_key_poll/bios_key_wait are `bios_key_poll`/`bios_key_wait` (src/platform/dos/keyboard_bios.cpp), byte-identical: the INT 16h
  sequence is inline code (`66 89 c2` is Watcom's encoding of `mov dx,ax`), rebuilt as a `#pragma aux` byte sequence.
- **x87 leftovers.** `NAN()`, `SUB84()`, `CONCAT44()` have compile-only stand-ins (string_casts.h); `undefined8` locals and returns that
  hold doubles are `double` (astro_get_selection_distance is now byte-identical).
- **Pointer retypes only where the line dereferences.** An integer global (`g_game_clock`) is no longer made a pointer because another global
  on its line is indexed; `tools/src/globals.txt` types win; `(*G)(…)` makes G a code pointer.
- **Void results.** `v = (T)mono_print(…)`: mono_print sets no EAX [asm 0x27eac-0x28006], so only the call is kept.
- **Leftover `FUN_` names** take their tree name; `FUN_<data address>()` is a call through that pointer (`call [0x20ef2c]`, [asm 0x23795]).
- **Byte stores.** `ram0x<G+1> = CONCAT13(v, G._1_3_)` and `*voidptr = 0` are byte stores in the original (`mov byte ptr [eax],0`).
- **Prototype repairs.** String-aware argument splitting, function addresses passed as ints, recursive calls against the function's own list.
- **Wrapped lines.** Ghidra's continuation lines are joined before rewriting (`join_wrapped`).
- **x87 globals and math.** Globals read with `fld qword/dword` become `double`/`float` (`fpu_globals`); runtime `0xb774c`/`0xb775f` are `cos`/`sin`;
  `undefined8` prototypes are `double`.
- **Ghidra pieces.** `X._N_M_`, `CONCAT31(X._1_3_, b)` and `(longlong)` casts are lowered to byte/word accesses and 32-bit ints
  (Watcom 10.0a has no 64-bit integers).
- **Scratch externs.** Undeclared `_DAT_` globals get `double` in float statements, `void *` when dereferenced.

Progress on 2026-12-13: 51.6% → 68.3% on the old function list (67.9% on the corrected one) from the following changes.
- **Hand-written assembly.** 0x329b0-0x36e53 is MASM/TASM assembly (VESA, mouse, keyboard, DPMI). It is now `src/platform/dos/lowlevel.asm`,
  generated and verified byte-identical (162 functions). MS-DOS target only (user decision: DOS platform code matches the original).
- **`platform/dos/` drafted.** fvfaudio and screenio are compiled C and are drafted like the rest (DOS target only).
- **Constants Ghidra took for addresses.** `&DAT_001e8480` with no relocation in the original is the constant 2000000 (`unaddress`).
- **Double returns.** `undefined8 f() { ... return CONCAT44(hi,lo); }` becomes a `double` function (`pair_return`).
- **Compiler flags.** The original's debug code was compiled for `-5` (or `-4`), not `-3`. A byte local loads as `xor eax,eax; mov al,[ebp-x]`
  (93 times in the original, never `movzx`). This also closes most of the `char`-argument gap listed before.
- **Frame layout.** Watcom's slot order is now modelled (README, "Stack frame"), and `frame_fit()` declares a local for every slot the original uses.
- **Branch order and compare constants.** Recovered from the original's `cmp`/`jcc` pairs.
- **Switch case order.** Recovered from the jump tables.
- **Metric fix.** Capstone stopped at the inline jump tables, so the original's token stream was cut short. It now decodes past them (`skipdata`).
- **Metric fix 2.** Call/jump/leave masking used to scan raw bytes for E8/E9/C9. That corrupted operands that contain those bytes
  (`[ebp-0x18]` encodes as `45 e8`). Masking now works per decoded instruction (`verify_trek.mask_code`), worth 1.8 points.
- **Mistyped narrow locals.** Ghidra often types a slot `short`/`bool`/`undefined2` that the original reads only as a dword (`idiv dword ptr [ebp-0x2c]`).
  `frame_fit()` widens those locals to `int`/`uint`, so they sort into the right place in Watcom's size-sorted frame.
- **More decompiles compile.**
- **Search.** `draft_trek.try_one` now searches source rewrites in stages, keeping the 3 closest texts at each stage, then toggles each
  if/else on its own (`toggle_if`).
- **Conditions and blocks.** De Morgan flips of compound conditions (`negate`, `flip_compound`).
- **Temporaries.** Inlining per definition (`inline_defs`).
- **Ghidra `char`.** Ghidra's `char` is signed, so it becomes `signed char`; Watcom's plain `char` is unsigned.
- **Field offsets.** `*(T *)((int)p + C)` becomes `(char *)` arithmetic, so the offset folds into the address as in the original.
- **Parameter copies.** A parameter copied into a local at entry (`T *obj = (T *)param;`) is restored.
- **Block copies.** Dword-copy loops and split 12-byte vectors become struct assignments and by-value blocks (`rep movsd` / `movsd`).

## Why compiling drafts differ (22.4%)
`tools/src/diff_stats.py` counts the instruction runs that differ; `diff_stats.py --func NAME module.cpp` shows one function aligned.
`build/w10/tryva.py VA low frame case+gflip ...` scores one function under a chain of rewrites. `build/w10/frames.py` tallies frame sizes.
- **Stack frame (largest).** The metric does not mask `[ebp-x]`, so a frame that is off by one slot shifts every local access.
  - After `frame_fit()`, 492 of 1,079 drafts have the original's frame size; 444 are larger (278 KB of original code, about 83 KB of
    similarity lost: 12.8% of the game code), 143 smaller.  Of the larger ones, 298 are off by one or two slots.
  - One cause, measured on `astro_selection_kind`: the source kept intermediate pointers in locals (`p = t->items + i * 0x44; r = p->v;`), and Ghidra
    folds them into one expression. `spill_slots()` writes them back into the slots frame_fit declares. That fixes the layout, but the
    match figure did not move: what remains in such functions is register choice. The original loads the index into `edx` and keeps the
    pointer in `edx`, while Watcom 10.0a uses `eax` for the same source, whatever the types or operand order (`build/w10/ctest/sp.cpp`).
    That points to a slightly different compiler build: 10.0a's register allocator is a floor no source rewrite can get past.
  - The cause is Ghidra's register temporaries (`iVarN`). Under `-od` the original kept such a value in a stack slot or re-read it.
    `inline_hoisted()`, `inline_args()` and `temps_to_slots()` cover part of it.
  - The original also has compiler temporaries of its own: `new`, x87 conversions, structs passed by value.
  - A `double` local that is never address-taken does not follow the sort rule (open).
- **Ghidra restructured the control flow.** Merged conditions, `goto`s and loops it rebuilt differently need hand rewriting (example: `astro_place_size`).
  Sparse switches (compare chains) keep Ghidra's case order.
- **Structs passed by value.** Ghidra shows them as packed halves (`V._0_2_ = p->anim; V._2_2_ = p->spriteId`). Adjacent fields are joined into one
  dword load; other shapes still differ.
- **Optimised source files** (zlib, sounds, cpputils, parts of sprite and awayteam) compile with `-5s -oneatx -s` (`*_opt.cpp`).
  The original optimiser's register allocation still differs: those functions average about 0.4.

## Historical draft compile failures
`build/w10/errs.py` / `errs2.py` list the errors. By bytes:
- 64-bit and flag arithmetic Ghidra could not lower (`longlong`, `CONCAT44` of two registers, `CARRY4`, `SBORROW4`): about 3.8%.
  10.0a has no 64-bit integer type. These are `imul`/`div` pairs and x87 sequences to rewrite by hand.
- Untyped pointer conversions in large functions (E166/E159/E191 left after `repair()`): about 7%. Most come from one `Menu`-shaped struct
  Ghidra used for unrelated objects.
- DOS interrupts, port I/O and CPU registers (`swi`, `in`, `out`, `unaff_*`): 1.6%. These go to the platform layer (`#if PLATFORM_DOS`).
- Switch-case fragments Ghidra split into separate functions (`caseD_*`): these are parts of other functions, not functions of their own.

## How to measure the current tree
```
python tools/src/match_report.py
```
