# Headers

`<module>.h` holds the prototypes, types and codes of `<module>.cpp`, wherever that file is. Exceptions: `lowlevel.h` (the hand-written assembly),
`crt.h` (the headers of the C runtime; the game calls it by its own names, and `platform/shared/modern/compat.h` replaces what must behave as on DOS), `lib3d_api.h` (what the game calls of `src/3d`), `codes.h` (codes the whole game shares).

`combat_art.h`, `engineering_art.h` and `astro_art.h` name the pictures of those screens' archives by index.

## Third-party headers

The files in `hmi/` and `scitech/` are the vendors' own headers, unmodified. Include the wrappers, not the headers: they set the linkage,
packing and types that the originals leave to the application.

| Directory | From | Used through | Notes |
|---|---|---|---|
| `hmi/` | HMI Sound Operating System 3.x, Feb 1995 (from the Witchaven II source release) | `dos_audio.h` (digital part) | Matches the library in STTNG.OVL: the `_SOS_SAMPLE`, `_SOS_START_SAMPLE`, `_SOS_INIT_DRIVER` and `_SOS_CAPABILITIES` offsets agree with its code. The MIDI headers (`sosm*.h`) are only here for completeness. |
| `scitech/vesavbe.h` | SuperVGA Kit 5.1, Feb 1995 | `vesa_vbe.h` | VBE 1.x/2.0 structures. The game has its own VBE code, so only the types and constants apply. |
| `scitech/pmode.h` | PM/Lite 2.1, Mar 1995 | reference | API of `platform/dos/pmlite.c`, whose version is slightly newer. |
| `scitech/uvbelib_1996.h` | UVBELib/Ultra, Mar 1996 | reference | **Not the game's version.** STTNG.OVL has UVBELib/Lite of May 1995, whose `UV_install` takes two arguments: use `uvbelib.h`. |
