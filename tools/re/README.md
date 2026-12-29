# The original program in Ghidra, with our names

Everything in this repository that names an address means one file: `STTNG.OVL` of version 1.01a. No original file is in the repository; you need your own copy of the game.

## 1. Is it the same file?

```
python tools/re/checksums.py path/to/STTNG.OVL
```

| | |
|---|---|
| Size | 2,008,455 bytes, dated 3 August 1995 |
| SHA-256 | `65b54cd24a5588ed5056685cf5687b8159c169e26c6835910546e97f047f0697` |
| SHA-1 | `55a11cfb8249532bbc7902074e4fade864975f25` |
| MD5 | `e583c5447f701caab8a34dc450a2b21f` |

[checksums.tsv](checksums.tsv) also has the other programs of the CD and those of the editions we know ([editions.md](../../docs/engine/editions.md)). In another edition the addresses differ.

## 2. Make the flat image

Ghidra does not load the LE format of DOS/4GW. This writes the program as it stands in memory, relocated, with the code at 0x10000 and the data at 0xf0000:

```
python -I tools/re/le_loader.py path/to/STTNG.OVL build/re
```

`build/re/flat.bin` must have the SHA-256 `c7e5b7b355371eafff7d79089f4bd30f3748bb5723b464fd642f8cc531e4f5c6`.

## 3. Import it with the names

**In the window:** import `flat.bin` as *Raw Binary*, language `x86:LE:32:default`, and under *Options* the base address `10000`. Do not analyse it yet. Add this directory to the
script directories (*Window > Script Manager*), run `ImportSymbols.java`, and then analyse. The names come first because Ghidra finds about 300 functions wrongly without them.

**Without a window** (about a minute and a half; set `GHIDRA_INSTALL_DIR`):

```
python tools/re/ghidra.py unity -import build/re/flat.bin -loader BinaryLoader -loader-baseAddr 0x10000 -processor x86:LE:32:default -preScript ImportSymbols.java
```

The project is then in `build/ghidra/`. Tried with Ghidra 12.2. The script refuses an image that is not version 1.01a, and it can be run again after an update.

**What you get:** the names of about 2,700 functions and 1,700 variables, methods in their classes, simple data types, and at each function a comment with its prototype, its source file and what it does.
Ghidra knows neither Watcom's register calls nor our structures: read the prototype in the comment, and the structures in [src/include](../../src/include).

## For other programs

[symbols.tsv](symbols.tsv) is plain text, separated by tabs: address, kind, name, source file, type or prototype, note.

## Keeping it up to date

`symbols.tsv` is made from `src/MERGED.tsv`, the comments in `src/`, `tools/src/globals.txt`, `labels.txt` and `tables/library.tsv` (Watcom's own functions). After a rename or a new label:

```
python tools/re/make_symbols.py            writes symbols.tsv
python tools/re/make_symbols.py --check    is it up to date?
```

## The other files

| File | What |
|---|---|
| `labels.txt` | notes on functions and variables, by hand, with the evidence |
| `tables/` | what was read out of the original with Ghidra ([tools/src](../src/README.md#tables)). The names in `funcs.tsv` and `labels.tsv` are old: `rename_syms.py` needs them so |
| `SeedExport.java`, `ExportNew.java`, `ReconstructClasses.java` | write Ghidra's C of the whole program, of new functions, and class structures |
| `patch_ovl.py`, `dosbox_stage.py`, `dosbox_mono.py` | the original running ([debug-and-launch.md](../../docs/engine/debug-and-launch.md)) |
