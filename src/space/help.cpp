/** @file help.cpp */


#include "colors.h"
#include "fatal.h"
#include "minmax.h"
#include <stdio.h>
#include "codes.h"
#include "clock.h"
#include "keys.h"
#include "render_flags.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "ai.h"
#include "audio.h"
#include "config.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "fx.h"
#include "geoload.h"
#include "help.h"
#include "lib3d_api.h"
#include "lowlevel.h"
#include "newwins.h"
#include "scanner.h"
#include "shiploop.h"
#include "sounds.h"
#include "sttng.h"
#include "trace.h"
#include "units.h"
#include "util.h"
#include "string_casts.h"
#include "math3d.h"
#include "sprite.h"
#include "mouse_state.h"
#include "space_env.h"
#include "cues.h"
#include "space_view.h"
#define KEY_BINDINGS 0xf                /**< entries of g_help_bindings */
#define OPTIONS_MARK 0x41322314         /**< first and last in options.dat */
#define COMMAND_COUNT 16                /**< the commands that can be given a key */
#define KEY_COUNT 0x4a                  /**< the keys that can be chosen */
#define PREVIEW_STARS 80

/* Rectangles of the screen: left, top, right, bottom. */
#define KEY_LIST 0x55, 0x74, 0xff, 0x168   /**< the list of the keys, with its message line */
#define KEY_LIST_FOOT 0x57, 0x156, 0xff, 0x161   /**< the line under the list */
#define KEY_MESSAGE 0x57, 0x15a, 0xff, 0x163   /**< the message line */
#define DETAIL_STATUS 0x19a, 0x119, 0x21a, 0x137   /**< the detail level */
#define PREVIEW 0x18f, 0x80, 0x223, 0x10d   /**< the ship that shows the detail level */
extern "C" void *g_frame_buffer;  /**< DOS 0x10534c */
extern char *g_help_key_names[];  /**< DOS 0x16821c */
extern char *g_text_pitch_down[];  /**< DOS 0x168344 */

#pragma pack(1)
#pragma pack()

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */
extern SpcEnv *g_space_env;  /**< DOS 0x1896a4 */

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */

#include "bridge_sounds.h"
#include "combat_art.h"
#include "screen_size.h"
#define TUMBLE_SPEED 12288.0f            /**< angle units a second: 270 degrees */
#define LAST_CHEAT_NAME 7
#define SEVENTH_SHIP 6                   /**< the ship that has a joke of its own */
#define PREVIEW_LEFT 399                 /**< the flying ship beside the key list */
#define PREVIEW_TOP 128
#define PREVIEW_WIDTH 148
#define PREVIEW_HEIGHT 141
#define ARROW_LEFT 407                   /**< how far the arrows on the preview's edges wander */
#define ARROW_RIGHT 539
#define ARROW_TOP 136
#define ARROW_BOTTOM 261
/** The three upright lines of the key list. */
#define DRAW_KEY_LIST_LINES() \
  screen_draw_vline(KEY_LIST_LEFT,KEY_LIST_HIGH,COLOR_BLUE_2); \
  screen_draw_vline(KEY_LIST_RIGHT,KEY_LIST_HIGH,COLOR_BLUE_2); \
  screen_draw_vline(KEY_LIST_MIDDLE,KEY_LIST_HIGH,COLOR_BLUE_2)
#define KEY_LIST_LEFT 0x55
#define KEY_LIST_MIDDLE 0x78             /**< between the key and what it does */
#define KEY_LIST_RIGHT 0xff
#define KEY_LIST_TOP 0x74
#define KEY_LIST_BOTTOM 0x154
#define KEY_ROW_HEIGHT 14
#define KEY_ACTION_WIDTH 0x87
#define SWITCH_LEFT 0x116                /**< the three two-way switches */
#define SWITCH_MIDDLE 0x144
#define SWITCH_RIGHT 0x174

/* Places on the screen: left, top, right, bottom (or left, top). */
#define KEY_COLUMN 0x55, 0x74, 0x77, 0x154
#define PREVIEW_INSIDE 399, 0x80, 0x222, 0x10d
#define DETAIL_FIELD 0x19b, 0x12a, 0x219, 0x136
#define DETAIL_TEXT 0x1b6, 300
#define DETAIL_NOTES 0x193, 0x13c, 0x21d, 0x152  /**< what the detail level includes */
#define DETAIL_NOTES_AREA 0x193, 0x13c, 0x21d, 0x153
#define SHADING_NOTE 0x198, 0x13c
#define TEXTURE_NOTE 0x198, 0x148
#define MESSAGE_TEXT 0x57, 0x15a
#define STARS_SWITCH 0x82, 0x90                  /**< top and bottom */
#define SCALE_SWITCH 0xac, 0xba
#define MENU_SWITCH 0xd6, 0xe4
#define KEY_LIST_WIDE 0x55, 0xff
#define KEY_LIST_HIGH 0x74, 0x154
#define KEY_REPEAT_UNITS 0x14          /**< clock units before a held key counts again in the key list */


/** Cleared during space initialisation. [inf] (DOS 0x210e08) */
extern int g_space_view_scale;  /**< DOS 0x210e08 */

/** Flag required (with Combat +4 set) before the space menu is drawn. [inf] (DOS 0x167f91) */
extern byte g_space_menu_enabled;  /**< DOS 0x167f91 */


/** Byte flag set when the menu needs redrawing. [inf] (DOS 0x210d95) */
extern char g_tactic_unlocked;  /**< DOS 0x210d95 */

/** Cheat enable flag, copied from g_flight_cheat_menu_active state. [inf] (DOS 0x20fb70) */
extern int g_cheat_enabled;  /**< DOS 0x20fb70 */

/** Index of the cheat word being matched (-1 = none). [inf] (DOS 0x10332c) */
extern int g_cheat_match_index;  /**< DOS 0x10332c */

/** Base render flags for combat ship models (second model ORs 0x3b00). [inf] (DOS 0x211388) */
extern int g_combat_model_render_flags;  /**< DOS 0x211388 */

/** Flag block; byte +3 is the 'class 10 ship present' flag. [inf] (DOS 0x2113fd) */
extern signed char g_cheat_ship_letter;  /**< DOS 0x211400: first letter of the cheat's ship, 0 for none */

/** The palette entries of the 11 systems in the ship pictures: the last 11 colours of the palette (DOS 0x20f9c7). */
#define g_scanner_line_prev (*(char (*)[11 * 3])&g_palette[PALETTE_COLORS - 11])


/** Loaded WARNINGC sample played by the help/flight preview. [dec] (DOS 0x211498) */
extern AudioSample *g_warning_sample[];  /**< DOS 0x211498 */

/** Copy of g_bridge_sounds[SOUND_BUTTON] made by f1_help_screen. [inf] (DOS 0x21149c) */
extern AudioSample *g_help_saved_button_sound;  /**< DOS 0x21149c */

/** Copy of g_bridge_sounds[SOUND_CLICK] made by f1_help_screen. [inf] (DOS 0x2114a0) */
extern AudioSample *g_help_saved_click_sound;  /**< DOS 0x2114a0 */

/** The 16 key bindings. */
#define KEY_BINDING_BYTES (16 * sizeof(int))

/** Working copy of the key binding slots (16 dwords). [inf] (DOS 0x211404) */
extern int g_help_bindings[];  /**< DOS 0x211404 */

/** Default key binding slots (16 dwords). [inf] (DOS 0x1680f4) */
extern int g_help_bindings_default[];  /**< DOS 0x1680f4 */

/** Cleared by key_to_binding_slot. [inf] (DOS 0x2113e0) */
extern int g_binding_slot_pending;  /**< DOS 0x2113e0 */

/** Index of the ship shown in the flight preview. [inf] (DOS 0x211494) */
extern int g_help_ship_index;  /**< DOS 0x211494 */

/** Value read from that ship's record in the flight preview. [inf] (DOS 0x211490) */
extern int g_help_ship_value;  /**< DOS 0x211490 */

/** 0x40-byte backup of the key binding slots. [inf] (DOS 0x211444) */
extern int g_help_bindings_backup[];  /**< DOS 0x211444 */

/** Saved copy of g_space_view_scale. [inf] (DOS 0x211488) */
extern int g_help_view_scale;  /**< DOS 0x211488 */

/** Gouraud shading on (1) when g_stars_disabled is 0. [inf] (DOS 0x168384) */
extern int g_help_gouraud_on;  /**< DOS 0x168384 */

/** Non-zero when Gouraud shading is disabled. [inf] (DOS 0x210e48) */
extern int g_stars_disabled;  /**< DOS 0x210e48 */

/** Saved copy of g_combat_model_render_flags. [inf] (DOS 0x21148c) */
extern int g_help_saved_render_flags;  /**< DOS 0x21148c */

/** Saved copy of g_space_menu_enabled. [inf] (DOS 0x211484) */
extern int g_help_saved_menu_enabled;  /**< DOS 0x211484 */

/** Flag cleared by the help screens. [inf] (DOS 0x168388) */
extern int g_help_detail_level;  /**< DOS 0x168388 */

/** Game-clock deadline used by help_option_switches. [inf] (DOS 0x2113e4) */
extern int g_help_deadline;  /**< DOS 0x2113e4 */

/** Per-slot game-clock deadlines (dword array). [inf] (DOS 0x2113e8) */
extern int g_help_deadlines[];  /**< DOS 0x2113e8 */

/** Help flight-preview viewport enabled flag. [inf] (DOS 0x2114b8) */
extern "C" int g_screen_bpp;  /**< DOS 0x2114b8 */

/** Help viewport left. [inf] (DOS 0x2114bc) */
extern "C" int g_colour_mode;  /**< DOS 0x2114bc */

/** Help viewport width (0x280 = 640). [inf] (DOS 0x2114c0) */
extern "C" int g_screen_pitch;  /**< DOS 0x2114c0 */

/** Help viewport icon width (g_space_view.width). [inf] (DOS 0x2114c4) */
extern "C" int g_canvas_width;  /**< DOS 0x2114c4 */

/** Help viewport icon height (g_space_view.height). [inf] (DOS 0x2114c8) */
extern "C" int g_canvas_height;  /**< DOS 0x2114c8 */

/** Low dword of the double scale 1.0. [inf] (DOS 0x2114b0) */
extern "C" double g_screen_aspect;  /**< DOS 0x2114b0 */


/** Framebuffer address of the help viewport. [inf] (DOS 0x2114ac) */
extern "C" char *g_screen_pixels;  /**< DOS 0x2114ac */

extern "C" {
struct Object3D;
}

void help_run_flight_preview(void);

void f1_help_screen(void)

{
  byte saved_palette [768];
  int saved_clock;
  
  if (!!g_tactic_unlocked) {
    saved_clock = g_game_clock;
    screen_save_text_state();
    screen_select_font(FONT_SMALL);
    g_cheat_enabled = 0;
    memcpy(saved_palette,g_palette,sizeof(saved_palette));
    g_warning_sample[0] = sound_load_sample("WARNINGC.MAC",0,0);
    g_help_saved_button_sound = g_bridge_sounds[SOUND_BUTTON];
    g_help_saved_click_sound = g_bridge_sounds[SOUND_CLICK];
    screen_set_text_colors(COLOR_BLUE_5,COLOR_BLUE_1);
    help_draw_screen();
    memset(g_scanner_line_prev,0,sizeof(g_scanner_line_prev));
    cpputils_show_palette();
    units_control_audio(0,UNIT_AUDIO_STOP_ALL,SPEAKER_SOUND,0,shiploop_get_sound_volume());
    help_run_flight_preview();
    units_control_audio(0,UNIT_AUDIO_STOP_ALL,SPEAKER_SOUND,0,shiploop_get_sound_volume());
    help_restore_combat_view();
    screen_restore_text_state();
    sound_free_sample(g_warning_sample[0]);
    memcpy(g_palette,saved_palette,sizeof(saved_palette));
    g_game_clock = saved_clock;
  }
  return;
}

/** @brief Restores the default key bindings.
 *  @note Mac TrekGame.ppc: 0x146678.
 *  @note DOS VA 0x97f53, 66 bytes. */
void help_reset_bindings(void)

{
  int i;
  
  for (i = 0; i < COMMAND_COUNT; i++) {
    g_help_bindings[i] = g_help_bindings_default[i];
  }
  return;
}

/** @brief Finds the key-binding slot (0..15) assigned to key code key, or -1 if unbound.
 *  @note [asm] DOS VA 0x97f95, 87 bytes. */
int key_to_binding_slot(int key)
{
  for (g_binding_slot_pending = 0; g_binding_slot_pending < COMMAND_COUNT; ++g_binding_slot_pending) {
    if (g_help_bindings[g_binding_slot_pending] == key) {
      return g_binding_slot_pending;
    }
  }
  return -1;
}

/** @brief Looks up the display label string for a key command code in the binding table.
 *  @note [asm] Mac TrekGame.ppc: 0x146714; DOS VA 0x97fec, 86 bytes. */
char *help_key_label(int key)
{
  uint idx;

  for (idx = 0; idx < KEY_COUNT; idx++) {
    if (g_help_bindings_default[idx] == key) {
      return g_help_key_names[idx];
    }
  }
  return 0;
}

/** @brief Draws the options screen and prepares its 3D view. */
void help_draw_screen(void)
{
  uint i;
  Sprite *background;

  background = new ("..\\space\\help.cpp",0x214) Sprite("final.spr",0);
  background->place_at(0x140,0x1a2,0x29a);
  background->show_sprite();
  newwins_run_window_events(&g_main_window,RUN_ONCE);
  screen_mark_dirty(WHOLE_SCREEN);
  delete background;
  cpputils_fill_rect(KEY_COLUMN,COLOR_BLUE_0);
  for (i = 0; i < COMMAND_COUNT + 1; i++) {
    screen_draw_hline(i * KEY_ROW_HEIGHT + KEY_LIST_TOP,KEY_LIST_WIDE,COLOR_BLUE_2);
  }
  screen_draw_hline(KEY_LIST_TOP,KEY_LIST_WIDE,COLOR_BLUE_2);
  screen_draw_hline(KEY_LIST_BOTTOM,KEY_LIST_WIDE,COLOR_BLUE_2);
  cpputils_fill_rect(PREVIEW_INSIDE,0);
  help_draw_bindings();
  DRAW_KEY_LIST_LINES();
  g_space_view.left = PREVIEW_LEFT;
  g_space_view.top = PREVIEW_TOP;
  g_space_view.right = PREVIEW_LEFT + PREVIEW_WIDTH;
  g_space_view.bottom = PREVIEW_TOP + PREVIEW_HEIGHT;
  g_space_view.width = PREVIEW_WIDTH;
  g_space_view.height = PREVIEW_HEIGHT;
  g_space_view.pixel_offset = g_space_view.top * SCREEN_WIDTH + g_space_view.left;
  help_setup_viewport();
  camera_set_scale(g_space_view_scale);
  viewport_set(0,0,1.0f,1.0f,0.5f,0.5f,FIELD_OF_VIEW);  /* scale 1.0, center 0.5 as floats */
}

/** @brief Redraws all 16 key-binding rows and clears the help status message line.
 *  @note [asm] DOS VA 0x98288, 252 bytes. */
void help_draw_bindings(void)
{
  char *label;
  int idx;
  int key;

  for (idx = 0; idx < COMMAND_COUNT; idx++) {
    key = g_help_bindings[idx];
    label = help_key_label(key);
    if (label != 0) {
      help_draw_binding_row(idx, label, g_text_pitch_down[idx], 0);
    }
  }
  DRAW_KEY_LIST_LINES();
  screen_mark_dirty(0x55,0x74,0xff,0x154);
  cpputils_fill_rect(KEY_LIST_FOOT,0);
  screen_mark_dirty(KEY_LIST_FOOT);
}

/** Puts the preview ship at the origin and the camera in front of it, a little further than its radius. */
#define PLACE_PREVIEW_SHIP() \
  camera_position.z = 0; \
  camera_position.y = camera_position.z; \
  camera_position.x = camera_position.y; \
  vec_to_renderer(&model->pos, &camera_position); \
  object_set_angles(model, pitch, yaw, roll); \
  camera_position.x = model->pos.x; \
  camera_position.y = model->pos.y - g_combat_state->ships[g_help_ship_index]->radius * 1.2; \
  camera_position.z = model->pos.z; \
  camera_set_position(&camera_position); \
  camera_set_angles(0, 0, 0)

// The combat record holds the current ship count and an array of ship pointers.


/** @brief Runs the flight-help preview and accepts key-binding changes. */
void help_run_flight_preview(void)
{
  uint stars[80];
  MouseState mouse;
  Vec3f camera_position;
  int spawn_index;
  int next_flash_tick;
  CombatShip *preview_ship;
  char *binding_label;
  int last_mouse_y;
  int mouse_pause_tick;
  int selected_binding;
  uint row_y;
  int index;
  uint flash_active;
  Object3D *model;
  int last_mouse_x;
  int screen_scale;
  int next_key_tick;
  uint pitch;
  uint yaw;
  uint roll;
  int next_x_step_tick;
  int next_y_step_tick;
  int sprite_x;
  int sprite_y;
  int x_step;
  int y_step;
  int next_x_direction_tick;
  int column_x;
  int frame_ticks;
  int next_y_direction_tick;
  int previous_tick;
  float frame_fraction;
  byte *command;
  KeyState *key_event;
  signed char exit_requested;

  // Keep the scalar declaration order so Watcom reproduces the DOS frame layout.
  exit_requested = 0;
  binding_label = 0x0;
  spawn_index = 0;
  last_mouse_x = 0;
  last_mouse_y = 0;
  mouse_pause_tick = 0;
  selected_binding = 0;
  flash_active = 0;
  next_flash_tick = 0;
  screen_scale = 0;
  next_key_tick = 0;
  pitch = 0;
  yaw = 0;
  roll = 0;
  next_x_step_tick = 0;
  next_y_step_tick = 0;
  sprite_x = 0x1b7;
  sprite_y = 0xa8;
  x_step = 1;
  y_step = -1;
  next_x_direction_tick = 0;
  next_y_direction_tick = 0;
  frame_ticks = 0;
  previous_tick = 0;
  frame_fraction = 0.0;
  key_event = 0x0;
  g_help_ship_index = 0;
  preview_ship = g_combat_state->ships[g_help_ship_index];
  model = preview_ship->model;
  g_help_ship_value = g_combat_state->ships[g_help_ship_index]->model->lods->draw_flags;
  memcpy(g_help_bindings_backup,g_help_bindings,KEY_BINDING_BYTES);
  PLACE_PREVIEW_SHIP();
  for (index = 0; index < PREVIEW_STARS; index++) {
    stars[index] = (util_random_below(g_space_view.width) + PREVIEW_LEFT) * 0x10000 | util_random_below(g_space_view.height) + PREVIEW_TOP;
  }
  g_help_view_scale = g_space_view_scale;
  g_help_gouraud_on = g_stars_disabled == 0;
  g_help_saved_render_flags = g_combat_model_render_flags;
  g_help_saved_menu_enabled = g_space_menu_enabled;
  switch (g_help_ship_value) {
  case DETAIL_FLAGS_HIGH:
    g_help_detail_level = DETAIL_HIGH;
    screen_draw_string(DETAIL_TEXT, "High");
    break;
  case DETAIL_FLAGS_MEDIUM:
    g_help_detail_level = DETAIL_MEDIUM;
    screen_draw_string(DETAIL_TEXT, "Medium");
    break;
  case DETAIL_FLAGS_LOW:
    g_help_detail_level = DETAIL_LOW;
    screen_draw_string(DETAIL_TEXT, "Low");
    break;
  default:
    g_help_detail_level = DETAIL_HIGH;
    screen_draw_string(DETAIL_TEXT, "High");
    break;
  }

  help_draw_detail_status();
  screen_mark_dirty(DETAIL_STATUS);
  help_draw_switch(STARS_SWITCH,g_help_gouraud_on,"Off","On");
  help_draw_switch((int)0xac,(int)0xba,(int)g_help_view_scale,"1x","2x");
  help_draw_switch(MENU_SWITCH,g_help_saved_menu_enabled,"Off","On");
  previous_tick = g_game_clock;
  do {
    frame_ticks = previous_tick - g_game_clock;
    frame_ticks = MAX(frame_ticks, 1);
    frame_ticks = MIN(frame_ticks, SECONDS(1));
    frame_fraction = frame_ticks / SECONDS(1.0f);
    previous_tick = g_game_clock;
    cpputils_fill_rect(PREVIEW,0);
    screen_mark_dirty(PREVIEW);
    if (g_help_gouraud_on != 0) {
      for (index = 0; index < PREVIEW_STARS; index++) {
        column_x = (int)stars[index] >> 0x10;
        row_y = stars[index] & 0xffff;
        screen_put_pixel(column_x,row_y,COLOR_GREY_7);
      }
    }
    if (g_help_saved_menu_enabled != 0) {
      screen_draw_image_clipped(sprite_x,0x105,g_space_env->art[ART_EDGE_DOWN]);
      if (next_x_step_tick < g_game_clock) {
        next_x_step_tick = g_game_clock + util_random_below(SECOND_PART(4));
        sprite_x += x_step;
        sprite_x = MAX(sprite_x, ARROW_LEFT);
        sprite_x = MIN(sprite_x, ARROW_RIGHT);
      }
      screen_draw_image_clipped(0x21e,sprite_y,g_space_env->art[ART_EDGE_RIGHT]);
      if (next_y_step_tick < g_game_clock) {
        next_y_step_tick = g_game_clock + util_random_below(SECOND_PART(4));
        sprite_y += y_step;
        sprite_y = MAX(sprite_y, ARROW_TOP);
        sprite_y = MIN(sprite_y, ARROW_BOTTOM);
      }
      if (next_x_direction_tick < g_game_clock) {
        ((int)util_random_below(100) > 50) ? (x_step = -2) : (x_step = 2);
        next_x_direction_tick = g_game_clock + util_random_below(SECONDS(4));
      }
      if (next_y_direction_tick < g_game_clock) {
        ((int)util_random_below(100) > 50) ? (y_step = -2) : (y_step = 2);
        next_y_direction_tick = g_game_clock + util_random_below(SECONDS(4));
      }
    }
    lib3d_frame_begin();
    fx_apply_damage_textures(preview_ship);
    object_draw(model);
    fx_restore_textures(preview_ship);
    lib3d_present_double();
    mouse_poll(&mouse);
    if (((last_mouse_x - mouse.x) > 0 ? (last_mouse_x - mouse.x) : 0 - (last_mouse_x - mouse.x)) < 10 &&
        ((last_mouse_y - mouse.y) > 0 ? (last_mouse_y - mouse.y) : 0 - (last_mouse_y - mouse.y)) < 10) {
      if (mouse_pause_tick > g_game_clock) {
        mouse.active = 0;
        last_mouse_x = mouse.x;
        last_mouse_y = mouse.y;
      }
      else {
        if (SECONDS(15) < ((mouse_pause_tick - g_game_clock) > 0 ? (mouse_pause_tick - g_game_clock) : 0 - (mouse_pause_tick - g_game_clock))) {
          mouse_pause_tick = g_game_clock;
        }
      }
    }

    if (next_flash_tick) {
      if (next_flash_tick < g_game_clock) {
        ((flash_active == 1) ? (flash_active = 0) : (flash_active = 1));
        column_x = KEY_LIST_MIDDLE;
        row_y = (selected_binding * KEY_ROW_HEIGHT) + KEY_LIST_TOP;
        if (flash_active != 0) {
          screen_set_text_colors(COLOR_BLUE_1,COLOR_BLUE_4);
          cpputils_fill_rect(KEY_LIST_LEFT + 1, row_y + 1,column_x + -1,row_y + (KEY_ROW_HEIGHT - 1),COLOR_BLUE_4);
          screen_draw_string(KEY_LIST_LEFT + 5,row_y + 3,"????");
          screen_set_text_colors(COLOR_BLUE_0,COLOR_BLUE_6);
          screen_draw_string(column_x + 5,row_y + 3,g_text_pitch_down[selected_binding]) ;
        }
        else {
          cpputils_fill_rect(KEY_LIST_LEFT + 1, row_y + 1, column_x - 1, row_y + (KEY_ROW_HEIGHT - 1), COLOR_BLUE_4);
          cpputils_fill_rect(column_x + 1,row_y + 1,column_x + KEY_ACTION_WIDTH,row_y + (KEY_ROW_HEIGHT - 1),COLOR_BLUE_6);
        }
        screen_mark_dirty(KEY_LIST_LEFT,row_y,KEY_LIST_RIGHT,row_y + KEY_ROW_HEIGHT);
        next_flash_tick = g_game_clock + SECOND_PART(4);
      }
    }
    if (mouse.active) {
      if (mouse.x > 0x55 && mouse.x < 0xff &&
          mouse.y > KEY_LIST_TOP && mouse.y < KEY_LIST_BOTTOM) {
        selected_binding = mouse.y - KEY_LIST_TOP;
        selected_binding /= KEY_ROW_HEIGHT;
        help_play_sound(1);
        help_draw_bindings();
        if (selected_binding < 0 || COMMAND_COUNT < selected_binding) {
          next_flash_tick = 0;
        }
        else {
          binding_label = help_key_label(g_help_bindings[selected_binding]);
          if (binding_label != 0x0) {
            help_draw_binding_row(selected_binding,binding_label,g_text_pitch_down[selected_binding],1);
          }
        }
        DRAW_KEY_LIST_LINES();
        next_flash_tick = g_game_clock;
      }
      else {
        next_flash_tick = 0;
        if (flash_active != 0) {
          help_draw_bindings();
        }
      }
      help_option_switches(&mouse);
      exit_requested = help_bottom_buttons(&mouse);
    }
    key_event = key_read_struct();
    command = (byte *)(intptr)key_to_command_code(key_event);
    uint command_modifiers;

    command_modifiers = (intptr)command >> 0x10 & 0xff00;
    if (command != 0 && next_flash_tick != 0) {
      int binding_conflict;

      binding_conflict = 1;
      for (index = 0; index < (uint)KEY_COUNT; index++) {
        if (command == (byte *)KEY_F1) {
          help_play_sound(0);
          screen_set_text_colors(COLOR_RED_7,0);
          cpputils_fill_rect(KEY_MESSAGE,0);
          screen_draw_string(MESSAGE_TEXT,"ERROR: F1 cannot be reassigned.");
          screen_mark_dirty(KEY_LIST);
          break;
        }
        if (command == (byte *)KEY_ESC) {
          help_play_sound(0);
          screen_set_text_colors(COLOR_RED_7,0);
          cpputils_fill_rect(KEY_MESSAGE,0);
          screen_draw_string(MESSAGE_TEXT,"ERROR: ESC cannot be reassigned.");
          screen_mark_dirty(KEY_LIST);
          break;
        }
        if ((intptr)command == g_help_bindings_default[index]) {
          g_help_bindings[selected_binding] = (int)(intptr)command;
          help_draw_bindings();
          DRAW_KEY_LIST_LINES();
          binding_conflict = 0;
          next_flash_tick = 0;
          break;
        }
      }
    }
    else {
      if (next_key_tick < g_game_clock) {
        int redraw_selection;

        redraw_selection = 0;
        switch ((uint)(intptr)command) {
        case KEY_UP:
          selected_binding--;
          next_key_tick = g_game_clock + KEY_REPEAT_UNITS;
          if (selected_binding < 0) {
            selected_binding = KEY_BINDINGS;
          }
          redraw_selection = 1;
          break;
        case KEY_TAB:
          roll = 0;
          yaw = roll;
          pitch = yaw;
          ++g_help_ship_index;
          if (g_help_ship_index >= g_combat_state->ship_count) {
            g_help_ship_index = 0;
          }
          preview_ship = g_combat_state->ships[g_help_ship_index];
          model = preview_ship->model;
          model->lods->draw_flags = g_help_saved_render_flags;
          if (CLOAK_FULL / 2 <= g_combat_state->ships[g_help_ship_index]->cloak_level) {
            Material *mesh_part;

            mesh_part = 0;
            mesh_part = model->lods->model->materials;
            for (index = 0;
                index < g_combat_state->ships[g_help_ship_index]->material_count;
                index++) {
              if (mesh_part != 0) {
                mesh_part->colour = CLOAK_FULL / 2;
              }
              mesh_part++;
            }
          }
          PLACE_PREVIEW_SHIP();
          // Selecting another ship also advances to the next binding.
        case KEY_DOWN:
          next_key_tick = g_game_clock + KEY_REPEAT_UNITS;
          selected_binding++;
          if (selected_binding >= COMMAND_COUNT) {
            selected_binding = 0;
          }
          redraw_selection = 1;
          break;
        case KEY_ENTER:
          next_key_tick = g_game_clock + KEY_REPEAT_UNITS;
          next_flash_tick = g_game_clock;
          break;
        case KEY_ESC:
          exit_requested = '\x01';
          memcpy(g_help_bindings, g_help_bindings_backup, KEY_BINDING_BYTES);
          for (index = 0; index < g_combat_state->ship_count; index++) {
            g_combat_state->ships[index]->model->lods->draw_flags = g_help_ship_value;
          }
          break;
        default:
          break;
        }
        if (redraw_selection != 0) {
          help_play_sound(1);
          help_draw_bindings();
          binding_label = help_key_label(g_help_bindings[selected_binding]);
          if (binding_label != 0x0) {
            help_draw_binding_row(selected_binding,binding_label,g_text_pitch_down[selected_binding],1);
          }
          DRAW_KEY_LIST_LINES();
        }
      }
    }
    pitch += (int)(frame_fraction * TUMBLE_SPEED);
    yaw += (int)(frame_fraction * TUMBLE_SPEED);
    roll += (int)(frame_fraction * TUMBLE_SPEED);
    pitch &= ANGLE_MASK;
    yaw &= ANGLE_MASK;
    roll &= ANGLE_MASK;
    object_set_angles(model, pitch, yaw, roll);
    if (screen_scale >= 2) {
      screen_double();
    }
    screen_update_frame();
    audio_update();
    if (g_cheat_enabled != 0 && g_cheat_match_index != -1)
    if (g_cheat_ship_letter == 0 && g_difficulty == DIFFICULTY_NORMAL) {
      Vec3f spawn_position;

      spawn_position.x = (int)util_random_below(5000);
      spawn_position.y = (int)util_random_below(5000);
      spawn_position.z = (int)util_random_below(5000);
      if (g_cheat_match_index >= 0 && g_cheat_match_index <= LAST_CHEAT_NAME) {
        g_cheat_ship_letter = g_cheat_match_index + 'B';
      }
      else {
        g_cheat_ship_letter = 0;
      }
      spawn_index = g_combat_state->ship_count++;
      g_combat_state->ships[spawn_index] = geoload_create_combat_ship(SHIP_BX,SHIP_HAS_TACTICS | SHIP_HAS_DEBRIS_MODELS,"BX.BIN",spawn_index);
      if (spawn_index == 0) {
        scanner_add_message(spawn_index,"Hey, Mike Rhing. How\'s Florida?");
      }
      if (spawn_index == SEVENTH_SHIP) {
        scanner_add_message(spawn_index,"Every picture tells a lie.");
        scanner_add_message(spawn_index,"Polygonal problems attributed to Steve Speer.");
      }
      geoload_place_ship(g_combat_state->ships[spawn_index],&spawn_position);
    }
  } while (!exit_requested);
}

/** @brief Draws one key-binding row in normal or highlighted style.
 *  @note [asm] DOS VA 0x99555, 404 bytes. */
void help_draw_binding_row(int row,char *key_text,char *action_text,unsigned char highlighted)
{
  int col_x;
  int row_y;

  row_y = row * KEY_ROW_HEIGHT + KEY_LIST_TOP;
  col_x = KEY_LIST_MIDDLE;
  if (highlighted) {
    cpputils_fill_rect(KEY_LIST_LEFT, row_y, col_x - 1, row_y + KEY_ROW_HEIGHT, COLOR_BLUE_4);
    cpputils_fill_rect(col_x, row_y, col_x + KEY_ACTION_WIDTH, row_y + KEY_ROW_HEIGHT, COLOR_BLUE_6);
    screen_set_text_colors(COLOR_BLUE_1, COLOR_BLUE_4);
    screen_draw_string(KEY_LIST_LEFT + 5, row_y + 3, key_text);
    screen_set_text_colors(COLOR_BLUE_0, COLOR_BLUE_6);
    screen_draw_string(col_x + 5, row_y + 3, action_text);
  }
  else {
    cpputils_fill_rect(KEY_LIST_LEFT, row_y, col_x - 1, row_y + KEY_ROW_HEIGHT, COLOR_BLUE_0);
    cpputils_fill_rect(col_x, row_y, col_x + KEY_ACTION_WIDTH, row_y + KEY_ROW_HEIGHT, COLOR_BLUE_1);
    screen_set_text_colors(COLOR_BLUE_4, COLOR_BLUE_0);
    screen_draw_string(KEY_LIST_LEFT + 5, row_y + 3, key_text);
    screen_set_text_colors(COLOR_BLUE_5, COLOR_BLUE_1);
    screen_draw_string(col_x + 5, row_y + 3, action_text);
  }
  screen_draw_hline(row_y, KEY_LIST_WIDE, COLOR_BLUE_2);
  screen_draw_hline(row_y + KEY_ROW_HEIGHT, KEY_LIST_WIDE, COLOR_BLUE_2);
}

/** @brief Restores the 3D view of the tactical screen, small or full, and redraws it. */
void help_restore_combat_view(void)

{
  if (g_space_env->full_view != (signed char)'\0') {
    SPACE_VIEW_SIDE();
    help_setup_viewport();
    camera_set_scale(g_space_view_scale);
    viewport_set(0,0,1.0f,1.0f,0.5f,0.5f,FIELD_OF_VIEW);
  }
  else {
    SPACE_VIEW_FULL();
    help_setup_viewport();
    camera_set_scale(g_space_view_scale);
    viewport_set(0,0,1.0f,1.0f,0.5f,0.5f,FIELD_OF_VIEW);
  }
  ai_restore_combat_screen();
  return;
}

/** @brief Handles clicks on the default, cancel and accept buttons of the options screen.
 *  @note Mac TrekGame.ppc: 0x14812c.
 *  @note DOS VA 0x9980f, 583 bytes. */
bool help_bottom_buttons(MouseState *mouse)
{
  int i;

  if (mouse->y < 0x166 || mouse->y > 0x18a) {
    return 0;
  }
  if (mouse->x > 0x56 && mouse->x < 0xce) {
    for (i = 0; i < g_combat_state->ship_count; i++) {
      g_combat_state->ships[i]->model->lods->draw_flags = 0;
    }
    for (i = 0; i < COMMAND_COUNT; i++) {
      g_help_bindings[i] = g_help_bindings_default[i];
    }
    g_space_view_scale = 0;
    g_stars_disabled = 0;
    g_combat_model_render_flags = 0;
    g_space_menu_enabled = 1;
    help_play_sound(2);
    help_save_options();
    return 1;
  }
  if (mouse->x > 0x103 && mouse->x < 0x17b) {
    memcpy(g_help_bindings,g_help_bindings_backup,KEY_BINDING_BYTES);
    for (i = 0; i < g_combat_state->ship_count; i++) {
      g_combat_state->ships[i]->model->lods->draw_flags = g_help_ship_value;
    }
    help_play_sound(2);
    return 1;
  }
  if (mouse->x > 0x1b3 && mouse->x < 0x22a) {
    if (help_find_duplicates()) {
      return 0;
    }
    for (i = 0; i < g_combat_state->ship_count; i++) {
      g_combat_state->ships[i]->model->lods->draw_flags = g_help_saved_render_flags;
    }
    g_space_view_scale = g_help_view_scale;
    g_stars_disabled = g_help_gouraud_on == 0;
    g_combat_model_render_flags = g_help_saved_render_flags;
    g_space_menu_enabled = g_help_saved_menu_enabled;
    help_play_sound(2);
    help_save_options();
    return 1;
  }
  return 0;
}

/** @brief Checks the 16 key bindings for duplicates, highlighting any conflicting pair.
 *  @note [asm] DOS VA 0x99a56, 221 bytes. */
bool help_find_duplicates(void)
{
  int i;
  int j;
  int dup;

  dup = -1;
  for (i = 0; i < KEY_BINDINGS; i++) {
    for (j = i + 1; j < COMMAND_COUNT; j++) {
      if (g_help_bindings[j] == g_help_bindings[i]) {
        dup = j;
        break;
      }
    }
    if (dup != -1) break;
  }
  if (dup != -1) {
    help_play_sound(0);
    help_mark_duplicate(i);
    help_mark_duplicate(j);
    screen_set_text_colors(COLOR_RED_7, 0);
    screen_draw_string(MESSAGE_TEXT, "ERROR: Duplicates not allowed.");
    screen_mark_dirty(KEY_LIST);
    return 1;
  }
  return 0;
}

/** @brief Highlights a key-binding row in error colors to flag a duplicate binding.
 *  @note [asm] DOS VA 0x99b33, 228 bytes. */
void help_mark_duplicate(int row)
{
  char *label;
  int col_x;
  int row_y;
  int key;

  key = g_help_bindings[row];
  label = help_key_label(key);
  row_y = row * KEY_ROW_HEIGHT + KEY_LIST_TOP;
  col_x = KEY_LIST_MIDDLE;
  cpputils_fill_rect(KEY_LIST_LEFT + 1, row_y + 1, col_x - 1, row_y + (KEY_ROW_HEIGHT - 1), COLOR_RED_2);
  cpputils_fill_rect(col_x + 1, row_y + 1, col_x + KEY_ACTION_WIDTH, row_y + (KEY_ROW_HEIGHT - 1), COLOR_RED_7);
  screen_set_text_colors(COLOR_RED_4, COLOR_RED_2);
  screen_draw_string(KEY_LIST_LEFT + 5, row_y + 3, label);
  screen_set_text_colors(COLOR_RED_2, COLOR_RED_7);
  screen_draw_string(col_x + 5, row_y + 3, g_text_pitch_down[row]);
}

/** @brief Handles clicks on the shading, resolution, menu and detail switches of the options screen. */
void help_option_switches(MouseState *mouse)
{
  int *render_flags;
  int on;

  if (CLOCK_DISTANCE(g_help_deadline) > SECONDS(15)) {
    g_help_deadline = g_game_clock;
  }
  on = 0;
  if (mouse->x > SWITCH_LEFT && mouse->x < SWITCH_RIGHT) {
    if (mouse->x > SWITCH_MIDDLE) {
      on = 1;
    }
    if (mouse->y > 0x82 && mouse->y < 0x90) {
      g_help_gouraud_on = on;
      help_play_sound(1);
      help_draw_switch(STARS_SWITCH,on,"Off","On");
      if (g_help_gouraud_on != 0) {
        sound_cue_play(CUE_STARS_ON,0);
      }
      else {
        sound_cue_play(CUE_STARS_OFF,0);
      }
    }
    if (mouse->y > 0xac && (int)mouse->y < 0xba) {
      g_help_view_scale = on;
      help_play_sound(1);
      camera_set_scale(g_help_view_scale);
      help_draw_switch(SCALE_SWITCH,on,"1x","2x");
    }
    if (mouse->y > 0xd6 && mouse->y < 0xe4) {
      g_help_saved_menu_enabled = on;
      help_play_sound(1);
      help_draw_switch(MENU_SWITCH,on,"Off","On");
    }
  }
  else if (mouse->x > 0x19a && mouse->x < 0x21a && mouse->y > 0x119 && mouse->y < 0x137) {
    if (g_help_deadline <= g_game_clock) {
      help_play_sound(1);
      render_flags = &g_combat_state->ships[g_help_ship_index]->model->lods->draw_flags;
      g_help_deadline = g_game_clock + SECOND_PART(4);
      g_help_detail_level++;
      if (g_help_detail_level > DETAIL_LOW) {
        g_help_detail_level = DETAIL_HIGH;
      }
      cpputils_fill_rect(DETAIL_FIELD,COLOR_BLUE_1);
      screen_set_text_colors(COLOR_BLUE_5,COLOR_BLUE_1);
      switch (g_help_detail_level) {
        case DETAIL_HIGH:
          screen_draw_string(DETAIL_TEXT,"High");
          g_help_saved_render_flags = DETAIL_FLAGS_HIGH;
          *render_flags = g_help_saved_render_flags;
          break;
        case DETAIL_MEDIUM:
          screen_draw_string(DETAIL_TEXT,"Medium");
          g_help_saved_render_flags = DETAIL_FLAGS_MEDIUM;
          *render_flags = g_help_saved_render_flags;
          break;
        case DETAIL_LOW:
          screen_draw_string(DETAIL_TEXT,"Low");
          g_help_saved_render_flags = DETAIL_FLAGS_LOW;
          *render_flags = g_help_saved_render_flags;
          break;
      }
      screen_mark_dirty(DETAIL_STATUS);
      help_draw_detail_status();
    }
  }
}

/** @brief Draws a two-way switch with its chosen side lit. */
void help_draw_switch(int top,int bottom,int right_chosen,char *left_text,char *right_text)

{
  cpputils_fill_rect(SWITCH_LEFT + 1,top + 1,SWITCH_RIGHT - 1,bottom + -1,COLOR_BLUE_0);
  if (right_chosen != 0) {
    cpputils_fill_rect(SWITCH_MIDDLE + 1,top + 1,SWITCH_RIGHT - 1,bottom + -1,COLOR_BLUE_1);
    screen_set_text_colors(COLOR_BLUE_4,COLOR_BLUE_0);
    screen_draw_string(SWITCH_LEFT + 8,top + 3,left_text);
    screen_set_text_colors(COLOR_BLUE_5,COLOR_BLUE_1);
    screen_draw_string(SWITCH_MIDDLE + 8,top + 3,right_text);
  }
  else {
    cpputils_fill_rect(SWITCH_LEFT + 1,top + 1,SWITCH_MIDDLE - 1,bottom + -1,COLOR_BLUE_1);
    screen_set_text_colors(COLOR_BLUE_4,COLOR_BLUE_0);
    screen_draw_string(SWITCH_MIDDLE + 8,top + 3,right_text);
    screen_set_text_colors(COLOR_BLUE_5,COLOR_BLUE_1);
    screen_draw_string(SWITCH_LEFT + 8,top + 3,left_text);
  }
  screen_draw_vline(SWITCH_MIDDLE,top,bottom,COLOR_BLUE_2);
  screen_mark_dirty(SWITCH_LEFT,top,SWITCH_RIGHT,bottom);
  return;
}

/** @brief Displays the Gouraud shading and texture mapping status for the current detail preset.
 *  @note [asm] DOS VA 0x9a0cc, 295 bytes. */
void help_draw_detail_status(void)
{
  screen_set_text_colors(COLOR_BLUE_4,0);
  cpputils_fill_rect(DETAIL_NOTES,COLOR_BLUE_0);
  switch (g_help_detail_level) {
  case DETAIL_HIGH:
    screen_draw_string(SHADING_NOTE,"Gouraud Shading On");
    screen_draw_string(TEXTURE_NOTE,"Texture Mapping On");
    break;
  case DETAIL_MEDIUM:
    screen_draw_string(SHADING_NOTE,"Gouraud Shading On");
    screen_draw_string(TEXTURE_NOTE,"Texture Mapping Off");
    break;
  case DETAIL_LOW:
    screen_draw_string(SHADING_NOTE,"Gouraud Shading Off");
    screen_draw_string(TEXTURE_NOTE,"Texture Mapping Off");
    break;
  }
  screen_mark_dirty(DETAIL_NOTES_AREA);
}

/** @brief Plays a debounced help-screen UI sound cue by slot index.
 *  @note [asm] DOS VA 0x9a1f3, 132 bytes. */
void help_play_sound(int sound)
{
  if (g_help_deadlines[sound] < g_game_clock) {
    units_control_audio((char *)g_warning_sample[sound],UNIT_AUDIO_SAMPLE,SPEAKER_SOUND,0,shiploop_get_sound_volume());
    g_help_deadlines[sound] = g_game_clock + SECOND_PART(4);
  }
  else if (g_help_deadlines[sound] - g_game_clock > SECOND_PART(4)) {
    g_help_deadlines[sound] = 0;
  }
}

/** @brief Writes options.dat. */
void help_save_options(void)

{
  char file_name [256];
  FILE *file;
  int marker;
  
  marker = OPTIONS_MARK;
  sprintf(file_name,"%ssavegame\\options.dat",&g_install_path);
  file = fopen(file_name,"wb");
  if (file != 0) {
    record_write(&marker,sizeof(marker),1,file);
    record_write(&g_help_view_scale,sizeof(g_help_view_scale),1,file);
    record_write(&g_help_gouraud_on,sizeof(g_help_gouraud_on),1,file);
    record_write(&g_help_saved_render_flags,sizeof(g_help_saved_render_flags),1,file);
    record_write(&g_help_saved_menu_enabled,sizeof(g_help_saved_menu_enabled),1,file);
    record_write(g_help_bindings,sizeof(g_help_bindings[0]),COMMAND_COUNT,file);
    record_write(&marker,sizeof(marker),1,file);
    fclose(file);
  }
  else {
    mono_print("Could not save to %s\n",file_name);
  }
  return;
}

/** @brief Loads options.dat and applies it. */
void help_load_options(void)

{
  char message [256];
  char file_name [256];
  int i;
  int marker;
  int failed;
  FILE *file;

  failed = 0;
  sprintf(file_name,"%ssavegame\\options.dat",&g_install_path);
  file = fopen(file_name,"rb");
  if (file != 0) {
    record_read(&marker,sizeof(marker),1,file);
    if (marker != OPTIONS_MARK) {
      failed = 1;
    }
    else {
      record_read(&g_help_view_scale,sizeof(g_help_view_scale),1,file);
      record_read(&g_help_gouraud_on,sizeof(g_help_gouraud_on),1,file);
      record_read(&g_help_saved_render_flags,sizeof(g_help_saved_render_flags),1,file);
      record_read(&g_help_saved_menu_enabled,sizeof(g_help_saved_menu_enabled),1,file);
      record_read(g_help_bindings,sizeof(g_help_bindings[0]),COMMAND_COUNT,file);
      record_read(&marker,sizeof(marker),1,file);
      if (marker != OPTIONS_MARK) {
        failed = 1;
      }
    }
    fclose(file);
  }
  if (failed != 0) {
    sprintf(message,"%s is unreadable.  Please delete it before retrying.",file_name);
    FATAL_ERROR(message, "..\\space\\help.cpp", 0x6d7);
  }
  g_space_view_scale = g_help_view_scale;
  g_stars_disabled = g_help_gouraud_on == 0;
  g_combat_model_render_flags = g_help_saved_render_flags;
  for (i = 0; i < g_combat_state->ship_count; i++) {
    g_combat_state->ships[i]->model->lods->draw_flags = g_help_saved_render_flags;
  }
  return;
}

/** @brief Formats a message with one string. */
void help_format_string(char *out,char *format,char *text)

{
  sprintf(out,format,text);
  return;
}

/** @brief Formats a message with one float. */
void help_format_float(char *out,char *format,float value)

{
  sprintf(out,format,value);
  return;
}

/** @brief Formats a message with one integer. */
void help_format_int(char *out,char *format,int value)

{
  sprintf(out,format,value);
  return;
}

/** @brief Shuts the renderer and the display down and ends the program with code 1. */
void help_fatal_exit(void)

{
  lib3d_shutdown();
  mouse_reset();
  display_shutdown();
  timer_remove();
  exit(1);
  return;
}

/** @brief Configures the 3D renderer viewport dimensions and framebuffer pointer.
 *  @note [asm] DOS VA 0x9a6cf, 117 bytes. */
void help_setup_viewport(void)
{
  g_screen_bpp = 1;
  g_colour_mode = 0;
  g_screen_pitch = SCREEN_WIDTH;
  g_canvas_width = g_space_view.width;
  g_canvas_height = g_space_view.height;
  g_screen_aspect = 1.0;
  g_screen_pixels = (char *)((intptr)g_frame_buffer + g_space_view.pixel_offset);
  if (zbuf_alloc() != 0) {
    help_fatal_exit();
  }
}

/* ---- the globals that this module owns ---- */
/** The keys that can be given to a command, with their names in g_help_key_names.  The first COMMAND_COUNT are also the starting keys of the
 *  commands, in the order of g_text_pitch_down [data]. */
int g_help_bindings_default[74] = {
    /* The first 16 are the keys that the commands start with */
    KEY_UP,            /* "Up": Pitch Down */
    KEY_DOWN,          /* "Down": Pitch Up */
    KEY_LEFT,          /* "Left": Roll Left */
    KEY_RIGHT,         /* "Right": Roll Right */
    KEY_HOME,          /* "Home": Yaw Left */
    KEY_PAGE_UP,       /* "PgUp": Yaw Right */
    KEY_PAD_PLUS,      /* "Plus": Accel */
    KEY_PAD_MINUS,     /* "Minus": Decel */
    KEY_ENTER,         /* "Enter": Stop */
    KEY_SLASH,         /* "Slash": Phaser */
    KEY_PAD_STAR,      /* "Star": Torpedo */
    KEY_INSERT,        /* "Ins": View */
    KEY_DELETE,        /* "Del": Camera */
    KEY_TAB,           /* "Tab": Target */
    KEY_END,           /* "End": Zoom in */
    KEY_PAGE_DOWN,     /* "PgDn": Zoom out */
    /* The other keys that can be chosen */
    KEY_DELETE,        /* "Period" -- the same code as "Del", so this name is never shown */
    KEY_SPACE,         /* "Space" */
    KEY_1,             /* "1" */
    KEY_2,             /* "2" */
    KEY_3,             /* "3" */
    KEY_4,             /* "4" */
    KEY_5,             /* "5" */
    KEY_6,             /* "6" */
    KEY_7,             /* "7" */
    KEY_8,             /* "8" */
    KEY_9,             /* "9" */
    KEY_0,             /* "0" */
    KEY_F1,            /* "F1" */
    KEY_F2,            /* "F2" */
    KEY_F3,            /* "F3" */
    KEY_F4,            /* "F4" */
    KEY_F5,            /* "F5" */
    KEY_F6,            /* "F6" */
    KEY_F7,            /* "F7" */
    KEY_F8,            /* "F8" */
    KEY_F9,            /* "F9" */
    KEY_F10,           /* "F10" */
    KEY_A,             /* "A" */
    KEY_B,             /* "B" */
    KEY_C,             /* "C" */
    KEY_D,             /* "D" */
    KEY_E,             /* "E" */
    KEY_F,             /* "F" */
    KEY_G,             /* "G" */
    KEY_H,             /* "H" */
    KEY_I,             /* "I" */
    KEY_J,             /* "J" */
    KEY_K,             /* "K" */
    KEY_L,             /* "L" */
    KEY_M,             /* "M" */
    KEY_N,             /* "N" */
    KEY_O,             /* "O" */
    KEY_P,             /* "P" */
    KEY_Q,             /* "Q" */
    KEY_R,             /* "R" */
    KEY_S,             /* "S" */
    KEY_T,             /* "T" */
    KEY_U,             /* "U" */
    KEY_V,             /* "V" */
    KEY_W,             /* "W" */
    KEY_X,             /* "X" */
    KEY_Y,             /* "Y" */
    KEY_Z,             /* "Z" */
    KEY_COMMA,         /* "<" */
    KEY_PERIOD,        /* ">" */
    KEY_SEMICOLON,     /* ";" */
    KEY_QUOTE,         /* "'" */
    KEY_LEFT_BRACKET,  /* "[" */
    KEY_RIGHT_BRACKET, /* "]" */
    KEY_BACKSLASH,     /* "\" */
    KEY_MINUS,         /* "_" */
    KEY_EQUALS,        /* "=" */
    KEY_ESC            /* "ESC" */
};
char *g_help_key_names[74] = {"Up", "Down", "Left", "Right", "Home", "PgUp", "Plus", "Minus", "Enter", "Slash", "Star", "Ins", "Del",
    "Tab", "End", "PgDn", "Period", "Space", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "F1", "F2", "F3", "F4", "F5", "F6", "F7",
    "F8", "F9", "F10", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O", "P", "Q", "R", "S", "T", "U", "V",
    "W", "X", "Y", "Z", "<", ">", ";", "'", "[", "]", "\\", "_", "=", "ESC"};
char *g_text_pitch_down[16] = {"Pitch Down", "Pitch Up", "Roll Left", "Roll Right", "Yaw Left", "Yaw Right", "Accel", "Decel", "Stop",
    "Phaser", "Torpedo", "View", "Camera", "Target", "Zoom in", "Zoom out"};
int g_help_gouraud_on = 1;
int g_help_detail_level = 1;
SpaceView g_space_view = {319, 23, 639, 243, 320, 220, 0x3abf};
int g_binding_slot_pending;
int g_help_deadline;
int g_help_deadlines[6];
signed char g_cheat_ship_letter;
int g_help_bindings[16];
int g_help_bindings_backup[16];
int g_help_saved_menu_enabled;
int g_help_view_scale;
int g_help_saved_render_flags;
int g_help_ship_value;
int g_help_ship_index;
AudioSample *g_warning_sample[1];
AudioSample *g_help_saved_button_sound;
AudioSample *g_help_saved_click_sound;
char *g_screen_pixels;
double g_screen_aspect;
int g_screen_bpp;
int g_colour_mode;
int g_screen_pitch;
int g_canvas_width;
int g_canvas_height;
