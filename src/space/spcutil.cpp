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
#include "space_env.h"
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
  int local_18;

  local_24 = true;
  if ((g_space_init_mode < 0) || (5 < (int)g_space_init_mode)) {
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
    *(undefined1 * )(g_space_init_mode * 0x40 + *(int * )(g_space_env_ptr + 0x7c)) = 1;
    spcutil_833f1();
    if (g_space_init_mode == 1) {
      runtime_b0b03(*(undefined4 *)(*(int *)(*(int *)(g_space_env_ptr + 0x28) + 0x9f8) + 0x10),"%-2d", g_space_saved_block / 0x2e);
    }
    panel_draw(local_1c);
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
      if (*(int * ) & g_Combat_211380->field_0x4 != 0) {
        if ((*(float * ) & g_space_threshold_a) < runtime_b81ec((float * )(*(int * ) & g_Combat_211380->field_0x4 + 300),(float * )(*(int * ) & g_Combat_211380->field_0xc + 300))) {
          stars_class_cue();
        }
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
  int local_1c;
  uint local_18;
  int local_20;

  local_18 = true;
  if (((*(int *)&g_Combat_211380->field_0xc == 0) || ((*(unsigned *)(*(int *)&g_Combat_211380->field_0xc + 0x28) & 0x80) != 0)) || (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x24) != 0)) {
    {
      local_18 = false;
    }
  }
  for (local_1c = 0; local_1c < *(uint *)g_Combat_211380; local_1c++) {
    geoload_update_ship(*(undefined4 *)(&g_Combat_211380->field_0x10 + local_1c * 4));
  }
  if (*(int * ) & g_Combat_211380->field_0x4 != 0) {
    if ((*(float * ) & g_space_threshold_b) < runtime_b81ec((float * )(*(int * ) & g_Combat_211380->field_0x4 + 300),(float * )(*(int * ) & g_Combat_211380->field_0xc + 300))) {
      stars_class_cue();
    }
  }
  {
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
  }
  return;
  {
    int local_14;
  }
}

unsigned char spcutil_82e27(uint *param_1)

{
  uint local_34;
  int local_30;
  uint local_24;
  int local_28;
  uint local_2c;
  int local_20;
  uint local_1c;
  int local_18;
  bool local_14;

  local_14 = false;
  mouse_poll(&g_space_mouse);
  local_28 = 0;
  space_flight_keys((FlightControlState *)(*(int *)&g_Combat_211380->field_0xc + 0x15c));
  for (local_1c = 0; local_1c < *param_1; local_1c++) {
    if ((((g_space_mouse_x > *(int * )(param_1[1] + local_1c * 0x54 + 4)) && (g_space_mouse_y > *(int * )(param_1[1] + local_1c * 0x54 + 8))) && (g_space_mouse_x < *(int * )(param_1[1] + local_1c * 0x54 + 0xc))) && ((g_space_mouse_y < *(int * )(param_1[1] + local_1c * 0x54 + 0x10) && (*(signed char * )(param_1[1] + local_1c * 0x54) != (signed char)'\0')))) {
      local_28 = param_1[1] + local_1c * 0x54;
      if (*(signed char *)(param_1[1] + local_1c * 0x54 + 0x48) != (signed char)'\0') {
        (**(code * *)(0x4c + param_1[1] + local_1c * 0x54)) (*(undefined4 *)(param_1[1] + local_1c * 0x54 + 0x20));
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
  for (local_1c = 0; local_1c < *param_1; local_1c++) {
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
  g_space->lights = (PanelLight *)&g_space_panel_90;
  g_space->buttons = (PanelButton *)&g_space_panel_8c;
  g_space->scanner_rows = (PanelTextRow *)&g_scanner_row_table;
  g_space->gauges = (PanelGauge *)&g_space_panel_88;
  g_space->unknown_80 = 0;
  g_space->tabs = (PanelTab *)&g_space_panel_7c;
  g_space->pictures = (PanelPicture *)&g_space_panel_78;
  g_space->cyclers = (PanelCycler *)&g_space_panel_94;
  g_space->scanner = (PanelScanner *)&g_space_panel_98;
  g_space->unknown_9c = (void *)&g_space_panel_9c;
  g_space->tab_buttons = (PanelTabButton *)&g_space_panel_a0;
  g_space->panels[0].control_count = 0x2c;
  g_space->panels[1].control_count = 0x2d;
  g_space->panels[2].control_count = 0x22;
  g_space->panels[3].control_count = 0x29;
  g_space->panels[4].control_count = 0x28;
  g_space->panels[5].control_count = 0x23;
  for (frame.panel_index = 0; frame.panel_index < 6; frame.panel_index++) {
    g_space->panels[frame.panel_index].controls = (PanelControl *)_ncalloc(g_space->panels[frame.panel_index].control_count * sizeof(PanelControl),
                  "Screen","..\\space\\spcutil.cpp",0x3b3);
    if (g_space->panels[frame.panel_index].controls == 0) {
      mono_print("%s\n","Out of memory!");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\spcutil.cpp",0x3b6);
      sttng_fatal_error(0,"Out of memory!",config_error_exit_code());
    }
    for (frame.control_index = 0; frame.control_index < g_space->panels[frame.panel_index].control_count;
        frame.control_index++) {
      util_28834(&g_space->panels[frame.panel_index].controls[frame.control_index]);
    }
  }
  // Bind panel records to art already loaded in the combat resource table.
  g_space->buttons[0].released = g_space->art[41];
  g_space->buttons[0].pressed = g_space->art[40];
  g_space->buttons[1].released = g_space->art[43];
  g_space->buttons[1].pressed = g_space->art[42];
  g_space->buttons[27].released = g_space->art[45];
  g_space->buttons[27].pressed = g_space->art[44];
  g_space->buttons[2].released = g_space->art[52];
  g_space->buttons[2].pressed = g_space->art[53];
  g_space->buttons[3].released = g_space->art[54];
  g_space->buttons[3].pressed = g_space->art[55];
  g_space->buttons[4].released = g_space->art[18];
  g_space->buttons[4].pressed = g_space->art[19];
  g_space->buttons[5].released = g_space->art[36];
  g_space->buttons[5].pressed = g_space->art[37];
  g_space->buttons[6].released = g_space->art[20];
  g_space->buttons[6].pressed = g_space->art[21];
  g_space->buttons[7].released = g_space->art[22];
  g_space->buttons[7].pressed = g_space->art[23];
  g_space->buttons[8].released = g_space->art[24];
  g_space->buttons[8].pressed = g_space->art[25];
  g_space->buttons[9].released = g_space->art[26];
  g_space->buttons[9].pressed = g_space->art[27];
  g_space->buttons[10].released = g_space->art[28];
  g_space->buttons[10].pressed = g_space->art[29];
  g_space->buttons[11].released = g_space->art[30];
  g_space->buttons[11].pressed = g_space->art[31];
  g_space->buttons[12].released = g_space->art[32];
  g_space->buttons[12].pressed = g_space->art[33];
  g_space->buttons[13].released = g_space->art[34];
  g_space->buttons[13].pressed = g_space->art[35];
  g_space->buttons[14].released = g_space->art[82];
  g_space->buttons[14].pressed = g_space->art[81];
  g_space->buttons[15].released = g_space->art[60];
  g_space->buttons[15].pressed = g_space->art[59];
  g_space->buttons[16].released = g_space->art[62];
  g_space->buttons[16].pressed = g_space->art[61];
  g_space->buttons[17].released = g_space->art[38];
  g_space->buttons[17].pressed = g_space->art[39];
  g_space->buttons[18].released = g_space->art[7];
  g_space->buttons[18].pressed = g_space->art[10];
  g_space->buttons[19].released = g_space->art[8];
  g_space->buttons[19].pressed = g_space->art[11];
  g_space->buttons[20].released = g_space->art[9];
  g_space->buttons[20].pressed = g_space->art[12];
  g_space->buttons[21].released = g_space->art[5];
  g_space->buttons[21].pressed = g_space->art[3];
  g_space->buttons[22].released = g_space->art[6];
  g_space->buttons[22].pressed = g_space->art[4];
  g_space->buttons[23].released = g_space->art[65];
  g_space->buttons[23].pressed = g_space->art[64];
  g_space->buttons[24].released = g_space->art[84];
  g_space->buttons[24].pressed = g_space->art[83];
  g_space->buttons[25].released = g_space->art[102];
  g_space->buttons[25].pressed = g_space->art[103];
  g_space->buttons[26].released = g_space->art[104];
  g_space->buttons[26].pressed = g_space->art[105];
  g_space->tab_buttons[0].released = g_space->art[112];
  g_space->tab_buttons[0].pressed = g_space->art[111];
  g_space->tab_buttons[1].released = g_space->art[112];
  g_space->tab_buttons[1].pressed = g_space->art[111];
  g_space->tab_buttons[2].released = g_space->art[112];
  g_space->tab_buttons[2].pressed = g_space->art[111];
  g_space->tab_buttons[3].released = g_space->art[112];
  g_space->tab_buttons[3].pressed = g_space->art[111];
  g_space->tab_buttons[4].released = g_space->art[112];
  g_space->tab_buttons[4].pressed = g_space->art[111];
  g_space->tab_buttons[5].released = g_space->art[112];
  g_space->tab_buttons[5].pressed = g_space->art[111];
  g_space->tab_buttons[6].released = g_space->art[112];
  g_space->tab_buttons[6].pressed = g_space->art[111];
  g_space->tabs[0].released = g_space->art[73];
  g_space->tabs[0].pressed = g_space->art[72];
  g_space->tabs[0].panel = 0;
  g_space->tabs[1].released = g_space->art[79];
  g_space->tabs[1].pressed = g_space->art[78];
  g_space->tabs[1].panel = 1;
  g_space->tabs[2].released = g_space->art[71];
  g_space->tabs[2].pressed = g_space->art[70];
  g_space->tabs[2].panel = 2;
  g_space->tabs[3].released = g_space->art[69];
  g_space->tabs[3].pressed = g_space->art[68];
  g_space->tabs[3].panel = 3;
  g_space->tabs[4].released = g_space->art[77];
  g_space->tabs[4].pressed = g_space->art[76];
  g_space->tabs[4].panel = 4;
  g_space->tabs[5].released = g_space->art[75];
  g_space->tabs[5].pressed = g_space->art[74];
  g_space->tabs[5].panel = 5;
  g_space->cyclers[0].states[0] = g_space->art[49];
  g_space->cyclers[0].states[1] = g_space->art[50];
  g_space->cyclers[0].states[2] = g_space->art[51];
  g_space->cyclers[0].unknown_3c = 0;
  g_space->cyclers[1].states[0] = g_space->art[49];
  g_space->cyclers[1].states[1] = g_space->art[50];
  g_space->cyclers[1].states[2] = g_space->art[51];
  g_space->cyclers[1].unknown_3c = 1;
  g_space->cyclers[2].states[0] = g_space->art[49];
  g_space->cyclers[2].states[1] = g_space->art[50];
  g_space->cyclers[2].states[2] = g_space->art[51];
  g_space->cyclers[2].unknown_3c = 2;
  g_space->cyclers[3].states[0] = g_space->art[49];
  g_space->cyclers[3].states[1] = g_space->art[50];
  g_space->cyclers[3].states[2] = g_space->art[51];
  g_space->cyclers[3].unknown_3c = 0;
  g_space->cyclers[4].states[0] = g_space->art[49];
  g_space->cyclers[4].states[1] = g_space->art[50];
  g_space->cyclers[4].states[2] = g_space->art[51];
  g_space->cyclers[4].unknown_3c = 1;
  g_space->cyclers[5].states[0] = g_space->art[49];
  g_space->cyclers[5].states[1] = g_space->art[50];
  g_space->cyclers[5].states[2] = g_space->art[51];
  g_space->cyclers[5].unknown_3c = 2;
  g_space->cyclers[6].states[0] = g_space->art[56];
  g_space->cyclers[6].states[1] = g_space->art[57];
  g_space->cyclers[6].states[2] = g_space->art[58];
  g_space->cyclers[6].unknown_3c = 0;
  g_space->cyclers[7].states[0] = g_space->art[56];
  g_space->cyclers[7].states[1] = g_space->art[57];
  g_space->cyclers[7].states[2] = g_space->art[58];
  g_space->cyclers[7].unknown_3c = 1;
  g_space->lights[3].off = g_space->art[17];
  g_space->lights[3].on = g_space->art[16];
  g_space->lights[4].off = g_space->art[15];
  g_space->lights[4].on = g_space->art[14];
  g_space->gauges[0].image = 0;
  g_space->gauges[1].image = 0;
  g_space->gauges[2].image = 0;
  g_space->gauges[3].image = 0;
  g_space->gauges[4].image = 0;
  g_space->gauges[5].image = 0;
  g_space->gauges[6].image = g_space->art[97];
  g_space->gauges[7].image = g_space->art[97];
  g_space->pictures[1].image = g_space->art[2];
  g_space->pictures[2].image = g_space->art[0];
  g_space->pictures[3].image = g_space->art[1];
  g_space->pictures[4].image = g_space->art[67];
  g_space->pictures[5].image = g_space->art[66];
  g_space->pictures[6].image = g_space->art[80];
  g_space->pictures[7].image = g_space->art[125];
  g_space->pictures[8].image = g_space->art[13];
  g_space->pictures[9].image = g_space->art[106];
  frame.text_storage = (char *)_ncalloc(0x3b1,"POOL","..\\space\\spcutil.cpp",0x467);
  for (frame.control_index = 0; frame.control_index < 0x15; frame.control_index++) {
    g_space->scanner_rows[frame.control_index].text = &frame.text_storage[frame.control_index * 0x2d];
  }
  g_space->scanner->frame = g_space->art[95];
  g_space->scanner->grid = g_space->art[96];
  if (((g_Combat_211380 != (Combat *)0x0) && (*(int *)&g_Combat_211380->field_0xc != 0))) {
    g_space->scanner->combat_picture = *(void **)&g_Combat_211380->field_0xc;
  }
  else {
    g_space->scanner->combat_picture = 0;
  }
  for (frame.control_index = 0; frame.control_index < 6; frame.control_index++) {
    frame.next_control = 0;
    g_space->tabs[frame.control_index].state = 0;
    screenio_29b70(&g_space->panels[frame.control_index],0,1,&frame.next_control);
    screenio_other_screen_selection(&g_space->panels[frame.control_index],0,5,&frame.next_control);
    screenio_debug_tristate(&g_space->panels[frame.control_index],0,7,&frame.next_control);
    screenio_2a7cb(&g_space->panels[frame.control_index],0xf,&frame.next_control);
    screenio_2a7cb(&g_space->panels[frame.control_index],0x10,&frame.next_control);
    screenio_2a7cb(&g_space->panels[frame.control_index],0x11,&frame.next_control);
    screenio_2a7cb(&g_space->panels[frame.control_index],0xe,&frame.next_control);
    screenio_2a7cb(&g_space->panels[frame.control_index],0x18,&frame.next_control);
    screenio_2a0a1(&g_space->panels[frame.control_index],0,4,&frame.next_control);
    screenio_29b70(&g_space->panels[frame.control_index],0x19,0x1a,&frame.next_control);
    screenio_2a7cb(&g_space->panels[frame.control_index],0x1b,&frame.next_control);
    g_space->panels[frame.control_index].controls[19].image = g_space->images[0];
    g_space->panels[frame.control_index].controls[0].image = g_space->images[2];
    g_space->panels[frame.control_index].controls[16].image = 0;
    g_space->panels[frame.control_index].controls[17].image = 0;
    g_space->panels[frame.control_index].controls[26].image = g_space->images[0];
    g_space->panels[frame.control_index].controls[27].image = g_space->images[0];
  }
  // The first 29 controls are common to all six panels.
  frame.next_control = 0x1d;
  screenio_29b70(&g_space->panels[0],2,3,&frame.next_control);
  screenio_debug_gauge(&g_space->panels[0],0,5,&frame.next_control);
  screenio_debug_pic(&g_space->panels[0],9,&frame.next_control);
  screenio_29e6a(&g_space->panels[0],10,0xf,&frame.next_control);
  weapons_gauge_init_percent(g_space->gauges,0xd);
  weapons_gauge_init_percent(&g_space->gauges[1],0xe);
  weapons_gauge_init_percent(&g_space->gauges[2],0xf);
  weapons_gauge_init_percent(&g_space->gauges[3],0x10);
  weapons_gauge_init_percent(&g_space->gauges[4],0x11);
  weapons_gauge_init_percent(&g_space->gauges[5],0x12);
  frame.next_control = 0x1d;
  screenio_debug_pic(&g_space->panels[1],1,&frame.next_control);
  screenio_29f96(&g_space->panels[1],9,&frame.next_control);
  screenio_debug_pic(&g_space->panels[1],2,&frame.next_control);
  screenio_debug_pic(&g_space->panels[1],3,&frame.next_control);
  screenio_29b70(&g_space->panels[1],4,0xd,&frame.next_control);
  screenio_debug_gauge(&g_space->panels[1],6,7,&frame.next_control);
  weapons_gauge_init_tenths(&g_space->gauges[6],0x13);
  weapons_gauge_init_tenths(&g_space->gauges[7],0x14);
  screenio_2ab93(&g_space->panels[1],0x21,0x2a);
  frame.next_control = 0x1d;
  screenio_debug_sensor(&g_space->panels[2],1,&frame.next_control);
  screenio_debug_pic(&g_space->panels[2],4,&frame.next_control);
  screenio_2a0a1(&g_space->panels[2],5,7,&frame.next_control);
  frame.next_control = 0x1d;
  screenio_debug_pic(&g_space->panels[3],5,&frame.next_control);
  screenio_debug_pic(&g_space->panels[3],6,&frame.next_control);
  screenio_2a7cb(&g_space->panels[3],0x12,&frame.next_control);
  screenio_2a7cb(&g_space->panels[3],0x13,&frame.next_control);
  screenio_2a7cb(&g_space->panels[3],0x14,&frame.next_control);
  screenio_debug_toggle(&g_space->panels[3],0,&frame.next_control);
  g_space->panels[frame.control_index].controls[34].state = g_space->unknown_75;
  screenio_debug_hilight(&g_space->panels[3],0,4,&frame.next_control);
  screenio_debug_pic(&g_space->panels[3],8,&frame.next_control);
  g_space->panels[3].controls[33].image = g_space->images[6];
  screenio_2ab93(&g_space->panels[3],0x23,0x27);
  frame.next_control = 0x1d;
  screenio_debug_pic(&g_space->panels[4],7,&frame.next_control);
  screenio_debug_txtbutton(&g_space->panels[4],0,6,&frame.next_control);
  screenio_29b70(&g_space->panels[4],0x15,0x17,&frame.next_control);
  frame.next_control = 0x1d;
  screenio_debug_sensor(&g_space->panels[5],0,&frame.next_control);
  screenio_debug_pic(&g_space->panels[5],4,&frame.next_control);
  screenio_2a0a1(&g_space->panels[5],5,8,&frame.next_control);
  anim_78e8c();
  for (frame.control_index = 0; frame.control_index < 5; frame.control_index++) {
    frame.indicator = g_space->panels[3].controls[frame.control_index + 0x23].indicator;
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
  void *pvVar2;

  {
    Menu *self;
    uint local_20;
    int sVar1;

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
      {
        *(int *)(*(int *)(g_space_env_ptr + 0xc) + local_20 * 4) = resmgr_entry_ptr(g_space_flag_dfc,(int)(short)local_20);
      }
    }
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
  screen_set_clip(&local_20);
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
  int local_1c;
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
  {
    return local_1c;
    int local_20;
  }
}
