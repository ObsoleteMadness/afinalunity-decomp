# The UI: screen layout, cursors, and which sprite goes where

This page lists the interface art of the original and where the code uses it. The window toolkit itself (events, frames, bubbles, choice lists, menus) is in [ui-windows.md](ui-windows.md); this page is the catalogue of **layouts and assets**. Sound is in [sound.md](sound.md). Away-mission movement is in [away-mission.md](away-mission.md).

Evidence tags: [asm] [dec] [data] [inf] as in the [README](README.md#how-each-claim-is-known). Coordinates are for the 640×480 screen. Hex rectangles in the code are `(x1,y1)-(x2,y2)`, inclusive; I give them in decimal.

## 0. Resource kinds

| Ext. | Content | How the code opens it |
|---|---|---|
| `.spr` | Sprite sheet with animations (actors, doors, icons, overlays) | `sprite_*` (`sprite_0240f2` etc.) |
| `.mrg` | Numbered **frame bundle** (button states, panel pictures, frames) | `resmgr_021aa9(buf, "x.mrg")` then `resmgr_021b52(mrg, n)` returns frame n |
| `.dat` | Raw tables: `cursor.dat`, `waitcurs.dat` | `resmgr_02160c` |
| `.map` | Text tables: `icon.map`, `movie.map`, `phaser.map` | parsed at startup |
| `.ast` | Astrogation panels (`astropnl.ast`, `compupnl.ast`, `sector.ast`) | `astro_*`, `computer_*` |
| `.lbm` / `.3dv` | Space-combat textures and models | [space-combat.md](space-combat.md) |

Game resources are looked up in the archive `sttng.zip` first, then on disk (`resmgr`, `lib\resmgr.cpp`) [dec]; `SPRITE.LST` is the name table of all sprites (`sprite_023bcc`).

## 1. Screen modes

| Mode | Backdrop | Window code |
|---|---|---|
| Title | `brdgtitl.spr`, then movies `teaser.fvf`, `title.fvf`, `shiptour.fvf` | `shiploop` |
| Bridge | `BRIDGE.IMG` plus crew sprites | `bridge_05f5b1` … |
| Transporter room | `TRANSP.MRG` frames | `transprm_0696db` |
| Astrogation / computer | `astropnl.ast`, `compupnl.ast`, `ASTRO.MRG` | `astro_*`, `computer_*` |
| Engineering | `eng01b.mrg` | `mech_06bc86` |
| Away mission | Screen backdrop + `awayteam.mrg` panel | `awayteam_03bcf1` |
| Space combat | 3D view + `space.mrg` panel | `space_*` |
| Holodeck | `sensor.mrg` | `holodeck_064d14` |

## 2. Cursors

Two files hold every game cursor; the engine's plain **arrow** is drawn by the engine itself and is not in either file (our `gfx.gd` copies it from a screen capture).

| File | Frames | Size | Use |
|---|---|---|---|
| `cursor.dat` | 12, each `0x357` bytes packed → `0x6a6` bytes unpacked (`win_033cdc`) | 37 × 23, 16 bpp | Away-mission mouse cursors |
| `waitcurs.dat` | 15, each `0x404` bytes packed → `0x800` unpacked | 32 × 32, hot spot (16,16) | The "busy" cursor |

Loaded by `awaycurs_03d483`. The cursor frame is chosen by `awaycurs_03d691(kind, hot)`: the frame is `slot` or `slot + 1` when `hot` is non-zero ("something is under the pointer"):

| kind (mode) | Slot | Meaning |
|---|---|---|
| 0 = LOOK | 0 / 1 | Look (eye) |
| 3 = USE | 2 / 3 | Use (hand). If an item is held, this is skipped and the item stays as the cursor ([§7](#7-the-item-cursor)) |
| 2 = TALK | 4 / 5 | Talk |
| 1 = WALK | 6 / 7 | Walk; the hot frame shows when the pointer is over a walkable region ([away-mission.md §5](away-mission.md#5-the-cursor-and-the-modes)) |
| 8–11 | 8–11 | **Exit arrows**, used when the hovered object is a transition square: the frame is `8 + direction`, where the direction is a byte of the exit object (the top byte of the word at memory `+0x2e`; our `away.gd` reads the same value as `unknown_21` of the object header, see [world-database.md](world-database.md#objects)) |
| −1 | | Restore the engine arrow |

`kind` outside those values returns without changing the cursor. When the cursor is over the bottom panel (y ≥ 400), the engine arrow is used.

**Cursor stack.** `awaycurs_03d791(1)` pushes the current cursor (up to 20; deeper aborts with "Internal Error"), `awaycurs_03d791(0)` pops it. The window code pushes a cursor when a menu or window grabs the pointer and pops it afterwards, so a window can show the arrow and the previous cursor returns on close.

**Busy cursor.** `awaycurs_03db6a(op)` [dec]: op 0 stops it and restores the previous cursor; op 1 arms it with a deadline `now + 100`; op 2 (called each frame) shows the first wait frame once the deadline passes, then advances to the next of the 15 frames **at most once every 100 clock units**. That is about 0.34 s a frame (the clock is 0x123 units per second). **Our engine cycles the frames at 12 per second** (`engine.gd`), which is about four times too fast; confirm against a DOSBox capture before changing it.

## 3. The four modes

The away-mission verb is a **mode**, held in `DAT_0020fda8`. There is no verb bar; the mode buttons in the panel set it, the keys set it, and the right mouse button cycles it.

| Mode value | Key | Verb | Cursor slot | Status prefix (`0x1597d4`) |
|---|---|---|---|---|
| 0 | `L` | Look | 0 | "Look at" |
| 1 | `W` | Walk | 6 | "Walk to" |
| 2 | `T` | Talk | 4 | "Talk to" |
| 3 | `U` | Use | 2 | "Use" |

(The key codes `0x4c 0x57 0x54 0x55` are the upper-case letters; the handler `FUN_00038fbd` tests those values [dec], and I assume they come from the keyboard as ASCII.) Other keys in that handler: **Backspace** (8) replays the last three voice lines (`converse_09d4bc`); **Esc** (0x1b) opens the admin menu (`awayteam_038b54`); **Space** (0x20) calls `awayteam_036f51(1)`, which changes the selected crew member [dec, purpose inferred from the name `awayteam`/portrait refresh].

**Right mouse button (event 0x0b)** cycles the mode in this order [dec]:

```
Look → Use → Walk → Talk → Look            (Walk is skipped, going straight to Talk, if state+0x5c is set)
```

State `+0x5c` is also what greys the Walk button (frame 0x15 of `awayteam.mrg`, `FUN_00038913(0)`): a screen can forbid walking.
**Our engine cycles Look → Use → Talk → Walk** (`away.gd`, `mode = (mode + 1) % 4` over `enum Mode { LOOK, USE, TALK, WALK }`). The original order is Look → Use → Walk → Talk. Changing the mode with a key or a button drops any held item (`FUN_00038fbd`, `awayteam_038e38`).

## 4. The away-mission panel

The picture area is y 0–399. The panel is the bottom 80 pixels, drawn from `awayteam.mrg` frame 0 at (0,400). Hit windows are children of the screen window (`awayteam_039e0a`) [dec]:

| Control | Rect | `awayteam.mrg` frames | Handler | Note |
|---|---|---|---|---|
| Admin button | (0,421)–(45,479) | 1 / 2 / 1 | `awayteam_038b54` | Opens the admin menu ([§9](#9-the-admin-menu)) |
| Portrait (the acting crew member) | (50,426)–(98,477) | portrait sprite | `FUN_000388ec` | The click behaviour was not traced |
| LOOK button | (108,424)–(147,450) | 13 / 14 (selected) | `awayteam_038e38` | mode 0 |
| TALK button | (108,451)–(147,476) | 17 / 18 | | mode 2 |
| USE button | (148,424)–(188,450) | 19 / 20 | | mode 3 |
| WALK button | (148,451)–(188,476) | 15 / 16, 21 when disabled | | mode 1 |
| Combadge | (191,427)–(231,474) | | `FUN_00038bf8` | [§6](#6-the-combadge) |
| Inventory slots 0–2 | (242,427)–(293,474), (296,427)–(347,474), (350,427)–(401,474) | 12 = selected frame | `FUN_0003928c`, `FUN_0003965f`, `FUN_00037a0a` | 52×48 each; the icon is the object's own sprite, centred, top + 1 |
| Scroll left | (413,427)–(437,475) | 9 / 10 / 11 | `FUN_000395ce` | scrolls one item left; plays the `adminmnu_0124dc` click sound |
| Scroll right | (438,427)–(462,475) | 6 / 7 / 8 | `FUN_00039613` | |
| Inventory slots 3–5 | (474,427)–(525,474), (528,427)–(579,474), (582,427)–(633,474) | | | |
| Status line | (0,402)–(409,418) | | `FUN_00038eea` | One line of text; `DAT_0020fd3c` |
| Phaser power | (410,401)–(639,420) | 22 | `awayteam_038a00` | Only while the phaser (0x7003) is in the inventory; see [§5](#5-the-phaser-power-control) |

Six items show at once (`DAT_0020fdb4` is the scroll index); an item is a record `{object id, ?, sprite}` of 12 bytes (`DAT_0020fdbc`). Left/right frames use the three-state button pattern the toolkit uses everywhere: the code passes the frame numbers in the order *normal, hover, pressed*, building the chain from the last to the first, so `9,10,11` is left-arrow normal/hover/pressed and `6,7,8` right-arrow.

The status line text is built by `awayteam_0378c4(a, b)` as `"%s %s %s %s"` = *verb*, *name of a*, *"on"*, *name of b* when an item is held, otherwise *verb* + *object name* (`obj+0x48`) [dec].

## 5. The phaser power control

When the phaser (0x7003) is in the away inventory, a power window (410,401)–(639,420) is created (`awayteam_03986f`) with a child at (2,2)–(18,21) that draws `awayteam.mrg` frame 22 (the gauge fill). It has handlers for mouse down, move and drag: the position along the bar sets the phaser setting 0–15. The setting is saved as global tag 5 and maps to four levels (< 4 stun, < 8 low, < 12 medium, else high) [dec `awayteam_038a00`; see [save-games.md](save-games.md)].

## 6. The combadge

Clicking the combadge button (`FUN_00038bf8`) only works when `DAT_0020fda1` is set. It plays `combadge.rac`, then opens a Yes/No **choice window** (`newwins_01ffb2`, 320×200 anchor) with the text "Do you wish to contact the ship?". Choosing Yes runs the **USE list of object 0x7002** with the selected crew member as `who` (`object_0a92ee(0x7002, USE, …)`). That is how scripts give the ship a hail from an away mission.

## 7. The item cursor

When the player clicks an inventory slot while in Use mode, the cursor becomes **the item's own inventory sprite**. `awaycurs_03d89d(sprite, object_id)` [dec]:
1. Frees the previous custom cursor and any inventory slot that pointed at it.
2. Stores the object id in `DAT_001597cc`, the **held item** (−1 means none).
3. For `sprite == 0` it restores the engine arrow.
4. Otherwise it needs a sprite of at least 5×5 (it calls `sprite_02619f` to load it if not) and allocates a w×h×2 byte buffer ("cursor image"). The hot spot is read from the sprite's own hot-spot pair (`awaycurs_03dcb0` = sprite + 0x64); a zero means the centre, `w/2`, `h/2`.
5. It copies the sprite's image (`+0x58`) into the buffer with `win_0333ad` and `win_033cdc`, and makes it the current cursor.

While an item is held:
- `awaycurs_03d691` leaves the cursor alone for Use mode (the item picture stays), and the status line reads "Use *item* on *object*".
- Clicking an object runs USE with `other` = the item ([script-vm.md §1](script-vm.md#1-actions-and-the-context)).
- Clicking the same item again, pressing the mode keys, or entering Look/Talk/Walk drops it (`awaycurs_03d89d(0, −1)`).
- Clicking the tricorder (0x7001) in the inventory while **no** item is held and the mode is **Look** opens the tricorder window straight away (`FUN_0003928c` → `tricord_04158d(world, 0x8000)`, [§8](#8-item-and-tricorder-use)). In other modes it is picked up like any item.

## 8. Item and tricorder use

Item ids 0x7000–0x7004 are special in `object_0a92ee` ([away-mission.md §3](away-mission.md#3-phaser-fire-in-an-away-mission)): 0x7000 medical tricorder, 0x7001 tricorder, 0x7002 combadge, 0x7003 phaser, 0x7004 med kit.

**The tricorder window** (`tricord_040d2c`, built from `tricord.mrg` and `tricord.spr`) is a full-screen scanner with these controls [dec]:

| Control | Rect | `tricord.mrg` frames |
|---|---|---|
| Button A (`FUN_0004042d`) | (48,118)–(74,156) | 2 / 3 / 4 |
| Button B (`FUN_00040504`) | (48,192)–(74,230) | 5 / 6 / 7 |
| Button C (`FUN_000405cc`) | (179,325)–(216,352) | 8 / 9 / 10 |
| Button D (`FUN_0004070f`) | (259,325)–(296,352) | 11 / 12 / 13 |
| Exit (`FUN_0004084e`) | (256,435)–(376,476) | 14 / 15 |
| Readout windows | (49,298)–(72,361), (50,165)–(70,182), (50,260)–(70,277), (226,329)–(246,346), (334,329)–(354,346) | text/gauges |
| Scan display | (121,97)–(343,287) | the scanned picture |

The readings come from the object's tricorder data ([astro-and-computer.md](astro-and-computer.md#compstat-and-the-save-games-compstat-block)); the sound is `tricordr.rac` (played when `ctx.other` is 0x7001, from the condition evaluator and from the away screen, `awayteam_037f93`). I did not trace which button is which scan.

## 9. The admin menu

`adminmnu_01200d` builds it from `adminmnu.mrg` (frames 2–0x1c) and `adminmnu.spr`. It is a full-screen panel with these hit windows [dec, rects only; the handlers are `FUN_00010593`, `FUN_000106be`, `FUN_00010f5f`, `FUN_000104bd`, `FUN_0001139a`]:

| Rect | Frames | |
|---|---|---|
| (45,253)–(147,271), (271,254)–(372,271), (45,284)–(146,301), (273,284)–(374,301) | | four label/slot windows |
| (34,321)–(176,363) | 12–15 | one two-state picture button |
| (34,369)–(176,411) | 6–11 | a button with three picture pairs |
| (184,322)–(384,365) | 0x1c | confirm/dialogue button, handler `FUN_00010593` |
| (264,430)–(384,471) | 16 / 17 | the exit button |
| (62,40)–(358,245) | | the main text panel |
| (166,268)–(257,285) | | text field |
| (5,5)–(10,10) | | a 5×5 hot corner |
| (216,21)–(376,37) | | title line |

It saves, loads, quits and changes the settings (difficulty = `Advice` in the ini; sound, music, voices, movie switches; the `Dialogs` subtitle switch), and shows the version and credits. I have not traced which rect is which button.

## 10. Talking heads and the speech bubble

[ui-windows.md §1](ui-windows.md#1-the-speech-bubble) describes the bubble, with its `dialog.mrg` 9-slice frame. The portrait inside it comes from `icon.map` (`newwins_01a85c`): lines of `<object id in hex> <sprite file> # comment`, 194 entries. The object id is `WWSSNN` (world, screen, number) or a crew id (`000000` = Picard … `000008`); `newwins_01cb23(id)` returns the file name, or **`deficon.spr`** (the default head) when the id is not listed [dec]. Examples: `smhdpcrd.spr` Picard, `smhdrikr.spr`, `smhddata.spr`, `smhdtroi.spr`, `smhdworf.spr`, `smhdbevy.spr` Crusher, `smhdgeor.spr` La Forge, `smhdmale.spr` (Carlstrom), `smhdfeml.spr` (Butler), `smhdchod.spr` (a Chodak), then `w3sh*.spr` (Morassia), `w4sh*.spr` (Mertens), `w5sh*.spr` (Frigis), `w6shgpic.spr` (the green Picard in the finale). `icardemb.spr`, `icardhed.spr` and `ichodemb.spr` are further icon sprites stored next to it.

## 11. Bridge UI

| Control / picture | Asset | Code |
|---|---|---|
| Panel button states | `sensor.mrg` frames 0–3 and `transp.mrg` | `bridge_05f5b1` |
| Advice button (hint) | `advice.spr`, frames from resource `DAT_0021094c`: 0, 1, 2, 3, 4, 5, 0x12, 0x13 | `bridge_061012`, handlers `FUN_00060725`, `FUN_0006076d`, `FUN_000607c8` |
| Viewscreen | `viewscr.spr` (open), `viewscan.spr` (scan overlay), `vwwarped.spr` (warp), `vwspace.spr` | `bridge_05f5b1`, `flight_08e8c1` |
| Turbolift doors | `brdgdoor.spr`, `brdgldor.spr`; `dooropen.rac`, `doorclos.mac` | `bridge_061d75`, `FUN_000601a9` |
| Seated crew | `brdgpica.spr`, `brdgrikr.spr`, `brdgdata.spr`, `brdgtroi.spr`, `brdgworf.spr` | `bridge_061c20` |
| Beam-in / beam-out effect | `teffect.spr`, `chodbeam.spr`; `beamin.rac`, `beamout.rac` | `bridge_062be4` |
| Ambience | `bridgamb.rac` | `bridge_061d75`, `transprm_0696db` |

**Bridge hotspot table** [data, `flat.bin` VA 0x160a94, 11 records of 0x24 bytes, read by `bridge_178e88`: `{char* name; object id; x; y; w; h; action code; 0; priority}`]. The crew rows hold the object whose USE list runs the talk (`0x5f05xx`); the others open a screen. Found by scanning `flat.bin` for 11 stride-0x24 records with valid rectangles; the names are the strings the records point at.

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

Bridge panel controls built by the same function (Mac decompile `bridge_178e88`, rects as x0,y0,x1,y1): transporter button (3,421)-(48,479) from `transp.mrg` frames 0x12/0x13; sensor button (484,426)-(604,467) from `sensor.mrg` frames 2/3; two small buttons (117,426)-(164,449) and (117,450)-(164,473) from `transp.mrg` 0-5; three bars (171,423)-(465,438), (171,443)-(465,458), (171,463)-(465,478); a strip (3,387)-(466,416). `bridge.rm` is the full 640x480 backdrop; the bridge's world is 0x5f **screen 3** (the 255 objects `o_5f03xx` are script holders with x = -1; the intro log `fe000001.vac` fires from them on the first trigger tick).

The transporter room: `trnsdoor.spr`, `tdoor.spr` (door), `tmaps.spr` (target map, anim = beam world), `beamhori.spr` and `beamvert.spr` (cross-hairs), `tranblip.spr` (locked blip), `transp.mrg` (everything else); controls in [transporter.md](transporter.md). The hail menu and viewscreen are in [ui-windows.md](ui-windows.md#hail-menu-bridge).

## 12. Astrogation, engineering, space

- Astrogation: `astro.mrg` (frames), `engine.spr` (the engine-room gauge sprites), `bstars.mrg` (star backdrops), `astropnl.ast`, `sector.ast`, `compupnl.ast` (panel layouts), `astro.rac` and `compute.rac` (ambience); see [astro-and-computer.md](astro-and-computer.md).
- Engineering: `eng01b.mrg` plus `engamb.rac`; see [engineering.md](engineering.md).
- Space combat: `space.mrg` (the HUD frames, `spcutil_084cd6`), `exit.mrg` (the exit/menu panel, `exit_097cc2`), `final.spr` (help screens, `help_098042`), `__SHIELD.SPR`, `__PHASER.SPR`, `__PHOTON.SPR`, `__BOOM.SPR`, `1_BOOM.SPR`…`3_BOOM.SPR` (hit and explosion sprites, `fx_07a941`), with the textures `boom.lbm`, `shield.lbm`, `phaser1.lbm`, `photon.lbm`; see [space-combat.md](space-combat.md).

## 13. Asset-to-code index

Every named file in the binary and the function that opens it (found by following the string references; `—` marks names with no direct reference):

| File | Used by |
|---|---|
| `adminmnu.mrg`, `adminmnu.spr` | `adminmnu_01200d` |
| `advice.spr` | `bridge_061012` |
| `astro.mrg`, `engine.spr` | `astro_0480d3` |
| `astro.rac`, `astropnl.ast` | `astro_04828f` |
| `awayteam.mrg` | `awayteam_03bcf1`, `awayteam_039e0a`, `FUN_0003965f` |
| `beamhori.spr`, `beamvert.spr`, `tmaps.spr`, `tranblip.spr` | `transprm_068355` |
| `brdgdoor.spr`, `brdgldor.spr` | `bridge_061d75` |
| `brdgtitl.spr` | `shiploop_01319a` |
| `brdgworf.spr` (and the other four crew sprites) | `bridge_061c20` |
| `bstars.mrg` | `astromap_050f54` |
| `compupnl.ast` | `computer_055723` |
| `cursor.dat`, `waitcurs.dat` | `awaycurs_03d483` |
| `deficon.spr` | `newwins_01cb23`, `FUN_00037dc9` |
| `dialog.mrg`, `icon.map` | `newwins_01a85c` |
| `eng01b.mrg` | `mech_06bc86` |
| `exit.mrg` | `exit_097cc2` |
| `final.spr` | `help_098042` |
| `legaleze.spr` | `sttng_013c99` |
| `movie.map` | `inflate_019998` |
| `phaser.anm` | `phasanim_041f14` |
| `phaser.map` | `loader_0a0a45` (PhaserData STUN/KILL tables for `p_*.bst`) |
| `sector.ast` | `astro_048ec6` |
| `sensor.mrg` | `bridge_061d75`, `holodeck_064d14` |
| `space.mrg` | `spcutil_084cd6` |
| `tdoor.spr`, `trnsdoor.spr` | `transprm_0688b0` |
| `teffect.spr` | `bridge_062be4` |
| `transp.mrg` | `bridge_061d75`, `transprm_0696db`, `transprm_06720d`, `transprm_06955c` |
| `tricord.mrg`, `tricord.spr` | `tricord_04158d`, `tricord_040d2c` |
| `viewscan.spr`, `viewscr.spr`, `vwwarped.spr` | `bridge_05f5b1`, `bridge_063278`, `flight_08e8c1`, `viewscr_064c7d` |
| `w_03da000.dat` | `screen_0a0da4` (advice data) |
| `trigger.dat` | `result_0a6972` |
| `__BOOM.SPR`…, `__SHIELD.SPR`, `__PHASER.SPR`, `__PHOTON.SPR` | `fx_07a941`, `shields_093ac8` |
| `STANDARD.PAL` | palette for the 3D and astro screens (`lib3d`, `astro`) |

## 14. What differs in our engine

- Busy-cursor speed ([§2](#2-cursors)): ours 12 fps, the original about 3 fps.
- Right-click mode order ([§3](#3-the-four-modes)): ours Look → Use → Talk → Walk, the original Look → Use → Walk → Talk, with Walk skipped when a screen forbids it.

## Ship-loop mode dispatch (bridge hotspot codes) [dec `rest.c` ~1540–1700, caller of `bridge_061d75`]

The hotspot's action code (bridge table at 0x160a94, ui.md §11) is stored in the state block (+0x20) and selects the next mode:

| Code | Mode | Routine |
|---|---|---|
| 0 | the bridge itself | `bridge_061d75` (bridge loop) |
| 1 | transporter room | `transprm_0696db`; result 0xb = beam down (loads the beam-down world/screen, places the team, `awayteam_03bcf1`) |
| 2 | Comms: viewscreen session | `bridge_063278(1,0)` → `viewscr_0635fb` (viewscr.rm + `viewscan.spr`; hail target shown, then talk string) |
| 4 | Astrogation | `astro_04828f` |
| 5 | Computer | `computer_055723` |
| 7 | Tactical | `tactics_080e90`, then `mech_06d7a0`, `gl_074bb4` |
| 9 | Engineering | `mech_06abeb`, then `mech_06d7a0`, `gl_074bb4` |
| 10 | Holodeck | `holodeck_064d14` |
| 0xfe | game over | `sttng_0146b8` |
| 0xff / 0xff00 | quit / return to the away mission | `awayteam_03bcf1` |

Codes 48-54 (Lounge, Talk-to, Replay) are handled earlier in the bridge loop (`rest.c` ~47590 tests 0x30); not traced here.


### Comms viewscreen session (`bridge_063278`, `viewscr_0635fb`) [dec]
`bridge_063278(mode, target)` runs the viewscreen scene: it loads `viewscr.rm`, the `viewscan.spr` overlay and sets the speech-window rectangle `0x01b80140` (`ram 0x102f18`). Mode 0 (`viewscr_06372c`) is the incoming-hail view; mode 1 (`viewscr_0635fb`, from the Comms hotspot) is a hail the player starts: it shows the target's sprite (`viewscr_0634ee`), then builds the conversation object name `"%d %d %d"` from `0x5f` and the two u16 halves of `DAT_00211580` (the selected contact), looks it up with `object_0a908e`, and calls `talk_0afd5f(0x5f, obj)` to start the conversation with the bridge speaker. When it returns, the screen palette is restored; if the selected contact word is not `-1` the return value is 1 (kind 9) or 7 with `DAT_00167f8c` set (kinds 10, 11, 0x10), which sends the ship loop to the bridge or to tactical. TrekSDL has no contact selection yet (that comes from the Astrogation/Tactical screens), so this session cannot be reached.


### Bridge hotspot codes 0x30-0x36 (`rest.c` ~47585) [dec]
- `0x30` Conference Lounge: `dooropen.rac`, door sprite anim 1, a text window "The room is empty." (`bridge_05fe31`) unless an occupant object (`DAT_00210974`) exists, in which case a USE (kind 6) runs on it; door sprite anim 3, `doorclos.mac`.
- `0x31` Turbolift: `dooropen.rac`, door anim, menu {Transporter, Engineering, Holodeck} at (0x1bf, 0x55).
- `0x32` Replay Conv: `advice.mac` plays and `bridge_060d19` opens a menu "Previous conversation", "Conversation 1".. built from the list at `DAT_002114f0` (the conversation history); the chosen entry is turned into a transcript window by `converse_09d5f6`. With an empty history the text "No records" is shown. TrekSDL keeps no conversation history yet.
- `0x33`-`0x36` Talk to Riker/Troi/Worf/Data: a USE (kind 6) on the crew object from the hotspot record, with the ship-loop owner set to `0x5f`.

## Conf. Lounge occupant case [dec, read this session; not ported]
Bridge code 0x30 (`rest.c` ~47590): `dooropen.rac`, open door anim, then `bridge_05fe31(0x5f, 4, 0x30, "The room is empty.", 10, 100, 0, 0xfe, 0, 0xa4)` (a message/choice window). If it returns 0x30 *and* `object_0a908e(DAT_00210974)` finds an object, the original talks to it: `DAT_002115b8+0x24 = 0x5f`, `+8 = 0`, `+0x10 = object_0a908e(0)` (the player/first officer), then `object_0a92ee(obj, 6, 0, -1, -1, -1)` (action 6 on the occupant - the same action id the VM's TALK uses). Then close-door anim and `doorclos.mac`, returns -2. `DAT_00210974` is the object picked by the bridge choice code at ~47531 (`DAT_00210974 = iVar3` from the crew/occupant menu) and by Comms contacts (~48324); in TrekSDL no occupant object exists yet because nothing puts one in the lounge (story triggers move NPCs there via the VM; the occupant picker is not ported).
