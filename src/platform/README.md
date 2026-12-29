# The platforms

The game calls functions of the 1995 hardware layer: the screen and palette, the HMI sound driver, the mouse, the BIOS keyboard, the timer.
MS-DOS has the original ones in `dos/`. All other versions share one implementation, and each platform adds only what is its own.

| Directory | What | Used by |
|---|---|---|
| `dos/` | the original's assembly and libraries | MS-DOS (and four files of game code by all) |
| `shared/` | screen and palette, FVF film decoder, sound mixer, mouse and keyboard, CD image, file records | all but MS-DOS |
| `shared/one_thread/` | clock, and when to show the picture and feed the sound card, for a program without threads | `win`, `scummvm` |
| `shared/script/` | the player and the recorder of scripts, `--script` and `--record` ([playthrough.md](../../docs/playthrough.md)) | all, but for `dos-original` |
| `shared/modern/` | memory layout for GCC and Clang (`compat.h`), C runtime, DOS paths, 3D arithmetic, scripts | `sdl`, `web`, `scummvm` |
| `sdl/` | SDL's window, events, sound stream and threads; crash reports, debug monitor | SDL, and `web` |
| `web/` | the SDL program in a browser: its files, page and main loop | WebAssembly |
| `win/` | GDI window, waveOut, `WinMain`, Watcom's C runtime | Win32 and Windows 3.1 |
| `scummvm/` | an engine outside ScummVM's source tree, with its own build rules ([scummvm.md](../../docs/scummvm.md)) | ScummVM |

## Rules

- A platform includes files of its own directory and of `shared/`, never of another platform. Only `web/` builds on `sdl/` (`sdl/program.h`).
- `shared/` does not name a platform. What it needs from one is declared in [shared/layer.h](shared/layer.h), and for scripts in
  `shared/script/script.h`; `shared/one_thread/host.h` is the smaller interface for a program with one thread.
- The files right in `shared/` and those in `one_thread/` and `script/` are compiled by Watcom 10.0 as well: the C++ of 1994, without the C++ library and
  without 64-bit numbers. `shared/modern/` may use C++17.
- With threads (SDL), `audio_lock` and `input_lock` protect the mixer and the key buffer; with one thread they do nothing.
