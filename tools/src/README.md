# Clean source tree (`src/`)

`python tools/src/build_tree.py [--force]` builds `src/` from `src_dos/` (shared modules, DOS platform code) and `src_mac/`
(Mac-only code), pairing functions by `build/mac/crossmatch.tsv`. Layout: `src/<dir>/<module>.cpp` shared, `src/platform/{dos,mac}/`,
`src/include/{platform.h,classes.h}`, `src/labels.tsv` (DOS VA, Mac VA, name, file), `src/Doxyfile`.

Label sources, all by evidence tag [dec]/[asm]/[data]/[obs]/[inf]:
- `tools/re/labels.txt` (DOS functions), `tools/mac/labels.txt` (Mac functions), `tools/src/globals.txt` (variables),
- `tools/src/briefs.tsv`, made by `tools/src/doc_briefs.py` from the engine docs' function tables (Doxygen `@brief`),
- RetroKit: `build/retrokit/sttng/notes/names_*.csv` + `retrokit names`, and the MCP server `retrokit` for xrefs and `propose_names`.

State (2026-12-13): see the numbers printed by build_tree.py; all of the below is [inf] except hand labels.
doc-derived brief; 17 globals named. Not done: `#ifdef` splitting of functions that differ between DOS and Mac, compiling anything,
and most labels. Once `src/` is hand-edited, do not regenerate it with `--force`.

Pipeline order: `tools/dos/decompile.py`, `tools/mac/decompile.py` -> `tools/src/pair_functions.py` (call-graph pairing, `build/pairs.tsv`)
-> `tools/src/doc_briefs.py`, `tools/src/auto_labels.py` (names from unique strings) -> `tools/src/build_tree.py --force` (first time only).
Each paired function that differs between the builds gets `#if defined(PLATFORM_MAC)` ... `#else` ... `#endif`; Mac functions with no DOS partner sit under
`#if defined(PLATFORM_MAC)` in their module; `platform/dos/*` is wrapped in `#if defined(PLATFORM_DOS)`. The pairing is inferred (701 pairs; its
module agreement is only about 55 % for new pairs vs 75 % for the string-match seeds), so treat a pair's Mac branch as a lead, not as proof.

## Checks
- Docs: `mkdir -p build/doxygen/src && cd src && "C:/Program Files/doxygen/bin/doxygen.exe" Doxyfile` (Doxygen 1.18 via `winget install DimitriVanHeesch.Doxygen`) -> `build/doxygen/src/html`. Last run: 501 pages, 2 warnings.
- Watcom 10.0a: `bash tools/src/compile_w10.sh` (see its header). Not yet compiling: ~8.8k type errors.
- Extra labels: `python tools/src/auto_labels_trivial.py` names getters/setters/wrappers from their bodies.

## Merge rule
Game logic is identical on DOS and Mac; only platform elements differ (see CLAUDE.md, "DOS/Mac code merge rule").  A function must be ONE body with `#if` only around DOS interrupts or Mac Toolbox code.  The whole-body `#if PLATFORM_MAC ... #else ... #endif` that build_tree.py emits for pairs marked `differs` is a placeholder: each carries `@todo MERGE` and is to be replaced by a single merged function.

## The two trees
`src/` is generated and disposable (`build_tree.py --force`): decompiled DOS and Mac bodies, with `#if` splits for what is not merged yet.
`trek/` is the hand-written merged code (see trek/README.md); `trek/MERGED.tsv` lists the DOS addresses already moved, and build_tree.py
leaves those out of `src/`.  Merging a function = read both bodies, write one in trek/, add its line to MERGED.tsv, compile it with
`bash tools/src/compile_w10.sh` (trek/ must compile clean).
