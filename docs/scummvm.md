# The game in ScummVM

A ScummVM engine that runs this repository's game code. It stays outside ScummVM's own source.

```
git submodule update --init vendor/scummvm
python tools/build_scummvm.py                       build/scummvm/out/scummvm.exe
python tools/build_scummvm.py --run                 and play, with settings and saved games in build/scummvm/saves
python tools/build_scummvm.py --run --game "A Final Unity.iso"        with an image of the CD
python tools/build_scummvm.py --run --speed 100 --script tools/playthrough/story.txt
```

Windows needs [MSYS2](https://www.msys2.org) with `make` and `mingw-w64-ucrt-x86_64-gcc` (`MSYS2_ROOT` if it is not in `C:\msys64`); the script
downloads SDL 2. The script also has a path for Linux, which nobody has tried yet.

## The game's files

ScummVM's launcher adds the game from a directory that holds either the CD's files or an image of the CD, `*.iso`, under any name. The image is not unpacked.

- **ScummVM has no ISO support of its own.** Neither v2026.4.0 nor its master (December 2026) can read ISO 9660 in the program; there is only
  `devtools/dumper-companion.py`, which unpacks an image beforehand. So the engine brings [iso.cpp](../src/platform/scummvm/engine/iso.cpp), one of
  ScummVM's archives (`Common::Archive`) like those for zip and ARJ. The image's directories are read by the same
  [iso9660.h](../src/platform/shared/iso9660.h) as in the other versions.
- An edition in an image is recognised by the same sizes and MD5 sums as one in a directory. Known are the disc 1.01a and the one of
  [June 1995](engine/editions.md).
- Files in the directory come before those in the image. With several images, the first with the game is taken.
- Only plain images with 2048 bytes per sector: no `.bin`/`.cue`, and none of the longer names of Joliet and Rock Ridge.
- The game reads the CD with `open`, `read` and `lseek`. `crt.cpp` passes these to ScummVM's archives ([cd.h](../src/platform/shared/cd.h)). Options and saved games are ordinary files, as before.

## Not for upstream, and not for distribution

ScummVM is under the GPL, version 3 or later. This code was reconstructed from a commercial program whose rights belong to others, so it cannot be
put under the GPL. Therefore:

- do not offer the engine to ScummVM, and do not ask its developers for help with it;
- do not give the built program to anyone. The releases do not contain it, and `.github/workflows` must not build it.

ScummVM is a submodule at the release v2026.4.0, unchanged.

## How it fits together

| Part | What it does |
|---|---|
| [src/platform/scummvm/engine](../src/platform/scummvm/engine) | the engine: recognises the CD, and gives the game a screen, events and sound ([host.h](../src/platform/shared/one_thread/host.h)) |
| [iso.cpp](../src/platform/scummvm/engine/iso.cpp) | reads a CD image |
| [src/platform/scummvm/run.cpp](../src/platform/scummvm/run.cpp) | starts and ends the game |
| [src/platform/shared](../src/platform/README.md) | shared with all versions but MS-DOS: screen, sound mixer, film decoder, mouse and keyboard |
| `src/platform/shared/one_thread` | shared with the Windows versions, which also have one thread |
| `src/platform/shared/modern` | shared with the SDL version: C runtime, files, scripts |

- The game is compiled with its own options (packed structures, one-byte enums) and ScummVM with its own, so only plain types go between them.
- All of the game's names get the prefix `trekgame_`, except for the interface: ScummVM has functions of the same names.
- ScummVM finds engines only in its directory `engines/`. The script makes a tree of links in `build/scummvm/source`, so that the submodule stays clean.

## Differences from other engines

- The game starts once per program: its variables do not go back to their first values. So there is no "Return to Launcher".
- Saving and loading is in the game's own menu (Escape), not in ScummVM's. The files are in `finalunity-NAME` in ScummVM's directory for saved
  games, and are the same as those of the other versions.
- Three options for the game's section of `scummvm.ini`: `trek_speed` (1 to 1000), `trek_script` (a script of [the playthrough](playthrough.md)) and `trek_record` (a file for a [recording](playthrough.md#recording-a-script)).

## What else could use ScummVM

Looked at, but not done:

| Part | What it would give | What it takes |
|---|---|---|
| Volume | ScummVM's sliders for music, effects and speech, which the game now ignores | the mixer in `platform/shared/mixer.cpp` adds all voices into one stream; it would need one stream per kind, or the sliders' values as the game's own volumes |
| Saved games in ScummVM's list | loading from the launcher, names and deleting there | the names are in `savegame.idx`; `load_savegame` and `write_savegame` work only between two screens, so not at every moment |
| Saved games by `SaveFileManager` | ScummVM's cloud copies | saving uses `FILE` and seeks back to fill in sizes: write to memory first, then pass the whole on |
| Keys | changing them in ScummVM's options | a keymap for the game's keys in `metaengine.cpp` |
| Return to Launcher | starting the game twice | all of the game's variables back to their first values; the largest of these |

## Another engine for this game

[fuzzie/unity](https://github.com/fuzzie/unity) (2010 to 2017) is a ScummVM engine for this game, written anew from the data files; its README calls it
experimental and not working. It is a directory to be put into ScummVM's `engines/`, too: at first with a patch for three of ScummVM's files, later with
`configure.engine`, which ScummVM finds by itself. `tools/build_scummvm.py` does the same with links. It reads `STTNG.ZIP` as a ScummVM archive through
`SearchMan`, and recognises the game by a file in it; it does not read CD images. None of its code is used here.
