/** @file mech.cpp */

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "resmgr.h"
#define NOPROTO_mech_engineering_create
#define NOPROTO_resmgr_mrg_close
#define NOPROTO_mech_engineering_close
#define NOPROTO_mech_engineering_open
#define NOPROTO_mech_engineering_destroy
#define NOPROTO_mech_engineering_frame
#define NOPROTO_mech_run_engineering_panels
#define NOPROTO_mech_build_controls
#define NOPROTO_dbgmenu_tools_memory_sanity_check
#define NOPROTO_button_press
#define NOPROTO_toggle_draw_pressed
#define NOPROTO_mech_engineering_free
#define NOPROTO_mech_panels_hide
#define NOPROTO_mech_panels_show
#include "protos_loose.h"
#include "combat_env.h"
#include "draft_compat.h"
struct EngineeringControlTables;
extern EngineeringControlTables *g_engineering_env;

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */
extern undefined4 g_space_env;  /**< DOS 0x1896a4 */

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern undefined4 g_player_ship;  /**< DOS 0x1896a8 */

/** Flag set to 1 in flight_combined_reactor_output. [inf] (DOS 0x210e04) */
extern undefined1 g_space_redraw;  /**< DOS 0x210e04 */

/** Flag cleared in flight_combined_reactor_output. [inf] (DOS 0x210d54) */
extern undefined1 g_space_resume_requested;  /**< DOS 0x210d54 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern undefined4 g_reactor_warning_active;  /**< DOS 0x210df8 */

/** Space animation selector, 0 = none (passed to anim_set_weapons). [inf] (DOS 0x210d60) */
extern undefined1 g_weapons_armed;  /**< DOS 0x210d60 */

/** Space effect mode passed to fx_set_alert_level; 4 = none. [inf] (DOS 0x210d5c) */
extern undefined4 g_alert_level;  /**< DOS 0x210d5c */

/** Space combat state flags (bit 0 and bit 1 tested in space_run_combat). [inf] (DOS 0x210df4) */
extern undefined1 g_space_flags;  /**< DOS 0x210df4 */

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] (DOS 0x210924) */
extern undefined4 g_sound_click;  /**< DOS 0x210924 */

/** Value copied into the sub-record at +0xc. [inf] (DOS 0x21092c) */
extern undefined4 g_sound_button;  /**< DOS 0x21092c */

/** Non-zero while the power screen is up (checked with ui mode 9). [inf] (DOS 0x210ae4) */
extern undefined1 g_power_screen_active;  /**< DOS 0x210ae4 */

/** Byte flag set when the menu needs redrawing. [inf] (DOS 0x210d95) */
extern undefined1 g_tactic_unlocked;  /**< DOS 0x210d95 */

/** Last difficulty value seen by mech_engineering_frame. [inf] (DOS 0x161360) */
extern undefined4 g_last_difficulty_mech;  /**< DOS 0x161360 */

/** Static panel definition table stored at engineering env +0xc8. [dec] (DOS 0x162144) */
extern undefined1 g_engineering_mode_switches;  /**< DOS 0x162144 */

/** Static panel definition table stored at engineering env +0xc4. [dec] (DOS 0x162084) */
extern undefined1 g_engineering_image_buttons;  /**< DOS 0x162084 */

/** Static panel definition table stored at engineering env +0xbc. [dec] (DOS 0x1621ac) */
extern undefined1 g_engineering_rect_controls;  /**< DOS 0x1621ac */

/** Static panel definition table stored at engineering env +0xc0. [dec] (DOS 0x161364) */
extern undefined1 g_unit_gauges;  /**< DOS 0x161364 */

/** Static panel definition table stored at engineering env +0xb8. [dec] (DOS 0x1628f4) */
extern undefined1 g_engineering_hotspots;  /**< DOS 0x1628f4 */

/** Static panel definition table stored at engineering env +0xb4. [dec] (DOS 0x1627b4) */
extern undefined1 g_engineering_panel_buttons;  /**< DOS 0x1627b4 */

/** Static panel definition table stored at engineering env +0xb0. [dec] (DOS 0x162648) */
extern undefined1 g_engineering_labels;  /**< DOS 0x162648 */

/** Empty/placeholder string stored in the sub-record at +0xcfc. [inf] (DOS 0xf7a5f) */
extern undefined1 g_engineering_text_a;  /**< DOS 0xf7a5f */

/** Empty/placeholder string stored in the sub-record at +0xda4. [inf] (DOS 0xf7a60) */
extern undefined1 g_engineering_text_b;  /**< DOS 0xf7a60 */

/** Non-zero if engineering creation hit an allocation failure ('oops could not create'). [inf] (DOS 0x210af0) */
extern undefined4 g_mech_create_failed;  /**< DOS 0x210af0 */

/** Cached system value of the last gauge redraw in mech_draw_unit_info. [inf] (DOS 0x210adc) */
extern undefined4 g_mech_drawn_unit;  /**< DOS 0x210adc */

/** Cached field of the last redraw (change detection). [inf] (DOS 0x210ad4) */
extern undefined4 g_mech_drawn_unit_power;  /**< DOS 0x210ad4 */

/** Second cached field of the last redraw. [inf] (DOS 0x210ad8) */
extern undefined4 g_mech_drawn_unit_damage;  /**< DOS 0x210ad8 */

/** Double divisor normalising the gauge value (+0x78). [inf] (DOS 0xf7ae9) */
extern undefined1 g_mech_gauge_divisor;  /**< DOS 0xf7ae9 */

/** Double limit for the first gauge band. [inf] (DOS 0xf7af1) */
extern undefined1 g_mech_gauge_limit_1;  /**< DOS 0xf7af1 */

/** Double offset for the first gauge band. [inf] (DOS 0xf7af9) */
extern undefined1 g_mech_gauge_offset_1;  /**< DOS 0xf7af9 */

/** Double scale for the first gauge band. [inf] (DOS 0xf7b01) */
extern undefined1 g_mech_gauge_scale_1;  /**< DOS 0xf7b01 */

/** Double limit for the second gauge band. [inf] (DOS 0xf7b11) */
extern undefined1 g_mech_gauge_limit_2;  /**< DOS 0xf7b11 */

/** Double offset for the second gauge band. [inf] (DOS 0xf7b19) */
extern undefined1 g_mech_gauge_offset_2;  /**< DOS 0xf7b19 */

/** Double scale for the second gauge band. [inf] (DOS 0xf7b21) */
extern undefined1 g_mech_gauge_scale_2;  /**< DOS 0xf7b21 */

/** Double divisor for the '%3.2f' power readout. [inf] (DOS 0xf7b88) */
extern undefined1 g_mech_power_divisor;  /**< DOS 0xf7b88 */

/** Float divisor of the ratio (+0x40) in mech_draw_unit_info. [inf] (DOS 0xf7b90) */
extern undefined1 g_mech_ratio_divisor_a;  /**< DOS 0xf7b90 */

/** Second float divisor of the ratio in mech_draw_unit_info. [inf] (DOS 0xf7bcb) */
extern undefined1 g_mech_ratio_divisor_b;  /**< DOS 0xf7bcb */
int crt_sprintf(...);
int crt_exit(...);
EngEnv * mech_engineering_create(void);
bool mech_engineering_close(void);
bool mech_engineering_open(void);
bool mech_engineering_destroy(void);
int mech_engineering_frame(void);
uint mech_run_engineering_panels(void);
char mech_build_controls(void);
struct EngineeringPanel;
void mech_build_panel_items(EngineeringPanel *, int, int, int, int, int, int, int, int);
void mech_engineering_free(void);
void mech_panels_hide(void);
void mech_panels_show(void);
void dbgmenu_tools_memory_sanity_check(void);
void button_press(char *control);
void toggle_draw_pressed(byte *control);

/** @brief Allocates the engineering environment. */
EngEnv * mech_engineering_create(void)

{
  EngEnv *env;
  
  env = (EngEnv *)(mem_alloc(0xcc,"EngEnv","..\\engineer\\mech.cpp",0x143));
  if (env == (EngEnv *)0x0) {
    mono_print("%s\n","Could not create the engineering structure.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\mech.cpp",0x146);
    sttng_fatal_error(0,"Could not create the engineering structure.",config_error_exit_code());
  }
  *(undefined4 *)&env->images = 0;
  *(undefined1 *)env = 1;
  if (g_difficulty == 2) {
    env->delegate_on = 0;
  }
  else {
    env->delegate_on = 1;
  }
  memset(&env->panel_change_sound,0,0x14);
  return env;
}

/** Drop engineering back to its reduced state: tidy its panels (mech_engineering_free), reset our ship's units display
 *  (gl_ship_unlink_gauges), clear the two engineering flags of DOS 0x210df4 (bits 1 and 0) and mark the environment
 *  reduced (its first byte).
 *  @return true.
 *  @note DOS VA 0x6aa01 [asm]. */
bool mech_engineering_close(void)
{
  mech_engineering_free();
  gl_ship_unlink_gauges(g_player_ship);
  *(unsigned char *)&g_space_flags &= ~2;
  *(unsigned char *)&g_space_flags &= ~1;
  *(char *)(*(int **)((undefined4 *)&g_engineering_env)) = 1;
  mono_print("ENGINEERING REDUCED.\n");
  return true;
}

/** @brief Loads the engineering screen's controls and draws it. */
bool mech_engineering_open(void)
{
  int unused_a;
  int unused_b;
  int unused_c;
  int unused_d;

  unused_a = 0;
  unused_b = 0;
  unused_c = 0;
  unused_d = 0;
  g_space_resume_requested = 0;
  if ((*(int **)((undefined4 *)&g_engineering_env)) == 0) {
    mono_print("%s\n","Engineering structure seems awfully null");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\mech.cpp",0x176);
    sttng_fatal_error(0,"Engineering structure seems awfully null",config_error_exit_code());
  }
  if (!(bool)mech_build_controls()) {
    mono_print("%s\n","Bye");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\mech.cpp",0x179);
    sttng_fatal_error(0,"Bye",config_error_exit_code());
  }
  mono_mouse_reset((int)(*(int **)((undefined4 *)&g_engineering_env)) + 4);
  cpputils_show_picture("eng00a.pic",0x21);
  screen_mark_dirty(0,0,0x27f,0x1df);
  screen_update_frame();
  gl_link_unit_gauges(g_player_ship);
  mouse_wait_release((int)(*(int **)((undefined4 *)&g_engineering_env)) + 4);
  g_space_flags |= 1;
  *(char *)(*(int **)((undefined4 *)&g_engineering_env)) = 0;
  return 1;
}


/** Free the engineering environment (DOS 0x1896a0) if there is one.
 *  @return true when it was freed.
 *  @note DOS VA 0x6ab91 [asm]. */
bool mech_engineering_destroy(void)
{
  if ((*(undefined4 *)&g_engineering_env) == 0)
    return false;
  mem_free((*(undefined4 *)&g_engineering_env), "..\\engineer\\mech.cpp", 0x1a3);
  (*(undefined4 *)&g_engineering_env) = 0;
  mono_print("Engineering destroyed.\n");
  return true;
}

/** One pass of the engineering screen: apply a changed difficulty to auto power (on for 0 and 1, off for 2),
 *  show the auto-power button, run auto power (fx_set_alert_level_quiet) when on, update sound, animate (the AI's or the plain
 *  loop), run the panels and clear DOS 0x210df8. Combat reduced in the background (0x210df4 bit 2 without 3)
 *  is wound down; unless the space mode is 7 with bit 3 set, engineering is reduced and the UI returns to the
 *  space mode.
 *  @return the space mode.
 *  @note DOS VA 0x6abeb [asm]. */
int mech_engineering_frame(void)
{
  mech_engineering_open();
  if (g_difficulty != g_last_difficulty_mech) {
    switch (g_difficulty) {
    case 0:
      *(char *)((*(undefined4 *)&g_engineering_env) + 0xac) = 1;
      break;
    case 1:
      *(char *)((*(undefined4 *)&g_engineering_env) + 0xac) = 1;
      break;
    case 2:
      *(char *)((*(undefined4 *)&g_engineering_env) + 0xac) = 0;
      break;
    default:
      break;
    }
    g_last_difficulty_mech = g_difficulty;
  }
  mech_autopower_button(*(char **)((*(undefined4 *)&g_engineering_env) + 200));
  if (*(char *)((*(undefined4 *)&g_engineering_env) + 0xac) != (char)0)
    fx_set_alert_level_quiet(g_alert_level);
  audio_update();
  if (g_ai_active != 0)
    anim_tactical_ai_enable();
  else
    anim_tactical_ai_disable();
  mech_run_engineering_panels();
  g_reactor_warning_active = 0;
  if (*(int *)&g_space_flags & 4) {
    if ((*(int *)&g_space_flags & 8) == 0)
      space_combat_close();
  }
  if (g_space_mode == 7) {
    if (*(int *)&g_space_flags & 8)
      return g_space_mode;
  }
  mech_engineering_close();
  gl_debug_stub_c();
  g_ui_mode = g_space_mode;
  return g_space_mode;
}

/** The hit rectangle shared by engineering controls and their screen items. */
struct EngineeringBounds {
  int left;
  int top;
  int right;
  int bottom;
};

/** The screen item used for engineering hit tests and activation callbacks (0x54 bytes). */
struct EngineeringScreenItem {
  signed char visible;
  byte reserved_01[3];
  EngineeringBounds bounds;
  byte reserved_14[8];
  int kind;
  void *control;
  int activation_sound;
  int next_activation_tick;
  byte enabled_for_difficulty;
  byte reserved_2d[3];
  int interaction_state;
  void *on_hover;
  void *on_activate;
  void *before_activate;
  void *after_activate;
  byte reserved_44[0x10];
};

/** An engineering panel's count and contiguous screen-item table. */
struct EngineeringPanel {
  int item_count;
  EngineeringScreenItem *items;
  int reserved_08[2];
};
/** The engineering screen record (g_engineering, DOS 0x1896a0): input state, then its panels. */
struct EngineeringScreen {
  char reserved_00[4];
  char mouse[0x30];                /**< +0x04 state filled by mouse_poll */
  EngineeringPanel panels[8];      /**< +0x34 */
};
#define g_engineering ((EngineeringScreen *)(*(undefined4 *)&g_engineering_env))

/** The engineering screen loop's timers, in-progress input, and redraw state. */

extern const double engineering_ticks_per_second; /* DOS 0xf791e */
extern unsigned int engineering_space_flags;     /* DOS 0x210df4 */

char *units_control_audio(char *resource, int mode, int speaker, unsigned char priority, unsigned long volume);
undefined1 button_release_if_due(char *control);
undefined1 toggle_release_if_due(char *control);

/** Run the engineering panels, updating ship systems and handling screen transitions.
 *  @note DOS VA 0x6ad1a, 2988 bytes. */
uint mech_run_engineering_panels(void)
{
  char reactor_display[32];
  EngineeringPanel *panel;
  EngineeringScreenItem *hovered;
  int gauge;
  unsigned int panel_index;
  unsigned int previous_panel;
  int *key_event;
  int redraw_tick;
  unsigned int item_index;
  int simulation_tick;
  unsigned int highlight_on;
  int highlight;
  int highlight_tick;
  int countdown_seconds;
  int panel_entry_tick;
  unsigned int hover_index;
  char panel_done;
  char needs_redraw;
  unsigned char showing_gauge;
  char engineering_open;

  gauge = 0;
  needs_redraw = '\0';
  showing_gauge = 0;
  simulation_tick = 0;
  highlight_on = 0;
  highlight = 0;
  highlight_tick = 0;
  redraw_tick = 0;
  panel_index = 0;
  previous_panel = 4;
  engineering_open = '\x01';
  units_control_audio((char *)"ENGAMB.RAC",0,8,1,shiploop_get_dat_102ac4());
  if ((g_difficulty == 0) && (g_ai_active != 0)) {
    g_power_screen_active = '\x01';
  }
  while (engineering_open && g_reactor_warning_active == 0) {
    panel = &(*(EngineeringScreen **)((undefined4 *)&g_engineering_env))->panels[panel_index];
    panel_entry_tick = ((*(int *)&g_game_clock) + 0x48) >> 1;
    util_tabs_clear(*(undefined4 *)((*(undefined4 *)&g_engineering_env) + 0xb4),5);
    for (item_index = 5; item_index < 10; item_index++) {
      panel->items[item_index].next_activation_tick = panel->items[item_index].next_activation_tick > panel_entry_tick ? panel->items[item_index].next_activation_tick : panel_entry_tick;
    }
    *(undefined1 *)(*(int *)((*(undefined4 *)&g_engineering_env) + 0xb4) + panel_index * 0x40) = 1;
    combat_clear_view();
    panel_draw(panel);
    previous_panel = panel_index;
    panel_done = '\0';
    g_space_redraw = panel_done;
    g_ui_mode = 9;
    highlight = 0;
    /* Advance ship systems and refresh the selected panel while it is open. */
    while (((!(panel_done) && (g_reactor_warning_active == 0)) && (!(g_space_redraw)))) {
      if (!g_power_screen_active) {
        if (!(engineering_space_flags & 4)) {
          goto after_simulation;
        }
        if ((*(int *)&g_game_clock) <= simulation_tick) {
          goto after_simulation;
        }
        spcutil_combat_step();
        simulation_tick = (*(int *)&g_game_clock) + 0x12;
      }
    after_simulation:
      if ((*(int *)&g_countdown_deadline) != 0) {
        if ((*(int *)&g_game_clock) > (*(int *)&g_countdown_deadline)) {
          engineering_open = '\0';
          g_space_mode = 0x1fe;
          g_reactor_warning_active = 1;
        }
        else {
          countdown_seconds = (int)(((double)(*(int *)&g_countdown_deadline) - (double)(*(int *)&g_game_clock)) / engineering_ticks_per_second);
          if ((countdown_seconds < 0x10) && (0xe < countdown_seconds)) {
            sound_cue_queue(0x58,0);
          }
          if ((countdown_seconds < 0xb) && (10 < countdown_seconds)) {
            sound_cue_queue(0x57,0);
          }
          if ((countdown_seconds < 6) && (4 < countdown_seconds)) {
            sound_cue_queue(0x59,0);
          }
        }
      }
      if (highlight != 0) {
        if (highlight_tick < (*(int *)&g_game_clock)) {
          highlight_on == 0 ? (highlight_on = 1) : (highlight_on = 0);
          highlight_tick = (*(int *)&g_game_clock) + 0x24;
        }
      }
      if ((redraw_tick < (*(int *)&g_game_clock)) && (g_reactor_warning_active == 0)) {
        gl_palette_rotate(0x77,0x7f);
        gl_palette_rotate(0x72,0x68);
        gl_palette_rotate(0x48,0x52);
        gl_update_diagram_colors(panel_index * 0x10 + ((*(undefined4 *)&g_engineering_env) + 0x34));
        if (highlight != 0) {
          gl_panel_light((unsigned int)highlight,highlight_on);
        }
        needs_redraw = '\x01';
        redraw_tick = (*(int *)&g_game_clock) + 0x12;
      }
      if ((!!(needs_redraw)) && (g_reactor_warning_active == 0)) {
        gl_palette_flush();
      }
      needs_redraw = '\0';
      mouse_poll((*(undefined4 *)&g_engineering_env) + 4);
      key_event = (int *)key_read_struct();
      if (*key_event == 0x1b) {
        esc_exit_menu();
        screen_update_frame();
        panel_done = '\x01';
      }
      gl_draw_power_columns(g_player_ship + 0x58);
      gl_update_ship_power(g_player_ship);
      gl_draw_changed_gauges(panel_index * 0x10 + ((*(undefined4 *)&g_engineering_env) + 0x34));
      if (panel_index == 1) {
        char *ship_engineering;

        ship_engineering = (char *)g_player_ship + 0x58;
        crt_sprintf(reactor_display,"%d",*(undefined4 *)(ship_engineering + 0x48));
        cpputils_fill_rect(0x15e,0x150,0x1a4,0x15e,0);
        awayteam_draw_panel_text(0x15e,0x150,reactor_display);
        screen_mark_dirty(0x15e,0x150,0x1a4,0x15e);
      }
      screen_update_frame();
      audio_update();
      /* Find the first visible control under the cursor. */
      hovered = 0;
      hover_index = 0xffffffff;
      for (item_index = 0; item_index < (unsigned int)panel->item_count; item_index++) {
        if (*(int *)((*(undefined4 *)&g_engineering_env) + 0x10) > panel->items[item_index].bounds.left && *(int *)((*(undefined4 *)&g_engineering_env) + 0x14) > panel->items[item_index].bounds.top && *(int *)((*(undefined4 *)&g_engineering_env) + 0x10) < panel->items[item_index].bounds.right && *(int *)((*(undefined4 *)&g_engineering_env) + 0x14) < panel->items[item_index].bounds.bottom && panel->items[item_index].visible && (panel->items[item_index].next_activation_tick < (*(int *)&g_game_clock) || panel->items[item_index].kind == 4)) {
          hovered = &panel->items[item_index];
          hover_index = item_index;
          if (hovered->kind == 4) {
            gauge = (int)hovered->control;
            mech_draw_unit_info(*(undefined4 *)(gauge + 0x2c),(uint)showing_gauge);
            showing_gauge = 1;
            gl_diagram_slot_store(&highlight,*(undefined4 *)(gauge + 0x2c));
          }
          else {
            highlight = 0;
            if (showing_gauge != (byte)0) {
              cpputils_fill_rect(100,0x18d,0xe6,0x196,0xa9);
              cpputils_fill_rect(100,0x19d,0xe6,0x1a6,0);
              cpputils_fill_rect(100,0x1a9,0xe6,0x1b2,0);
              cpputils_fill_rect(100,0x1b5,0xe6,0x1be,0);
              cpputils_fill_rect(100,0x1c2,0xe6,0x1cb,0);
              cpputils_fill_rect(100,0x1d3,0xe6,0x1dc,0xa1);
              screen_mark_dirty(0x62,0x189,0xfa,0x1de);
              showing_gauge = 0;
            }
          }
          if (hovered->on_hover != 0) {
            ((void (*)(EngineeringScreenItem *))hovered->on_hover)(hovered);
          }
          break;
        }
      }
      if (hovered) {
        if (hovered->next_activation_tick < (*(int *)&g_game_clock) || hovered->kind == 4) {
        if (*(char *)((*(undefined4 *)&g_engineering_env) + 6) || *(char *)((*(undefined4 *)&g_engineering_env) + 5)) {
          if (hovered->activation_sound != 0) {
            units_control_audio((char *)hovered->activation_sound,1,8,0,shiploop_get_dat_102ac4());
          }
          if (hovered->before_activate != 0) {
            ((void (*)(void *))hovered->before_activate)(hovered->control);
          }
          if (hovered->on_activate != 0) {
            ((void (*)(void *))hovered->on_activate)(hovered->control);
          }
          if (hovered->after_activate != 0) {
            ((void (*)(void *))hovered->after_activate)(hovered->control);
          }
          hovered->next_activation_tick = (*(int *)&g_game_clock) + 0x91;
          switch (hovered->kind) {
          case 5:
          panel_index = util_control_get_value(hovered->control);
          (*(EngineeringScreenItem **)(panel_index * 0x10 + ((*(undefined4 *)&g_engineering_env) + 0x38)))[hover_index].next_activation_tick = hovered->next_activation_tick;
          panel_done = 1;
          break;
          case 4:
          gl_gauge_drag(g_player_ship,panel_index * 0x10 + ((*(undefined4 *)&g_engineering_env) + 0x34),hovered->control);
          panel_done = 1;
          break;
          default:
          break;
          }
          *(undefined1 *)((*(undefined4 *)&g_engineering_env) + 7) = *(undefined1 *)((*(undefined4 *)&g_engineering_env) + 6) = 0;
          *(undefined4 *)((*(undefined4 *)&g_engineering_env) + 0xc) = 0;
        }
        }
      }
      else {
        if ((*(signed char *)((*(undefined4 *)&g_engineering_env) + 7) != (signed char)'\0') || (*(signed char *)((*(undefined4 *)&g_engineering_env) + 5) != (signed char)'\0')) {
          *(undefined1 *)((*(undefined4 *)&g_engineering_env) + 7) = *(undefined1 *)((*(undefined4 *)&g_engineering_env) + 6) = 0;
          *(undefined4 *)((*(undefined4 *)&g_engineering_env) + 0xc) = 0;
        }
        cpputils_fill_rect(100,0x18d,0xe6,0x196,0xa9);
        cpputils_fill_rect(100,0x19d,0xe6,0x1a6,0);
        cpputils_fill_rect(100,0x1a9,0xe6,0x1b2,0);
        cpputils_fill_rect(100,0x1b5,0xe6,0x1be,0);
        cpputils_fill_rect(100,0x1c2,0xe6,0x1cb,0);
        cpputils_fill_rect(100,0x1d3,0xe6,0x1dc,0xa1);
      }
      /* Handle controls that request a mode change or open a secondary panel. */
      for (item_index = 0; item_index < (unsigned int)panel->item_count; item_index++) {
        if (panel->items[item_index].kind == 1) {
          if (button_release_if_due((char *)panel->items[item_index].control)) {
          switch (item_index) {
          case 0:
          if (((engineering_space_flags & 4) != 0) && ((engineering_space_flags & 8) == 0)) {
            space_combat_close();
          }
          panel_done = '\x01';
          engineering_open = '\0';
          g_space_mode = 0;
          break;
          case 1:
          if ((engineering_space_flags & 8) != 0) {
            panel_done = '\x01';
            engineering_open = '\0';
            g_space_mode = 7;
          }
          else {
            unsigned int combat_result;

            g_space_flags |= 2;
            g_power_screen_active = '\0';
            if ((engineering_space_flags & 4) != 0) {
              cpputils_show_picture("spc00a.pic",0x21);
              screen_mark_dirty(0,0,0x27f,0x1df);
              g_space_redraw = '\x01';
              combat_result = spcutil_combat_loop();
            }
            else {
              combat_result = space_run_combat();
            }
            if (combat_result == 0) {
              engineering_open = '\0';
              g_space_mode = 0;
            }
            else if ((combat_result & 0xfe) == 0xfe) {
              engineering_open = '\0';
              g_space_mode = combat_result;
              g_reactor_warning_active = 1;
            }
            else {
              g_reactor_warning_active = 0;
              cpputils_show_picture("eng00a.pic",0x21);
              screen_mark_dirty(0,0,0x27f,0x1df);
              units_control_audio((char *)"ENGAMB.RAC",0,8,1,shiploop_get_dat_102ac4());
            }
            panel_done = '\x01';
            if ((g_difficulty == 0) && (g_ai_active != 0)) {
              g_power_screen_active = '\x01';
            }
            for (item_index = 5; item_index < 10; item_index++) {
              panel->items[item_index].next_activation_tick = panel->items[item_index].next_activation_tick > panel_entry_tick ? panel->items[item_index].next_activation_tick : panel_entry_tick;
            }
          }
          break;
          }
          }
        }
        if (panel->items[item_index].kind == 7) {
          if (!toggle_release_if_due((char * )panel->items[item_index].control)) {
            continue;
          }
          if (item_index != 3) {
            continue;
          }
          mech_toggle_engineering_delegate(*(undefined4 *)((*(undefined4 *)&g_engineering_env) + 200));
          ai_set_delegate(9,(uint)*(byte *)((*(undefined4 *)&g_engineering_env) + 0xac));
          panel_done = '\0';
          engineering_open = '\x01';
        }
      }
    }
  }
  if (!!(g_power_screen_active)) {
    g_power_screen_active = '\0';
  }
  if (g_combat) {
    if (g_combat->enterprise) {
      if (*(int *)(g_combat->enterprise + 0x24)) {
        if ((g_space_mode & 0xfe) != 0xfe) {
          g_space_mode = 0x1fe;
        }
      }
    }
  }
  sounds_enable_ambient(0);
  return g_space_mode;
}

#ifndef HAVE_BLK_8
#define HAVE_BLK_8 1
struct BLK_8 { unsigned long d[2]; };
#endif
/** Show a two-state space-panel button: copy the pair of images (space environment +0xc record +0x38/+0x3c)
 *  into the item's +0x60/+0x64 in the order given by the toggle at g_space_env +0x75, then redraw it on the space
 *  screen (UI mode 7).
 *  @note DOS VA 0x6b8c6 [asm]. */
void mech_space_toggle_button(char *item)
{
  if (*(char *)(g_space_env + 0x75) != (char)0) {
    *(int *)(item + 0x60) = *(int *)(*(int *)(g_space_env + 0xc) + 0x38);
    *(int *)(item + 0x64) = *(int *)(*(int *)(g_space_env + 0xc) + 0x3c);
  }
  else {
    *(int *)(item + 0x60) = *(int *)(*(int *)(g_space_env + 0xc) + 0x3c);
    *(int *)(item + 0x64) = *(int *)(*(int *)(g_space_env + 0xc) + 0x38);
  }
  if (g_ui_mode == 7)
    toggle_draw_released(item);
}

#ifndef HAVE_BLK_8
#define HAVE_BLK_8 1
struct BLK_8 { unsigned long d[2]; };
#endif
/** As mech_space_toggle_button for the engineering screen's auto-power button: the pair at engineering +0x84 record
 *  +0x2c/+0x30, ordered by the auto-power flag (+0xac), redrawn in UI mode 9.
 *  @note DOS VA 0x6b93d [asm]. */
void mech_autopower_button(char *item)
{
  if (*(char *)((*(undefined4 *)&g_engineering_env) + 0xac) != (char)0) {
    *(int *)(item + 0x60) = *(int *)(*(int *)((*(undefined4 *)&g_engineering_env) + 0x84) + 0x2c);
    *(int *)(item + 0x64) = *(int *)(*(int *)((*(undefined4 *)&g_engineering_env) + 0x84) + 0x30);
  }
  else {
    *(int *)(item + 0x60) = *(int *)(*(int *)((*(undefined4 *)&g_engineering_env) + 0x84) + 0x30);
    *(int *)(item + 0x64) = *(int *)(*(int *)((*(undefined4 *)&g_engineering_env) + 0x84) + 0x2c);
  }
  if (g_ui_mode == 9)
    toggle_draw_released(item);
}

/** @brief Switches the tactical computer on or off; switching it on with enemies near raises shields, arms weapons and goes to red alert.
 *  @note DOS VA 0x6b9c3, 541 bytes. */

void mech_toggle_tactical_delegate(int button)

{
  bool enemy_near;
  int i;
  int *gauge;
  
  enemy_near = false;
  if (g_space_env != 0) {
    *(unsigned char *)(g_space_env + 0x75) == (signed char)'\0' ? (*(undefined1 *)(g_space_env + 0x75) = 1) : (*(undefined1 *)(g_space_env + 0x75) = 0);
    if (*(signed char *)(g_space_env + 0x75) != (signed char)'\0') {
      sound_cue_play(5,0);
      sound_cue_queue(7,0);
      if ((g_combat_state != (Combat *)0x0) && (1 < *(uint *)g_combat_state)) {
        for (i = 1; i < *(uint *)g_combat_state; i++) {
          if ((*(unsigned *)(*(int *)(&g_combat_state->ships + i * 4) + 0x2b) & 8) == 0 ? 1 : 0) {
            enemy_near = true;
          }
        }
        if (enemy_near) {
          fx_raise_shields_full();
          g_weapons_armed = 0;
          anim_toggle_weapons();
          anim_sliders_full();
          gauge = *(int **)(*(int *)(g_space_env + 0x28) + 0xe3c);
          gauge[1] = 100;
          gauge = *(int **)(*(int *)(g_space_env + 0x28) + 0xe90);
          gauge[1] = 100;
          if (!!(g_tactic_unlocked)) {
            tactics_delegate(*(undefined4 *)(*(int *)&g_combat_state->player + 0x550));
          }
          if (g_alert_level != 4) {
            fx_set_alert_level_quiet(4);
          }
        }
      }
      *(undefined1 *)(*(int *)&g_combat_state->player + 0x554) = 1;
    }
    else {
      *(undefined1 *)(*(int *)&g_combat_state->player + 0x554) = 0;
      *(undefined1 *)(*(int *)&g_combat_state->player + 0x1c4) = 0;
      *(undefined4 *)(*(int *)&g_combat_state->player + 0x1b8) = 0;
      *(undefined4 *)(*(int *)&g_combat_state->player + 0x1bc) = 0;
      *(undefined4 *)(*(int *)&g_combat_state->player + 0x1c0) = 0;
      *(undefined4 *)(*(int *)&g_combat_state->player + 0x160) = 0;
      *(undefined4 *)(*(int *)&g_combat_state->player + 0x164) = 0;
      *(undefined4 *)(*(int *)&g_combat_state->player + 0x168) = 0;
    }
    if (button != 0) {
      mech_space_toggle_button(button);
    }
  }
  return;
}

/** @brief Switches automatic power control in engineering on or off.
 *  @note DOS VA 0x6bbe0, 166 bytes. */

void mech_toggle_engineering_delegate(int button)

{
  if ((*(undefined4 *)&g_engineering_env) != 0) {
    *(char *)((*(undefined4 *)&g_engineering_env) + 0xac) == 0 ? *(char *)((*(undefined4 *)&g_engineering_env) + 0xac) = 1 : *(char *)((*(undefined4 *)&g_engineering_env) + 0xac) = 0;
    if (*(signed char *)((*(undefined4 *)&g_engineering_env) + 0xac) != (signed char)'\0') {
      sound_cue_play(6,0);
      sound_cue_queue(9,0);
      fx_set_alert_level(g_alert_level);
    }
    if (button != 0) {
      mech_autopower_button(button);
    }
  }
  return;
}

/** The image controls with separately positioned primary and secondary graphics. */
struct EngineeringImageButton {
  byte reserved_00[0x20];
  EngineeringBounds bounds;
  byte reserved_30[8];
  void *up, *down;                 /**< +0x38 images */
};

/** One engineering panel selection button and its hit rectangle. */
struct EngineeringPanelButton {
  char pressed;
  byte reserved_01[3];
  void *up, *down;                 /**< +0x04 images */
  byte reserved_0c[0x1c];
  EngineeringBounds bounds;
  byte reserved_38[8];
};

/** Two-part engineering switch with a single hit rectangle. */
struct EngineeringModeSwitch {
  byte reserved_00[0x30];
  EngineeringBounds bounds;
  byte reserved_40[8];
  void *up, *down;                 /**< +0x48 images of the first part */
  byte reserved_50[0x10];
  void *up2, *down2;               /**< +0x60 and of the second */
};

/** A rectangular engineering control whose action follows its bounds. */
struct EngineeringRectControl {
  EngineeringBounds bounds;
  int action;
};

/** A small static rectangle stored as four consecutive 16-bit coordinates. */
struct EngineeringPackedBounds {
  short left;
  short top;
  short right;
  short bottom;
};

/** A draggable gauge positioned by its screen origin. */
struct EngineeringGauge {
  int target, value;
  int last_value, last_max;        /**< +0x08 what is drawn, -1 for nothing [inf] */
  int x;
  int y;
  int flags;                       /**< +0x18 GAUGE_* */
  byte reserved_1c[0xc];
  void *image;                     /**< +0x28 */
  byte reserved_2c[4];
};

/** An engineering text or image label and its hit rectangle. */
struct EngineeringPanelLabel {
  EngineeringBounds bounds;
  byte reserved_10[8];
  void *image;                     /**< +0x18 */
};

/** View of the resource tables at the end of the engineering environment. */
struct EngineeringControlTables {
  byte reserved_00[0x34];
  EngineeringPanel panels[5];      /**< +0x34 */
  void **images;                   /**< +0x84 the entries of eng01b.mrg */
  int panel_change_sound;
  int image_button_sound;
  byte reserved_90[0x1c];
  byte difficulty_switch;
  byte reserved_ad[3];
  EngineeringPanelLabel *labels;
  EngineeringPanelButton *panel_buttons;
  EngineeringPackedBounds *hotspots;
  EngineeringRectControl *rect_controls;
  EngineeringGauge *gauges;
  EngineeringImageButton *image_buttons;
  EngineeringModeSwitch *mode_switch;
};

extern EngineeringControlTables *g_engineering_env;  /**< DOS 0x1896a0 */

/** Screen item kinds stored by the engineering UI. */
enum EngineeringScreenItemKind {
  ENG_ITEM_IMAGE_BUTTON = 1,
  ENG_ITEM_RECT_CONTROL = 2,
  ENG_ITEM_HOTSPOT = 3,
  ENG_ITEM_GAUGE = 4,
  ENG_ITEM_PANEL_BUTTON = 5,
  ENG_ITEM_LABEL = 6,
  ENG_ITEM_MODE_SWITCH = 7
};

/** EngineeringGauge::flags bits that choose the picture [inf]. */
enum { GAUGE_SMALL_KNOB = 0x10, GAUGE_LARGE_KNOB = 0x20, GAUGE_HIDDEN = 0x1000 };

/** Loads the pictures of the engineering screen and fills in its control tables and the screen items of the five panels.
 *  @note DOS VA 0x6bc86, 2429 bytes. */
char mech_build_controls(void)
{
  unsigned i;
  unsigned panel;

  g_engineering_env->images = (void **)mech_load_bitmaps("eng01b.mrg");
  if (g_engineering_env->images == 0) {
    mono_print("%s\n","Could not load bitmaps in CycleEngEnv()!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\mech.cpp",0x44e);
    sttng_fatal_error(0,"Could not load bitmaps in CycleEngEnv()!",config_error_exit_code());
  }
  g_engineering_env->mode_switch = (EngineeringModeSwitch *)&g_engineering_mode_switches;
  g_engineering_env->image_buttons = (EngineeringImageButton *)&g_engineering_image_buttons;
  g_engineering_env->rect_controls = (EngineeringRectControl *)&g_engineering_rect_controls;
  g_engineering_env->gauges = (EngineeringGauge *)&g_unit_gauges;
  g_engineering_env->hotspots = (EngineeringPackedBounds *)&g_engineering_hotspots;
  g_engineering_env->panel_buttons = (EngineeringPanelButton *)&g_engineering_panel_buttons;
  g_engineering_env->labels = (EngineeringPanelLabel *)&g_engineering_labels;
  g_engineering_env->panels[0].item_count = 0x36;
  g_engineering_env->panels[1].item_count = 0x34;
  g_engineering_env->panels[2].item_count = 0x30;
  g_engineering_env->panels[3].item_count = 0x23;
  g_engineering_env->panels[4].item_count = 0x28;
  for (panel = 0; panel < 5; panel++) {
    g_engineering_env->panels[panel].items = (EngineeringScreenItem *)mem_alloc(g_engineering_env->panels[panel].item_count * sizeof(EngineeringScreenItem),"Items?","..\\engineer\\mech.cpp",0x460);
    if (g_engineering_env->panels[panel].items == 0) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Could not allocate enough screen item space!", "..\\engineer\\mech.cpp",0x464);
      crt_exit(0xffffffff);
    }
    for (i = 0; i < g_engineering_env->panels[panel].item_count; i++) {
      util_control_init(&g_engineering_env->panels[panel].items[i]);
    }
  }
  dbgmenu_tools_memory_sanity_check();
  g_engineering_env->labels[0].image = g_engineering_env->images[27];
  g_engineering_env->labels[1].image = g_engineering_env->images[28];
  g_engineering_env->labels[2].image = g_engineering_env->images[33];
  g_engineering_env->labels[3].image = g_engineering_env->images[34];
  g_engineering_env->labels[4].image = g_engineering_env->images[31];
  g_engineering_env->labels[5].image = g_engineering_env->images[32];
  g_engineering_env->labels[6].image = g_engineering_env->images[29];
  g_engineering_env->labels[7].image = g_engineering_env->images[30];
  g_engineering_env->labels[8].image = g_engineering_env->images[25];
  g_engineering_env->labels[9].image = g_engineering_env->images[26];
  g_engineering_env->labels[10].image = g_engineering_env->images[35];
  g_engineering_env->labels[11].image = g_engineering_env->images[36];
  g_engineering_env->labels[12].image = g_engineering_env->images[40];
  for (i = 0; i < 0x46; i++) {
    if (g_engineering_env->gauges[i].flags & GAUGE_LARGE_KNOB) {
      g_engineering_env->gauges[i].image = g_engineering_env->images[1];
    }
    if (g_engineering_env->gauges[i].flags & GAUGE_SMALL_KNOB) {
      g_engineering_env->gauges[i].image = g_engineering_env->images[0];
    }
    if (g_engineering_env->gauges[i].flags & GAUGE_HIDDEN) {
      g_engineering_env->gauges[i].image = g_engineering_env->images[0x25];
      g_engineering_env->gauges[i].value = 0;
      g_engineering_env->gauges[i].target = 0;
    }
    g_engineering_env->gauges[i].last_max = -1;
    g_engineering_env->gauges[i].last_value = -1;
  }
  dbgmenu_tools_memory_sanity_check();
  g_engineering_env->image_buttons[0].up = g_engineering_env->images[10];
  g_engineering_env->image_buttons[0].down = g_engineering_env->images[7];
  g_engineering_env->image_buttons[1].up = g_engineering_env->images[9];
  g_engineering_env->image_buttons[1].down = g_engineering_env->images[5];
  g_engineering_env->image_buttons[2].up = g_engineering_env->images[8];
  g_engineering_env->image_buttons[2].down = g_engineering_env->images[6];
  g_engineering_env->mode_switch->up = g_engineering_env->images[3];
  g_engineering_env->mode_switch->down = g_engineering_env->images[4];
  g_engineering_env->mode_switch->up2 = g_engineering_env->images[11];
  g_engineering_env->mode_switch->down2 = g_engineering_env->images[12];
  g_engineering_env->panel_buttons[0].up = g_engineering_env->images[17];
  g_engineering_env->panel_buttons[0].down = g_engineering_env->images[22];
  g_engineering_env->panel_buttons[1].up = g_engineering_env->images[16];
  g_engineering_env->panel_buttons[1].down = g_engineering_env->images[21];
  g_engineering_env->panel_buttons[2].up = g_engineering_env->images[15];
  g_engineering_env->panel_buttons[2].down = g_engineering_env->images[20];
  g_engineering_env->panel_buttons[3].up = g_engineering_env->images[14];
  g_engineering_env->panel_buttons[3].down = g_engineering_env->images[19];
  g_engineering_env->panel_buttons[4].up = g_engineering_env->images[13];
  g_engineering_env->panel_buttons[4].down = g_engineering_env->images[18];
  dbgmenu_tools_memory_sanity_check();
  for (i = 0; i < 5; i++) {
    g_engineering_env->panel_buttons[i].pressed = 0;
  }
  mech_build_panel_items(&g_engineering_env->panels[0],0,1,0x2d,0x3a,0x1c,0x25,0x36,0x45);
  mech_build_panel_items(&g_engineering_env->panels[1],2,3,0x14,0x22,0xd,0x15,0x1a,0x29);
  g_engineering_env->panels[1].items[39].interaction_state = (int)"";
  g_engineering_env->panels[1].items[41].interaction_state = (int)"";
  mech_build_panel_items(&g_engineering_env->panels[2],4,5,0,0xb,0,7,0,0xf);
  mech_build_panel_items(&g_engineering_env->panels[3],6,7,0xc,0x13,8,0xc,0x10,0x19);
  mech_build_panel_items(&g_engineering_env->panels[4],8,9,0x23,0x2c,0x16,0x1b,0x2a,0x35);
  g_engineering_env->panels[0].items[52].kind = ENG_ITEM_LABEL;
  g_engineering_env->panels[0].items[52].control = &g_engineering_env->labels[10];
  g_engineering_env->panels[0].items[52].bounds.left = g_engineering_env->labels[10].bounds.left;
  g_engineering_env->panels[0].items[52].bounds.top = g_engineering_env->labels[10].bounds.top;
  g_engineering_env->panels[0].items[52].bounds.right = g_engineering_env->labels[10].bounds.right;
  g_engineering_env->panels[0].items[52].bounds.bottom = g_engineering_env->labels[10].bounds.bottom;
  g_engineering_env->panels[0].items[53].kind = ENG_ITEM_LABEL;
  g_engineering_env->panels[0].items[53].control = &g_engineering_env->labels[11];
  g_engineering_env->panels[0].items[53].bounds.left = g_engineering_env->labels[11].bounds.left;
  g_engineering_env->panels[0].items[53].bounds.top = g_engineering_env->labels[11].bounds.top;
  g_engineering_env->panels[0].items[53].bounds.right = g_engineering_env->labels[11].bounds.right;
  g_engineering_env->panels[0].items[53].bounds.bottom = g_engineering_env->labels[11].bounds.bottom;
  dbgmenu_tools_memory_sanity_check();
  return 1;
}

/** @brief Populates the hit targets and activation callbacks for an engineering panel.
 *  @note DOS VA 0x6c603, 2308 bytes. */
void mech_build_panel_items(EngineeringPanel *panel, int first_label, int second_label,
                int first_rect_control, int last_rect_control, int first_hotspot, int last_hotspot,
                int first_gauge, int last_gauge)
{
  unsigned control_index;
  int item_index;

  item_index = 0;
  for (control_index = 0; control_index < 3; control_index++) {
    panel->items[item_index].kind = ENG_ITEM_IMAGE_BUTTON;
    panel->items[item_index].control = &g_engineering_env->image_buttons[control_index];
    panel->items[item_index].bounds.left = g_engineering_env->image_buttons[control_index].bounds.left;
    panel->items[item_index].bounds.top = g_engineering_env->image_buttons[control_index].bounds.top;
    panel->items[item_index].bounds.right = g_engineering_env->image_buttons[control_index].bounds.right;
    panel->items[item_index].bounds.bottom = g_engineering_env->image_buttons[control_index].bounds.bottom;
    panel->items[item_index].interaction_state = 0;
    panel->items[item_index].on_activate = (void *)button_press;
    panel->items[item_index].activation_sound = g_engineering_env->image_button_sound;
    ++item_index;
  }

  panel->items[item_index].kind = ENG_ITEM_MODE_SWITCH;
  panel->items[item_index].control = g_engineering_env->mode_switch;
  panel->items[item_index].enabled_for_difficulty = g_engineering_env->difficulty_switch;
  panel->items[item_index].bounds.left = g_engineering_env->mode_switch->bounds.left;
  panel->items[item_index].bounds.top = g_engineering_env->mode_switch->bounds.top;
  panel->items[item_index].bounds.right = g_engineering_env->mode_switch->bounds.right;
  panel->items[item_index].bounds.bottom = g_engineering_env->mode_switch->bounds.bottom;
  panel->items[item_index].interaction_state = 0;
  panel->items[item_index].on_activate = (void *)toggle_draw_pressed;
  ++item_index;

  for (control_index = 0; control_index < 5; control_index++) {
    panel->items[item_index].kind = ENG_ITEM_PANEL_BUTTON;
    panel->items[item_index].control = &g_engineering_env->panel_buttons[control_index];
    panel->items[item_index].bounds.left = g_engineering_env->panel_buttons[control_index].bounds.left;
    panel->items[item_index].bounds.top = g_engineering_env->panel_buttons[control_index].bounds.top;
    panel->items[item_index].bounds.right = g_engineering_env->panel_buttons[control_index].bounds.right;
    panel->items[item_index].bounds.bottom = g_engineering_env->panel_buttons[control_index].bounds.bottom;
    panel->items[item_index].interaction_state = 0;
    panel->items[item_index].activation_sound = g_engineering_env->panel_change_sound;
    ++item_index;
  }

  for (control_index = 0; control_index <= (unsigned)(last_rect_control - first_rect_control); control_index++) {
    panel->items[item_index].kind = ENG_ITEM_RECT_CONTROL;
    panel->items[item_index].control = &g_engineering_env->rect_controls[control_index + first_rect_control];
    panel->items[item_index].bounds.left = g_engineering_env->rect_controls[control_index + first_rect_control].bounds.left;
    panel->items[item_index].bounds.top = g_engineering_env->rect_controls[control_index + first_rect_control].bounds.top;
    panel->items[item_index].bounds.right = g_engineering_env->rect_controls[control_index + first_rect_control].bounds.right + 2;
    panel->items[item_index].bounds.bottom = g_engineering_env->rect_controls[control_index + first_rect_control].bounds.bottom;
    panel->items[item_index].interaction_state = 0;
    ++item_index;
  }

  for (control_index = 0; control_index <= (unsigned)(last_gauge - first_gauge); control_index++) {
    panel->items[item_index].kind = ENG_ITEM_GAUGE;
    panel->items[item_index].control = &g_engineering_env->gauges[control_index + first_gauge];
    panel->items[item_index].bounds.left = g_engineering_env->gauges[control_index + first_gauge].x - 7;
    panel->items[item_index].bounds.top = g_engineering_env->gauges[control_index + first_gauge].y - 3;
    panel->items[item_index].bounds.right = g_engineering_env->gauges[control_index + first_gauge].x + 0x7a;
    panel->items[item_index].bounds.bottom = g_engineering_env->gauges[control_index + first_gauge].y + 0x15;
    panel->items[item_index].interaction_state = 0;
    ++item_index;
  }

  // The packed rectangle uses signed 16-bit screen coordinates.
  for (control_index = 0; control_index <= (unsigned)(last_hotspot - first_hotspot); control_index++) {
    panel->items[item_index].kind = ENG_ITEM_HOTSPOT;
    panel->items[item_index].control = &g_engineering_env->hotspots[control_index + first_hotspot];
    panel->items[item_index].bounds.left = g_engineering_env->hotspots[control_index + first_hotspot].left;
    panel->items[item_index].bounds.top = g_engineering_env->hotspots[control_index + first_hotspot].top;
    panel->items[item_index].bounds.right = g_engineering_env->hotspots[control_index + first_hotspot].right;
    panel->items[item_index].bounds.bottom = g_engineering_env->hotspots[control_index + first_hotspot].bottom;
    panel->items[item_index].interaction_state = 0;
    ++item_index;
  }

  panel->items[item_index].kind = ENG_ITEM_LABEL;
  panel->items[item_index].control = &g_engineering_env->labels[first_label];
  panel->items[item_index].bounds.left = g_engineering_env->labels[first_label].bounds.left;
  panel->items[item_index].bounds.top = g_engineering_env->labels[first_label].bounds.top;
  panel->items[item_index].bounds.right = g_engineering_env->labels[first_label].bounds.right;
  panel->items[item_index].bounds.bottom = g_engineering_env->labels[first_label].bounds.bottom;
  panel->items[item_index].interaction_state = 0;
  ++item_index;

  panel->items[item_index].kind = ENG_ITEM_LABEL;
  panel->items[item_index].control = &g_engineering_env->labels[second_label];
  panel->items[item_index].bounds.left = g_engineering_env->labels[second_label].bounds.left;
  panel->items[item_index].bounds.top = g_engineering_env->labels[second_label].bounds.top;
  panel->items[item_index].bounds.right = g_engineering_env->labels[second_label].bounds.right;
  panel->items[item_index].bounds.bottom = g_engineering_env->labels[second_label].bounds.bottom;
  panel->items[item_index].interaction_state = 0;
  ++item_index;

  panel->items[item_index].kind = ENG_ITEM_LABEL;
  panel->items[item_index].control = &g_engineering_env->labels[12];
  panel->items[item_index].bounds.left = g_engineering_env->labels[12].bounds.left;
  panel->items[item_index].bounds.top = g_engineering_env->labels[12].bounds.top;
  panel->items[item_index].bounds.right = g_engineering_env->labels[12].bounds.right;
  panel->items[item_index].bounds.bottom = g_engineering_env->labels[12].bounds.bottom;
  panel->items[item_index].interaction_state = 0;

  dbgmenu_tools_memory_sanity_check();
}

struct MrgArchive;
MrgArchive *resmgr_mrg_close(MrgArchive *archive, int flags);   /**< DOS 0x21b24: free an archive's entries */

/** One engineering panel's image record (0x10 bytes). */
struct EngPanelImage {
  int image;
  int unknown[3];
};
/** The engineering environment's five panel image records at +0x38. */
struct EngPanelImages {
  char pad[0x38];
  EngPanelImage panels[5];
};
extern EngPanelImages *g_eng_images;   /**< DOS 0x1896a0: the engineering environment */

/** Free the engineering screen's resources: the five panel images (engineering +0x38, 0x10 apart), the
 *  button image (+0x84) and the engineering archive (DOS 0x210af0), and clear the panel state at +0x88.
 *  @note DOS VA 0x6cf07 [asm]. */
void mech_engineering_free(void)
{
  unsigned i;

  for (i = 0; i < 5; i++) {
    if (g_eng_images->panels[i].image != 0)
      mem_free(g_eng_images->panels[i].image, "..\\engineer\\mech.cpp", 0x57f);
    g_eng_images->panels[i].image = 0;
  }
  mem_free(*(int *)((*(undefined4 *)&g_engineering_env) + 0x84), "..\\engineer\\mech.cpp", 0x584);
  if (g_mech_create_failed != 0) {
    delete *(MrgFile **)&g_mech_create_failed;
    g_mech_create_failed = 0;
  }
  memset((void *)((*(undefined4 *)&g_engineering_env) + 0x88), 0, 0x14);
}

/** @brief Opens an .MRG archive and makes the table of its pictures. */
void * mech_load_bitmaps(undefined4 file_name)
{
  uint i;
  int *images;
  uint count;

  if (g_mech_create_failed != 0) {
    delete *(MrgFile **)&g_mech_create_failed;
    g_mech_create_failed = 0;
  }
  *(MrgFile **)&g_mech_create_failed = new ("..\\engineer\\mech.cpp",0x5aa) MrgFile((const char *)file_name);
  count = (short)mrg_entry_count(g_mech_create_failed);
  images = (int *)mem_alloc(count << 2,"BITMPS","..\\engineer\\mech.cpp",0x5ae);
  if (images == 0) {
    mono_print("Oops! Could not create bitmap lookup table!");
  }
  for (i = 0; i < count; i++) {
    images[i] = resmgr_entry_ptr(g_mech_create_failed,(short)i);
  }
  *(undefined4 *)((char *)(*(undefined4 *)&g_engineering_env) + 0x88) = g_sound_button;
  *(undefined4 *)((char *)(*(undefined4 *)&g_engineering_env) + 0x8c) = g_sound_click;
  return images;
}

/** Hide the five engineering panel windows: each window (panel image record +0) gets visible byte 0, hidden
 *  byte (+0xa8) 1 and the hail-style draw hook (+0xe8, anim_hail_target); then ask for a redraw.
 *  @note DOS VA 0x6d13c [asm]. */
void mech_panels_hide(void)
{
  int i;

  for (i = 0; i < 5; i++) {
    *(char *)g_eng_images->panels[i].image = 0;
    *(char *)(g_eng_images->panels[i].image + 0xa8) = 1;
    *(code **)(g_eng_images->panels[i].image + 0xe8) = (code *)(anim_hail_target);
  }
  g_space_redraw = 1;
}

/** Show the five engineering panel windows again (visible 1, hidden 0, no draw hook) and ask for a redraw.
 *  @note DOS VA 0x6d1b4 [asm]. */
void mech_panels_show(void)
{
  int i;

  for (i = 0; i < 5; i++) {
    *(char *)g_eng_images->panels[i].image = 1;
    *(char *)(g_eng_images->panels[i].image + 0xa8) = 0;
    *(int *)(g_eng_images->panels[i].image + 0xe8) = 0;
  }
  g_space_redraw = 1;
}

/** One unit of a ship's engineering record (0x9c bytes; SHIPUNIT::units), as far as mech_draw_unit_info reads it. */
struct ShipUnitRecord {
  char name[0x20];
  unsigned long type;              /**< +0x20 1 phaser, 2 torpedo, 5 fusion reactor, 6 matter/antimatter reactor, ... */
  byte reserved_24[0xc];
  unsigned long power;             /**< +0x30 now */
  int reserved_34;
  int max_power;                   /**< +0x38 */
  int reserved_3c;
  int charge_interval;             /**< +0x40 clock units a step */
  int discharge_interval;          /**< +0x44 */
  byte reserved_48[0x18];
  unsigned int damage;             /**< +0x60 seconds of repair left */
  byte reserved_64[0x14];
  int stability;                   /**< +0x78 of a reactor, per cent */
  byte reserved_7c[0x20];
};

/** @brief Draws the details of the unit under the pointer: power, charge times, state of repair. */
void mech_draw_unit_info(ShipUnitRecord *unit,char force)
{
  float ratio;
  float condition;
  float minutes;
  char text[40];

  if (!(force || (int)g_mech_drawn_unit != (int)unit || (int)g_mech_drawn_unit_power != *(int *)&unit->power ||
        (int)g_mech_drawn_unit_damage != *(int *)&unit->damage)) {
    return;
  }
  (*(int *)&g_mech_drawn_unit) = (int)unit;
  if (unit->type == 6 || unit->type == 5) {
    ratio = (float)*(int *)&unit->power / (int)unit->max_power;
    condition = *(int *)&unit->stability / 100.0;
  }
  if (unit->type == 6) {
    if (ratio >= 0.95) {
      ratio = (ratio - 0.95) * 8.0 + 1.0;
    }
    (*(int *)&g_mech_drawn_unit_power) = (int)(ratio * 100.0 * condition);
  }
  else if (unit->type == 5) {
    if (ratio >= 0.95) {
      ratio = (ratio - 0.95) * 16.0 + 1.0;
    }
    (*(int *)&g_mech_drawn_unit_power) = (int)(ratio * 25.0 * condition);
  }
  else {
    (*(int *)&g_mech_drawn_unit_power) = *(int *)&unit->power;
  }
  (*(int *)&g_mech_drawn_unit_damage) = *(int *)&unit->damage;
  screen_save_text_state();
  screen_select_font(0);
  cpputils_fill_rect(100,0x18d,0xe6,0x196,0xa9);
  cpputils_fill_rect(100,0x19d,0xe6,0x1a6,0);
  cpputils_fill_rect(100,0x1a9,0xe6,0x1b2,0);
  cpputils_fill_rect(100,0x1b5,0xe6,0x1be,0);
  cpputils_fill_rect(100,0x1c2,0xe6,0x1cb,0);
  cpputils_fill_rect(100,0x1d3,0xe6,0x1dc,0xa1);
  screen_set_text_colors(0xad,0xa1);
  screen_draw_string(100,0x18d,(Menu *)unit);
  if (unit->damage != 0) {
    screen_set_text_colors(0xff,0xa9);
    minutes = *(int *)&g_mech_drawn_unit_damage / 60.0;
    crt_sprintf(text,"%3.4f minutes to repair",minutes);
    screen_draw_string(100,0x1d3,(Menu *)text);
  }
  else {
    screen_set_text_colors(0xad,0);
    if (unit->type != 2) {
      crt_sprintf(text,"%3.2f",(int)unit->max_power / 1.334);
      screen_draw_string(100,0x19d,(Menu *)text);
      screen_draw_string(0x86,0x19d,(Menu *)"MW");
      crt_sprintf(text,"%3.2f",*(int *)&g_mech_drawn_unit_power / 1.334);
      screen_draw_string(100,0x1a9,(Menu *)text);
      screen_draw_string(0x86,0x1a9,(Menu *)"MW");
      ratio = *(int *)&unit->charge_interval / 291.0f;
      ratio = (int)unit->max_power * ratio;
      crt_sprintf(text,"%3.3f",ratio);
      screen_draw_string(100,0x1b5,(Menu *)text);
      screen_draw_string(0x86,0x1b5,(Menu *)"sec");
      ratio = *(int *)&unit->discharge_interval / 291.0f;
      ratio = (int)unit->max_power * ratio;
      crt_sprintf(text,"%3.3f",ratio);
      screen_draw_string(100,0x1c2,(Menu *)text);
      screen_draw_string(0x86,0x1c2,(Menu *)"sec");
      screen_set_text_colors(0xa3,0xa9);
      screen_draw_string(100,0x1d3,(Menu *)"100% OPERATIONAL");
    }
    else {
      crt_sprintf(text,"%d",unit->max_power);
      screen_draw_string(100,0x19d,(Menu *)text);
      screen_draw_string(0x86,0x19d,(Menu *)"torps");
      crt_sprintf(text,"%d",g_mech_drawn_unit_power);
      screen_draw_string(100,0x1a9,(Menu *)text);
      screen_draw_string(0x86,0x1a9,(Menu *)"loaded");
      ratio = *(int *)&unit->charge_interval / 291.0f;
      ratio = (int)unit->max_power * ratio;
      crt_sprintf(text,"%3.3f",ratio);
      screen_draw_string(100,0x1b5,(Menu *)text);
      screen_draw_string(0x86,0x1b5,(Menu *)"sec");
      strcpy(text,"2.35");
      screen_draw_string(100,0x1c2,(Menu *)text);
      screen_draw_string(0x86,0x1c2,(Menu *)"sec");
      screen_set_text_colors(0xa3,0xa9);
      screen_draw_string(100,0x1d3,(Menu *)"100% OPERATIONAL");
    }
  }
  screen_mark_dirty(0x62,0x189,0xfa,0x1de);
  screen_restore_text_state();
}

/** @brief Returns the game-over code 0x1fe when the core breach countdown runs or life support has failed; otherwise the given code.
 *  @note DOS VA 0x6d7a0, 97 bytes. */

undefined4 mech_check_game_over(undefined4 code)

{
  if (g_countdown_deadline != 0) {
    code = 0x1fe;
    g_reactor_warning_active = 1;
  }
  if (g_player_ship != 0) {
    if (*(int * )(*(int * )(g_player_ship + 0x20) + 0xe34) <= 0) {
      code = 0x1fe;
      g_reactor_warning_active = 1;
    }
  }
  return code;
}

