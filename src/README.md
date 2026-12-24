# trek/ — the merged DOS/Mac game code

One body per function. Game logic is identical on DOS and Mac (see CLAUDE.md, "DOS/Mac code merge rule"); `#if` appears only around
DOS interrupts / BIOS / VESA or Mac Toolbox code, and as calls into the platform layer.

- `src/` is the **generated import** (tools/src/build_tree.py): decompiled DOS and Mac bodies, regenerated freely.
- `trek/` holds the canonical module sources. The migrated drafts share those modules while their types, names,
  and behavior are reviewed. `MERGED.tsv` records source ownership at each DOS address.
- `build_tree.py` skips every function listed in `trek/MERGED.tsv`. The optional `mac_va` column records a confirmed Mac counterpart and overrides automatic pairing.
- Build with `-I trek/include`; each module's prototypes, types and codes are in `include/<module>.h`. Nothing outside `trek/` is needed.

## Match target and measurement
<!-- match-figures: written by tools/src/readme_match.py -->
Byte-identical to the original `STTNG.OVL`, counted by whole functions:

| Code | Watcom 10.0a as released: bytes | functions | 10.0a with one byte changed: bytes | functions |
|---|---:|---:|---:|---:|
| **Game code** | 587,314 / 650,663 (90.3%) | 1,758 / 1,825 (96.3%) | 620,797 / 650,663 (95.4%) | 1,799 / 1,825 (98.6%) |
| Library code | 146,668 / 174,524 (84.0%) | 592 / 640 (92.5%) | 146,668 / 174,524 (84.0%) | 592 / 640 (92.5%) |
| Total | 733,982 / 825,187 (88.9%) | 2,350 / 2,465 (95.3%) | 767,465 / 825,187 (93.0%) | 2,391 / 2,465 (97.0%) |

- **Game code** is the figure that matters for behaving like the original, bugs included.
- **Library code** is third-party: the 3D library, FVF video, HMI SOS sound, SciTech display and PM/Lite.
- The changed byte is our reconstruction of a later 10.0 patch level, not a Watcom release (`tools/src/watcom_neg.py`).
- Assembly is included: 114 game functions (10,662 bytes) and 116 library functions (24,724 bytes) in .asm files, and 42 game functions (7,417 bytes) as inline assembly in 5 C files. It is written out from the original's code, so it matches by construction.
- Not counted: the Watcom C runtime, about 540 functions (45,072 bytes), which is linked from the compiler's own libraries.
<!-- /match-figures -->

The target is 100% normalized byte matches for game code. Library code may use a different Watcom release
and has no exact-match requirement. Files can use `@compiler watcom95` to select `vendor/WATCOM95/WATCOM`.

Run `python tools/src/match_report.py` for normalized byte matches, address coverage, and instruction similarity
in [MATCH.md](MATCH.md). The per-function TSV is `build/w10/match_rows.tsv`. Run `python tools/src/semantic_check.py`
after the match report to check call targets and global references.

**Behaviour, not only bytes** (`tools/src/semantic_check.py`, about 10 s): every function is reduced on both sides to its ordered call targets
and the globals it reads and writes (exact addresses, field offsets included), with runtime calls, compiler helpers, string literals and jump
tables normalised.  Verdicts in build/w10/semantic.tsv: `same` (only codegen differs), `calls`/`order` (a call missing, extra or moved),
`globals` (a global missing or extra), `counts` (same globals, read a different number of times: a source-structure difference), and a `?`
suffix when a trek symbol has no known address (add it to tools/src/globals.txt).  Every byte-identical function is `same` (calibration).
Read the non-`same` drafts first: a high byte similarity does not mean the draft is right (relocated operands are masked), e.g. Ghidra's
`&DAT_001e8480` for the constant 2000000 compiled identically but as a pointer (fixed by `draft_trek.unaddress`).

**The function list** (`tools/src/func_extents.py --write`, run after every Ghidra export): Ghidra's build/dos/funcs.tsv gave some functions
only their first block (`load_savegame` 6 of 484 bytes) and missed code nothing calls directly (vtable targets, dead functions Watcom linked
in).  The tool recovers the extents by recursive descent and adds the missing entries (200 game functions, 23 KB); the Ghidra lists are kept
as `funcs_ghidra.tsv` / `func_modules_ghidra.tsv`.  New functions have no decompile until Ghidra is re-run with them as entry points.

**Hand-written assembly** (`trek/platform/dos/lowlevel.asm`, MS-DOS target only): parts of 0x329b0-0x36e53 (VESA banking, palette, mouse/keyboard
handlers, DPMI). Edit it by hand and check it with `tools/src/asm_same.py`; `verify_trek.py` assembles `.asm` modules and reads their PUBDEFs.
The original assembler was MASM/TASM (reg,reg ops in the `8B /r` form), written with `<op>_r` macros; the few other encodings WASM picks
differently are `db` with the instruction as a comment.  The SDL target implements the same entry points in its platform layer.

**Drawing, unpacking and ADPCM** (`trek/lib/draw_image.c`, `draw_line.c`, `draw_text.c`, `unpack.c`, `adpcm.c`) are shared C files with the original's
code beside a portable version. In the MS-DOS build a function's body is inline assembly (`#pragma aux`, in `platform/dos/*_asm.h`), byte-identical to
the original; every other build compiles the C under `#else`. `tools/src/emu_portable.py` runs both on the same random input and compares every byte
they write: run it after a change to the C.

## The SDL version

`trek.cmd [win32|win64] [release] [build|run] [mono]` builds it and starts it with the original data; `tools/build_trek_sdl.py` only builds. The platform code is in `platform/sdl/`.

- **Tests:** `python tools/test_trek.py` runs the readers of all game files and the saved games on 32-bit and 64-bit, little-endian and big-endian builds, and compares them with `tests/expected.txt` and with each other. Its target `dos` runs the MS-DOS build in a DOSBox without a window and exchanges saved games with all of them, both ways. Its target `original` does the same with the original program: a patched copy (made in `build/`, never committed) runs the same steps with its own functions, and our DOS build must save the same files byte for byte, apart from memory addresses.
- **Crashes:** the game shows a report with the calls and its state, and keeps it as `crash-DATE-TIME.txt` beside the saved games.
- **Debug monitor:** `mono` opens the developers' second screen. See [the manual](../docs/debug-monitor.md).

## Reviewing a module

1. Review the DOS and available Mac versions, give functions, fields and local variables descriptive names,
   and record the function's purpose and original address in its comment. Keep one body with platform
   conditions around the affected operations.
2. Keep definitions in the canonical module and update `MERGED.tsv` when a definition or symbol moves.
   Use `verify_trek.py` to check for regressions after each change. Keep unresolved behavior in the module's
   comments or [GAPS.md](GAPS.md).
3. For experiments, `draft_trek.py` writes generated drafts and an independent index in
   `build/w10/draft_sources`. Set `TREK_ROOT=build/w10/draft_sources` in the environment when verifying that tree.

**Optimised functions** use the module's `_opt.cpp` translation unit when it also has debug-built functions.
`verify_trek.py` compiles `*_opt.cpp` with `-5s -oneatx -s`. A whole module can use
`@compile optimised` or specify its flags with `@cflags` in the file comment.

Findings that make this possible (evidence in tools/re/labels.txt): the original was built with Watcom 10.0 or older using `-3s -od -d2 -s`;
`-d2` is required to get `mov eax,[ebp+x]; push eax`; locals take stack slots in reverse declaration order; `leave` (10.0a) equals
`mov esp,ebp / pop ebp` (original).

```powershell
python tools/src/verify_trek.py --summary
python tools/src/verify_trek.py astro/aststruc.cpp --strict
python tools/src/verify_trek.py 3d/sttng3d.cpp --show sttng3d_getc
```

`--summary` prints match, difference, and unchecked counts for each module.
`--show NAME` limits verification to modules containing that indexed function and prints its disassembly.
Use `--verbose` to list every exact match. The verifier exits unsuccessfully when an indexed function
cannot be checked. With `--strict`, any byte difference after normalization also fails the run.

## Reading a `differs` line (checklist)
Run `verify_trek.py <module> --show <fn>` and classify the first differing instruction:
- **Register / argument**: the -3s (stack) convention puts every argument on the stack, so a mismatch is usually a parameter type (`char`/`short` params push through `eax`;
  a `(unsigned char)` prototype turns `push 1` into `mov eax,1; push eax`) or callee-saved pressure (`ebx/esi/edi` pushes in the prologue show extra temporaries).
- **Width / signedness / offsets**: `movsx` vs `movzx` (Watcom `char` is unsigned: use `signed char`), `cmp byte ptr` vs `movzx; test` (`!x` vs `x == 0`), shifts (`sar` = signed),
  struct field packing (a struct local pointer reproduces the original operand order; raw offsets often do not).
- **Control flow**: `&&` as nested `if`s, `for` vs `while` (`p++;` as a statement keeps the pre-increment `mov eax,[p]`), a sparse `switch` as a compare chain, ternary vs `if/else` (the `new` pattern).
- **CPU target**: the original's debug code was compiled for `-5` (or `-4`), not `-3`. A byte local loads as `xor eax,eax; mov al,[ebp-x]`
  (93 times in the original, never `movzx`), and that also gives the original's `char`-argument pushes. `DEBUG_FLAGS` is `-5s -od -d2 -s`.
  `tools/src/narrow_params.py` still types a parameter narrow only when every original call site passes a constant (`mov eax,imm; push eax`).
- **`new`**: Ghidra prints `r = new(__FILE__,__LINE__) C(args)` as `mem = util_alloc_zeroed(size,file,line); copy = mem; if (mem == 0) r = 0; else r = ctor(mem,args);`.
  Writing it as a new-expression (`operator new(unsigned, const char *, int)`, a class of the allocated size) reproduces the original sequence exactly.
  The frame then matches only if the slots of the temporaries come out where the original had them (see the frame rule below).
- **Stack frame (most of the remaining difference)**: 10.0a keeps a function's locals in reverse declaration order, with compiler
  temporaries after them. It Shell-sorts that list by `sizeof`, ascending (first gap len/2+1, then halving), and allocates from `[ebp-4]`
  downwards. Every declared local gets a slot, even an unused one. Each `{ }` block is a list of its own, allocated below its parent's,
  and the function's return-value temporary comes right after the function-scope locals. So a local the original keeps below the return
  slot (the `mov [ebp-x],eax; jmp epilogue` of every `return`) was declared in an inner block (result_check_condition, 0xa5939).
  Ghidra names a stack local `local_N` = `[ebp-(N-4*pushes)]`. It drops dead stores, and it turns stack values into register temporaries
  (`iVarN`). So declare a local for every slot the original uses, restore the dead entry stores, and solve the declaration order through the sort
  (`draft_trek.frame_fit`, `watcom_sort`).
  An address-taken `double` follows the rule; a `double` that is never address-taken can land elsewhere (open).
- **Compares and block order**: Ghidra moves a compare constant by one and swaps the branches (`a > 0x50` becomes `a < 0x51` with the
  blocks swapped). The original's `cmp` immediate and conditional jump give back the operator the source wrote (`fix_consts`, `flip_ifs`).
- **Idioms**: `dec [n]; cmp [n],-1; je` is `while (n--)` (`--n != -1` gives `add [n],-1`); `test byte [__IsTable+c+1],mask` is `if ((bool)isdigit(c))`; a constant pushed as `push imm` goes to an `int` parameter; a char tested with `cmp byte [p],0` is `if (*p)`, and with `movsx; test` it is `*(signed char *)p == 0`; `A && (B && C)` and `A && B && C` jump differently (GAPS.md, eighth pass).
- **Switch**: a dense switch compiles as `jmp dispatch; <bodies in source order>; <jump table>; dispatch: cmp; ja default; jmp cs:[table]`.
  The table gives each case value's body address, and so the source order of the cases (`order_cases`).
- **Overlay / link boundary**: STTNG.OVL is one flat LE image; calls and data references are masked as relocations, so a mismatch is never a link-order effect.
- After editing a shared header (`trek/include/*.h`, `src/include/*.h`), re-run the whole `verify_trek.py` and fix or revert any regression before continuing.
- Every hand-merged function carries its provenance in the Doxygen comment: `[dec] 0x<VA>` (DOS STTNG.OVL virtual address) and, for near matches, an `@note NEAR (n against m bytes)` with the reason.

## Status
| Module | State |
|---|---|
| astro/aststruc.cpp | complete, 8 of 8 byte-identical |
| main/shiploop.cpp | complete (13 of 13 functions hand-merged); 12 byte-identical, `main_loop` near (layout of the dispatch) |
| astro/astromap.cpp | complete (11 of 11 merged); 10 byte-identical, `astromap_pos_set` near (movzx vs xor/mov, compiler version) |
| main/sttng.cpp | complete (5 of 5 merged); 3 byte-identical, `startup_init` and `sttng_shutdown` near (frame layout, constant push) |
| 3d/sttng3d.cpp | complete (13 of 13 merged); 10 byte-identical, `open`, `getc`, `read` near |
| bridge/bridge.cpp | All 27 DOS routines consolidated and byte-identical. Local names and Doxygen notes cover bridge interactions, navigation, and sprites. Mac references are recorded for platform reconciliation. |
| bridge/sensor.cpp | complete (2 of 2 merged); `sensor_add_entry` byte-identical, `saveio_travel_history` near |
| space/stars.cpp | complete (6 of 6), all byte-identical |
| space/exit.cpp | Four routines in one module. The engage command matches byte-for-byte. |
| astro/univrtns.cpp | complete (7 of 7); 6 byte-identical, 1 near (`univrtns_wrap_text`) |
| bridge/holodeck.cpp | Holodeck program menu and playback. One of three routines matches byte-for-byte. |
| astro/warp.cpp | Travel time, engine power, warp limits and fuel. All sixteen routines match after normalization. |
| space/shields.cpp | complete (2 of 2), byte-identical |
| objects/regions.cpp | complete (8 of 8); 3 byte-identical, 5 near |
| main/config.cpp | complete (4 of 4 merged); `config_error_exit_code` byte-identical, the other three near |
| newobj/object.cpp | complete (36 functions, 0xa7748–0xabd08), 33 byte-identical: object lifetime, flags, the action entry point `object_perform_action`, presence on screen, the action queue, phasers, the world state block. The 3 that differ are in GAPS.md. |
| newobj/diff.cpp | complete (39 functions, 0xabd08–0xafc61), all byte-identical: the diff pool and chain, object core/phaser/screen/startup/counter diffs, the save writer and `diff_load`. Functions are in the original link order. |
| newobj/loader.cpp | Rewritten against its disassembly: 24 of 24 byte-identical. |
| newobj/converse.cpp | Complete (15 functions, 0x9ac1c–0x9e294): conversations, replay records and save blocks 4 and 8; all byte-identical. |
| newobj/result.cpp | complete (31 of 31), all byte-identical: the result handlers, the handler table and the condition test. Records in include/results.h. |
| newobj/screen.cpp | complete (8 of 8), all byte-identical: world screen lists, screen loading, away-team placement. |
| newobj/trigger.cpp | complete (17 of 17), all byte-identical: trigger tests, TRIGGER.DAT, saving and loading triggers. Record in include/trigger.h. |
| lib/lists.cpp | All 16 DOS/Mac functions merged and compared, with 3 normalized DOS byte matches and 13 differences. Both platform branches passed pool and list lifecycle tests in a Windows x86 harness. |
