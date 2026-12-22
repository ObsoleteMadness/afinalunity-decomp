/** @file spcutil.cpp */

#define NOPROTO_spcutil_833f1
#define NOPROTO_spcutil_827c4
#define NOPROTO_spcutil_82ca1
#define NOPROTO_spcutil_84cd6
#define NOPROTO_spcutil_84e3d
#define NOPROTO_spcutil_84ec5

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "flight_controls.h"
#include "draft_compat.h"

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Engineering environment record (freed by mech_engineering_destroyed); +0xac is a toggled byte flag here. [asm] Was Ghidra DAT_001896a0 (DOS 0x1896a0). */
#define g_engineering_env (DAT_001896a0)

/** Divisor of 0x123 (1 second) that gives the shield decay time limit; > 30 ticks required. [asm] Was Ghidra DAT_00210e10 (DOS 0x210e10). */
#define g_shield_decay_divisor (DAT_00210e10)

/** Shadow VGA palette, 256 x 3 bytes (0x300). [asm] Was Ghidra DAT_0020f6e8 (DOS 0x20f6e8). */
#define g_palette (DAT_0020f6e8)

/** Green byte of palette colour 0 (g_palette + 1). [asm] Was Ghidra DAT_0020f6e9 (DOS 0x20f6e9). */
#define g_palette_c0_g (DAT_0020f6e9)

/** Blue byte of palette colour 0 (g_palette + 2). [asm] Was Ghidra DAT_0020f6ea (DOS 0x20f6ea). */
#define g_palette_c0_b (DAT_0020f6ea)

/** Red byte of palette colour 0xac (g_palette + 0x204). [asm] Was Ghidra DAT_0020f8ec (DOS 0x20f8ec). */
#define g_palette_c172_r (DAT_0020f8ec)

/** Green byte of palette colour 0xac. [asm] Was Ghidra DAT_0020f8ed (DOS 0x20f8ed). */
#define g_palette_c172_g (DAT_0020f8ed)

/** Blue byte of palette colour 0xac. [asm] Was Ghidra DAT_0020f8ee (DOS 0x20f8ee). */
#define g_palette_c172_b (DAT_0020f8ee)

/** Flag set to 1 in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210e04 (DOS 0x210e04). */
#define g_flight_flag_c (DAT_00210e04)

/** Flag cleared in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210d54 (DOS 0x210d54). */
#define g_flight_flag_d (DAT_00210d54)

/** Set to 1 by reactor_warning while the warning is showing. [inf] Was Ghidra DAT_00210df8 (DOS 0x210df8). */
#define g_reactor_warning_active (DAT_00210df8)

/** Space combat state flags (bit 0 and bit 1 tested in space_80e90). [inf] Was Ghidra DAT_00210df4 (DOS 0x210df4). */
#define g_space_flags (DAT_00210df4)

/** Cleared during space initialisation. [inf] Was Ghidra DAT_00210e08 (DOS 0x210e08). */
#define g_space_init_flag_a (DAT_00210e08)

/** Set to 3 during space initialisation. [inf] Was Ghidra DAT_00210e18 (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Block read/written with the save game by space_81ab1/bad_file_load (4 bytes). [inf] Was Ghidra DAT_00210e94 (DOS 0x210e94). */
#define g_space_saved_block (DAT_00210e94)

/** Linked list of active effects, walked and freed by fx_7c45d. [inf] Was Ghidra DAT_00210d88 (DOS 0x210d88). */
#define g_fx_list_a (DAT_00210d88)

/** Width of a menu icon; centred as (w >> 1) - 6. [inf] Was Ghidra DAT_0016839c (DOS 0x16839c). */
#define g_menu_icon_w (DAT_0016839c)

/** Height of a menu icon. [inf] Was Ghidra DAT_001683a0 (DOS 0x1683a0). */
#define g_menu_icon_h (DAT_001683a0)

/** Left of the menu layout rectangle. [inf] Was Ghidra DAT_0016838c (DOS 0x16838c). */
#define g_menu_rect_x0 (DAT_0016838c)

/** Right of the menu layout rectangle. [inf] Was Ghidra DAT_00168394 (DOS 0x168394). */
#define g_menu_rect_x1 (DAT_00168394)

/** Top of the menu layout rectangle. [inf] Was Ghidra DAT_00168390 (DOS 0x168390). */
#define g_menu_rect_y0 (DAT_00168390)

/** Bottom of the menu layout rectangle. [inf] Was Ghidra DAT_00168398 (DOS 0x168398). */
#define g_menu_rect_y1 (DAT_00168398)

/** Scanner row/entry table used by scanner_chodak_warship and scanner_dorsal_fore. [inf] Was Ghidra DAT_00166434 (DOS 0x166434). */
#define g_scanner_row_table (DAT_00166434)

/** Non-zero when the dorsal/fore scanner is active. [inf] Was Ghidra DAT_00167eec (DOS 0x167eec). */
#define g_scanner_dorsal_active (DAT_00167eec)

/** Game clock at the last spcutil_827c4 update. [inf] Was Ghidra DAT_00210e0c (DOS 0x210e0c). */
#define g_space_last_tick (DAT_00210e0c)

/** Float ratio computed by spcutil_827c4. [inf] Was Ghidra DAT_00210e00 (DOS 0x210e00). */
#define g_space_ratio (DAT_00210e00)

/** Float divisor used for g_space_ratio. [inf] Was Ghidra DAT_000fb7a2 (DOS 0xfb7a2). */
#define g_space_ratio_divisor (DAT_000fb7a2)

/** Float threshold compared with the target distance in spcutil_827c4. [inf] Was Ghidra DAT_000fb7a6 (DOS 0xfb7a6). */
#define g_space_threshold_a (DAT_000fb7a6)

/** Non-zero when the space HUD state is active (spcutil_827c4/82ca1). [inf] Was Ghidra DAT_00210e90 (DOS 0x210e90). */
#define g_space_flag_e90 (DAT_00210e90)

/** Float threshold compared with the target distance in spcutil_82ca1. [inf] Was Ghidra DAT_000fb7aa (DOS 0xfb7aa). */
#define g_space_threshold_b (DAT_000fb7aa)

/** Mouse state record filled by mouse_poll in the space UI. [asm] Was Ghidra DAT_00210dc4 (DOS 0x210dc4). */
#define g_space_mouse (DAT_00210dc4)

/** Mouse X from g_space_mouse. [inf] Was Ghidra DAT_00210dd0 (DOS 0x210dd0). */
#define g_space_mouse_x (DAT_00210dd0)

/** Mouse Y from g_space_mouse. [inf] Was Ghidra DAT_00210dd4 (DOS 0x210dd4). */
#define g_space_mouse_y (DAT_00210dd4)

/** Mouse button B state byte. [inf] Was Ghidra DAT_00210dc6 (DOS 0x210dc6). */
#define g_space_mouse_btn_b (DAT_00210dc6)

/** Mouse button A state byte. [inf] Was Ghidra DAT_00210dc5 (DOS 0x210dc5). */
#define g_space_mouse_btn_a (DAT_00210dc5)

/** Mouse button C state byte. [inf] Was Ghidra DAT_00210dc7 (DOS 0x210dc7). */
#define g_space_mouse_btn_c (DAT_00210dc7)

/** Cleared once a space-screen click has been handled. [inf] Was Ghidra DAT_00210dcc (DOS 0x210dcc). */
#define g_space_click_pending (DAT_00210dcc)

/** Static panel table stored at space env +0x90. [dec] Was Ghidra DAT_00166934 (DOS 0x166934). */
#define g_space_panel_90 (DAT_00166934)

/** Static panel table stored at space env +0x8c. [dec] Was Ghidra DAT_00166f04 (DOS 0x166f04). */
#define g_space_panel_8c (DAT_00166f04)

/** Static panel table stored at space env +0x88. [dec] Was Ghidra DAT_0016699c (DOS 0x16699c). */
#define g_space_panel_88 (DAT_0016699c)

/** Static panel table stored at space env +0x7c. [dec] Was Ghidra DAT_00166b1c (DOS 0x166b1c). */
#define g_space_panel_7c (DAT_00166b1c)

/** Static panel table stored at space env +0x78. [dec] Was Ghidra DAT_00167604 (DOS 0x167604). */
#define g_space_panel_78 (DAT_00167604)

/** Static panel table stored at space env +0x94. [dec] Was Ghidra DAT_00166734 (DOS 0x166734). */
#define g_space_panel_94 (DAT_00166734)

/** Static panel table stored at space env +0x98. [dec] Was Ghidra DAT_00166664 (DOS 0x166664). */
#define g_space_panel_98 (DAT_00166664)

/** Static panel table stored at space env +0x9c. [dec] Was Ghidra DAT_001665d8 (DOS 0x1665d8). */
#define g_space_panel_9c (DAT_001665d8)

/** Static panel table stored at space env +0xa0. [dec] Was Ghidra DAT_00166c9c (DOS 0x166c9c). */
#define g_space_panel_a0 (DAT_00166c9c)

/** Non-zero flag tested by spcutil_84cd6/84e3d. [inf] Was Ghidra DAT_00210dfc (DOS 0x210dfc). */
#define g_space_flag_dfc (DAT_00210dfc)

/** Constant 0x3abf stored by spcutil_84ec5. [inf] Was Ghidra DAT_001683a4 (DOS 0x1683a4). */
#define g_space_init_const (DAT_001683a4)
void spcutil_833f1(void);

int thunk_FUN_00033e06(...);

int runtime_b0b03(...);
int runtime_b1b79(...);
int runtime_b81ec(...);
int runtime_bcd34(...);
int runtime_bdc60(...);
undefined4 spcutil_827c4(void);
void spcutil_82ca1(void);
void spcutil_84cd6(void);
void spcutil_84e3d(void);
void spcutil_84ec5(void);

undefined4 spcutil_827c4(void)

{
  int local_40;
  int local_3c;
  int local_38;
  int local_34;
  int local_30;
  int local_28;
  int local_20;
  int local_1c;
  int local_2c;
  uint local_24;
  signed char local_14;
  uint local_18;

  local_24 = true;
  if (((int)g_space_init_mode < 0) || (5 < (int)g_space_init_mode)) {
    g_space_init_mode = 3;
  }
  g_reactor_warning_active = 0;
  g_scanner_dorsal_active = 1;
  units_control_audio("ENTERPRI.RAC",0,8,1,shiploop_get_dat_102ac4());
  mono_mouse_reset(g_engineering_env + 4);
  mouse_wait_release(g_engineering_env + 4);
  do {
    local_1c = g_space_env_ptr + 0x14 + g_space_init_mode * 0x10;
    util_2891e(*(undefined4 *)(g_space_env_ptr + 0x7c),6);
    *(undefined1 *)(*(int *)(g_space_env_ptr + 0x7c) + g_space_init_mode * 0x40) = 1;
    spcutil_833f1();
    if (g_space_init_mode == 1) {
      runtime_b0b03(*(undefined4 *)(*(int *)(*(int *)(g_space_env_ptr + 0x28) + 0x9f8) + 0x10),"%-2d", g_space_saved_block / 0x2e);
    }
    awayteam_undefined_type_item(local_1c);
    local_14 = '\0';
    g_flight_flag_c = '\0';
    g_space_last_tick = g_game_clock;
    g_ui_mode = 7;
    while ( true ) {
      local_30 = g_game_clock - g_space_last_tick;
      g_space_last_tick = g_game_clock;
      if (local_30 < 2) {
        local_30 = 1;
      }
      if (local_30 < 0x123) {
        local_34 = local_30;
      }
      else {
        local_34 = 0x123;
      }
      g_shield_decay_divisor = local_34;
      g_space_ratio = (float)local_34 / (*(float *)&g_space_ratio_divisor);
      cpputils_fill_rect(g_menu_rect_x0,g_menu_rect_y0,g_menu_rect_x1 + -1,g_menu_rect_y1 + -1,0);
      awayteam_update_span_bounds(g_menu_rect_x0,g_menu_rect_y0,g_menu_rect_x1 + -1,g_menu_rect_y1 + -1);
      stars_update();
      runtime_bcd34();
      camera_8f7cc();
      for (local_18 = 0; local_18 < *(uint *)g_Combat_211380; local_18++) {
        geoload_update_ship(*(undefined4 *)(&g_Combat_211380->field_0x10 + local_18 * 4));
      }
      if (((*(int *)&g_Combat_211380->field_0xc == 0) || ((*(unsigned *)(*(int *)&g_Combat_211380->field_0xc + 0x28) & 0x80) != 0)) || (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x24) != 0)) {
        local_24 = false;
      }
      if ((*(int *)&g_Combat_211380->field_0x4 != 0) && ((*(float *)&g_space_threshold_a) < runtime_b81ec((float *)(*(int *)&g_Combat_211380->field_0x4 + 300), (float *)(*(int *)&g_Combat_211380->field_0xc + 300)))) {
        stars_class_cue();
      }
      if (g_fx_list_a != 0) {
        fx_update_ship_explosions();
      }
      if (g_reactor_warning_active != 0) {
        break;
      }
      if (g_space_flag_e90 != 0) {
        weapons_868ee();
      }
      if (1 < g_space_init_flag_a) {
        runtime_bdc60();
      }
      if ((*(signed char *)(g_space_env_ptr + 0x74) != (signed char)'\0') && (local_24)) {
        texture_895f9();
      }
      weapons_torpedo_gauges_update(g_space_init_mode);
      weapons_shield_gauges_update(g_space_init_mode);
      if ((local_24) && (!(g_flight_flag_c))) {
        if (g_space_init_mode < 3) {
          if (g_space_init_mode == 2) {
            scanner_chodak_warship(0);
          }
        }
        else if (g_space_init_mode <= 3) {
          if (g_countdown_deadline != 0) {
            fx_7c834();
          }
        }
        else if (g_space_init_mode == 5) {
          scanner_chodak_warship(1);
        }
        scanner_dorsal_fore();
      }
      sprite_2769f();
      if (!!(g_palette)) {
        g_palette = '\0';
        g_palette_c0_g = 0;
        g_palette_c0_b = 0;
        g_palette_c172_r = 7;
        g_palette_c172_g = 0x1d;
        g_palette_c172_b = 0x2e;
        awayteam_33bda(&g_palette,1,0);
        awayteam_33bda(&g_palette,1,0xac);
      }
      if ((!(local_14)) && (local_24)) {
        local_14 = (signed char)spcutil_82e27(local_1c);
      }
      mono_show_frame_rate(g_shield_decay_divisor);
      if (((g_countdown_deadline != 0) && (g_countdown_deadline < g_game_clock)) && (local_24)) {
        fx_ship_destroyed(*(undefined4 *)&g_Combat_211380->field_0xc);
      }
      audio_756a4();
      if (((!!(local_14)) || (!!(g_flight_flag_c))) || (g_reactor_warning_active != 0)) {
        break;
      }
    }
    scanner_chodak_warship(0x10);
    if (*(uint *)g_Combat_211380 < 2) {
      g_flight_flag_d = 0;
      anim_7865d();
    }
    if (g_reactor_warning_active != 0) {
      sounds_enable_ambient(0);
      return g_space_mode;
    }
  } while ( true );
}

void spcutil_82ca1(void)

{
  int local_24;
  int local_20;
  uint local_1c;
  uint local_18;
  int local_14;

  local_18 = true;
  if (((*(int *)&g_Combat_211380->field_0xc == 0) || ((*(unsigned *)(*(int *)&g_Combat_211380->field_0xc + 0x28) & 0x80) != 0)) || (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x24) != 0)) {
    local_18 = false;
  }
  for (local_1c = 0; local_1c < *(uint *)g_Combat_211380; local_1c++) {
    geoload_update_ship(*(undefined4 *)(&g_Combat_211380->field_0x10 + local_1c * 4));
  }
  if (*(int * ) & g_Combat_211380->field_0x4 != 0) {
    if ((*(float * ) & g_space_threshold_b) < runtime_b81ec((float * )(*(int * ) & g_Combat_211380->field_0x4 + 300),(float * )(*(int * ) & g_Combat_211380->field_0xc + 300))) {
      stars_class_cue();
    }
  }
  if (g_fx_list_a != 0) {
    fx_update_ship_explosions();
  }
  if (g_space_flag_e90 != 0) {
    weapons_868ee();
  }
  if (!!(g_palette)) {
    g_palette = '\0';
    g_palette_c0_g = 0;
    g_palette_c0_b = 0;
    g_palette_c172_r = 7;
    g_palette_c172_g = 0x1d;
    g_palette_c172_b = 0x2e;
    awayteam_33bda(&g_palette,1,0);
    awayteam_33bda(&g_palette,1,0xac);
  }
  if (((g_countdown_deadline != 0) && (g_countdown_deadline < g_game_clock)) && (local_18)) {
    fx_ship_destroyed(*(undefined4 *)&g_Combat_211380->field_0xc);
  }
  return;
}

undefined4 spcutil_82e27(uint *param_1)

{
  uint local_34;
  int local_30;
  uint local_2c;
  int local_28;
  uint local_24;
  int local_20;
  uint local_1c;
  int local_18;
  bool local_14;

  local_14 = false;
  mouse_poll(&g_space_mouse);
  local_28 = 0;
  space_flight_keys((FlightControlState *)(*(int *)&g_Combat_211380->field_0xc + 0x15c));
  for (local_1c = 0; local_1c < *param_1; local_1c = local_1c + 1) {
    if ((((*(int *)(param_1[1] + local_1c * 0x54 + 4) < g_space_mouse_x) && (*(int *)(param_1[1] + local_1c * 0x54 + 8) < g_space_mouse_y)) && (g_space_mouse_x < *(int *)(param_1[1] + local_1c * 0x54 + 0xc))) && ((g_space_mouse_y < *(int *)(param_1[1] + local_1c * 0x54 + 0x10) && (*(signed char *)(param_1[1] + local_1c * 0x54) != (signed char)'\0')))) {
      local_28 = param_1[1] + local_1c * 0x54;
      if (*(signed char *)(param_1[1] + local_1c * 0x54 + 0x48) != (signed char)'\0') {
        (**(code **)(local_1c * 0x54 + param_1[1] + 0x4c)) (*(undefined4 *)(param_1[1] + local_1c * 0x54 + 0x20));
      }
      if (*(int *)(local_28 + 0x34) != 0) {
        (**(code **)(local_28 + 0x34))(local_28);
      }
      if (*(int *)(local_28 + 0x1c) == 1) {
        break;
      }
    }
  }
  if ((!!(g_space_mouse_btn_b)) || (!!(g_space_mouse_btn_a))) {
    if (local_28 != 0) {
      if (*(int *)(local_28 + 0x28) < g_game_clock) {
        if (*(int *)(local_28 + 0x24) != 0) {
          units_control_audio(*(undefined4 *)(local_28 + 0x24),1,8,0,shiploop_get_dat_102ac4());
        }
        if (*(int *)(local_28 + 0x38) != 0) {
          (**(code **)(local_28 + 0x38))(*(undefined4 *)(local_28 + 0x20));
        }
        if (*(int *)(local_28 + 0x44) != 0) {
          screenio_undefined_item_type(local_28);
        }
        if (*(int *)(local_28 + 0x3c) != 0) {
          (**(code **)(local_28 + 0x3c))(*(undefined4 *)(local_28 + 0x20));
        }
        if (*(int *)(local_28 + 0x40) != 0) {
          (**(code **)(local_28 + 0x40))(*(undefined4 *)(local_28 + 0x20));
        }
        local_14 = *(int *)(local_28 + 0x1c) == 5;
        if (local_14) {
          g_space_init_mode = util_288ff(*(undefined4 *)(local_28 + 0x20));
        }
        if (*(int *)(local_28 + 0x1c) == 1) {
          *(int *)(local_28 + 0x28) = g_game_clock + 0x48;
        }
        if ((g_space_init_mode == 4) && (*(int *)(local_28 + 0x1c) == 1)) {
          *(int *)(local_28 + 0x28) = g_game_clock + 0x24;
        }
        g_space_mouse_btn_b = '\0';
        g_space_mouse_btn_c = '\0';
        g_space_click_pending = 0;
      }
      else {
        mouse_clear_buttons(&g_space_mouse);
      }
    }
    else {
      if ((*(signed char *)(g_space_env_ptr + 0x74) != (signed char)'\0')) {
        local_24 = spcutil_84f9c(&g_space_mouse);
        if ((local_24 != 0xffffffff)) {
          geoload_select_target(local_24);
        }
      }
      if ((!!(g_space_mouse_btn_c)) || (!!(g_space_mouse_btn_a))) {
        g_space_mouse_btn_b = '\0';
        g_space_mouse_btn_c = '\0';
        g_space_click_pending = 0;
      }
    }
  }
  for (local_1c = 0; local_1c < *param_1; local_1c = local_1c + 1) {
    if ((*(int *)(param_1[1] + local_1c * 0x54 + 0x1c) == 1)) {
      local_20 = button_release_if_due(*(undefined4 *)(param_1[1] + local_1c * 0x54 + 0x20));
      local_2c = g_space_flags;
      if ((!!(local_20))) {
        if (local_1c == 0) {
          if (((g_space_flags & 1) != 0) && ((g_space_flags & 2) == 0)) {
            mech_engineering_reduced();
          }
          g_reactor_warning_active = 1;
          g_space_mode = 0;
          local_14 = true;
        }
        else if (local_1c == 1) {
          if ((*(int *)&g_Combat_211380->field_0xc == 0) || (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x24) != 0)) {
            g_space_mode = 0x1fe;
            g_reactor_warning_active = 1;
            local_14 = true;
          }
          else if ((g_space_flags & 2) != 0) {
            g_reactor_warning_active = 1;
            g_space_mode = 9;
            local_14 = true;
          }
          else {
            g_space_flags = g_space_flags | 8;
            if ((local_2c & 1) != 0) {
              cpputils_clear_screen(0);
              cpputils_show_picture("eng00a.pic",0x61);
              awayteam_update_span_bounds(0,0,0x27f,0x1df);
              local_34 = mech_run_engineering_panels();
            }
            else {
              local_34 = mech_engineering_frame();
            }
            if (local_34 == 0) {
              g_reactor_warning_active = 1;
              g_space_mode = 0;
              local_14 = true;
            }
            else if ((local_34 & 0xfe) == 0xfe) {
              g_space_mode = local_34;
              g_reactor_warning_active = 1;
              local_14 = true;
            }
            else {
              cpputils_clear_screen(0);
              cpputils_show_picture("spc00a.pic",0x61);
              awayteam_update_span_bounds(0,0,0x27f,0x1df);
              units_control_audio("ENTERPRI.RAC",0,8,1,shiploop_get_dat_102ac4());
              g_flight_flag_c = 1;
            }
          }
        }
      }
    }
    if (((*(int *)(param_1[1] + local_1c * 0x54 + 0x1c) == 7) && (!!(toggle_release_if_due(*(undefined4 *)(param_1[1] + local_1c * 0x54 + 0x20))))) && (local_1c == 0x22)) {
      mech_6b9c3(*(undefined4 *)(g_space_env_ptr + 0x90));
    }
  }
  return (int)(local_14);
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x8337f, 114 bytes. */
void spcutil_8337f(Menu *param_1)

{
  if (param_1 != (Menu *)0x0) {
    awayteam_save_draw_state();
    awayteam_select_font(2);
    cpputils_fill_rect(0,0x10a,0x133,0x125,0);
    thunk_FUN_00033e06(0,0x117,param_1);
    awayteam_update_span_bounds(0,0x10a,0x133,0x125);
    awayteam_restore_draw_state();
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x833f1, 69 bytes. */
void spcutil_833f1(void)

{
  cpputils_fill_rect(0x7d,0x12e,0x1dd,0x1da,0);
  awayteam_update_span_bounds(0x7d,0x12e,0x1dd,0x1da);
  return;
}

/** Control indices and temporary resources used while preparing the combat panels. */
struct CombatPanelInitFrame {
  unsigned int control_index;
  unsigned int panel_index;
  char *text_storage;
  int next_control;
  unsigned char *indicator;
};

void *_ncalloc(size_t size, const char *tag, const char *file, int line);

/** One screenio control record in the DOS combat interface. */
struct CombatPanelControl {
  char data[0x54];
};

/** Count and storage for the controls attached to one combat panel. */
struct CombatPanelPage {
  unsigned int control_count;
  CombatPanelControl *controls;
  char reserved[8];
};

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define combat_panel_address(index) ((index) * 0x10 + (DAT_001896a4 + 0x14))
/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define combat_panel_pages ((CombatPanelPage *)(DAT_001896a4 + 0x14))

/** Binds the combat panel controls to their loaded art and initializes their default state.
 *  @note DOS VA 0x83436, 6304 bytes.
 */
unsigned char spcutil_initialize_combat_panels(void)
{
  CombatPanelInitFrame frame;

  frame.next_control = 0;
  *(undefined **)(g_space_env_ptr + 0x90) = &g_space_panel_90;
  *(undefined **)(g_space_env_ptr + 0x8c) = &g_space_panel_8c;
  *(undefined **)(g_space_env_ptr + 0x84) = &g_scanner_row_table;
  *(undefined **)(g_space_env_ptr + 0x88) = &g_space_panel_88;
  *(undefined4 *)(g_space_env_ptr + 0x80) = 0;
  *(undefined **)(g_space_env_ptr + 0x7c) = &g_space_panel_7c;
  *(undefined **)(g_space_env_ptr + 0x78) = &g_space_panel_78;
  *(undefined **)(g_space_env_ptr + 0x94) = &g_space_panel_94;
  *(undefined **)(g_space_env_ptr + 0x98) = &g_space_panel_98;
  *(undefined **)(g_space_env_ptr + 0x9c) = &g_space_panel_9c;
  *(undefined **)(g_space_env_ptr + 0xa0) = &g_space_panel_a0;
  *(undefined4 *)(g_space_env_ptr + 0x14) = 0x2c;
  *(undefined4 *)(g_space_env_ptr + 0x24) = 0x2d;
  *(undefined4 *)(g_space_env_ptr + 0x34) = 0x22;
  *(undefined4 *)(g_space_env_ptr + 0x44) = 0x29;
  *(undefined4 *)(g_space_env_ptr + 0x54) = 0x28;
  *(undefined4 *)(g_space_env_ptr + 100) = 0x23;
  for (frame.panel_index = 0; frame.panel_index < 6; frame.panel_index++) {
    combat_panel_pages[frame.panel_index].controls =
         (CombatPanelControl *)_ncalloc(combat_panel_pages[frame.panel_index].control_count * sizeof(CombatPanelControl),
                  "Screen","..\\space\\spcutil.cpp",0x3b3);
    if (combat_panel_pages[frame.panel_index].controls == 0) {
      mono_print("%s\n","Out of memory!");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\spcutil.cpp",0x3b6);
      sttng_fatal_error(0,"Out of memory!",config_error_exit_code());
    }
    for (frame.control_index = 0; frame.control_index < combat_panel_pages[frame.panel_index].control_count;
        frame.control_index = frame.control_index + 1) {
      util_28834(&combat_panel_pages[frame.panel_index].controls[frame.control_index]);
    }
  }
  // Bind panel records to art already loaded in the combat resource table.
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x38) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xa4);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x3c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xa0);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x78) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xac);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x7c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xa8);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x6f8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xb4);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x6fc) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xb0);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0xb8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xd0);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0xbc) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xd4);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0xf8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xd8);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0xfc) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xdc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x138) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x48);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x13c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x4c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x178) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x90);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x17c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x94);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x1b8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x50);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x1bc) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x54);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x1f8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x58);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x1fc) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x5c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x238) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x60);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x23c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 100);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x278) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x68);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x27c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x6c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x2b8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x70);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 700) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x74);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x2f8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x78);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x2fc) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x7c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x338) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x80);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x33c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x84);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x378) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x88);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x37c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x8c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x3b8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x148);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x3bc) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x144);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x3f8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xf0);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x3fc) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xec);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x438) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xf8);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x43c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xf4);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x478) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x98);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x47c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x9c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x4b8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x4bc) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x28);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x4f8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x20);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x4fc) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x2c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x538) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x24);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x53c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x30);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x578) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x14);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x57c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x5b8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x18);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x5bc) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x10);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x5f8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x104);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x5fc) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x100);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x638) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x150);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x63c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x14c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x678) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x198);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x67c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x19c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x6b8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1a0);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x8c) + 0x6bc) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1a4);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa0) + 0x38) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1c0);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa0) + 0x3c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1bc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa0) + 0x90) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1c0);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa0) + 0x94) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1bc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa0) + 0xe8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1c0);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa0) + 0xec) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1bc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa0) + 0x140) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1c0);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa0) + 0x144) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1bc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa0) + 0x198) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1c0);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa0) + 0x19c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1bc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa0) + 0x1f0) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1c0);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa0) + 500) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1bc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa0) + 0x248) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1c0);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa0) + 0x24c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1bc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 4) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x124);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x120);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0xc) = 0;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0x44) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x13c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0x48) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x138);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0x4c) = 1;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0x84) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x11c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0x88) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x118);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0x8c) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0xc4) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x114);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 200) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x110);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0xcc) = 3;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0x104) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x134);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0x108) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x130);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0x10c) = 4;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0x144) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 300);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0x148) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x128);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x7c) + 0x14c) = 5;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x30) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xc4);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x34) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 200);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x38) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xcc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x3c) = 0;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x70) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xc4);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x74) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 200);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x78) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xcc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x7c) = 1;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xb0) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xc4);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xb4) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 200);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xb8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xcc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xbc) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xf0) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xc4);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xf4) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 200);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xf8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xcc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0xfc) = 0;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x130) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xc4);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x134) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 200);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x138) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xcc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x13c) = 1;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x170) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xc4);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x174) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 200);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x178) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xcc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x17c) = 2;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1b0) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xe0);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1b4) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xe4);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1b8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xe8);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1bc) = 0;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1f0) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xe0);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 500) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xe4);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1f8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0xe8);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x94) + 0x1fc) = 1;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x90) + 0x48) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x44);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x90) + 0x4c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x40);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x90) + 0x60) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x3c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x90) + 100) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x38);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x88) + 0x28) = 0;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x88) + 0x58) = 0;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x88) + 0x88) = 0;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x88) + 0xb8) = 0;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x88) + 0xe8) = 0;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x88) + 0x118) = 0;
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x88) + 0x148) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x184);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x88) + 0x178) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x184);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x78) + 0x34) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 8);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x78) + 0x50) = **(undefined4 **)(g_space_env_ptr + 0xc);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x78) + 0x6c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 4);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x78) + 0x88) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x10c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x78) + 0xa4) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x108);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x78) + 0xc0) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x140);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x78) + 0xdc) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 500);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x78) + 0xf8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x34);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x78) + 0x114) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x1a8);
  frame.text_storage = (char *)_ncalloc(0x3b1,"POOL","..\\space\\spcutil.cpp",0x467);
  for (frame.control_index = 0; frame.control_index < 0x15; frame.control_index++) {
    *(void **)(*(int *)(g_space_env_ptr + 0x84) + frame.control_index * 0x14 + 0x10) =
         frame.text_storage + frame.control_index * 0x2d;
  }
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x98) + 0x98) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x17c);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x98) + 0x9c) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x180);
  if (((g_Combat_211380 != (Combat *)0x0) && (*(int *)&g_Combat_211380->field_0xc != 0))) {
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x98) + 0xa0) =
         *(undefined4 *)&g_Combat_211380->field_0xc;
  }
  else {
    *(undefined4 *)(*(int *)(g_space_env_ptr + 0x98) + 0xa0) = 0;
  }
  for (frame.control_index = 0; frame.control_index < 6; frame.control_index++) {
    frame.next_control = 0;
    *(undefined1 *)(*(int *)(g_space_env_ptr + 0x7c) + frame.control_index * 0x40) = 0;
    screenio_29b70(combat_panel_address(frame.control_index),0,1,&frame.next_control);
    screenio_other_screen_selection(combat_panel_address(frame.control_index),0,5,&frame.next_control);
    screenio_debug_tristate(combat_panel_address(frame.control_index),0,7,&frame.next_control);
    screenio_2a7cb(combat_panel_address(frame.control_index),0xf,&frame.next_control);
    screenio_2a7cb(combat_panel_address(frame.control_index),0x10,&frame.next_control);
    screenio_2a7cb(combat_panel_address(frame.control_index),0x11,&frame.next_control);
    screenio_2a7cb(combat_panel_address(frame.control_index),0xe,&frame.next_control);
    screenio_2a7cb(combat_panel_address(frame.control_index),0x18,&frame.next_control);
    screenio_2a0a1(combat_panel_address(frame.control_index),0,4,&frame.next_control);
    screenio_29b70(combat_panel_address(frame.control_index),0x19,0x1a,&frame.next_control);
    screenio_2a7cb(combat_panel_address(frame.control_index),0x1b,&frame.next_control);
    *(undefined4 *)(*(int *)(frame.control_index * 0x10 + g_space_env_ptr + 0x18) + 0x660) =
         **(undefined4 **)(g_space_env_ptr + 0xa4);
    *(undefined4 *)(*(int *)(g_space_env_ptr + frame.control_index * 0x10 + 0x18) + 0x24) =
         *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa4) + 8);
    *(undefined4 *)(*(int *)(g_space_env_ptr + frame.control_index * 0x10 + 0x18) + 0x564) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + frame.control_index * 0x10 + 0x18) + 0x5b8) = 0;
    *(undefined4 *)(*(int *)(g_space_env_ptr + frame.control_index * 0x10 + 0x18) + 0x8ac) =
         **(undefined4 **)(g_space_env_ptr + 0xa4);
    *(undefined4 *)(*(int *)(frame.control_index * 0x10 + g_space_env_ptr + 0x18) + 0x900) =
         **(undefined4 **)(g_space_env_ptr + 0xa4);
  }
  // The first 29 controls are common to all six panels.
  frame.next_control = 0x1d;
  screenio_29b70(g_space_env_ptr + 0x14,2,3,&frame.next_control);
  screenio_debug_gauge(g_space_env_ptr + 0x14,0,5,&frame.next_control);
  screenio_debug_pic(g_space_env_ptr + 0x14,9,&frame.next_control);
  screenio_29e6a(g_space_env_ptr + 0x14,10,0xf,&frame.next_control);
  weapons_gauge_init_percent(*(undefined4 *)(g_space_env_ptr + 0x88),0xd);
  weapons_gauge_init_percent(*(int *)(g_space_env_ptr + 0x88) + 0x30,0xe);
  weapons_gauge_init_percent(*(int *)(g_space_env_ptr + 0x88) + 0x60,0xf);
  weapons_gauge_init_percent(*(int *)(g_space_env_ptr + 0x88) + 0x90,0x10);
  weapons_gauge_init_percent(*(int *)(g_space_env_ptr + 0x88) + 0xc0,0x11);
  weapons_gauge_init_percent(*(int *)(g_space_env_ptr + 0x88) + 0xf0,0x12);
  frame.next_control = 0x1d;
  screenio_debug_pic(g_space_env_ptr + 0x24,1,&frame.next_control);
  screenio_29f96(g_space_env_ptr + 0x24,9,&frame.next_control);
  screenio_debug_pic(g_space_env_ptr + 0x24,2,&frame.next_control);
  screenio_debug_pic(g_space_env_ptr + 0x24,3,&frame.next_control);
  screenio_29b70(g_space_env_ptr + 0x24,4,0xd,&frame.next_control);
  screenio_debug_gauge(g_space_env_ptr + 0x24,6,7,&frame.next_control);
  weapons_gauge_init_tenths(*(int *)(g_space_env_ptr + 0x88) + 0x120,0x13);
  weapons_gauge_init_tenths(*(int *)(g_space_env_ptr + 0x88) + 0x150,0x14);
  screenio_2ab93(g_space_env_ptr + 0x24,0x21,0x2a);
  frame.next_control = 0x1d;
  screenio_debug_sensor(g_space_env_ptr + 0x34,1,&frame.next_control);
  screenio_debug_pic(g_space_env_ptr + 0x34,4,&frame.next_control);
  screenio_2a0a1(g_space_env_ptr + 0x34,5,7,&frame.next_control);
  frame.next_control = 0x1d;
  screenio_debug_pic(g_space_env_ptr + 0x44,5,&frame.next_control);
  screenio_debug_pic(g_space_env_ptr + 0x44,6,&frame.next_control);
  screenio_2a7cb(g_space_env_ptr + 0x44,0x12,&frame.next_control);
  screenio_2a7cb(g_space_env_ptr + 0x44,0x13,&frame.next_control);
  screenio_2a7cb(g_space_env_ptr + 0x44,0x14,&frame.next_control);
  screenio_debug_toggle(g_space_env_ptr + 0x44,0,&frame.next_control);
  *(undefined1 *)(*(int *)(frame.control_index * 0x10 + g_space_env_ptr + 0x18) + 0xb54) =
       *(undefined1 *)(g_space_env_ptr + 0x75);
  screenio_debug_hilight(g_space_env_ptr + 0x44,0,4,&frame.next_control);
  screenio_debug_pic(g_space_env_ptr + 0x44,8,&frame.next_control);
  *(undefined4 *)(*(int *)(g_space_env_ptr + 0x48) + 0xaf8) =
       *(undefined4 *)(*(int *)(g_space_env_ptr + 0xa4) + 0x18);
  screenio_2ab93(g_space_env_ptr + 0x44,0x23,0x27);
  frame.next_control = 0x1d;
  screenio_debug_pic(g_space_env_ptr + 0x54,7,&frame.next_control);
  screenio_debug_txtbutton(g_space_env_ptr + 0x54,0,6,&frame.next_control);
  screenio_29b70(g_space_env_ptr + 0x54,0x15,0x17,&frame.next_control);
  frame.next_control = 0x1d;
  screenio_debug_sensor(g_space_env_ptr + 100,0,&frame.next_control);
  screenio_debug_pic(g_space_env_ptr + 100,4,&frame.next_control);
  screenio_2a0a1(g_space_env_ptr + 100,5,8,&frame.next_control);
  anim_78e8c();
  for (frame.control_index = 0; frame.control_index < 5; frame.control_index++) {
    frame.indicator = *(unsigned char **)(*(int *)(g_space_env_ptr + 0x48) + (frame.control_index + 0x23) * 0x54 + 0x20);
    *frame.indicator = 0;
  }
  return 1;
}

#undef combat_panel_pages
#undef combat_panel_address

#ifndef HAVE_NEW_resmgr_21aa9_10
#define HAVE_NEW_resmgr_21aa9_10 1
struct NEW_resmgr_21aa9_10 { char pad[16]; NEW_resmgr_21aa9_10(...); };
#endif
void spcutil_84cd6(void)

{
  short sVar1;
  Menu *self;
  uint local_20;
  void *pvVar2;

  if (g_space_flag_dfc != 0) {
    if (g_space_flag_dfc != 0) {
      self = (Menu *)resmgr_free_entry_data(g_space_flag_dfc,0);
      util_free(self);
    }
    g_space_flag_dfc = 0;
  }
  g_space_flag_dfc = (undefined4)new("..\\space\\spcutil.cpp",0x542) NEW_resmgr_21aa9_10("SPACE.MRG");
  sVar1 = phasanim_42d80(g_space_flag_dfc);
  pvVar2 = _ncalloc((int)sVar1 << 2,"BITMAPS","..\\space\\spcutil.cpp",0x546);
  *(void **)(g_space_env_ptr + 0xc) = pvVar2;
  if (*(int *)(g_space_env_ptr + 0xc) == 0) {
    mono_print("%s\n","Out of memory!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\spcutil.cpp",0x549);
    sttng_fatal_error(0,"Out of memory!",config_error_exit_code());
  }
  for (local_20 = 0; local_20 < (uint)(int)sVar1; local_20 = local_20 + 1) {
    *(int *)(*(int *)(g_space_env_ptr + 0xc) + local_20 * 4) = resmgr_entry_ptr(g_space_flag_dfc,(int)(short)local_20);
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x84e3d, 136 bytes. */
void spcutil_84e3d(void)

{
  if (*(int *)(g_space_env_ptr + 0xc) != 0) {
    sprite_free(*(undefined4 *)(g_space_env_ptr + 0xc),"..\\space\\spcutil.cpp",0x556);
  }
  *(undefined4 *)(g_space_env_ptr + 0xc) = 0;
  if (g_space_flag_dfc != 0) {
    if (g_space_flag_dfc != 0) {
      util_free(((Menu *)resmgr_free_entry_data(g_space_flag_dfc,0)));
    }
  }
  g_space_flag_dfc = 0;
  return;
}

void spcutil_84ec5(void)

{
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 local_14;
  
  local_20 = 0;
  local_1c = 0;
  local_18 = 0x27f;
  local_14 = 0x1df;
  awayteam_35064(&local_20);
  dbgmenu_tools_memory_sanity_check();
  cpputils_show_picture("spc00a.pic",1);
  *(undefined1 *)(g_space_env_ptr + 0x74) = 1;
  g_menu_rect_x0 = 0x13f;
  g_menu_rect_y0 = 0x17;
  g_menu_rect_x1 = 0x27f;
  g_menu_rect_y1 = 0xf3;
  g_menu_icon_w = 0x140;
  g_menu_icon_h = 0xdc;
  g_space_init_const = 0x3abf;
  help_9a6cf();
  awayteam_update_span_bounds(0,0,0x27f,0x1df);
  sprite_2769f();
  mono_clear();
  runtime_b1b79(g_game_clock & 0xff);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x84f9c, 187 bytes. */
uint spcutil_84f9c(int param_1)

{
  int local_20;
  uint local_1c;
  int local_18;
  int local_14;

  for (local_1c = 0;  true ; local_1c++) {
    if (local_1c < *(uint * )g_Combat_211380) {
      local_18 = *(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_1c * 4) + 0x71c);
      local_14 = *(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_1c * 4) + 0x720);
      if (((local_18 + -8 < *(int * )(param_1 + 0xc)) && (*(int * )(param_1 + 0xc) < local_18 + 8)) && (local_14 + -8 < *(int * )(param_1 + 0x10))) {
        if (*(int * )(param_1 + 0x10) < local_14 + 8) {
          break;
        }
      }
    }
    else {
      return 0xffffffff;
    }
  }
  return local_1c;
}
