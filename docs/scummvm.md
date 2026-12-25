# The game in ScummVM

A ScummVM engine that runs this repository's game code. It stays outside ScummVM's own source.

```
git submodule update --init vendor/scummvm
python tools/build_scummvm.py                       build/scummvm/out/scummvm.exe
python tools/build_scummvm.py --run                 and play, with settings and saved games in build/scummvm/saves
python tools/build_scummvm.py --run --speed 100 --script tools/playthrough/story.txt
```

Windows needs [MSYS2](https://www.msys2.org) with `make` and `mingw-w64-ucrt-x86_64-gcc` (`MSYS2_ROOT` if it is not in `C:\msys64`); the script
downloads SDL 2. The script also has a path for Linux, which nobody has tried yet.

## Not for upstream, and not for distribution

ScummVM is under the GPL, version 3 or later. This code was reconstructed from a commercial program whose rights belong to others, so it cannot be
put under the GPL. Therefore:

- do not offer the engine to ScummVM, and do not ask its developers for help with it;
- do not give the built program to anyone. The releases do not contain it, and `.github/workflows` must not build it.

ScummVM is a submodule at the release v2026.4.0, unchanged.

## How it fits together

| Part | What it does |
|---|---|
| [src/platform/scummvm/engine](../src/platform/scummvm/engine) | the engine: recognises the CD, and gives the game a screen, events and sound ([host.h](../src/platform/win/host.h)) |
| [src/platform/scummvm/run.cpp](../src/platform/scummvm/run.cpp) | starts and ends the game |
| `src/platform/win/{audio,clock,input,movie,video}.cpp` | shared with the Windows versions, which also have one thread |
| `src/platform/sdl/{crt,files,fixed,file_layout,player,script}` | shared with the SDL version |

- The game is compiled with its own options (packed structures, one-byte enums) and ScummVM with its own, so only plain types go between them.
- All of the game's names get the prefix `trekgame_`, except for the interface: ScummVM has functions of the same names.
- ScummVM finds engines only in its directory `engines/`. The script makes a tree of links in `build/scummvm/source`, so that the submodule stays clean.

## Differences from other engines

- The game starts once per program: its variables do not go back to their first values. So there is no "Return to Launcher".
- Saving and loading is in the game's own menu (Escape), not in ScummVM's. The files are in `finalunity-NAME` in ScummVM's directory for saved
  games, and are the same as those of the other versions.
- Two options for the game's section of `scummvm.ini`: `trek_speed` (1 to 1000) and `trek_script` (a script of [the playthrough](playthrough.md)).
