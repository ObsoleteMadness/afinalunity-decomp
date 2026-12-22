#define NOPROTO_vec_distance
/** @file spcutil.cpp */

#define NOPROTO_spcutil_clear_panel
#define NOPROTO_spcutil_combat_loop
#define NOPROTO_spcutil_combat_step
#define NOPROTO_spcutil_load_bitmaps
#define NOPROTO_spcutil_free_bitmaps
#define NOPROTO_spcutil_setup_screen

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
#include "resmgr.h"

/** A global read as a signed number. */
#define INT(global) (*(int *)&(global))

/** One button of a helm panel (0x54 bytes). Field use [asm] 0x82e27. */
#pragma pack(1)
struct HelmButton {
  char enabled;                     /* +0x00 */
  char field_0x1[3];
  int x0;                           /* +0x04 */
  int y0;                           /* +0x08 */
  int x1;                           /* +0x0c */
  int y1;                           /* +0x10 */
  char field_0x14[8];
  int kind;                         /* +0x1c: 1 button, 5 page switch, 7 toggle */
  int control;                      /* +0x20: the on-screen control */
  char *sound;                      /* +0x24: played by a click */
  int next_click;                   /* +0x28: game clock before which clicks are ignored */
  char field_0x2c[8];
  void (*on_over)(HelmButton *);    /* +0x34 */
  void (*on_press)(int);            /* +0x38 */
  void (*on_click)(int);            /* +0x3c */
  void (*on_release)(int);          /* +0x40 */
  int item_type;                    /* +0x44 */
  char has_hover;                   /* +0x48 */
  char field_0x49[3];
  void (*on_hover)(int);            /* +0x4c */
  int field_0x50;
};
/** The buttons of one helm page. */
struct HelmButtonList {
  uint count;
  HelmButton *items;
};
/** The buttons of the six helm pages, inside the space environment. [asm] 0x82859 */
/** The ships of the running combat. */
struct SpaceShipList {
  uint count;
  uint field_0x4[3];
  int ships[8];                     /* +0x10 */
};
struct HelmPageTable {
  char field_0x0[0x14];
  struct { HelmButtonList buttons; int field_0x8[2]; } pages[6];
};
#pragma pack()


/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */


/** Engineering environment record (freed by mech_engineering_destroy); +0xac is a toggled byte flag here. [asm] (DOS 0x1896a0) */
extern undefined4 g_engineering_env;  /**< DOS 0x1896a0 */

/** Divisor of 0x123 (1 second) that gives the shield decay time limit; > 30 ticks required. [asm] (DOS 0x210e10) */
extern undefined4 g_frame_ticks;  /**< DOS 0x210e10 */

/** Shadow VGA palette, 256 x 3 bytes (0x300). [asm] (DOS 0x20f6e8) */
extern undefined1 g_palette;  /**< DOS 0x20f6e8 */

/** Green byte of palette colour 0 (g_palette + 1). [asm] (DOS 0x20f6e9) */
extern undefined1 g_palette_c0_g;  /**< DOS 0x20f6e9 */

/** Blue byte of palette colour 0 (g_palette + 2). [asm] (DOS 0x20f6ea) */
extern undefined1 g_palette_c0_b;  /**< DOS 0x20f6ea */

/** Red byte of palette colour 0xac (g_palette + 0x204). [asm] (DOS 0x20f8ec) */
extern undefined1 g_palette_c172_r;  /**< DOS 0x20f8ec */

/** Green byte of palette colour 0xac. [asm] (DOS 0x20f8ed) */
extern undefined1 g_palette_c172_g;  /**< DOS 0x20f8ed */

/** Blue byte of palette colour 0xac. [asm] (DOS 0x20f8ee) */
extern undefined1 g_palette_c172_b;  /**< DOS 0x20f8ee */

/** Flag set to 1 in flight_combined_reactor_output. [inf] (DOS 0x210e04) */
extern undefined1 g_space_redraw;  /**< DOS 0x210e04 */

/** Flag cleared in flight_combined_reactor_output. [inf] (DOS 0x210d54) */
extern undefined1 g_space_resume_requested;  /**< DOS 0x210d54 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern undefined4 g_reactor_warning_active;  /**< DOS 0x210df8 */

/** Space combat state flags (bit 0 and bit 1 tested in space_run_combat). [inf] (DOS 0x210df4) */
extern undefined1 g_space_flags;  /**< DOS 0x210df4 */

/** Cleared during space initialisation. [inf] (DOS 0x210e08) */
extern undefined4 g_space_init_flag_a;  /**< DOS 0x210e08 */

/** Set to 3 during space initialisation. [inf] (DOS 0x210e18) */
extern undefined4 g_space_init_mode;  /**< DOS 0x210e18 */

/** Block read/written with the save game by space_save_block/bad_file_load (4 bytes). [inf] (DOS 0x210e94) */
extern undefined4 g_space_saved_block;  /**< DOS 0x210e94 */

/** Linked list of active effects, walked and freed by fx_free_ship_explosions. [inf] (DOS 0x210d88) */
extern undefined4 g_ship_explosions;  /**< DOS 0x210d88 */

/** Width of a menu icon; centred as (w >> 1) - 6. [inf] (DOS 0x16839c) */
extern undefined4 g_view_width;  /**< DOS 0x16839c */

/** Height of a menu icon. [inf] (DOS 0x1683a0) */
extern undefined4 g_view_height;  /**< DOS 0x1683a0 */

/** Left of the menu layout rectangle. [inf] (DOS 0x16838c) */
extern undefined4 g_view_left;  /**< DOS 0x16838c */

/** Right of the menu layout rectangle. [inf] (DOS 0x168394) */
extern undefined4 g_view_right;  /**< DOS 0x168394 */

/** Top of the menu layout rectangle. [inf] (DOS 0x168390) */
extern undefined4 g_view_top;  /**< DOS 0x168390 */

/** Bottom of the menu layout rectangle. [inf] (DOS 0x168398) */
extern undefined4 g_view_bottom;  /**< DOS 0x168398 */

/** Scanner row/entry table used by scanner_draw_readout and scanner_draw_shields. [inf] (DOS 0x166434) */
extern undefined1 g_scanner_row_table;  /**< DOS 0x166434 */

/** Non-zero when the dorsal/fore scanner is active. [inf] (DOS 0x167eec) */
extern undefined4 g_scanner_dorsal_active;  /**< DOS 0x167eec */

/** Game clock at the last spcutil_combat_loop update. [inf] (DOS 0x210e0c) */
extern undefined4 g_space_last_tick;  /**< DOS 0x210e0c */

/** Float ratio computed by spcutil_combat_loop. [inf] (DOS 0x210e00) */
extern undefined4 g_frame_seconds;  /**< DOS 0x210e00 */

/** Float divisor used for g_frame_seconds. [inf] (DOS 0xfb7a2) */
extern undefined1 g_space_ratio_divisor;  /**< DOS 0xfb7a2 */

/** Float threshold compared with the target distance in spcutil_combat_loop. [inf] (DOS 0xfb7a6) */
extern undefined1 g_space_threshold_a;  /**< DOS 0xfb7a6 */

/** Non-zero when the space HUD state is active (spcutil_combat_loop/82ca1). [inf] (DOS 0x210e90) */
extern undefined4 g_torpedo_count;  /**< DOS 0x210e90 */

/** Float threshold compared with the target distance in spcutil_combat_step. [inf] (DOS 0xfb7aa) */
extern undefined1 g_space_threshold_b;  /**< DOS 0xfb7aa */

/** Mouse state record filled by mouse_poll in the space UI. [asm] (DOS 0x210dc4) */
extern undefined1 g_space_mouse;  /**< DOS 0x210dc4 */

/** Mouse X from g_space_mouse. [inf] (DOS 0x210dd0) */
extern undefined4 g_space_mouse_x;  /**< DOS 0x210dd0 */

/** Mouse Y from g_space_mouse. [inf] (DOS 0x210dd4) */
extern undefined4 g_space_mouse_y;  /**< DOS 0x210dd4 */

/** Mouse button B state byte. [inf] (DOS 0x210dc6) */
extern undefined1 g_space_mouse_btn_b;  /**< DOS 0x210dc6 */

/** Mouse button A state byte. [inf] (DOS 0x210dc5) */
extern undefined1 g_space_mouse_btn_a;  /**< DOS 0x210dc5 */

/** Mouse button C state byte. [inf] (DOS 0x210dc7) */
extern undefined1 g_space_mouse_btn_c;  /**< DOS 0x210dc7 */

/** Cleared once a space-screen click has been handled. [inf] (DOS 0x210dcc) */
extern undefined4 g_space_click_pending;  /**< DOS 0x210dcc */

/** Static panel table stored at space env +0x90. [dec] (DOS 0x166934) */
extern undefined1 g_space_panel_lights;  /**< DOS 0x166934 */

/** Static panel table stored at space env +0x8c. [dec] (DOS 0x166f04) */
extern undefined1 g_space_panel_buttons;  /**< DOS 0x166f04 */

/** Static panel table stored at space env +0x88. [dec] (DOS 0x16699c) */
extern undefined1 g_space_panel_gauges;  /**< DOS 0x16699c */

/** Static panel table stored at space env +0x7c. [dec] (DOS 0x166b1c) */
extern undefined1 g_space_panel_tabs;  /**< DOS 0x166b1c */

/** Static panel table stored at space env +0x78. [dec] (DOS 0x167604) */
extern undefined1 g_space_panel_pictures;  /**< DOS 0x167604 */

/** Static panel table stored at space env +0x94. [dec] (DOS 0x166734) */
extern undefined1 g_space_panel_cyclers;  /**< DOS 0x166734 */

/** Static panel table stored at space env +0x98. [dec] (DOS 0x166664) */
extern undefined1 g_space_panel_scanner;  /**< DOS 0x166664 */

/** Static panel table stored at space env +0x9c. [dec] (DOS 0x1665d8) */
extern undefined1 g_space_panel_9c;  /**< DOS 0x1665d8 */

/** Static panel table stored at space env +0xa0. [dec] (DOS 0x166c9c) */
extern undefined1 g_space_panel_tab_buttons;  /**< DOS 0x166c9c */

/** Non-zero flag tested by spcutil_load_bitmaps/84e3d. [inf] (DOS 0x210dfc) */
extern undefined4 g_space_flag_dfc;  /**< DOS 0x210dfc */

/** Constant 0x3abf stored by spcutil_setup_screen. [inf] (DOS 0x1683a4) */
extern undefined4 g_viewport_pixel_offset;  /**< DOS 0x1683a4 */
void spcutil_clear_panel(void);
float vec_distance(float *a, float *b);


int crt_sprintf(...);
int crt_srand(...);
float vec_distance(float *a, float *b);
int lib3d_frame_begin(...);
int screen_double(...);
undefined4 spcutil_combat_loop(void);
void spcutil_combat_step(void);
void spcutil_load_bitmaps(void);
void spcutil_free_bitmaps(void);
void spcutil_setup_screen(void);

/** @brief The tactical screen's main loop. */
undefined4 spcutil_combat_loop(void)
{
  char leave;
  float distance;
  int player_alive;

  HelmButtonList *buttons = 0;
  leave = 0;
  player_alive = 1;
  int i = 0;
  if (INT(g_space_init_mode) <= -1 || INT(g_space_init_mode) >= 6) {
    INT(g_space_init_mode) = 3;
  }
  g_reactor_warning_active = 0;
  g_scanner_dorsal_active = 1;
  units_control_audio("ENTERPRI.RAC",0,8,1,shiploop_get_dat_102ac4());
  mono_mouse_reset(g_engineering_env + 4);
  mouse_wait_release(g_engineering_env + 4);
  do {
    buttons = (HelmButtonList *)&g_space_env->panels[INT(g_space_init_mode)];
    util_tabs_clear(g_space_env->tabs,6);
    g_space_env->tabs[INT(g_space_init_mode)].state = 1;
    spcutil_clear_panel();
    if (INT(g_space_init_mode) == 1) {
      PanelTextRow *row = (PanelTextRow *)g_space_env->panels[1].controls[30].indicator;
      crt_sprintf(row->text,"%-2d",INT(g_space_saved_block) / 0x2e);
    }
    panel_draw((int)buttons);
    leave = 0;
    g_space_redraw = 0;
    INT(g_frame_ticks) = 0;
    INT(g_space_last_tick) = INT(g_game_clock);
    g_ui_mode = 7;
    while (1) {
      INT(g_frame_ticks) = INT(g_game_clock) - INT(g_space_last_tick);
      INT(g_space_last_tick) = INT(g_game_clock);
      INT(g_frame_ticks) = INT(g_frame_ticks) > 1 ? INT(g_frame_ticks) : 1;
      INT(g_frame_ticks) = INT(g_frame_ticks) < 0x123 ? INT(g_frame_ticks) : 0x123;
      *(float *)&g_frame_seconds = INT(g_frame_ticks) / 291.0f;
      cpputils_fill_rect(g_view_left,g_view_top,INT(g_view_right) - 1,INT(g_view_bottom) - 1,0);
      screen_mark_dirty(g_view_left,g_view_top,INT(g_view_right) - 1,INT(g_view_bottom) - 1);
      stars_update();
      lib3d_frame_begin();
      camera_update();
      for (i = 0; i < *(uint *)g_combat_state; i++) {
        geoload_update_ship(((SpaceShipList *)g_combat_state)->ships[i]);
      }
      if (*(int *)&g_combat_state->field_0xc == 0 || (((bool)(*(int *)(*(int *)&g_combat_state->field_0xc + 0x28) & 0x80)) ? 1 : 0) ||
          *(int *)(*(int *)&g_combat_state->field_0xc + 0x24) != 0) {
        player_alive = 0;
      }
      if (*(int *)&g_combat_state->field_0x4 != 0) {
        distance = vec_distance((float *)(*(int *)&g_combat_state->field_0x4 + 300),(float *)(*(int *)&g_combat_state->field_0xc + 300));
        if (distance > 110000.0f) {
          stars_class_cue();
        }
      }
      if (g_ship_explosions != 0) {
        fx_update_ship_explosions();
      }
      if (g_reactor_warning_active != 0) {
        break;
      }
      if (g_torpedo_count != 0) {
        weapons_torpedoes_update();
      }
      if (INT(g_space_init_flag_a) >= 2) {
        screen_double();
      }
      if (*(char *)&g_space_env->unknown_74 != (char)0 && player_alive != 0) {
        texture_grid_draw();
      }
      weapons_torpedo_gauges_update(g_space_init_mode);
      weapons_shield_gauges_update(g_space_init_mode);
      if (player_alive != 0 && !g_space_redraw) {
        switch (INT(g_space_init_mode)) {
          case 2:
            scanner_draw_readout(0);
            break;
          case 5:
            scanner_draw_readout(1);
            break;
          case 3:
            if (g_countdown_deadline != 0) {
              fx_update_self_destruct();
            }
            break;
          default:
            break;
        }
        scanner_draw_shields();
      }
      screen_update_frame();
      if (g_palette) {
        g_palette = 0;
        g_palette_c0_g = 0;
        g_palette_c0_b = 0;
        g_palette_c172_r = 7;
        g_palette_c172_g = 0x1d;
        g_palette_c172_b = 0x2e;
        palette_write(&g_palette,1,0);
        palette_write(&g_palette,1,0xac);
      }
      if (!leave && player_alive != 0) {
        leave = spcutil_handle_input(buttons);
      }
      mono_show_frame_rate(g_frame_ticks);
      if (g_countdown_deadline != 0) if (INT(g_countdown_deadline) < INT(g_game_clock) && player_alive != 0) {
        fx_ship_destroyed(*(undefined4 *)&g_combat_state->field_0xc);
      }
      audio_update();
      if (leave || g_space_redraw || g_reactor_warning_active != 0) {
        break;
      }
    }
    scanner_draw_readout(0x10);
    if (*(uint *)g_combat_state <= 1) {
      g_space_resume_requested = 0;
      anim_tactical_ai_disable();
    }
  } while (g_reactor_warning_active == 0);
  sounds_enable_ambient(0);
  return g_space_mode;
}

/** @brief Advances the battle by one frame without drawing the tactical screen (used while engineering is open). */
void spcutil_combat_step(void)
{
  int i;
  int player_alive = 1;

  if (*(int *)&g_combat_state->field_0xc == 0 || (((bool)(*(int *)(*(int *)&g_combat_state->field_0xc + 0x28) & 0x80)) ? 1 : 0) ||
      *(int *)(*(int *)&g_combat_state->field_0xc + 0x24) != 0) {
    player_alive = 0;
  }
  for (i = 0; (uint)i < *(uint *)g_combat_state; i++) {
    geoload_update_ship(((SpaceShipList *)g_combat_state)->ships[i]);
  }
  if (*(int *)&g_combat_state->field_0x4 != 0) {
    float distance = vec_distance((float *)(*(int *)&g_combat_state->field_0x4 + 300),(float *)(*(int *)&g_combat_state->field_0xc + 300));
    if (distance > *(float *)&g_space_threshold_b) {
      stars_class_cue();
    }
  }
  if (g_ship_explosions != 0) {
    fx_update_ship_explosions();
  }
  if (g_torpedo_count != 0) {
    weapons_torpedoes_update();
  }
  if (g_palette) {
    g_palette = 0;
    g_palette_c0_g = 0;
    g_palette_c0_b = 0;
    g_palette_c172_r = 7;
    g_palette_c172_g = 0x1d;
    g_palette_c172_b = 0x2e;
    palette_write(&g_palette,1,0);
    palette_write(&g_palette,1,0xac);
  }
  if (g_countdown_deadline != 0) if (INT(g_countdown_deadline) < INT(g_game_clock) && player_alive != 0) {
    fx_ship_destroyed(*(undefined4 *)&g_combat_state->field_0xc);
  }
}

/** @brief Handles mouse and keys of the tactical screen; returns 1 when the page or the screen must change. */
unsigned char spcutil_handle_input(HelmButtonList *list)
{
  HelmButton *hit;
  uint press_until;
  uint repeat_until;

  press_until = 0;
  repeat_until = 0;
  char leave;
  uint i;

  leave = 0;
  mouse_poll(&g_space_mouse);
  hit = 0;
  space_flight_keys((FlightControlState *)(*(int *)&g_combat_state->field_0xc + 0x15c));
  for (i = 0; i < list->count; i++) {
    if (INT(g_space_mouse_x) > list->items[i].x0 && INT(g_space_mouse_y) > list->items[i].y0 && INT(g_space_mouse_x) < list->items[i].x1 &&
        INT(g_space_mouse_y) < list->items[i].y1 && list->items[i].enabled) {
      hit = &list->items[i];
      if (list->items[i].has_hover) {
        list->items[i].on_hover(list->items[i].control);
      }
      if (hit->on_over != 0) {
        hit->on_over(hit);
      }
      if (hit->kind == 1) {
        break;
      }
    }
  }
  if (g_space_mouse_btn_b || g_space_mouse_btn_a) {
    if (hit != 0) {
      if (INT(g_game_clock) > hit->next_click) {
        if (hit->sound != 0) {
          units_control_audio(hit->sound,1,8,0,shiploop_get_dat_102ac4());
        }
        if (hit->on_press != 0) {
          hit->on_press(hit->control);
        }
        if (hit->item_type != 0) {
          screenio_undefined_item_type(hit);
        }
        if (hit->on_click != 0) {
          hit->on_click(hit->control);
        }
        if (hit->on_release != 0) {
          hit->on_release(hit->control);
        }
        if (hit->kind == 5) {
          INT(g_space_init_mode) = util_control_get_value(hit->control);
          leave = 1;
        }
        if (hit->kind == 1) {
          hit->next_click = INT(g_game_clock) + 0x48;
        }
        if (INT(g_space_init_mode) == 4) {
          if (hit->kind == 1) {
            hit->next_click = INT(g_game_clock) + 0x24;
          }
        }
        g_space_mouse_btn_c = g_space_mouse_btn_b = 0;
        g_space_click_pending = 0;
      }
      else {
        mouse_clear_buttons(&g_space_mouse);
      }
    }
    else {
      if (*(char *)((*(undefined4 *)&g_space_env) + 0x74) != '\0') {
        int ship = spcutil_ship_at_mouse(&g_space_mouse);
        if (ship != -1) {
          geoload_select_target(ship);
        }
      }
      if (g_space_mouse_btn_c || g_space_mouse_btn_a) {
        g_space_mouse_btn_c = g_space_mouse_btn_b = 0;
        g_space_click_pending = 0;
      }
    }
  }
  /* The two timers are never started in this version. [asm] 0x830fa */
  if (press_until != 0) {
    if (g_game_clock > press_until) {
      press_until = 0;
    }
  }
  if (repeat_until != 0) {
    if (g_game_clock > repeat_until) {
      repeat_until = 0;
    }
  }
  for (i = 0; i < list->count; i++) {
    if (list->items[i].kind == 1) {
      if ((char)button_release_if_due(list->items[i].control)) {
        int result;

        switch (i) {
          case 0:
            if ((bool)(g_space_flags & 1) && !(bool)(g_space_flags & 2)) {
              mech_engineering_close();
            }
            g_reactor_warning_active = 1;
            g_space_mode = 0;
            leave = 1;
            break;
          case 1:
            if (*(int *)&g_combat_state->field_0xc == 0 || *(int *)(*(int *)&g_combat_state->field_0xc + 0x24) != 0) {
              g_space_mode = 0x1fe;
              g_reactor_warning_active = 1;
              leave = 1;
              break;
            }
            if ((bool)(g_space_flags & 2)) {
              g_reactor_warning_active = 1;
              g_space_mode = 9;
              leave = 1;
            }
            else {
              *(byte *)&g_space_flags |= 8;
              if ((bool)(g_space_flags & 1)) {
                cpputils_clear_screen(0);
                cpputils_show_picture("eng00a.pic",0x61);
                screen_mark_dirty(0,0,0x27f,0x1df);
                result = mech_run_engineering_panels();
              }
              else {
                result = mech_engineering_frame();
              }
              if (result == 0) {
                g_reactor_warning_active = 1;
                g_space_mode = 0;
                leave = 1;
              }
              else if ((result & 0xfe) == 0xfe) {
                INT(g_space_mode) = result;
                g_reactor_warning_active = 1;
                leave = 1;
              }
              else {
                cpputils_clear_screen(0);
                cpputils_show_picture("spc00a.pic",0x61);
                screen_mark_dirty(0,0,0x27f,0x1df);
                units_control_audio("ENTERPRI.RAC",0,8,1,shiploop_get_dat_102ac4());
                g_space_redraw = 1;
              }
            }
            break;
          default:
            break;
        }
      }
    }
    if (list->items[i].kind == 7) {
      if ((char)toggle_release_if_due(list->items[i].control)) {
        if (i == 0x22) {
          mech_toggle_tactical_delegate(*(undefined4 *)((*(undefined4 *)&g_space_env) + 0x90));
        }
      }
    }
  }
  return leave;
}

/** @brief Draws a centred line of text below the view.
 *  @note DOS VA 0x8337f, 114 bytes. */
void spcutil_draw_status_line(Menu *param_1)

{
  if (param_1 != (Menu *)0x0) {
    screen_save_text_state();
    screen_select_font(2);
    cpputils_fill_rect(0,0x10a,0x133,0x125,0);
    screen_draw_text(0,0x117,param_1);
    screen_mark_dirty(0,0x10a,0x133,0x125);
    screen_restore_text_state();
  }
  return;
}

/** @brief Clears the panel in the middle of the tactical screen.
 *  @note DOS VA 0x833f1, 69 bytes. */
void spcutil_clear_panel(void)

{
  cpputils_fill_rect(0x7d,0x12e,0x1dd,0x1da,0);
  screen_mark_dirty(0x7d,0x12e,0x1dd,0x1da);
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

void *mem_alloc(size_t size, const char *tag, const char *file, int line);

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

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */
#define combat_panel_address(index) ((index) * 0x10 + ((*(undefined4 *)&g_space_env) + 0x14))
/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */
#define combat_panel_pages ((CombatPanelPage *)((*(undefined4 *)&g_space_env) + 0x14))

/** Binds the combat panel controls to their loaded art and initializes their default state.
 *  @note DOS VA 0x83436, 6304 bytes.
 */
unsigned char spcutil_init_panels(void)
{
  CombatPanelInitFrame frame;

  frame.next_control = 0;
  g_space_env->lights = (PanelLight *)&g_space_panel_lights;
  g_space_env->buttons = (PanelButton *)&g_space_panel_buttons;
  g_space_env->scanner_rows = (PanelTextRow *)&g_scanner_row_table;
  g_space_env->gauges = (PanelGauge *)&g_space_panel_gauges;
  g_space_env->unknown_80 = 0;
  g_space_env->tabs = (PanelTab *)&g_space_panel_tabs;
  g_space_env->pictures = (PanelPicture *)&g_space_panel_pictures;
  g_space_env->cyclers = (PanelCycler *)&g_space_panel_cyclers;
  g_space_env->scanner = (PanelScanner *)&g_space_panel_scanner;
  g_space_env->unknown_9c = (void *)&g_space_panel_9c;
  g_space_env->tab_buttons = (PanelTabButton *)&g_space_panel_tab_buttons;
  g_space_env->panels[0].control_count = 0x2c;
  g_space_env->panels[1].control_count = 0x2d;
  g_space_env->panels[2].control_count = 0x22;
  g_space_env->panels[3].control_count = 0x29;
  g_space_env->panels[4].control_count = 0x28;
  g_space_env->panels[5].control_count = 0x23;
  for (frame.panel_index = 0; frame.panel_index < 6; frame.panel_index++) {
    g_space_env->panels[frame.panel_index].controls = (PanelControl *)mem_alloc(g_space_env->panels[frame.panel_index].control_count * sizeof(PanelControl),
                  "Screen","..\\space\\spcutil.cpp",0x3b3);
    if (g_space_env->panels[frame.panel_index].controls == 0) {
      mono_print("%s\n","Out of memory!");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\spcutil.cpp",0x3b6);
      sttng_fatal_error(0,"Out of memory!",config_error_exit_code());
    }
    for (frame.control_index = 0; frame.control_index < g_space_env->panels[frame.panel_index].control_count;
        frame.control_index++) {
      util_control_init(&g_space_env->panels[frame.panel_index].controls[frame.control_index]);
    }
  }
  // Bind panel records to art already loaded in the combat resource table.
  g_space_env->buttons[0].released = g_space_env->art[41];
  g_space_env->buttons[0].pressed = g_space_env->art[40];
  g_space_env->buttons[1].released = g_space_env->art[43];
  g_space_env->buttons[1].pressed = g_space_env->art[42];
  g_space_env->buttons[27].released = g_space_env->art[45];
  g_space_env->buttons[27].pressed = g_space_env->art[44];
  g_space_env->buttons[2].released = g_space_env->art[52];
  g_space_env->buttons[2].pressed = g_space_env->art[53];
  g_space_env->buttons[3].released = g_space_env->art[54];
  g_space_env->buttons[3].pressed = g_space_env->art[55];
  g_space_env->buttons[4].released = g_space_env->art[18];
  g_space_env->buttons[4].pressed = g_space_env->art[19];
  g_space_env->buttons[5].released = g_space_env->art[36];
  g_space_env->buttons[5].pressed = g_space_env->art[37];
  g_space_env->buttons[6].released = g_space_env->art[20];
  g_space_env->buttons[6].pressed = g_space_env->art[21];
  g_space_env->buttons[7].released = g_space_env->art[22];
  g_space_env->buttons[7].pressed = g_space_env->art[23];
  g_space_env->buttons[8].released = g_space_env->art[24];
  g_space_env->buttons[8].pressed = g_space_env->art[25];
  g_space_env->buttons[9].released = g_space_env->art[26];
  g_space_env->buttons[9].pressed = g_space_env->art[27];
  g_space_env->buttons[10].released = g_space_env->art[28];
  g_space_env->buttons[10].pressed = g_space_env->art[29];
  g_space_env->buttons[11].released = g_space_env->art[30];
  g_space_env->buttons[11].pressed = g_space_env->art[31];
  g_space_env->buttons[12].released = g_space_env->art[32];
  g_space_env->buttons[12].pressed = g_space_env->art[33];
  g_space_env->buttons[13].released = g_space_env->art[34];
  g_space_env->buttons[13].pressed = g_space_env->art[35];
  g_space_env->buttons[14].released = g_space_env->art[82];
  g_space_env->buttons[14].pressed = g_space_env->art[81];
  g_space_env->buttons[15].released = g_space_env->art[60];
  g_space_env->buttons[15].pressed = g_space_env->art[59];
  g_space_env->buttons[16].released = g_space_env->art[62];
  g_space_env->buttons[16].pressed = g_space_env->art[61];
  g_space_env->buttons[17].released = g_space_env->art[38];
  g_space_env->buttons[17].pressed = g_space_env->art[39];
  g_space_env->buttons[18].released = g_space_env->art[7];
  g_space_env->buttons[18].pressed = g_space_env->art[10];
  g_space_env->buttons[19].released = g_space_env->art[8];
  g_space_env->buttons[19].pressed = g_space_env->art[11];
  g_space_env->buttons[20].released = g_space_env->art[9];
  g_space_env->buttons[20].pressed = g_space_env->art[12];
  g_space_env->buttons[21].released = g_space_env->art[5];
  g_space_env->buttons[21].pressed = g_space_env->art[3];
  g_space_env->buttons[22].released = g_space_env->art[6];
  g_space_env->buttons[22].pressed = g_space_env->art[4];
  g_space_env->buttons[23].released = g_space_env->art[65];
  g_space_env->buttons[23].pressed = g_space_env->art[64];
  g_space_env->buttons[24].released = g_space_env->art[84];
  g_space_env->buttons[24].pressed = g_space_env->art[83];
  g_space_env->buttons[25].released = g_space_env->art[102];
  g_space_env->buttons[25].pressed = g_space_env->art[103];
  g_space_env->buttons[26].released = g_space_env->art[104];
  g_space_env->buttons[26].pressed = g_space_env->art[105];
  g_space_env->tab_buttons[0].released = g_space_env->art[112];
  g_space_env->tab_buttons[0].pressed = g_space_env->art[111];
  g_space_env->tab_buttons[1].released = g_space_env->art[112];
  g_space_env->tab_buttons[1].pressed = g_space_env->art[111];
  g_space_env->tab_buttons[2].released = g_space_env->art[112];
  g_space_env->tab_buttons[2].pressed = g_space_env->art[111];
  g_space_env->tab_buttons[3].released = g_space_env->art[112];
  g_space_env->tab_buttons[3].pressed = g_space_env->art[111];
  g_space_env->tab_buttons[4].released = g_space_env->art[112];
  g_space_env->tab_buttons[4].pressed = g_space_env->art[111];
  g_space_env->tab_buttons[5].released = g_space_env->art[112];
  g_space_env->tab_buttons[5].pressed = g_space_env->art[111];
  g_space_env->tab_buttons[6].released = g_space_env->art[112];
  g_space_env->tab_buttons[6].pressed = g_space_env->art[111];
  g_space_env->tabs[0].released = g_space_env->art[73];
  g_space_env->tabs[0].pressed = g_space_env->art[72];
  g_space_env->tabs[0].panel = 0;
  g_space_env->tabs[1].released = g_space_env->art[79];
  g_space_env->tabs[1].pressed = g_space_env->art[78];
  g_space_env->tabs[1].panel = 1;
  g_space_env->tabs[2].released = g_space_env->art[71];
  g_space_env->tabs[2].pressed = g_space_env->art[70];
  g_space_env->tabs[2].panel = 2;
  g_space_env->tabs[3].released = g_space_env->art[69];
  g_space_env->tabs[3].pressed = g_space_env->art[68];
  g_space_env->tabs[3].panel = 3;
  g_space_env->tabs[4].released = g_space_env->art[77];
  g_space_env->tabs[4].pressed = g_space_env->art[76];
  g_space_env->tabs[4].panel = 4;
  g_space_env->tabs[5].released = g_space_env->art[75];
  g_space_env->tabs[5].pressed = g_space_env->art[74];
  g_space_env->tabs[5].panel = 5;
  g_space_env->cyclers[0].states[0] = g_space_env->art[49];
  g_space_env->cyclers[0].states[1] = g_space_env->art[50];
  g_space_env->cyclers[0].states[2] = g_space_env->art[51];
  g_space_env->cyclers[0].state = 0;
  g_space_env->cyclers[1].states[0] = g_space_env->art[49];
  g_space_env->cyclers[1].states[1] = g_space_env->art[50];
  g_space_env->cyclers[1].states[2] = g_space_env->art[51];
  g_space_env->cyclers[1].state = 1;
  g_space_env->cyclers[2].states[0] = g_space_env->art[49];
  g_space_env->cyclers[2].states[1] = g_space_env->art[50];
  g_space_env->cyclers[2].states[2] = g_space_env->art[51];
  g_space_env->cyclers[2].state = 2;
  g_space_env->cyclers[3].states[0] = g_space_env->art[49];
  g_space_env->cyclers[3].states[1] = g_space_env->art[50];
  g_space_env->cyclers[3].states[2] = g_space_env->art[51];
  g_space_env->cyclers[3].state = 0;
  g_space_env->cyclers[4].states[0] = g_space_env->art[49];
  g_space_env->cyclers[4].states[1] = g_space_env->art[50];
  g_space_env->cyclers[4].states[2] = g_space_env->art[51];
  g_space_env->cyclers[4].state = 1;
  g_space_env->cyclers[5].states[0] = g_space_env->art[49];
  g_space_env->cyclers[5].states[1] = g_space_env->art[50];
  g_space_env->cyclers[5].states[2] = g_space_env->art[51];
  g_space_env->cyclers[5].state = 2;
  g_space_env->cyclers[6].states[0] = g_space_env->art[56];
  g_space_env->cyclers[6].states[1] = g_space_env->art[57];
  g_space_env->cyclers[6].states[2] = g_space_env->art[58];
  g_space_env->cyclers[6].state = 0;
  g_space_env->cyclers[7].states[0] = g_space_env->art[56];
  g_space_env->cyclers[7].states[1] = g_space_env->art[57];
  g_space_env->cyclers[7].states[2] = g_space_env->art[58];
  g_space_env->cyclers[7].state = 1;
  g_space_env->lights[3].off = g_space_env->art[17];
  g_space_env->lights[3].on = g_space_env->art[16];
  g_space_env->lights[4].off = g_space_env->art[15];
  g_space_env->lights[4].on = g_space_env->art[14];
  g_space_env->gauges[0].image = 0;
  g_space_env->gauges[1].image = 0;
  g_space_env->gauges[2].image = 0;
  g_space_env->gauges[3].image = 0;
  g_space_env->gauges[4].image = 0;
  g_space_env->gauges[5].image = 0;
  g_space_env->gauges[6].image = g_space_env->art[97];
  g_space_env->gauges[7].image = g_space_env->art[97];
  g_space_env->pictures[1].image = g_space_env->art[2];
  g_space_env->pictures[2].image = g_space_env->art[0];
  g_space_env->pictures[3].image = g_space_env->art[1];
  g_space_env->pictures[4].image = g_space_env->art[67];
  g_space_env->pictures[5].image = g_space_env->art[66];
  g_space_env->pictures[6].image = g_space_env->art[80];
  g_space_env->pictures[7].image = g_space_env->art[125];
  g_space_env->pictures[8].image = g_space_env->art[13];
  g_space_env->pictures[9].image = g_space_env->art[106];
  frame.text_storage = (char *)mem_alloc(0x3b1,"POOL","..\\space\\spcutil.cpp",0x467);
  for (frame.control_index = 0; frame.control_index < 0x15; frame.control_index++) {
    g_space_env->scanner_rows[frame.control_index].text = &frame.text_storage[frame.control_index * 0x2d];
  }
  g_space_env->scanner->frame = g_space_env->art[95];
  g_space_env->scanner->grid = g_space_env->art[96];
  if (((g_combat_state != (Combat *)0x0) && (*(int *)&g_combat_state->field_0xc != 0))) {
    g_space_env->scanner->combat_picture = *(void **)&g_combat_state->field_0xc;
  }
  else {
    g_space_env->scanner->combat_picture = 0;
  }
  for (frame.control_index = 0; frame.control_index < 6; frame.control_index++) {
    frame.next_control = 0;
    g_space_env->tabs[frame.control_index].state = 0;
    screenio_add_buttons(&g_space_env->panels[frame.control_index],0,1,&frame.next_control);
    screenio_other_screen_selection(&g_space_env->panels[frame.control_index],0,5,&frame.next_control);
    screenio_debug_tristate(&g_space_env->panels[frame.control_index],0,7,&frame.next_control);
    screenio_add_button(&g_space_env->panels[frame.control_index],0xf,&frame.next_control);
    screenio_add_button(&g_space_env->panels[frame.control_index],0x10,&frame.next_control);
    screenio_add_button(&g_space_env->panels[frame.control_index],0x11,&frame.next_control);
    screenio_add_button(&g_space_env->panels[frame.control_index],0xe,&frame.next_control);
    screenio_add_button(&g_space_env->panels[frame.control_index],0x18,&frame.next_control);
    screenio_add_live_texts(&g_space_env->panels[frame.control_index],0,4,&frame.next_control);
    screenio_add_buttons(&g_space_env->panels[frame.control_index],0x19,0x1a,&frame.next_control);
    screenio_add_button(&g_space_env->panels[frame.control_index],0x1b,&frame.next_control);
    g_space_env->panels[frame.control_index].controls[19].image = g_space_env->images[0];
    g_space_env->panels[frame.control_index].controls[0].image = g_space_env->images[2];
    g_space_env->panels[frame.control_index].controls[16].image = 0;
    g_space_env->panels[frame.control_index].controls[17].image = 0;
    g_space_env->panels[frame.control_index].controls[26].image = g_space_env->images[0];
    g_space_env->panels[frame.control_index].controls[27].image = g_space_env->images[0];
  }
  // The first 29 controls are common to all six panels.
  frame.next_control = 0x1d;
  screenio_add_buttons(&g_space_env->panels[0],2,3,&frame.next_control);
  screenio_debug_gauge(&g_space_env->panels[0],0,5,&frame.next_control);
  screenio_debug_pic(&g_space_env->panels[0],9,&frame.next_control);
  screenio_add_texts(&g_space_env->panels[0],10,0xf,&frame.next_control);
  weapons_gauge_init_percent(g_space_env->gauges,0xd);
  weapons_gauge_init_percent(&g_space_env->gauges[1],0xe);
  weapons_gauge_init_percent(&g_space_env->gauges[2],0xf);
  weapons_gauge_init_percent(&g_space_env->gauges[3],0x10);
  weapons_gauge_init_percent(&g_space_env->gauges[4],0x11);
  weapons_gauge_init_percent(&g_space_env->gauges[5],0x12);
  frame.next_control = 0x1d;
  screenio_debug_pic(&g_space_env->panels[1],1,&frame.next_control);
  screenio_add_text(&g_space_env->panels[1],9,&frame.next_control);
  screenio_debug_pic(&g_space_env->panels[1],2,&frame.next_control);
  screenio_debug_pic(&g_space_env->panels[1],3,&frame.next_control);
  screenio_add_buttons(&g_space_env->panels[1],4,0xd,&frame.next_control);
  screenio_debug_gauge(&g_space_env->panels[1],6,7,&frame.next_control);
  weapons_gauge_init_tenths(&g_space_env->gauges[6],0x13);
  weapons_gauge_init_tenths(&g_space_env->gauges[7],0x14);
  screenio_link_ring(&g_space_env->panels[1],0x21,0x2a);
  frame.next_control = 0x1d;
  screenio_debug_sensor(&g_space_env->panels[2],1,&frame.next_control);
  screenio_debug_pic(&g_space_env->panels[2],4,&frame.next_control);
  screenio_add_live_texts(&g_space_env->panels[2],5,7,&frame.next_control);
  frame.next_control = 0x1d;
  screenio_debug_pic(&g_space_env->panels[3],5,&frame.next_control);
  screenio_debug_pic(&g_space_env->panels[3],6,&frame.next_control);
  screenio_add_button(&g_space_env->panels[3],0x12,&frame.next_control);
  screenio_add_button(&g_space_env->panels[3],0x13,&frame.next_control);
  screenio_add_button(&g_space_env->panels[3],0x14,&frame.next_control);
  screenio_debug_toggle(&g_space_env->panels[3],0,&frame.next_control);
  g_space_env->panels[frame.control_index].controls[34].state = g_space_env->unknown_75;
  screenio_debug_hilight(&g_space_env->panels[3],0,4,&frame.next_control);
  screenio_debug_pic(&g_space_env->panels[3],8,&frame.next_control);
  g_space_env->panels[3].controls[33].image = g_space_env->images[6];
  screenio_link_ring(&g_space_env->panels[3],0x23,0x27);
  frame.next_control = 0x1d;
  screenio_debug_pic(&g_space_env->panels[4],7,&frame.next_control);
  screenio_debug_txtbutton(&g_space_env->panels[4],0,6,&frame.next_control);
  screenio_add_buttons(&g_space_env->panels[4],0x15,0x17,&frame.next_control);
  frame.next_control = 0x1d;
  screenio_debug_sensor(&g_space_env->panels[5],0,&frame.next_control);
  screenio_debug_pic(&g_space_env->panels[5],4,&frame.next_control);
  screenio_add_live_texts(&g_space_env->panels[5],5,8,&frame.next_control);
  anim_register_callbacks();
  for (frame.control_index = 0; frame.control_index < 5; frame.control_index++) {
    frame.indicator = g_space_env->panels[3].controls[frame.control_index + 0x23].indicator;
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
/** @brief Opens SPACE.MRG and makes the table of its pictures. */
void spcutil_load_bitmaps(void)
{
  uint i;
  int count;

  if (g_space_flag_dfc != 0) {
    delete *(MrgFile **)&g_space_flag_dfc;
    g_space_flag_dfc = 0;
  }
  *(MrgFile **)&g_space_flag_dfc = new ("..\\space\\spcutil.cpp",0x542) MrgFile("SPACE.MRG");
  count = (short)mrg_entry_count(g_space_flag_dfc);
  *(void **)((*(undefined4 *)&g_space_env) + 0xc) = mem_alloc(count << 2,"BITMAPS","..\\space\\spcutil.cpp",0x546);
  if (*(int *)((*(undefined4 *)&g_space_env) + 0xc) == 0) {
    mono_print("%s\n","Out of memory!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\spcutil.cpp",0x549);
    sttng_fatal_error(0,"Out of memory!",config_error_exit_code());
  }
  for (i = 0; i < count; i++) {
    *(int *)(*(int *)((*(undefined4 *)&g_space_env) + 0xc) + i * 4) = resmgr_entry_ptr(g_space_flag_dfc,(int)(short)i);
  }
}

/** @brief Frees SPACE.MRG and the table of its pictures.
 *  @note DOS VA 0x84e3d, 136 bytes. */
void spcutil_free_bitmaps(void)
{
  if (*(int *)((*(undefined4 *)&g_space_env) + 0xc) != 0) {
    mem_free(*(undefined4 *)((*(undefined4 *)&g_space_env) + 0xc),"..\\space\\spcutil.cpp",0x556);
  }
  *(undefined4 *)((*(undefined4 *)&g_space_env) + 0xc) = 0;
  if (g_space_flag_dfc != 0) {
    delete *(MrgFile **)&g_space_flag_dfc;
  }
  g_space_flag_dfc = 0;
}

/** @brief Draws the tactical screen's background and sets up its 3D view. */
void spcutil_setup_screen(void)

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
  *(undefined1 *)((*(undefined4 *)&g_space_env) + 0x74) = 1;
  g_view_left = 0x13f;
  g_view_top = 0x17;
  g_view_right = 0x27f;
  g_view_bottom = 0xf3;
  g_view_width = 0x140;
  g_view_height = 0xdc;
  g_viewport_pixel_offset = 0x3abf;
  help_setup_viewport();
  screen_mark_dirty(0,0,0x27f,0x1df);
  screen_update_frame();
  mono_clear();
  crt_srand(g_game_clock & 0xff);
  return;
}

/** @brief Returns the number of the ship whose tactical grid mark is under the pointer, or -1.
 *  @note DOS VA 0x84f9c, 187 bytes. */
int spcutil_ship_at_mouse(int mouse)
{
  int i;
  int x;
  int y;

  for (i = 0; (uint)i < *(uint *)g_combat_state; i++) {
    x = *(int *)(((SpaceShipList *)g_combat_state)->ships[i] + 0x71c);
    y = *(int *)(((SpaceShipList *)g_combat_state)->ships[i] + 0x720);
    if (x - 8 < *(int *)(mouse + 0xc) && *(int *)(mouse + 0xc) < x + 8 && y - 8 < *(int *)(mouse + 0x10) && *(int *)(mouse + 0x10) < y + 8) {
      return i;
    }
  }
  return -1;
}

