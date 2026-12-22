/** @file help.cpp */

#define NOPROTO_help_reset_bindings
#define NOPROTO_help_save_options
#define NOPROTO_help_format_float
#define NOPROTO_help_fatal_exit
#define NOPROTO_f1_help_screen
#define NOPROTO_help_draw_screen
#define NOPROTO_help_draw_bindings
#define NOPROTO_help_run_flight_preview
#define NOPROTO_help_draw_binding_row
#define NOPROTO_help_bottom_buttons
#define NOPROTO_help_option_switches
#define NOPROTO_help_restore_combat_view
#define NOPROTO_help_find_duplicates
#define NOPROTO_help_draw_detail_status
#define NOPROTO_help_load_options
#define NOPROTO_help_setup_viewport
#define NOPROTO_units_control_audio

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "math3d.h"
#include "sprite.h"
#include "mouse_poll.h"
extern void *g_frame_buffer;  /**< DOS 0x10534c */
extern undefined1 *g_help_key_names;  /**< DOS 0x16821c */
extern char *g_text_pitch_down;  /**< DOS 0x168344 */

#pragma pack(1)
/** The ships of the running combat. */
struct SpaceShipList {
  uint count;
  uint field_0x4[3];
  int ships[8];                     /* +0x10 */
};
#pragma pack()

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */
extern undefined4 g_space_env;  /**< DOS 0x1896a4 */

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern undefined1 g_main_window;  /**< DOS 0x18aa44 */

/** Shadow VGA palette, 256 x 3 bytes (0x300). [asm] (DOS 0x20f6e8) */
extern undefined1 g_palette;  /**< DOS 0x20f6e8 */

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] (DOS 0x210924) */
extern undefined4 g_sound_click;  /**< DOS 0x210924 */

/** Value copied into the sub-record at +0xc. [inf] (DOS 0x21092c) */
extern undefined4 g_sound_button;  /**< DOS 0x21092c */

/** Cleared during space initialisation. [inf] (DOS 0x210e08) */
extern undefined4 g_space_init_flag_a;  /**< DOS 0x210e08 */

/** Flag required (with Combat +4 set) before the space menu is drawn. [inf] (DOS 0x167f91) */
extern undefined1 g_space_menu_enabled;  /**< DOS 0x167f91 */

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

/** Byte flag set when the menu needs redrawing. [inf] (DOS 0x210d95) */
extern undefined1 g_tactic_unlocked;  /**< DOS 0x210d95 */

/** Cheat enable flag, copied from g_flight_cheat_menu_active state. [inf] (DOS 0x20fb70) */
extern undefined4 g_cheat_enabled;  /**< DOS 0x20fb70 */

/** Index of the cheat word being matched (-1 = none). [inf] (DOS 0x10332c) */
extern undefined4 g_cheat_match_index;  /**< DOS 0x10332c */

/** Base render flags for combat ship models (second model ORs 0x3b00). [inf] (DOS 0x211388) */
extern undefined4 g_combat_model_render_flags;  /**< DOS 0x211388 */

/** Flag block; byte +3 is the 'class 10 ship present' flag. [inf] (DOS 0x2113fd) */
extern undefined4 g_geoload_flag_block;  /**< DOS 0x2113fd */

/** 0x21-byte scanner line buffer (previous copy). [inf] (DOS 0x20f9c7) */
extern undefined1 g_scanner_line_prev;  /**< DOS 0x20f9c7 */

/** Constant 0x3abf stored by spcutil_setup_screen. [inf] (DOS 0x1683a4) */
extern undefined4 g_viewport_pixel_offset;  /**< DOS 0x1683a4 */

/** Loaded WARNINGC sample played by the help/flight preview. [dec] (DOS 0x211498) */
extern undefined4 g_warning_sample;  /**< DOS 0x211498 */

/** Copy of g_sound_button made by f1_help_screen. [inf] (DOS 0x21149c) */
extern undefined4 g_help_saved_button_sound;  /**< DOS 0x21149c */

/** Copy of g_sound_click made by f1_help_screen. [inf] (DOS 0x2114a0) */
extern undefined4 g_help_saved_click_sound;  /**< DOS 0x2114a0 */

/** Working copy of the key binding slots (16 dwords). [inf] (DOS 0x211404) */
extern undefined4 g_help_bindings;  /**< DOS 0x211404 */

/** Default key binding slots (16 dwords). [inf] (DOS 0x1680f4) */
extern undefined1 g_help_bindings_default;  /**< DOS 0x1680f4 */

/** Cleared by key_to_binding_slot. [inf] (DOS 0x2113e0) */
extern undefined4 g_binding_slot_pending;  /**< DOS 0x2113e0 */

/** Index of the ship shown in the flight preview. [inf] (DOS 0x211494) */
extern undefined4 g_help_ship_index;  /**< DOS 0x211494 */

/** Value read from that ship's record in the flight preview. [inf] (DOS 0x211490) */
extern undefined4 g_help_ship_value;  /**< DOS 0x211490 */

/** 0x40-byte backup of the key binding slots. [inf] (DOS 0x211444) */
extern undefined1 g_help_bindings_backup;  /**< DOS 0x211444 */

/** Saved copy of g_space_init_flag_a. [inf] (DOS 0x211488) */
extern undefined4 g_help_saved_flag;  /**< DOS 0x211488 */

/** Gouraud shading on (1) when g_stars_disabled is 0. [inf] (DOS 0x168384) */
extern undefined4 g_help_gouraud_on;  /**< DOS 0x168384 */

/** Non-zero when Gouraud shading is disabled. [inf] (DOS 0x210e48) */
extern undefined4 g_stars_disabled;  /**< DOS 0x210e48 */

/** Saved copy of g_combat_model_render_flags. [inf] (DOS 0x21148c) */
extern undefined4 g_help_saved_render_flags;  /**< DOS 0x21148c */

/** Saved copy of g_space_menu_enabled. [inf] (DOS 0x211484) */
extern undefined4 g_help_saved_menu_enabled;  /**< DOS 0x211484 */

/** Flag cleared by the help screens. [inf] (DOS 0x168388) */
extern undefined4 g_help_detail_level;  /**< DOS 0x168388 */

/** Game-clock deadline used by help_option_switches. [inf] (DOS 0x2113e4) */
extern undefined4 g_help_deadline;  /**< DOS 0x2113e4 */

/** Per-slot game-clock deadlines (dword array). [inf] (DOS 0x2113e8) */
extern undefined1 g_help_deadlines;  /**< DOS 0x2113e8 */

/** Help flight-preview viewport enabled flag. [inf] (DOS 0x2114b8) */
extern undefined4 g_screen_bpp;  /**< DOS 0x2114b8 */

/** Help viewport left. [inf] (DOS 0x2114bc) */
extern undefined4 g_colour_mode;  /**< DOS 0x2114bc */

/** Help viewport width (0x280 = 640). [inf] (DOS 0x2114c0) */
extern undefined4 g_screen_pitch;  /**< DOS 0x2114c0 */

/** Help viewport icon width (g_view_width). [inf] (DOS 0x2114c4) */
extern undefined4 g_canvas_width;  /**< DOS 0x2114c4 */

/** Help viewport icon height (g_view_height). [inf] (DOS 0x2114c8) */
extern undefined4 g_canvas_height;  /**< DOS 0x2114c8 */

/** Low dword of the double scale 1.0. [inf] (DOS 0x2114b0) */
extern undefined1 g_screen_aspect;  /**< DOS 0x2114b0 */

/** High dword (0x3ff00000) of the double scale 1.0. [inf] (DOS 0x2114b4) */
extern undefined4 g_help_view_scale_hi;  /**< DOS 0x2114b4 */

/** Framebuffer address of the help viewport. [inf] (DOS 0x2114ac) */
extern undefined4 g_screen_pixels;  /**< DOS 0x2114ac */

extern "C" {
struct Object3D;
void vec_to_renderer(float *out, float *in);
void object_set_angles(Object3D *object, int x, int y, int z);
void object_draw(Object3D *object);
void lib3d_frame_begin(void);
void lib3d_present_double(void);
void screen_double(void);
}
int crt_sprintf(...);
int crt_fopen(...);
int crt_fclose(...);
int crt_fwrite(...);
int crt_exit(...);
int lib3d_shutdown(...);
void help_reset_bindings(void);
void help_save_options(void);
void help_format_float(undefined4 param_1,undefined4 param_2,float param_3);
void help_fatal_exit(void);

int crt_fread(...);
int camera_set_scale(...);
int viewport_set(...);
int zbuf_alloc(...);
void f1_help_screen(void);
void help_draw_screen(void);
void help_draw_bindings(void);
char help_bottom_buttons(int mouse_state);
void help_option_switches(int mouse_state);
void help_run_flight_preview(void);
void help_draw_binding_row(int param_1,Menu *param_2,Menu *param_3,unsigned char param_4);
void units_control_audio(char *res, int mode, int speaker, unsigned char prio, int vol);
void help_restore_combat_view(void);
bool help_find_duplicates(void);
void help_draw_detail_status(void);
void help_load_options(void);
void help_setup_viewport(void);

void f1_help_screen(void)

{
  undefined1 local_314 [768];
  undefined4 local_14;
  
  if (!!(g_tactic_unlocked)) {
    local_14 = g_game_clock;
    screen_save_text_state();
    screen_select_font(0);
    g_cheat_enabled = 0;
    memcpy(local_314,&g_palette,0x300);
    g_warning_sample = (undefined4)((Menu *)sound_load_sample("WARNINGC.MAC",0,0));
    g_help_saved_button_sound = g_sound_button;
    g_help_saved_click_sound = g_sound_click;
    screen_set_text_colors(0xad,0xa9);
    help_draw_screen();
    memset(&g_scanner_line_prev,0,0x21);
    cpputils_show_palette();
    units_control_audio(0,3,8,0,shiploop_get_dat_102ac4());
    help_run_flight_preview();
    units_control_audio(0,3,8,0,shiploop_get_dat_102ac4());
    help_restore_combat_view();
    screen_restore_text_state();
    sound_free_sample(g_warning_sample);
    memcpy(&g_palette,local_314,0x300);
    g_game_clock = local_14;
  }
  return;
}

/** @brief Restores the default key bindings.
 *  @note Mac TrekGame.ppc: 0x146678.
 *  @note DOS VA 0x97f53, 66 bytes. */
void help_reset_bindings(void)

{
  int local_14;
  
  for (local_14 = 0; local_14 < 0x10; local_14++) {
    (&g_help_bindings)[local_14] = *(undefined4 *)(&g_help_bindings_default + local_14 * 4);
  }
  return;
}

/** @brief Finds the key-binding slot (0..15) assigned to key code param_1, or -1 if unbound.
 *  @note [asm] DOS VA 0x97f95, 87 bytes. */
int key_to_binding_slot(int param_1)
{
  for (g_binding_slot_pending = 0; (int)g_binding_slot_pending < 0x10; ++g_binding_slot_pending) {
    if ((&g_help_bindings)[g_binding_slot_pending] == param_1) {
      return g_binding_slot_pending;
    }
  }
  return -1;
}

/** @brief Looks up the display label string for a key command code in the binding table.
 *  @note [asm] Mac TrekGame.ppc: 0x146714; DOS VA 0x97fec, 86 bytes. */
undefined * help_key_label(int param_1)
{
  uint idx;

  for (idx = 0; idx < 0x4a; idx++) {
    if (*(int *)(&g_help_bindings_default + idx * 4) == param_1) {
      return (&g_help_key_names)[idx];
    }
  }
  return (undefined *)0;
}

/** @brief Draws the options screen and prepares its 3D view. */
void help_draw_screen(void)
{
  uint i;
  Sprite *background;

  background = new ("..\\space\\help.cpp",0x214) Sprite("final.spr",0);
  sprite_place(background,0x140,0x1a2,0x29a);
  newwins_sprite_show(background);
  newwins_run_window_events(&g_main_window,0);
  screen_mark_dirty(0,0,0x27f,0x1df);
  delete background;
  cpputils_fill_rect(0x55,0x74,0x77,0x154,0xa8);
  for (i = 0; i < 0x11; i++) {
    screen_draw_hline(i * 0xe + 0x74,0x55,0xff,0xaa);
  }
  screen_draw_hline(0x74,0x55,0xff,0xaa);
  screen_draw_hline(0x154,0x55,0xff,0xaa);
  cpputils_fill_rect(399,0x80,0x222,0x10d,0);
  help_draw_bindings();
  screen_draw_vline(0x55,0x74,0x154,0xaa);
  screen_draw_vline(0xff,0x74,0x154,0xaa);
  screen_draw_vline(0x78,0x74,0x154,0xaa);
  g_view_left = 399;
  g_view_top = 0x80;
  g_view_right = 0x223;
  g_view_bottom = 0x10d;
  g_view_width = 0x94;
  g_view_height = 0x8d;
  g_viewport_pixel_offset = *(int *)&g_view_top * 0x280 + *(int *)&g_view_left;
  help_setup_viewport();
  camera_set_scale(g_space_init_flag_a);
  viewport_set(0,0,1.0f,1.0f,0.5f,0.5f,0xaab);  /* scale 1.0, center 0.5 as floats */
}

/** @brief Redraws all 16 key-binding rows and clears the help status message line.
 *  @note [asm] DOS VA 0x98288, 252 bytes. */
void help_draw_bindings(void)
{
  undefined *label;
  int idx;
  int key;

  for (idx = 0; idx < 0x10; idx++) {
    key = (&g_help_bindings)[idx];
    label = help_key_label(key);
    if (label != (undefined *)0) {
      help_draw_binding_row(idx, (Menu *)label, (Menu *)((&g_text_pitch_down)[idx]), 0);
    }
  }
  screen_draw_vline(0x55,0x74,0x154,0xaa);
  screen_draw_vline(0xff,0x74,0x154,0xaa);
  screen_draw_vline(0x78,0x74,0x154,0xaa);
  screen_mark_dirty(0x55,0x74,0xff,0x154);
  cpputils_fill_rect(0x57,0x156,0xff,0x161,0);
  screen_mark_dirty(0x57,0x156,0xff,0x161);
}

// The combat record holds the current ship count and an array of ship pointers.
struct HelpCombatShips {
  unsigned ship_count;
  char reserved_04[12];
  char *ships[12];
};

// Mesh parts carry the fixed-point cloak level used by the renderer.
struct HelpMeshPart {
  char reserved_00[4];
  unsigned cloak_level;
  char reserved_08[0x1c];
};

/** @brief Runs the flight-help preview and accepts key-binding changes. */
void help_run_flight_preview(void)
{
  uint stars[80];
  MousePollState mouse;
  float camera_position[3];
  int spawn_index;
  int next_flash_tick;
  int preview_ship;
  undefined *binding_label;
  int last_mouse_y;
  int mouse_pause_tick;
  int selected_binding;
  uint row_y;
  uint index;
  uint flash_active;
  float *model_position;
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
  undefined *command;
  undefined *key_event;
  signed char exit_requested;

  // Keep the scalar declaration order so Watcom reproduces the DOS frame layout.
  exit_requested = '\0';
  binding_label = (undefined *)0x0;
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
  key_event = (undefined *)0x0;
  g_help_ship_index = 0;
  preview_ship = (int)((HelpCombatShips *)g_combat_state)->ships[(*(int *)&g_help_ship_index)];
  model_position = *(float **)(preview_ship + 0xc4);
  g_help_ship_value = *(uint *)(*(int *)(*(int *)(((HelpCombatShips *)g_combat_state)->ships[(*(int *)&g_help_ship_index)] + 0xc4) + 0x18) + 4);
  memcpy(&g_help_bindings_backup,&g_help_bindings,0x40);
  camera_position[2] = 0;
  camera_position[1] = camera_position[2];
  camera_position[0] = camera_position[1];
  vec_to_renderer(model_position, camera_position);
  object_set_angles((Object3D *)model_position, pitch, yaw, roll);
  camera_position[0] = *model_position;
  camera_position[1] = model_position[1] - *(float *)(((HelpCombatShips *)g_combat_state)->ships[(*(int *)&g_help_ship_index)] + 0x2c) * 1.2;
  camera_position[2] = model_position[2];
  camera_set_position(camera_position);
  camera_set_angles(0, 0, 0);
  for (index = 0; (int)index < 0x50; index++) {
    stars[index] = (util_random_below(g_view_width) + 399) * 0x10000 | util_random_below(g_view_height) + 0x80;
  }
  g_help_saved_flag = g_space_init_flag_a;
  g_help_gouraud_on = g_stars_disabled == 0 ? 1 : 0;
  g_help_saved_render_flags = g_combat_model_render_flags;
  g_help_saved_menu_enabled = (uint)g_space_menu_enabled;
  switch (g_help_ship_value) {
  case 0:
    g_help_detail_level = 0;
    screen_draw_string(0x1b6, 300, (Menu *)"High");
    break;
  case 0x3000:
    g_help_detail_level = 1;
    screen_draw_string(0x1b6, 300, (Menu *)"Medium");
    break;
  case 0x3800:
    g_help_detail_level = 2;
    screen_draw_string(0x1b6, 300, (Menu *)"Low");
    break;
  default:
    g_help_detail_level = 0;
    screen_draw_string(0x1b6, 300, (Menu *)"High");
    break;
  }

  help_draw_detail_status();
  screen_mark_dirty(0x19a,0x119,0x21a,0x137);
  help_draw_switch(0x82,0x90,g_help_gouraud_on,"Off","On");
  help_draw_switch(0xac,0xba,g_help_saved_flag,"1x","2x");
  help_draw_switch(0xd6,0xe4,g_help_saved_menu_enabled,"Off","On");
  previous_tick = g_game_clock;
  do {
    frame_ticks = previous_tick - g_game_clock;
    frame_ticks = frame_ticks > 1 ? frame_ticks : 1;
    frame_ticks = frame_ticks < 0x123 ? frame_ticks : 0x123;
    frame_fraction = (float)frame_ticks / 291.0f;
    previous_tick = g_game_clock;
    cpputils_fill_rect(399,0x80,0x223,0x10d,0);
    screen_mark_dirty(399,0x80,0x223,0x10d);
    if (g_help_gouraud_on != 0) {
      for (index = 0; (int)index < 0x50; index++) {
        column_x = (int)stars[index] >> 0x10;
        row_y = stars[index] & 0xffff;
        screen_put_pixel(column_x,row_y,0x87);
      }
    }
    if (g_help_saved_menu_enabled != 0) {
      screen_draw_image_clipped(sprite_x,0x105,*(undefined4 *)(*(int *)(g_space_env + 0xc) + 0x21c));
      if (next_x_step_tick < (int)g_game_clock) {
        next_x_step_tick = g_game_clock + util_random_below(0x48);
        sprite_x += x_step;
        sprite_x = sprite_x > 0x197 ? sprite_x : 0x197;
        sprite_x = sprite_x < 0x21b ? sprite_x : 0x21b;
      }
      screen_draw_image_clipped(0x21e,sprite_y,*(undefined4 *)(*(int *)(g_space_env + 0xc) + 0x214));
      if (next_y_step_tick < (int)g_game_clock) {
        next_y_step_tick = g_game_clock + util_random_below(0x48);
        sprite_y += y_step;
        sprite_y = sprite_y > 0x88 ? sprite_y : 0x88;
        sprite_y = sprite_y < 0x105 ? sprite_y : 0x105;
      }
      if (next_x_direction_tick < (int)g_game_clock) {
        ((int)util_random_below(100) > 0x32) ? (x_step = -2) : (x_step = 2);
        next_x_direction_tick = g_game_clock + util_random_below(0x48c);
      }
      if (next_y_direction_tick < (int)g_game_clock) {
        ((int)util_random_below(100) > 0x32) ? (y_step = -2) : (y_step = 2);
        next_y_direction_tick = g_game_clock + util_random_below(0x48c);
      }
    }
    lib3d_frame_begin();
    fx_apply_damage_textures(preview_ship);
    object_draw((Object3D *)model_position);
    fx_restore_textures(preview_ship);
    lib3d_present_double();
    mouse_poll(&mouse);
    if (((last_mouse_x - (int)mouse.x) > 0 ? (last_mouse_x - (int)mouse.x) : 0 - (last_mouse_x - (int)mouse.x)) < 10 &&
        ((last_mouse_y - (int)mouse.y) > 0 ? (last_mouse_y - (int)mouse.y) : 0 - (last_mouse_y - (int)mouse.y)) < 10) {
      if (mouse_pause_tick > (int)g_game_clock) {
        mouse.active = '\0';
        last_mouse_x = (int)mouse.x;
        last_mouse_y = (int)mouse.y;
      }
      else {
        if (0x110d < ((mouse_pause_tick - (int)g_game_clock) > 0 ? (mouse_pause_tick - (int)g_game_clock) : 0 - (mouse_pause_tick - (int)g_game_clock))) {
          mouse_pause_tick = g_game_clock;
        }
      }
    }

    if (next_flash_tick) {
      if (next_flash_tick < (int)g_game_clock) {
        ((flash_active == 1) ? (flash_active = 0) : (flash_active = 1));
        column_x = 0x78;
        row_y = (selected_binding * 0xe) + 0x74;
        if (flash_active != 0) {
          screen_set_text_colors(0xa9,0xac);
          cpputils_fill_rect(0x56,row_y + 1,column_x + -1,row_y + 0xd,0xac);
          screen_draw_string(0x5a,row_y + 3,(Menu *)"????");
          screen_set_text_colors(0xa8,0xae);
          screen_draw_string(column_x + 5,row_y + 3,(Menu *)(&g_text_pitch_down)[selected_binding]) ;
        }
        else {
          cpputils_fill_rect(0x56, row_y + 1, column_x - 1, row_y + 0xd, 0xac);
          cpputils_fill_rect(column_x + 1,row_y + 1,column_x + 0x87,row_y + 0xd,0xae);
        }
        screen_mark_dirty(0x55,row_y,0xff,row_y + 0xe);
        next_flash_tick = g_game_clock + 0x48;
      }
    }
    if (mouse.active) {
      if ((int)mouse.x > 0x55 && (int)mouse.x < 0xff &&
          (int)mouse.y > 0x74 && (int)mouse.y < 0x154) {
        selected_binding = (int)mouse.y - 0x74;
        selected_binding /= 0xe;
        help_play_sound(1);
        help_draw_bindings();
        if (selected_binding < 0 || 0x10 < selected_binding) {
          next_flash_tick = 0;
        }
        else {
          binding_label = help_key_label((&g_help_bindings)[selected_binding]);
          if (binding_label != (undefined *)0x0) {
            help_draw_binding_row(selected_binding,(Menu *)(binding_label),(Menu *)((&g_text_pitch_down)[selected_binding]),(signed char)1);
          }
        }
        screen_draw_vline(0x55,0x74,0x154,0xaa);
        screen_draw_vline(0xff,0x74,0x154,0xaa);
        screen_draw_vline(0x78,0x74,0x154,0xaa);
        next_flash_tick = g_game_clock;
      }
      else {
        next_flash_tick = 0;
        if (flash_active != 0) {
          help_draw_bindings();
        }
      }
      help_option_switches((int)&mouse);
      exit_requested = help_bottom_buttons((int)&mouse);
    }
    key_event = key_read_struct();
    command = key_to_command_code(key_event);
    uint command_modifiers;

    command_modifiers = (int)command >> 0x10 & 0xff00;
    if (command != 0 && next_flash_tick != 0) {
      undefined4 binding_conflict;

      binding_conflict = 1;
      for (index = 0; index < 0x4a; index++) {
        if (command == (undefined *)0x3b00) {
          help_play_sound(0);
          screen_set_text_colors(0xa7,0);
          cpputils_fill_rect(0x57,0x15a,0xff,0x163,0);
          screen_draw_string(0x57,0x15a,(Menu *)"ERROR: F1 cannot be reassigned.");
          screen_mark_dirty(0x55,0x74,0xff,0x168);
          break;
        }
        if (command == (undefined *)0x100) {
          help_play_sound(0);
          screen_set_text_colors(0xa7,0);
          cpputils_fill_rect(0x57,0x15a,0xff,0x163,0);
          screen_draw_string(0x57,0x15a,(Menu *)"ERROR: ESC cannot be reassigned.");
          screen_mark_dirty(0x55,0x74,0xff,0x168);
          break;
        }
        if (command == *(undefined **)(&g_help_bindings_default + index * 4)) {
          (&g_help_bindings)[selected_binding] = (undefined4)(command);
          help_draw_bindings();
          screen_draw_vline(0x55,0x74,0x154,0xaa);
          screen_draw_vline(0xff,0x74,0x154,0xaa);
          screen_draw_vline(0x78,0x74,0x154,0xaa);
          binding_conflict = 0;
          next_flash_tick = 0;
          break;
        }
      }
    }
    else {
      if (next_key_tick < (int)g_game_clock) {
        int redraw_selection;

        redraw_selection = 0;
        switch ((uint)command) {
        case 0x4800:
          selected_binding--;
          next_key_tick = g_game_clock + 0x14;
          if (selected_binding < 0) {
            selected_binding = 0xf;
          }
          redraw_selection = 1;
          break;
        case 0xf00:
          roll = 0;
          yaw = roll;
          pitch = yaw;
          ++g_help_ship_index;
          if (g_help_ship_index >= ((HelpCombatShips *)g_combat_state)->ship_count) {
            g_help_ship_index = 0;
          }
          preview_ship = (int)((HelpCombatShips *)g_combat_state)->ships[(*(int *)&g_help_ship_index)];
          model_position = *(float **)(preview_ship + 0xc4);
          *(undefined4 *)(((int *)model_position)[6] + 4) = g_help_saved_render_flags;
          if (0x2000 <= *(int *)(((HelpCombatShips *)g_combat_state)->ships[(*(int *)&g_help_ship_index)] + 0x110)) {
            HelpMeshPart *mesh_part;

            mesh_part = 0;
            mesh_part = *(HelpMeshPart **)(*(int *)(((int *)model_position)[6] + 8) + 0xc);
            for (index = 0;
                (int)index < *(int *)(((HelpCombatShips *)g_combat_state)->ships[(*(int *)&g_help_ship_index)] + 0x118);
                index++) {
              if (mesh_part != 0) {
                mesh_part->cloak_level = 0x2000;
              }
              mesh_part++;
            }
          }
          camera_position[2] = 0;
          camera_position[1] = camera_position[2];
          camera_position[0] = camera_position[1];
          vec_to_renderer(model_position, camera_position);
          object_set_angles((Object3D *)model_position, pitch, yaw, roll);
          camera_position[0] = *model_position;
          camera_position[1] = model_position[1] - *(float *)(((HelpCombatShips *)g_combat_state)->ships[(*(int *)&g_help_ship_index)] + 0x2c ) * 1.2;
          camera_position[2] = model_position[2];
          camera_set_position(camera_position);
          camera_set_angles(0, 0, 0);
          // Selecting another ship also advances to the next binding.
        case 0x5000:
          next_key_tick = g_game_clock + 0x14;
          selected_binding++;
          if (selected_binding >= 0x10) {
            selected_binding = 0;
          }
          redraw_selection = 1;
          break;
        case 0x1c00:
          next_key_tick = g_game_clock + 0x14;
          next_flash_tick = g_game_clock;
          break;
        case 0x100:
          exit_requested = '\x01';
          memcpy(&g_help_bindings, &g_help_bindings_backup, 0x40);
          for (index = 0; index < ((HelpCombatShips *)g_combat_state)->ship_count; index++) {
            *(uint *)(*(int *)(*(int *)(((HelpCombatShips *)g_combat_state)->ships[index] +
                                       0xc4) + 0x18) + 4) = g_help_ship_value;
          }
          break;
        default:
          break;
        }
        if (redraw_selection != 0) {
          help_play_sound(1);
          help_draw_bindings();
          binding_label = help_key_label((&g_help_bindings)[selected_binding]);
          if (binding_label != (undefined *)0x0) {
            help_draw_binding_row(selected_binding,(Menu *)(binding_label),(Menu *)((&g_text_pitch_down)[selected_binding]),(signed char)1);
          }
          screen_draw_vline(0x55,0x74,0x154,0xaa);
          screen_draw_vline(0xff,0x74,0x154,0xaa);
          screen_draw_vline(0x78,0x74,0x154,0xaa);
        }
      }
    }
    pitch += (int)(frame_fraction * 12288.0f);
    yaw += (int)(frame_fraction * 12288.0f);
    roll += (int)(frame_fraction * 12288.0f);
    pitch &= 0x3fff;
    yaw &= 0x3fff;
    roll &= 0x3fff;
    object_set_angles((Object3D *)model_position, pitch, yaw, roll);
    if (screen_scale >= 2) {
      screen_double();
    }
    screen_update_frame();
    audio_update();
    if ((g_cheat_enabled != 0 && g_cheat_match_index != -1) &&
        (((int)g_geoload_flag_block >> 0x18) == 0 && g_difficulty == 1)) {
      float spawn_position[3];

      spawn_position[0] = (float)(int)util_random_below(5000);
      spawn_position[1] = (float)(int)util_random_below(5000);
      spawn_position[2] = (float)(int)util_random_below(5000);
      if ((int)g_cheat_match_index >= 0 && (int)g_cheat_match_index <= 7) {
        ((char *)&g_geoload_flag_block)[3] = (char)g_cheat_match_index + 'B';
      }
      else {
        ((char *)&g_geoload_flag_block)[3] = 0;
      }
      spawn_index = (*(int *)g_combat_state)++;
      ((HelpCombatShips *)g_combat_state)->ships[spawn_index] = geoload_create_combat_ship(10,0x5000,"BX.BIN",spawn_index);
      if (spawn_index == 0) {
        scanner_add_message(spawn_index,"Hey, Mike Rhing. How\'s Florida?");
      }
      if (spawn_index == 6) {
        scanner_add_message(spawn_index,"Every picture tells a lie.");
        scanner_add_message(spawn_index,"Polygonal problems attributed to Steve Speer.");
      }
      geoload_place_ship(((HelpCombatShips *)g_combat_state)->ships[spawn_index],spawn_position);
    }
  } while (!exit_requested);
}

/** @brief Draws one key-binding row in normal or highlighted style.
 *  @note [asm] DOS VA 0x99555, 404 bytes. */
void help_draw_binding_row(int param_1,Menu *param_2,Menu *param_3,unsigned char param_4)
{
  int col_x;
  int row_y;

  row_y = param_1 * 0xe + 0x74;
  col_x = 0x78;
  if (param_4) {
    cpputils_fill_rect(0x55, row_y, col_x - 1, row_y + 0xe, 0xac);
    cpputils_fill_rect(col_x, row_y, col_x + 0x87, row_y + 0xe, 0xae);
    screen_set_text_colors(0xa9, 0xac);
    screen_draw_string(0x5a, row_y + 3, param_2);
    screen_set_text_colors(0xa8, 0xae);
    screen_draw_string(col_x + 5, row_y + 3, param_3);
  }
  else {
    cpputils_fill_rect(0x55, row_y, col_x - 1, row_y + 0xe, 0xa8);
    cpputils_fill_rect(col_x, row_y, col_x + 0x87, row_y + 0xe, 0xa9);
    screen_set_text_colors(0xac, 0xa8);
    screen_draw_string(0x5a, row_y + 3, param_2);
    screen_set_text_colors(0xad, 0xa9);
    screen_draw_string(col_x + 5, row_y + 3, param_3);
  }
  screen_draw_hline(row_y, 0x55, 0xff, 0xaa);
  screen_draw_hline(row_y + 0xe, 0x55, 0xff, 0xaa);
}

/** @brief Restores the 3D view of the tactical screen, small or full, and redraws it. */
void help_restore_combat_view(void)

{
  if (*(signed char *)(g_space_env + 0x74) != (signed char)'\0') {
    g_view_left = 0x13f;
    g_view_top = 0x17;
    g_view_right = 0x27f;
    g_view_bottom = 0xf3;
    g_view_width = 0x140;
    g_view_height = 0xdc;
    g_viewport_pixel_offset = 0x3abf;
    help_setup_viewport();
    camera_set_scale(g_space_init_flag_a);
    viewport_set(0,0,1.0f,1.0f,0.5f,0.5f,0xaab);
  }
  else {
    g_view_left = 0;
    g_view_top = 0x13;
    g_view_right = 0x280;
    g_view_bottom = 0x128;
    g_view_width = 0x281;
    g_view_height = 0x116;
    g_viewport_pixel_offset = 0x2f80;
    help_setup_viewport();
    camera_set_scale(g_space_init_flag_a);
    viewport_set(0,0,1.0f,1.0f,0.5f,0.5f,0xaab);
  }
  ai_restore_combat_screen();
  return;
}

/** @brief Handles clicks on the default, cancel and accept buttons of the options screen.
 *  @note Mac TrekGame.ppc: 0x14812c.
 *  @note DOS VA 0x9980f, 583 bytes. */
char help_bottom_buttons(int mouse)
{
  int i;

  if (*(int *)(mouse + 0x10) < 0x166 || *(int *)(mouse + 0x10) > 0x18a) {
    return 0;
  }
  if (*(int *)(mouse + 0xc) > 0x56 && *(int *)(mouse + 0xc) < 0xce) {
    for (i = 0; (uint)i < *(uint *)g_combat_state; i++) {
      *(int *)(*(int *)(*(int *)(((SpaceShipList *)g_combat_state)->ships[i] + 0xc4) + 0x18) + 4) = 0;
    }
    for (i = 0; i < 16; i++) {
      ((int *)&g_help_bindings)[i] = ((int *)&g_help_bindings_default)[i];
    }
    g_space_init_flag_a = 0;
    g_stars_disabled = 0;
    g_combat_model_render_flags = 0;
    g_space_menu_enabled = 1;
    help_play_sound(2);
    help_save_options();
    return 1;
  }
  if (*(int *)(mouse + 0xc) > 0x103 && *(int *)(mouse + 0xc) < 0x17b) {
    memcpy(&g_help_bindings,&g_help_bindings_backup,0x40);
    for (i = 0; (uint)i < *(uint *)g_combat_state; i++) {
      *(int *)(*(int *)(*(int *)(((SpaceShipList *)g_combat_state)->ships[i] + 0xc4) + 0x18) + 4) = g_help_ship_value;
    }
    help_play_sound(2);
    return 1;
  }
  if (*(int *)(mouse + 0xc) > 0x1b3 && *(int *)(mouse + 0xc) < 0x22a) {
    if ((char)help_find_duplicates()) {
      return 0;
    }
    for (i = 0; (uint)i < *(uint *)g_combat_state; i++) {
      *(int *)(*(int *)(*(int *)(((SpaceShipList *)g_combat_state)->ships[i] + 0xc4) + 0x18) + 4) = g_help_saved_render_flags;
    }
    g_space_init_flag_a = g_help_saved_flag;
    g_stars_disabled = (*(int *)&g_help_gouraud_on == 0) ? 1 : 0;
    g_combat_model_render_flags = g_help_saved_render_flags;
    g_space_menu_enabled = *(char *)&g_help_saved_menu_enabled;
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
  for (i = 0; i < 0xf; i++) {
    for (j = i + 1; j < 0x10; j++) {
      if ((&g_help_bindings)[j] == (&g_help_bindings)[i]) {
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
    screen_set_text_colors(0xa7, 0);
    screen_draw_string(0x57, 0x15a, (Menu *)"ERROR: Duplicates not allowed.");
    screen_mark_dirty(0x55, 0x74, 0xff, 0x168);
    return 1;
  }
  return 0;
}

/** @brief Highlights a key-binding row in error colors to flag a duplicate binding.
 *  @note [asm] DOS VA 0x99b33, 228 bytes. */
void help_mark_duplicate(int param_1)
{
  Menu *label;
  int col_x;
  int row_y;
  int key;

  key = (&g_help_bindings)[param_1];
  label = (Menu *)help_key_label(key);
  row_y = param_1 * 0xe + 0x74;
  col_x = 0x78;
  cpputils_fill_rect(0x56, row_y + 1, col_x - 1, row_y + 0xd, 0xa2);
  cpputils_fill_rect(col_x + 1, row_y + 1, col_x + 0x87, row_y + 0xd, 0xa7);
  screen_set_text_colors(0xa4, 0xa2);
  screen_draw_string(0x5a, row_y + 3, label);
  screen_set_text_colors(0xa2, 0xa7);
  screen_draw_string(col_x + 5, row_y + 3, (Menu *)(&g_text_pitch_down)[param_1]);
}

/** @brief Handles clicks on the shading, resolution, menu and detail switches of the options screen. */
void help_option_switches(int mouse)
{
  int *render_flags;
  int on;

  if (((int)(g_help_deadline - g_game_clock) > 0 ? (int)(g_help_deadline - g_game_clock) : -(int)(g_help_deadline - g_game_clock)) > 0x110d) {
    g_help_deadline = g_game_clock;
  }
  on = 0;
  if (*(int *)(mouse + 0xc) > 0x116 && *(int *)(mouse + 0xc) < 0x174) {
    if (*(int *)(mouse + 0xc) > 0x144) {
      on = 1;
    }
    if (*(int *)(mouse + 0x10) > 0x82 && *(int *)(mouse + 0x10) < 0x90) {
      g_help_gouraud_on = on;
      help_play_sound(1);
      help_draw_switch(0x82,0x90,on,"Off","On");
      if (g_help_gouraud_on != 0) {
        sound_cue_play(0xc,0);
      }
      else {
        sound_cue_play(0xd,0);
      }
    }
    if (*(int *)(mouse + 0x10) > 0xac && *(int *)(mouse + 0x10) < 0xba) {
      g_help_saved_flag = on;
      help_play_sound(1);
      camera_set_scale(g_help_saved_flag);
      help_draw_switch(0xac,0xba,on,"1x","2x");
    }
    if (*(int *)(mouse + 0x10) > 0xd6 && *(int *)(mouse + 0x10) < 0xe4) {
      g_help_saved_menu_enabled = on;
      help_play_sound(1);
      help_draw_switch(0xd6,0xe4,on,"Off","On");
    }
  }
  else if (*(int *)(mouse + 0xc) > 0x19a && *(int *)(mouse + 0xc) < 0x21a && *(int *)(mouse + 0x10) > 0x119 && *(int *)(mouse + 0x10) < 0x137) {
    if ((int)g_help_deadline <= (int)g_game_clock) {
      help_play_sound(1);
      render_flags = (int *)(*(int *)(*(int *)(((HelpCombatShips *)g_combat_state)->ships[g_help_ship_index] + 0xc4) + 0x18) + 4);
      g_help_deadline = g_game_clock + 0x48;
      g_help_detail_level++;
      if ((int)g_help_detail_level > 2) {
        g_help_detail_level = 0;
      }
      cpputils_fill_rect(0x19b,0x12a,0x219,0x136,0xa9);
      screen_set_text_colors(0xad,0xa9);
      switch (g_help_detail_level) {
        case 0:
          screen_draw_string(0x1b6,300,(Menu *)"High");
          g_help_saved_render_flags = 0;
          *render_flags = g_help_saved_render_flags;
          break;
        case 1:
          screen_draw_string(0x1b6,300,(Menu *)"Medium");
          g_help_saved_render_flags = 0x3000;
          *render_flags = g_help_saved_render_flags;
          break;
        case 2:
          screen_draw_string(0x1b6,300,(Menu *)"Low");
          g_help_saved_render_flags = 0x3800;
          *render_flags = g_help_saved_render_flags;
          break;
      }
      screen_mark_dirty(0x19a,0x119,0x21a,0x137);
      help_draw_detail_status();
    }
  }
}

/** @brief Draws a two-way switch with its chosen side lit. */
void help_draw_switch(int param_1,int param_2,int param_3,Menu *param_4,Menu *param_5)

{
  cpputils_fill_rect(0x117,param_1 + 1,0x173,param_2 + -1,0xa8);
  if (param_3 != 0) {
    cpputils_fill_rect(0x145,param_1 + 1,0x173,param_2 + -1,0xa9);
    screen_set_text_colors(0xac,0xa8);
    screen_draw_string(0x11e,param_1 + 3,param_4);
    screen_set_text_colors(0xad,0xa9);
    screen_draw_string(0x14c,param_1 + 3,param_5);
  }
  else {
    cpputils_fill_rect(0x117,param_1 + 1,0x143,param_2 + -1,0xa9);
    screen_set_text_colors(0xac,0xa8);
    screen_draw_string(0x14c,param_1 + 3,param_5);
    screen_set_text_colors(0xad,0xa9);
    screen_draw_string(0x11e,param_1 + 3,param_4);
  }
  screen_draw_vline(0x144,param_1,param_2,0xaa);
  screen_mark_dirty(0x116,param_1,0x174,param_2);
  return;
}

/** @brief Displays the Gouraud shading and texture mapping status for the current detail preset.
 *  @note [asm] DOS VA 0x9a0cc, 295 bytes. */
void help_draw_detail_status(void)
{
  screen_set_text_colors(0xac,0);
  cpputils_fill_rect(0x193,0x13c,0x21d,0x152,0xa8);
  switch (g_help_detail_level) {
  case 0:
    screen_draw_string(0x198,0x13c,(Menu *)"Gouraud Shading On");
    screen_draw_string(0x198,0x148,(Menu *)"Texture Mapping On");
    break;
  case 1:
    screen_draw_string(0x198,0x13c,(Menu *)"Gouraud Shading On");
    screen_draw_string(0x198,0x148,(Menu *)"Texture Mapping Off");
    break;
  case 2:
    screen_draw_string(0x198,0x13c,(Menu *)"Gouraud Shading Off");
    screen_draw_string(0x198,0x148,(Menu *)"Texture Mapping Off");
    break;
  }
  screen_mark_dirty(0x193,0x13c,0x21d,0x153);
}

/** @brief Plays a debounced help-screen UI sound cue by slot index.
 *  @note [asm] DOS VA 0x9a1f3, 132 bytes. */
void help_play_sound(int param_1)
{
  if (*(int *)(&g_help_deadlines + param_1 * 4) < (int)g_game_clock) {
    units_control_audio((char *)(&g_warning_sample)[param_1],1,8,0,shiploop_get_dat_102ac4());
    *(int *)(&g_help_deadlines + param_1 * 4) = g_game_clock + 0x48;
  }
  else if (*(int *)(&g_help_deadlines + param_1 * 4) - (int)g_game_clock > 0x48) {
    *(undefined4 *)(&g_help_deadlines + param_1 * 4) = 0;
  }
}

/** @brief Writes options.dat. */
void help_save_options(void)

{
  undefined1 local_118 [256];
  int local_18;
  undefined4 local_14;
  
  local_14 = 0x41322314;
  crt_sprintf(local_118,"%ssavegame\\options.dat",&g_install_path);
  local_18 = crt_fopen(local_118,"wb");
  if (local_18 != 0) {
    crt_fwrite(&local_14,4,1,local_18);
    crt_fwrite(&g_help_saved_flag,4,1,local_18);
    crt_fwrite(&g_help_gouraud_on,4,1,local_18);
    crt_fwrite(&g_help_saved_render_flags,4,1,local_18);
    crt_fwrite(&g_help_saved_menu_enabled,4,1,local_18);
    crt_fwrite(&g_help_bindings,4,0x10,local_18);
    crt_fwrite(&local_14,4,1,local_18);
    crt_fclose(local_18);
  }
  else {
    mono_print("Could not save to %s\n",local_118);
  }
  return;
}

/** @brief Loads options.dat and applies it. */
void help_load_options(void)

{
  undefined1 local_220 [256];
  undefined1 local_120 [256];
  int local_20;
  int local_1c;
  int local_18;
  int local_14;

  local_18 = 0;
  crt_sprintf(local_120,"%ssavegame\\options.dat",&g_install_path);
  local_14 = crt_fopen(local_120,"rb");
  if (local_14 != 0) {
    crt_fread(&local_1c,4,1,local_14);
    if (local_1c != 0x41322314) {
      local_18 = 1;
    }
    else {
      crt_fread(&g_help_saved_flag,4,1,local_14);
      crt_fread(&g_help_gouraud_on,4,1,local_14);
      crt_fread(&g_help_saved_render_flags,4,1,local_14);
      crt_fread(&g_help_saved_menu_enabled,4,1,local_14);
      crt_fread(&g_help_bindings,4,0x10,local_14);
      crt_fread(&local_1c,4,1,local_14);
      if (local_1c != 0x41322314) {
        local_18 = 1;
      }
    }
    crt_fclose(local_14);
  }
  if (local_18 != 0) {
    crt_sprintf(local_220,"%s is unreadable.  Please delete it before retrying.",local_120);
    mono_print("%s\n",local_220);
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\help.cpp",0x6d7);
    sttng_fatal_error(0,local_220,config_error_exit_code());
  }
  g_space_init_flag_a = g_help_saved_flag;
  g_stars_disabled = (uint)(g_help_gouraud_on == 0);
  g_combat_model_render_flags = g_help_saved_render_flags;
  for (local_20 = 0; local_20 < *(uint *)g_combat_state; local_20++) {
    *(undefined4 *)
     (*(int *)(*(int *)(*(int *)(&g_combat_state->field_0x10 + local_20 * 4) + 0xc4) + 0x18) + 4) = g_help_saved_render_flags;
  }
  return;
}

/** @brief Formats a message with one string. */
void help_format_string(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  crt_sprintf(param_1,param_2,param_3);
  return;
}

/** @brief Formats a message with one float. */
void help_format_float(undefined4 param_1,undefined4 param_2,float param_3)

{
  crt_sprintf(param_1,param_2,(double)param_3);
  return;
}

/** @brief Formats a message with one integer. */
void help_format_int(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  crt_sprintf(param_1,param_2,param_3);
  return;
}

/** @brief Shuts the renderer and the display down and ends the program with code 1. */
void help_fatal_exit(void)

{
  lib3d_shutdown();
  mouse_reset();
  display_shutdown();
  timer_remove();
  crt_exit(1);
  return;
}

/** @brief Configures the 3D renderer viewport dimensions and framebuffer pointer.
 *  @note [asm] DOS VA 0x9a6cf, 117 bytes. */
void help_setup_viewport(void)
{
  g_screen_bpp = 1;
  g_colour_mode = 0;
  g_screen_pitch = 0x280;
  g_canvas_width = g_view_width;
  g_canvas_height = g_view_height;
  *(undefined4 *)&g_screen_aspect = 0;
  g_help_view_scale_hi = 0x3ff00000;
  g_screen_pixels = *(int *)&(*(char **)&g_frame_buffer) + g_viewport_pixel_offset;
  if (zbuf_alloc() != 0) {
    help_fatal_exit();
  }
}
