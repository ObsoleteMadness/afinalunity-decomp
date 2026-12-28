/** @file mech.cpp */

#include "colors.h"
#include "fatal.h"
#include "minmax.h"
#include "codes.h"
#include "clock.h"
#include "keys.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "resmgr.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "ai.h"
#include "anim.h"
#include "audio.h"
#include "awayteam.h"
#include "config.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "exit.h"
#include "fx.h"
#include "gl.h"
#include "lowlevel.h"
#include "mech.h"
#include "shiploop.h"
#include "sounds.h"
#include "space.h"
#include "spcutil.h"
#include "sprite.h"
#include "sttng.h"
#include "trace.h"
#include "units.h"
#include "util.h"
#include "string_casts.h"
#include "engineering_env.h"
#include "space_env.h"
#include "tactical_controls.h"
#include "cues.h"
#include "mouse_state.h"
#define ENGINEERING_PANELS 5

/* Rectangles of the screen: left, top, right, bottom. */
#define UNIT_NAME_ROW 0x64, 0x18d, 0xe6, 0x196   /**< the rows about the unit under the cursor: its name, four values and its condition */
#define UNIT_VALUE_ROW_1 0x64, 0x19d, 0xe6, 0x1a6
#define UNIT_VALUE_ROW_2 0x64, 0x1a9, 0xe6, 0x1b2
#define UNIT_VALUE_ROW_3 0x64, 0x1b5, 0xe6, 0x1be
#define UNIT_VALUE_ROW_4 0x64, 0x1c2, 0xe6, 0x1cb
#define UNIT_CONDITION_ROW 0x64, 0x1d3, 0xe6, 0x1dc
#define UNIT_PANEL 0x62, 0x189, 0xfa, 0x1de   /**< all of those rows */
/** Empties the rows about the unit. */
#define BLANK_UNIT_ROWS() \
  cpputils_fill_rect(UNIT_NAME_ROW,COLOR_BLUE_1); \
  cpputils_fill_rect(UNIT_VALUE_ROW_1,0); \
  cpputils_fill_rect(UNIT_VALUE_ROW_2,0); \
  cpputils_fill_rect(UNIT_VALUE_ROW_3,0); \
  cpputils_fill_rect(UNIT_VALUE_ROW_4,0); \
  cpputils_fill_rect(UNIT_CONDITION_ROW,COLOR_RED_1)
#define TORPEDO_COUNT 0x15e, 0x150, 0x1a4, 0x15e   /**< the number of torpedoes left */
extern EngEnv *g_engineering_env;

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */
extern SpcEnv *g_space_env;  /**< DOS 0x1896a4 */

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */

/** The tactical and engineering screens are to be drawn again. [asm] (DOS 0x210e04) */
extern char g_space_redraw;  /**< DOS 0x210e04 */

/** While set, anim_tactical_battle_on and anim_tactical_battle_off do nothing. [asm] (DOS 0x210d54) */
extern char g_fight_state_held;  /**< DOS 0x210d54 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern int g_reactor_warning_active;  /**< DOS 0x210df8 */

/** Space animation selector, 0 = none (passed to anim_set_weapons). [inf] (DOS 0x210d60) */
extern byte g_weapons_armed;  /**< DOS 0x210d60 */

/** Space effect mode passed to fx_set_alert_level; 4 = none. [inf] (DOS 0x210d5c) */
extern int g_alert_level;  /**< DOS 0x210d5c */

/** Space combat state flags (bit 0 and bit 1 tested in space_run_combat). [inf] (DOS 0x210df4) */
extern int g_space_flags;  /**< DOS 0x210df4 */

#include "bridge_sounds.h"
#include "engineering_art.h"
#include "combat_art.h"
#define CLOCK_RATE 291.0f                /**< game clock units a second */
#define OVERLOAD 0.95                    /**< above this share of its power a unit is overloaded */
#define NO_HELP_GAUGE 39                 /**< a gauge and a frame of the weapon panel whose help texts are empty */
#define NO_HELP_FRAME 41
enum EngineeringPanel { PANEL_POWER = 0, PANEL_WEAPONS = 1, PANEL_SHIELDS = 2, PANEL_SENSORS = 3, PANEL_OTHER = 4 };
enum EngineeringButton { TO_BRIDGE = 0, TO_TACTICAL = 1, ANSWER_HAIL = 2 };
/** The ship seen from above and below on each panel, and three more pictures. */
enum EngineeringPicture {
    PICTURE_POWER_TOP = 0, PICTURE_POWER_BELOW = 1, PICTURE_WEAPONS_TOP = 2, PICTURE_WEAPONS_BELOW = 3,
    PICTURE_SHIELDS_TOP = 4, PICTURE_SHIELDS_BELOW = 5, PICTURE_SENSORS_TOP = 6, PICTURE_SENSORS_BELOW = 7,
    PICTURE_OTHER_TOP = 8, PICTURE_OTHER_BELOW = 9, PICTURE_FUSION_REACTORS = 10, PICTURE_WARP_CORE = 11,
    PICTURE_UNIT_TABLE = 12
};
#define ENGINEERING_BUTTONS 3
#define ENGINEERING_PANELS 5             /**< power, weapons, shields, sensors, other */
#define CONTROL_ENGINEERING_DELEGATE 3
#define FIRST_TAB 5                      /**< items 5..9 of every panel: the five tabs */
/* Items of each panel. */
#define POWER_ITEMS 54
#define WEAPON_ITEMS 52
#define SHIELD_ITEMS 48
#define SENSOR_ITEMS 35
#define OTHER_ITEMS 40
/* What each panel shows: its two headings, then the first and last of its frames, unit names and gauges. */
#define POWER_CONTROLS 0, 1, 45, 58, 28, 37, 54, 69
#define WEAPON_CONTROLS 2, 3, 20, 34, 13, 21, 26, 41
#define SHIELD_CONTROLS 4, 5, 0, 11, 0, 7, 0, 15
#define SENSOR_CONTROLS 6, 7, 12, 19, 8, 12, 16, 25
#define OTHER_CONTROLS 8, 9, 35, 44, 22, 27, 42, 53
enum FirstButtons { BUTTON_TO_BRIDGE, BUTTON_TO_TACTICAL };   /* the first two controls of every engineering panel */
/* The runs of palette colours that turn for the moving lights of the engineering panel: from, to. */
#define LIGHTS_FORWARD_A 0x77, 0x7f
#define LIGHTS_BACKWARD 0x72, 0x68
#define LIGHTS_FORWARD_B 0x48, 0x52

/* Places on the screen: left, top, right, bottom (or left, top). */
#define UNIT_NAME 100, 0x18d
#define MAXIMUM_POWER 100, 0x19d
#define MAXIMUM_POWER_UNIT 0x86, 0x19d
#define PRESENT_POWER 100, 0x1a9
#define PRESENT_POWER_UNIT 0x86, 0x1a9
#define CHARGE_TIME 100, 0x1b5
#define CHARGE_TIME_UNIT 0x86, 0x1b5
#define DISCHARGE_TIME 100, 0x1c2
#define DISCHARGE_TIME_UNIT 0x86, 0x1c2
#define UNIT_STATUS 100, 0x1d3
#define REACTOR_OUTPUT 0x15e, 0x150


/** Non-zero while the power screen is up (checked with ui mode 9). [inf] (DOS 0x210ae4) */
extern byte g_power_screen_active;  /**< DOS 0x210ae4 */

/** Byte flag set when the menu needs redrawing. [inf] (DOS 0x210d95) */
extern char g_tactic_unlocked;  /**< DOS 0x210d95 */

/** Last difficulty value seen by mech_engineering_frame. [inf] (DOS 0x161360) */
extern int g_last_difficulty_mech;  /**< DOS 0x161360 */

/** Static panel definition table stored at engineering env +0xc8. [dec] (DOS 0x162144) */
extern PanelToggle g_engineering_mode_switches[];  /**< DOS 0x162144 */

/** Static panel definition table stored at engineering env +0xc4. [dec] (DOS 0x162084) */
extern PanelButton g_engineering_image_buttons[];  /**< DOS 0x162084 */

/** Static panel definition table stored at engineering env +0xbc. [dec] (DOS 0x1621ac) */
extern PanelLabel g_engineering_rect_controls[];  /**< DOS 0x1621ac */

/** Static panel definition table stored at engineering env +0xc0. [dec] (DOS 0x161364) */

/** Static panel definition table stored at engineering env +0xb8. [dec] (DOS 0x1628f4) */
extern ShortRect g_engineering_hotspots[];  /**< DOS 0x1628f4 */

/** Static panel definition table stored at engineering env +0xb4. [dec] (DOS 0x1627b4) */
extern PanelLamp g_engineering_panel_buttons[];  /**< DOS 0x1627b4 */

/** Static panel definition table stored at engineering env +0xb0. [dec] (DOS 0x162648) */
extern PanelImage g_engineering_labels[];  /**< DOS 0x162648 */


/** Non-zero if engineering creation hit an allocation failure ('oops could not create'). [inf] (DOS 0x210af0) */
extern MrgFile *g_engineering_mrg;  /**< DOS 0x210af0 */

/** Cached system value of the last gauge redraw in mech_draw_unit_info. [inf] (DOS 0x210adc) */
extern EngineeringUnit *g_mech_drawn_unit;  /**< DOS 0x210adc */

/** Cached field of the last redraw (change detection). [inf] (DOS 0x210ad4) */
extern int g_mech_drawn_unit_power;  /**< DOS 0x210ad4 */

/** Second cached field of the last redraw. [inf] (DOS 0x210ad8) */
extern int g_mech_drawn_unit_damage;  /**< DOS 0x210ad8 */


void mech_build_panel_items(Panel *, int, int, int, int, int, int, int, int);

/** @brief Allocates the engineering environment. */
EngEnv * mech_engineering_create(void)

{
  EngEnv *env;
  
  env = (EngEnv *)(mem_alloc(sizeof(EngEnv),"EngEnv","..\\engineer\\mech.cpp",0x143));
  if (env == 0x0) {
    FATAL_ERROR("Could not create the engineering structure.", "..\\engineer\\mech.cpp", 0x146);
  }
  env->images = 0;
  env->open = 1;
  if (g_difficulty == DIFFICULTY_HARD) {
    env->delegate_on = 0;
  }
  else {
    env->delegate_on = 1;
  }
  memset(env->sounds,0,sizeof(env->sounds));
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
  g_player_systems->unlink_gauges();
  g_space_flags &= ~TACTICAL_FROM_ENGINEERING;
  g_space_flags &= ~ENGINEERING_LOADED;
  g_engineering_env->open = 1;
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
  g_fight_state_held = 0;
  if (g_engineering_env == 0) {
    FATAL_ERROR("Engineering structure seems awfully null", "..\\engineer\\mech.cpp", 0x176);
  }
  if (!mech_build_controls()) {
    FATAL_ERROR("Bye", "..\\engineer\\mech.cpp", 0x179);
  }
  mono_mouse_reset(&g_engineering_env->mouse);
  cpputils_show_picture("eng00a.pic",PICTURE_PALETTE | PICTURE_RESET_PALETTE);
  screen_mark_dirty(WHOLE_SCREEN);
  screen_update_frame();
  g_player_systems->link_gauges();
#if defined(FIX_1995_BUGS)
  /* These gauges count torpedoes and not per cent.  link_gauges stays as it is because saved games have its readings. */
  g_player_systems->units[ENT_FORE_TORPEDO].power_gauge->marker = g_player_systems->units[ENT_FORE_TORPEDO].power_setting;
  g_player_systems->units[ENT_AFT_TORPEDO].power_gauge->marker = g_player_systems->units[ENT_AFT_TORPEDO].power_setting;
#endif
  mouse_wait_release(&g_engineering_env->mouse);
  g_space_flags |= ENGINEERING_LOADED;
  g_engineering_env->open = 0;
  return 1;
}


/** Free the engineering environment (DOS 0x1896a0) if there is one.
 *  @return true when it was freed.
 *  @note DOS VA 0x6ab91 [asm]. */
bool mech_engineering_destroy(void)
{
  if (g_engineering_env == 0)
    return false;
  mem_free(g_engineering_env, "..\\engineer\\mech.cpp", 0x1a3);
  g_engineering_env = 0;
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
    case DIFFICULTY_EASY:
      g_engineering_env->delegate_on = 1;
      break;
    case DIFFICULTY_NORMAL:
      g_engineering_env->delegate_on = 1;
      break;
    case DIFFICULTY_HARD:
      g_engineering_env->delegate_on = 0;
      break;
    default:
      break;
    }
    g_last_difficulty_mech = g_difficulty;
  }
  mech_autopower_button(g_engineering_env->delegate_switch);
  if ((char)g_engineering_env->delegate_on != (char)0)
    fx_set_alert_level_quiet(g_alert_level);
  audio_update();
  if (g_fight_on != 0)
    anim_tactical_battle_on();
  else
    anim_tactical_battle_off();
  mech_run_engineering_panels();
  g_reactor_warning_active = 0;
  if (g_space_flags & TACTICAL_LOADED) {
    if ((g_space_flags & ENGINEERING_FROM_TACTICAL) == 0)
      space_combat_close();
  }
  if (g_space_mode == SCREEN_TACTICAL) {
    if (g_space_flags & ENGINEERING_FROM_TACTICAL)
      return g_space_mode;
  }
  mech_engineering_close();
  gl_debug_stub_c();
  g_ui_mode = g_space_mode;
  return g_space_mode;
}


/** The engineering screen loop's timers, in-progress input, and redraw state. */

#define ENGINEERING_TICKS_PER_SECOND 291.3


/** Run the engineering panels, updating ship systems and handling screen transitions.
 *  @note DOS VA 0x6ad1a, 2988 bytes. */
uint mech_run_engineering_panels(void)
{
  char reactor_display[32];
  Panel *panel;
  PanelItem *hovered;
  Gauge *gauge;
  unsigned int panel_index;
  unsigned int previous_panel;
  KeyState *key_event;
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
  needs_redraw = 0;
  showing_gauge = 0;
  simulation_tick = 0;
  highlight_on = 0;
  highlight = 0;
  highlight_tick = 0;
  redraw_tick = 0;
  panel_index = 0;
  previous_panel = ENGINEERING_PANELS - 1;
  engineering_open = '\x01';
  units_control_audio("ENGAMB.RAC",UNIT_AUDIO_AMBIENT,SPEAKER_SOUND,1,shiploop_get_sound_volume());
  if ((g_difficulty == DIFFICULTY_EASY) && (g_fight_on != 0)) {
    g_power_screen_active = '\x01';
  }
  while (engineering_open && g_reactor_warning_active == 0) {
    panel = &g_engineering_env->panels[panel_index];
    panel_entry_tick = (g_game_clock + SECOND_PART(4)) >> 1;
    util_tabs_clear(g_engineering_env->tabs,ENGINEERING_PANELS);
    for (item_index = FIRST_TAB; item_index < FIRST_TAB + ENGINEERING_PANELS; item_index++) {
      panel->items[item_index].next_click = MAX(panel->items[item_index].next_click, panel_entry_tick);
    }
    g_engineering_env->tabs[panel_index].lit = 1;
    engineering_clear_diagram();
    panel_draw(panel);
    previous_panel = panel_index;
    panel_done = 0;
    g_space_redraw = panel_done;
    g_ui_mode = SCREEN_ENGINEERING;
    highlight = 0;
    /* Advance ship systems and refresh the selected panel while it is open. */
    while ((!panel_done && (g_reactor_warning_active == 0)) && (!g_space_redraw)) {
      if (!g_power_screen_active) {
        if (!(g_space_flags & TACTICAL_LOADED)) {
          goto after_simulation;
        }
        if (g_game_clock <= simulation_tick) {
          goto after_simulation;
        }
        spcutil_combat_step();
        simulation_tick = g_game_clock + SECOND_PART(16);
      }
    after_simulation:
      if (g_countdown_deadline != 0) {
        if (g_game_clock > g_countdown_deadline) {
          engineering_open = 0;
          g_space_mode = SCREEN_WITH_ARG(SCREEN_ENDING, 1);
          g_reactor_warning_active = 1;
        }
        else {
          countdown_seconds = (int)((g_countdown_deadline - (double)g_game_clock) / ENGINEERING_TICKS_PER_SECOND);
          if ((countdown_seconds < 16) && (14 < countdown_seconds)) {
            sound_cue_queue(CUE_SELF_DESTRUCT_15,0);
          }
          if ((countdown_seconds < 11) && (10 < countdown_seconds)) {
            sound_cue_queue(CUE_SELF_DESTRUCT_10,0);
          }
          if ((countdown_seconds < 6) && (4 < countdown_seconds)) {
            sound_cue_queue(CUE_SELF_DESTRUCT_5,0);
          }
        }
      }
      if (highlight != 0) {
        if (highlight_tick < g_game_clock) {
          highlight_on == 0 ? (highlight_on = 1) : (highlight_on = 0);
          highlight_tick = g_game_clock + SECOND_PART(8);
        }
      }
      if ((redraw_tick < g_game_clock) && (g_reactor_warning_active == 0)) {
        gl_palette_rotate(LIGHTS_FORWARD_A);
        gl_palette_rotate(LIGHTS_BACKWARD);
        gl_palette_rotate(LIGHTS_FORWARD_B);
        gl_update_diagram_colors(&g_engineering_env->panels[panel_index]);
        if (highlight != 0) {
          gl_panel_light(highlight,highlight_on);
        }
        needs_redraw = '\x01';
        redraw_tick = g_game_clock + SECOND_PART(16);
      }
      if ((!!needs_redraw) && (g_reactor_warning_active == 0)) {
        gl_palette_flush();
      }
      needs_redraw = 0;
      mouse_poll(&g_engineering_env->mouse);
      key_event = key_read_struct();
      if (key_event->shift == CHAR_ESC) {
        exit_esc_menu();
        screen_update_frame();
        panel_done = '\x01';
      }
      gl_draw_power_columns(&g_player_systems->power);
      g_player_systems->update_power();
      gl_draw_changed_gauges(&g_engineering_env->panels[panel_index]);
      if (panel_index == 1) {
        ShipPower *power;

        power = &g_player_systems->power;
        sprintf(reactor_display,"%d",power->torpedoes);
        cpputils_fill_rect(TORPEDO_COUNT,0);
        awayteam_draw_panel_text(REACTOR_OUTPUT,reactor_display);
        screen_mark_dirty(TORPEDO_COUNT);
      }
      screen_update_frame();
      audio_update();
      /* Find the first visible control under the cursor. */
      hovered = 0;
      hover_index = -1;
      for (item_index = 0; item_index < panel->count; item_index++) {
        if (g_engineering_env->mouse.x > panel->items[item_index].left && g_engineering_env->mouse.y > panel->items[item_index].top && g_engineering_env->mouse.x < panel->items[item_index].right && g_engineering_env->mouse.y < panel->items[item_index].bottom && panel->items[item_index].visible && (panel->items[item_index].next_click < g_game_clock || panel->items[item_index].type == PANEL_GAUGE)) {
          hovered = &panel->items[item_index];
          hover_index = item_index;
          if (hovered->type == PANEL_GAUGE) {
            gauge = hovered->gauge;
            mech_draw_unit_info(gauge->unit,showing_gauge);
            showing_gauge = 1;
            gl_diagram_slot_store(&highlight,gauge->unit);
          }
          else {
            highlight = 0;
            if (showing_gauge != (byte)0) {
              BLANK_UNIT_ROWS();
              screen_mark_dirty(UNIT_PANEL);
              showing_gauge = 0;
            }
          }
          if (hovered->on_over != 0) {
            hovered->on_over(hovered);
          }
          break;
        }
      }
      if (hovered) {
        if (hovered->next_click < g_game_clock || hovered->type == PANEL_GAUGE) {
        if (g_engineering_env->mouse.double_click || g_engineering_env->mouse.active) {
          if (hovered->sound != 0) {
            units_control_audio((char *)hovered->sound,UNIT_AUDIO_SAMPLE,SPEAKER_SOUND,0,shiploop_get_sound_volume());
          }
          if (hovered->on_click != 0) {
            hovered->on_click(hovered->widget);
          }
          if (hovered->on_press != 0) {
            hovered->on_press(hovered->widget);
          }
          if (hovered->on_release != 0) {
            hovered->on_release(hovered->widget);
          }
          hovered->next_click = g_game_clock + SECOND_PART(2);
          switch (hovered->type) {
          case PANEL_LAMP:
          panel_index = util_control_get_value(hovered->lamp);
          g_engineering_env->panels[panel_index].items[hover_index].next_click = hovered->next_click;
          panel_done = 1;
          break;
          case PANEL_GAUGE:
          g_player_systems->gauge_drag(&g_engineering_env->panels[panel_index],hovered->gauge);
          panel_done = 1;
          break;
          default:
          break;
          }
          g_engineering_env->mouse.double_click_armed = g_engineering_env->mouse.double_click = 0;
          g_engineering_env->mouse.last_press_time = 0;
        }
        }
      }
      else {
        if ((g_engineering_env->mouse.double_click_armed != '\0') || (g_engineering_env->mouse.active != '\0')) {
          g_engineering_env->mouse.double_click_armed = g_engineering_env->mouse.double_click = 0;
          g_engineering_env->mouse.last_press_time = 0;
        }
        BLANK_UNIT_ROWS();
      }
      /* Handle controls that request a mode change or open a secondary panel. */
      for (item_index = 0; item_index < panel->count; item_index++) {
        if (panel->items[item_index].type == PANEL_BUTTON) {
          if (button_release_if_due(panel->items[item_index].button)) {
          switch (item_index) {
          case BUTTON_TO_BRIDGE:
          if (((g_space_flags & TACTICAL_LOADED) != 0) && ((g_space_flags & ENGINEERING_FROM_TACTICAL) == 0)) {
            space_combat_close();
          }
          panel_done = '\x01';
          engineering_open = 0;
          g_space_mode = SCREEN_BRIDGE;
          break;
          case BUTTON_TO_TACTICAL:
          if ((g_space_flags & ENGINEERING_FROM_TACTICAL) != 0) {
            panel_done = '\x01';
            engineering_open = 0;
            g_space_mode = SCREEN_TACTICAL;
          }
          else {
            unsigned int combat_result;

            g_space_flags |= TACTICAL_FROM_ENGINEERING;
            g_power_screen_active = 0;
            if ((g_space_flags & TACTICAL_LOADED) != 0) {
              cpputils_show_picture("spc00a.pic",PICTURE_PALETTE | PICTURE_RESET_PALETTE);
              screen_mark_dirty(WHOLE_SCREEN);
              g_space_redraw = '\x01';
              combat_result = spcutil_combat_loop();
            }
            else {
              combat_result = space_run_combat();
            }
            if (combat_result == 0) {
              engineering_open = 0;
              g_space_mode = SCREEN_BRIDGE;
            }
            else if ((combat_result & SCREEN_ENDING) == SCREEN_ENDING) {
              engineering_open = 0;
              g_space_mode = combat_result;
              g_reactor_warning_active = 1;
            }
            else {
              g_reactor_warning_active = 0;
              cpputils_show_picture("eng00a.pic",PICTURE_PALETTE | PICTURE_RESET_PALETTE);
              screen_mark_dirty(WHOLE_SCREEN);
              units_control_audio("ENGAMB.RAC",UNIT_AUDIO_AMBIENT,SPEAKER_SOUND,1,shiploop_get_sound_volume());
            }
            panel_done = '\x01';
            if ((g_difficulty == DIFFICULTY_EASY) && (g_fight_on != 0)) {
              g_power_screen_active = '\x01';
            }
            for (item_index = FIRST_TAB; item_index < FIRST_TAB + ENGINEERING_PANELS; item_index++) {
              panel->items[item_index].next_click = MAX(panel->items[item_index].next_click, panel_entry_tick);
            }
          }
          break;
          }
          }
        }
        if (panel->items[item_index].type == PANEL_TOGGLE) {
          if (!toggle_release_if_due(panel->items[item_index].toggle)) {
            continue;
          }
          if (item_index != CONTROL_ENGINEERING_DELEGATE) {
            continue;
          }
          mech_toggle_engineering_delegate(g_engineering_env->delegate_switch);
          ai_set_delegate(SCREEN_ENGINEERING,g_engineering_env->delegate_on);
          panel_done = 0;
          engineering_open = '\x01';
        }
      }
    }
  }
  if (!!g_power_screen_active) {
    g_power_screen_active = 0;
  }
  if (g_combat_state) {
    if (g_combat_state->player) {
      if (g_combat_state->player->destroyed) {
        if ((g_space_mode & SCREEN_ENDING) != SCREEN_ENDING) {
          g_space_mode = SCREEN_WITH_ARG(SCREEN_ENDING, 1);
        }
      }
    }
  }
  sounds_enable_ambient(0);
  return g_space_mode;
}

/** Show a two-state space-panel button: copy the pair of images (space environment +0xc record +0x38/+0x3c)
 *  into the item's +0x60/+0x64 in the order given by the toggle at g_space_env +0x75, then redraw it on the space
 *  screen (UI mode 7).
 *  @note DOS VA 0x6b8c6 [asm]. */
void mech_space_toggle_button(PanelToggle *item)
{
  if ((char)g_space_env->delegate_on != (char)0) {
    item->light = g_space_env->art[ART_ON];
    item->pressed_light = g_space_env->art[ART_OFF];
  }
  else {
    item->light = g_space_env->art[ART_OFF];
    item->pressed_light = g_space_env->art[ART_ON];
  }
  if (g_ui_mode == SCREEN_TACTICAL)
    toggle_draw_released(item);
}

/** As mech_space_toggle_button for the engineering screen's auto-power button: the pair at engineering +0x84 record
 *  +0x2c/+0x30, ordered by the auto-power flag (+0xac), redrawn in UI mode 9.
 *  @note DOS VA 0x6b93d [asm]. */
void mech_autopower_button(PanelToggle *item)
{
  if ((char)g_engineering_env->delegate_on != (char)0) {
    item->light = g_engineering_env->images[ENG_ART_ON];
    item->pressed_light = g_engineering_env->images[ENG_ART_OFF];
  }
  else {
    item->light = g_engineering_env->images[ENG_ART_OFF];
    item->pressed_light = g_engineering_env->images[ENG_ART_ON];
  }
  if (g_ui_mode == SCREEN_ENGINEERING)
    toggle_draw_released(item);
}

/** @brief Switches the tactical computer on or off; switching it on with enemies near raises shields, arms weapons and goes to red alert.
 *  @note DOS VA 0x6b9c3, 541 bytes. */

void mech_toggle_tactical_delegate(PanelToggle *button)

{
  bool enemy_near;
  int i;
  Gauge *gauge;
  
  enemy_near = false;
  if (g_space_env != 0) {
    (unsigned char)g_space_env->delegate_on == 0 ? (g_space_env->delegate_on = 1) : (g_space_env->delegate_on = 0);
    if (g_space_env->delegate_on != (signed char)'\0') {
      sound_cue_play(CUE_WORF_HAS_TACTICAL,0);
      sound_cue_queue(CUE_WORF_HONORED,0);
      if ((g_combat_state != 0x0) && (1 < g_combat_state->ship_count)) {
        for (i = 1; i < g_combat_state->ship_count; i++) {
          if ((g_combat_state->ships[i]->flags & SHIP_FRIENDLY) == 0 ? 1 : 0) {
            enemy_near = true;
          }
        }
        if (enemy_near) {
          fx_raise_shields_full();
          g_weapons_armed = 0;
          anim_toggle_weapons();
          anim_phasers_full();
          gauge = g_space_env->panels[SPACE_PAGE_TORPEDOES].items[CONTROL_FORE_TORPEDO_GAUGE].gauge;
          gauge->value = 100;
          gauge = g_space_env->panels[SPACE_PAGE_TORPEDOES].items[CONTROL_AFT_TORPEDO_GAUGE].gauge;
          gauge->value = 100;
          if (!!g_tactic_unlocked) {
            g_combat_state->player->tactics->delegate_control();
          }
          if (g_alert_level != ALERT_SHIELDS_UP) {
            fx_set_alert_level_quiet(ALERT_SHIELDS_UP);
          }
        }
      }
      g_combat_state->player->autopilot = 1;
    }
    else {
      g_combat_state->player->autopilot = 0;
      g_combat_state->player->has_waypoint = 0;
      g_combat_state->player->waypoint.x = 0.0f;
      g_combat_state->player->waypoint.y = 0.0f;
      g_combat_state->player->waypoint.z = 0.0f;
      g_combat_state->player->motion.steering.axis.yaw = 0.0f;
      g_combat_state->player->motion.steering.axis.pitch = 0.0f;
      g_combat_state->player->motion.steering.axis.roll = 0.0f;
    }
    if (button != 0) {
      mech_space_toggle_button(button);
    }
  }
  return;
}

/** @brief Switches automatic power control in engineering on or off.
 *  @note DOS VA 0x6bbe0, 166 bytes. */

void mech_toggle_engineering_delegate(PanelToggle *button)

{
  if (g_engineering_env != 0) {
    (char)g_engineering_env->delegate_on == 0 ? g_engineering_env->delegate_on = 1 : (g_engineering_env->delegate_on = 0);
    if (g_engineering_env->delegate_on != (signed char)'\0') {
      sound_cue_play(CUE_LAFORGE_HAS_ENGINEERING,0);
      sound_cue_queue(CUE_LAFORGE_YES_SIR,0);
      fx_set_alert_level(g_alert_level);
    }
    if (button != 0) {
      mech_autopower_button(button);
    }
  }
  return;
}


extern EngEnv *g_engineering_env;  /**< DOS 0x1896a0 */


/** Loads the pictures of the engineering screen and fills in its control tables and the screen items of the five panels.
 *  @note DOS VA 0x6bc86, 2429 bytes. */
bool mech_build_controls(void)
{
  unsigned i;
  unsigned panel;

  g_engineering_env->images = (void **)mech_load_bitmaps("eng01b.mrg");
  if (g_engineering_env->images == 0) {
    FATAL_ERROR("Could not load bitmaps in CycleEngEnv()!", "..\\engineer\\mech.cpp", 0x44e);
  }
  g_engineering_env->delegate_switch = g_engineering_mode_switches;
  g_engineering_env->buttons = g_engineering_image_buttons;
  g_engineering_env->labels = g_engineering_rect_controls;
  g_engineering_env->gauges = g_unit_gauges;
  g_engineering_env->frames = g_engineering_hotspots;
  g_engineering_env->tabs = g_engineering_panel_buttons;
  g_engineering_env->pictures = g_engineering_labels;
  g_engineering_env->panels[PANEL_POWER].count = POWER_ITEMS;
  g_engineering_env->panels[PANEL_WEAPONS].count = WEAPON_ITEMS;
  g_engineering_env->panels[PANEL_SHIELDS].count = SHIELD_ITEMS;
  g_engineering_env->panels[PANEL_SENSORS].count = SENSOR_ITEMS;
  g_engineering_env->panels[PANEL_OTHER].count = OTHER_ITEMS;
  for (panel = 0; panel < ENGINEERING_PANELS; panel++) {
    g_engineering_env->panels[panel].items = (PanelItem *)mem_alloc(g_engineering_env->panels[panel].count * sizeof(PanelItem),"Screen","..\\engineer\\mech.cpp",0x460);
    if (g_engineering_env->panels[panel].items == 0) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","Could not allocate enough screen item space!", "..\\engineer\\mech.cpp",0x464);
      exit(-1);
    }
    for (i = 0; i < g_engineering_env->panels[panel].count; i++) {
      g_engineering_env->panels[panel].items[i].init();
    }
  }
  dbgmenu_tools_memory_sanity_check();
  g_engineering_env->pictures[PICTURE_POWER_TOP].image = g_engineering_env->images[ENG_ART_SHIP_POWER_TOP];
  g_engineering_env->pictures[PICTURE_POWER_BELOW].image = g_engineering_env->images[ENG_ART_SHIP_POWER_BELOW];
  g_engineering_env->pictures[PICTURE_WEAPONS_TOP].image = g_engineering_env->images[ENG_ART_SHIP_WEAPONS_TOP];
  g_engineering_env->pictures[PICTURE_WEAPONS_BELOW].image = g_engineering_env->images[ENG_ART_SHIP_WEAPONS_BELOW];
  g_engineering_env->pictures[PICTURE_SHIELDS_TOP].image = g_engineering_env->images[ENG_ART_SHIP_SHIELDS_TOP];
  g_engineering_env->pictures[PICTURE_SHIELDS_BELOW].image = g_engineering_env->images[ENG_ART_SHIP_SHIELDS_BELOW];
  g_engineering_env->pictures[PICTURE_SENSORS_TOP].image = g_engineering_env->images[ENG_ART_SHIP_SENSORS_TOP];
  g_engineering_env->pictures[PICTURE_SENSORS_BELOW].image = g_engineering_env->images[ENG_ART_SHIP_SENSORS_BELOW];
  g_engineering_env->pictures[PICTURE_OTHER_TOP].image = g_engineering_env->images[ENG_ART_SHIP_OTHER_TOP];
  g_engineering_env->pictures[PICTURE_OTHER_BELOW].image = g_engineering_env->images[ENG_ART_SHIP_OTHER_BELOW];
  g_engineering_env->pictures[PICTURE_FUSION_REACTORS].image = g_engineering_env->images[ENG_ART_FUSION_REACTORS];
  g_engineering_env->pictures[PICTURE_WARP_CORE].image = g_engineering_env->images[ENG_ART_WARP_CORE];
  g_engineering_env->pictures[PICTURE_UNIT_TABLE].image = g_engineering_env->images[ENG_ART_UNIT_TABLE];
  for (i = 0; i < GAUGE_COUNT; i++) {
    if (g_engineering_env->gauges[i].flags & GAUGE_LARGE_KNOB) {
      g_engineering_env->gauges[i].image = g_engineering_env->images[ENG_ART_LARGE_KNOB];
    }
    if (g_engineering_env->gauges[i].flags & GAUGE_SMALL_KNOB) {
      g_engineering_env->gauges[i].image = g_engineering_env->images[ENG_ART_SMALL_KNOB];
    }
    if (g_engineering_env->gauges[i].flags & GAUGE_TEN) {
      g_engineering_env->gauges[i].image = g_engineering_env->images[ENG_ART_TEN_BARS];
      g_engineering_env->gauges[i].value = 0;
      g_engineering_env->gauges[i].marker = 0;
    }
    g_engineering_env->gauges[i].drawn_value = -1;
    g_engineering_env->gauges[i].drawn_marker = -1;
  }
  dbgmenu_tools_memory_sanity_check();
  g_engineering_env->buttons[TO_BRIDGE].image = g_engineering_env->images[ENG_ART_BRIDGE];
  g_engineering_env->buttons[TO_BRIDGE].pressed_image = g_engineering_env->images[ENG_ART_BRIDGE_PRESSED];
  g_engineering_env->buttons[TO_TACTICAL].image = g_engineering_env->images[ENG_ART_TACTICAL];
  g_engineering_env->buttons[TO_TACTICAL].pressed_image = g_engineering_env->images[ENG_ART_TACTICAL_PRESSED];
  g_engineering_env->buttons[ANSWER_HAIL].image = g_engineering_env->images[ENG_ART_HAIL];
  g_engineering_env->buttons[ANSWER_HAIL].pressed_image = g_engineering_env->images[ENG_ART_HAIL_PRESSED];
  g_engineering_env->delegate_switch->image = g_engineering_env->images[ENG_ART_DELEGATE];
  g_engineering_env->delegate_switch->pressed_image = g_engineering_env->images[ENG_ART_DELEGATE_PRESSED];
  g_engineering_env->delegate_switch->light = g_engineering_env->images[ENG_ART_ON];
  g_engineering_env->delegate_switch->pressed_light = g_engineering_env->images[ENG_ART_OFF];
  g_engineering_env->tabs[PANEL_POWER].lit_image = g_engineering_env->images[ENG_ART_TAB_POWER_LIT];
  g_engineering_env->tabs[PANEL_POWER].unlit_image = g_engineering_env->images[ENG_ART_TAB_POWER];
  g_engineering_env->tabs[PANEL_WEAPONS].lit_image = g_engineering_env->images[ENG_ART_TAB_WEAPONS_LIT];
  g_engineering_env->tabs[PANEL_WEAPONS].unlit_image = g_engineering_env->images[ENG_ART_TAB_WEAPONS];
  g_engineering_env->tabs[PANEL_SHIELDS].lit_image = g_engineering_env->images[ENG_ART_TAB_SHIELDS_LIT];
  g_engineering_env->tabs[PANEL_SHIELDS].unlit_image = g_engineering_env->images[ENG_ART_TAB_SHIELDS];
  g_engineering_env->tabs[PANEL_SENSORS].lit_image = g_engineering_env->images[ENG_ART_TAB_SENSORS_LIT];
  g_engineering_env->tabs[PANEL_SENSORS].unlit_image = g_engineering_env->images[ENG_ART_TAB_SENSORS];
  g_engineering_env->tabs[PANEL_OTHER].lit_image = g_engineering_env->images[ENG_ART_TAB_OTHER_LIT];
  g_engineering_env->tabs[PANEL_OTHER].unlit_image = g_engineering_env->images[ENG_ART_TAB_OTHER];
  dbgmenu_tools_memory_sanity_check();
  for (i = 0; i < ENGINEERING_PANELS; i++) {
    g_engineering_env->tabs[i].lit = 0;
  }
  mech_build_panel_items(&g_engineering_env->panels[PANEL_POWER],POWER_CONTROLS);
  mech_build_panel_items(&g_engineering_env->panels[PANEL_WEAPONS],WEAPON_CONTROLS);
  g_engineering_env->panels[PANEL_WEAPONS].items[NO_HELP_GAUGE].help_text = "";
  g_engineering_env->panels[PANEL_WEAPONS].items[NO_HELP_FRAME].help_text = "";
  mech_build_panel_items(&g_engineering_env->panels[PANEL_SHIELDS],SHIELD_CONTROLS);
  mech_build_panel_items(&g_engineering_env->panels[PANEL_SENSORS],SENSOR_CONTROLS);
  mech_build_panel_items(&g_engineering_env->panels[PANEL_OTHER],OTHER_CONTROLS);
  g_engineering_env->panels[PANEL_POWER].items[POWER_ITEMS - 2].type = PANEL_IMAGE;
  g_engineering_env->panels[PANEL_POWER].items[POWER_ITEMS - 2].widget = &g_engineering_env->pictures[PICTURE_FUSION_REACTORS];
  g_engineering_env->panels[PANEL_POWER].items[POWER_ITEMS - 2].left = g_engineering_env->pictures[PICTURE_FUSION_REACTORS].left;
  g_engineering_env->panels[PANEL_POWER].items[POWER_ITEMS - 2].top = g_engineering_env->pictures[PICTURE_FUSION_REACTORS].top;
  g_engineering_env->panels[PANEL_POWER].items[POWER_ITEMS - 2].right = g_engineering_env->pictures[PICTURE_FUSION_REACTORS].right;
  g_engineering_env->panels[PANEL_POWER].items[POWER_ITEMS - 2].bottom = g_engineering_env->pictures[PICTURE_FUSION_REACTORS].bottom;
  g_engineering_env->panels[PANEL_POWER].items[POWER_ITEMS - 1].type = PANEL_IMAGE;
  g_engineering_env->panels[PANEL_POWER].items[POWER_ITEMS - 1].widget = &g_engineering_env->pictures[PICTURE_WARP_CORE];
  g_engineering_env->panels[PANEL_POWER].items[POWER_ITEMS - 1].left = g_engineering_env->pictures[PICTURE_WARP_CORE].left;
  g_engineering_env->panels[PANEL_POWER].items[POWER_ITEMS - 1].top = g_engineering_env->pictures[PICTURE_WARP_CORE].top;
  g_engineering_env->panels[PANEL_POWER].items[POWER_ITEMS - 1].right = g_engineering_env->pictures[PICTURE_WARP_CORE].right;
  g_engineering_env->panels[PANEL_POWER].items[POWER_ITEMS - 1].bottom = g_engineering_env->pictures[PICTURE_WARP_CORE].bottom;
  dbgmenu_tools_memory_sanity_check();
  return 1;
}

/** @brief Populates the hit targets and activation callbacks for an engineering panel.
 *  @note DOS VA 0x6c603, 2308 bytes. */
void mech_build_panel_items(Panel *panel, int first_label, int second_label,
                int first_rect_control, int last_rect_control, int first_hotspot, int last_hotspot,
                int first_gauge, int last_gauge)
{
  unsigned control_index;
  int item_index;

  item_index = 0;
  for (control_index = 0; control_index < ENGINEERING_BUTTONS; control_index++) {
    panel->items[item_index].type = PANEL_BUTTON;
    panel->items[item_index].widget = &g_engineering_env->buttons[control_index];
    TAKE_CLICK_AREA(panel->items[item_index], g_engineering_env->buttons[control_index]);
    panel->items[item_index].help_text = 0;
    panel->items[item_index].on_press = (PanelHandler *)button_press;
    panel->items[item_index].sound = g_engineering_env->sounds[ENG_SOUND_BUTTON];
    ++item_index;
  }

  panel->items[item_index].type = PANEL_TOGGLE;
  panel->items[item_index].widget = g_engineering_env->delegate_switch;
  panel->items[item_index].enabled = g_engineering_env->delegate_on;
  TAKE_CLICK_AREA(panel->items[item_index], (*g_engineering_env->delegate_switch));
  panel->items[item_index].help_text = 0;
  panel->items[item_index].on_press = (PanelHandler *)toggle_draw_pressed;
  ++item_index;

  for (control_index = 0; control_index < ENGINEERING_PANELS; control_index++) {
    panel->items[item_index].type = PANEL_LAMP;
    panel->items[item_index].widget = &g_engineering_env->tabs[control_index];
    TAKE_CLICK_AREA(panel->items[item_index], g_engineering_env->tabs[control_index]);
    panel->items[item_index].help_text = 0;
    panel->items[item_index].sound = g_engineering_env->sounds[ENG_SOUND_PANEL_CHANGE];
    ++item_index;
  }

  for (control_index = 0; control_index <= (last_rect_control - first_rect_control); control_index++) {
    panel->items[item_index].type = PANEL_LABEL;
    panel->items[item_index].widget = &g_engineering_env->labels[control_index + first_rect_control];
    panel->items[item_index].left = g_engineering_env->labels[control_index + first_rect_control].left;
    panel->items[item_index].top = g_engineering_env->labels[control_index + first_rect_control].top;
    panel->items[item_index].right = g_engineering_env->labels[control_index + first_rect_control].right + 2;
    panel->items[item_index].bottom = g_engineering_env->labels[control_index + first_rect_control].bottom;
    panel->items[item_index].help_text = 0;
    ++item_index;
  }

  for (control_index = 0; control_index <= (last_gauge - first_gauge); control_index++) {
    panel->items[item_index].type = PANEL_GAUGE;
    panel->items[item_index].widget = &g_engineering_env->gauges[control_index + first_gauge];
    panel->items[item_index].left = g_engineering_env->gauges[control_index + first_gauge].left - 7;
    panel->items[item_index].top = g_engineering_env->gauges[control_index + first_gauge].top - 3;
    panel->items[item_index].right = g_engineering_env->gauges[control_index + first_gauge].left + 0x7a;
    panel->items[item_index].bottom = g_engineering_env->gauges[control_index + first_gauge].top + 0x15;
    panel->items[item_index].help_text = 0;
    ++item_index;
  }

  // The packed rectangle uses signed 16-bit screen coordinates.
  for (control_index = 0; control_index <= (last_hotspot - first_hotspot); control_index++) {
    panel->items[item_index].type = PANEL_FRAME;
    panel->items[item_index].widget = &g_engineering_env->frames[control_index + first_hotspot];
    panel->items[item_index].left = g_engineering_env->frames[control_index + first_hotspot].left;
    panel->items[item_index].top = g_engineering_env->frames[control_index + first_hotspot].top;
    panel->items[item_index].right = g_engineering_env->frames[control_index + first_hotspot].right;
    panel->items[item_index].bottom = g_engineering_env->frames[control_index + first_hotspot].bottom;
    panel->items[item_index].help_text = 0;
    ++item_index;
  }

  panel->items[item_index].type = PANEL_IMAGE;
  panel->items[item_index].widget = &g_engineering_env->pictures[first_label];
  panel->items[item_index].left = g_engineering_env->pictures[first_label].left;
  panel->items[item_index].top = g_engineering_env->pictures[first_label].top;
  panel->items[item_index].right = g_engineering_env->pictures[first_label].right;
  panel->items[item_index].bottom = g_engineering_env->pictures[first_label].bottom;
  panel->items[item_index].help_text = 0;
  ++item_index;

  panel->items[item_index].type = PANEL_IMAGE;
  panel->items[item_index].widget = &g_engineering_env->pictures[second_label];
  panel->items[item_index].left = g_engineering_env->pictures[second_label].left;
  panel->items[item_index].top = g_engineering_env->pictures[second_label].top;
  panel->items[item_index].right = g_engineering_env->pictures[second_label].right;
  panel->items[item_index].bottom = g_engineering_env->pictures[second_label].bottom;
  panel->items[item_index].help_text = 0;
  ++item_index;

  panel->items[item_index].type = PANEL_IMAGE;
  panel->items[item_index].widget = &g_engineering_env->pictures[PICTURE_UNIT_TABLE];
  panel->items[item_index].left = g_engineering_env->pictures[PICTURE_UNIT_TABLE].left;
  panel->items[item_index].top = g_engineering_env->pictures[PICTURE_UNIT_TABLE].top;
  panel->items[item_index].right = g_engineering_env->pictures[PICTURE_UNIT_TABLE].right;
  panel->items[item_index].bottom = g_engineering_env->pictures[PICTURE_UNIT_TABLE].bottom;
  panel->items[item_index].help_text = 0;

  dbgmenu_tools_memory_sanity_check();
}


/** Free the engineering screen's resources: the items of the five panels, the
 *  button image (+0x84) and the engineering archive (DOS 0x210af0), and clear the panel state at +0x88.
 *  @note DOS VA 0x6cf07 [asm]. */
void mech_engineering_free(void)
{
  unsigned i;

  for (i = 0; i < ENGINEERING_PANELS; i++) {
    if (g_engineering_env->panels[i].items != 0)
      mem_free(g_engineering_env->panels[i].items, "..\\engineer\\mech.cpp", 0x57f);
    g_engineering_env->panels[i].items = 0;
  }
  mem_free(g_engineering_env->images, "..\\engineer\\mech.cpp", 0x584);
  if (g_engineering_mrg != 0) {
    delete g_engineering_mrg;
    g_engineering_mrg = 0;
  }
  memset(g_engineering_env->sounds, 0, sizeof(g_engineering_env->sounds));
}

/** @brief Opens an .MRG archive and makes the table of its pictures. */
void * mech_load_bitmaps(char *file_name)
{
  uint i;
  void **images;
  uint count;

  if (g_engineering_mrg != 0) {
    delete g_engineering_mrg;
    g_engineering_mrg = 0;
  }
  g_engineering_mrg = new ("..\\engineer\\mech.cpp",0x5aa) MrgFile(file_name);
  count = g_engineering_mrg->count();
  images = (void **)mem_alloc(count * sizeof(void *),"BITMPS","..\\engineer\\mech.cpp",0x5ae);
  if (images == 0) {
    mono_print("Oops! Could not create bitmap lookup table!");
  }
  for (i = 0; i < count; i++) {
    images[i] = g_engineering_mrg->entry(i);
  }
  g_engineering_env->sounds[ENG_SOUND_PANEL_CHANGE] = g_bridge_sounds[SOUND_BUTTON];
  g_engineering_env->sounds[ENG_SOUND_BUTTON] = g_bridge_sounds[SOUND_CLICK];
  return images;
}

/** On every engineering panel, puts the button that answers a hail (item 2) in the place of the close button (item 0), and
 *  asks for a redraw.
 *  @note DOS VA 0x6d13c [asm]. */
void mech_panels_hide(void)
{
  int i;

  for (i = 0; i < ENGINEERING_PANELS; i++) {
    g_engineering_env->panels[i].items[0].visible = 0;
    g_engineering_env->panels[i].items[2].visible = 1;
    g_engineering_env->panels[i].items[2].on_release = (PanelHandler *)(anim_hail_target);
  }
  g_space_redraw = 1;
}

/** Undoes mech_panels_hide: the close button is back and the hail button is gone.
 *  @note DOS VA 0x6d1b4 [asm]. */
void mech_panels_show(void)
{
  int i;

  for (i = 0; i < ENGINEERING_PANELS; i++) {
    g_engineering_env->panels[i].items[0].visible = 1;
    g_engineering_env->panels[i].items[2].visible = 0;
    g_engineering_env->panels[i].items[2].on_release = 0;
  }
  g_space_redraw = 1;
}


/** @brief Draws the details of the unit under the pointer: power, charge times, state of repair. */
void mech_draw_unit_info(EngineeringUnit *unit,char force)
{
  float ratio;
  float condition;
  float minutes;
  char text[40];

  if (!(force || g_mech_drawn_unit != unit || g_mech_drawn_unit_power != unit->power ||
        g_mech_drawn_unit_damage != unit->damage)) {
    return;
  }
  g_mech_drawn_unit = unit;
  if (unit->type == UNIT_WARP_CORE || (unsigned long)unit->type == UNIT_FUSION_REACTOR) {
    ratio = (float)unit->power / unit->max_power;
    condition = unit->stability / 100.0;
  }
  if ((unsigned long)unit->type == UNIT_WARP_CORE) {
    if (ratio >= 0.95) {
      ratio = (ratio - OVERLOAD) * 8.0 + 1.0;
    }
    g_mech_drawn_unit_power = (int)(ratio * 100.0 * condition);
  }
  else if ((unsigned long)unit->type == UNIT_FUSION_REACTOR) {
    if (ratio >= 0.95) {
      ratio = (ratio - OVERLOAD) * 16.0 + 1.0;
    }
    g_mech_drawn_unit_power = (int)(ratio * 25.0 * condition);
  }
  else {
    g_mech_drawn_unit_power = unit->power;
  }
  g_mech_drawn_unit_damage = unit->damage;
  screen_save_text_state();
  screen_select_font(FONT_SMALL);
  BLANK_UNIT_ROWS();
  screen_set_text_colors(COLOR_BLUE_5,COLOR_RED_1);
  screen_draw_string(UNIT_NAME,(const char *)unit);
  if (unit->damage != 0) {
    screen_set_text_colors(COLOR_WHITE_LAST,COLOR_BLUE_1);
    minutes = *&g_mech_drawn_unit_damage / 60.0;
    sprintf(text,"%3.4f minutes to repair",minutes);
    screen_draw_string(UNIT_STATUS,text);
  }
  else {
    screen_set_text_colors(COLOR_BLUE_5,0);
    if (unit->type != UNIT_TORPEDO) {
      sprintf(text,"%3.2f",(int)unit->max_power / 1.334);
      screen_draw_string(MAXIMUM_POWER,text);
      screen_draw_string(MAXIMUM_POWER_UNIT,"MW");
      sprintf(text,"%3.2f",*&g_mech_drawn_unit_power / 1.334);
      screen_draw_string(PRESENT_POWER,text);
      screen_draw_string(PRESENT_POWER_UNIT,"MW");
      ratio = unit->charge_interval / CLOCK_RATE;
      ratio = unit->max_power * ratio;
      sprintf(text,"%3.3f",ratio);
      screen_draw_string(CHARGE_TIME,text);
      screen_draw_string(CHARGE_TIME_UNIT,"sec");
      ratio = unit->discharge_interval / CLOCK_RATE;
      ratio = unit->max_power * ratio;
      sprintf(text,"%3.3f",ratio);
      screen_draw_string(DISCHARGE_TIME,text);
      screen_draw_string(DISCHARGE_TIME_UNIT,"sec");
      screen_set_text_colors(COLOR_RED_3,COLOR_BLUE_1);
      screen_draw_string(UNIT_STATUS,"100% OPERATIONAL");
    }
    else {
      sprintf(text,"%d",unit->max_power);
      screen_draw_string(MAXIMUM_POWER,text);
      screen_draw_string(MAXIMUM_POWER_UNIT,"torps");
      sprintf(text,"%d",g_mech_drawn_unit_power);
      screen_draw_string(PRESENT_POWER,text);
      screen_draw_string(PRESENT_POWER_UNIT,"loaded");
      ratio = unit->charge_interval / CLOCK_RATE;
      ratio = unit->max_power * ratio;
      sprintf(text,"%3.3f",ratio);
      screen_draw_string(CHARGE_TIME,text);
      screen_draw_string(CHARGE_TIME_UNIT,"sec");
      strcpy(text,"2.35");
      screen_draw_string(DISCHARGE_TIME,text);
      screen_draw_string(DISCHARGE_TIME_UNIT,"sec");
      screen_set_text_colors(COLOR_RED_3,COLOR_BLUE_1);
      screen_draw_string(UNIT_STATUS,"100% OPERATIONAL");
    }
  }
  screen_mark_dirty(UNIT_PANEL);
  screen_restore_text_state();
}

/** @brief Returns the game-over code 0x1fe when the core breach countdown runs or life support has failed; otherwise the given code.
 *  @note DOS VA 0x6d7a0, 97 bytes. */

int mech_check_game_over(int code)

{
  if (g_countdown_deadline != 0) {
    code = SCREEN_WITH_ARG(SCREEN_ENDING, 1);
    g_reactor_warning_active = 1;
  }
  if (g_player_systems != 0) {
    if (g_player_systems->units[ENT_LIFE_SUPPORT].power <= 0) {
      code = SCREEN_WITH_ARG(SCREEN_ENDING, 1);
      g_reactor_warning_active = 1;
    }
  }
  return code;
}

/* ---- the globals that this module owns ---- */
int g_last_difficulty_mech = -1;
/** The gauges of the engineering panels, two for every unit of the Enterprise: 2n its repair, 2n + 1 its power (SHIPUNIT::link_gauges).
 *  The panels take them by the ranges in POWER_CONTROLS, WEAPON_CONTROLS...  The low digit of the flags is GAUGE_SETS_UNIT. */
Gauge g_unit_gauges[GAUGE_COUNT] = {
    /* marker, value, drawn marker, drawn value, left, top, flags, unused */
    /* The shields panel.  The shields are in the order of g_shield_unit_order, every other unit in that of EnterpriseUnit. */
    {0, 0, -1, -1, 372,  60, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /*  0 ENT_DORSAL_FORE_SHIELD: repair */
    {0, 0, -1, -1, 511,  60, GAUGE_LARGE_KNOB | 1,                {1}},     /*  1 ENT_DORSAL_FORE_SHIELD: power */
    {0, 0, -1, -1, 372, 114, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /*  2 ENT_DORSAL_AFT_SHIELD: repair */
    {0, 0, -1, -1, 511, 114, GAUGE_LARGE_KNOB | 1,                {1}},     /*  3 ENT_DORSAL_AFT_SHIELD: power */
    {0, 0, -1, -1, 372,  87, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /*  4 ENT_VENTRAL_FORE_SHIELD: repair */
    {0, 0, -1, -1, 511,  87, GAUGE_LARGE_KNOB | 1,                {1}},     /*  5 ENT_VENTRAL_FORE_SHIELD: power */
    {0, 0, -1, -1, 372, 141, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /*  6 ENT_VENTRAL_AFT_SHIELD: repair */
    {0, 0, -1, -1, 511, 141, GAUGE_LARGE_KNOB | 1,                {1}},     /*  7 ENT_VENTRAL_AFT_SHIELD: power */
    {0, 0, -1, -1, 372, 198, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /*  8 ENT_NACELLE_PORT_SHIELD: repair */
    {0, 0, -1, -1, 511, 198, GAUGE_LARGE_KNOB | 1,                {1}},     /*  9 ENT_NACELLE_PORT_SHIELD: power */
    {0, 0, -1, -1, 372, 225, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 10 ENT_NACELLE_STARBOARD_SHIELD: repair */
    {0, 0, -1, -1, 511, 225, GAUGE_LARGE_KNOB | 1,                {1}},     /* 11 ENT_NACELLE_STARBOARD_SHIELD: power */
    {0, 0, -1, -1, 372, 276, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 12 ENT_HULL_SHIELD: repair */
    {0, 0, -1, -1, 511, 276, GAUGE_LARGE_KNOB | 1,                {1}},     /* 13 ENT_HULL_SHIELD: power */
    {0, 0, -1, -1, 372, 303, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 14 ENT_LATERAL_SHIELD: repair */
    {0, 0, -1, -1, 511, 303, GAUGE_LARGE_KNOB | 1,                {1}},     /* 15 ENT_LATERAL_SHIELD: power */
    /* The sensors panel */
    {0, 0, -1, -1, 372,  60, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 16 ENT_LATERAL_SENSOR: repair */
    {0, 0, -1, -1, 511,  60, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 17 ENT_LATERAL_SENSOR: power */
    {0, 0, -1, -1, 372,  87, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 18 ENT_LONG_RANGE_SENSOR: repair */
    {0, 0, -1, -1, 511,  87, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 19 ENT_LONG_RANGE_SENSOR: power */
    {0, 0, -1, -1, 372, 114, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 20 ENT_HULL_LATERAL_SENSOR: repair */
    {0, 0, -1, -1, 511, 114, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 21 ENT_HULL_LATERAL_SENSOR: power */
    {0, 0, -1, -1, 372, 141, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 22 ENT_LOWER_PLATFORM_SENSOR: repair */
    {0, 0, -1, -1, 511, 141, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 23 ENT_LOWER_PLATFORM_SENSOR: power */
    {0, 0, -1, -1, 372, 168, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 24 ENT_AFT_LATERAL_SENSOR: repair */
    {0, 0, -1, -1, 511, 168, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 25 ENT_AFT_LATERAL_SENSOR: power */
    /* The weapons panel */
    {0, 0, -1, -1, 372,  60, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 26 ENT_DORSAL_PHASERS: repair */
    {0, 0, -1, -1, 511,  60, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 27 ENT_DORSAL_PHASERS: power */
    {0, 0, -1, -1, 372,  87, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 28 ENT_VENTRAL_PHASERS: repair */
    {0, 0, -1, -1, 511,  87, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 29 ENT_VENTRAL_PHASERS: power */
    {0, 0, -1, -1, 372, 114, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 30 ENT_FORE_PHASERS: repair */
    {0, 0, -1, -1, 511, 114, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 31 ENT_FORE_PHASERS: power */
    {0, 0, -1, -1, 372, 141, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 32 ENT_AFT_PHASERS: repair */
    {0, 0, -1, -1, 511, 141, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 33 ENT_AFT_PHASERS: power */
    {0, 0, -1, -1, 372, 168, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 34 ENT_PORT_PHASERS: repair */
    {0, 0, -1, -1, 511, 168, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 35 ENT_PORT_PHASERS: power */
    {0, 0, -1, -1, 372, 195, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 36 ENT_STARBOARD_PHASERS: repair */
    {0, 0, -1, -1, 511, 195, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 37 ENT_STARBOARD_PHASERS: power */
    {0, 0, -1, -1, 372, 281, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 38 ENT_FORE_TORPEDO: repair */
    {0, 0, -1, -1, 511, 280, GAUGE_TEN,                           {1, 18}}, /* 39 ENT_FORE_TORPEDO: power */
    {0, 0, -1, -1, 372, 308, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 40 ENT_AFT_TORPEDO: repair */
    {0, 0, -1, -1, 511, 307, GAUGE_TEN,                           {1, 18}}, /* 41 ENT_AFT_TORPEDO: power */
    /* The panel of the other units */
    {0, 0, -1, -1, 372,  60, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 42 ENT_MAIN_TRACTOR: repair */
    {0, 0, -1, -1, 511,  60, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 43 ENT_MAIN_TRACTOR: power */
    {0, 0, -1, -1, 372,  87, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 44 ENT_FORE_TRACTOR: repair */
    {0, 0, -1, -1, 511,  87, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 45 ENT_FORE_TRACTOR: power */
    {0, 0, -1, -1, 372, 141, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 46 ENT_LIFE_SUPPORT: repair */
    {0, 0, -1, -1, 511, 141, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 47 ENT_LIFE_SUPPORT: power */
    {0, 0, -1, -1, 372, 205, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 48 ENT_ENGINEERING_COMPUTER: repair */
    {0, 0, -1, -1, 511, 205, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 49 ENT_ENGINEERING_COMPUTER: power */
    {0, 0, -1, -1, 372, 232, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 50 ENT_PORT_COMPUTER: repair */
    {0, 0, -1, -1, 511, 232, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 51 ENT_PORT_COMPUTER: power */
    {0, 0, -1, -1, 372, 259, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 52 ENT_STARBOARD_COMPUTER: repair */
    {0, 0, -1, -1, 511, 259, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 53 ENT_STARBOARD_COMPUTER: power */
    /* The power panel */
    {0, 0, -1, -1, 372,  60, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 54 ENT_PORT_WARP: repair */
    {0, 0, -1, -1, 511,  60, GAUGE_LARGE_KNOB | 4,                {1, 18}}, /* 55 ENT_PORT_WARP: power */
    {0, 0, -1, -1, 372,  87, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 56 ENT_STARBOARD_WARP: repair */
    {0, 0, -1, -1, 511,  87, GAUGE_LARGE_KNOB | 4,                {1, 18}}, /* 57 ENT_STARBOARD_WARP: power */
    {0, 0, -1, -1, 372, 114, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 58 ENT_MAIN_IMPULSE: repair */
    {0, 0, -1, -1, 511, 114, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 59 ENT_MAIN_IMPULSE: power */
    {0, 0, -1, -1, 372, 141, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 60 ENT_PORT_IMPULSE: repair */
    {0, 0, -1, -1, 511, 141, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 61 ENT_PORT_IMPULSE: power */
    {0, 0, -1, -1, 372, 168, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 62 ENT_STARBOARD_IMPULSE: repair */
    {0, 0, -1, -1, 511, 168, GAUGE_LARGE_KNOB | 1,                {1, 18}}, /* 63 ENT_STARBOARD_IMPULSE: power */
    {0, 0, -1, -1, 372, 195, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 64 ENT_POWER_GRID: repair */
    {0, 0, -1, -1, 511, 195, GAUGE_FIXED | GAUGE_LARGE_KNOB | 1,  {1, 18}}, /* 65 ENT_POWER_GRID: power */
    {0, 0, -1, -1, 511, 267, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 66 ENT_FUSION_REACTOR: repair */
    {0, 0, -1, -1, 511, 325, GAUGE_TARGET | GAUGE_LARGE_KNOB | 2, {1, 18}}, /* 67 ENT_FUSION_REACTOR: power */
    {0, 0, -1, -1, 321, 267, GAUGE_SMALL_KNOB | 1,                {1, 18}}, /* 68 ENT_WARP_CORE: repair */
    {0, 0, -1, -1, 321, 325, GAUGE_TARGET | GAUGE_LARGE_KNOB | 8, {1, 18}}  /* 69 ENT_WARP_CORE: power */
};
/** The buttons that every engineering panel starts with. */
PanelButton g_engineering_image_buttons[3] = {
    /* locked, pressed, pad, time, {the picture: left, top, right, bottom, width, height}, {the click area: the same} */
    {0, 0, {0}, 0, {490, 390, 610, 423, 120,  33}, {490, 390, 610, 423, 120,  33}}, /* TO_BRIDGE */
    {0, 0, {0}, 0, {490, 424, 610, 459, 120,  35}, {490, 424, 610, 459, 120,  35}}, /* TO_TACTICAL */
    {0, 0, {0}, 0, {490, 390, 610, 423, 120,  33}, {490, 390, 610, 423, 120,  33}}  /* ANSWER_HAIL: takes the place of the first while a hail waits */
};
/** The Delegate switch. */
PanelToggle g_engineering_mode_switches[1] = {
    {0, {0}, 0,
        358, 389, 448, 459,              /* the picture: left, top, right, bottom */
        368, 423, 454, 494,              /* the light: left, top, right, bottom */
        86, 71,                          /* width, height of the picture */
        {360, 391, 442, 454,  82,  63},  /* the click area: left, top, right, bottom, width, height */
        0, 0,                            /* image, pressed image: set when the pictures are loaded */
        41, 46,                          /* width, height of the light */
        39, 48}                          /* and of the pressed light */
};
/** The texts of the engineering panels: headings, and the names of the units.  The panels take them by the ranges in POWER_CONTROLS... */
PanelLabel g_engineering_rect_controls[59] = {
    /* left, top, right, bottom, text */
    /* The shields panel */
    {260,  37, 309,  51, "Shields"},                   /* 0 */
    {370,  37, 417,  54, "Repair"},                    /* 1 */
    {506,  37, 550,  52, "Power"},                     /* 2 */
    {260, 176, 317, 189, "Nacelles"},                  /* 3 */
    {260,  59, 343,  72, "Dorsal Fore"},               /* 4 */
    {260,  86, 347,  99, "Ventral Fore"},              /* 5 */
    {260, 113, 334, 126, "Dorsal Aft"},                /* 6 */
    {260, 140, 338, 154, "Ventral Aft"},               /* 7 */
    {260, 198, 291, 212, "Port"},                      /* 8 */
    {260, 225, 333, 238, "Starboard"},                 /* 9 */
    {260, 275, 345, 292, "Engineering"},               /* 10 */
    {260, 302, 352, 319, "Lateral"},                   /* 11 */
    /* The sensors panel */
    {260,  37, 317,  54, "Sensors"},                   /* 12 */
    {370,  37, 417,  54, "Repair"},                    /* 13 */
    {506,  37, 550,  54, "Power"},                     /* 14 */
    {260,  60, 363,  76, "Saucer Lateral"},            /* 15 */
    {260,  86, 343, 103, "Long Range"},                /* 16 */
    {260, 114, 362, 130, "E.Hull Lateral"},            /* 17 */
    {260, 141, 365, 157, "Lwr Platform"},              /* 18 */
    {260, 168, 337, 184, "Aft Lateral"},               /* 19 */
    /* The weapons panel */
    {260,  37, 317,  51, "Phasers"},                   /* 20 */
    {260, 258, 332, 276, "Torpedoes"},                 /* 21 */
    {370,  37, 417,  54, "Repair"},                    /* 22 */
    {370, 258, 417, 275, "Repair"},                    /* 23 */
    {506,  37, 550,  52, "Power"},                     /* 24 */
    {506, 258, 557, 272, "Loaded"},                    /* 25 */
    {260,  59, 304,  72, "Dorsal"},                    /* 26 */
    {260,  86, 308,  99, "Ventral"},                   /* 27 */
    {260, 113, 315, 126, "Forward"},                   /* 28 */
    {260, 140, 282, 154, "Aft"},                       /* 29 */
    {260, 167, 290, 181, "Port"},                      /* 30 */
    {260, 194, 333, 208, "Starboard"},                 /* 31 */
    {260, 281, 362, 294, "Forward"},                   /* 32 */
    {260, 308, 330, 321, "Aft"},                       /* 33 */
    {260, 336, 349, 349, "Total"},                     /* 34 */
    /* The panel of the other units */
    {254,  38, 355,  51, "Tractor Beams"},             /* 35 */
    {258, 182, 370, 198, "Computer Cores"},            /* 36 */
    {370,  37, 417,  54, "Repair"},                    /* 37 */
    {506,  37, 550,  52, "Power"},                     /* 38 */
    {261,  60, 293,  73, "Main"},                      /* 39 */
    {261,  87, 316, 100, "Forward"},                   /* 40 */
    {261, 140, 350, 156, "Life Support"},              /* 41 */
    {261, 206, 365, 223, "Engineering"},               /* 42 */
    {261, 232, 290, 247, "Port"},                      /* 43 */
    {261, 259, 333, 272, "Starboard"},                 /* 44 */
    /* The power panel */
    {370,  37, 417,  54, "Repair"},                    /* 45 */
    {506,  37, 550,  52, "Power"},                     /* 46 */
    {260,  59, 331,  76, "Port Warp"},                 /* 47 */
    {260,  86, 331, 103, "Stb. Warp"},                 /* 48 */
    {260, 114, 352, 130, "Main Impulse"},              /* 49 */
    {260, 141, 352, 157, "Port Impulse"},              /* 50 */
    {260, 168, 349, 184, "Stb. Impulse"},              /* 51 */
    {260, 194, 363, 211, "EPS Pwr Grid"},              /* 52 */
    {257, 223, 446, 236, "Matter/Antimatter Reactor"}, /* 53 */
    {317, 246, 363, 262, "Repair"},                    /* 54 */
    {317, 304, 428, 321, "Reactor Output"},            /* 55 */
    {479, 223, 594, 237, "Fusion Reactors"},           /* 56 */
    {507, 246, 553, 262, "Repair"},                    /* 57 */
    {507, 304, 619, 321, "Reactor Output"}             /* 58 */
};
/** The pictures of the engineering panels (EngineeringPicture). */
PanelImage g_engineering_labels[13] = {
    /* left, top, right, bottom, width, height */
    { 15,  34, 111, 168, 112, 134}, /* PICTURE_POWER_TOP */
    { 15, 195, 111, 329, 112, 134}, /* PICTURE_POWER_BELOW */
    { 15,  34, 111, 168, 112, 134}, /* PICTURE_WEAPONS_TOP */
    { 15, 195, 111, 329, 112, 134}, /* PICTURE_WEAPONS_BELOW */
    { 15,  34, 111, 168, 112, 134}, /* PICTURE_SHIELDS_TOP */
    { 15, 195, 111, 329, 112, 134}, /* PICTURE_SHIELDS_BELOW */
    { 15,  34, 111, 168, 112, 134}, /* PICTURE_SENSORS_TOP */
    { 15, 195, 111, 329, 112, 134}, /* PICTURE_SENSORS_BELOW */
    { 15,  34, 111, 168, 112, 134}, /* PICTURE_OTHER_TOP */
    { 15, 195, 111, 329, 112, 134}, /* PICTURE_OTHER_BELOW */
    {448, 241, 502, 353,  54, 112}, /* PICTURE_FUSION_REACTORS */
    {259, 241, 314, 353,  55, 112}, /* PICTURE_WARP_CORE */
    {  5, 393, 243, 479, 238,  86}  /* PICTURE_UNIT_TABLE */
};
/** The tabs of the engineering panels. */
PanelLamp g_engineering_panel_buttons[5] = {
    /* lit, pad, lit image, unlit image, panel, {the picture: left, top, right, bottom, width, height}, {the click area: the same} */
    {0, {0}, 0, 0, PANEL_POWER,   {139,  20, 245,  49, 106,  29}, {139,  20, 239,  48, 100,  28}},
    {0, {0}, 0, 0, PANEL_WEAPONS, {139,  54, 245,  83, 106,  31}, {139,  54, 239,  82, 100,  28}},
    {0, {0}, 0, 0, PANEL_SHIELDS, {139,  89, 245, 118, 106,  31}, {139,  89, 239, 117, 100,  28}},
    {0, {0}, 0, 0, PANEL_SENSORS, {139, 124, 245, 153, 106,  31}, {139, 124, 239, 152, 100,  28}},
    {0, {0}, 0, 0, PANEL_OTHER,   {139, 159, 245, 188, 106,  40}, {139, 159, 239, 187, 100,  40}}
};
/** The frames drawn round the row of each unit on the engineering panels.  The names are those of the gauges in the same rows [data]. */
ShortRect g_engineering_hotspots[38] = {
    /* left, top, right, bottom */
    /* The shields panel */
    {257,  56, 632,  78}, /*  0 ENT_DORSAL_FORE_SHIELD */
    {257, 110, 632, 132}, /*  1 ENT_DORSAL_AFT_SHIELD */
    {257,  83, 632, 105}, /*  2 ENT_VENTRAL_FORE_SHIELD */
    {257, 137, 632, 159}, /*  3 ENT_VENTRAL_AFT_SHIELD */
    {257, 194, 632, 216}, /*  4 ENT_NACELLE_PORT_SHIELD */
    {257, 221, 632, 243}, /*  5 ENT_NACELLE_STARBOARD_SHIELD */
    {257, 272, 632, 294}, /*  6 ENT_HULL_SHIELD */
    {257, 299, 632, 321}, /*  7 ENT_LATERAL_SHIELD */
    /* The sensors panel */
    {257,  56, 632,  78}, /*  8 ENT_LATERAL_SENSOR */
    {257,  83, 632, 105}, /*  9 ENT_LONG_RANGE_SENSOR */
    {257, 110, 632, 132}, /* 10 ENT_HULL_LATERAL_SENSOR */
    {257, 137, 632, 159}, /* 11 ENT_LOWER_PLATFORM_SENSOR */
    {257, 164, 632, 186}, /* 12 ENT_AFT_LATERAL_SENSOR */
    /* The weapons panel */
    {257,  56, 632,  78}, /* 13 ENT_DORSAL_PHASERS */
    {257,  83, 632, 105}, /* 14 ENT_VENTRAL_PHASERS */
    {257, 110, 632, 132}, /* 15 ENT_FORE_PHASERS */
    {257, 137, 632, 159}, /* 16 ENT_AFT_PHASERS */
    {257, 164, 632, 186}, /* 17 ENT_PORT_PHASERS */
    {257, 191, 632, 213}, /* 18 ENT_STARBOARD_PHASERS */
    {257, 277, 626, 299}, /* 19 ENT_FORE_TORPEDO */
    {257, 304, 626, 326}, /* 20 ENT_AFT_TORPEDO */
    {257, 332, 626, 354}, /* 21 the total of the torpedoes */
    /* The panel of the other units */
    {257,  56, 632,  78}, /* 22 ENT_MAIN_TRACTOR */
    {257,  83, 632, 105}, /* 23 ENT_FORE_TRACTOR */
    {257, 137, 632, 159}, /* 24 ENT_LIFE_SUPPORT */
    {257, 201, 632, 223}, /* 25 ENT_ENGINEERING_COMPUTER */
    {257, 228, 632, 250}, /* 26 ENT_PORT_COMPUTER */
    {257, 255, 632, 277}, /* 27 ENT_STARBOARD_COMPUTER */
    /* The power panel */
    {257,  56, 632,  78}, /* 28 ENT_PORT_WARP */
    {257,  83, 632, 105}, /* 29 ENT_STARBOARD_WARP */
    {257, 110, 632, 132}, /* 30 ENT_MAIN_IMPULSE */
    {257, 164, 632, 186}, /* 31 ENT_STARBOARD_IMPULSE */
    {257, 137, 632, 159}, /* 32 ENT_PORT_IMPULSE */
    {257, 191, 632, 213}, /* 33 ENT_POWER_GRID */
    {257, 240, 442, 354}, /* 34 ENT_WARP_CORE */
    {257, 240, 314, 354}, /* 35 the picture of ENT_WARP_CORE */
    {447, 240, 632, 354}, /* 36 ENT_FUSION_REACTOR */
    {447, 240, 503, 354}  /* 37 the picture of ENT_FUSION_REACTOR */
};
int g_mech_drawn_unit_power;
int g_mech_drawn_unit_damage;
EngineeringUnit *g_mech_drawn_unit;
byte g_power_screen_active;
int g_space_mode;
MrgFile *g_engineering_mrg;
char g_fight_state_held;
byte g_weapons_armed;
int g_fight_on;
