# Launch, configuration and the original's debug code

How the original game starts, every setting it reads, and the debug code that is still in the binary. Use it to drive the original under DOSBox when checking `src/`. For the debug monitor of the SDL build see [../debug-monitor.md](../debug-monitor.md).

Evidence tags: [asm] [dec] [data] [strings] [inf], as in the [README](README.md#how-each-claim-is-known).

## 1. The three programs

| File | What it is |
|---|---|
| `STTNG.EXE` (24,876 bytes) | A 16-bit DOS stub. It is not the game. It checks memory and starts `STTNG.OVL`. [strings] |
| `STTNG.OVL` (2,008,455 bytes) | The game: a DOS/4GW-bound Watcom LE program. All findings in `docs/` are about this file. |
| `MEMCHECK.OVL`, `PLAYER.OVL` | Memory probe run by the stub; the sound-test player used by `SETUP.EXE` (the game never loads it). |

What the stub prints and does, from its strings [strings, `STTNG.EXE`]:
- Looks for a DPMI host ("DPMI host found" / "Spawning DPMI host"). If it needs one it runs `MEMCHECK.OVL` with `-zz`, and fails with "MEMCHECK.OVL to be in the current directory".
- Reports the physical memory, XMS and EMS it finds ("Physical memory found: %uK", "XMS memory available", "Total EMS pages available").
- Warns "Running under Windows -NOT RECOMMENDED-".
- Sets up the DOS/4GW virtual memory manager: "Enabling virtual memory environment". It reads `VMM.INI` if present ("Using VMM configuration file"); otherwise it uses the defaults `DELETESWAP SWAPNAME#DELETE.SWP SWAPINC#0 VIRTUALSIZE#16384 INFO`, passed in the `DOS4GVM` environment variable. This is the origin of the `DELETE.SWP` file the readme tells users to delete.
- Starts `STTNG.OVL`. Errors: "Environment space exhausted", "could not execute overlay", "spawn was bad".

I did not trace how the stub builds the OVL command line. The stub's strings include `-f`, but I could not tie it to a code path.

## 2. Command line and environment

- **No game command-line switches exist** [dec]. The game's `main` is `main()` at 0x13bd4. It takes no arguments and is called straight from the C runtime at 0xc2e36. Nothing in the program reads the parsed command tail.
- **One environment variable**: `STEXE` (string at 0xf0394). `config_read` first looks for `sttng.ini` in the current directory. If it is not there, it reads `%STEXE%\sttng.ini` [dec]. If neither opens it, the game writes a default file (`config_write_defaults`) and re-reads it. A bad line aborts with "Bad option", "Bad value" or "Can't open config file".
- `DOS4GVM` and the DOS/4GW variables belong to the extender, not the game.

## 3. `STTNG.INI`

Parsed by `config_read`. One `Key=Value` per line; lines that start with `;` are skipped [dec]. The option table is at `0x102b70` (18 entries of 12 bytes: name, kind, target) [data]. Kinds: 0 `ON`/`OFF` (or a number), 1 integer, 2 named choice, 3 path.

| Key | Kind | Values / target | Effect |
|---|---|---|---|
| `Audio` | choice | `None` 0, `SB8` 0xe000, `SBPRO` 0xe001, `SB16` 0xe018, `AWE32` 0xe018, `PAS8` 0xe005, `PAS16` 0xe006, `MS16` 0xe00e, `ROL16` 0xe022, `GUS16` 0xe025, `ENS16` 0xe020 (HMI SOS device ids) | Sound card |
| `Port`, `IRQ`, `DMA` | int | hex, e.g. `0x220` | Card resources |
| `Video` | choice | `LO8` 0, `HI8` 1, `LO15` 2, `HI15` 3, `LO16` 4, `HI16` 5, `LO24` 6, `HI24` 7 | VESA mode class. The game is 640×480; `HI16` is the shipped setting. |
| `Sound`, `Music`, `Voices`, `Movies` | on/off | `0x189558`–`0x18955b` | Channels. `Movies=OFF` skips every FVF in a GENERAL result (`result_general` tests `0x18955b`). |
| `Advice` | int | `0x18955c` | **The difficulty level.** 0 is Ensign. The transporter room only auto-assembles the team when it is not 2 ([transporter.md](transporter.md#rules-dec)); the admin menu cycles it. |
| `VolMusic`, `VolSound` | int | `0x7FFF` default | Volumes |
| `Dialogs` | on/off | `0x102abc` | Show subtitles in speech bubbles ([ui-windows.md](ui-windows.md#1-the-speech-bubble)) |
| `Scale` | on/off | (no target) | Parsed and ignored |
| `DPixel` | on/off | `0x189680` | Double-pixel (2×) mode |
| `Path` | path | `0x189560` | Install directory; a trailing `\` is added |
| `CD` | path | `0x1895f0` | CD-ROM drive for the movies |
| `UniVESA` | on/off | `0x189681` | Load the UniVBE driver `UNIVBE.DRV` (`_UV_install`); on failure "Error installing UNIVBE.DRV" |

The shipped file: `Audio=SB16 Port=0x220 IRQ=0x7 DMA=0x5 Video=HI16 DPixel=ON Path=C:\STTNG\ CD=D:\ Sound=ON Music=ON Voices=ON Movies=ON Advice=0 Dialogs=OFF VolSound=0x7FFF VolMusic=0x7FFF UniVESA=ON`.

The game also reads and writes `savegame\options.dat` (`help_save_options`, `help_load_options`): the in-game options.

## 4. Startup sequence

`main` → `startup_init` (init) → `boot_sequence` → `sttng_shutdown` (shutdown) [dec].

1. `startup_init` creates the debug window system (`mono_debug_init`, §5), reads the ini, opens the resource archive `%ssttng.zip` ("Fatal error: Could not find resource file"), loads UniVBE, starts the timer, VESA and mouse (errors: "Timer initialization failure", "Error initializing VESA driver", "Couldn't initialize mouse"), then shows `legaleze.spr` and creates the engineering and combat systems.
2. `boot_sequence` plays `teaser.fvf`, then `title.fvf`, then `shiptour.fvf`, then the main menu. `brdgtitl.spr` is the title backdrop. If the teaser disc is missing it asks "To play the cinematic sequence, please insert the other CD-ROM" with a "Skip cinematic sequence" button.
3. `savegame.0` is the quick-load slot. Credits use `theme.rac` and `credit1.txt`.
4. After the title, the main loop is `main_loop`. Each mode returns a screen code and the loop calls the next mode [dec]: 0 bridge (`bridge_loop`), 1 transporter room (`transporter_room_loop`), 2 bridge sensor/viewscreen view (`bridge_viewscreen_session`), 4 astrogation (`astro_run`), 5 and nearby the computer (`Computer::run_screen`), 6–9 engineering (`mech_check_game_over`), 10 holodeck (`holodeck_run`), 0xff quit. The transporter returns 0xb for a beam-down. The beam-down uses `state+0x34` (world), `+0x30` (screen) and `+0x38` (entrance), which the BEAMDOWN result sets ([script-vm.md](script-vm.md#4-results)).

## 5. The debug code

The binary still contains a **text-mode debug window system** from the developers' dual-monitor setup. It is dead in the shipped game, but nearly all of it is present.

### Where the window system comes from

It looks like a Borland product, but it is Spectrum HoloByte's own code, called **monowindows** [inf, from strong evidence]:

- **It isn't linked from a library.** The code is `..\lib\win.cpp`, compiled with the game. It uses the game's `lists.cpp`, `mem_alloc` (tags `winSCREEN`, `winWINDOW`, `winPOOL`, `winDATA`, `FIELD`, `MENU`) and fatal errors, and the program has no copyright text of a toolkit's maker [data].
- **It has no design of a toolkit.** Turbo Vision has views with virtual functions and an event queue. Here one function, `mono_menu_modal_loop`, tests the mouse against every window, and its structures have no virtual functions. It writes straight to 0xb0000 [asm].
- **Its makers name it.** *Falcon 4.0* of the same company has the game's `lists.cpp` and memory manager: `lists.c` ("KBR 08/18/94 implemented at spectrum holobyte") and `memmgr.c` ("KBR 3/29/94 Created"), with the same pools of 512, the same marks `USED` and `FREE`, and messages such as "Free of a corrupt list node from allocation table." A comment in `memmgr.c` speaks of "monowindows (the monochrome monitor debugging windowing library)", with a "stdio window" as console, and its history says that the port to Windows 95 "removed mono-windows support". This game's window has the tag `Stdio`, and its menu ends the game with "Exit through mono_windows()".

KBR is Kevin Ray, a programmer in the credits of this game and the author named in `resmgr.c`; Roger Fujii, also in the credits, is named there too. Who wrote `win.cpp` itself is not recorded; Kevin Ray is the likeliest [inf]. The source of `win.cpp` was not found: the Falcon files in public (the FreeFalcon project) no longer have it.

The look is that of the text-mode programs of the time: the close box on the left as in Borland's, but the pair of arrows `▲▼` on the right for full size and minimizing as in Windows 3 [inf].

### How it is gated

`mono_debug_enabled` (0x30701) decides whether it exists [asm]:

```
if (g_mono_enabled == 0) return 0;      ; a static flag, initialised to 0 and never written
outp(0x3b4, 0x0f);                    ; MDA / Hercules CRTC index: cursor-location low
save = inp(0x3b5);
outp(0x3b5, 0x2a);
if (inp(0x3b5) == 0x2a) return 1;     ; a monochrome adapter answers: debug on
outp(0x3b5, save); return 0;
```

- `0x1896ac` is read in five places (0x27ecd, 0x28157, 0x3070f, 0x30854, 0x30948) and written nowhere [asm, byte search of the whole image]. It is a compile-time switch left off. Its page is not stored in the file (it is past the end of the file image), so it cannot be flipped by patching bytes in place.
- Every debug draw goes to the **monochrome text page at 0xB0000** (80×25, two bytes per cell), not to the VGA screen.
- **The easy way to use it: our SDL build with `--show-mono`** shows the page in a second window with a working mouse and keyboard (`src/platform/sdl/mono_window.cpp`). A click in the window opens the menu; a menu opens on a click and takes a second click on an entry; `[RETURN]` goes back to the game.
- So the menu is only visible on a real MDA/Hercules monitor next to the VGA card. DOSBox cannot show both.
- **Observed under `dosbox-automation` 0.85.1 (VESA, one adapter).** The gate patch works (the patched bytes were found resident in guest RAM), but `0xB0000` is not RAM there: in a VESA mode the `A0000`–`BFFFF` window belongs to the video adapter, so the menu text is invisible and cannot be read back. `patch_ovl.py ... debug-menu,mono-ram` retargets the 31 `0xB0000..0xB0FA0` immediates in the mono routines (VA 0x27f00–0x30a00) to `0xD0000` (upper-memory RAM). With that build the menu bar `File Windows Tools Objects Combat [RETURN]` and the `MonoPrint()` window are drawn and can be read from outside with `tools/re/dosbox_mono.py` (80×25 cells at physical `0xD0000`; the helper uses the emulator's `/api/v1/memory` endpoint).
- **Opening it:** holding both mouse buttons (`g_mouse_buttons == 3`) enters the modal loop `mono_menu_modal_loop`; the game cursor disappears and the mono cursor cell (attribute 0x78) is set. **Not working yet:** the mono cursor stays at cell (0,0) and clicks on the menu bar did not open a drop-down, so no menu item has been run. The position comes from INT 33h press/release info shifted right by 3, then `/8` in the loop (`col = x/8`, `row = y/0x13`); I could not make injected relative mouse events land on a menu title. Menus are press-and-hold (the drop-down is drawn while the button is held).
- **Keyboard:** the debug code reads keys in only three places: a key press ends the modal loop (`mono_menu_modal_loop`) only when the focused mono window `g_mono_print_window` exists and its `+0x34` field is non-zero, then it returns 0x100 [dec]; the other exit is clicking `[RETURN]` (column > 0x48, row 0) on the menu bar, the yes/no prompt, and the text-entry prompt (`mono_text_entry`: digits and letters append, Backspace deletes, Enter accepts, Esc cancels). There is no keyboard menu navigation. The mouse is the same INT 33h device the game uses (`mouse_press_info` / `mouse_release_info` call `int 0x33`).
- **Hooks that skip the menu bar (verified: the prompt opens).** `patch_ovl.py ... debug-menu,mono-ram,hook-loadworld` (or `hook-loadscreen`) retargets the single call at VA 0x27d37 in `mouse_poll`, so holding both mouse buttons opens the "Which world?" / "Which screen?" prompt directly (`debug_load_world`, `debug_load_screen`). The prompt is readable with `tools/re/dosbox_mono.py` and takes typed digits. What the loaded world or screen then does was **not verified**: on the bridge nothing visible changes, and `Load World`/`Load Screen` only load data.
- **Debug builds lose the admin menu's mouse input.** With `debug-menu,mono-ram` (with or without the hook) the Esc admin menu draws and animates but ignores clicks (LOAD, RESUME), although the same clicks work in the unpatched game. Cause not found, so the original's own LOAD cannot be used from a debug build. Use an unpatched build for loading saves.
- **Debug menu handlers (static, [dec] from `mono_debug_init` 0x2b9e4; labelled `dbgmenu_*` in `tools/re/labels.txt`).**
  File: Save to file 0x30256, View file 0x301a7, Quit Startrek 0x30151. Windows: Update changes 0x30428, Refresh data 0x3048d. Tools: Start frame grabs 0x2766c, Memory Dump 0x2774c, Sanity Check 0x279a4, Usage 0x27754, Avail 0x27794, Find name/min/max 0x304ee/0x30527/0x30569. Objects: Display Object 0x3c50e, Display Object Name 0x307c3, **Load World 0x30666, Load Screen 0x306ab, Load Object 0x3060f, Save alert level 0x305ab** (prompt 0-4, `stars_save_level_file`). Combat (need `g_combat_state` 0x211380 != 0): Target Table/Kill/Stun 0x3099e/0x30b83/0x30a62, Enterprise Table/Kill/Stun 0x30ca4/0x30e92/0x30d71, Exit/Enter Result 0x30fb3/0x31008, Toggle debug 0x3105d (per-ship flag), Break out 0x31118.
- **Calling any handler without the menu bar:** `patch_ovl.py <in> <out> debug-menu,mono-ram,hook-0x<VA>` retargets the both-mouse-buttons call (0x27d37) to that handler. **Unverified in practice:** the Load World/Screen/level prompts open but I could not enter a value (typed digits were not echoed, and held clicks were also taken by the game's own UI, e.g. Astrogation opened); the no-input `hook-0x27794` (Memory Avail) printed nothing visible in the mono page. Treat the hooks as "reaches the handler" only for the prompts.
- **`start-load` (verified): start straight in any saved scene.** `patch_ovl.py <in> <out> start-load --slot=N` rewrites the title-menu call in `bridge_loop` (VA 0x6200d, `adminmnu_run(1)`) to `load_savegame(N-1)` and skips the `savegame.idx` test (VA 0x61feb). The load now runs after the bridge is initialised, so it behaves like the admin LOAD and the main loop resumes the away mission. Tested: `tools/afu_save.py all` save `w04_s01.sav` as `SAVEGAME.1` boots directly into the world 4 screen 1 away scene (no mouse, no menu). It combines with `debug-menu,mono-ram,hook-loadscreen`: the away scene then also builds a `Debug` menu on the mono bar, and both mouse buttons show the "Which screen?" prompt. What typing a screen number there does to the picture was **not** verified (the displayed scene did not change after `2` + Enter).
- **Superseded startup patch `start-beam` (`--slot=N`, `--scene`); use `start-load`.** Replaces the "create SAVEGAME.0" block at VA 0x1328b with `load_savegame(N-1)` and a forced screen code. Result: the game starts directly in the transporter room (so the forced code works), but the early load does **not** apply: `--scene` still lands on the bridge and the transporter shows "NO BEAMDOWN LOCATIONS" (`transprm_apply_mission_team` tests `state+0x34`, which stayed -1). The loader needs the bridge world and objects initialised first, so it only works from inside the bridge loop, as the admin menu calls it.

### Making the game build it anyway

`tools/re/patch_ovl.py <in> <out> debug-menu` copies `STTNG.OVL` and changes the first bytes of `mono_debug_enabled` to `mov al,1 / ret` (`b0 01 c3`). The check at file offset 0x987a5 is verified before writing, so the tool refuses a different build [asm]. With the patch:
- `mono_debug_init` builds the "winSCREEN"/"winDATA"/"winPOOL" structures, a "MonoPrint" window and a 4,000-byte stdio buffer, and the menu bar below.
- The menu is **opened by pressing both mouse buttons together**: the mouse handler `mouse_poll` calls the menu loop `mono_menu_modal_loop` when the button mask `0x158394` equals 3 and no menu is already open [dec]. Its draw code `mono_redraw_all` fills 0xB0000 with 0xB1 shading and a `[RETURN]` hint (`mono_draw_background`).
- The menu is built and driven correctly, but the page it draws on is not visible in a VGA-only setup. **I have not run the patched game**, so everything past "the patch applies" is inferred from the code.

### The menus

Built by `mono_debug_init` [dec]:

| Menu | Items (handler) |
|---|---|
| File | Save to file (`dbgmenu_file_save_to_file`), View file (`dbgmenu_file_view_file`), Quit Startrek (`dbgmenu_file_quit_startrek`: asks "Are you sure you want to exit?", then prints "Bye! Exit through mono windows") |
| Windows | Update changes (`dbgmenu_windows_update_changes`, "Make changes permanent?"), Refresh data (`dbgmenu_windows_refresh_data`) |
| Tools | Start frame grabs, Memory Dump, Memory Sanity Check (`dbgmenu_tools_memory_sanity_check`), Memory Usage, Memory Avail, Memory find name / min / max |
| Objects | **Display Object** (`dbgmenu_objects_display_object`, prompts "Which object?" for a hex id and dumps `OBJECT STRUCT`), Display Object Name (`dbgmenu_objects_display_object_name`), **Load World** (`debug_load_world`: "Which world?" → `load_world(world, 0)`), **Load Screen** (`debug_load_screen`: "Which screen?" → `load_screen(screen, 0)`), **Load Object** (`debug_load_object`: "Object file?" → `object_load`), **Save alert level** (`debug_save_alert_level`: "Which level?" 0–4 → `stars_save_level_file`; any other value prints "Only levels 0-4 are supported") |
| Combat | Target Table / Kill / Stun (`dbgmenu_combat_target_table`, `dbgmenu_combat_target_kill`, `dbgmenu_combat_target_stun`: act on the selected target; "ERROR: No selected target", "Target is already dead", "Target has no object pointer"), Enterprise Table / Kill / Stun (`dbgmenu_combat_enterprise_table`, `dbgmenu_combat_enterprise_kill`, `dbgmenu_combat_enterprise_stun`), Exit Result (`dbgmenu_combat_exit_result` → `ai_use_object` of the exit object), Enter Result (`dbgmenu_combat_enter_result`), Toggle debug (`dbgmenu_combat_toggle_debug`: "Which ship id?" flips ship flag `+0x1c`), Break-out (`dbgmenu_break_out`: prints "breakout") |
| Debug (away mission only; added by `away_ui_build` when the away-team screen is set up) | **Toggle Polys OFF** (`awayteam_toggle_polys_on`), **Toggle Objs OFF** (`awayteam_toggle_objs_on`), **Toggle Bitmaps OFF** (`awayteam_toggle_bitmaps_on`) |

The three away-mission toggles set `g_away_polys_on/fcc8/fccc`. When on, `awayteam_draw_regions` draws the walk-region polygons, `awayteam_draw_object_boxes` the object rectangles, and `awayteam_draw_object_origins` the object bitmaps (for example `awayteam_draw_path` draws each planned path as lines in palette colour 0xA0).

"Load World" and "Load Screen" only load data. They do not switch mode, so the mono menu is not a scene skipper by itself.

### MonoPrint: the trace channel

`mono_print(fmt, …)` is the game's `printf` to the mono page ("MonoPrint"). It does nothing unless `0x1896ac` is non-zero [dec]. Calls to it remain throughout the VM and are the best map of what a script does. The strings are in `build/re/strings.txt`. The VM ones are:
- `Executing: %s ... x%d ...`, then the context dump `action %d / CTX: my %lx / other %x / who %x / x,y %hd,%hd` (`object_perform_action`).
- One line per result: `> Command result: order %d %d`, `> Screen result`, `> General result`, `> Misc result: type is %d, index %d`, `> Beam down result`, `> Trigger result`, `> Comm result`, `> Conversation result`, `> Choice result`, followed by `Stop Here` when the stop byte is set.
- `ERROR: Synchronization lost` for a bad result slot, `Cannot find target object %x`, `Cannot find transition object %x`, `Unknown event type %d`, `Talk string empty for object %lx`, `Show KyleG or SteveT NOW` (on an unknown GENERAL action).
- `Oh fuck! Encounter react type not implemented`, `Computer Show not supported yet`, `Beam Single not supported yet`.

### Fatal errors

`sttng_fatal_error(code, message)` is the single fatal exit. It prints `FATAL ERROR IN FILE %s LINE %d` plus a message and quits through the mono windows. Messages worth knowing when a patched script misbehaves: "Couldn't find screen data", "No screen", "Cannot load screen data", "No src region found", "Didn't find region", "Cannot find entrance", "Bad slot position in screen info".

## 6. Getting to a particular scene in the original

There is no switch or key that skips to a scene ([cheats.md](cheats.md) lists the cheats there are). These routes work with the shipped binary:

1. **Write a save game** with `tools/afu_save.py` (observed working in the original under DOSBox Staging, world 4 screen 1):
   - `scene SAVEGAME.0 OUT --world W --screen S --entrance E` sets world/screen/entrance (`0x10101010`). `--team` (experimental) also puts the crew-table team (`0x16119c`) in `crew_away` and the kit in `inventory_away`. **That hangs the original on a black screen** (observed, `dosbox-automation`): the away crew also need per-member object diffs (screen, position, … in the `0x02020202` section), which the tool doesn't write. Without `--team` the scene loads with an empty away panel.
   - `beam ...` sets only the mission_* fields. `all SAVEGAME.0 OUTDIR` writes one `wWW_sSS.sav` per screen (78 saves).
   - **New Game ignores the world fields**: the bridge starts regardless, and a `beam` save still showed "NO BEAMDOWN LOCATIONS". Only **Load** applies them. Copy a `.sav` to `SAVEGAME.1`–`.9` of a game copy, then Esc → LOAD → "Save Game n" (admin menu; LOAD is at about (210,264), the slots are rows at y = 68, 89, … 236).
   - Flags and object diffs stay as in the template (a fresh game), so late scenes start with early-game story state. Only world 4 screen 1 has been loaded in the original. The other 77 saves re-parse with the reader but have not been run.
2. **Play to the transporter.** Any story step that sets BEAMDOWN fills the world/screen/entrance; the transporter room's energize then enters the screen (`main_loop`). [story-flow.md](story-flow.md) lists which result sets which destination.
3. **Drive it with `tools/src/dos_load_save.py`** (dosbox-automation): it starts a program, loads a save game and photographs the scene.
4. **Use the debug-menu patch** (§5) on a machine with a Hercules/MDA monitor (DOSBox-X emulates one adapter at a time: `machine=hercules` replaces VGA, and the game needs VESA, so it cannot show both; a debugger view of `B0000` is untested), then Objects → Load World / Load Screen. The bridge-side menu is reachable, but selecting an item is **unverified** (see §5) and Load World / Load Screen do not switch scenes by themselves, so use route 1 (a written save) for scene skipping.

A source-level "start in mission N" patch (changing the values passed to `load_world` / `load_screen` at the beam-down step of `main_loop`) is possible, but I have not written or tested one.

## 7. Keyboard input and key combinations (audit)

Tags: [dec] decompiled, [asm] disassembly, [inf] inferred. Addresses are VAs in `STTNG.OVL`.

**There is no keyboard shortcut that switches between the debug UI and the game.** The only entry is both mouse buttons held (`mouse_poll` 0x27bff, `g_mouse_buttons == 3` and `g_mono_menu_in == 0`, calls `mono_menu_modal_loop`) [dec]. The way back is clicking `[RETURN]` on the mono menu bar, or a key press under the condition in §5. The game sets no INT 9 handler. The binary has no use of `Alt`, `Ctrl` or `Shift` for the debug UI: the shift-flag byte (BIOS 0x417) travels with every key but only Shift is tested (space combat key 0xd, Tab: `flags & 3` picks next or previous target) [dec].

**Input stack** (labelled in `tools/re/labels.txt`):
- `key_poll_raw` 0x28500 reads the BIOS ring buffer directly (head 0x41a, tail 0x41c, via `bios_kbd_access` 0x36bed). Result = `(scan<<8 | ascii) << 16 | shiftflags` [dec].
- In keypad mode (`key_enable_held` sets `g_key_polling`, on in space combat) `keypad_held_list` 0x36baf also returns the held keypad keys, scancodes 0x47.. from bitmask `g_keypad_down_mask/f0` (smooth flight). Result tag 0xfedc.
- Other code uses `key_read_struct` 0x28429, `key_to_command_code` 0x285a7 (scan<<8), or `key_read_one`; ASCII-only callers use `key_read` 0x283d0 (Esc = 0x1b, Backspace = 8, Space = 0x20, see [ui.md](ui.md)).
- Every key read by `key_read_one`/`key_read_last` is also passed to `cheat_word_matcher` 0x28659.

**Space combat keys** (`space_flight_keys` 0x8c86c, codes are scancode<<8) [dec + data at 0x1680f4]:
- Esc (0x100) leaves via `exit_esc_menu`; F1 (0x3b00) is the help screen `f1_help_screen`; `1`..`0` (0x200..0xb00) select camera views via `camera_cut_to` (view ids 0xc, 0, 0xc on the target, 0x12, 5, 7, 0x11, 9, 0xe).
- 16 rebindable flight commands (table 0x211404, defaults 0x1680f4, names 0x168344): Up/Down pitch, Left/Right roll, Home/PgUp yaw, `+`/`-` accel/decel (keypad), Enter stop, `/` phaser, `*` torpedo, Ins view, Del camera, Tab target (Shift reverses), End/PgDn zoom. All 74 bindable key names are at 0x16821c.

**Hidden typed cheat, "makeitso"**: in a battle it gives torpedoes, repairs and more. It is described in [cheats.md](cheats.md), with the other cheats.

## 7. Boot stages and where the VM state lives

Observed from a plain start of the original in dosbox-automation with `tools/re/dosbox_stage.py --state` (times from launch of `STTNG`, so they include the DOS4GW load and are only approximate; the 16 MB guest RAM is polled through the memory API).

| Stage | Code [dec] | What RAM shows [obs] | Time |
|---|---|---|---|
| Loading | `main` 0x13bd4 prints the banner, then `startup_init` 0x13c99: debug init, config, `STTNG.ZIP`, timer, VESA, mouse | `D:`/`C:` paths not yet built; `STTNG.ZIP` is in the DOS file table | ≈ 0–12 s |
| Spectrum HoloByte legal screen | `startup_init`: `legaleze.spr` is shown (waits ≥ 10 timer ticks of 200, Esc skips); then the engineering, space-combat and Enterprise engines are created and the VM state block `vmstate_create` 0xaaa9c | path string `D:\legaleze.spr` | ≈ 12–22 s |
| Teaser movie | `boot_sequence` 0x13c2e → `movie_play("teaser.fvf")` | `D:\teaser.fvf` (warp, Picard on the bridge, Data, galaxy: one long clip, ≈ 115 s; Esc skips) | ≈ 22–136 s |
| Title movie | `movie_play("title.fvf")` | `D:\title.fvf` (Enterprise fly-by, credits) | ≈ 136 s on |
| Intro (`shiptour.fvf`) | only `movie_mark_seen("shiptour.fvf")`: **it is flagged as already seen, not played** at boot; the tour is a bridge-menu item | no path | — |
| Bridge | `boot_sequence` → `main_loop` 0x1319a → `bridge_loop` 0x61d75; the first iteration loads the bridge world | no `.fvf` path left; the bridge was on screen at the next poll after the title ended (≈ 153 s); VM state `world` = 0x5f (95), `screen` = -1 (the VM state block exists from the legal-screen stage with all fields -1) | ≈ 153 s on |

Evidence: `D:\title.fvf` was read at physical 0x668f94 inside the FVF state struct during the title movie; the `legaleze.spr`/`teaser.fvf` rows come from the watcher output (each string appears when the stage starts and is replaced by the next one).

### Tracing execution from outside
- `python -I tools/re/dosbox_stage.py --watch 200 --state` prints a line whenever the set of recently opened game paths (`D:\xxx.fvf`/`.spr`/…, in heap RAM 0x400000–0x800000) or the VM state changes. The DOS System File Table is **not** useful: the movies are not held open.
- **Sound/voice names:** `sound_open_stream` (0x22708) copies the file name into the heap block it allocates for each sample, so `dosbox_stage.py --sounds` reports names whose count of copies in heap RAM (0x400000–0x800000) rises or falls. Observed: opening the Esc menu showed `rgcd.mac` +2 and a voice block `fe000001.vac` −2 (a line started by my earlier click on the bridge, freed afterwards). This is a *poll*, not a hook: each scan is slow while the emulator runs (gaps of 15–35 s between reports), so short lines are missed, and the sign tells you load vs free, not which script record it came from. To map a name to its script position use the name format in [conversations.md §6](conversations.md#6-voice-files) (`feGGSSII.vac`: group, speaker, ...).
- A static name table also exists: `.vac` names cannot be used as a "now playing" marker on their own: the game keeps a static table of every voice file name (0x20-byte entries in two copies in RAM) and builds the name being played on the C stack. A hook on the sound-start function would be needed to see the line id; I did not find a RAM variable that holds it. The replay history (`0x2114e8`, 6-byte `{conversation, response, speaker}` records, conversations.md §3) is the stored record of lines already said.
- **VM state block** (`vmstate_create`, 0xec bytes, `g_vmstate` 0x2115b8): the data object is paged non-contiguously by DOS4GW, so a global cannot be converted to a physical address by an offset. Instead `dosbox_stage.find_state()` finds the block by its power-on field pattern (+0x3c..0x5f and +0xc0..0xcf all -1) and caches the address (it was physical 0x67ff1c in the run described here). Fields read: `team_lead` +4, `selected_member` +8, `screen` +0x20 (-1 on the bridge), `world` +0x24 (0x5f on the bridge), beam-down `screen`/`world`/`entrance` +0x30/0x34/0x38; list heads +0x7c (inventory/stunned), +0x88 (action squares), +0xa8 (timed objects), +0xd4/+0xd8 (regions) [dec, [vm-functions.md](vm-functions.md)].
- The BSS page that holds `g_vmstate` was found by locating the stored pointer (phys 0x6535b8 held 0x102e0f1c, the state block's linear address; heap linear = physical + 0xfc61000 in that run). So other BSS globals on that page (0x211000–0x211fff, e.g. the replay history at 0x2114e8) are at physical 0x653000 + (VA & 0xfff) for that run only; the address changes between runs.
- **Injecting data:** write the state block through the same memory API (`mem_write`) at the address `find_state()` returns, for example `beam_world`/`beam_screen`/`beam_entrance` (+0x34/+0x30/+0x38) and then use the transporter, or `world`/`screen` before the next mode change. Verified for the write itself: `mem_write` of `beam_screen`=1, `beam_world`=4, `beam_entrance`=0 at physical 0x67ff4c was read back by `dosbox_stage.state()`. That the game then beams there was not tried (a no-team transporter shows "NO BEAMDOWN LOCATIONS" regardless). The lists (flags, conversations) need the object diffs described in [save-games.md](save-games.md), so for story flags the save writer (`afu_save.py`) is still the reliable way to inject.


### 7.1 Why the mouse is erratic in the debug UI, and how to leave it

Tags: [asm] disassembly, [dec] decompiled, [inf] inferred. Not yet reproduced under DOSBox.

**Mechanism.** The mouse is INT 33h in graphics coordinates (the game works in INT 33h units `>> 3`; callback `mouse_callback` 0x348fd [asm]). The debug UI keeps a separate 640x480 mouse (`mono_mouse_reset` 0x27a54: range 0..0x27f by 0..0x1df, start 0x140,0xf0) and maps it onto the 80x25 text page with **two different formulas** [asm]:
- Highlight cell (`mono_poll_ui` 0x2fc15): `col = x>>3`, `row = trunc(y / 19.9)` (the qword at 0xf30ce is 19.9; `__CHP` at 0xb6dca is a truncating `frndint`).
- Hit test and menu clicks (`mono_menu_modal_loop` 0x2c2ce): `col = x/8`, `row = y / 0x13` (19).

For 279 of the 480 y values the two rows differ by one (first at y=19, then from y~400 the highlight reads row 20 where clicks land on row 21; at y=479 highlight row 24, click row 25, which is off the 25-row page). So the inverse-video cell you see is not where a click lands, mostly in the lower half and near the menu-bar boundary. This is original-binary behaviour, not an emulation fault [inf]. Further causes, all [inf]:
- Entry needs both buttons held (`g_mouse_buttons == 3`). `mouse_wait_release` waits for release with a 500-iteration count loop (not time based), so the opening press can still be down and is then handled as a click and drop-down press in the first iterations.
- The page is only the mono text page. In DOSBox's VESA mode it is not visible unless patched with `mono-ram` and read back via `tools/re/dosbox_mono.py`, so the pointer cell cannot be seen directly.
- On exit the INT 33h range is not restored and no set-position is sent; the range matches the game's 640x480 so the game pointer resumes where the debug pointer ended.

**Leaving (restoring normal mouse).** The loop ends when `local_20` is non-zero [dec]:
1. **Click `[RETURN]`** on the menu bar: row 0 (y < 19 in 640x480 units) with `col > 0x48`, so x >= 584 (the hint is drawn at column 0x47 by `mono_draw_background`). Release the button; no drop-down must be open. This is reliable, because row 0 is the same in both formulas.
2. **A key press**, but only if `g_mono_print_window` (the focused mono window, likely MonoPrint) is non-zero and its `+0x34` field is non-zero. Not confirmed.
On exit `mouse_show` shows the game cursor and clears the hide counter, `g_mono_menu_in` returns to 0, and the game's own cursor and clicks work again.

**Driving it from the `dosbox` MCP tools.** Move the pointer to the top right (x 600..639, y 0..10 in guest 640x480 coordinates) and click once. If a drop-down is open, press and release outside it first, or click row 0 away from the menu titles.
- **Name → script record.** A `.vac` name can be looked up in the `.bst` scripts. For example, the voice block `fe000001.vac` that was in heap RAM on the bridge right after boot is conversation 8 of world 0x5f (`w05fc008`, response 26): "Captain's log supplemental. A Garidian warbird has violated the Neutral Zone in pursuit of…", i.e. the bridge's opening log entry; `fe020007.vac` is in the same conversation (line 14, speaker 2, "We cannot establish a transporter lock…"). Names built at run time (`fe%02x%04x.vac` crew-damage lines, `cm_*.vac`, `fe09…`) have no `file` field in the JSON and so are not indexed.
- **`sound-trace` (verified live).** `python -I tools/re/patch_ovl.py <STTNG.OVL> <out> sound-trace` (combinable with other patches) hooks the two sample entry points, `sound_open_stream` (play by name, 0x22708) and `sound_load_sample` (load by name, 0x21f54; **every speech bubble and conversation line loads its `.vac` here**, then `sound_play` plays it), with a 75-byte logger each, placed in the padding after the code (caves 0xe8900 and 0xe8980, ring 0xe8a00: `VLOG`, counter, 32 x 32-byte names). `dosbox_stage.py --trace` finds the ring by its magic and prints every new name with its sequence number. The first version hooked only 0x22708 and logged nothing during dialogue: that is how the 0x21f54 path was found. Run on the bridge, with the movies skipped by Esc (times from the watcher start):

  | # | Time | Name | Script record  | What happened |
  |---|---|---|---|---|
  | 1–7 | boot | `beep14.mac softbop.mac beep11.mac beep7.mac tactical.mac level21.mac beep1.mac` | UI effects | preloaded by startup |
  | 8 | 15.9 s, as the bridge appeared | `fe000001.vac` | conv 0x5f/8, response 26: "Captain's log supplemental. A Garidian warbird has violated the Neutral Zone…" | opening log entry |
  | 9 | 51.2 s | `fe000125.vac` | conv 0x5f/24 line 0 (also 0x5f/31): "Mr. Data, do you have any suggestions?" | clicked Data; VM state `selected_member` = 0 |
  | 10 | 53.9 s | `fe020002.vac` | conv 0x5f/24 line 0, speaker 2: "As long as the Warbird maintains a tractor beam on the scout ship, we cannot beam its crew…" | Data's reply |
  | 11 | 64.7 s | `fe04000d.vac` | conv 0x5f/8, 0x5f/20, 0x5f/23, 0x5f/24: "We will have to drop our shields to use the transporter." | speaker 4 |
  | 12 | 75.3 s | `fe000009.vac` | conv 0x5f/8 (also 20, 23, …): "I'm not willing to take that risk." | the reply I picked |

  So the bridge opening is the 0x5f conversation group 8/20/23/24/31, and the live position in a conversation is the last name in the ring (`fe<speaker><group-ish>…`, see conversations.md §6) looked up in the scripts. A name can match several conversations (the same line is reused); the sequence of names disambiguates.
- **Injection result.** `mem_write` into the state block lands (read back: `selected_member` 0 → 1, beam fields set). A `selected_member` write showed no visible change on the bridge. **Beam-down injection is verified with a control** (start-beam build, transporter room, `screen`=1, beam fields −1): clicking the lower-left scan icon with the fields untouched leaves the panel on "NO BEAMDOWN LOCATIONS"; after writing `beam_screen`=1, `beam_world`=4, `beam_entrance`=0 (state+0x30, 12 bytes) the same click replaces the message with the ship schematic. So the game reads these fields live and injected values take effect. Story flags and conversation states live in object lists (see save-games.md), not in this block, so use `afu_save.py` for those.
