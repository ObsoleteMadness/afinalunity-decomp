/** @file spcutil.cpp */


#include "colors.h"
#include "fatal.h"
#include "codes.h"
#include "clock.h"
#include "space.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "anim.h"
#include "audio.h"
#include "awayteam.h"
#include "camera.h"
#include "config.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "fx.h"
#include "geoload.h"
#include "help.h"
#include "lib3d_api.h"
#include "lowlevel.h"
#include "math3d.h"
#include "mech.h"
#include "scanner.h"
#include "screenio.h"
#include "shiploop.h"
#include "sounds.h"
#include "spcutil.h"
#include "sprite.h"
#include "stars.h"
#include "sttng.h"
#include "texture.h"
#include "trace.h"
#include "units.h"
#include "util.h"
#include "weapons.h"
#include "win.h"
#include "flight_controls.h"
#include "space_env.h"
#include "tactical_controls.h"
#if !defined(PLATFORM_DOS)
#include "../platform/shared/layer.h"
#define BATTLE_WAIT_MS 4                 /**< a step of the wait for the next picture: scripts and the mouse go on meanwhile */
#endif
#include "string_casts.h"
#include "resmgr.h"
#include "engineering_env.h"
#include "panel.h"
#include "space_view.h"
#include "combat_art.h"
#include "screen_size.h"
#include "angles.h"
#include "tactical_controls.h"
#define ESCAPE_DISTANCE 110000.0f        /**< as in flight.cpp */
#define PHASER_BANKS 6
#define COMMON_TEXTS 5                  /**< labels that every panel shows */
#define FIRST_SENSOR_TEXT 5
#define FORE_TORPEDO_GAUGE 6             /**< gauges and lights: six phaser banks come first */
#define AFT_TORPEDO_GAUGE 7
#define FORE_TORPEDO_LIGHT 6
#define AFT_TORPEDO_LIGHT 7
#define TEXT_LABELS 21
#define LABEL_BYTES 45                   /**< room for the text of one label */
#define SPREAD_TEXT 9                    /**< indexes of the labels: the torpedo spread, */
#define FIRST_PHASER_TEXT 10             /**< and one beside each phaser slider */
#define LAST_PHASER_TEXT 15
#define WEAPON_LIGHTS 8                  /**< six phaser banks, two torpedo tubes */
/* Controls of each panel, the 29 common ones included. */
#define SHIELDS_CONTROLS 44
#define TORPEDOES_CONTROLS 45
#define TARGET_SENSORS_CONTROLS 34
#define OVERVIEW_CONTROLS 41
#define TACTICS_CONTROLS 40
#define SHIP_SENSORS_CONTROLS 35
/** The buttons and pictures, named after their art. */
enum TacticalButton {
    BUTTON_BRIDGE = 0, BUTTON_ENGINEERING = 1, BUTTON_SLIDERS_FULL = 2, BUTTON_SLIDERS_ZERO = 3,
    BUTTON_SPREAD_0 = 4, BUTTON_SPREAD_5 = 5, BUTTON_SPREAD_10 = 6, BUTTON_SPREAD_15 = 7,
    BUTTON_SPREAD_20 = 8, BUTTON_SPREAD_25 = 9, BUTTON_SPREAD_30 = 10, BUTTON_SPREAD_35 = 11,
    BUTTON_SPREAD_40 = 12, BUTTON_SPREAD_45 = 13, BUTTON_VIEW = 14, BUTTON_PHASERS = 15,
    BUTTON_TORPEDOES = 16, BUTTON_BOTH = 17, BUTTON_RAISE_SHIELDS = 18, BUTTON_WEAPONS_LOCK = 19,
    BUTTON_SELF_DESTRUCT = 20, BUTTON_MENU_UP = 21, BUTTON_MENU_DOWN = 22, BUTTON_ENGAGE = 23,
    BUTTON_VIEW_FULL = 24, BUTTON_GRID_ARROWS_IN = 25, BUTTON_GRID_ARROWS_OUT = 26, BUTTON_HAIL = 27
};
enum TacticalPicture {
    PICTURE_SPREAD_PANEL = 1, PICTURE_FORE_SALVO = 2, PICTURE_AFT_SALVO = 3, PICTURE_RANGE_PANEL = 4,
    PICTURE_DELEGATE_PANEL = 5, PICTURE_ALERT_STATUS = 6, PICTURE_MENU_SCROLL = 7, PICTURE_DESTRUCT_CLOCK = 8,
    PICTURE_DAMAGE_PANEL = 9
};
enum FirstButtons { BUTTON_TO_BRIDGE, BUTTON_TO_ENGINEERING };   /* the first two controls of every tactical panel */

/** Ends the white flash of an explosion: the background black again, the shield colour back.  The original sends colour 0
 *  the second time too, not the shield colour just set. [asm] */
#define END_EXPLOSION_FLASH() \
  if (g_palette[0].r) { \
    g_palette[0].r = 0; \
    g_palette[0].g = 0; \
    g_palette[0].b = 0; \
    g_palette[PALETTE_SHIELD].r = 7; \
    g_palette[PALETTE_SHIELD].g = 0x1d; \
    g_palette[PALETTE_SHIELD].b = 0x2e; \
    palette_write(g_palette,1,0); \
    palette_write(g_palette, 1, PALETTE_SHIELD); \
  }

/* Rectangles of the screen: left, top, right, bottom. */
#define MIDDLE_PANEL 0x7d, 0x12e, 0x1dd, 0x1da   /**< the panel in the middle of the tactical screen */
#define GRID_MESSAGE 0, 0x10a, 0x133, 0x125   /**< the message line under the tactical grid */

/** A global read as a signed number. */

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */


/** Engineering environment record (freed by mech_engineering_destroy); +0xac is a toggled byte flag here. [asm] (DOS 0x1896a0) */
extern EngEnv *g_engineering_env;  /**< DOS 0x1896a0 */

/** Divisor of 0x123 (1 second) that gives the shield decay time limit; > 30 ticks required. [asm] (DOS 0x210e10) */
extern int g_frame_ticks;  /**< DOS 0x210e10 */

/** The tactical and engineering screens are to be drawn again. [asm] (DOS 0x210e04) */
extern char g_space_redraw;  /**< DOS 0x210e04 */

/** While set, anim_tactical_battle_on and anim_tactical_battle_off do nothing. [asm] (DOS 0x210d54) */
extern char g_fight_state_held;  /**< DOS 0x210d54 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern int g_reactor_warning_active;  /**< DOS 0x210df8 */

/** Space combat state flags (bit 0 and bit 1 tested in space_run_combat). [inf] (DOS 0x210df4) */
extern int g_space_flags;  /**< DOS 0x210df4 */

/** Cleared during space initialisation. [inf] (DOS 0x210e08) */
extern int g_space_view_scale;  /**< DOS 0x210e08 */

/** The tactical page on show (SpacePage). [dec] (DOS 0x210e18) */
extern int g_space_page;  /**< DOS 0x210e18 */

/** Block read/written with the save game by space_save_block/bad_file_load (4 bytes). [inf] (DOS 0x210e94) */
extern int g_torpedo_spread;  /**< DOS 0x210e94 */

/** Linked list of active effects, walked and freed by fx_free_ship_explosions. [inf] (DOS 0x210d88) */
extern ListNode *g_ship_explosions;  /**< DOS 0x210d88 */


/** Scanner row/entry table used by scanner_draw_readout and scanner_draw_shields. [inf] (DOS 0x166434) */
extern PanelLabel g_scanner_row_table[];  /**< DOS 0x166434 */

/** Non-zero when the dorsal/fore scanner is active. [inf] (DOS 0x167eec) */
extern int g_scanner_dorsal_active;  /**< DOS 0x167eec */

/** Game clock at the last spcutil_combat_loop update. [inf] (DOS 0x210e0c) */
extern int g_space_last_tick;  /**< DOS 0x210e0c */

/** Float ratio computed by spcutil_combat_loop. [inf] (DOS 0x210e00) */
extern float g_frame_seconds;  /**< DOS 0x210e00 */


/** Non-zero when the space HUD state is active (spcutil_combat_loop/82ca1). [inf] (DOS 0x210e90) */
extern int g_torpedo_count;  /**< DOS 0x210e90 */

#define COMBAT_LEAVE_DISTANCE 110000.0f

/** Mouse state record filled by mouse_poll in the space UI. [asm] (DOS 0x210dc4) */
extern MouseState g_space_mouse;  /**< DOS 0x210dc4 */


/** Static panel table stored at space env +0x90. [dec] (DOS 0x166934) */
extern PanelToggle g_space_panel_lights[];  /**< DOS 0x166934 */

/** Static panel table stored at space env +0x8c. [dec] (DOS 0x166f04) */
extern PanelButton g_space_panel_buttons[];  /**< DOS 0x166f04 */

/** Static panel table stored at space env +0x88. [dec] (DOS 0x16699c) */
extern Gauge g_space_panel_gauges[];  /**< DOS 0x16699c */

/** Static panel table stored at space env +0x7c. [dec] (DOS 0x166b1c) */
extern PanelLamp g_space_panel_tabs[];  /**< DOS 0x166b1c */

/** Static panel table stored at space env +0x78. [dec] (DOS 0x167604) */
extern PanelImage g_space_panel_pictures[];  /**< DOS 0x167604 */

/** Static panel table stored at space env +0x94. [dec] (DOS 0x166734) */
extern PanelAnimation g_space_panel_cyclers[];  /**< DOS 0x166734 */

/** Static panel table stored at space env +0x98. [dec] (DOS 0x166664) */
extern PanelSensor g_space_panel_scanner[];  /**< DOS 0x166664 */

/** Static panel table stored at space env +0x9c. [dec] (DOS 0x1665d8) */
extern PanelCheckbox g_space_alert_panel[];  /**< DOS 0x1665d8 */

/** Static panel table stored at space env +0xa0. [dec] (DOS 0x166c9c) */
extern PanelTextButton g_space_panel_tab_buttons[];  /**< DOS 0x166c9c */

/** Non-zero flag tested by spcutil_load_bitmaps/84e3d. [inf] (DOS 0x210dfc) */
extern MrgFile *g_space_mrg;  /**< DOS 0x210dfc */


/** @brief The tactical screen's main loop. */
int spcutil_combat_loop(void)
{
  char leave;
  float distance;
  int player_alive;

  Panel *buttons = 0;
  leave = 0;
  player_alive = 1;
  int i = 0;
  if (*&g_space_page <= -1 || *&g_space_page >= TACTICAL_PANELS) {
    g_space_page = SPACE_PAGE_OVERVIEW;
  }
  g_reactor_warning_active = 0;
  g_scanner_dorsal_active = 1;
  units_control_audio("ENTERPRI.RAC",UNIT_AUDIO_AMBIENT,SPEAKER_SOUND,1,shiploop_get_sound_volume());
  mono_mouse_reset(&g_engineering_env->mouse);
  mouse_wait_release(&g_engineering_env->mouse);
  do {
    buttons = &g_space_env->panels[*&g_space_page];
    util_tabs_clear(g_space_env->tabs,TACTICAL_PANELS);
    g_space_env->tabs[g_space_page].lit = 1;
    spcutil_clear_panel();
    if (g_space_page == SPACE_PAGE_TORPEDOES) {
      PanelLabel *row = g_space_env->panels[SPACE_PAGE_TORPEDOES].items[CONTROL_SPREAD_TEXT].label;
      sprintf(row->text,"%-2d",*&g_torpedo_spread / ONE_DEGREE);
    }
    panel_draw(buttons);
    leave = 0;
    g_space_redraw = 0;
    g_frame_ticks = 0;
    g_space_last_tick = g_game_clock;
    g_ui_mode = SCREEN_TACTICAL;
    while (1) {
#if !defined(PLATFORM_DOS)
      /* The ships steer once a picture, however long it took.  A fast computer keeps to the pace that the game itself sets for the battle while
       * Engineering is open (mech_run_engineering_panels): 14.6 steps a second. */
      while ((unsigned)(g_game_clock - g_space_last_tick) <= SECOND_PART(16)) {
        clock_wait(BATTLE_WAIT_MS);
      }
#endif
      g_frame_ticks = g_game_clock - g_space_last_tick;
      g_space_last_tick = g_game_clock;
      g_frame_ticks = *&g_frame_ticks > 1 ? g_frame_ticks : 1;
      g_frame_ticks = *&g_frame_ticks < SECONDS(1) ? g_frame_ticks : SECONDS(1);
      g_frame_seconds = *&g_frame_ticks / SECONDS(1.0f);
      cpputils_fill_rect(g_space_view.left,g_space_view.top,g_space_view.right - 1,g_space_view.bottom - 1,0);
      screen_mark_dirty(g_space_view.left,g_space_view.top,g_space_view.right - 1,g_space_view.bottom - 1);
      stars_update();
      lib3d_frame_begin();
      camera_update();
      for (i = 0; i < g_combat_state->ship_count; i++) {
        geoload_update_ship(g_combat_state->ships[i]);
      }
      if (g_combat_state->player == 0 || ((g_combat_state->player->flags & SHIP_BLOWN_UP) ? 1 : 0) ||
          g_combat_state->player->destroyed != 0) {
        player_alive = 0;
      }
      if (g_combat_state->target != 0) {
        distance = vec_distance(&g_combat_state->target->motion.position,&g_combat_state->player->motion.position);
        if (distance > ESCAPE_DISTANCE) {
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
      if (*&g_space_view_scale >= 2) {
        screen_double();
      }
      if ((char)g_space_env->full_view != (char)0 && player_alive != 0) {
        texture_grid_draw();
      }
      weapons_torpedo_gauges_update(g_space_page);
      weapons_phaser_gauges_update(g_space_page);
      if (player_alive != 0 && !g_space_redraw) {
        switch (g_space_page) {
          case SPACE_PAGE_TARGET_SENSORS:
            scanner_draw_readout(0);
            break;
          case SPACE_PAGE_SHIP_SENSORS:
            scanner_draw_readout(1);
            break;
          case SPACE_PAGE_OVERVIEW:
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
      END_EXPLOSION_FLASH();
      if (!leave && player_alive != 0) {
        leave = spcutil_handle_input(buttons);
      }
      mono_show_frame_rate(g_frame_ticks);
      if (g_countdown_deadline != 0) if (g_countdown_deadline < g_game_clock && player_alive != 0) {
        fx_ship_destroyed(g_combat_state->player);
      }
      audio_update();
      if (leave || g_space_redraw || g_reactor_warning_active != 0) {
        break;
      }
    }
    scanner_draw_readout(SCANNER_NO_TARGET);
    if (g_combat_state->ship_count <= 1) {
      g_fight_state_held = 0;
      anim_tactical_battle_off();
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

  if (g_combat_state->player == 0 || ((g_combat_state->player->flags & SHIP_BLOWN_UP) ? 1 : 0) ||
      g_combat_state->player->destroyed != 0) {
    player_alive = 0;
  }
  for (i = 0; i < g_combat_state->ship_count; i++) {
    geoload_update_ship(g_combat_state->ships[i]);
  }
  if (g_combat_state->target != 0) {
    float distance = vec_distance(&g_combat_state->target->motion.position,&g_combat_state->player->motion.position);
    if (distance > COMBAT_LEAVE_DISTANCE) {
      stars_class_cue();
    }
  }
  if (g_ship_explosions != 0) {
    fx_update_ship_explosions();
  }
  if (g_torpedo_count != 0) {
    weapons_torpedoes_update();
  }
  END_EXPLOSION_FLASH();
  if (g_countdown_deadline != 0) if (g_countdown_deadline < g_game_clock && player_alive != 0) {
    fx_ship_destroyed(g_combat_state->player);
  }
}

/** @brief Handles mouse and keys of the tactical screen; returns 1 when the page or the screen must change. */
unsigned char spcutil_handle_input(Panel *list)
{
  PanelItem *hit;
  uint press_until;
  uint repeat_until;

  press_until = 0;
  repeat_until = 0;
  char leave;
  uint i;

  leave = 0;
  mouse_poll(&g_space_mouse);
  hit = 0;
  space_flight_keys((FlightControlState *)&g_combat_state->player->motion.steering);
  for (i = 0; i < list->count; i++) {
    if (g_space_mouse.x > list->items[i].left && g_space_mouse.y > list->items[i].top && g_space_mouse.x < list->items[i].right &&
        g_space_mouse.y < list->items[i].bottom && list->items[i].visible) {
      hit = &list->items[i];
      if (list->items[i].has_draw) {
        list->items[i].draw(list->items[i].widget);
      }
      if (hit->on_over != 0) {
        hit->on_over(hit);
      }
      if (hit->type == PANEL_BUTTON) {
        break;
      }
    }
  }
  if (g_space_mouse.double_click || g_space_mouse.active) {
    if (hit != 0) {
      if (g_game_clock > hit->next_click) {
        if (hit->sound != 0) {
          units_control_audio((char *)hit->sound,UNIT_AUDIO_SAMPLE,SPEAKER_SOUND,0,shiploop_get_sound_volume());
        }
        if (hit->on_press != 0) {
          hit->on_press(hit->widget);
        }
        if (hit->next_in_ring != 0) {
          screenio_release_other_items(hit);
        }
        if (hit->on_click != 0) {
          hit->on_click(hit->widget);
        }
        if (hit->on_release != 0) {
          hit->on_release(hit->widget);
        }
        if (hit->type == PANEL_LAMP) {
          g_space_page = util_control_get_value(hit->lamp);
          leave = 1;
        }
        if (hit->type == PANEL_BUTTON) {
          hit->next_click = g_game_clock + SECOND_PART(4);
        }
        if (g_space_page == SPACE_PAGE_TACTICS) {
          if (hit->type == PANEL_BUTTON) {
            hit->next_click = g_game_clock + SECOND_PART(8);
          }
        }
        g_space_mouse.double_click_armed = g_space_mouse.double_click = 0;
        g_space_mouse.last_press_time = 0;
      }
      else {
        mouse_clear_buttons(&g_space_mouse);
      }
    }
    else {
      if ((char)g_space_env->full_view != '\0') {
        int ship = spcutil_ship_at_mouse(&g_space_mouse);
        if (ship != -1) {
          geoload_select_target(ship);
        }
      }
      if (g_space_mouse.double_click_armed || g_space_mouse.active) {
        g_space_mouse.double_click_armed = g_space_mouse.double_click = 0;
        g_space_mouse.last_press_time = 0;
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
    if (list->items[i].type == PANEL_BUTTON) {
      if (button_release_if_due(list->items[i].button)) {
        int result;

        switch (i) {
          case BUTTON_TO_BRIDGE:
            if ((g_space_flags & ENGINEERING_LOADED) && !(g_space_flags & TACTICAL_FROM_ENGINEERING)) {
              mech_engineering_close();
            }
            g_reactor_warning_active = 1;
            g_space_mode = SCREEN_BRIDGE;
            leave = 1;
            break;
          case BUTTON_TO_ENGINEERING:
            if (g_combat_state->player == 0 || g_combat_state->player->destroyed != 0) {
              g_space_mode = SCREEN_WITH_ARG(SCREEN_ENDING, 1);
              g_reactor_warning_active = 1;
              leave = 1;
              break;
            }
            if (g_space_flags & TACTICAL_FROM_ENGINEERING) {
              g_reactor_warning_active = 1;
              g_space_mode = SCREEN_ENGINEERING;
              leave = 1;
            }
            else {
              g_space_flags |= ENGINEERING_FROM_TACTICAL;
              if (g_space_flags & ENGINEERING_LOADED) {
                cpputils_clear_screen(0);
                cpputils_show_picture("eng00a.pic",PICTURE_PALETTE | PICTURE_RESET_PALETTE | PICTURE_KEEP_SCREEN);
                screen_mark_dirty(WHOLE_SCREEN);
                result = mech_run_engineering_panels();
              }
              else {
                result = mech_engineering_frame();
              }
              if (result == 0) {
                g_reactor_warning_active = 1;
                g_space_mode = SCREEN_BRIDGE;
                leave = 1;
              }
              else if ((result & SCREEN_ENDING) == SCREEN_ENDING) {
                g_space_mode = result;
                g_reactor_warning_active = 1;
                leave = 1;
              }
              else {
                cpputils_clear_screen(0);
                cpputils_show_picture("spc00a.pic",PICTURE_PALETTE | PICTURE_RESET_PALETTE | PICTURE_KEEP_SCREEN);
                screen_mark_dirty(WHOLE_SCREEN);
                units_control_audio("ENTERPRI.RAC",UNIT_AUDIO_AMBIENT,SPEAKER_SOUND,1,shiploop_get_sound_volume());
                g_space_redraw = 1;
              }
            }
            break;
          default:
            break;
        }
      }
    }
    if (list->items[i].type == PANEL_TOGGLE) {
      if (toggle_release_if_due(list->items[i].toggle)) {
        if (i == CONTROL_DELEGATE) {
          mech_toggle_tactical_delegate(g_space_env->toggles);
        }
      }
    }
  }
  return leave;
}

/** @brief Draws a centred line of text below the view.
 *  @note DOS VA 0x8337f, 114 bytes. */
void spcutil_draw_status_line(ListNode *text)

{
  if (text != 0x0) {
    screen_save_text_state();
    screen_select_font(FONT_BLUE);
    cpputils_fill_rect(GRID_MESSAGE,0);
    screen_draw_text(0,0x117,(const char *)text);
    screen_mark_dirty(GRID_MESSAGE);
    screen_restore_text_state();
  }
  return;
}

/** @brief Clears the panel in the middle of the tactical screen.
 *  @note DOS VA 0x833f1, 69 bytes. */
void spcutil_clear_panel(void)

{
  cpputils_fill_rect(MIDDLE_PANEL,0);
  screen_mark_dirty(MIDDLE_PANEL);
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


/** Gives a panel button its two pictures: numbers in the combat art file, released and pressed. */
#define SET_BUTTON_ART(button, up, down) \
  g_space_env->button.image = g_space_env->art[up]; \
  g_space_env->button.pressed_image = g_space_env->art[down]

/** Gives the tab of a panel its two pictures: numbers in the combat art file, chosen and not. */
#define SET_TAB_ART(n, lit, unlit) \
  g_space_env->tabs[n].lit_image = g_space_env->art[lit]; \
  g_space_env->tabs[n].unlit_image = g_space_env->art[unlit]; \
  g_space_env->tabs[n].panel = n

/** Gives a weapon light its three pictures, which follow each other in the combat art file, and the one it starts with. */
#define SET_LIGHT_ART(n, first, start) \
  g_space_env->animations[n].frames[0] = g_space_env->art[first]; \
  g_space_env->animations[n].frames[1] = g_space_env->art[first + 1]; \
  g_space_env->animations[n].frames[2] = g_space_env->art[first + 2]; \
  g_space_env->animations[n].frame = start

/** Binds the combat panel controls to their loaded art and initializes their default state.
 *  @note DOS VA 0x83436, 6304 bytes.
 */
bool spcutil_init_panels(void)
{
  CombatPanelInitFrame frame;

  frame.next_control = 0;
  g_space_env->toggles = g_space_panel_lights;
  g_space_env->buttons = g_space_panel_buttons;
  g_space_env->labels = g_scanner_row_table;
  g_space_env->gauges = g_space_panel_gauges;
  g_space_env->unused_art = 0;
  g_space_env->tabs = g_space_panel_tabs;
  g_space_env->pictures = g_space_panel_pictures;
  g_space_env->animations = g_space_panel_cyclers;
  g_space_env->sensors = g_space_panel_scanner;
  g_space_env->checkboxes = g_space_alert_panel;
  g_space_env->text_buttons = g_space_panel_tab_buttons;
  g_space_env->panels[SPACE_PAGE_PHASERS].count = SHIELDS_CONTROLS;
  g_space_env->panels[SPACE_PAGE_TORPEDOES].count = TORPEDOES_CONTROLS;
  g_space_env->panels[SPACE_PAGE_TARGET_SENSORS].count = TARGET_SENSORS_CONTROLS;
  g_space_env->panels[SPACE_PAGE_OVERVIEW].count = OVERVIEW_CONTROLS;
  g_space_env->panels[SPACE_PAGE_TACTICS].count = TACTICS_CONTROLS;
  g_space_env->panels[SPACE_PAGE_SHIP_SENSORS].count = SHIP_SENSORS_CONTROLS;
  for (frame.panel_index = 0; frame.panel_index < TACTICAL_PANELS; frame.panel_index++) {
    g_space_env->panels[frame.panel_index].items = (PanelItem *)mem_alloc(g_space_env->panels[frame.panel_index].count * sizeof(PanelItem),
                  "Screen","..\\space\\spcutil.cpp",0x3b3);
    if (g_space_env->panels[frame.panel_index].items == 0) {
      FATAL_ERROR("Out of memory!", "..\\space\\spcutil.cpp", 0x3b6);
    }
    for (frame.control_index = 0; frame.control_index < g_space_env->panels[frame.panel_index].count;
        frame.control_index++) {
      g_space_env->panels[frame.panel_index].items[frame.control_index].init();
    }
  }
  // Bind panel records to art already loaded in the combat resource table.
  SET_BUTTON_ART(buttons[BUTTON_BRIDGE], ART_BRIDGE, ART_BRIDGE_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_ENGINEERING], ART_ENGINEERING, ART_ENGINEERING_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_HAIL], ART_HAIL, ART_HAIL_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_SLIDERS_FULL], ART_ARROW_RIGHT, ART_ARROW_RIGHT_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_SLIDERS_ZERO], ART_ARROW_LEFT, ART_ARROW_LEFT_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_SPREAD_0], ART_SPREAD_0, ART_SPREAD_0 + 1);
  SET_BUTTON_ART(buttons[BUTTON_SPREAD_5], ART_SPREAD_5, ART_SPREAD_5 + 1);
  SET_BUTTON_ART(buttons[BUTTON_SPREAD_10], ART_SPREAD_10, ART_SPREAD_10 + 1);
  SET_BUTTON_ART(buttons[BUTTON_SPREAD_15], ART_SPREAD_15, ART_SPREAD_15 + 1);
  SET_BUTTON_ART(buttons[BUTTON_SPREAD_20], ART_SPREAD_20, ART_SPREAD_20 + 1);
  SET_BUTTON_ART(buttons[BUTTON_SPREAD_25], ART_SPREAD_25, ART_SPREAD_25 + 1);
  SET_BUTTON_ART(buttons[BUTTON_SPREAD_30], ART_SPREAD_30, ART_SPREAD_30 + 1);
  SET_BUTTON_ART(buttons[BUTTON_SPREAD_35], ART_SPREAD_35, ART_SPREAD_35 + 1);
  SET_BUTTON_ART(buttons[BUTTON_SPREAD_40], ART_SPREAD_40, ART_SPREAD_40 + 1);
  SET_BUTTON_ART(buttons[BUTTON_SPREAD_45], ART_SPREAD_45, ART_SPREAD_45 + 1);
  SET_BUTTON_ART(buttons[BUTTON_VIEW], ART_VIEW, ART_VIEW_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_PHASERS], ART_PHASERS, ART_PHASERS_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_TORPEDOES], ART_TORPEDOES, ART_TORPEDOES_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_BOTH], ART_BOTH, ART_BOTH_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_RAISE_SHIELDS], ART_RAISE_SHIELDS, ART_RAISE_SHIELDS_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_WEAPONS_LOCK], ART_WEAPONS_LOCK, ART_WEAPONS_LOCK_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_SELF_DESTRUCT], ART_SELF_DESTRUCT, ART_SELF_DESTRUCT_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_MENU_UP], ART_MENU_UP, ART_MENU_UP_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_MENU_DOWN], ART_MENU_DOWN, ART_MENU_DOWN_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_ENGAGE], ART_ENGAGE, ART_DISENGAGE);
  SET_BUTTON_ART(buttons[BUTTON_VIEW_FULL], ART_VIEW_FULL, ART_VIEW_SPLIT);
  SET_BUTTON_ART(buttons[BUTTON_GRID_ARROWS_IN], ART_GRID_ARROWS_IN, ART_GRID_ARROWS_IN_PRESSED);
  SET_BUTTON_ART(buttons[BUTTON_GRID_ARROWS_OUT], ART_GRID_ARROWS_OUT, ART_GRID_ARROWS_OUT_PRESSED);
  SET_BUTTON_ART(text_buttons[0], ART_ROW, ART_ROW_PRESSED);
  SET_BUTTON_ART(text_buttons[1], ART_ROW, ART_ROW_PRESSED);
  SET_BUTTON_ART(text_buttons[2], ART_ROW, ART_ROW_PRESSED);
  SET_BUTTON_ART(text_buttons[3], ART_ROW, ART_ROW_PRESSED);
  SET_BUTTON_ART(text_buttons[4], ART_ROW, ART_ROW_PRESSED);
  SET_BUTTON_ART(text_buttons[5], ART_ROW, ART_ROW_PRESSED);
  SET_BUTTON_ART(text_buttons[6], ART_ROW, ART_ROW_PRESSED);
  SET_TAB_ART(SPACE_PAGE_PHASERS, ART_TAB_PHASERS_LIT, ART_TAB_PHASERS);
  SET_TAB_ART(SPACE_PAGE_TORPEDOES, ART_TAB_TORPEDOES_LIT, ART_TAB_TORPEDOES);
  SET_TAB_ART(SPACE_PAGE_TARGET_SENSORS, ART_TAB_DAMAGE_LIT, ART_TAB_DAMAGE);
  SET_TAB_ART(SPACE_PAGE_OVERVIEW, ART_TAB_CONN_LIT, ART_TAB_CONN);
  SET_TAB_ART(SPACE_PAGE_TACTICS, ART_TAB_TACTICS_LIT, ART_TAB_TACTICS);
  SET_TAB_ART(SPACE_PAGE_SHIP_SENSORS, ART_TAB_SENSORS_LIT, ART_TAB_SENSORS);
  SET_LIGHT_ART(0, ART_PHASER_LIGHTS, 0);
  SET_LIGHT_ART(1, ART_PHASER_LIGHTS, 1);
  SET_LIGHT_ART(2, ART_PHASER_LIGHTS, 2);
  SET_LIGHT_ART(3, ART_PHASER_LIGHTS, 0);
  SET_LIGHT_ART(4, ART_PHASER_LIGHTS, 1);
  SET_LIGHT_ART(5, ART_PHASER_LIGHTS, 2);
  SET_LIGHT_ART(FORE_TORPEDO_LIGHT, ART_TORPEDO_LIGHTS, 0);
  SET_LIGHT_ART(AFT_TORPEDO_LIGHT, ART_TORPEDO_LIGHTS, 1);
  g_space_env->toggles[0].image = g_space_env->art[ART_DELEGATE];
  g_space_env->toggles[0].pressed_image = g_space_env->art[ART_DELEGATE_PRESSED];
  g_space_env->toggles[0].light = g_space_env->art[ART_OFF];
  g_space_env->toggles[0].pressed_light = g_space_env->art[ART_ON];
  g_space_env->gauges[0].image = 0;
  g_space_env->gauges[1].image = 0;
  g_space_env->gauges[2].image = 0;
  g_space_env->gauges[3].image = 0;
  g_space_env->gauges[4].image = 0;
  g_space_env->gauges[5].image = 0;
  g_space_env->gauges[FORE_TORPEDO_GAUGE].image = g_space_env->art[ART_TORPEDO_GAUGE];
  g_space_env->gauges[AFT_TORPEDO_GAUGE].image = g_space_env->art[ART_TORPEDO_GAUGE];
  g_space_env->pictures[PICTURE_SPREAD_PANEL].image = g_space_env->art[ART_SPREAD_PANEL];
  g_space_env->pictures[PICTURE_FORE_SALVO].image = g_space_env->art[ART_FORE_SALVO];
  g_space_env->pictures[PICTURE_AFT_SALVO].image = g_space_env->art[ART_AFT_SALVO];
  g_space_env->pictures[PICTURE_RANGE_PANEL].image = g_space_env->art[ART_RANGE_PANEL];
  g_space_env->pictures[PICTURE_DELEGATE_PANEL].image = g_space_env->art[ART_DELEGATE_PANEL];
  g_space_env->pictures[PICTURE_ALERT_STATUS].image = g_space_env->art[ART_ALERT_STATUS];
  g_space_env->pictures[PICTURE_MENU_SCROLL].image = g_space_env->art[ART_MENU_SCROLL];
  g_space_env->pictures[PICTURE_DESTRUCT_CLOCK].image = g_space_env->art[ART_DESTRUCT_CLOCK];
  g_space_env->pictures[PICTURE_DAMAGE_PANEL].image = g_space_env->art[ART_DAMAGE_PANEL];
  frame.text_storage = (char *)mem_alloc(TEXT_LABELS * LABEL_BYTES,"POOL","..\\space\\spcutil.cpp",0x467);
  for (frame.control_index = 0; frame.control_index < TEXT_LABELS; frame.control_index++) {
    g_space_env->labels[frame.control_index].text = &frame.text_storage[frame.control_index * LABEL_BYTES];
  }
  g_space_env->sensors[1].left_image = g_space_env->art[ART_ENTERPRISE_TOP];
  g_space_env->sensors[1].right_image = g_space_env->art[ART_ENTERPRISE_SIDE];
  if ((g_combat_state != 0x0) && (g_combat_state->player != 0)) {
    g_space_env->sensors[1].units[0] = g_combat_state->player;
  }
  else {
    g_space_env->sensors[1].units[0] = 0;
  }
  for (frame.control_index = 0; frame.control_index < TACTICAL_PANELS; frame.control_index++) {
    frame.next_control = 0;
    g_space_env->tabs[frame.control_index].lit = 0;
    screenio_add_buttons(&g_space_env->panels[frame.control_index],BUTTON_BRIDGE,BUTTON_ENGINEERING,&frame.next_control);
    screenio_add_tabs(&g_space_env->panels[frame.control_index],0,TACTICAL_PANELS - 1,&frame.next_control);
    screenio_add_animations(&g_space_env->panels[frame.control_index],0,WEAPON_LIGHTS - 1,&frame.next_control);
    screenio_add_button(&g_space_env->panels[frame.control_index],BUTTON_PHASERS,&frame.next_control);
    screenio_add_button(&g_space_env->panels[frame.control_index],BUTTON_TORPEDOES,&frame.next_control);
    screenio_add_button(&g_space_env->panels[frame.control_index],BUTTON_BOTH,&frame.next_control);
    screenio_add_button(&g_space_env->panels[frame.control_index],BUTTON_VIEW,&frame.next_control);
    screenio_add_button(&g_space_env->panels[frame.control_index],BUTTON_VIEW_FULL,&frame.next_control);
    screenio_add_live_texts(&g_space_env->panels[frame.control_index],0,COMMON_TEXTS - 1,&frame.next_control);
    screenio_add_buttons(&g_space_env->panels[frame.control_index],BUTTON_GRID_ARROWS_IN,BUTTON_GRID_ARROWS_OUT,&frame.next_control);
    screenio_add_button(&g_space_env->panels[frame.control_index],BUTTON_HAIL,&frame.next_control);
    g_space_env->panels[frame.control_index].items[CONTROL_NEXT_CAMERA].sound = g_space_env->sounds[SPACE_SOUND_BEEP];
    g_space_env->panels[frame.control_index].items[CONTROL_CLOSE].sound = g_space_env->sounds[SPACE_SOUND_SELECT];
    g_space_env->panels[frame.control_index].items[CONTROL_FIRE_PHASERS].sound = 0;
    g_space_env->panels[frame.control_index].items[CONTROL_FIRE_TORPEDO].sound = 0;
    g_space_env->panels[frame.control_index].items[CONTROL_GRID_ZOOM_IN].sound = g_space_env->sounds[SPACE_SOUND_BEEP];
    g_space_env->panels[frame.control_index].items[CONTROL_GRID_ZOOM_OUT].sound = g_space_env->sounds[SPACE_SOUND_BEEP];
  }
  // The first 29 controls are common to all six panels.
  frame.next_control = COMMON_CONTROLS;
  screenio_add_buttons(&g_space_env->panels[SPACE_PAGE_PHASERS],BUTTON_SLIDERS_FULL,BUTTON_SLIDERS_ZERO,&frame.next_control);
  screenio_add_gauges(&g_space_env->panels[SPACE_PAGE_PHASERS],0,PHASER_BANKS - 1,&frame.next_control);
  screenio_add_picture(&g_space_env->panels[SPACE_PAGE_PHASERS],PICTURE_DAMAGE_PANEL,&frame.next_control);
  screenio_add_texts(&g_space_env->panels[SPACE_PAGE_PHASERS],FIRST_PHASER_TEXT,LAST_PHASER_TEXT,&frame.next_control);
  g_space_env->gauges->init_percent(ENT_DORSAL_PHASERS);
  g_space_env->gauges[1].init_percent(ENT_VENTRAL_PHASERS);
  g_space_env->gauges[2].init_percent(ENT_FORE_PHASERS);
  g_space_env->gauges[3].init_percent(ENT_AFT_PHASERS);
  g_space_env->gauges[4].init_percent(ENT_PORT_PHASERS);
  g_space_env->gauges[5].init_percent(ENT_STARBOARD_PHASERS);
  frame.next_control = COMMON_CONTROLS;
  screenio_add_picture(&g_space_env->panels[SPACE_PAGE_TORPEDOES],PICTURE_SPREAD_PANEL,&frame.next_control);
  screenio_add_text(&g_space_env->panels[SPACE_PAGE_TORPEDOES],SPREAD_TEXT,&frame.next_control);
  screenio_add_picture(&g_space_env->panels[SPACE_PAGE_TORPEDOES],PICTURE_FORE_SALVO,&frame.next_control);
  screenio_add_picture(&g_space_env->panels[SPACE_PAGE_TORPEDOES],PICTURE_AFT_SALVO,&frame.next_control);
  screenio_add_buttons(&g_space_env->panels[SPACE_PAGE_TORPEDOES],BUTTON_SPREAD_0,BUTTON_SPREAD_45,&frame.next_control);
  screenio_add_gauges(&g_space_env->panels[SPACE_PAGE_TORPEDOES],FORE_TORPEDO_GAUGE,AFT_TORPEDO_GAUGE,&frame.next_control);
  g_space_env->gauges[FORE_TORPEDO_GAUGE].init_tenths(ENT_FORE_TORPEDO);
  g_space_env->gauges[AFT_TORPEDO_GAUGE].init_tenths(ENT_AFT_TORPEDO);
  screenio_link_ring(&g_space_env->panels[SPACE_PAGE_TORPEDOES],FIRST_SPREAD_BUTTON,LAST_SPREAD_BUTTON);
  frame.next_control = COMMON_CONTROLS;
  screenio_add_sensor(&g_space_env->panels[SPACE_PAGE_TARGET_SENSORS],1,&frame.next_control);
  screenio_add_picture(&g_space_env->panels[SPACE_PAGE_TARGET_SENSORS],PICTURE_RANGE_PANEL,&frame.next_control);
  screenio_add_live_texts(&g_space_env->panels[SPACE_PAGE_TARGET_SENSORS],FIRST_SENSOR_TEXT,FIRST_SENSOR_TEXT + 2,&frame.next_control);
  frame.next_control = COMMON_CONTROLS;
  screenio_add_picture(&g_space_env->panels[SPACE_PAGE_OVERVIEW],PICTURE_DELEGATE_PANEL,&frame.next_control);
  screenio_add_picture(&g_space_env->panels[SPACE_PAGE_OVERVIEW],PICTURE_ALERT_STATUS,&frame.next_control);
  screenio_add_button(&g_space_env->panels[SPACE_PAGE_OVERVIEW],BUTTON_RAISE_SHIELDS,&frame.next_control);
  screenio_add_button(&g_space_env->panels[SPACE_PAGE_OVERVIEW],BUTTON_WEAPONS_LOCK,&frame.next_control);
  screenio_add_button(&g_space_env->panels[SPACE_PAGE_OVERVIEW],BUTTON_SELF_DESTRUCT,&frame.next_control);
  screenio_add_toggle(&g_space_env->panels[SPACE_PAGE_OVERVIEW],0,&frame.next_control);
#if !defined(FIX_1995_BUGS)       /* control_index is 6 here, one too many: this changes a byte among the pictures */
  g_space_env->panels[frame.control_index].items[CONTROL_DELEGATE].enabled = g_space_env->delegate_on;
#endif
  screenio_add_checkboxes(&g_space_env->panels[SPACE_PAGE_OVERVIEW],0,ALERT_LEVELS - 1,&frame.next_control);
  screenio_add_picture(&g_space_env->panels[SPACE_PAGE_OVERVIEW],PICTURE_DESTRUCT_CLOCK,&frame.next_control);
  g_space_env->panels[SPACE_PAGE_OVERVIEW].items[CONTROL_SELF_DESTRUCT].sound = g_space_env->sounds[SPACE_SOUND_COMPUTER];
  screenio_link_ring(&g_space_env->panels[SPACE_PAGE_OVERVIEW],FIRST_ALERT_BOX,LAST_ALERT_BOX);
  frame.next_control = COMMON_CONTROLS;
  screenio_add_picture(&g_space_env->panels[SPACE_PAGE_TACTICS],PICTURE_MENU_SCROLL,&frame.next_control);
  screenio_add_text_buttons(&g_space_env->panels[SPACE_PAGE_TACTICS],0,MENU_ROWS - 1,&frame.next_control);
  screenio_add_buttons(&g_space_env->panels[SPACE_PAGE_TACTICS],BUTTON_MENU_UP,BUTTON_ENGAGE,&frame.next_control);
  frame.next_control = COMMON_CONTROLS;
  screenio_add_sensor(&g_space_env->panels[SPACE_PAGE_SHIP_SENSORS],0,&frame.next_control);
  screenio_add_picture(&g_space_env->panels[SPACE_PAGE_SHIP_SENSORS],PICTURE_RANGE_PANEL,&frame.next_control);
  screenio_add_live_texts(&g_space_env->panels[SPACE_PAGE_SHIP_SENSORS],FIRST_SENSOR_TEXT,FIRST_SENSOR_TEXT + 3,&frame.next_control);
  anim_register_callbacks();
  for (frame.control_index = 0; frame.control_index < ALERT_LEVELS; frame.control_index++) {
    frame.indicator = (unsigned char *)g_space_env->panels[SPACE_PAGE_OVERVIEW].items[frame.control_index + FIRST_ALERT_BOX].widget;
    *frame.indicator = 0;
  }
  return 1;
}


/** @brief Opens SPACE.MRG and makes the table of its pictures. */
void spcutil_load_bitmaps(void)
{
  uint i;
  int count;

  if (g_space_mrg != 0) {
    delete g_space_mrg;
    g_space_mrg = 0;
  }
  g_space_mrg = new ("..\\space\\spcutil.cpp",0x542) MrgFile("SPACE.MRG");
  count = g_space_mrg->count();
  g_space_env->art = (void **)mem_alloc(count * sizeof(void *),"BITMAPS","..\\space\\spcutil.cpp",0x546);
  if (g_space_env->art == 0) {
    FATAL_ERROR("Out of memory!", "..\\space\\spcutil.cpp", 0x549);
  }
  for (i = 0; i < count; i++) {
    g_space_env->art[i] = g_space_mrg->entry(i);
  }
}

/** @brief Frees SPACE.MRG and the table of its pictures.
 *  @note DOS VA 0x84e3d, 136 bytes. */
void spcutil_free_bitmaps(void)
{
  if (g_space_env->art != 0) {
    mem_free(g_space_env->art,"..\\space\\spcutil.cpp",0x556);
  }
  g_space_env->art = 0;
  if (g_space_mrg != 0) {
    delete g_space_mrg;
  }
  g_space_mrg = 0;
}

/** @brief Draws the tactical screen's background and sets up its 3D view. */
void spcutil_setup_screen(void)

{
  ClipRect clip;
  
  clip.left = 0;
  clip.top = 0;
  clip.right = SCREEN_WIDTH - 1;
  clip.bottom = SCREEN_HEIGHT - 1;
  screen_set_clip(&clip);
  dbgmenu_tools_memory_sanity_check();
  cpputils_show_picture("spc00a.pic",PICTURE_PALETTE);
  g_space_env->full_view = 1;
  SPACE_VIEW_SIDE();
  help_setup_viewport();
  screen_mark_dirty(WHOLE_SCREEN);
  screen_update_frame();
  mono_clear();
  srand(g_game_clock & 0xff);
  return;
}

/** @brief Returns the number of the ship whose tactical grid mark is under the pointer, or -1.
 *  @note DOS VA 0x84f9c, 187 bytes. */
int spcutil_ship_at_mouse(MouseState *mouse)
{
  int i;
  int x;
  int y;

  for (i = 0; i < g_combat_state->ship_count; i++) {
    x = g_combat_state->ships[i]->marker_x;
    y = g_combat_state->ships[i]->marker_y;
    if (x - 8 < mouse->x && mouse->x < x + 8 && y - 8 < mouse->y && mouse->y < y + 8) {
      return i;
    }
  }
  return -1;
}

/* ---- the globals that this module owns ---- */
/** The live texts of the tactical panels (the names are those of scanner.cpp and spcutil.cpp).  The last five of the 21 have no place. */
PanelLabel g_scanner_row_table[21] = {
    /* left, top, right, bottom; the text is set when the panels are made */
    {542, 307, 602, 316}, /*  0 the shield that faces the target */
    {542, 318, 602, 327}, /*  1 its power */
    {542, 329, 602, 338}, /*  2 ROW_MARK */
    {542, 340, 602, 349}, /*  3 ROW_HEADING */
    {542, 351, 602, 360}, /*  4 ROW_OWN_SPEED */
    {401, 337, 466, 347}, /*  5 ROW_RANGE */
    {401, 393, 466, 407}, /*  6 ROW_BEARING */
    {393, 449, 466, 465}, /*  7 ROW_SPEED: of the target */
    {130, 420, 383, 440}, /*  8 ROW_CLASS: of the target */
    {379, 396, 396, 416}, /*  9 SPREAD_TEXT */
    /* FIRST_PHASER_TEXT...: beside the slider of each phaser bank */
    {391, 310, 463, 330}, /* 10 ENT_DORSAL_PHASERS */
    {391, 334, 463, 357}, /* 11 ENT_VENTRAL_PHASERS */
    {391, 362, 463, 385}, /* 12 ENT_FORE_PHASERS */
    {391, 390, 463, 412}, /* 13 ENT_AFT_PHASERS */
    {391, 417, 463, 437}, /* 14 ENT_PORT_PHASERS */
    {391, 443, 463, 464}  /* 15 ENT_STARBOARD_PHASERS */
};
/** The boxes of the alert levels (AlertLevel), of which only one is on.  They are used, in spite of the name. */
PanelCheckbox g_space_alert_panel[5] = {
    /* on, pad, left, top, right, bottom, colour */
    {0, {0}, 286, 339, 320, 366, 196}, /* ALERT_LEVEL_0 */
    {0, {0}, 319, 339, 357, 366, 152}, /* ALERT_LEVEL_1 */
    {0, {0}, 356, 339, 394, 366, 200}, /* ALERT_LEVEL_2 */
    {0, {0}, 393, 339, 431, 366, 204}, /* ALERT_LEVEL_3 */
    {0, {0}, 430, 339, 464, 366, 166}  /* ALERT_SHIELDS_UP */
};
/** The two sensor views. */
PanelSensor g_space_panel_scanner[2] = {
    /* {the picture: left, top, right, bottom, width, height}, {the click area: the same} */
    {{144, 309, 326, 443, 182, 134}, {144, 309, 326, 443, 182, 134}}, /* SPACE_PAGE_SHIP_SENSORS */
    {{144, 309, 326, 443, 182, 134}, {144, 309, 326, 443, 182, 134}}  /* SPACE_PAGE_TARGET_SENSORS */
};
/** The lamps for the direction of the target and for the torpedo tubes (named in scanner.cpp). */
PanelAnimation g_space_panel_cyclers[8] = {
    /* the picture: left, top, right, bottom, width, height, {the click area: the same} */
    {316, 280, 336, 295,  20,  15, {316, 280, 336, 295,  20,  15}}, /* LAMP_ABOVE */
    {336, 280, 356, 295,  20,  15, {336, 280, 356, 295,  20,  15}}, /* LAMP_BELOW */
    {356, 280, 376, 295,  20,  15, {356, 280, 376, 295,  20,  15}}, /* LAMP_AHEAD */
    {376, 280, 396, 295,  20,  15, {376, 280, 396, 295,  20,  15}}, /* LAMP_ASTERN */
    {396, 280, 416, 295,  20,  15, {396, 280, 416, 295,  20,  15}}, /* LAMP_PORT */
    {416, 280, 436, 295,  20,  15, {416, 280, 436, 295,  20,  15}}, /* LAMP_STARBOARD */
    {519, 280, 579, 295,  60,  15, {519, 280, 579, 295,  60,  15}}, /* LAMP_FORE_TUBE */
    {579, 280, 639, 295,  60,  15, {579, 280, 639, 295,  60,  15}}  /* LAMP_AFT_TUBE */
};
/** The Delegate switch. */
PanelToggle g_space_panel_lights[1] = {
    {0, {0}, 0,
        358, 389, 446, 461,              /* the picture: left, top, right, bottom */
        368, 423, 454, 494,              /* the light: left, top, right, bottom */
        88, 72,                          /* width, height of the picture */
        {358, 389, 446, 461,  88,  72},  /* the click area: left, top, right, bottom, width, height */
        0, 0,                            /* image, pressed image: set when the pictures are loaded */
        41, 46,                          /* width, height of the light */
        39, 48}                          /* and of the pressed light */
};
/** The sliders of the phaser banks and the counts of the loaded torpedoes. */
Gauge g_space_panel_gauges[8] = {
    /* marker, value, drawn marker, drawn value, left, top, flags, unused */
    {50, 75, 0, 100, 153, 311, GAUGE_SEGMENTS, {1}},     /* ENT_DORSAL_PHASERS */
    {50, 75, 0, 100, 153, 338, GAUGE_SEGMENTS, {1}},     /* ENT_VENTRAL_PHASERS */
    {50, 75, 0, 100, 153, 365, GAUGE_SEGMENTS, {1}},     /* ENT_FORE_PHASERS */
    {50, 75, 0, 100, 153, 392, GAUGE_SEGMENTS, {1}},     /* ENT_AFT_PHASERS */
    {50, 75, 0, 100, 153, 419, GAUGE_SEGMENTS, {1}},     /* ENT_PORT_PHASERS */
    {50, 75, 0, 100, 153, 446, GAUGE_SEGMENTS, {1}},     /* ENT_STARBOARD_PHASERS */
    { 0,  0, 0,   0, 136, 352, GAUGE_WIDE,     {1, 18}}, /* FORE_TORPEDO_GAUGE */
    { 0,  0, 0,   0, 136, 411, GAUGE_WIDE,     {1, 18}}  /* AFT_TORPEDO_GAUGE */
};
/** The tabs of the tactical panels (SpacePage); spcutil_init_panels sets the panel. */
PanelLamp g_space_panel_tabs[6] = {
    /* lit, pad, lit image, unlit image, panel, {the picture: left, top, right, bottom, width, height}, {the click area: the same} */
    {0, {0}, 0, 0, 0, {  0, 297, 126, 325, 126,  28}, {  0, 297, 126, 325, 126,  28}}, /* SPACE_PAGE_PHASERS */
    {0, {0}, 0, 0, 0, {  0, 328, 120, 356, 120,  28}, {  0, 328, 120, 356, 120,  28}}, /* SPACE_PAGE_TORPEDOES */
    {0, {0}, 0, 0, 0, {  0, 359, 119, 387, 119,  28}, {  0, 359, 119, 387, 119,  28}}, /* SPACE_PAGE_TARGET_SENSORS */
    {0, {0}, 0, 0, 0, {  0, 390, 119, 418, 119,  28}, {  0, 390, 119, 418, 119,  28}}, /* SPACE_PAGE_OVERVIEW */
    {0, {0}, 0, 0, 0, {  0, 421, 119, 449, 119,  28}, {  0, 421, 119, 449, 119,  28}}, /* SPACE_PAGE_TACTICS */
    {0, {0}, 0, 0, 0, {  0, 452, 125, 479, 125,  27}, {  0, 452, 125, 479, 125,  27}}  /* SPACE_PAGE_SHIP_SENSORS */
};
/** The rows of the tactics menu. */
PanelTextButton g_space_panel_tab_buttons[7] = {
    /* locked, pressed, pad, time, {the picture: left, top, right, bottom, width, height}, {the click area: the same},
       image, pressed image, menu, item, selectable, text, left and top of the text */
    {1, 0, {0}, 0, {129, 310, 360, 332, 231,  22}, {129, 310, 360, 332, 231,  22}, 0, 0, 0, 0, 0, 0, 153, 315}, /* row 0 */
    {1, 0, {0}, 0, {129, 332, 360, 354, 231,  22}, {129, 332, 360, 354, 231,  22}, 0, 0, 0, 0, 0, 0, 153, 337}, /* row 1 */
    {1, 0, {0}, 0, {129, 354, 360, 376, 231,  22}, {129, 354, 360, 376, 231,  22}, 0, 0, 0, 0, 0, 0, 153, 359}, /* row 2 */
    {1, 0, {0}, 0, {129, 376, 360, 398, 231,  22}, {129, 376, 360, 398, 231,  22}, 0, 0, 0, 0, 0, 0, 153, 381}, /* row 3 */
    {1, 0, {0}, 0, {129, 398, 360, 420, 231,  22}, {129, 398, 360, 420, 231,  22}, 0, 0, 0, 0, 0, 0, 153, 403}, /* row 4 */
    {1, 0, {0}, 0, {129, 420, 360, 442, 231,  22}, {129, 420, 360, 442, 231,  22}, 0, 0, 0, 0, 0, 0, 153, 425}, /* row 5 */
    {1, 0, {0}, 0, {129, 442, 360, 464, 231,  22}, {129, 442, 360, 464, 231,  22}, 0, 0, 0, 0, 0, 0, 153, 447}  /* row 6 */
};
/** The buttons of the tactical panels (TacticalButton). */
PanelButton g_space_panel_buttons[28] = {
    /* locked, pressed, pad, time, {the picture: left, top, right, bottom, width, height}, {the click area: the same} */
    {0, 0, {0}, 0, {490, 390, 610, 423, 120,  33}, {490, 390, 610, 423, 120,  33}}, /* BUTTON_BRIDGE */
    {0, 0, {0}, 0, {490, 424, 610, 459, 120,  35}, {490, 424, 610, 459, 120,  35}}, /* BUTTON_ENGINEERING */
    {0, 0, {0}, 0, {276, 310, 294, 467,  18, 157}, {276, 310, 294, 467,  18, 157}}, /* BUTTON_SLIDERS_FULL */
    {0, 0, {0}, 0, {130, 310, 148, 467,  18, 157}, {130, 310, 148, 467,  18, 157}}, /* BUTTON_SLIDERS_ZERO */
    {1, 0, {0}, 0, {308, 339, 322, 367,  14,  28}, {308, 339, 322, 367,  14,  28}}, /* BUTTON_SPREAD_0 */
    {1, 0, {0}, 0, {324, 339, 338, 367,  14,  28}, {324, 339, 338, 367,  14,  28}}, /* BUTTON_SPREAD_5 */
    {1, 0, {0}, 0, {340, 339, 354, 367,  14,  28}, {340, 339, 354, 367,  14,  28}}, /* BUTTON_SPREAD_10 */
    {1, 0, {0}, 0, {356, 339, 370, 367,  14,  28}, {356, 339, 370, 367,  14,  28}}, /* BUTTON_SPREAD_15 */
    {1, 0, {0}, 0, {372, 339, 386, 367,  14,  28}, {372, 339, 386, 367,  14,  28}}, /* BUTTON_SPREAD_20 */
    {1, 0, {0}, 0, {388, 339, 402, 367,  14,  28}, {388, 339, 402, 367,  14,  28}}, /* BUTTON_SPREAD_25 */
    {1, 0, {0}, 0, {404, 339, 418, 367,  14,  28}, {404, 339, 418, 367,  14,  28}}, /* BUTTON_SPREAD_30 */
    {1, 0, {0}, 0, {420, 339, 434, 367,  14,  28}, {420, 339, 434, 367,  14,  28}}, /* BUTTON_SPREAD_35 */
    {1, 0, {0}, 0, {436, 339, 450, 367,  14,  28}, {436, 339, 450, 367,  14,  28}}, /* BUTTON_SPREAD_40 */
    {1, 0, {0}, 0, {452, 339, 466, 367,  14,  28}, {452, 339, 466, 367,  14,  28}}, /* BUTTON_SPREAD_45 */
    {0, 0, {0}, 0, {327,   0, 476,  18, 149,  18}, {327,   0, 476,  18, 149,  18}}, /* BUTTON_VIEW */
    {0, 0, {0}, 0, {316, 248, 436, 280, 120,  32}, {316, 248, 436, 280, 120,  32}}, /* BUTTON_PHASERS */
    {0, 0, {0}, 0, {519, 248, 639, 280, 120,  32}, {519, 248, 639, 280, 120,  32}}, /* BUTTON_TORPEDOES */
    {0, 0, {0}, 0, {436, 248, 520, 292,  84,  44}, {436, 248, 520, 292,  84,  44}}, /* BUTTON_BOTH */
    {1, 0, {0}, 0, {129, 307, 271, 334, 142,  27}, {129, 307, 271, 334, 142,  27}}, /* BUTTON_RAISE_SHIELDS */
    {1, 0, {0}, 0, {129, 341, 271, 366, 142,  25}, {129, 341, 271, 366, 142,  25}}, /* BUTTON_WEAPONS_LOCK */
    {1, 0, {0}, 0, {129, 375, 271, 402, 142,  27}, {129, 375, 271, 402, 142,  27}}, /* BUTTON_SELF_DESTRUCT */
    {0, 0, {0}, 0, {387, 318, 435, 341,  48,  23}, {387, 318, 435, 341,  48,  23}}, /* BUTTON_MENU_UP */
    {0, 0, {0}, 0, {387, 341, 435, 364,  48,  23}, {387, 341, 435, 364,  48,  23}}, /* BUTTON_MENU_DOWN */
    {1, 1, {0}, 0, {370, 437, 470, 465, 100,  28}, {370, 437, 470, 465, 100,  28}}, /* BUTTON_ENGAGE */
    {1, 0, {0}, 0, {479,   0, 639,  18, 160,  18}, {479,   0, 639,  18, 160,  18}}, /* BUTTON_VIEW_FULL */
    {0, 0, {0}, 0, {303,  21, 314, 131,  11, 110}, {303,  21, 314, 131,  11, 110}}, /* BUTTON_GRID_ARROWS_IN */
    {0, 0, {0}, 0, {303, 133, 314, 242,  11, 109}, {303, 133, 314, 242,  11, 109}}, /* BUTTON_GRID_ARROWS_OUT */
    {0, 0, {0}, 0, {490, 390, 610, 423, 120,  33}, {490, 390, 610, 423, 120,  33}}  /* BUTTON_HAIL */
};
/** The pictures on the tactical panels (TacticalPicture). */
PanelImage g_space_panel_pictures[10] = {
    /* left, top, right, bottom, width, height */
    {496, 309, 602, 362, 106,  53}, /* 0: not used */
    {304, 312, 470, 438, 166, 126}, /* PICTURE_SPREAD_PANEL */
    {131, 330, 297, 382, 166,  52}, /* PICTURE_FORE_SALVO */
    {131, 389, 297, 439, 166,  50}, /* PICTURE_AFT_SALVO */
    {387, 305, 471, 472,  84, 167}, /* PICTURE_RANGE_PANEL */
    {277, 374, 474, 472, 197,  98}, /* PICTURE_DELEGATE_PANEL */
    {277, 315, 473, 370, 196,  55}, /* PICTURE_ALERT_STATUS */
    {360, 310, 442, 372,  82,  62}, /* PICTURE_MENU_SCROLL */
    {129, 405, 271, 476, 142,  71}, /* PICTURE_DESTRUCT_CLOCK */
    {303, 308, 472, 466, 169, 158}  /* PICTURE_DAMAGE_PANEL */
};
int g_ui_mode = 7;
MouseState g_space_mouse;
int g_space_flags;
int g_reactor_warning_active;
MrgFile *g_space_mrg;
float g_frame_seconds;
char g_space_redraw;
int g_space_view_scale;
int g_space_last_tick;
int g_frame_ticks;
int g_space_page;
