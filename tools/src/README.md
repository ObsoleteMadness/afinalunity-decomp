# Tools for the source

Run them from the root of the repository with the Python of `.venv`. Each file's first lines say how it is used. Results go to `build/`.
Tools that compare read `original/stunity/cd/STTNGINS/STTNG.OVL`; nothing that builds the game does.

## Build and test

| Tool | What |
|---|---|
| `../build_trek_dos.py`, `link_trek.py` | the MS-DOS program |
| `../build_trek_sdl.py`, `../../trek.cmd` | the SDL program |
| `../make_icons.py` | the program's icons, from the sheet with all sizes |
| `../package.py` | the archives of a release |
| `../test_trek.py`, `original_test.py` | file readers and saved games, on every target and in the original program |
| `../dosbox_run.ps1`, `dos_load_save.py` | start a build in dosbox-automation; load a saved game there and photograph it |
| `../afu_save.py`, `../world_saves.py` | make saved games that start in any world |
| `../debug_lists.py` | the lists in the debug monitor's manual |

## Compare with the original

| Tool | What |
|---|---|
| `verify_trek.py` | compiles `src/` and compares each function's bytes; `--report` also writes the scores |
| `match_report.py`, `readme_match.py` | write the figures into `src/MATCH.md` and `src/README.md` |
| `semantic_check.py`, `check_operands.py`, `check_globals.py` | same calls, same globals, same addresses |
| `emu_compare.py`, `emu_portable.py` | run our code and the original's in an emulator on the same input |
| `fdiff.py`, `diff_stats.py`, `loss_breakdown.py` | show where a function differs, and why |
| `asm_same.py`, `asm_module.py`, `asm_origin.py`, `libmatch.py` | assembly and library code |

## Make a function match

| Tool | What |
|---|---|
| `climb_match.py`, `permute.py`, `permute_all.py`, `variant_try.py`, `try_edits.py` | try variants of the source |
| `bug_spans.py` | compiles every `FIX_1995_BUGS` span in its fixed form: where the machine code stays the same, the bug is not in the original but ours |
| `slotplace.py`, `declscope.py`, `slotsolve.py`, `slots.py`, `declperm.py`, `declpos.py`, `scopes.py`, `omf_locals.py` | find the declarations that give the original's stack slots |
| `forms_try.py` | optimised code: statements repeated in both branches of an `if`, values held in variables |
| `mix_try.py` | Search the source form of an optimised function by combining many changes at once; writes the best text to `build/w10/c/`. |
| `typeflip.py`, `flagsweep.py`, `lift.py` | types, compiler flags, first drafts from assembly |

Review what they save: they look at bytes, not at sense.

## Edit the source

| Tool | What |
|---|---|
| `rename_syms.py`, `rename_locals.py`, `rename_fields.py`, `retype.py`, `methodize.py`, `name_codes.py`, `structify.py`, `put_funcs.py` | rename and retype across all files |
| `tidy_try.py`, `tidy_stats.py`, `number_review.py` | remove casts and parentheses; count and explain what is left |

## Tables

`../re/tables/` holds what was read out of the original with Ghidra and corrected since: the functions (`funcs.tsv`), the module of each
(`func_modules.tsv`), global variables (`globals_ghidra.tsv`) and names for DOS and Mac (`labels.tsv`). `globals.txt` and `../re/labels.txt` are kept
by hand. [`../re/symbols.tsv`](../re/README.md) has the present names of all of them in one table, for Ghidra and other tools: `../re/make_symbols.py` writes it. `func_extents.py --write` corrects the first two after a new Ghidra export.

## Reading the original again

With our names in Ghidra: [tools/re](../re/README.md).

```
python -I tools/re/le_loader.py original/stunity/cd/STTNGINS/STTNG.OVL build/re     build/re/flat.bin: the program at address 0x10000
python tools/re/ghidra.py PROJECT [analyzeHeadless options]                     Ghidra without a window (GHIDRA_INSTALL_DIR)
python tools/dos/decompile.py                                                   the whole program (also RETROKIT)
```
