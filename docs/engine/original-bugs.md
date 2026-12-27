# Bugs of the original that playing found

These are in the 1995 program or its data. `dos-original` keeps them (its code must stay identical). MS-DOS lets a program write to
low addresses, so most of them did no visible harm there; a modern system ends the program. All other versions, `dos-modern` among them, avoid them in
`#if defined(FIX_1995_BUGS)` spans ([platform.h](../../src/include/platform.h)); "the other versions" below means these.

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
| `SHIPUNIT::apply_torpedo_hit` ([damage.cpp](../../src/engineer/damage.cpp)) [asm] | a torpedo goes through a shield and hits the ship's core, rolls exactly 75, or finds the shield's unit nearly wrecked | The variable for the group of decks is never set, so the unit that the blast damages is looked for at a depth that chance has left on the stack. The other versions take the deepest decks. |
| `awayteam_update_crew` ([awayteam.cpp](../../src/objects/awayteam.cpp)) | someone walks onto a square whose action loads another room | It goes on along the old room's list of squares, which is freed. The other versions stop there until the next picture. |
| `fx_apply_damage_texture` ([fx.cpp](../../src/space/fx.cpp)) | two enemies of a class are hit between two pictures | They share a model, so the second ship takes the first one's damage for its undamaged picture. When the first is destroyed, that picture is freed and still drawn. |
| `write_savegame` ([adminmnu.cpp](../../src/main/adminmnu.cpp)) | the directory `savegame` is missing | The menu closes as if the game was saved, and nothing is written. The other versions make the directory when they start. |
| `zip_open` ([dounzip.cpp](../../src/lib/dounzip.cpp)) | `CD=` in `STTNG.INI` is longer than 54 characters | The name of `sttng.zip` is copied into 64 bytes, though an option may have 143: it overwrites the variables behind, and the game ends before the first picture. The other versions have 144 bytes. |
| `text_pixel_width` ([draw_text.c](../../src/lib/draw_text.c)) with `credit1.txt` | the credits | A tab stands between two names, and the font begins at the space: the tab's width is read 60 KB behind the font. The other versions take 0. |
| `talk_dispatch_line` | advice is spoken | the text is read after the block that holds it has ended |
| `fvf_audio_retry` ([fvfaudio_opt.cpp](../../src/platform/dos/fvfaudio_opt.cpp)) | the sound of a movie's frame finds no room, and the next frame has no sound [obs] | It reads the number of samples from address 0. The other versions wait for the next frame with sound. |
| `load_savegame` ([adminmnu.cpp](../../src/main/adminmnu.cpp)) | the game was saved in the first seconds after a room gave the mouse back, seen in the first hall of the Unity Device (world 6, room 3) [obs] | The room starts locked, for its opening scene. A script unlocks the window at once, but the room's record only with a later event. After loading, the record counts: the room stays locked, and not even the menu opens. The other versions unlock the room of a loaded game, for nobody can save in a locked one. |
| `trigger_load_saved` ([trigger.cpp](../../src/newobj/trigger.cpp)) | a saved game with a course under way is loaded | The saved triggers of the route keep the addresses of courses that the old program had in its memory. The other versions look the course up again. |
| `diff_load` ([diff.cpp](../../src/newobj/diff.cpp)) | a game is loaded that was saved with a text drawn over the room (`^3`) [asm] | It shows each saved text again through `talk_dispatch_line`, which notes the text in `textLog`, and then notes it itself: the list is twice as long after every load. The picture looks the same. All versions do this; the C# port notes each text once. |
| `diff_load`, `awayteam_current_person_set` ([awayteam.cpp](../../src/objects/awayteam.cpp)) | every load on an away mission [asm] | It selects the saved member, puts them first in the team, and then calls `awayteam_current_person_set(1)`, which goes on to the next one who can stand. So after a load another member is selected than before, and the team's order has changed. All versions do this, the C# port too. |
| `sounds_service`, `sounds_start_stream` ([sounds_opt.cpp](../../src/lib/sounds_opt.cpp)) | a sound starts while all four voices are taken, and the next sample in the list has just ended [obs] | The search for a free voice stops that sample and frees its list node, but the loop goes on with this node: it reads the state of a sample at address 0. MS-DOS does not mind, other systems crash. The other versions leave the rest of the list for the next time. |
| `converse_load` | a loop variable is used after its loop | depends on the compiler |

## Mistakes without a visible effect

Found by reading the code for the C# port. No version of the C code changes them.

| Where | When | What happens |
|---|---|---|
| `Object::queue_op` ([object.cpp](../../src/newobj/object.cpp)), `QUEUE_RUN_DELAYED` [asm] | an action that waited for a walk is done | The person of the action is selected and the old selection put back at once, before the action runs. `QUEUE_RUN` puts it back afterwards. The action itself is given the right person. |
| the conditions' test of `other_x`, `other_y`, `other_z` ([result.cpp](../../src/newobj/result.cpp)) [asm] | a condition gives a place for the other object | It compares the place only when there is no other object, and then reads address 0. With one, the place is never compared: `== 0` should be `!= 0`. Whether a script has such a condition was not looked up. |
| `Object::fire_phaser` ([object.cpp](../../src/newobj/object.cpp)) [asm] | a crew member shoots at something level with them on their right | They aim towards the viewer and to the right (animation 5): the last `else` has `WALK_NEAR_RIGHT` where the left side has `WALK_TO_LEFT`. Nobody ever aims straight to the right (3), though the table of muzzles has it. |
| `energize_run_sprite_effect` ([energize.cpp](../../src/bridge/energize.cpp)) [asm] | several people beam in while hidden | The loop that shows them uses the pointer that the loop before it left behind, so it shows the last one again and again. The others would stay out of the effect. No case is known where they are hidden then. |
| `tricord_page_up` ([tricord.cpp](../../src/objects/tricord.cpp)) [dec] | a reading has a picture and at least three pages, and the player goes back from the third to the second | It counts 9 lines for the first page too, which has fewer because of the picture, so the second page starts some lines too late. Not seen running. The C# port shows the right lines. |
| `tricord_run`, `tricord_show_reading` ([tricord.cpp](../../src/objects/tricord.cpp)) [dec] | the player looks at the tricorder before any reading of this world was taken | It shows the first entry of the list as the last world left it, or ends the program with "Internal Error" when there was none. Not seen running: the missions' orders are taken as a reading before the team leaves. The C# port shows an empty screen. |
| `converse_replay_text` ([converse.cpp](../../src/newobj/converse.cpp)) [dec] | one record has lines of two conversations with the same number from different worlds | It compares only the number and looks for the second line in the first conversation. No such record is known. |
| `loader_load_phaser_map` ([loader.cpp](../../src/newobj/loader.cpp)) [asm] | always | The blank line at the end of `phaser.map` [data] counts as an entry and repeats the last one, 0x105301. |
| `awaycurs_find_region_at` ([awaycurs.cpp](../../src/objects/awaycurs.cpp)), `REGION_NEAREST` [asm] | the place is in a closed region | It finds that region, forgets it (`cand = 0`) and searches the 10 pixels around. An open region nearby wins; otherwise it finds the closed one again. |
| `Sprite::run_script`, `SpriteTable::update_all` ([sprite.cpp](../../src/lib/sprite.cpp)) [asm] | somebody walks to a place so high in the room that their head would leave the picture | `update_all` pushes the sprite back into the picture, and the next `run_script` takes that place for the place on the path. The walker takes the same step again and again and never arrives. The walk regions of the rooms hardly allow it; the tests of random walks found it [obs]. |
| `load_world` ([screen.cpp](../../src/newobj/screen.cpp)) [asm] | the loaded world is loaded again without `reload`; only the debug menu's Load World was found to allow this | It frees the tables of entrances and advice first and then sees that it has nothing to load, so they are missing. |
| `univrtns_wrap_text` ([univrtns.cpp](../../src/astro/univrtns.cpp)) [asm] | a line has room for fewer than three characters of a word | It adds empty lines for ever. All callers give it far more room. |
| `sensor_add_entry` ([sensor.cpp](../../src/bridge/sensor.cpp)) 0x652ec [asm], called by `speeches_announce_hail` | a hail asks "Captain, we are being hailed." | The travel list on the bridge gets an entry "Received Hail" without a place: `place` is null, and sector, system, planet and body are never set in the new memory. A click on it opens the star map with a course to whatever the memory held [inf]. The text also ends in "stardate .", without a number. |
| `transporter_room_loop` ([transprm.cpp](../../src/bridge/transprm.cpp)), `shiploop.cpp` [dec] | the team beams down | Each member keeps the number of the pad and is placed a second time by it (`screen_place_away_team`). `load_screen` has already placed everybody, and who is on the screen is not moved again, so the pads do not decide who stands where. |
| `transprm_sprite_obj` ([transprm.cpp](../../src/bridge/transprm.cpp)) [dec] | the player leaves the transporter room by the door | The communicator is taken out of the ship's store for the list and is not put back. Nothing is lost: every team gets one. |
| `transprm_window_mouse` ([transprm.cpp](../../src/bridge/transprm.cpp)) [dec] | something is dragged from the row of what is taken along, after that row was scrolled | The pointer shows another thing: the place in the row is used without the scroll position. The right one is put back. |
| `speeches_item_take`, `speeches_item_return` ([speeches.cpp](../../src/bridge/speeches.cpp)) [dec] | the team takes more than eight things | The row scrolls to one place before its end (`count - PAD_ITEMS - 1`), so the newest thing is not seen. |
| `universe_gen_planets` ([universe.cpp](../../src/astro/universe.cpp)) 0x5bada [asm] | always, when the planets of a system are made | The last loop draws a new picture seed for each planet, but never goes on to the next one: the first planet gets the last seed and the others keep the seed of `universe_planet_init`, which has only 256 different values. A new engine has to do the same, or the planets look different. |
| `PlanetGlobe::soft_bands` ([fractal.cpp](../../src/astro/fractal.cpp)) 0x5a182 [dec] | the star map shows a planet of the kind `b` | The finished map is blurred into the work map, which is freed at once; the picture is made from the map before that, so these planets have hard edges. |
| `SHIPUNIT::reactor_tick`, `gl_init_power_block` ([gl.cpp](../../src/engineer/gl.cpp)), `SHIPUNIT::status_report` ([ai.cpp](../../src/engineer/ai.cpp)) [asm] | a reactor is run above its stability | `reactor_tick` keeps the warp core's output and override in `reactors[0]` and the fusion reactor's in `reactors[1]`; the other two have them the other way round. So an overloaded warp core lowers what the fusion reactor may give, and the other way round. |
| `gl_init_power_block` [asm] | every ship but the Enterprise is made | The numbers of its three units are mixed up: the block takes the power grid and the fusion reactor for its two reactors, and the warp core for its battery. Power that a unit gives back repairs the warp core and not the batteries. |
| `SHIPUNIT::status_report` [asm] | the Enterprise is crippled: no shields and hardly any power | She should be lost after 20 seconds without recovery, but every check, five seconds apart, sets the time anew. It never runs out, unless the checks stop for so long. |
| `reactor_warning` ([units.cpp](../../src/engineer/units.cpp)) [asm] | a reactor is at 25 percent | The two limits are the wrong way round, so the recordings for 25 percent are never played. "Warp core breach imminent" is spoken for the fusion reactor and not for the warp core. |

## In the libraries

`dos-modern` has these too: it uses the same libraries. The other versions do not contain them.

| Where | When | What happens |
|---|---|---|
| `svga_bank_qvision` ([fvfcodec.asm](../../src/platform/dos/fvfcodec.asm), FVF) 0xe83c5 [asm] | a movie on a Compaq QVision without a VESA driver | It leaves three registers on the stack and returns with a far return: a crash. The game always names its own VESA routine, so this one is not called. |
| `_sosDRVUnLockMemory` ([sosdrv.asm](../../src/platform/dos/sosdrv.asm), SOS) 0xc44ce [asm] | the sound ends | It calls DPMI 0600h, lock, instead of 0601h, unlock. The memory stays locked until the program ends. |
| `fvf_blit_grey15_half`, `fvf_blit_grey16_half` ([fvfcodec.asm](../../src/platform/dos/fvfcodec.asm), FVF) [asm] | a grey movie at half size in 15 or 16 bits | They draw lines 0 and 1 of each block, where all other routines of half size take 0 and 2: a coarser picture. The game has no such movie. |
| `_sosAllocateFarMem`, `_sosDRVMakeDMASelector` ([sosdrv.asm](../../src/platform/dos/sosdrv.asm), SOS) [asm] | every call | Their local variables overwrite the saved `esi` (and `edi`), so the caller gets other values back. |

The scripts have a few loose ends too, all without effect [data]: `050635 broken instrument` changes response 3 of the situations 1 and 3 of conversation 5:3, which do not have so many, and `5f0101 Admin World` and `5f0110 T'Bak` would hold conversation 0x5f:1, whose file does not exist, but no script of the game names them.

Not harmful, but curious: at Yajj, two answers that the story never enables would start battle 34 (decimal, a Romulan) instead of 0x34 (the Chodak).

## A battle without an enemy

Random encounters use the same few battles again and again. When the enemy is destroyed, its ship becomes inactive, and the script of the
battle's `Exit` object makes it active for the next time: `102703 Exit` has `ALTER 102701 'Romulan': +active` [data]. When the Enterprise leaves
at warp, the script of the `Warp` object runs instead (`102704`), and that line is missing in it. This happens when Riker or Worf has the
command and warps out after the victory. The next time this encounter comes, the Romulan is not there, but the story still holds the
player: the Bridge button stays hidden [obs]. The way out is to open Engineering and to come back, because `spcutil_combat_loop` lets the ship
go when it redraws the screen with no other ship left.

A battle cannot be left when the Enterprise's engines are gone, and the game has no menu there: the player must quit the program and load a saved game.
