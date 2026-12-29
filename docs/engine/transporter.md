# Transporter room (`..\bridge\transprm.cpp`)

Reached from the bridge turbolift (screen code 1). Main loop `transporter_room_loop` [asm]; window controls are
built by `transprm_build_room_controls` [dec]. Source: `src/bridge/transprm.cpp`.

## Screen codes
The deck menu (trnsdoor.spr click, `transprm_exit_menu`, menu table `0x161348` at window (0, 0x6f)) and the
bridge turbolift return: `0` Bridge, `1` Transporter, `9` Engineering, `10` Holodeck, `0xb` beam down [data].

## Controls (lower window at y 288; absolute coordinates)
| Control | Rect | Handler |
|---|---|---|
| Portrait button -> CREW view | (7,300)-(52,363) | `transprm_toggle_map(0)` [dec] |
| Map button -> SCAN view | (7,359)-(52,422) | `transprm_toggle_map(1)` |
| Locker rows (5) | x 60-196, y 300+23i, 22 high | `transprm_equipment_clicked(i)` |
| Roster rows (5) | x 263-399 | `transprm_crew_clicked(i)` |
| Preview box | (208,293)-(260,345) | `transprm_scroll_callback` (acts on the selected row) |
| Dial up / down | (210,359) / (210,383), TRANSP.MRG 0-2 / 3-5 | scroll the selection |
| Sliders | (418,291)-(542,407) | `transprm_energize_bar_mouse`: drag > 20 px -> energize |
| Kit strip | (71,424)-(570,471), slots `0x161298` / `0x1612ac` | `transprm_destination_clicked` |
| Kit scroll | (297,424) MRG 6-8, (321,424) MRG 9-11 | |
| Pads (4) | table `0x160f6c`, 50 x 145 hit boxes | `transprm_pad_clicked(i)` |

Row y table `0x161280` = 300, 323, 346, 369, 392, 415. List text: locker at x 55, roster at x 272, y row+5,
font 2 (selected 3). Portrait/map buttons: MRG 14/17 in SCAN view, 15/16 in CREW view.
Preview: item icon at (235,345) / officer icon at (231,345), condition bar `awayteam_draw_health_bar(255, 294, a%, b%)`
= 25 one-pixel lines every 2 px, green to a%, red to b%.

## Rules [dec]
- Single click selects; a second click within 0x7d ticks is a double click. Roster double click pages the
  officer (`fe09%04x.vac`, table `0x16125c`: b4 b5 b6 b7 b8 b9 ba bc bb) and walks them to the first free pad.
- Drag (> 15 px) a roster name onto a pad, a pad officer or kit item back into the list area
  (51..416, 301..413), or a locker item onto the kit strip (`transprm_window_mouse`).
- Crusher (5) on a pad adds med kit 0x7004 and med tricorder 0x7000 to the kit; removing her takes them back.
- Entering always puts phaser 0x7003 and tricorder 0x7001 in the kit (`transprm_apply_mission_team`).
- Energize needs a beam-down world (`state+0x34`, set by the BEAMDOWN result `result_beamdown`), someone on a
  pad and nobody walking; in SCAN view the cross-hair blip must have arrived.
- Difficulty (`g_difficulty`, cycled by the admin menu): != 2 auto-assembles the mission team and kit
  (crew table `0x16119c`, 6 ints per world: 4 crew + -1 + item list pointer); 0 (Ensign) then beams down
  by itself once the blip has locked.

## Pads and walking [data]
Pads `0x160f6c` (stride 0x20): hit x, hit y, sprite x, sprite y, scale. (250,231,240) (404,231,240)
(300,229,236) (348,229,236). Crew sprites `<name>.spt` (`0x161324`), anim 0x18 standing on a pad.
Walk-in path `0x160fec` (x, y, anim, scale): door (38,289) -> (290,277) E -> (326,248) E -> (326,243)
-> midpoint to the pad (scale 244) -> pad. Pads 0/2 finish walking W (9), 1/3 E (3). Walk-out reverses.

## SCAN view [dec]
TMAPS.SPR anim = beam world (0: "NO BEAMDOWN LOCATIONS" art). Cross-hairs: BEAMHORI at x 235 moves y from
297 to the target (+2 per 0x14 ticks), then BEAMVERT at y 414 moves x from 51 (+3). TRANBLIP anim 1 at
(x, y+18), sound trnscnfm.rac, voice fe0900b3. Targets `0x1612c0` per world: 2 (213,339) 3 (272,343)
4 (104,356) 5 (302,373) 6 (213,339) 7 (177,326); y 415 = none (voice fe0900b0).
Energize animation `transprm_animate_sliders`: TRANSP.MRG 12 at x 422/468/514 rising from y 396 by 3.
