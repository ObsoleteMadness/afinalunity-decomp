# vendor/

The compilers that the game was built with, cut down to what this repository uses. The files are unmodified, and git is told not to touch
their line endings (`.gitattributes`).

| Directory | What | Used for |
|---|---|---|
| `WATCOM10a/` | Watcom C/C++ 10.0a: compilers, assembler, linker, librarian, headers, the 32-bit DOS libraries and the DOS/4GW extender | the game, the 3D library, HMI SOS and SciTech code |
| `WATCOM95/WATCOM/` | Watcom C 9.5: the C compiler and headers | the FVF movie library (`src/lib/fvf.c`, `src/platform/dos/fvflock.c`) |

- `binnt/` has the Windows programs, which the scripts run. `binb/` has the DOS ones: `tools/src/watcom_neg.py` changes one byte of a copy.
- That copy, `build/watcom10a_neg`, reproduces a later patch level of 10.0a. It is made by the script and not kept here.
- Everything else that the scripts can use (Ghidra, DOSBox, MSYS2, RetroKit) is installed separately and found through environment variables:
  see the [building guide](../docs/building.md#other-tools).
