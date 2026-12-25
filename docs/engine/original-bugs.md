# Bugs of the original that playing found

These are in the 1995 program or its data. The MS-DOS version keeps them (its code must stay identical). MS-DOS lets a program write to
low addresses, so most of them did no visible harm there; a modern system ends the program. The other versions avoid them in
`#ifndef PLATFORM_DOS` spans.

| Where | When | What happens |
|---|---|---|
| `talk_dispatch_line` ([talk.cpp](../../src/newobj/talk.cpp)) with `w006a000.dat` | 45 seconds or more without an action in the first room of the Unity Device, when it is Butler's turn to give advice | The advice is `@0.0`, a typing error for `@0,0`. The reader looks for the comma and copies everything up to the next one, wherever that is, into 16 bytes on the stack. This can also crash the MS-DOS version. The other versions take the point for the comma. |
| `transprm_apply_mission_team` ([transprm.cpp](../../src/bridge/transprm.cpp)) | the shuttle to the Unity Device | That mission starts without the transporter room, but the flags of its buttons are still set: writes to address 0x24 and to freed windows. |
| `result_screen` ([result.cpp](../../src/newobj/result.cpp)) | a script changes a screen's advice while its world is not loaded | write to address 0x1c |
| `geoload_remove_ship` ([geoload.cpp](../../src/space/geoload.cpp)) | a battle closes after the Enterprise was destroyed first | read of the missing player's target (address 0x548) |
| `space_combat_close` ([space.cpp](../../src/space/space.cpp)) | every battle that closes with an enemy left | It removes the Enterprise first; the removal of the last enemy then writes into the Enterprise's freed record. |
| `geoload_remove_ship` | an enemy explodes while its phaser or torpedo can be heard | The sound is freed, but its channel keeps the pointer and stops it later. |
| `result_reaction` ([result.cpp](../../src/newobj/result.cpp)) | the Chodak take the team prisoner on Allanor [obs, once] | An object that is marked as shown has no sprite any more: read at address 0xe0. |
| `astro_plot_course` ([astro.cpp](../../src/astro/astro.cpp)) | a course to a starbase or an outpost inside its system | `universe_describe_station` gets the address of a local variable in place of the station, and describes (and writes to) the stack. The other versions pass the station. |
| `encountr_schedule_route_triggers` ([encountr.cpp](../../src/astro/encountr.cpp)) | every course | The table of distances has 7 kinds of body; the Unity Device and the hidden bodies are kinds 8 and 9. The other versions have the values that the original finds behind the table. |
| `object_walk_done`, `Object::queue_op` ([object.cpp](../../src/newobj/object.cpp)) | somebody who is not of the crew reaches a place whose action changes the room | The room's objects are freed, the walker among them, and the code goes on with the freed record. |
| `spcutil_init_panels` ([spcutil.cpp](../../src/space/spcutil.cpp)) | every battle | One panel too many: the state of the Delegate switch is written among the pictures. |
| `Computer::show_indexed_entry` ([computer.cpp](../../src/astro/computer.cpp)) | the report on Aramut's shipment | The script gives 345, the entry's own number, where its place in a table of 282 is wanted. The original reads a 6 there and shows entry 6. |
| `SHIPUNIT::status_report` ([ai.cpp](../../src/engineer/ai.cpp)) | a damaged ship reports on the bridge, outside a battle | read and write at address 0x7d4: there is no ship record |
| `awayteam_update_crew` ([awayteam.cpp](../../src/objects/awayteam.cpp)) | someone walks onto a square whose action loads another room | It goes on along the old room's list of squares, which is freed. The other versions stop there until the next picture. |
| `fx_apply_damage_texture` ([fx.cpp](../../src/space/fx.cpp)) | two enemies of a class are hit between two pictures | They share a model, so the second ship takes the first one's damage for its undamaged picture. When the first is destroyed, that picture is freed and still drawn. |
| `write_savegame` ([adminmnu.cpp](../../src/main/adminmnu.cpp)) | the directory `savegame` is missing | The menu closes as if the game was saved, and nothing is written. The Windows versions make the directory. |
| `zip_open` ([dounzip.cpp](../../src/lib/dounzip.cpp)) | `CD=` in `STTNG.INI` is longer than 54 characters | The name of `sttng.zip` is copied into 64 bytes, though an option may have 143: it overwrites the variables behind, and the game ends before the first picture. The other versions have 144 bytes. |
| `text_pixel_width` ([draw_text.c](../../src/lib/draw_text.c)) with `credit1.txt` | the credits | A tab stands between two names, and the font begins at the space: the tab's width is read 60 KB behind the font. The other versions take 0. |
| `talk_dispatch_line` | advice is spoken | the text is read after the block that holds it has ended |
| `converse_load_situation` | a loop variable is used after its loop | depends on the compiler |

## In the libraries

| Where | When | What happens |
|---|---|---|
| `svga_bank_qvision` ([fvfcodec.asm](../../src/platform/dos/fvfcodec.asm), FVF) 0xe83c5 [asm] | a movie on a Compaq QVision without a VESA driver | It leaves three registers on the stack and returns with a far return: a crash. The game always names its own VESA routine, so this one is not called. |
| `_sosDRVUnLockMemory` ([sosdrv.asm](../../src/platform/dos/sosdrv.asm), SOS) 0xc44ce [asm] | the sound ends | It calls DPMI 0600h, lock, instead of 0601h, unlock. The memory stays locked until the program ends. |
| `fvf_blit_grey15_half`, `fvf_blit_grey16_half` ([fvfcodec.asm](../../src/platform/dos/fvfcodec.asm), FVF) [asm] | a grey movie at half size in 15 or 16 bits | They draw lines 0 and 1 of each block, where all other routines of half size take 0 and 2: a coarser picture. The game has no such movie. |
| `_sosAllocateFarMem`, `_sosDRVMakeDMASelector` ([sosdrv.asm](../../src/platform/dos/sosdrv.asm), SOS) [asm] | every call | Their local variables overwrite the saved `esi` (and `edi`), so the caller gets other values back. |

Not harmful, but curious: at Yajj, two answers that the story never enables would start battle 34 (decimal, a Romulan) instead of 0x34 (the Chodak).

## A battle without an enemy

Random encounters use the same few battles again and again. When the enemy is destroyed, its ship becomes inactive, and the script of the
battle's `Exit` object makes it active for the next time: `102703 Exit` has `ALTER 102701 'Romulan': +active` [data]. When the Enterprise leaves
at warp, the script of the `Warp` object runs instead (`102704`), and that line is missing in it. This happens when Riker or Worf has the
command and warps out after the victory. The next time this encounter comes, the Romulan is not there, but the story still holds the
player: the Bridge button stays hidden [obs]. The way out is to open Engineering and to come back, because `spcutil_combat_loop` lets the ship
go when it redraws the screen with no other ship left.

A battle cannot be left when the Enterprise's engines are gone, and the game has no menu there: the player must quit the program and load a saved game.
