# FVF decoder evidence in the TMM player, preview, and retail game

The DOS preview, the retail game, and TMM's 16-bit `wllfract.exe` share the FVF block decoder. Other TMM utilities share video hardware routines. The original library filename and licensing history remain unverified.

## Binaries and addresses

- [TMM player](../../vendor/FVF/wllfract.exe) is a 16-bit DOS MZ executable. Its addresses below are file offsets. The Binary Ninja view used in this review, `build/tngdemo-review/wllfract-file.elf`, maps the original file bytes at those offsets.
- The preview player, `STPREVU.EXE`, is the first member of [stprevu.res](../../vendor/tngdemo/stprevu.res). Its PKWARE DCL stream starts at archive offset `0x30` and expands to 439,465 bytes. Preview file offsets below are relative to the extracted executable. The Binary Ninja view was `build/tngdemo-review/stprevu.elf`.
- Retail addresses refer to the English CD copy of [STTNG.OVL](../../original/stunity/cd/STTNGINS/STTNG.OVL). The preview and retail virtual addresses use the relocated DOS/4GW images produced with [le_loader.py](../../tools/re/le_loader.py).

## FVF block decoder

The Borland symbol record for `_fvd_decode_frame` in `wllfract.exe` is at file offset `0x1b2de`. Its address is `0993:0000` relative to the DOS load image, which maps to file offset `0xa130` after the MZ header. The corresponding preview routine starts at VA `0x243f0` (file offset `0x43c44`). Retail `fvd_decode_frame` starts at VA `0xe5740` (file offset `0x14d7e4`). The [TDINFO format reference](https://github.com/DosWorld/toc/blob/master/DOCS/TD-SPEC.MD#symbol_record-9-bytes) describes how to read the Borland symbol record.

All three routines mask a block opcode with `7` and dispatch through a jump table. The stronger comparison is the eight extended transform handlers. Each masks the source index with `0x3fff`, then reads all 64 source samples in the same order in the three builds. For example, the first handler reads source offsets `10, 8, 14, 12, 2, 0, 6, 4` first. The table gives the address of the `and ecx, 0x3fff` instruction in each handler.

| Transform handler order | `wllfract.exe` file offset | Preview VA | Retail VA |
|---:|---:|---:|---:|
| 1 | `0xa696` | `0x24ac4` | `0xe5e14` |
| 2 | `0xa979` | `0x24e53` | `0xe61a3` |
| 3 | `0xac5c` | `0x251e2` | `0xe6532` |
| 4 | `0xaf3f` | `0x25571` | `0xe68c1` |
| 5 | `0xb222` | `0x25900` | `0xe6c50` |
| 6 | `0xb505` | `0x25c8f` | `0xe6fdf` |
| 7 | `0xb7e8` | `0x2601e` | `0xe736e` |
| 8 | `0xbacb` | `0x263ad` | `0xe76fd` |

The other executables and GXL files in `vendor/FVF` contain none of the observed encodings of this source-index mask. The executable scan also found no FVF header signature or decoder debug symbol outside `wllfract.exe`. Those checks leave the block decoder unconfirmed in the additional utilities.

`trek/` uses the Borland names for the matching 32-bit routines. The DOS player calls `FvdInit`, `FvdProcessVideoFrame`, and `FvdClose` directly. Inside the codec, `fvd_decode_frame` decodes one pass through the blocks. The other matched routines are `fvd_update_palette`, `fvd_make_color_lookup_table`, `fvd_color_init`, `fvd_display_frame`, `fvd_clear_display_flag`, `fvd_asm_init`, and `make_pq_table`. The 16-bit `make_divtab` builds a different table layout, so the retail helper retains the descriptive name `fvf_build_block_table`.

## Exact byte matches

| Exact match | TMM file offset | Preview VA | Preview file offset | Retail VA | Retail file offset |
|---|---:|---:|---:|---:|---:|
| 52 bytes | `0x608e` | `0x220e5` | `0x41939` | `0xe8485` | `0x150529` |
| 20 bytes | `0x59a5` | `0x21f27` | `0x4177b` | `0xe82c7` | `0x15036b` |
| 16 bytes | `0x598c` | `0x21f0b` | `0x4175f` | `0xe82ab` | `0x15034f` |
| 820 bytes | | `0x24e66` | `0x446ba` | `0xe61b6` | `0x14e25a` |

The 52-byte sequence is in a VESA mode-information routine. It compares `BL` with `1`, `2`, `4`, `8`, `0x10`, `0x20`, and `0x40`, setting `AL` to the corresponding value from 6 down to 0. The 20- and 16-byte matches are in the Video 7 SVGA bank-switch routine. The 820-byte match is between the relocated preview and retail decoder images.

The retail decoder assembly occupies VAs `0xe3870–0xe8899` (file offsets `0x14b914–0x15093d`). The retail entry points are `FvdInit` at `0xb41f0`, `FvdProcessVideoFrame` at `0xb4cf0`, and `FvdClose` at `0xb4c60`. See [fvf-codec.md](fvf-codec.md) for the retail call flow. The preview checks the `FVF ` file signature at VA `0x13bb7` (file offset `0x3340b`), inside the function Binary Ninja identifies at `0x13afc`.

## TMM debug names and copyright

The Borland debug trailer in `wllfract.exe` starts at file offset `0x1a9a0`. The offsets below point to the names in the trailer.

| Source or module name | File offset |
|---|---:|
| `FVFPLAY2.C` | `0x1ce64` |
| `VGA.ASM` | `0x1ce78` |
| `SHLDTC.C` | `0x1d062` |
| `FVF5.C` | `0x1d072` |
| `NEWAUD.C` | `0x1d07e` |
| `setvideo.asm` | `0x1d08e` |
| `FVDINIT.C` | `0x1d0ac` |
| `FVDECOMP` | `0x1d0b6` |
| `FVDFRAME.C` | `0x1d0c8` |
| `SETPAL` | `0x1d0d3` |

| Playback or decoder symbol | File offset |
|---|---:|
| `_Play_Video` | `0x1c57c` |
| `_INIT_FVF_PLAY` | `0x1c863` |
| `_FVF_Play` | `0x1c872` |
| `_Load_FVF_Data` | `0x1c89e` |
| `_fvfReadVideoStreamHeader` | `0x1c92f` |
| `_FvdInit` | `0x1ca12` |
| `_FvdClose` | `0x1ca1b` |
| `_fvd_decode_frame` | `0x1ca25` |
| `_fvd_asm_init` | `0x1ca37` |
| `_make_pq_table` | `0x1ca45` |
| `_make_divtab` | `0x1ca54` |
| `_fvd_display_frame` | `0x1ca61` |
| `_fvd_clear_display_flag` | `0x1ca74` |
| `_fvd_make_color_lookup_table` | `0x1ca8c` |
| `_fvd_color_init` | `0x1caa9` |
| `_FvdProcessVideoFrame` | `0x1cab9` |
| `_fvd_update_palette` | `0x1cacf` |
| `_fvd_read_palette` | `0x1cae3` |
| `_fvdpriv` | `0x1ce4f` |

The player identifies itself as `FVFPLAY(Ver. 5.6)  Copyright (c) TMM, Inc. 1993.` at file offset `0xe1ca`. Its description at `0xe25b` says it decompresses and displays TMM FVF 1.10 video files. The preview credits Spectrum HoloByte in its version banner at file offsets `0x46906` and `0x46929`, and the retail copyright is at `0x151918`. These notices identify the products' copyright holders. No codec supplier credit was found in either game binary.

A byte scan found no `.LIB` filename in the TMM player, the extracted preview executable, or the English and German retail overlays. The preview executable's LE import-module count is zero. `FVDECOMP` appears as a bare debug module name.

## TMM PLAY 1.11E

[tmmplay.exe](../../vendor/FVF/tmmplay.exe) identifies itself as `TMM PLAY Ver. 1.11E Copyright 1991 TMM INC.` at file offset `0x2b53d`. It contains two copies of a 62-byte sequence from the Video 7 bank-switch routine. Those copies start at file offsets `0x6f50` and `0x19275` and match `wllfract.exe` at `0x597b`.

| Exact match | `tmmplay.exe` file offsets | `wllfract.exe` file offset | Preview VA | Retail VA |
|---|---|---:|---:|---:|
| 16 bytes | `0x6f61`, `0x19286` | `0x598c` | `0x21f0b` | `0xe82ab` |
| 20 bytes | `0x6f7a`, `0x1929f` | `0x59a5` | `0x21f27` | `0xe82c7` |

The comparison confirms shared display support code. The 52-byte VESA sequence above was absent, and a byte scan found no `FVF`, `FVD`, `Fractal`, `Iterated`, or `.LIB` strings in this executable. Its DOS executable size accounts for the whole file, with no appended Borland debug trailer like the one in `wllfract.exe`. The presence of the fractal block decoder in `tmmplay.exe` remains unconfirmed. The Binary Ninja byte view was `build/tngdemo-review/tmmplay-file.elf`.

## Additional TMM players and utilities

Each executable below contains two copies of the 62-byte Video 7 routine found in `wllfract.exe` at `0x597b`. All offsets in this table are file offsets within the listed executable.

| Executable under `vendor/FVF` | Video 7 routine copies | Video-related debug names |
|---|---|---|
| `cm/tmmplay.exe` (2.54wl) | `0x6f7c`, `0x19ab5` | `VID253.C` at `0x44ecb`, `VIDEO7BANK` at `0x4507c`, `VESABANK` at `0x450a8`, `TSVGA.ASM` at `0x46091` |
| `tmmplay/tmmplay.exe` (2.28) | `0x8134`, `0x24075` | `DMKVID2.C` at `0x514a1`, `tsvga.ASM` at `0x514eb` |
| `TMM.EXE` (2.28) | `0x8134`, `0x242bf` | `DMKVID2.C` at `0x523d0`, `tsvga.ASM` at `0x5241a` |
| `TMMTSP.EXE` (2.27) | `0x8134`, `0x237bb` | `DMKVID2.C` at `0x50cb7`, `tsvga.ASM` at `0x50d01` |
| `tmmvid.exe` | `0x4b02`, `0xd87f` | `TMMVID.C` at `0x13658` |

`cm/tmmplay.exe` also matches the first 51 bytes of the VESA mode-information sequence at file offsets `0x74df` and `0x19d9a`. The corresponding offsets are `0x608e` in `wllfract.exe`, VA `0x220e5` in the preview, and VA `0xe8485` in retail. Its Borland debug trailer begins at `0x3abf0` and its version banner is at `0x30752`. The Binary Ninja byte view was `build/tngdemo-review/cm-tmmplay-file.elf`.

The two `tmmplay.gxl` files carry Genus Microprogramming copyrights and contain named PCX interface assets. The scan found no `.LIB` filename or `FVDECOMP` or `_fvd_decode_frame` debug names in the additional players and utilities. The code matches above identify shared SVGA support. The FVF block decoder remains unconfirmed in these files.

## Decoder used by the other TMM players

The active video path in the four symbolized multimedia players calls `DERUNL` and `DEDIF` from `_video`. The same two routines are called by the playback paths in the standalone `tmmvid.exe` and the older `tmmplay.exe`. The table gives original file offsets. Names in the last two rows are assigned by comparison with the symbolized copies.

| Executable under `vendor/FVF` | `DERUNL` entry | `DERUNL` call sites | `DEDIF` entry | `DEDIF` call site |
|---|---:|---|---:|---:|
| `cm/tmmplay.exe` | `0x6d3b` | `0x1589d`, `0x15974` | `0x3e31` | `0x15a49` |
| `tmmplay/tmmplay.exe` | `0x7ef3` | `0x1db54`, `0x1dc24` | `0x4fe9` | `0x1dce8` |
| `TMM.EXE` | `0x7ef3` | `0x1dd9e`, `0x1de6e` | `0x4fe9` | `0x1df32` |
| `TMMTSP.EXE` | `0x7ef3` | `0x1d299`, `0x1d369` | `0x4fe9` | `0x1d42d` |
| `tmmvid.exe` | `0x48c1` | `0xc3ae`, `0xc487` | `0x19b7` | `0xc590` |
| `tmmplay.exe` (1.11E) | `0x6d07` | `0x13f87`, `0x14050` | `0x3e01` | `0x14148` |

`DERUNL` expands pixel runs using counts from the high and low nibbles of a control byte. `DEDIF` reconstructs the frame through a separate path. These routines differ from the FVF opcode dispatcher and its eight extended transforms in `wllfract.exe`. They establish which decoder these players' traced video paths use. The scan found no additional FVF block decoder in these binaries.

All six executables were open in Binary Ninja as byte views under `build/tngdemo-review/`. Virtual addresses in those views equal original file offsets. The Borland records and 16-bit disassembly provided the names and call targets.

## Preview error messages and retail strings

| Preview message | VA | File offset |
|---|---:|---:|
| `Fractal Video Error - Memory Allocation` | `0x302dc` | `0x46b30` |
| `Fractal Video Error - Invalid Frame Format` | `0x30304` | `0x46b58` |
| `Fractal Video Error - Invalid Image Size` | `0x3032f` | `0x46b83` |
| `Fractal Video Error - Invalid Video Mode` | `0x30358` | `0x46bac` |
| `Fractal Video Error - Video Driver Error` | `0x30381` | `0x46bd5` |

The English and German retail overlays contain none of those five messages. The English retail overlay has `FVF_Video_Params` at VA `0xf108b` (file offset `0x15212f`) and `INIT_FVF_PLAY` at VA `0xf109c` (file offset `0x152140`).
