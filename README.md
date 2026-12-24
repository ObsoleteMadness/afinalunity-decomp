# Star Trek: The Next Generation "A Final Unity": decompiled source

The source code of the 1995 MS-DOS game by Spectrum HoloByte, rebuilt from its program file, `STTNG.OVL`. It builds

- an **MS-DOS** program with the original's compiler, Watcom C/C++ 10.0a, to compare byte for byte with the original;
- an **SDL 3** program for Windows and Linux, 32 and 64 bits, from the same source.

How much of it is byte-identical is in [src/README.md](src/README.md#match-target-and-measurement). What does not match yet, and why, is in
[src/GAPS.md](src/GAPS.md).

**The game's data is not included.** You need your own copy of the game to play or to run the tests.

## Layout

| Path | What |
|---|---|
| [src/](src/README.md) | the source |
| [tools/](tools/src/README.md) | build scripts, tests, and the tools that compare our code with the original |
| [docs/engine/](docs/engine/README.md) | how the game works: scripts, saves, combat, sound, file formats |
| [docs/debug-monitor.md](docs/debug-monitor.md) | the developers' debug screen |
| [vendor/](vendor/README.md) | the Watcom compilers |
| `original/` | your copy of the game; never checked in |
| `build/` | everything the scripts make; never checked in |

## Setting up

1. Python 3.12: `python -m venv .venv`, then `.venv\Scripts\pip install -r tools\requirements.txt`.
2. Put the game in `original/`:
   - `original/stunity/cd/`: the contents of the CD, with `STTNG/` and `STTNGINS/STTNG.OVL` in it;
   - `original/stunity/STTNG/`: the installed game. Only the MS-DOS build and the DOSBox tests need it.

   If the CD is somewhere else, set `TREK_GAME` to its directory for building and playing. The comparison tools always read `original/`.
3. For the SDL build on Windows: [MSYS2](https://www.msys2.org) with its GCC packages (`mingw-w64-ucrt-x86_64-gcc` for 64 bits,
   `mingw-w64-i686-gcc` for 32). CMake downloads SDL 3 by itself.

## Building and playing

```
trek.cmd                                            build for 64-bit Windows and play
trek.cmd help                                       the other options (win32, release, mono, ...)
python tools/build_trek_dos.py --build-only         the MS-DOS program: build/dos_link/trek.exe
python tools/build_trek_dos.py                      the same, and start it in DOSBox
```

The MS-DOS build must end with `undefined symbols 0`. It uses the source and Watcom's libraries only, never the original program.

## Checking

```
python tools/src/verify_trek.py                     compare every function with the original
python tools/test_trek.py                           read all game files and exchange saved games between all builds
python tools/test_trek.py --targets win64,dos       only these builds
```

The Linux and big-endian targets run in WSL; `tools/setup_cross.sh` fetches their compilers.

## Other tools

These are not in the repository. The scripts that need one read its place from an environment variable:

| Variable | What | Needed for |
|---|---|---|
| `TREK_GAME` | the directory of the game's CD | playing and tests, if not `original/stunity/cd` |
| `MSYS2` | the MSYS2 directory (default `C:/msys64`) | the SDL build on Windows |
| `DOSBOX` | `dosbox.exe`: DOSBox-X for the tests, [dosbox-automation](tools/dosbox_run.ps1) for driving the game | running the MS-DOS build |
| `GHIDRA_INSTALL_DIR` | Ghidra 12 (needs a JDK 21 or later) | decompiling the original again |
| `RETROKIT` | the [RetroKit](https://github.com/nautilusbits/retrokit) program | the same |
| `AFU_FORMATS` | a clone of [discully/afinalunity](https://github.com/discully/afinalunity) | `tools/afu_save.py`, `tools/world_saves.py` |
| `TREK_WATCOM` | another Watcom directory, for example `build/watcom10a_neg` | comparing compilers |
| `SCITECH_LIBS`, `HMI_LIBS` | directories of those vendors' libraries | `tools/src/asm_origin.py` |
