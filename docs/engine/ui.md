# The UI: screen layout, cursors, and which sprite goes where

This page lists the interface art of the original and where the code uses it. The window toolkit itself (events, frames, bubbles, choice lists, menus) is in [ui-windows.md](ui-windows.md); this page is the catalogue of **layouts and assets**. Sound is in [sound.md](sound.md). Away-mission movement is in [away-mission.md](away-mission.md).

Evidence tags: [asm] [dec] [data] [inf] as in the [README](README.md#how-each-claim-is-known). Coordinates are for the 640×480 screen. Hex rectangles in the code are `(x1,y1)-(x2,y2)`, inclusive; I give them in decimal.

## 0. Resource kinds

| Ext. | Content | How the code opens it |
|---|---|---|
| `.spr` | Sprite sheet with animations (actors, doors, icons, overlays) | `sprite_*` (`Sprite::~Sprite` etc.) |
| `.mrg` | Numbered **frame bundle** (button states, panel pictures, frames) | `MrgFile::MrgFile(buf, "x.mrg")` then `MrgFile::entry(mrg, n)` returns frame n |
| `.dat` | Raw tables: `cursor.dat`, `waitcurs.dat` | `resmgr_load` |
| `.map` | Text tables: `icon.map`, `movie.map`, `phaser.map` | parsed at startup |
| `.ast` | Astrogation panels (`astropnl.ast`, `compupnl.ast`, `sector.ast`) | `astro_*`, `computer_*` |
| `.lbm` / `.3dv` | Space-combat textures and models | [space-combat.md](space-combat.md) |

Game resources are looked up in the archive `sttng.zip` first, then on disk (`resmgr`, `lib\resmgr.cpp`) [dec]; `SPRITE.LST` is the name table of all sprites (`sprite_load_names`).

## 1. Screen modes

| Mode | Backdrop | Window code |
|---|---|---|
| Title | `brdgtitl.spr`, then movies `teaser.fvf`, `title.fvf`, `shiptour.fvf` | `shiploop` |
| Bridge | `BRIDGE.IMG` plus crew sprites | `bridge_toggle_viewscreen` … |
| Transporter room | `TRANSP.MRG` frames | `transporter_room_loop` |
| Astrogation / computer | `astropnl.ast`, `compupnl.ast`, `ASTRO.MRG` | `astro_*`, `computer_*` |
| Engineering | `eng01b.mrg` | `mech_build_controls` |
| Away mission | Screen backdrop + `awayteam.mrg` panel | `away_mission_loop` |
| Space combat | 3D view + `space.mrg` panel | `space_*` |
| Holodeck | `sensor.mrg` | `holodeck_run` |

## 2. Cursors

Two files hold every game cursor; the engine's plain **arrow** is drawn by the engine itself and is not in either file.

| File | Frames | Size | Use |
|---|---|---|---|
| `cursor.dat` | 12, each `0x357` bytes packed → `0x6a6` bytes unpacked (`image_to_masked_words`) | 37 × 23, 16 bpp | Away-mission mouse cursors |
| `waitcurs.dat` | 15, each `0x404` bytes packed → `0x800` unpacked | 32 × 32, hot spot (16,16) | The "busy" cursor |

Loaded by `awaycurs_load_cursors`. The cursor frame is chosen by `awaycurs_select_cursor(kind, hot)`: the frame is `slot` or `slot + 1` when `hot` is non-zero ("something is under the pointer"):

| kind (mode) | Slot | Meaning |
|---|---|---|
| 0 = LOOK | 0 / 1 | Look (eye) |
| 3 = USE | 2 / 3 | Use (hand). If an item is held, this is skipped and the item stays as the cursor ([§7](#7-the-item-cursor)) |
| 2 = TALK | 4 / 5 | Talk |
| 1 = WALK | 6 / 7 | Walk; the hot frame shows when the pointer is over a walkable region ([away-mission.md §5](away-mission.md#5-the-cursor-and-the-modes)) |
| 8–11 | 8–11 | **Exit arrows**, used when the hovered object is a transition square: the frame is `8 + direction`, where the direction is a byte of the exit object (the top byte of the word at memory `+0x2e`; `unknown_21` of the object header, see [world-database.md](world-database.md#objects)) |
| −1 | | Restore the engine arrow |

`kind` outside those values returns without changing the cursor. When the cursor is over the bottom panel (y ≥ 400), the engine arrow is used.

**Cursor stack.** `awaycurs_cursor_stack(1)` pushes the current cursor (up to 20; deeper aborts with "Internal Error"), `awaycurs_cursor_stack(0)` pops it. The window code pushes a cursor when a menu or window grabs the pointer and pops it afterwards, so a window can show the arrow and the previous cursor returns on close.

**Busy cursor.** `awaycurs_idle_cursor_timer(op)` [dec]: op 0 stops it and restores the previous cursor; op 1 arms it with a deadline `now + 100`; op 2 (called each frame) shows the first wait frame once the deadline passes, then advances to the next of the 15 frames **at most once every 100 clock units**. That is about 0.34 s a frame (the clock is 0x123 units per second).

## 3. The four modes

The away-mission verb is a **mode**, held in `g_away_verb`. There is no verb bar; the mode buttons in the panel set it, the keys set it, and the right mouse button cycles it.

| Mode value | Key | Verb | Cursor slot | Status prefix (`0x1597d4`) |
|---|---|---|---|---|
| 0 | `L` | Look | 0 | "Look at" |
| 1 | `W` | Walk | 6 | "Walk to" |
| 2 | `T` | Talk | 4 | "Talk to" |
| 3 | `U` | Use | 2 | "Use" |

(The key codes `0x4c 0x57 0x54 0x55` are the upper-case letters; the handler `awayteam_key` tests those values [dec], and I assume they come from the keyboard as ASCII.) Other keys in that handler: **Backspace** (8) replays the last three voice lines (`converse_replay_last_voices`); **Esc** (0x1b) opens the admin menu (`awayteam_open_admin_menu`); **Space** (0x20) calls `awayteam_current_person_set(1)`, which changes the selected crew member [dec, purpose inferred from the name `awayteam`/portrait refresh].

**Right mouse button (event 0x0b)** cycles the mode in this order [dec]:

```
Look → Use → Walk → Talk → Look            (Walk is skipped, going straight to Talk, if state+0x5c is set)
```

State `+0x5c` is also what greys the Walk button (frame 0x15 of `awayteam.mrg`, `awayteam_enable_walk(0)`): a screen can forbid walking.
Changing the mode with a key or a button drops any held item (`awayteam_key`, `awayteam_verb_click`).

## 4. The away-mission panel

The picture area is y 0–399. The panel is the bottom 80 pixels, drawn from `awayteam.mrg` frame 0 at (0,400). Hit windows are children of the screen window (`awayteam_create_hud_windows`) [dec]:

| Control | Rect | `awayteam.mrg` frames | Handler | Note |
|---|---|---|---|---|
| Admin button | (0,421)–(45,479) | 1 / 2 / 1 | `awayteam_open_admin_menu` | Opens the admin menu ([§9](#9-the-admin-menu)) |
| Portrait (the acting crew member) | (50,426)–(98,477) | portrait sprite | `awayteam_next_person` | A click makes the next member of the team the acting one |
| LOOK button | (108,424)–(147,450) | 13 / 14 (selected) | `awayteam_verb_click` | mode 0 |
| TALK button | (108,451)–(147,476) | 17 / 18 | | mode 2 |
| USE button | (148,424)–(188,450) | 19 / 20 | | mode 3 |
| WALK button | (148,451)–(188,476) | 15 / 16, 21 when disabled | | mode 1 |
| Combadge | (191,427)–(231,474) | | `awayteam_contact_ship` | [§6](#6-the-combadge) |
| Inventory slots 0–2 | (242,427)–(293,474), (296,427)–(347,474), (350,427)–(401,474) | 12 = selected frame | `awayteam_inventory_click`, `awayteam_draw_inventory_slot`, `awayteam_inventory_hover` | 52×48 each; the icon is the object's own sprite, centred, top + 1 |
| Scroll left | (413,427)–(437,475) | 9 / 10 / 11 | `awayteam_inventory_scroll_up` | scrolls one item left; plays the `sound_get_volume` click sound |
| Scroll right | (438,427)–(462,475) | 6 / 7 / 8 | `awayteam_inventory_scroll_down` | |
| Inventory slots 3–5 | (474,427)–(525,474), (528,427)–(579,474), (582,427)–(633,474) | | | |
| Status line | (0,402)–(409,418) | | `awayteam_draw_status_line` | One line of text; `g_away_status_buffer` |
| Phaser power | (410,401)–(639,420) | 22 | `awayteam_phaser_slide` | Only while the phaser (0x7003) is in the inventory; see [§5](#5-the-phaser-power-control) |

Six items show at once (`g_away_first_item` is the scroll index); an item is a record `{object id, ?, sprite}` of 12 bytes (`g_away_items`). Left/right frames use the three-state button pattern the toolkit uses everywhere: the code passes the frame numbers in the order *normal, hover, pressed*, building the chain from the last to the first, so `9,10,11` is left-arrow normal/hover/pressed and `6,7,8` right-arrow.

The status line text is built by `Object::describe_use(a, b)` as `"%s %s %s %s"` = *verb*, *name of a*, *"on"*, *name of b* when an item is held, otherwise *verb* + *object name* (`obj+0x48`) [dec].

## 5. The phaser power control

When the phaser (0x7003) is in the away inventory, a power window (410,401)–(639,420) is created (`awayteam_inventory_add`) with a child at (2,2)–(18,21) that draws `awayteam.mrg` frame 22 (the gauge fill). It has handlers for mouse down, move and drag: the position along the bar sets the phaser setting 0–15. The setting is saved as global tag 5 and maps to four levels (< 4 stun, < 8 low, < 12 medium, else high) [dec `awayteam_phaser_slide`; see [save-games.md](save-games.md)].

## 6. The combadge

Clicking the combadge button (`awayteam_contact_ship`) only works when `g_away_can_call_ship` is set. It plays `combadge.rac`, then opens a Yes/No **choice window** (`QuestionWindow::QuestionWindow`, 320×200 anchor) with the text "Do you wish to contact the ship?". Choosing Yes runs the **USE list of object 0x7002** with the selected crew member as `who` (`object_perform_action(0x7002, USE, …)`). That is how scripts give the ship a hail from an away mission.

## 7. The item cursor

When the player clicks an inventory slot while in Use mode, the cursor becomes **the item's own inventory sprite**. `awaycurs_install_cursor(sprite, object_id)` [dec]:
1. Frees the previous custom cursor and any inventory slot that pointed at it.
2. Stores the object id in `g_away_locked_cursor`, the **held item** (−1 means none).
3. For `sprite == 0` it restores the engine arrow.
4. Otherwise it needs a sprite of at least 5×5 (it calls `Sprite::step_script` to load it if not) and allocates a w×h×2 byte buffer ("cursor image"). The hot spot is read from the sprite's own hot-spot pair (`Sprite::get_hot_spot` = sprite + 0x64); a zero means the centre, `w/2`, `h/2`.
5. It copies the sprite's image (`+0x58`) into the buffer with `image_unpack` and `image_to_masked_words`, and makes it the current cursor.

While an item is held:
- `awaycurs_select_cursor` leaves the cursor alone for Use mode (the item picture stays), and the status line reads "Use *item* on *object*".
- Clicking an object runs USE with `other` = the item ([script-vm.md §1](script-vm.md#1-actions-and-the-context)).
- Clicking the same item again, pressing the mode keys, or entering Look/Talk/Walk drops it (`awaycurs_install_cursor(0, −1)`).
- Clicking the tricorder (0x7001) in the inventory while **no** item is held and the mode is **Look** opens the tricorder window straight away (`awayteam_inventory_click` → `tricord_run(world, 0x8000)`, [§8](#8-item-and-tricorder-use)). In other modes it is picked up like any item.

## 8. Item and tricorder use

Item ids 0x7000–0x7004 are special in `object_perform_action` ([away-mission.md §3](away-mission.md#3-phaser-fire-in-an-away-mission)): 0x7000 medical tricorder, 0x7001 tricorder, 0x7002 combadge, 0x7003 phaser, 0x7004 med kit.

**The tricorder window** (`tricord_create_controls`, built from `tricord.mrg` and `tricord.spr`) is a full-screen scanner with these controls [dec]:

| Control | Rect | `tricord.mrg` frames |
|---|---|---|
| Button A (`tricord_page_up`) | (48,118)–(74,156) | 2 / 3 / 4 |
| Button B (`tricord_page_down`) | (48,192)–(74,230) | 5 / 6 / 7 |
| Button C (`tricord_log_prev`) | (179,325)–(216,352) | 8 / 9 / 10 |
| Button D (`tricord_log_next`) | (259,325)–(296,352) | 11 / 12 / 13 |
| Exit (`tricord_result_close`) | (256,435)–(376,476) | 14 / 15 |
| Readout windows | (49,298)–(72,361), (50,165)–(70,182), (50,260)–(70,277), (226,329)–(246,346), (334,329)–(354,346) | text/gauges |
| Scan display | (121,97)–(343,287) | the scanned picture |

The readings come from the object's tricorder data ([astro-and-computer.md](astro-and-computer.md#compstat-and-the-save-games-compstat-block)); the sound is `tricordr.rac` (played when `ctx.other` is 0x7001, from the condition evaluator and from the away screen, `awayteam_handle_action_event`). I did not trace which button is which scan.

## 9. The admin menu

`adminmnu_run` builds it from `adminmnu.mrg` (frames 2–0x1c) and `adminmnu.spr`. It is a full-screen panel with these hit windows [dec, rects only; the handlers are `adminmnu_cycle_difficulty`, `adminmnu_resume`, `adminmnu_draw_panel`, `adminmnu_toggle_text`, `adminmnu_draw_lights`]:

| Rect | What |
|---|---|
| (45,253)–(147,271) | LOAD |
| (271,254)–(372,271) | SAVE |
| (45,284)–(146,301) | NEW |
| (273,284)–(374,301) | QUIT |
| (34,321)–(176,363) | SOUND LEVELS |
| (34,369)–(176,411) | TEXT (subtitles) |
| (184,322)–(384,365) | DIFFICULTY |
| (264,430)–(384,471) | RESUME |
| (166,268)–(257,285) | CANCEL |
| (62,40)–(358,245) | the saved games |
| (216,21)–(376,37) | the title |

It saves, loads, quits and changes the settings (difficulty = `Advice` in the ini; sound, music, voices, movie switches; the `Dialogs` subtitle switch), and shows the version and credits.

## 10. Talking heads and the speech bubble

[ui-windows.md §1](ui-windows.md#1-the-speech-bubble) describes the bubble, with its `dialog.mrg` 9-slice frame. The portrait inside it comes from `icon.map` (`newwins_icon_map`): lines of `<object id in hex> <sprite file> # comment`, 194 entries. The object id is `WWSSNN` (world, screen, number) or a crew id (`000000` = Picard … `000008`); `newwins_icon_file(id)` returns the file name, or **`deficon.spr`** (the default head) when the id is not listed [dec]. Examples: `smhdpcrd.spr` Picard, `smhdrikr.spr`, `smhddata.spr`, `smhdtroi.spr`, `smhdworf.spr`, `smhdbevy.spr` Crusher, `smhdgeor.spr` La Forge, `smhdmale.spr` (Carlstrom), `smhdfeml.spr` (Butler), `smhdchod.spr` (a Chodak), then `w3sh*.spr` (Morassia), `w4sh*.spr` (Mertens), `w5sh*.spr` (Frigis), `w6shgpic.spr` (the green Picard in the finale). `icardemb.spr`, `icardhed.spr` and `ichodemb.spr` are further icon sprites stored next to it.

## 11. Bridge UI

| Control / picture | Asset | Code |
|---|---|---|
| Panel button states | `sensor.mrg` frames 0–3 and `transp.mrg` | `bridge_toggle_viewscreen` |
| Advice button (hint) | `advice.spr`, frames from resource `g_bridge_transporter_resources`: 0, 1, 2, 3, 4, 5, 0x12, 0x13 | `bridge_create_controls`, handlers `bridge_admin_pressed`, `bridge_course_scroll_up`, `bridge_course_scroll_down` |
| Viewscreen | `viewscr.spr` (open), `viewscan.spr` (scan overlay), `vwwarped.spr` (warp), `vwspace.spr` | `bridge_toggle_viewscreen`, `flight_warp_out` |
| Turbolift doors | `brdgdoor.spr`, `brdgldor.spr`; `dooropen.rac`, `doorclos.mac` | `bridge_loop`, `bridge_room_empty` |
| Seated crew | `brdgpica.spr`, `brdgrikr.spr`, `brdgdata.spr`, `brdgtroi.spr`, `brdgworf.spr` | `bridge_create_crew_sprites` |
| Beam-in / beam-out effect | `teffect.spr`, `chodbeam.spr`; `beamin.rac`, `beamout.rac` | `energize_run_sprite_effect` |
| Ambience | `bridgamb.rac` | `bridge_loop`, `transporter_room_loop` |

**Bridge hotspot table** [data, `flat.bin` VA 0x160a94, 11 records of 0x24 bytes, read by `bridge_create_controls`: `{char* name; object id; x; y; w; h; action code; 0; priority}`]. The crew rows hold the object whose USE list runs the talk (`0x5f05xx`); the others open a screen. Found by scanning `flat.bin` for 11 stride-0x24 records with valid rectangles; the names are the strings the records point at.

| # | Name | Rect (x, y, w, h) | Object | Code |
|---|---|---|---|---|
| 0 | Conf. Lounge | 0, 70, 50, 140 | | 48 |
| 1 | Turbolift | 568, 56, 72, 119 | | 49 |
| 2 | Comms | 231, 141, 64, 50 | | 2 |
| 3 | Tactical | 315, 141, 117, 50 | | 7 |
| 4 | Astrogation | 165, 212, 195, 34 | | 4 |
| 5 | Computer | 424, 212, 191, 34 | | 5 |
| 6 | Talk to Riker | 90, 100, 98, 68 | 0x5f0500 | 51 |
| 7 | Talk to Troi | 368, 181, 25, 30 | 0x5f0502 | 52 |
| 8 | Talk to Data | 433, 145, 48, 57 | 0x5f0501 | 54 |
| 9 | Talk to Worf | 332, 98, 60, 35 | 0x5f0504 | 53 |
| 10 | Replay Conv | 58, 423, 52, 48 | | 50 |

Bridge panel controls built by the same function (rects as x0,y0,x1,y1): transporter button (3,421)-(48,479) from `transp.mrg` frames 0x12/0x13; sensor button (484,426)-(604,467) from `sensor.mrg` frames 2/3; two small buttons (117,426)-(164,449) and (117,450)-(164,473) from `transp.mrg` 0-5; three bars (171,423)-(465,438), (171,443)-(465,458), (171,463)-(465,478); a strip (3,387)-(466,416). `bridge.rm` is the full 640x480 backdrop; the bridge's world is 0x5f **screen 3** (the 255 objects `o_5f03xx` are script holders with x = -1; the intro log `fe000001.vac` fires from them on the first trigger tick).

The transporter room: `trnsdoor.spr`, `tdoor.spr` (door), `tmaps.spr` (target map, anim = beam world), `beamhori.spr` and `beamvert.spr` (cross-hairs), `tranblip.spr` (locked blip), `transp.mrg` (everything else); controls in [transporter.md](transporter.md). The hail menu and viewscreen are in [ui-windows.md](ui-windows.md#hail-menu-bridge).

## 12. Astrogation, engineering, space

- Astrogation: `astro.mrg` (frames), `engine.spr` (the engine-room gauge sprites), `bstars.mrg` (star backdrops), `astropnl.ast`, `sector.ast`, `compupnl.ast` (panel layouts), `astro.rac` and `compute.rac` (ambience); see [astro-and-computer.md](astro-and-computer.md).
- Engineering: `eng01b.mrg` plus `engamb.rac`; see [engineering.md](engineering.md).
- Space combat: `space.mrg` (the HUD frames, `spcutil_load_bitmaps`), `exit.mrg` (the exit/menu panel, `exit_load_art`), `final.spr` (help screens, `help_draw_screen`), `__SHIELD.SPR`, `__PHASER.SPR`, `__PHOTON.SPR`, `__BOOM.SPR`, `1_BOOM.SPR`…`3_BOOM.SPR` (hit and explosion sprites, `fx_load_explosions`), with the textures `boom.lbm`, `shield.lbm`, `phaser1.lbm`, `photon.lbm`; see [space-combat.md](space-combat.md).

## 13. Asset-to-code index

Every named file in the binary and the function that opens it (found by following the string references; `—` marks names with no direct reference):

| File | Used by |
|---|---|
| `adminmnu.mrg`, `adminmnu.spr` | `adminmnu_run` |
| `advice.spr` | `bridge_create_controls` |
| `astro.mrg`, `engine.spr` | `astro_open_resources` |
| `astro.rac`, `astropnl.ast` | `astro_run` |
| `awayteam.mrg` | `away_mission_loop`, `awayteam_create_hud_windows`, `awayteam_draw_inventory_slot` |
| `beamhori.spr`, `beamvert.spr`, `tmaps.spr`, `tranblip.spr` | `transprm_toggle_map` |
| `brdgdoor.spr`, `brdgldor.spr` | `bridge_loop` |
| `brdgtitl.spr` | `main_loop` |
| `brdgworf.spr` (and the other four crew sprites) | `bridge_create_crew_sprites` |
| `bstars.mrg` | `astromap_build_system_images` |
| `compupnl.ast` | `Computer::run_screen` |
| `cursor.dat`, `waitcurs.dat` | `awaycurs_load_cursors` |
| `deficon.spr` | `newwins_icon_file`, `awayteam_screen_drag` |
| `dialog.mrg`, `icon.map` | `newwins_icon_map` |
| `eng01b.mrg` | `mech_build_controls` |
| `exit.mrg` | `exit_load_art` |
| `final.spr` | `help_draw_screen` |
| `legaleze.spr` | `startup_init` |
| `movie.map` | `movie_table_load` |
| `phaser.anm` | `PhaserBeam::load_impact_images` |
| `phaser.map` | `loader_load_phaser_map` (PhaserData STUN/KILL tables for `p_*.bst`) |
| `sector.ast` | `astro_sector_name` |
| `sensor.mrg` | `bridge_loop`, `holodeck_run` |
| `space.mrg` | `spcutil_load_bitmaps` |
| `tdoor.spr`, `trnsdoor.spr` | `transprm_build_room_controls` |
| `teffect.spr` | `energize_run_sprite_effect` |
| `transp.mrg` | `bridge_loop`, `transporter_room_loop`, `transprm_redraw_destination_slots`, `transprm_animate_sliders` |
| `tricord.mrg`, `tricord.spr` | `tricord_run`, `tricord_create_controls` |
| `viewscan.spr`, `viewscr.spr`, `vwwarped.spr` | `bridge_toggle_viewscreen`, `bridge_viewscreen_session`, `flight_warp_out` |
| `w_03da000.dat` | `screen_load_world_tables` (advice data) |
| `trigger.dat` | `trigger_load_dat` |
| `__BOOM.SPR`…, `__SHIELD.SPR`, `__PHASER.SPR`, `__PHOTON.SPR` | `fx_load_explosions`, `geoload_create_combat_ship` |
| `STANDARD.PAL` | palette for the 3D and astro screens (`lib3d`, `astro`) |

## Ship-loop mode dispatch (bridge hotspot codes) [dec `rest.c` ~1540–1700, caller of `bridge_loop`]

The hotspot's action code (bridge table at 0x160a94, ui.md §11) is stored in the state block (+0x20) and selects the next mode:

| Code | Mode | Routine |
|---|---|---|
| 0 | the bridge itself | `bridge_loop` (bridge loop) |
| 1 | transporter room | `transporter_room_loop`; result 0xb = beam down (loads the beam-down world/screen, places the team, `away_mission_loop`) |
| 2 | Comms: viewscreen session | `bridge_viewscreen_session(1,0)` → `viewscr_run_transmission` (viewscr.rm + `viewscan.spr`; hail target shown, then talk string) |
| 4 | Astrogation | `astro_run` |
| 5 | Computer | `Computer::run_screen` |
| 7 | Tactical | `space_run_combat`, then `mech_check_game_over`, `units_control_audio` |
| 9 | Engineering | `mech_engineering_frame`, then `mech_check_game_over`, `units_control_audio` |
| 10 | Holodeck | `holodeck_run` |
| 0xfe | game over | `cpputils_run_ending` |
| 0xff / 0xff00 | quit / return to the away mission | `away_mission_loop` |

Codes 48–54 stay on the bridge (`bridge_room_empty`, [bridge.cpp](../../src/bridge/bridge.cpp)) [dec]:

| Code | Place | What happens |
|---|---|---|
| 48 | Conference lounge | The door opens, and a list shows who is in room 4 of the Enterprise; with nobody there: "The room is empty." The one chosen talks. |
| 49 | Turbolift | The door opens, and the menu of the ship's rooms appears. |
| 50 | Replay | `advice.mac`, then the list of earlier conversations (`bridge_previous_conversation`). |
| 51–54 | Riker, Troi, Worf, Data | The object of the place (0x5f0500 and so on) talks. |



### Comms viewscreen session (`bridge_viewscreen_session`, `viewscr_run_transmission`) [dec]
`bridge_viewscreen_session(mode, target)` runs the viewscreen scene: it loads `viewscr.rm`, the `viewscan.spr` overlay and sets the speech-window rectangle `0x01b80140` (`ram 0x102f18`). Mode 0 (`viewscr_hail`, `0x6372c`) is a hail that the player starts at the Comms hotspot: the chosen contact says its own `talk` text. Mode 1 (`viewscr_run_transmission`, `0x635fb`) is a waiting hail from a script: it shows the target's sprite (`viewscr_pick_sprite`), then builds the conversation object name `"%d %d %d"` from `0x5f` and the two u16 halves of `g_pending_hail` (0x21157c: the object, then conversation and situation at 0x211580), looks it up with `object_find`, and calls `talk_dispatch_line(0x5f, obj)` to start the conversation with the bridge speaker. When it returns, the screen palette is restored; if the selected contact word is not `-1` the return value is 1 (kind 9) or 7 with `g_viewscr_trigger_arg` set (kinds 10, 11, 0x10), which sends the ship loop to the bridge or to tactical.


### Bridge hotspot codes 0x30-0x36 (`rest.c` ~47585) [dec]
- `0x30` Conference Lounge: `dooropen.rac`, door sprite anim 1, a text window "The room is empty." (`bridge_choose_occupant`) unless an occupant object (`g_hail_target`) exists, in which case a USE (kind 6) runs on it; door sprite anim 3, `doorclos.mac`.
- `0x31` Turbolift: `dooropen.rac`, door anim, menu {Transporter, Engineering, Holodeck} at (0x1bf, 0x55).
- `0x32` Replay Conv: `advice.mac` plays and `bridge_previous_conversation` opens a menu "Previous conversation", "Conversation 1".. built from the list at `g_replay_list` (the conversation history); the chosen entry is turned into a transcript window by `converse_replay_text`. With an empty history the text "No records" is shown.
- `0x33`-`0x36` Talk to Riker/Troi/Worf/Data: a USE (kind 6) on the crew object from the hotspot record, with the ship-loop owner set to `0x5f`.

## Conf. Lounge occupant case [dec]
Bridge code 0x30 (`rest.c` ~47590): `dooropen.rac`, open door anim, then `bridge_choose_occupant(0x5f, 4, 0x30, "The room is empty.", 10, 100, 0, 0xfe, 0, 0xa4)` (a message/choice window). If it returns 0x30 *and* `object_find(g_hail_target)` finds an object, the original talks to it: `g_vmstate+0x24 = 0x5f`, `+8 = 0`, `+0x10 = object_find(0)` (the player/first officer), then `object_perform_action(obj, 6, 0, -1, -1, -1)` (action 6 on the occupant - the same action id the VM's TALK uses). Then close-door anim and `doorclos.mac`, returns -2. `g_hail_target` is the object picked by the bridge choice code at ~47531 (`g_hail_target = iVar3` from the crew/occupant menu) and by Comms contacts (~48324).
