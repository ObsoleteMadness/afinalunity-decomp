/** @file mech.cpp */

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#define NOPROTO_mech_could_create_engineering
#define NOPROTO_resmgr_free_entry_data
#define NOPROTO_mech_engineering_reduced
#define NOPROTO_mech_engineering_structure_seems
#define NOPROTO_mech_engineering_destroyed
#define NOPROTO_mech_engineering_frame
#define NOPROTO_mech_run_engineering_panels
#define NOPROTO_mech_could_allocate_enough
#define NOPROTO_dbgmenu_tools_memory_sanity_check
#define NOPROTO_button_press
#define NOPROTO_toggle_draw_pressed
#define NOPROTO_mech_engineering_free
#define NOPROTO_mech_panels_hide
#define NOPROTO_mech_panels_show
#include "protos_loose.h"
#include "draft_compat.h"

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Flag set to 1 in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210e04 (DOS 0x210e04). */
#define g_flight_flag_c (DAT_00210e04)

/** Flag cleared in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210d54 (DOS 0x210d54). */
#define g_flight_flag_d (DAT_00210d54)

/** Set to 1 by reactor_warning while the warning is showing. [inf] Was Ghidra DAT_00210df8 (DOS 0x210df8). */
#define g_reactor_warning_active (DAT_00210df8)

/** Space animation selector, 0 = none (passed to anim_794f3). [inf] Was Ghidra DAT_00210d60 (DOS 0x210d60). */
#define g_space_anim_a (DAT_00210d60)

/** Space effect mode passed to fx_7a025; 4 = none. [inf] Was Ghidra DAT_00210d5c (DOS 0x210d5c). */
#define g_space_fx_mode (DAT_00210d5c)

/** Space combat state flags (bit 0 and bit 1 tested in space_80e90). [inf] Was Ghidra DAT_00210df4 (DOS 0x210df4). */
#define g_space_flags (DAT_00210df4)

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] Was Ghidra DAT_00210924 (DOS 0x210924). */
#define g_space_env_a (DAT_00210924)

/** Value copied into the sub-record at +0xc. [inf] Was Ghidra DAT_0021092c (DOS 0x21092c). */
#define g_space_env_c (DAT_0021092c)

/** Non-zero while the power screen is up (checked with ui mode 9). [inf] Was Ghidra DAT_00210ae4 (DOS 0x210ae4). */
#define g_power_screen_active (DAT_00210ae4)

/** Byte flag set when the menu needs redrawing. [inf] Was Ghidra DAT_00210d95 (DOS 0x210d95). */
#define g_menu_dirty (DAT_00210d95)

/** Last difficulty value seen by mech_engineering_frame. [inf] Was Ghidra DAT_00161360 (DOS 0x161360). */
#define g_last_difficulty_mech (DAT_00161360)

/** Static panel definition table stored at engineering env +0xc8. [dec] Was Ghidra DAT_00162144 (DOS 0x162144). */
#define g_engineering_panel_c8 (DAT_00162144)

/** Static panel definition table stored at engineering env +0xc4. [dec] Was Ghidra DAT_00162084 (DOS 0x162084). */
#define g_engineering_panel_c4 (DAT_00162084)

/** Static panel definition table stored at engineering env +0xbc. [dec] Was Ghidra DAT_001621ac (DOS 0x1621ac). */
#define g_engineering_panel_bc (DAT_001621ac)

/** Static panel definition table stored at engineering env +0xc0. [dec] Was Ghidra DAT_00161364 (DOS 0x161364). */
#define g_engineering_panel_c0 (DAT_00161364)

/** Static panel definition table stored at engineering env +0xb8. [dec] Was Ghidra DAT_001628f4 (DOS 0x1628f4). */
#define g_engineering_panel_b8 (DAT_001628f4)

/** Static panel definition table stored at engineering env +0xb4. [dec] Was Ghidra DAT_001627b4 (DOS 0x1627b4). */
#define g_engineering_panel_b4 (DAT_001627b4)

/** Static panel definition table stored at engineering env +0xb0. [dec] Was Ghidra DAT_00162648 (DOS 0x162648). */
#define g_engineering_panel_b0 (DAT_00162648)

/** Empty/placeholder string stored in the sub-record at +0xcfc. [inf] Was Ghidra DAT_000f7a5f (DOS 0xf7a5f). */
#define g_engineering_text_a (DAT_000f7a5f)

/** Empty/placeholder string stored in the sub-record at +0xda4. [inf] Was Ghidra DAT_000f7a60 (DOS 0xf7a60). */
#define g_engineering_text_b (DAT_000f7a60)

/** Non-zero if engineering creation hit an allocation failure ('oops could not create'). [inf] Was Ghidra DAT_00210af0 (DOS 0x210af0). */
#define g_mech_create_failed (DAT_00210af0)

/** Cached system value of the last gauge redraw in mech_6d22c. [inf] Was Ghidra DAT_00210adc (DOS 0x210adc). */
#define g_mech_cache_value (DAT_00210adc)

/** Cached field of the last redraw (change detection). [inf] Was Ghidra DAT_00210ad4 (DOS 0x210ad4). */
#define g_mech_cache_a (DAT_00210ad4)

/** Second cached field of the last redraw. [inf] Was Ghidra DAT_00210ad8 (DOS 0x210ad8). */
#define g_mech_cache_b (DAT_00210ad8)

/** Double divisor normalising the gauge value (+0x78). [inf] Was Ghidra DAT_000f7ae9 (DOS 0xf7ae9). */
#define g_mech_gauge_divisor (DAT_000f7ae9)

/** Double limit for the first gauge band. [inf] Was Ghidra DAT_000f7af1 (DOS 0xf7af1). */
#define g_mech_gauge_limit_1 (DAT_000f7af1)

/** Double offset for the first gauge band. [inf] Was Ghidra DAT_000f7af9 (DOS 0xf7af9). */
#define g_mech_gauge_offset_1 (DAT_000f7af9)

/** Double scale for the first gauge band. [inf] Was Ghidra DAT_000f7b01 (DOS 0xf7b01). */
#define g_mech_gauge_scale_1 (DAT_000f7b01)

/** Double limit for the second gauge band. [inf] Was Ghidra DAT_000f7b11 (DOS 0xf7b11). */
#define g_mech_gauge_limit_2 (DAT_000f7b11)

/** Double offset for the second gauge band. [inf] Was Ghidra DAT_000f7b19 (DOS 0xf7b19). */
#define g_mech_gauge_offset_2 (DAT_000f7b19)

/** Double scale for the second gauge band. [inf] Was Ghidra DAT_000f7b21 (DOS 0xf7b21). */
#define g_mech_gauge_scale_2 (DAT_000f7b21)

/** Double divisor for the '%3.2f' power readout. [inf] Was Ghidra DAT_000f7b88 (DOS 0xf7b88). */
#define g_mech_power_divisor (DAT_000f7b88)

/** Float divisor of the ratio (+0x40) in mech_6d22c. [inf] Was Ghidra DAT_000f7b90 (DOS 0xf7b90). */
#define g_mech_ratio_divisor_a (DAT_000f7b90)

/** Second float divisor of the ratio in mech_6d22c. [inf] Was Ghidra DAT_000f7bcb (DOS 0xf7bcb). */
#define g_mech_ratio_divisor_b (DAT_000f7bcb)
int runtime_b0b03(...);
int runtime_b1bbd(...);
EngEnv * mech_could_create_engineering(void);
bool mech_engineering_reduced(void);
undefined4 mech_engineering_structure_seems(void);
bool mech_engineering_destroyed(void);
int mech_engineering_frame(void);
uint mech_run_engineering_panels(void);
undefined4 mech_could_allocate_enough(void);
struct EngineeringPanel;
void mech_build_panel_items(EngineeringPanel *, int, int, int, int, int, int, int, int);
void mech_engineering_free(void);
void mech_panels_hide(void);
void mech_panels_show(void);
void dbgmenu_tools_memory_sanity_check(void);
void button_press(char *control);
void toggle_draw_pressed(byte *control);

EngEnv * mech_could_create_engineering(void)

{
  EngEnv *pEVar1;
  
  pEVar1 = (EngEnv *)(_ncalloc(0xcc,"EngEnv","..\\engineer\\mech.cpp",0x143));
  if (pEVar1 == (EngEnv *)0x0) {
    mono_print("%s\n","Could not create the engineering structure.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\mech.cpp",0x146);
    sttng_fatal_error(0,"Could not create the engineering structure.",config_error_exit_code());
  }
  *(undefined4 *)&pEVar1->field_0x84 = 0;
  *(undefined1 *)pEVar1 = 1;
  if (g_difficulty == 2) {
    pEVar1->field_0xac = 0;
  }
  else {
    pEVar1->field_0xac = 1;
  }
  memset(&pEVar1->field_0x88,0,0x14);
  return pEVar1;
}

#define DAT_001896a0 (*(int **)&DAT_001896a0)
/** Drop engineering back to its reduced state: tidy its panels (mech_engineering_free), reset our ship's units display
 *  (gl_70430), clear the two engineering flags of DOS 0x210df4 (bits 1 and 0) and mark the environment
 *  reduced (its first byte).
 *  @return true.
 *  @note DOS VA 0x6aa01 [asm]. */
bool mech_engineering_reduced(void)
{
  mech_engineering_free();
  gl_70430(g_player_ship);
  *(unsigned char *)&g_space_flags &= ~2;
  *(unsigned char *)&g_space_flags &= ~1;
  *(char *)DAT_001896a0 = 1;
  mono_print("ENGINEERING REDUCED.\n");
  return true;
}
#undef DAT_001896a0

#define DAT_001896a0 (*(int **)&DAT_001896a0)
undefined4 mech_engineering_structure_seems(void)

{
  undefined1 *puVar1;
  int local_24;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_20 = 0;
  local_24 = 0;
  local_18 = 0;
  local_1c = 0;
  g_flight_flag_d = 0;
  if (DAT_001896a0 == 0) {
    mono_print("%s\n","Engineering structure seems awfully null",0,0,0,0);
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\mech.cpp",0x176);
    sttng_fatal_error(0,"Engineering structure seems awfully null",config_error_exit_code());
  }
  if ((signed char)mech_could_allocate_enough() == '\0') {
    mono_print("%s\n","Bye",0,0,0,0);
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\mech.cpp",0x179);
    sttng_fatal_error(0,"Bye",config_error_exit_code());
  }
  mono_mouse_reset(DAT_001896a0 + 4);
  cpputils_show_picture("eng00a.pic",0x21);
  awayteam_update_span_bounds(0,0,0x27f,0x1df);
  sprite_2769f();
  gl_link_unit_gauges(g_player_ship);
  mouse_wait_release(DAT_001896a0 + 4);
  puVar1 = (undefined1 *)(DAT_001896a0);
  g_space_flags = g_space_flags | 1;
  *DAT_001896a0 = 0;
  return (int)(1);
}
#undef DAT_001896a0

/** Free the engineering environment (DOS 0x1896a0) if there is one.
 *  @return true when it was freed.
 *  @note DOS VA 0x6ab91 [asm]. */
bool mech_engineering_destroyed(void)
{
  if (DAT_001896a0 == 0)
    return false;
  sprite_free(DAT_001896a0, "..\\engineer\\mech.cpp", 0x1a3);
  DAT_001896a0 = 0;
  mono_print("Engineering destroyed.\n");
  return true;
}

/** One pass of the engineering screen: apply a changed difficulty to auto power (on for 0 and 1, off for 2),
 *  show the auto-power button, run auto power (fx_7a2cc) when on, update sound, animate (the AI's or the plain
 *  loop), run the panels and clear DOS 0x210df8. Combat reduced in the background (0x210df4 bit 2 without 3)
 *  is wound down; unless the space mode is 7 with bit 3 set, engineering is reduced and the UI returns to the
 *  space mode.
 *  @return the space mode.
 *  @note DOS VA 0x6abeb [asm]. */
int mech_engineering_frame(void)
{
  mech_engineering_structure_seems();
  if (g_difficulty != g_last_difficulty_mech) {
    switch (g_difficulty) {
    case 0:
      *(char *)(DAT_001896a0 + 0xac) = 1;
      break;
    case 1:
      *(char *)(DAT_001896a0 + 0xac) = 1;
      break;
    case 2:
      *(char *)(DAT_001896a0 + 0xac) = 0;
      break;
    default:
      break;
    }
    g_last_difficulty_mech = g_difficulty;
  }
  mech_autopower_button(*(char **)(DAT_001896a0 + 200));
  if (*(char *)(DAT_001896a0 + 0xac) != (char)0)
    fx_7a2cc(g_space_fx_mode);
  audio_756a4();
  if (g_ai_active != 0)
    anim_785e7();
  else
    anim_7865d();
  mech_run_engineering_panels();
  g_reactor_warning_active = 0;
  if (*(int *)&g_space_flags & 4) {
    if ((*(int *)&g_space_flags & 8) == 0)
      space_space_combat_reduced();
  }
  if (g_space_mode == 7) {
    if (*(int *)&g_space_flags & 8)
      return g_space_mode;
  }
  mech_engineering_reduced();
  gl_71e95();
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
  byte unknown_01[3];
  EngineeringBounds bounds;
  byte unknown_14[8];
  int kind;
  void *control;
  int activation_sound;
  int next_activation_tick;
  byte enabled_for_difficulty;
  byte unknown_2d[3];
  int interaction_state;
  void *on_hover;
  void *on_activate;
  void *before_activate;
  void *after_activate;
  byte unknown_44[0x10];
};

/** An engineering panel's count and contiguous screen-item table. */
struct EngineeringPanel {
  int item_count;
  EngineeringScreenItem *items;
};

/** The engineering screen loop's timers, in-progress input, and redraw state. */
struct EngineeringLoopFrame {
  int restored_cooldown;
  unsigned int combat_result;
  unsigned int button_action;
  unsigned int clicked_item_kind;
  char *ship_engineering;
  unsigned int *highlight_result;  /**< Scratch result of updating the blink state. */
  int entry_cooldown;
  char reactor_display[32];
  unsigned int return_mode;
  EngineeringPanel *panel;
  EngineeringScreenItem *hovered;
  int gauge;
  unsigned int panel_index;
  unsigned int previous_panel;      /**< Panel index saved at entry. */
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
  char needs_redraw;
  char reserved_0f[3];
  unsigned char showing_gauge;
  char reserved_0b[3];
  char engineering_open;
  char panel_done;
  char reserved_07[2];
};

extern int engineering_game_tick;                /* DOS 0x159554 */
extern int engineering_countdown_deadline;        /* DOS 0x210d8c */
extern const double engineering_ticks_per_second; /* DOS 0xf791e */
extern unsigned int engineering_space_flags;     /* DOS 0x210df4 */

char *units_control_audio(char *resource_name, int slot, int volume, unsigned int loop, undefined4 channel);
undefined1 button_release_if_due(char *control);
undefined1 toggle_release_if_due(char *control);

/** Run the engineering panels, updating ship systems and handling screen transitions.
 *  @note DOS VA 0x6ad1a, 2988 bytes. */
uint mech_run_engineering_panels(void)
{
  EngineeringLoopFrame frame;

  frame.gauge = 0;
  frame.needs_redraw = '\0';
  frame.showing_gauge = 0;
  frame.simulation_tick = 0;
  frame.highlight_on = 0;
  frame.highlight = 0;
  frame.highlight_tick = 0;
  frame.redraw_tick = 0;
  frame.panel_index = 0;
  frame.previous_panel = 4;
  frame.engineering_open = '\x01';
  units_control_audio((char *)"ENGAMB.RAC",0,8,1U,shiploop_get_dat_102ac4());
  if ((g_difficulty == 0) && (g_ai_active != 0)) {
    g_power_screen_active = '\x01';
  }
  while (frame.engineering_open && g_reactor_warning_active == 0) {
    frame.panel = (EngineeringPanel *)((DAT_001896a0 + 0x34) + frame.panel_index * 0x10);
    frame.panel_entry_tick = (engineering_game_tick + 0x48) >> 1;
    util_2891e(*(undefined4 *)(DAT_001896a0 + 0xb4),5);
    for (frame.item_index = 5; frame.item_index < 10; frame.item_index++) {
      if (frame.panel->items[frame.item_index].next_activation_tick > frame.panel_entry_tick) {
        frame.entry_cooldown = frame.panel->items[frame.item_index].next_activation_tick;
      }
      else {
        frame.entry_cooldown = frame.panel_entry_tick;
      }
      frame.panel->items[frame.item_index].next_activation_tick = frame.entry_cooldown;
    }
    *(undefined1 *)(*(int *)(DAT_001896a0 + 0xb4) + frame.panel_index * 0x40) = 1;
    combat_clear_view();
    panel_draw(frame.panel);
    frame.previous_panel = frame.panel_index;
    frame.panel_done = '\0';
    g_flight_flag_c = frame.panel_done;
    g_ui_mode = 9;
    frame.highlight = 0;
    /* Advance ship systems and refresh the selected panel while it is open. */
    while (((!(frame.panel_done) && (g_reactor_warning_active == 0)) && (!(g_flight_flag_c)))) {
      if (!g_power_screen_active) {
        if (!(engineering_space_flags & 4) || engineering_game_tick <= frame.simulation_tick) {
          goto after_simulation;
        }
        spcutil_82ca1();
        frame.simulation_tick = engineering_game_tick + 0x12;
      }
    after_simulation:

      if (engineering_countdown_deadline != 0) {
        if (engineering_game_tick > engineering_countdown_deadline) {
          frame.engineering_open = '\0';
          g_space_mode = 0x1fe;
          g_reactor_warning_active = 1;
        }
        else {
          frame.countdown_seconds = (int)(((double)engineering_countdown_deadline - (double)engineering_game_tick) / engineering_ticks_per_second);
          if ((frame.countdown_seconds < 0x10) && (0xe < frame.countdown_seconds)) {
            sound_cue_queue(0x58,0);
          }
          if ((frame.countdown_seconds < 0xb) && (10 < frame.countdown_seconds)) {
            sound_cue_queue(0x57,0);
          }
          if ((frame.countdown_seconds < 6) && (4 < frame.countdown_seconds)) {
            sound_cue_queue(0x59,0);
          }
        }
      }
      if (frame.highlight != 0 && frame.highlight_tick < engineering_game_tick) {
        if (frame.highlight_on == 0) {
          frame.highlight_on = 1;
          frame.highlight_result = &frame.highlight_on;
        }
        else {
          frame.highlight_on = 0;
          frame.highlight_result = &frame.highlight_on;
        }
        frame.highlight_tick = engineering_game_tick + 0x24;
      }
      if ((frame.redraw_tick < engineering_game_tick) && (g_reactor_warning_active == 0)) {
        gl_palette_rotate(0x77,0x7f);
        gl_palette_rotate(0x72,0x68);
        gl_palette_rotate(0x48,0x52);
        gl_71c37(frame.panel_index * 0x10 + (DAT_001896a0 + 0x34));
        if (frame.highlight != 0) {
          gl_panel_light((unsigned int)frame.highlight,frame.highlight_on);
        }
        frame.needs_redraw = '\x01';
        frame.redraw_tick = engineering_game_tick + 0x12;
      }
      if ((!!(frame.needs_redraw)) && (g_reactor_warning_active == 0)) {
        gl_palette_flush();
      }
      frame.needs_redraw = '\0';
      mouse_poll(DAT_001896a0 + 4);
      frame.key_event = (int *)key_read_struct();
      if (*frame.key_event == 0x1b) {
        esc_exit_menu();
        sprite_2769f();
        frame.panel_done = '\x01';
      }
      gl_7205a(g_player_ship + 0x58);
      gl_update_ship_power(g_player_ship);
      gl_733b0(frame.panel_index * 0x10 + (DAT_001896a0 + 0x34));
      if (frame.panel_index == 1) {
        frame.ship_engineering = (char *)g_player_ship + 0x58;
        runtime_b0b03(frame.reactor_display,"%d",*(undefined4 *)(frame.ship_engineering + 0x48));
        cpputils_fill_rect(0x15e,0x150,0x1a4,0x15e,0);
        awayteam_draw_panel_text(0x15e,0x150,frame.reactor_display);
        awayteam_update_span_bounds(0x15e,0x150,0x1a4,0x15e);
      }
      sprite_2769f();
      audio_756a4();
      /* Find the first visible control under the cursor. */
      frame.hovered = 0;
      frame.hover_index = 0xffffffff;
      for (frame.item_index = 0; frame.item_index < (unsigned int)frame.panel->item_count; frame.item_index++) {
        if ((((*(int *)(DAT_001896a0 + 0x10) > frame.panel->items[frame.item_index].bounds.left) && (*(int *)(DAT_001896a0 + 0x14) > frame.panel->items[frame.item_index].bounds.top)) && (*(int *)(DAT_001896a0 + 0x10) < frame.panel->items[frame.item_index].bounds.right)) && (((*(int *)(DAT_001896a0 + 0x14) < frame.panel->items[frame.item_index].bounds.bottom && frame.panel->items[frame.item_index].visible != 0) && ((frame.panel->items[frame.item_index].next_activation_tick < engineering_game_tick || (frame.panel->items[frame.item_index].kind == 4)))))) {
          frame.hovered = &frame.panel->items[frame.item_index];
          frame.hover_index = frame.item_index;
          if (frame.hovered->kind == 4) {
            frame.gauge = (int)frame.hovered->control;
            mech_6d22c(*(undefined4 *)(frame.gauge + 0x2c),(uint)frame.showing_gauge);
            frame.showing_gauge = 1;
            gl_71d2d(&frame.highlight,*(undefined4 *)(frame.gauge + 0x2c));
          }
          else {
            frame.highlight = 0;
            if (frame.showing_gauge != (byte)0) {
              cpputils_fill_rect(100,0x18d,0xe6,0x196,0xa9);
              cpputils_fill_rect(100,0x19d,0xe6,0x1a6,0);
              cpputils_fill_rect(100,0x1a9,0xe6,0x1b2,0);
              cpputils_fill_rect(100,0x1b5,0xe6,0x1be,0);
              cpputils_fill_rect(100,0x1c2,0xe6,0x1cb,0);
              cpputils_fill_rect(100,0x1d3,0xe6,0x1dc,0xa1);
              awayteam_update_span_bounds(0x62,0x189,0xfa,0x1de);
              frame.showing_gauge = 0;
            }
          }
          if (frame.hovered->on_hover != 0) {
            ((void (*)(EngineeringScreenItem *))frame.hovered->on_hover)(frame.hovered);
          }
          break;
        }
      }
      if (frame.hovered) {
        if (((frame.hovered->next_activation_tick < engineering_game_tick) || (frame.hovered->kind == 4)) && ((*(signed char *)(DAT_001896a0 + 6) != (signed char)'\0' || (*(signed char *)(DAT_001896a0 + 5) != (signed char)'\0')))) {
          if (frame.hovered->activation_sound != 0) {
            units_control_audio((char *)frame.hovered->activation_sound,1,8,0U,shiploop_get_dat_102ac4());
          }
          if (frame.hovered->before_activate != 0) {
            ((void (*)(void *))frame.hovered->before_activate)(frame.hovered->control);
          }
          if (frame.hovered->on_activate != 0) {
            ((void (*)(void *))frame.hovered->on_activate)(frame.hovered->control);
          }
          if (frame.hovered->after_activate != 0) {
            ((void (*)(void *))frame.hovered->after_activate)(frame.hovered->control);
          }
          frame.hovered->next_activation_tick = engineering_game_tick + 0x91;
          frame.clicked_item_kind = frame.hovered->kind;
          goto dispatch_control;
          select_panel:
            frame.panel_index = util_288ff(frame.hovered->control);
            *(int *)(*(int *)(DAT_001896a0 + frame.panel_index * 0x10 + 0x38) + frame.hover_index * 0x54 + 0x28) = frame.hovered->next_activation_tick;
            frame.panel_done = 1;
            goto after_control;
          drag_gauge:
            gl_gauge_drag(g_player_ship,frame.panel_index * 0x10 + (DAT_001896a0 + 0x34),frame.hovered->control);
            frame.panel_done = 1;
            goto after_control;
          dispatch_control:
            if (frame.clicked_item_kind >= 4) {
              if (frame.clicked_item_kind <= 4) {
                goto drag_gauge;
              }
              if (frame.clicked_item_kind == 5) {
                goto select_panel;
              }
            }
          after_control:
          *(undefined1 *)(DAT_001896a0 + 6) = 0;
          *(volatile undefined1 *)(DAT_001896a0 + 7) = *(volatile undefined1 *)(DAT_001896a0 + 6);
          *(undefined4 *)(DAT_001896a0 + 0xc) = 0;
        }
      }
      else {
        if ((*(signed char *)(DAT_001896a0 + 7) != (signed char)'\0') || (*(signed char *)(DAT_001896a0 + 5) != (signed char)'\0')) {
          *(undefined1 *)(DAT_001896a0 + 6) = 0;
          *(volatile undefined1 *)(DAT_001896a0 + 7) = *(volatile undefined1 *)(DAT_001896a0 + 6);
          *(undefined4 *)(DAT_001896a0 + 0xc) = 0;
        }
        cpputils_fill_rect(100,0x18d,0xe6,0x196,0xa9);
        cpputils_fill_rect(100,0x19d,0xe6,0x1a6,0);
        cpputils_fill_rect(100,0x1a9,0xe6,0x1b2,0);
        cpputils_fill_rect(100,0x1b5,0xe6,0x1be,0);
        cpputils_fill_rect(100,0x1c2,0xe6,0x1cb,0);
        cpputils_fill_rect(100,0x1d3,0xe6,0x1dc,0xa1);
      }

      /* Handle controls that request a mode change or open a secondary panel. */
      for (frame.item_index = 0; frame.item_index < (unsigned int)frame.panel->item_count; frame.item_index++) {
        if (frame.panel->items[frame.item_index].kind == 1) {
          if (!button_release_if_due((char *)frame.panel->items[frame.item_index].control)) {
            goto check_aux_button;
          }
          frame.button_action = frame.item_index;
          goto dispatch_button;
            close_engineering:
              if (((engineering_space_flags & 4) != 0) && ((engineering_space_flags & 8) == 0)) {
                space_space_combat_reduced();
              }
              frame.panel_done = '\x01';
              frame.engineering_open = '\0';
              g_space_mode = 0;
              goto after_button;
            open_combat:
              if ((engineering_space_flags & 8) != 0) {
                frame.panel_done = '\x01';
                frame.engineering_open = '\0';
                g_space_mode = 7;
              }
              else {
                g_space_flags |= 2;
                g_power_screen_active = '\0';
                if ((engineering_space_flags & 4) != 0) {
                  cpputils_show_picture("spc00a.pic",0x21);
                  awayteam_update_span_bounds(0,0,0x27f,0x1df);
                  g_flight_flag_c = '\x01';
                  frame.combat_result = spcutil_827c4();
                }
                else {
                  frame.combat_result = space_80e90();
                }
                if (frame.combat_result == 0) {
                  frame.engineering_open = '\0';
                  g_space_mode = 0;
                }
                else if ((frame.combat_result & 0xfe) == 0xfe) {
                  frame.engineering_open = '\0';
                  g_space_mode = frame.combat_result;
                  g_reactor_warning_active = 1;
                }
                else {
                  g_reactor_warning_active = 0;
                  cpputils_show_picture("eng00a.pic",0x21);
                  awayteam_update_span_bounds(0,0,0x27f,0x1df);
                  units_control_audio((char *)"ENGAMB.RAC",0,8,1U,shiploop_get_dat_102ac4());
                }
                frame.panel_done = '\x01';
                if ((g_difficulty == 0) && (g_ai_active != 0)) {
                  g_power_screen_active = '\x01';
                }
                for (frame.item_index = 5; frame.item_index < 10; frame.item_index++) {
                  if (frame.panel->items[frame.item_index].next_activation_tick > frame.panel_entry_tick) {
                    frame.restored_cooldown = frame.panel->items[frame.item_index].next_activation_tick;
                  }
                  else {
                    frame.restored_cooldown = frame.panel_entry_tick;
                  }
                  frame.panel->items[frame.item_index].next_activation_tick = frame.restored_cooldown;
                }
              }
              goto after_button;
          dispatch_button:
            if (frame.button_action <= 0) {
              goto close_engineering;
            }
            if (frame.button_action == 1) {
              goto open_combat;
            }
          after_button:
            ;
        }
        check_aux_button:
        if (frame.panel->items[frame.item_index].kind == 7) {
          if (!toggle_release_if_due((char *)frame.panel->items[frame.item_index].control) || frame.item_index != 3) {
            continue;
          }
          mech_6bbe0(*(undefined4 *)(DAT_001896a0 + 200));
          ai_unknown_room_id(9,(uint)*(byte *)(DAT_001896a0 + 0xac));
          frame.panel_done = '\0';
          frame.engineering_open = '\x01';
        }
      }
    }
  }
  if (!!(g_power_screen_active)) {
    g_power_screen_active = '\0';
  }
  if (!g_Combat_211380 || !*(int *)&g_Combat_211380->field_0xc ||
      !*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x24) || (g_space_mode & 0xfe) == 0xfe) {
    goto stop_ambient_sound;
  }
  g_space_mode = 0x1fe;
stop_ambient_sound:
  sounds_enable_ambient(0);
  frame.return_mode = g_space_mode;
  return frame.return_mode;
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
  if (*(char *)(g_space_env_ptr + 0x75) != (char)0) {
    *(int *)(item + 0x60) = *(int *)(*(int *)(g_space_env_ptr + 0xc) + 0x38);
    *(int *)(item + 0x64) = *(int *)(*(int *)(g_space_env_ptr + 0xc) + 0x3c);
  }
  else {
    *(int *)(item + 0x60) = *(int *)(*(int *)(g_space_env_ptr + 0xc) + 0x3c);
    *(int *)(item + 0x64) = *(int *)(*(int *)(g_space_env_ptr + 0xc) + 0x38);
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
  if (*(char *)(DAT_001896a0 + 0xac) != (char)0) {
    *(int *)(item + 0x60) = *(int *)(*(int *)(DAT_001896a0 + 0x84) + 0x2c);
    *(int *)(item + 0x64) = *(int *)(*(int *)(DAT_001896a0 + 0x84) + 0x30);
  }
  else {
    *(int *)(item + 0x60) = *(int *)(*(int *)(DAT_001896a0 + 0x84) + 0x30);
    *(int *)(item + 0x64) = *(int *)(*(int *)(DAT_001896a0 + 0x84) + 0x2c);
  }
  if (g_ui_mode == 9)
    toggle_draw_released(item);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x6b9c3, 541 bytes. */

void mech_6b9c3(int param_1)

{
  int local_24;
  int local_20;
  int local_1c;
  uint local_18;
  bool local_14;
  
  local_14 = false;
  if (g_space_env_ptr != 0) {
    if (*(signed char *)(g_space_env_ptr + 0x75) == (signed char)'\0') {
      *(undefined1 *)(g_space_env_ptr + 0x75) = 1;
    }
    else {
      *(undefined1 *)(g_space_env_ptr + 0x75) = 0;
    }
    if (*(signed char *)(g_space_env_ptr + 0x75) != (signed char)'\0') {
      sound_cue_play(5,0);
      sound_cue_queue(7,0);
      if ((g_Combat_211380 != (Combat *)0x0) && (1 < *(uint *)g_Combat_211380)) {
        for (local_18 = 1; local_18 < *(uint *)g_Combat_211380; local_18 = local_18 + 1) {
          if ((*(unsigned *)(*(int *)(&g_Combat_211380->field_0x10 + local_18 * 4) + 0x2b) & 8) == 0) {
            local_14 = true;
          }
        }
        if (local_14) {
          fx_7a560();
          g_space_anim_a = 0;
          anim_794a0();
          anim_79164();
          *(undefined4 *)(*(int *)(*(int *)(g_space_env_ptr + 0x28) + 0xe3c) + 4) = 100;
          *(undefined4 *)(*(int *)(*(int *)(g_space_env_ptr + 0x28) + 0xe90) + 4) = 100;
          if (!!(g_menu_dirty)) {
            tactics_7d55e(*(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x550));
          }
          if (g_space_fx_mode != 4) {
            fx_7a2cc(4);
          }
        }
      }
      *(undefined1 *)(*(int *)&g_Combat_211380->field_0xc + 0x554) = 1;
    }
    else {
      *(undefined1 *)(*(int *)&g_Combat_211380->field_0xc + 0x554) = 0;
      *(undefined1 *)(*(int *)&g_Combat_211380->field_0xc + 0x1c4) = 0;
      *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x1b8) = 0;
      *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x1bc) = 0;
      *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x1c0) = 0;
      *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x160) = 0;
      *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x164) = 0;
      *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x168) = 0;
    }
    if (param_1 != 0) {
      mech_space_toggle_button(param_1);
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x6bbe0, 166 bytes. */

void mech_6bbe0(int param_1)

{
  if (DAT_001896a0 != 0) {
    if (*(signed char *)(DAT_001896a0 + 0xac) == (signed char)'\0') {
      *(undefined1 *)(DAT_001896a0 + 0xac) = 1;
  int local_14;
    }
    else {
      *(undefined1 *)(DAT_001896a0 + 0xac) = 0;
    }
    if (*(signed char *)(DAT_001896a0 + 0xac) != (signed char)'\0') {
      sound_cue_play(6,0);
      sound_cue_queue(9,0);
      fx_7a025(g_space_fx_mode);
    }
    if (param_1 != 0) {
      mech_autopower_button(param_1);
    }
  }
  return;
}

undefined4 mech_could_allocate_enough(void)

{
  void *pvVar1;
  uint local_1c;
  uint local_18;
  int local_14;

  pvVar1 = mech_oops_could_create("eng01b.mrg");
  *(void **)(DAT_001896a0 + 0x84) = pvVar1;
  if (*(int *)(DAT_001896a0 + 0x84) == 0) {
    mono_print("%s\n","Could not load bitmaps in CycleEngEnv()!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\mech.cpp",0x44e);
    sttng_fatal_error(0,"Could not load bitmaps in CycleEngEnv()!",config_error_exit_code());
  }
  *(undefined **)(DAT_001896a0 + 200) = &g_engineering_panel_c8;
  *(undefined **)(DAT_001896a0 + 0xc4) = &g_engineering_panel_c4;
  *(undefined **)(DAT_001896a0 + 0xbc) = &g_engineering_panel_bc;
  *(undefined **)(DAT_001896a0 + 0xc0) = &g_engineering_panel_c0;
  *(undefined **)(DAT_001896a0 + 0xb8) = &g_engineering_panel_b8;
  *(undefined **)(DAT_001896a0 + 0xb4) = &g_engineering_panel_b4;
  *(undefined **)(DAT_001896a0 + 0xb0) = &g_engineering_panel_b0;
  *(undefined4 *)(DAT_001896a0 + 0x34) = 0x36;
  *(undefined4 *)(DAT_001896a0 + 0x44) = 0x34;
  *(undefined4 *)(DAT_001896a0 + 0x54) = 0x30;
  *(undefined4 *)(DAT_001896a0 + 100) = 0x23;
  *(undefined4 *)(DAT_001896a0 + 0x74) = 0x28;
  for (local_18 = 0; local_18 < 5; local_18++) {
    pvVar1 = _ncalloc(*(int *)(local_18 * 0x10 + DAT_001896a0 + 0x34) * 0x54,0xf79f9);
    *(void **)(DAT_001896a0 + local_18 * 0x10 + 0x38) = pvVar1;
    if (*(int *)(local_18 * 0x10 + DAT_001896a0 + 0x38) == 0) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Could not allocate enough screen item space!", "..\\engineer\\mech.cpp",0x464);
      runtime_b1bbd(0xffffffff);
    }
    for (local_1c = 0; local_1c < *(uint *)(local_18 * 0x10 + DAT_001896a0 + 0x34);
        local_1c = local_1c + 1) {
      util_28834(*(int *)(DAT_001896a0 + local_18 * 0x10 + 0x38) + local_1c * 0x54);
    }
  }
  dbgmenu_tools_memory_sanity_check();
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x18) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x6c);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x34) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x70);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x50) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x84);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x6c) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x88);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x88) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x7c);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0xa4) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x80);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0xc0) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x74);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0xdc) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x78);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0xf8) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 100);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x114) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x68);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x130) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x8c);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x14c) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x90);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x168) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0xa0);
  for (local_1c = 0; local_1c < 0x46; local_1c++) {
    if ((*(unsigned *)(*(int *)(DAT_001896a0 + 0xc0) + local_1c * 0x30 + 0x18) & 0x20) != 0) {
      *(undefined4 *)(*(int *)(DAT_001896a0 + 0xc0) + local_1c * 0x30 + 0x28) =
           *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 4);
    }
    if ((*(unsigned *)(*(int *)(DAT_001896a0 + 0xc0) + local_1c * 0x30 + 0x18) & 0x10) != 0) {
      *(undefined4 *)(*(int *)(DAT_001896a0 + 0xc0) + local_1c * 0x30 + 0x28) =
           **(undefined4 **)(DAT_001896a0 + 0x84);
    }
    if ((*(unsigned *)(*(int *)(DAT_001896a0 + 0xc0) + local_1c * 0x30 + 0x19) & 0x10) != 0) {
      *(undefined4 *)(*(int *)(DAT_001896a0 + 0xc0) + local_1c * 0x30 + 0x28) =
           *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x94);
      *(undefined4 * )(local_1c * 0x30 + *(int * )(DAT_001896a0 + 0xc0) + 4) = 0;
      *(undefined4 *)(*(int *)(DAT_001896a0 + 0xc0) + local_1c * 0x30) = 0;
    }
    *(undefined4 *)(*(int *)(DAT_001896a0 + 0xc0) + local_1c * 0x30 + 0xc) = 0xffffffff;
    *(undefined4 *)(*(int *)(DAT_001896a0 + 0xc0) + local_1c * 0x30 + 8) = 0xffffffff;
  }
  dbgmenu_tools_memory_sanity_check();
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xc4) + 0x38) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x28);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xc4) + 0x3c) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x1c);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xc4) + 0x78) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x24);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xc4) + 0x7c) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x14);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xc4) + 0xb8) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x20);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xc4) + 0xbc) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x18);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 200) + 0x48) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0xc);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 200) + 0x4c) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x10);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 200) + 0x60) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x2c);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 200) + 100) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x30);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb4) + 4) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x44);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb4) + 8) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x58);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb4) + 0x44) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x40);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb4) + 0x48) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x54);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb4) + 0x84) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x3c);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb4) + 0x88) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x50);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb4) + 0xc4) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x38);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb4) + 200) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x4c);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb4) + 0x104) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x34);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb4) + 0x108) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0x84) + 0x48);
  dbgmenu_tools_memory_sanity_check();
  for (local_1c = 0; local_1c < 5; local_1c++) {
    *(undefined1 *)(*(int *)(DAT_001896a0 + 0xb4) + local_1c * 0x40) = 0;
  }
  mech_build_panel_items((EngineeringPanel *)(DAT_001896a0 + 0x34),0,1,0x2d,0x3a,0x1c,0x25,0x36,0x45);
  mech_build_panel_items((EngineeringPanel *)(DAT_001896a0 + 0x44),2,3,0x14,0x22,0xd,0x15,0x1a,0x29);
  *(undefined **)(*(int *)(DAT_001896a0 + 0x48) + 0xcfc) = &g_engineering_text_a;
  *(undefined **)(*(int *)(DAT_001896a0 + 0x48) + 0xda4) = &g_engineering_text_b;
  mech_build_panel_items((EngineeringPanel *)(DAT_001896a0 + 0x54),4,5,0,0xb,0,7,0,0xf);
  mech_build_panel_items((EngineeringPanel *)(DAT_001896a0 + 100),6,7,0xc,0x13,8,0xc,0x10,0x19);
  mech_build_panel_items((EngineeringPanel *)(DAT_001896a0 + 0x74),8,9,0x23,0x2c,0x16,0x1b,0x2a,0x35);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0x38) + 0x112c) = 6;
  *(int *)(*(int *)(DAT_001896a0 + 0x38) + 0x1130) = *(int *)(DAT_001896a0 + 0xb0) + 0x118;
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0x38) + 0x1114) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x118);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0x38) + 0x1118) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x11c);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0x38) + 0x111c) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x120);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0x38) + 0x1120) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x124);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0x38) + 0x1180) = 6;
  *(int *)(*(int *)(DAT_001896a0 + 0x38) + 0x1184) = *(int *)(DAT_001896a0 + 0xb0) + 0x134;
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0x38) + 0x1168) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x134);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0x38) + 0x116c) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x138);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0x38) + 0x1170) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x13c);
  *(undefined4 *)(*(int *)(DAT_001896a0 + 0x38) + 0x1174) =
       *(undefined4 *)(*(int *)(DAT_001896a0 + 0xb0) + 0x140);
  dbgmenu_tools_memory_sanity_check();
  return (int)(1);
}

/** The image controls with separately positioned primary and secondary graphics. */
struct EngineeringImageButton {
  byte unknown_00[0x20];
  EngineeringBounds bounds;
  byte unknown_30[0x10];
};

/** One engineering panel selection button and its hit rectangle. */
struct EngineeringPanelButton {
  byte unknown_00[0x28];
  EngineeringBounds bounds;
  byte unknown_38[8];
};

/** Two-part engineering switch with a single hit rectangle. */
struct EngineeringModeSwitch {
  byte unknown_00[0x30];
  EngineeringBounds bounds;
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
  byte unknown_00[0x10];
  int x;
  int y;
  byte unknown_18[0x18];
};

/** An engineering text or image label and its hit rectangle. */
struct EngineeringPanelLabel {
  EngineeringBounds bounds;
  byte unknown_10[0xc];
};

/** View of the resource tables at the end of the engineering environment. */
struct EngineeringControlTables {
  byte unknown_00[0x88];
  int panel_change_sound;
  int image_button_sound;
  byte unknown_90[0x1c];
  byte difficulty_switch;
  byte unknown_ad[3];
  EngineeringPanelLabel *labels;
  EngineeringPanelButton *panel_buttons;
  EngineeringPackedBounds *hotspots;
  EngineeringRectControl *rect_controls;
  EngineeringGauge *gauges;
  EngineeringImageButton *image_buttons;
  EngineeringModeSwitch *mode_switch;
};

#define engineering_controls (*(EngineeringControlTables **)&DAT_001896a0)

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
    panel->items[item_index].control = &engineering_controls->image_buttons[control_index];
    panel->items[item_index].bounds.left = engineering_controls->image_buttons[control_index].bounds.left;
    panel->items[item_index].bounds.top = engineering_controls->image_buttons[control_index].bounds.top;
    panel->items[item_index].bounds.right = engineering_controls->image_buttons[control_index].bounds.right;
    panel->items[item_index].bounds.bottom = engineering_controls->image_buttons[control_index].bounds.bottom;
    panel->items[item_index].interaction_state = 0;
    panel->items[item_index].on_activate = (void *)button_press;
    panel->items[item_index].activation_sound = engineering_controls->image_button_sound;
    ++item_index;
  }

  panel->items[item_index].kind = ENG_ITEM_MODE_SWITCH;
  panel->items[item_index].control = engineering_controls->mode_switch;
  panel->items[item_index].enabled_for_difficulty = engineering_controls->difficulty_switch;
  panel->items[item_index].bounds.left = engineering_controls->mode_switch->bounds.left;
  panel->items[item_index].bounds.top = engineering_controls->mode_switch->bounds.top;
  panel->items[item_index].bounds.right = engineering_controls->mode_switch->bounds.right;
  panel->items[item_index].bounds.bottom = engineering_controls->mode_switch->bounds.bottom;
  panel->items[item_index].interaction_state = 0;
  panel->items[item_index].on_activate = (void *)toggle_draw_pressed;
  ++item_index;

  for (control_index = 0; control_index < 5; control_index++) {
    panel->items[item_index].kind = ENG_ITEM_PANEL_BUTTON;
    panel->items[item_index].control = &engineering_controls->panel_buttons[control_index];
    panel->items[item_index].bounds.left = engineering_controls->panel_buttons[control_index].bounds.left;
    panel->items[item_index].bounds.top = engineering_controls->panel_buttons[control_index].bounds.top;
    panel->items[item_index].bounds.right = engineering_controls->panel_buttons[control_index].bounds.right;
    panel->items[item_index].bounds.bottom = engineering_controls->panel_buttons[control_index].bounds.bottom;
    panel->items[item_index].interaction_state = 0;
    panel->items[item_index].activation_sound = engineering_controls->panel_change_sound;
    ++item_index;
  }

  for (control_index = 0; control_index <= (unsigned)(last_rect_control - first_rect_control); control_index++) {
    panel->items[item_index].kind = ENG_ITEM_RECT_CONTROL;
    panel->items[item_index].control = &engineering_controls->rect_controls[control_index + first_rect_control];
    panel->items[item_index].bounds.left = engineering_controls->rect_controls[control_index + first_rect_control].bounds.left;
    panel->items[item_index].bounds.top = engineering_controls->rect_controls[control_index + first_rect_control].bounds.top;
    panel->items[item_index].bounds.right = engineering_controls->rect_controls[control_index + first_rect_control].bounds.right + 2;
    panel->items[item_index].bounds.bottom = engineering_controls->rect_controls[control_index + first_rect_control].bounds.bottom;
    panel->items[item_index].interaction_state = 0;
    ++item_index;
  }

  for (control_index = 0; control_index <= (unsigned)(last_gauge - first_gauge); control_index++) {
    panel->items[item_index].kind = ENG_ITEM_GAUGE;
    panel->items[item_index].control = &engineering_controls->gauges[control_index + first_gauge];
    panel->items[item_index].bounds.left = engineering_controls->gauges[control_index + first_gauge].x - 7;
    panel->items[item_index].bounds.top = engineering_controls->gauges[control_index + first_gauge].y - 3;
    panel->items[item_index].bounds.right = engineering_controls->gauges[control_index + first_gauge].x + 0x7a;
    panel->items[item_index].bounds.bottom = engineering_controls->gauges[control_index + first_gauge].y + 0x15;
    panel->items[item_index].interaction_state = 0;
    ++item_index;
  }

  // The packed rectangle uses signed 16-bit screen coordinates.
  for (control_index = 0; control_index <= (unsigned)(last_hotspot - first_hotspot); control_index++) {
    panel->items[item_index].kind = ENG_ITEM_HOTSPOT;
    panel->items[item_index].control = &engineering_controls->hotspots[control_index + first_hotspot];
    panel->items[item_index].bounds.left = engineering_controls->hotspots[control_index + first_hotspot].left;
    panel->items[item_index].bounds.top = (*(const int *)&engineering_controls->hotspots[control_index + first_hotspot].left >> 16);
    panel->items[item_index].bounds.right = (*(const int *)&engineering_controls->hotspots[control_index + first_hotspot].top >> 16);
    panel->items[item_index].bounds.bottom = (*(const int *)&engineering_controls->hotspots[control_index + first_hotspot].right >> 16);
    panel->items[item_index].interaction_state = 0;
    ++item_index;
  }

  panel->items[item_index].kind = ENG_ITEM_LABEL;
  panel->items[item_index].control = &engineering_controls->labels[first_label];
  panel->items[item_index].bounds.left = engineering_controls->labels[first_label].bounds.left;
  panel->items[item_index].bounds.top = engineering_controls->labels[first_label].bounds.top;
  panel->items[item_index].bounds.right = engineering_controls->labels[first_label].bounds.right;
  panel->items[item_index].bounds.bottom = engineering_controls->labels[first_label].bounds.bottom;
  panel->items[item_index].interaction_state = 0;
  ++item_index;

  panel->items[item_index].kind = ENG_ITEM_LABEL;
  panel->items[item_index].control = &engineering_controls->labels[second_label];
  panel->items[item_index].bounds.left = engineering_controls->labels[second_label].bounds.left;
  panel->items[item_index].bounds.top = engineering_controls->labels[second_label].bounds.top;
  panel->items[item_index].bounds.right = engineering_controls->labels[second_label].bounds.right;
  panel->items[item_index].bounds.bottom = engineering_controls->labels[second_label].bounds.bottom;
  panel->items[item_index].interaction_state = 0;
  ++item_index;

  panel->items[item_index].kind = ENG_ITEM_LABEL;
  panel->items[item_index].control = &engineering_controls->labels[12];
  panel->items[item_index].bounds.left = engineering_controls->labels[12].bounds.left;
  panel->items[item_index].bounds.top = engineering_controls->labels[12].bounds.top;
  panel->items[item_index].bounds.right = engineering_controls->labels[12].bounds.right;
  panel->items[item_index].bounds.bottom = engineering_controls->labels[12].bounds.bottom;
  panel->items[item_index].interaction_state = 0;

  dbgmenu_tools_memory_sanity_check();
}
#undef engineering_controls

struct MrgArchive;
MrgArchive *resmgr_free_entry_data(MrgArchive *archive, int flags);   /**< DOS 0x21b24: free an archive's entries */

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
  int result;
  MrgArchive *archive;
  unsigned i;

  for (i = 0; i < 5; i++) {
    if (g_eng_images->panels[i].image != 0)
      sprite_free(g_eng_images->panels[i].image, "..\\engineer\\mech.cpp", 0x57f);
    g_eng_images->panels[i].image = 0;
  }
  sprite_free(*(int *)(DAT_001896a0 + 0x84), "..\\engineer\\mech.cpp", 0x584);
  if (g_mech_create_failed != 0) {
    archive = (MrgArchive *)g_mech_create_failed;
    if (archive != 0)
      result = util_free(resmgr_free_entry_data(archive, 0));
    else
      result = 0;
    g_mech_create_failed = 0;
  }
  memset((void *)(DAT_001896a0 + 0x88), 0, 0x14);
}

void * mech_oops_could_create(undefined4 param_1)

{
  {
  int local_2c;
  int local_34;
  int local_1c;
  int local_14;
  int local_28;
  uint local_24;
  void *pvVar2;
  int local_30;
  int local_20;
  int local_18;

  if (g_mech_create_failed != 0) {
    if (g_mech_create_failed != 0) {
      util_free(((Menu *)resmgr_free_entry_data((MrgArchive *)g_mech_create_failed,0)));
    }
    g_mech_create_failed = 0;
  }
  pvVar2 = util_alloc_zeroed(0x10,"..\\engineer\\mech.cpp",0x5aa);
  if (pvVar2 != (void *)0x0) {
    local_34 = resmgr_21aa9(pvVar2,param_1);
  }
  else {
    local_34 = 0;
  }
  g_mech_create_failed = local_34;
  local_30 = phasanim_42d80(local_34);
  pvVar2 = _ncalloc((int)local_30 << 2,"BITMPS","..\\engineer\\mech.cpp",0x5ae);
  if (pvVar2 == (void *)0x0) {
    mono_print("Oops! Could not create bitmap lookup table!");
  }
  for (local_24 = 0; local_24 < (uint)(int)local_30; local_24 = local_24 + 1) {
    local_2c = resmgr_entry_ptr(g_mech_create_failed,(int)(short)local_24);
    *(int *)(local_24 * 4 + (int)pvVar2) = local_2c;
  }
  *(undefined4 *)(DAT_001896a0 + 0x88) = g_space_env_c;
  *(undefined4 *)(DAT_001896a0 + 0x8c) = g_space_env_a;
  return pvVar2;
  }
}

/** Hide the five engineering panel windows: each window (panel image record +0) gets visible byte 0, hidden
 *  byte (+0xa8) 1 and the hail-style draw hook (+0xe8, anim_hail_type_had); then ask for a redraw.
 *  @note DOS VA 0x6d13c [asm]. */
void mech_panels_hide(void)
{
  int i;

  for (i = 0; i < 5; i++) {
    *(char *)g_eng_images->panels[i].image = 0;
    *(char *)(g_eng_images->panels[i].image + 0xa8) = 1;
    *(code **)(g_eng_images->panels[i].image + 0xe8) = (code *)(anim_hail_type_had);
  }
  g_flight_flag_c = 1;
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
  g_flight_flag_c = 1;
}

void mech_6d22c(Menu *param_1,undefined4 param_2)

{
  signed char local_44 [40];
  float local_1c;
  float local_18;
  float local_14;
  
  if (((((signed char)param_2 != '\0') || ((uint)(g_mech_cache_value) != (uint)(param_1))) || (g_mech_cache_a != (*(undefined4 *)&param_1->field17_0x30))) || (g_mech_cache_b != param_1->field38_0x60)) {
    g_mech_cache_value = (undefined4)(param_1);
    if ((param_1->field13_0x20 == 6) || (param_1->field13_0x20 == 5)) {
      local_14 = (float)(*(undefined4 *)&param_1->field17_0x30) / (float)param_1->field22_0x38;
      local_18 = (float)((float)*(int *)&param_1->field_0x78 / (float)(*(double *)&g_mech_gauge_divisor));
    }
    if (param_1->field13_0x20 == 6) {
      if ((float)(*(double *)&g_mech_gauge_limit_1) <= local_14) {
        local_14 = (local_14 + (float)(*(double *)&g_mech_gauge_offset_1)) * (float)(*(double *)&g_mech_gauge_scale_1) + 1.0;
      }
      g_mech_cache_a = (int)ROUND(__CHP(g_x87_lost));
    }
    else if (param_1->field13_0x20 == 5) {
      if ((float)(*(double *)&g_mech_gauge_limit_2) <= local_14) {
        local_14 = (local_14 + (float)(*(double *)&g_mech_gauge_offset_2)) * (float)(*(double *)&g_mech_gauge_scale_2) + 1.0;
      }
      g_mech_cache_a = (int)ROUND(__CHP(g_x87_lost));
    }
    else {
      g_mech_cache_a = *(undefined4 *)&param_1->field17_0x30;
    }
    g_mech_cache_b = param_1->field38_0x60;
    awayteam_save_draw_state();
    awayteam_select_font(0);
    cpputils_fill_rect(100,0x18d,0xe6,0x196,0xa9);
    cpputils_fill_rect(100,0x19d,0xe6,0x1a6,0);
    cpputils_fill_rect(100,0x1a9,0xe6,0x1b2,0);
    cpputils_fill_rect(100,0x1b5,0xe6,0x1be,0);
    cpputils_fill_rect(100,0x1c2,0xe6,0x1cb,0);
    cpputils_fill_rect(100,0x1d3,0xe6,0x1dc,0xa1);
    awayteam_set_text_colors(0xad,0xa1);
    screen_draw_text_alias(100,0x18d,param_1);
    if (param_1->field38_0x60 != 0) {
      awayteam_set_text_colors(0xff,0xa9);
      local_1c = (float)((float)(int)g_mech_cache_b / 60.0);
      runtime_b0b03(local_44,"%3.4f minutes to repair",(double)(float)local_1c);
      screen_draw_text_alias(100,0x1d3,(Menu *)local_44);
    }
    else {
      awayteam_set_text_colors(0xad,0);
      if (param_1->field13_0x20 != 2) {
        runtime_b0b03(local_44,"%3.2f",(double)param_1->field22_0x38 / (*(double *)&g_mech_power_divisor));
        screen_draw_text_alias(100,0x19d,(Menu *)local_44);
        screen_draw_text_alias(0x86,0x19d,(Menu *)"MW");
        runtime_b0b03(local_44,"%3.2f",(double)g_mech_cache_a / (*(double *)&g_mech_power_divisor));
        screen_draw_text_alias(100,0x1a9,(Menu *)local_44);
        screen_draw_text_alias(0x86,0x1a9,(Menu *)"MW");
        local_14 = (float)param_1->field22_0x38 * ((float)(int)param_1->field24_0x40 / (*(float *)&g_mech_ratio_divisor_a));
        runtime_b0b03(local_44,"%3.3f",(double)local_14);
        screen_draw_text_alias(100,0x1b5,(Menu *)local_44);
        screen_draw_text_alias(0x86,0x1b5,(Menu *)"sec");
        local_14 = (float)param_1->field22_0x38 * ((float)(int)param_1->field25_0x44 / (*(float *)&g_mech_ratio_divisor_a));
        runtime_b0b03(local_44,"%3.3f",(double)local_14);
        screen_draw_text_alias(100,0x1c2,(Menu *)local_44);
        screen_draw_text_alias(0x86,0x1c2,(Menu *)"sec");
        awayteam_set_text_colors(0xa3,0xa9);
        screen_draw_text_alias(100,0x1d3,(Menu *)"100% OPERATIONAL");
      }
      else {
        runtime_b0b03(local_44,"%d",param_1->field22_0x38);  /* [asm] 0x6d630 */
        screen_draw_text_alias(100,0x19d,(Menu *)local_44);
        screen_draw_text_alias(0x86,0x19d,(Menu *)"torps");
        runtime_b0b03(local_44,"%d",g_mech_cache_a);  /* [asm] 0x6d673 */
        screen_draw_text_alias(100,0x1a9,(Menu *)local_44);
        screen_draw_text_alias(0x86,0x1a9,(Menu *)"loaded");
        local_14 = (float)param_1->field22_0x38 * ((float)(int)param_1->field24_0x40 / (*(float *)&g_mech_ratio_divisor_b));
        runtime_b0b03(local_44,"%3.3f",(double)local_14);
        screen_draw_text_alias(100,0x1b5,(Menu *)local_44);
        screen_draw_text_alias(0x86,0x1b5,(Menu *)"sec");
        strcpy(local_44,"2.35");
        screen_draw_text_alias(100,0x1c2,(Menu *)local_44);
        screen_draw_text_alias(0x86,0x1c2,(Menu *)"sec");
        awayteam_set_text_colors(0xa3,0xa9);
        screen_draw_text_alias(100,0x1d3,(Menu *)"100% OPERATIONAL");
      }
    }
    awayteam_update_span_bounds(0x62,0x189,0xfa,0x1de);
    awayteam_restore_draw_state();
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x6d7a0, 97 bytes. */

undefined4 mech_6d7a0(undefined4 param_1)

{
  if (g_countdown_deadline != 0) {
    param_1 = 0x1fe;
    g_reactor_warning_active = 1;
  }
  if (g_player_ship != 0) {
    if (*(int * )(*(int * )(g_player_ship + 0x20) + 0xe34) <= 0) {
      param_1 = 0x1fe;
      g_reactor_warning_active = 1;
    }
  }
  return param_1;
}

