# Sound: effects, ambience, music and voices

Every sound file the original loads, the id table the script VM uses, and where each one is played. Code: `..\lib\sounds.cpp` (0x21f54–0x23b58), HMI SOS drivers in the C-library region (`sosDIGIInitDriver`…). Filenames are from the string table of `STTNG.OVL`; usage is from following the string references through the decompilation, so a file listed as "used by" a function has a direct reference there [dec].

The reconstructed [sample controls](../../trek/lib/sounds_opt.cpp) and [movie audio](../../trek/platform/dos/fvfaudio_opt.cpp) use the overlay's SOS ABI. [asm] Both the direct sample start (`0x2243f`) and movie sample start (`0x1713d`) pass a driver handle, a descriptor address and the DOS data selector. The movie refill callback at `0x177bc` returns far and resubmits the descriptor with its selector.

Watcom 10.0a linked a standalone DOS/4GW probe against [SOS 4.0's stack-call library](../../lib/Sos40/LIB/SOSW1CS.LIB). The [SDK header](../../lib/Sos40/INCLUDE/SOSFNCT.H) declares a two-argument `sosDIGIStartSample`. The SDK's 240-byte sample record stores length at `+0x0c` and volume at `+0x2c`. The overlay's movie descriptor stores buffer length at `+0x08`, volume at `+0x14` and a far callback at `+0x1c`. Using the SDK in the game requires translating descriptors and adapting the movie refill path.

The [Witchaven HMI library](../../lib/HMI-SOS/LIB/SOSDW1CR.LIB) links with Watcom 10.0a's register convention (`-5r`) and register C runtime. Its [header](../../lib/HMI-SOS/INCLUDE/SOS.H) puts length, volume, the far callback, and flags at `+0x08`, `+0x14`, `+0x1c`, and `+0x28`. The SDK passes the descriptor offset and selector as a far pointer.

A DOSBox SB16 probe used AFU's shipped `HMIDRV.386`. With the driver's fill handler registered on the HMI timer, two 4,096-byte buffers played to completion. The far callback submitted the second buffer through `sosDIGIContinueSample`. A mixed build with a `-5s` caller and a C-ABI adapter into the `-5r` HMI code also passed with the register C runtime. Direct `-5s` linking left the HMI symbols unresolved, and adding both default C runtimes produced startup symbol conflicts. The probe covers the driver and refill path. The full game sound lifecycle and movie paths still need integration.

The annotated HMI decompilation and symbol mapping are in `build/re/runtime/middleware/`. [asm] The overlay's HMI lock helper at `0xc44a1` and the helper called during the unlock path at `0xc44ce` both use DPMI `INT 31h` with `AX=0600h`. The Witchaven library uses `0600h` for lock and `0601h` for unlock. [DPMI specification](https://docs.pcjs.org/specs/dpmi/1991_03_12-DPMI_Spec_v10.pdf#page=119)

Evidence tags: [asm] [dec] [data] [inf] as in the [README](README.md#how-each-claim-is-known).

## 1. File kinds and channels

| Ext. | Content | Used for |
|---|---|---|
| `.mac` | Short sound effect | UI beeps, doors, footsteps, weapons, alerts |
| `.rac` | Longer sample: looped ambience, music, or a one-shot with its own length | Ambience, themes, `hphaser`, `acid`, `tricordr`, `combadge` |
| `.vac` | Voice line (8-bit PCM) | Speech; names are built from the line's ids ([conversations.md §6](conversations.md#6-voice-files)) |

The sound device is chosen in `STTNG.INI` (`Audio=`) and the switches `Sound`, `Music`, `Voices` are separate: `Sound` gates effects, `Music` the streamed track, `Voices` speech ([debug-and-launch.md §3](debug-and-launch.md#3-sttngini)). `VolSound` and `VolMusic` (`0x7FFF` is the maximum) are the channel volumes.

The API [asm], as written out in [sounds_opt.cpp](../../trek/lib/sounds_opt.cpp):

| Function | Role |
|---|---|
| `0x21f54 sound_load_sample(name, decode, loop)` | Load a whole file into memory; returns a handle (the combadge sound is kept loaded). `decode` expands ADPCM at once |
| `0x22350 sound_play(handle, volume)` | Play a loaded sample |
| `0x22708 sound_open_stream(cue, name, loop, loop_offset, volume)` | Play a file while it is read, 32 KB at a time: every voice line and most effects. `cue` is not used |
| `0x22474 sound_stop(handle)`, `0x221b8 sound_free_sample(handle)` | Stop; stop and free |
| `0x225b8 sound_is_playing(handle)` | Still playing? |
| `0x226b0 sound_set_pan(handle, pan)` | 0 left to 0xffff right; without a handle, for the next voice (the speaker's place on the screen) |
| `0x22828 sounds_load_ambient_track(name, loop, loop_offset, volume)` | Change the ambient track (one at a time; needs `Sound` and `Music`). The same track keeps playing. Up to 0x510e0 decoded bytes it is one looping driver sample, above that a stream |
| `0x22ce4 sounds_enable_ambient(on)`, `0x22e50 sounds_ambient_playing()` | Switch it off and on; is it playing? |
| `0x234a4 sounds_service()` | The mixer: starts queued samples and refills buffers. Must be called from every loop |
| `0x235bc sounds_stream_callback` | Driver interrupt: submits the slot's other buffer |
| `0x23b58 sounds_play_cue_blocking(id)` | Play an effect **by VM sound id** ([§2](#2-the-vm-sound-id-table)) and wait for it (Esc cancels) |

**How a voice plays.** There are four driver slots with two 64 KB buffers each. `sounds_fill_playback_buffer` decodes up to 16 KB of ADPCM into the free buffer (4 bytes per input byte) and then reads on in the file. A plain sample waits while another sample of the same name plays. The file name gives the format: a last letter `C` is ADPCM, `M..` mono, `V..` mono and a voice. A looping stream saves both ADPCM decoder states when it passes the loop offset and restores them there.

The library is HMI SOS 3.x; its own headers are in [trek/include/hmi](../../trek/include/README.md). They fixed three names that a similarity search had given wrongly: `0xb5231` is `sosDIGISetPanLocation` (it writes `_SOS_SAMPLE` +0x54), `0xb5ded` `sosDIGIUnInitSystem`, `0xb5a2d`/`0xb5bd7` `sosDIGILockMemory`/`sosDIGIUnLockMemory`.

## 2. The VM sound id table

The GENERAL result's sound field is an id looked up in a table of 60 `{id, file}` pairs at `0x102f88` (`sounds_023b58`, scanning 0x1e0 bytes) [data]. The id is **not** an index: ids run 500–559. An id that is not in the table plays nothing. The sound is played at the SFX volume, and the script waits until it ends or Esc is pressed.

| Id | File | | Id | File |
|---|---|---|---|---|
| 500 | `futility.rac` | | 530 | `onrobot.mac` |
| 501 | `playsnth.rac` | | 531 | `offrobot.mac` |
| 502 | `wtchstep.rac` | | 532 | `fileeraz.mac` |
| 503–524 | `pad1-in.mac` … `pad22-in.mac` (22 files, id = 502 + n) | | 533 | `footstep.mac` |
| 525 | `trns.mac` | | 534 | `hphaser.rac` |
| 526 | `selblip.mac` | | 535 | `dethspin.mac` |
| 527 | `errblip.mac` | | 536 | `dethcrwl.mac` |
| 528 | `serrblip.mac` | | 537 | `feff0501.vac` |
| 529 | `acid.rac` | | 538 | `feff0502.vac` |
| 539 | `feff0503.vac` | | 549 | `hypospra.mac` |
| 540 | `metlblck.mac` | | 550 | `c_phaser.mac` |
| 541 | `feff101f.vac` | | 551 | `extract.mac` |
| 542 | `probeesc.mac` | | 552 | `rodprog.mac` |
| 543 | `lifefail.mac` | | 553 | `redalert.mac` |
| 544 | `liferest.mac` | | 554 | `buttn.mac` |
| 545 | `corejett.mac` | | 555 | `buttn2.mac` |
| 546 | `buttbeep.mac` | | 556 | `beep11.mac` |
| 547 | `tooluse.mac` | | 557 | `beep14.mac` |
| 548 | `klaxon.mac` | | 558 | `tactical.mac` |
| | | | 559 | `level21.mac` |

The names hint at their scene (`dethspin`/`dethcrwl`: death; `lifefail`/`liferest`: life support; `corejett`: core ejection; `hypospra`: hypospray; `klaxon`/`redalert`: alarms; `feff0501`…`feff101f` are voice lines), but I did not trace which script plays which id. `tools/story_script.py` prints GENERAL results with their sound ids.

Special handling: `hphaser.rac` (534) and `c_phaser.mac` (550) are also played directly by the phaser code ([away-mission.md §3](away-mission.md#3-phaser-fire-in-an-away-mission)).

## 3. Sounds played by the code

Files referenced directly by a function (not through the id table) [dec]:

| Sound | Where | When |
|---|---|---|
| `theme.rac` | `sttng_0146b8` | Main theme / credits (`credit1.txt`) |
| `astro.rac` | `astro_04828f` | Astrogation loop |
| `compute.rac` | `computer_05785a` | Computer library loop |
| `bridgamb.rac` | `bridge_061d75`, `transprm_0696db` | Bridge and transporter-room ambience |
| `engamb.rac` | `mech_06ad1a` | Engineering ambience |
| `enterpri.rac` | `space_08166c`, `space_0827c4`, `space_082e27` | Space combat music |
| `dooropen.rac`, `doorclos.mac` | `FUN_000601a9` | Turbolift door on the bridge. The transporter room has its own reference to `dooropen.rac` |
| `advice.mac` | `FUN_000601a9` | The advice button |
| `beamin.rac`, `beamout.rac` | `bridge_062be4` | Beaming away/back on the viewscreen (`teffect.spr`) |
| `trnscnfm.rac` | `transprm` | Transporter lock-on blip (`tranblip.spr`) |
| `tricordr.rac` | `result_0a5939`, `awayteam_037f93` | Tricorder use |
| `combadge.rac` | `FUN_00038bf8` | Combadge button |
| `acid.rac` | (id 529 only) | Played through the VM id table; no direct code reference |
| `holoon.mac`, `holooff.mac`, `holodoor.mac`, `baknwlgd.mac` | `holodeck_064d14` | Holodeck switching, door, "back to the real world" |
| `rgcd.mac` | `adminmnu_01200d` | Admin-menu click |
| `beep1`, `beep7`, `beep11`, `beep14`, `softbop`, `tactical`, `level21` `.mac` | `univrtns_05f33c` | Starmap/universe screen feedback |
| `beep1.mac`, `computer.mac`, `klingon1.mac`, `photonto.mac`, `enterpri.rac` | `space_08166c` | Space combat start, computer, Klingon alert, torpedo |
| `level2.mac` | `computer_057574` | Computer level change |
| `hullhit1.mac`, `hullhit2.mac`, `_hullhit1.mac` | `mech_06def7`, `mech_06d830` | Hull damage in engineering |
| `sheldht2.mac` | `shields_093642` | Shield hit (with `shield.lbm`) |
| `__phaser.mac`, `__photon.mac` | `shields_093ac8` | Ship weapons |
| `1_explo.mac`, `boom.lbm` | `anim_07a6e0`, `fx_07b1c7` | Explosions |
| `scann.mac` | `geoload_095753` | Combat scan |
| `warningc.mac` | `exit_097e30` | Combat exit warning |

Phaser sounds in an away mission: see [§2](#2-the-vm-sound-id-table) and [away-mission.md](away-mission.md).

## 4. Voices

`.vac` names are built from a line's group, speaker, subgroup and id by `talk_0afd5f` and the speech bubble ([conversations.md §6](conversations.md#6-voice-files)). Format strings in the binary are `%02x%02x%02x%02x.vac`, `%02x%c%1x%02x%02x.vac` (typed) and `fe%02x%04x.vac`; the transporter and computer use the fixed prefix `fe09` (`fe09%04x.vac`).

**Transporter room.** These lines are played by `transprm_0696db` and its helpers. Group 0xfe, speaker 9 [data, `0x16125c` and `transprm`]:

| Voice | When |
|---|---|
| `fe0900b0.vac` | The scan view has no location to beam to (`y = 415` in the target table): "there are no valid beamdown coordinates" (the text is the wording given for this line; the audio was not transcribed here) |
| `fe0900b3.vac` | The cross-hair blip locks on a valid location |
| `fe0900b4`, `b5`, `b6`, `b7`, `b8`, `b9`, `ba`, `bc`, `bb` | An officer is paged when you double-click their name; the order matches the crew table at `0x16125c` ([transporter.md](transporter.md#rules-dec)) |

The ship's-computer sector readouts use a second set, `fe090055`–`fe09007a` and `fe0900ad`, a table at `0xf5465` in the astrogation code. Those names are for "this sector is aligned with the Federation / Romulans / nonaligned / in the Z'Tarnis Nebula / in the neutral zone" and the other location descriptions; I did not map each id to its sentence.

Bridge-conversation lines the engine uses as stock replies are `@95,34,N`: see [script-vm.md](script-vm.md#what-a-click-does-when-nothing-matches).

## 5. Away-mission ambience

On entry to an away screen `awayteam_03b486` starts a **looping streamed track** chosen from the world `W` (`state+0x24`) and screen `S` (`state+0x20`). The call is `sounds_022828(file, 1, a, volume)`; `a` and the volume are listed [data]. A random one-shot "interlude" is added by `awayteam_03b3d4` (`<w>int%02d.rac`, volume `0x3fff`). `awayteam_03bb87` keeps it going: when the streamed track has ended and Music is on, it plays the next one; after an interlude it restarts the ambience.

| World | Place | Ambient track by screen | Volume | Interludes |
|---|---|---|---|---|
| 2 | Allanor | S 1–2 `adamb01.rac`; S 3 `adamb03.rac`; S 4–7 `adamb04.rac`; S 8–10 and 12 `adamb08.rac`; S 0, 11 and 13+ `adamb11.rac` | 0x1fff (`adamb01`, `adamb04`); 0x1999 (`adamb03`, `adamb08`, `adamb11`) | `adint01`–`adint04` |
| 3 | Morassia | S 0, 1, 2, 5, 9 and 11+ `zoobirds.rac`; S 3, 10 `zootree.rac`; S 4 `zoolab.rac`; S 6 `zoodesrt.rac`; S 7 `zooswamp.rac`; S 8 `zoosulfr.rac`; S 0x10 `powersta.rac` | 0x3000 | `zoint01`–`zoint06` |
| 4 | Mertens Station | S 2–4 `lbbigfar.rac`; S 1, 5, 10, 11 `lbctrfar.rac`; S 6 `lbbignr.rac` while object `040603` is inactive, else `probroom.rac`; S 0, 7–9 and 12+ `lbctnear.rac` | 0x3fff | `lbint01`–`lbint03` |
| 5 | Frigis I | S 1–2 `s5amb01.rac`; S 3 `s5amb03`; S 4 `s5amb04`; S 5 `s5amb05`; S 6 `s5amb06`; S 7 `s5amb07`; S 8 and other `s5amb08` | 0x1fff | `s5int01`–`s5int04` |
| 6 | Unity Device | S 1 `udamb01.rac`; S 2 `udamb02`; S 6 `udamb06`; S 9 `udamb09`; S 12 `udamb12`; others `h3amb01.rac` | 0x2fff | `udint01`–`udint02` |
| 7 | Horst III | `h3amb01.rac` | 0x3fff | `h3int01`–`h3int02` |

The branches are from nested range tests in `awayteam_03b486`; I read each threshold from the decompilation but have not checked every screen number against a DOSBox run. The extra argument `a` (`0xab40`, `0xae80`, `0xcbc0`, `0x5b9c`, `0x1b1ee` …) is likely the loop point of the sample. `h3amb01` in worlds 6 and 7 shows `dounzip_0162b0` in the decompilation, which is a decompiler artifact for a constant address.

## 6. Differences from our engine

I have not compared our audio with these tables. Points to check:
- Our `Sound` module's handling of the single streamed track (ambience replaced only when the file changes, interludes between loops).
- The GENERAL sound ids 500–559 (§2) and whether each plays at the SFX volume and blocks the script until it ends.
- The `pad*-in` sounds.

## Which SOS build is linked [asm]/[inf]

Matched with `build/re/libmatch/align.py` and `funcmatch.py` (2026-12-21). These split OMF libraries at their publics, mask fixup bytes, and compare instructions with `leave` expanded:
- **Closest library:** HMI SOS 3.x `SOSDW1CS.LIB` (Watcom 10, C, stack calls) from EA's C&C Red Alert source (`WINVQ/LIB`).
- **Assembly helpers:** the overlay's helpers at 0xc4610–0xc4cc5 (`_sosRealAlloc`, `_sosDRV*`, `_sosDIGIInitForWindows`, `_sosDRVMakeDMASelector`, …) are byte-identical to it.
- **C functions:** `sosDIGIStartSample` 0xb37ac, `sosDIGIInitDriver` 0xb5e19, `sosDIGILoadDriver` 0xc4d83 and the rest align at 0.64–0.99. Every HMI-built library seen uses `leave`, while AFU's copies use `mov esp,ebp; pop ebp`, the game's own `-5` codegen. The C differs in places too, so this build was compiled from SOS source; HMI never shipped it as a `.lib` in that form.
- **Not it:** SOS 4.0 (`lib/Sos40`), Witchaven's and Actua Soccer's register-call builds, and SOSPLAY's copies all match less well.
- **Driver:** the shipped `HMIDRV.386` (Feb 17 1995, 243,540 bytes) predates SOS 4.0's (317,317 bytes).

**Closer still: the October 1994 HMI release** in `vendor/hmi/LIB` (`SOSDW1CS.LIB`, 1994-10-07; MIDI builds `SOSMW1*`, unused by AFU, which ships no MIDI driver).
- Over the same ranges it scores 0.784 weighted, with 24 functions exact; Red Alert's build scores 0.746 with 19.
- The lock, unlock and selector helpers (0xc44a1, 0xc44ce, 0xc457f, 0xc45b7) are exact against it.
- `sosDIGILoadDriver` 0.84, `sosDIGILoadTimer` 0.81, `_sosTIMERDRVHandler` 0.91.

The remaining differences are compiler target plus a slightly newer source:
- AFU emits `xor eax,eax; mov ax,…` and `mov esp,ebp; pop ebp`, where HMI's build emits `movzx` and `leave`. That is Watcom `-5` (or `-4`) against HMI's `-3`.
- AFU's `sosDIGIInitSystem` clears one more global.

Both builds keep `-od`-style return temporaries. Decompiled SOS C should therefore be built with the game's flags (`-5s -od`).

Names for 47 functions are in `tools/re/labels.txt`. Use the Red Alert library's disassembly and its `SOS*.H` headers as the template for decompiling the rest.

## SOS in trek/ (2026-12-23) [asm]

HMI wrote SOS in C, except two files. trek/ has the same split, with the file names of HMI's own library (`vendor/hmi/LIB/SOSDW1CS.LIB`). The C is
reconstructed from the binary and byte-identical with **Watcom C 10.0a `-5s -od -s`** (9.5 gives the wrong code). MS-DOS target only.

| File in `trek/platform/dos/` | DOS VA | Contents |
|---|---|---|
| `sosstart.c` | 0xb379b–0xb41e5 | start, stop and continue a sample |
| `soscntl.c` | 0xb4f5b–0xb55b7 | DMA position, the per-sample get/set functions, master volume |
| `sosinit.c` | 0xb5a1c–0xb6b8d | `sosDIGIInitSystem`, `sosDIGIInitDriver`, `sosDIGIUnInitDriver`, buffers, VDS |
| `soscaps.c`, `sosdone.c` | 0xb6b8e–0xb6d4f | device capabilities; whether a sample has ended |
| `soserr.c` | 0xc4457–0xc449d | error messages |
| `sosdrv.asm` | 0xc44a0–0xc4d71 | assembly: calls into the loaded device drivers, memory, selectors, VDS |
| `sosload.c` | 0xc4d72–0xc5313 | loads and frees the drivers of `HMIDRV.386` |
| `sosplyng.c`, `sosrate.c` | 0xc5314–0xc5410 | number of playing samples; output rate |
| `sostmr.c` | 0xc5411–0xc5b99 | the 16 timer events |
| `sosdetec.c` | 0xc5b9a–0xc686f | sound card detection with `HMIDET.386` |
| `sostimer.asm` | 0xc6870–0xc6b16 | assembly: the timer interrupt |

`trek/include/sos_lib.h` holds what this SOS has beyond HMI's headers. The FVF C layer (`trek/lib/fvf.c`, 0xb41f0–0xb4f5a) sits between the first two spans.

SciTech's UVBELib/Lite (`uvbelib.c`, 0xb1bf0–0xb2553) and the C half of PM/Lite (`pmlite.c`, 0xc1fd0–0xc2831, SciTech's own source) are C as well,
byte-identical with 10.0a `-onatx -5s -s`. PM/Lite's assembly half is `_pmlite.asm` (0xc2832–0xc2dcf, with the 256-entry `int N` stub table at 0xc2918).

**Played [obs] (2026-12-23, full recompile with all of the above):** the boot movies have sound, a dialog voice plays for its full length and stops, and the
bridge hum loops after it (DOSBox mixer recording: 14 s at a level near 2600, then a steady 1650).

**Boot-tested earlier, with the assembly versions.** with every assembly module from trek/ (lowlevel, fvfcodec, uvbelib, pmlite, the four hmisos) and the C/C++ from the original, the game boots and plays `teaser.fvf` correctly (screenshot, 2026-12-21).
