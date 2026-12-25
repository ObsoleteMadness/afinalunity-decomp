# vendor/

The compilers that the game was built with, cut down to what this repository uses, and `scummvm/`, a git submodule for
[the ScummVM engine](../docs/scummvm.md). The compilers' files are unmodified, and git is told not to touch
their line endings (`.gitattributes`).

| Directory | What | Used for |
|---|---|---|
| `WATCOM10/` | Watcom C/C++ 10.0: compilers, assembler, linker, librarian, headers, the 32-bit DOS libraries and the DOS/4GW extender | the game, the 3D library and HMI SOS |
| `WATCOM10/H/NT`, `LIB386/NT` | headers and libraries for Win32 | `build/win/trekwin.exe` (`tools/build_trek_win.py`) |
| `WATCOM10/H/WIN`, `LIB386/WIN`, `BINW/win386.ext` | the same for Windows 3.1, with the Win386 extender | `build/win/trek16.exe` |
| `WATCOM10a/` | the same of Watcom C/C++ 10.0a | SciTech code (`uvbelib.c`, `pmlite.c`); its `wdisasm`, which lists the functions of an object file |
| `WATCOM95/WATCOM/` | Watcom C 9.5: the C compiler and headers | the FVF movie library (`src/lib/fvf.c`, `src/platform/dos/fvflock.c`) |

- `binb/` has the compilers themselves, which DOS starts directly; the `wpp386.exe` and `wcc386.exe` of `binnt/` are 7 KB programs that load the same
  file on Windows. So the DOS and Windows versions generate the same code.
- A full installation of Watcom 10.0 may lie in `WATCOM10/`; git has only the files that the scripts use.
- Everything else that the scripts can use (Ghidra, DOSBox, MSYS2, RetroKit) is installed separately and found through environment variables:
  see the [building guide](../docs/building.md#other-tools).
