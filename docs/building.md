# Building and developing

## Layout

| Path | What |
|---|---|
| [src/](../src/README.md) | the source |
| [tools/](../tools/src/README.md) | build scripts, tests, and the tools that compare our code with the original |
| [docs/engine/](engine/README.md) | how the game works: scripts, saves, combat, sound, file formats |
| [docs/debug-monitor.md](debug-monitor.md) | the developers' debug screen |
| [vendor/](../vendor/README.md) | the Watcom compilers |
| `assets/icon/` | the program's icon: `tools/make_icons.py` makes every size, `trek.ico` and `trek.icns` from `icon-sheet.png` |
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
   On Linux and macOS: GCC or Clang.

## Building and playing

```
trek.cmd                                            build for 64-bit Windows and play
trek.cmd help                                       the other options (win32, release, mono, ...)
python tools/build_trek_dos.py --build-only         the two MS-DOS programs, dos-original and dos-modern
python tools/build_trek_dos.py                      the same, and start dos-modern in DOSBox
python tools/build_trek_dos.py --original           only dos-original, and start it
python tools/build_trek_wasm.py                     for a web browser: build/wasm, served at http://localhost:8360/
python tools/build_trek_win.py win32 --run          Windows with GDI, made with Watcom: build/win/trekwin.exe
python tools/build_trek_win.py win16                Windows 3.1: build/win/trek16.exe
python tools/build_scummvm.py --run                 inside ScummVM: build/scummvm/out (only for yourself)
```

**MS-DOS.** Both builds must end with `undefined symbols 0`. They use the source and Watcom's libraries only, never the original program.

| Program | File | What |
|---|---|---|
| `dos-original` | `build/dos_link/trek.exe` | the program of 1995 again: its bytes where possible, its bugs, no version. All tools that compare with the original read this one |
| `dos-modern` | `build/dos_modern/trek.exe` | the same source with `TREK_MODERN` defined: the [bugs](engine/original-bugs.md) fixed, a version, and the [player of scripts](playthrough.md): `TREK [--script FILE [--log FILE]] [--version]` |

**The same file.** `dos-original` is to stay the same file when the source changes for other versions: compare its `sha1sum`. When that differs, `python tools/src/same_program.py OLD.exe NEW.exe`
tells whether only the order of the relocations does: a busy computer can cause that in Watcom, and the program is the same. The length of a symbol's name can cause it too [obs]: relocations keep the order in which the source declares things, but a shorter name changes how Watcom
groups them. After a rename, choose a name as long as the old one if the `sha1sum` differs.

**Fixes.** A fix of the 1995 code stands in `#if defined(FIX_1995_BUGS)`, which [platform.h](../src/include/platform.h) defines for every version but `dos-original`.
Use `PLATFORM_DOS` and the other platforms' names only for what really belongs to one platform.

**Versions.** Every program but `dos-original` shows its version, which [version.py](../tools/version.py) takes from git's tags: `v0.1` on the tag itself,
`v0.1-3-g1a2b3c4` three commits later, with `-dirty` when files have changed since. `TREK_VERSION` in the environment has priority. `--version` prints it;
the window's title, the script's log and the crash reports have it as well.

**Browser.** Needs Emscripten in `build/emsdk` or `$EMSDK` (the help of [build_trek_wasm.py](../tools/build_trek_wasm.py) says how). The page asks for your copy
of the game, a directory or an image of the CD, and keeps it in the browser. The game uses threads, which need two headers from the web server; where they are missing, `isolate.js` adds them in the browser. Every push to
`master` publishes this version on GitHub Pages: <https://obsoletemadness.github.io/afinalunity-decomp/>.

- **Scripts:** the page has a link for the story and for each branch of [tools/playthrough](playthrough.md). The build writes them into the site as whole files ([story_scripts.py](../tools/story_scripts.py)).
- **Debug mode:** `?debug` offers every room and battle that can be entered; `?debug&room=0301` goes to world 03, room 01, and `?debug&room=1021` to battle 21. The numbers are those of [debug-monitor.md](debug-monitor.md).
- Both save their games in a directory of their own, which the next script empties, so the player's saved games stay as they are.

**Windows with GDI.** The same source as the MS-DOS version, the same compiler, and [platform/win](../src/platform/win) with [platform/shared](../src/platform/README.md) in place of the hardware. `trekwin.exe` is for
Windows NT 3.1, Windows 95 and later: its header asks for Windows 3.10 and it calls only functions of the first Win32, but nobody has started it on NT 3.1 yet.
It has played the opening on Windows 98, and `trek16.exe` on Windows for Workgroups 3.11 (both in 86Box, without a sound card). `trek16.exe` is a 16-bit Windows 3.1 program that carries the game as 32-bit code (Watcom's Win386 extender),
because the game needs 32 bits; Windows must run in 386 enhanced mode. Both need more files of Watcom 10.0 than the MS-DOS build
([vendor/README.md](../vendor/README.md)).

**CD images.** Every version but the MS-DOS one reads the game from an ISO 9660 image: `trek.exe unity.iso`, `trekwin.exe unity.iso`, or a directory
with the image in it. [iso9660.h](../src/platform/shared/iso9660.h) reads the image's directories, [image.cpp](../src/platform/shared/image.cpp) its files, and the C library
functions of each version come there for the CD's files ([cd.h](../src/platform/shared/cd.h)). `trekwin` keeps the image as `CD=...\UNITY.ISO\` in `sttng.ini`;
delete that file to change to another copy of the game. Only plain images with 2048 bytes per sector, not `.bin`/`.cue`.

**ScummVM.** An engine outside ScummVM's source, which must not be distributed: [scummvm.md](scummvm.md).

**Letting the game play itself**, ten or a hundred times as fast: [playthrough.md](playthrough.md).

## Releases

GitHub builds every version for each push to `master` and each pull request ([build.yml](../.github/workflows/build.yml)). A tag that starts
with `v`, on a commit of `master`, also makes a release with the archives:

```
git tag v1.0
git push origin v1.0
```

A tag with a hyphen (`v1.0-beta1`) makes a pre-release. GitHub has no game data, so there only the record layouts are tested: run
`python tools/test_trek.py` and `python tools/playthrough.py` before you tag. `tools/package.py` makes the archives: `dos-original`, `dos-modern`,
`windows-win16-watcom` and `windows-win32-watcom` (`build_trek_win.py`), `windows-x64-sdl`, `windows-x86-sdl`,
`windows-arm64-sdl`, `linux-x64` and `macos-arm64`. The tag becomes the version in the programs.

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
| `DOSBOX` | `dosbox.exe`: DOSBox-X for the tests, [dosbox-automation](../tools/dosbox_run.ps1) for driving the game | running the MS-DOS builds |
| `BROWSER` | Chrome or Edge, if not found by itself | the playthrough of the web version |
| `GHIDRA_INSTALL_DIR` | Ghidra 12 (needs a JDK 21 or later) | decompiling the original again |
| `RETROKIT` | the [RetroKit](https://github.com/nautilusbits/retrokit) program | the same |
| `AFU_FORMATS` | a clone of [discully/afinalunity](https://github.com/discully/afinalunity) | `tools/afu_save.py`, `tools/world_saves.py` |
| `TREK_WATCOM` | another Watcom directory, a directory with `BINNT`, `BINB`, `H` and `LIB386` | comparing compilers |
| `SCITECH_LIBS`, `HMI_LIBS` | directories of those vendors' libraries | `tools/src/asm_origin.py` |
