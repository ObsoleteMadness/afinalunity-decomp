# Star Trek: The Next Generation "A Final Unity", rebuilt

<p align="center"><img src="assets/icon/icon-512.png" alt="A Final Unity" width="512" height="512"></p>

The program of the 1995 adventure game by Spectrum HoloByte, rebuilt as source code from the MS-DOS original. It runs on today's Windows,
Linux and macOS, and still on MS-DOS and the Windows of the 1990s.

**You need your own copy of the game.** This project has only the program, none of the game's pictures, sound, movies or text files.
The original is on the Internet Archive: [Star Trek: The Next Generation - A Final Unity (1995)](https://archive.org/details/msdos_Star_Trek_The_Next_Generation_-_A_Final_Unity_1995).

## Download

Get the latest version from the [releases page](https://github.com/ObsoleteMadness/afinalunity-decomp/releases):

| Your computer | File |
|---|---|
| Today's Windows, 64-bit (most PCs) | `trek-...-windows-x64-sdl.zip` |
| Today's Windows, 32-bit | `trek-...-windows-x86-sdl.zip` |
| Today's Windows on an ARM processor | `trek-...-windows-arm64-sdl.zip` |
| Windows 95 or Windows NT 3.1 and later | `trek-...-windows-win32-watcom.zip` |
| Windows 3.1 | `trek-...-windows-win16-watcom.zip` |
| Linux, 64-bit (made on Ubuntu 24.04) | `trek-...-linux-x64.tar.gz` |
| Mac with Apple silicon | `trek-...-macos-arm64.tar.gz` |
| MS-DOS or DOSBox | `trek-...-dos-modern.zip` |
| MS-DOS or DOSBox, the program exactly as it was in 1995, with its bugs | `trek-...-dos-original.zip` |

## Play

You need the game's CD, a copy of all its files (the directory with `STTNG.ZIP` in it), or an image of the CD (`.iso`). An image need not be
unpacked: use it wherever a directory is named below, or put the program next to it. Only the MS-DOS versions cannot read images.

- **Today's Windows (SDL):** copy `trek.exe` into your copy of the CD and double-click it. Or start it with the CD's directory: `trek.exe D:\`
- **Windows 95 and NT (Watcom):** put `TREKWIN.EXE` into a directory of its own, where it keeps options and saved games, and start it with the CD's drive:
  `TREKWIN D:`. Tried on Windows 98, not yet on NT 3.1.
- **Windows 3.1 (Watcom):** the same with `TREK16.EXE`. Windows must run in 386 enhanced mode.
- **Linux:** `./trek /path/to/the/cd`
- **Mac:** the program is not signed, so allow it once in a terminal: `xattr -dr com.apple.quarantine "A Final Unity.app"`. Then move it into
  your copy of the CD and open it there.
- **Web browser:** open <https://obsoletemadness.github.io/afinalunity-decomp/> in a current desktop browser and choose your copy of the CD. It stays on your
  computer: the browser keeps a copy (about 700 MB) for the page.
- **MS-DOS:** install the game from its CD, copy `TREK.EXE` and `DOS4GW.EXE` into its directory and start `TREK`.

## How close is it to the original?

The aim is a game that plays exactly like the MS-DOS original, and in the end an MS-DOS program, `dos-original`, that is **100% identical** to
the original, byte for byte, bugs included. All other versions have the bugs that could crash the game or spoil its memory
[fixed](docs/engine/original-bugs.md).

<!-- match-summary: written by tools/src/readme_match.py -->
**98.4% of the MS-DOS version's game code is byte-identical to the original**, counted in bytes: 1,821 of its 1,825 functions match completely. With the third-party libraries it is 97.4%.
<!-- /match-summary -->

- **MS-DOS versions:** `dos-original` is made with the compiler of the time, Watcom C/C++ 10.0. Most of what still differs is how the compiler arranged the same
  steps, not what the game does. [The details](src/README.md#match-target-and-measurement) and [what is left](src/GAPS.md).
- **Windows, Linux and macOS versions:** the same game code. Only the parts that talk to the computer (screen, sound, mouse, files) are new.
  They use [SDL 3](https://www.libsdl.org); the two Watcom versions for old Windows use Windows itself and are made with the compiler of 1994.
- **Compatibility:** every version should be 100% compatible with the original. In our tests the versions for Windows, Linux and MS-DOS read all
  the game's files alike, and load each other's saved games and the original's.
- **The versions for the Mac and for Windows on ARM are new** and have not been played through yet.

If something else is different from the original, that is a bug: please [report it](https://github.com/ObsoleteMadness/afinalunity-decomp/issues).

## For developers

- [Building and developing](docs/building.md), also for a web browser
- [Letting the game play itself](docs/playthrough.md)
- [The game in ScummVM](docs/scummvm.md)
- [The original program in Ghidra](tools/re/README.md), with our names, and the checksums of the file
- [The cutting-room floor](docs/cutting-room-floor.md): what is on the CD but never used
- [How the game works](docs/engine/README.md): scripts, saved games, combat, file formats
- [The source](src/README.md)

## Disclaimer

The rights to *A Final Unity* are unclear: Spectrum HoloByte is long gone. Use this build for educational purposes only. No rights are granted,
and all rights remain with the current owners of the game's code, whoever they might be.

This is a fan project. It is not connected to the owners of Star Trek or of the game.
