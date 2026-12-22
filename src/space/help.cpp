/** @file help.cpp */

#define NOPROTO_help_97f53
#define NOPROTO_help_could_save
#define NOPROTO_help_9a5dd
#define NOPROTO_help_9a6a0
#define NOPROTO_f1_help_screen
#define NOPROTO_help_98042
#define NOPROTO_help_98288
#define NOPROTO_help_run_flight_preview
#define NOPROTO_help_99555
#define NOPROTO_help_9980f
#define NOPROTO_help_99c17
#define NOPROTO_help_996e9
#define NOPROTO_help_error_duplicates_allowed
#define NOPROTO_help_gouraud_shading_off
#define NOPROTO_help_9a387
#define NOPROTO_help_9a6cf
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
#include "mouse_poll.h"

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Shadow VGA palette, 256 x 3 bytes (0x300). [asm] Was Ghidra DAT_0020f6e8 (DOS 0x20f6e8). */
#define g_palette (DAT_0020f6e8)

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] Was Ghidra DAT_00210924 (DOS 0x210924). */
#define g_space_env_a (DAT_00210924)

/** Value copied into the sub-record at +0xc. [inf] Was Ghidra DAT_0021092c (DOS 0x21092c). */
#define g_space_env_c (DAT_0021092c)

/** Cleared during space initialisation. [inf] Was Ghidra DAT_00210e08 (DOS 0x210e08). */
#define g_space_init_flag_a (DAT_00210e08)

/** Flag required (with Combat +4 set) before the space menu is drawn. [inf] Was Ghidra DAT_00167f91 (DOS 0x167f91). */
#define g_space_menu_enabled (DAT_00167f91)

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

/** Byte flag set when the menu needs redrawing. [inf] Was Ghidra DAT_00210d95 (DOS 0x210d95). */
#define g_menu_dirty (DAT_00210d95)

/** Cheat enable flag, copied from g_flight_latch_a state. [inf] Was Ghidra DAT_0020fb70 (DOS 0x20fb70). */
#define g_cheat_enabled (DAT_0020fb70)

/** Index of the cheat word being matched (-1 = none). [inf] Was Ghidra DAT_0010332c (DOS 0x10332c). */
#define g_cheat_match_index (DAT_0010332c)

/** Base render flags for combat ship models (second model ORs 0x3b00). [inf] Was Ghidra DAT_00211388 (DOS 0x211388). */
#define g_combat_model_render_flags (DAT_00211388)

/** Flag block; byte +3 is the 'class 10 ship present' flag. [inf] Was Ghidra DAT_002113fd (DOS 0x2113fd). */
#define g_geoload_flag_block (DAT_002113fd)

/** 0x21-byte scanner line buffer (previous copy). [inf] Was Ghidra DAT_0020f9c7 (DOS 0x20f9c7). */
#define g_scanner_line_prev (DAT_0020f9c7)

/** Constant 0x3abf stored by spcutil_84ec5. [inf] Was Ghidra DAT_001683a4 (DOS 0x1683a4). */
#define g_space_init_const (DAT_001683a4)

/** Loaded WARNINGC sample played by the help/flight preview. [dec] Was Ghidra DAT_00211498 (DOS 0x211498). */
#define g_warning_sample (DAT_00211498)

/** Copy of g_space_env_c made by f1_help_screen. [inf] Was Ghidra DAT_0021149c (DOS 0x21149c). */
#define g_help_env_c (DAT_0021149c)

/** Copy of g_space_env_a made by f1_help_screen. [inf] Was Ghidra DAT_002114a0 (DOS 0x2114a0). */
#define g_help_env_a (DAT_002114a0)

/** Working copy of the key binding slots (16 dwords). [inf] Was Ghidra DAT_00211404 (DOS 0x211404). */
#define g_help_bindings (DAT_00211404)

/** Default key binding slots (16 dwords). [inf] Was Ghidra DAT_001680f4 (DOS 0x1680f4). */
#define g_help_bindings_default (DAT_001680f4)

/** Cleared by key_to_binding_slot. [inf] Was Ghidra DAT_002113e0 (DOS 0x2113e0). */
#define g_binding_slot_pending (DAT_002113e0)

/** Index of the ship shown in the flight preview. [inf] Was Ghidra DAT_00211494 (DOS 0x211494). */
#define g_help_ship_index (DAT_00211494)

/** Value read from that ship's record in the flight preview. [inf] Was Ghidra DAT_00211490 (DOS 0x211490). */
#define g_help_ship_value (DAT_00211490)

/** 0x40-byte backup of the key binding slots. [inf] Was Ghidra DAT_00211444 (DOS 0x211444). */
#define g_help_bindings_backup (DAT_00211444)

/** Saved copy of g_space_init_flag_a. [inf] Was Ghidra DAT_00211488 (DOS 0x211488). */
#define g_help_saved_flag (DAT_00211488)

/** Gouraud shading on (1) when g_gouraud_disabled is 0. [inf] Was Ghidra DAT_00168384 (DOS 0x168384). */
#define g_help_gouraud_on (DAT_00168384)

/** Non-zero when Gouraud shading is disabled. [inf] Was Ghidra DAT_00210e48 (DOS 0x210e48). */
#define g_gouraud_disabled (DAT_00210e48)

/** Saved copy of g_combat_model_render_flags. [inf] Was Ghidra DAT_0021148c (DOS 0x21148c). */
#define g_help_saved_render_flags (DAT_0021148c)

/** Saved copy of g_space_menu_enabled. [inf] Was Ghidra DAT_00211484 (DOS 0x211484). */
#define g_help_saved_menu_enabled (DAT_00211484)

/** Flag cleared by the help screens. [inf] Was Ghidra DAT_00168388 (DOS 0x168388). */
#define g_help_flag_388 (DAT_00168388)

/** Game-clock deadline used by help_99c17. [inf] Was Ghidra DAT_002113e4 (DOS 0x2113e4). */
#define g_help_deadline (DAT_002113e4)

/** Per-slot game-clock deadlines (dword array). [inf] Was Ghidra DAT_002113e8 (DOS 0x2113e8). */
#define g_help_deadlines (DAT_002113e8)

/** Help flight-preview viewport enabled flag. [inf] Was Ghidra DAT_002114b8 (DOS 0x2114b8). */
#define g_help_view_enabled (DAT_002114b8)

/** Help viewport left. [inf] Was Ghidra DAT_002114bc (DOS 0x2114bc). */
#define g_help_view_x (DAT_002114bc)

/** Help viewport width (0x280 = 640). [inf] Was Ghidra DAT_002114c0 (DOS 0x2114c0). */
#define g_help_view_width (DAT_002114c0)

/** Help viewport icon width (g_menu_icon_w). [inf] Was Ghidra DAT_002114c4 (DOS 0x2114c4). */
#define g_help_view_icon_w (DAT_002114c4)

/** Help viewport icon height (g_menu_icon_h). [inf] Was Ghidra DAT_002114c8 (DOS 0x2114c8). */
#define g_help_view_icon_h (DAT_002114c8)

/** Low dword of the double scale 1.0. [inf] Was Ghidra DAT_002114b0 (DOS 0x2114b0). */
#define g_help_view_scale_lo (DAT_002114b0)

/** High dword (0x3ff00000) of the double scale 1.0. [inf] Was Ghidra DAT_002114b4 (DOS 0x2114b4). */
#define g_help_view_scale_hi (DAT_002114b4)

/** Framebuffer address of the help viewport. [inf] Was Ghidra DAT_002114ac (DOS 0x2114ac). */
#define g_help_view_framebuffer (DAT_002114ac)

extern "C" {
struct Object3D;
void vec_to_renderer(float *out, float *in);
void object_set_angles(Object3D *object, int x, int y, int z);
void object_draw(Object3D *object);
void lib3d_frame_begin(void);
void lib3d_bcd68(void);
void screen_double(void);
}
int runtime_b0b03(...);
int runtime_b0d1e(...);
int runtime_b0f7e(...);
int runtime_b1123(...);
int runtime_b1bbd(...);
int runtime_bccf8(...);
void help_97f53(void);
void help_could_save(void);
void help_9a5dd(undefined4 param_1,undefined4 param_2,float param_3);
void help_9a6a0(void);

int runtime_b0dcd(...);
int runtime_b966c(...);
int runtime_b9744(...);
int runtime_bcc68(...);
void f1_help_screen(void);
void help_98042(void);
void help_98288(void);
undefined1 help_9980f(int mouse_state);
void help_99c17(int mouse_state);
void help_run_flight_preview(void);
void help_99555(int param_1,Menu *param_2,Menu *param_3,unsigned char param_4);
void units_control_audio(char *res, int mode, int speaker, unsigned char prio, int vol);
void help_996e9(void);
bool help_error_duplicates_allowed(void);
void help_gouraud_shading_off(void);
void help_9a387(void);
void help_9a6cf(void);

void f1_help_screen(void)

{
  undefined1 local_314 [768];
  undefined4 local_14;
  
  if (!!(g_menu_dirty)) {
    local_14 = g_game_clock;
    awayteam_save_draw_state();
    awayteam_select_font(0);
    g_cheat_enabled = 0;
    memcpy(local_314,&g_palette,0x300);
    g_warning_sample = (undefined4)((Menu *)sound_load_sample("WARNINGC.MAC",0,0));
    g_help_env_c = g_space_env_c;
    g_help_env_a = g_space_env_a;
    awayteam_set_text_colors(0xad,0xa9);
    help_98042();
    memset(&g_scanner_line_prev,0,0x21);
    cpputils_show_palette();
    units_control_audio(0,3,8,0,shiploop_get_dat_102ac4());
    help_run_flight_preview();
    units_control_audio(0,3,8,0,shiploop_get_dat_102ac4());
    help_996e9();
    awayteam_restore_draw_state();
    sound_free_sample(g_warning_sample);
    memcpy(&g_palette,local_314,0x300);
    g_game_clock = local_14;
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x146678.
 *  @note DOS VA 0x97f53, 66 bytes. */
void help_97f53(void)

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
undefined * help_97fec(int param_1)
{
  uint idx;

  for (idx = 0; idx < 0x4a; idx++) {
    if (*(int *)(&g_help_bindings_default + idx * 4) == param_1) {
      return (&PTR_DAT_0016821c)[idx];
    }
  }
  return (undefined *)0;
}

void help_98042(void)

{
  int local_28;
  uint local_2c;
  int *local_18;
  void *pvVar1;
  int local_20;
  int local_1c;
  int local_14;

  {
  int local_24;

  pvVar1 = util_alloc_zeroed(0xb8,"..\\space\\help.cpp",0x214);
  if (pvVar1 != (void *)0x0) {
    local_18 = sprite_23ce6(pvVar1,"final.spr",0);
  }
  else {
    local_18 = (int *)0x0;
  }
  sprite_2421e(local_18,0x140,0x1a2,0x29a);
  newwins_sprite_show(local_18);
  newwins_run_window_events(&g_main_window,0);
  awayteam_update_span_bounds(0,0,0x27f,0x1df);
  if (local_18 != (int *)0x0) {
    util_free(((Menu *)sprite_destroy(local_18,0)));
  }
  cpputils_fill_rect(0x55,0x74,0x77,0x154,0xa8);
  for (local_2c = 0; local_2c < 0x11; local_2c++) {
    screen_draw_hline(local_2c * 0xe + 0x74,0x55,0xff,0xaa);
  }
  screen_draw_hline(0x74,0x55,0xff,0xaa);
  screen_draw_hline(0x154,0x55,0xff,0xaa);
  cpputils_fill_rect(399,0x80,0x222,0x10d,0);
  help_98288();
  screen_draw_vline(0x55,0x74,0x154,0xaa);
  screen_draw_vline(0xff,0x74,0x154,0xaa);
  screen_draw_vline(0x78,0x74,0x154,0xaa);
  g_menu_rect_x0 = 399;
  g_menu_rect_y0 = 0x80;
  g_menu_rect_x1 = 0x223;
  g_menu_rect_y1 = 0x10d;
  g_menu_icon_w = 0x94;
  g_menu_icon_h = 0x8d;
  g_space_init_const = 0x1418f;
  help_9a6cf();
  runtime_b966c(g_space_init_flag_a);
  runtime_b9744(0,0,0x3f800000,0x3f800000,0x3f000000,0x3f000000,0xaab);
  return;
  }
}

extern char * PTR_s_Pitch_Down_00168344;
/** @brief Redraws all 16 key-binding rows and clears the help status message line.
 *  @note [asm] DOS VA 0x98288, 252 bytes. */
void help_98288(void)
{
  undefined *label;
  int idx;
  int key;

  for (idx = 0; idx < 0x10; idx++) {
    key = (&g_help_bindings)[idx];
    label = help_97fec(key);
    if (label != (undefined *)0) {
      help_99555(idx, (Menu *)label, (Menu *)((&PTR_s_Pitch_Down_00168344)[idx]), 0);
    }
  }
  screen_draw_vline(0x55,0x74,0x154,0xaa);
  screen_draw_vline(0xff,0x74,0x154,0xaa);
  screen_draw_vline(0x78,0x74,0x154,0xaa);
  awayteam_update_span_bounds(0x55,0x74,0xff,0x154);
  cpputils_fill_rect(0x57,0x156,0xff,0x161,0);
  awayteam_update_span_bounds(0x57,0x156,0xff,0x161);
}

extern char * PTR_s_Pitch_Down_00168344;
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
  preview_ship = (int)((HelpCombatShips *)g_Combat_211380)->ships[g_help_ship_index];
  model_position = *(float **)(preview_ship + 0xc4);
  g_help_ship_value = *(uint *)(*(int *)(*(int *)(((HelpCombatShips *)g_Combat_211380)->ships[g_help_ship_index] + 0xc4) + 0x18) + 4);
  memcpy(&g_help_bindings_backup,&g_help_bindings,0x40);
  camera_position[2] = 0;
  camera_position[1] = camera_position[2];
  camera_position[0] = camera_position[1];
  vec_to_renderer(model_position, camera_position);
  object_set_angles((Object3D *)model_position, pitch, yaw, roll);
  camera_position[0] = *model_position;
  camera_position[1] = model_position[1] - *(float *)(((HelpCombatShips *)g_Combat_211380)->ships[g_help_ship_index] + 0x2c) * 1.2;
  camera_position[2] = model_position[2];
  camera_set_position(camera_position);
  camera_set_angles(0, 0, 0);
  for (index = 0; (int)index < 0x50; index++) {
    stars[index] = (util_random_below(g_menu_icon_w) + 399) * 0x10000 | util_random_below(g_menu_icon_h) + 0x80;
  }
  g_help_saved_flag = g_space_init_flag_a;
  g_help_gouraud_on = g_gouraud_disabled == 0 ? 1 : 0;
  g_help_saved_render_flags = g_combat_model_render_flags;
  g_help_saved_menu_enabled = (uint)g_space_menu_enabled;
  switch (g_help_ship_value) {
  case 0:
    g_help_flag_388 = 0;
    screen_draw_text_alias(0x1b6, 300, (Menu *)"High");
    break;
  case 0x3000:
    g_help_flag_388 = 1;
    screen_draw_text_alias(0x1b6, 300, (Menu *)"Medium");
    break;
  case 0x3800:
    g_help_flag_388 = 2;
    screen_draw_text_alias(0x1b6, 300, (Menu *)"Low");
    break;
  default:
    g_help_flag_388 = 0;
    screen_draw_text_alias(0x1b6, 300, (Menu *)"High");
    break;
  }

  help_gouraud_shading_off();
  awayteam_update_span_bounds(0x19a,0x119,0x21a,0x137);
  help_99f74(0x82,0x90,g_help_gouraud_on,"Off","On");
  help_99f74(0xac,0xba,g_help_saved_flag,"1x","2x");
  help_99f74(0xd6,0xe4,g_help_saved_menu_enabled,"Off","On");
  previous_tick = g_game_clock;
  do {
    frame_ticks = previous_tick - g_game_clock;
    frame_ticks = frame_ticks > 1 ? frame_ticks : 1;
    frame_ticks = frame_ticks < 0x123 ? frame_ticks : 0x123;
    frame_fraction = (float)frame_ticks / 291.0f;
    previous_tick = g_game_clock;
    cpputils_fill_rect(399,0x80,0x223,0x10d,0);
    awayteam_update_span_bounds(399,0x80,0x223,0x10d);
    if (g_help_gouraud_on != 0) {
      for (index = 0; (int)index < 0x50; index++) {
        column_x = (int)stars[index] >> 0x10;
        row_y = stars[index] & 0xffff;
        awayteam_3508c(column_x,row_y,0x87);
      }
    }
    if (g_help_saved_menu_enabled != 0) {
      screen_draw_image_clipped(sprite_x,0x105,*(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x21c));
      if (next_x_step_tick < (int)g_game_clock) {
        next_x_step_tick = g_game_clock + util_random_below(0x48);
        sprite_x += x_step;
        sprite_x = sprite_x > 0x197 ? sprite_x : 0x197;
        sprite_x = sprite_x < 0x21b ? sprite_x : 0x21b;
      }
      screen_draw_image_clipped(0x21e,sprite_y,*(undefined4 *)(*(int *)(g_space_env_ptr + 0xc) + 0x214));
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
    fx_7adc9(preview_ship);
    object_draw((Object3D *)model_position);
    fx_7acea(preview_ship);
    lib3d_bcd68();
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
          awayteam_set_text_colors(0xa9,0xac);
          cpputils_fill_rect(0x56,row_y + 1,column_x + -1,row_y + 0xd,0xac);
          screen_draw_text_alias(0x5a,row_y + 3,(Menu *)"????");
          awayteam_set_text_colors(0xa8,0xae);
          screen_draw_text_alias(column_x + 5,row_y + 3,(Menu *)(&PTR_s_Pitch_Down_00168344)[selected_binding]) ;
        }
        else {
          cpputils_fill_rect(0x56, row_y + 1, column_x - 1, row_y + 0xd, 0xac);
          cpputils_fill_rect(column_x + 1,row_y + 1,column_x + 0x87,row_y + 0xd,0xae);
        }
        awayteam_update_span_bounds(0x55,row_y,0xff,row_y + 0xe);
        next_flash_tick = g_game_clock + 0x48;
      }
    }
    if (mouse.active) {
      if ((int)mouse.x > 0x55 && (int)mouse.x < 0xff &&
          (int)mouse.y > 0x74 && (int)mouse.y < 0x154) {
        selected_binding = (int)mouse.y - 0x74;
        selected_binding /= 0xe;
        help_9a1f3(1);
        help_98288();
        if (selected_binding < 0 || 0x10 < selected_binding) {
          next_flash_tick = 0;
        }
        else {
          binding_label = help_97fec((&g_help_bindings)[selected_binding]);
          if (binding_label != (undefined *)0x0) {
            help_99555(selected_binding,(Menu *)(binding_label),(Menu *)((&PTR_s_Pitch_Down_00168344)[selected_binding]),(signed char)1);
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
          help_98288();
        }
      }
      help_99c17((int)&mouse);
      exit_requested = help_9980f((int)&mouse);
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
          help_9a1f3(0);
          awayteam_set_text_colors(0xa7,0);
          cpputils_fill_rect(0x57,0x15a,0xff,0x163,0);
          screen_draw_text_alias(0x57,0x15a,(Menu *)"ERROR: F1 cannot be reassigned.");
          awayteam_update_span_bounds(0x55,0x74,0xff,0x168);
          break;
        }
        if (command == (undefined *)0x100) {
          help_9a1f3(0);
          awayteam_set_text_colors(0xa7,0);
          cpputils_fill_rect(0x57,0x15a,0xff,0x163,0);
          screen_draw_text_alias(0x57,0x15a,(Menu *)"ERROR: ESC cannot be reassigned.");
          awayteam_update_span_bounds(0x55,0x74,0xff,0x168);
          break;
        }
        if (command == *(undefined **)(&g_help_bindings_default + index * 4)) {
          (&g_help_bindings)[selected_binding] = (undefined4)(command);
          help_98288();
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
          if (g_help_ship_index >= ((HelpCombatShips *)g_Combat_211380)->ship_count) {
            g_help_ship_index = 0;
          }
          preview_ship = (int)((HelpCombatShips *)g_Combat_211380)->ships[g_help_ship_index];
          model_position = *(float **)(preview_ship + 0xc4);
          *(undefined4 *)(((int *)model_position)[6] + 4) = g_help_saved_render_flags;
          if (0x2000 <= *(int *)(((HelpCombatShips *)g_Combat_211380)->ships[g_help_ship_index] + 0x110)) {
            HelpMeshPart *mesh_part;

            mesh_part = 0;
            mesh_part = *(HelpMeshPart **)(*(int *)(((int *)model_position)[6] + 8) + 0xc);
            for (index = 0;
                (int)index < *(int *)(((HelpCombatShips *)g_Combat_211380)->ships[g_help_ship_index] + 0x118);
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
          camera_position[1] = model_position[1] - *(float *)(((HelpCombatShips *)g_Combat_211380)->ships[g_help_ship_index] + 0x2c ) * 1.2;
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
          for (index = 0; index < ((HelpCombatShips *)g_Combat_211380)->ship_count; index++) {
            *(uint *)(*(int *)(*(int *)(((HelpCombatShips *)g_Combat_211380)->ships[index] +
                                       0xc4) + 0x18) + 4) = g_help_ship_value;
          }
          break;
        default:
          break;
        }
        if (redraw_selection != 0) {
          help_9a1f3(1);
          help_98288();
          binding_label = help_97fec((&g_help_bindings)[selected_binding]);
          if (binding_label != (undefined *)0x0) {
            help_99555(selected_binding,(Menu *)(binding_label),(Menu *)((&PTR_s_Pitch_Down_00168344)[selected_binding]),(signed char)1);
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
    sprite_2769f();
    audio_756a4();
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
      spawn_index = (*(int *)g_Combat_211380)++;
      ((HelpCombatShips *)g_Combat_211380)->ships[spawn_index] = geoload_create_combat_ship(10,0x5000,"BX.BIN",spawn_index);
      if (spawn_index == 0) {
        scanner_92bc8(spawn_index,"Hey, Mike Rhing. How\'s Florida?");
      }
      if (spawn_index == 6) {
        scanner_92bc8(spawn_index,"Every picture tells a lie.");
        scanner_92bc8(spawn_index,"Polygonal problems attributed to Steve Speer.");
      }
      geoload_place_ship(((HelpCombatShips *)g_Combat_211380)->ships[spawn_index],spawn_position);
    }
  } while (!exit_requested);
}

/** @brief Draws one key-binding row in normal or highlighted style.
 *  @note [asm] DOS VA 0x99555, 404 bytes. */
void help_99555(int param_1,Menu *param_2,Menu *param_3,unsigned char param_4)
{
  int col_x;
  int row_y;

  row_y = param_1 * 0xe + 0x74;
  col_x = 0x78;
  if (param_4) {
    cpputils_fill_rect(0x55, row_y, col_x - 1, row_y + 0xe, 0xac);
    cpputils_fill_rect(col_x, row_y, col_x + 0x87, row_y + 0xe, 0xae);
    awayteam_set_text_colors(0xa9, 0xac);
    screen_draw_text_alias(0x5a, row_y + 3, param_2);
    awayteam_set_text_colors(0xa8, 0xae);
    screen_draw_text_alias(col_x + 5, row_y + 3, param_3);
  }
  else {
    cpputils_fill_rect(0x55, row_y, col_x - 1, row_y + 0xe, 0xa8);
    cpputils_fill_rect(col_x, row_y, col_x + 0x87, row_y + 0xe, 0xa9);
    awayteam_set_text_colors(0xac, 0xa8);
    screen_draw_text_alias(0x5a, row_y + 3, param_2);
    awayteam_set_text_colors(0xad, 0xa9);
    screen_draw_text_alias(col_x + 5, row_y + 3, param_3);
  }
  screen_draw_hline(row_y, 0x55, 0xff, 0xaa);
  screen_draw_hline(row_y + 0xe, 0x55, 0xff, 0xaa);
}

void help_996e9(void)

{
  if (*(signed char *)(g_space_env_ptr + 0x74) != (signed char)'\0') {
    g_menu_rect_x0 = 0x13f;
    g_menu_rect_y0 = 0x17;
    g_menu_rect_x1 = 0x27f;
    g_menu_rect_y1 = 0xf3;
    g_menu_icon_w = 0x140;
    g_menu_icon_h = 0xdc;
    g_space_init_const = 0x3abf;
    help_9a6cf();
    runtime_b966c(g_space_init_flag_a);
    runtime_b9744(0,0,0x3f800000,0x3f800000,0x3f000000,0x3f000000,0xaab);
  }
  else {
    g_menu_rect_x0 = 0;
    g_menu_rect_y0 = 0x13;
    g_menu_rect_x1 = 0x280;
    g_menu_rect_y1 = 0x128;
    g_menu_icon_w = 0x281;
    g_menu_icon_h = 0x116;
    g_space_init_const = 0x2f80;
    help_9a6cf();
    runtime_b966c(g_space_init_flag_a);
    runtime_b9744(0,0,0x3f800000,0x3f800000,0x3f000000,0x3f000000,0xaab);
  }
  ai_77265();
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x14812c.
 *  @note DOS VA 0x9980f, 583 bytes. */
undefined1 help_9980f(int param_1)

{
  uint local_1c;
  uint local_18;
  undefined1 local_14;
  
  if ((*(int *)(param_1 + 0x10) < 0x166) || (0x18a < *(int *)(param_1 + 0x10))) {
    local_14 = 0;
  }
  else if (((*(int *)(param_1 + 0xc) > 0x56) && (0xcd >= *(int *)(param_1 + 0xc)))) {
    for (local_18 = 0; local_18 < *(uint *)g_Combat_211380; local_18 = local_18 + 1) {
      *(undefined4 *)
       (*(int *)(*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_18 * 4) + 0xc4) + 0x18) + 4) = 0;
    }
    for (local_18 = 0; (int)local_18 < 0x10; local_18 = local_18 + 1) {
      (&g_help_bindings)[local_18] = *(undefined4 *)(&g_help_bindings_default + local_18 * 4);
    }
    g_space_init_flag_a = 0;
    g_gouraud_disabled = 0;
    g_combat_model_render_flags = 0;
    g_space_menu_enabled = 1;
    help_9a1f3(2);
    help_could_save();
    local_14 = 1;
  }
  else {
    if (((*(int *)(param_1 + 0xc) > 0x103) && (0x17a >= *(int *)(param_1 + 0xc)))) {
      memcpy(&g_help_bindings,&g_help_bindings_backup,0x40);
      for (local_18 = 0; local_18 < *(uint *)g_Combat_211380; local_18 = local_18 + 1) {
        *(undefined4 *)
         (*(int *)(*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_18 * 4) + 0xc4) + 0x18) + 4) = g_help_ship_value;
      }
      help_9a1f3(2);
      local_14 = 1;
    }
    else {
      if (((*(int *)(param_1 + 0xc) > 0x1b3) && (0x229 >= *(int *)(param_1 + 0xc)))) {
        if (help_error_duplicates_allowed()) {
          local_14 = 0;
        }
        else {
          for (local_18 = 0; local_18 < *(uint *)g_Combat_211380; local_18 = local_18 + 1) {
            *(undefined4 *)
             (*(int *)(*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_18 * 4) + 0xc4) + 0x18 ) + 4) = g_help_saved_render_flags;
          }
          g_space_init_flag_a = g_help_saved_flag;
          local_1c = (uint)(g_help_gouraud_on == 0);
          g_gouraud_disabled = local_1c;
          g_combat_model_render_flags = g_help_saved_render_flags;
          g_space_menu_enabled = (undefined1)g_help_saved_menu_enabled;
          help_9a1f3(2);
          help_could_save();
          local_14 = 1;
        }
      }
      else {
        local_14 = 0;
      }
    }
  }
  return local_14;
}

/** @brief Checks the 16 key bindings for duplicates, highlighting any conflicting pair.
 *  @note [asm] DOS VA 0x99a56, 221 bytes. */
bool help_error_duplicates_allowed(void)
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
    help_9a1f3(0);
    help_99b33(i);
    help_99b33(j);
    awayteam_set_text_colors(0xa7, 0);
    screen_draw_text_alias(0x57, 0x15a, (Menu *)"ERROR: Duplicates not allowed.");
    awayteam_update_span_bounds(0x55, 0x74, 0xff, 0x168);
    return 1;
  }
  return 0;
}

extern char * PTR_s_Pitch_Down_00168344;
/** @brief Highlights a key-binding row in error colors to flag a duplicate binding.
 *  @note [asm] DOS VA 0x99b33, 228 bytes. */
void help_99b33(int param_1)
{
  Menu *label;
  int col_x;
  int row_y;
  int key;

  key = (&g_help_bindings)[param_1];
  label = (Menu *)help_97fec(key);
  row_y = param_1 * 0xe + 0x74;
  col_x = 0x78;
  cpputils_fill_rect(0x56, row_y + 1, col_x - 1, row_y + 0xd, 0xa2);
  cpputils_fill_rect(col_x + 1, row_y + 1, col_x + 0x87, row_y + 0xd, 0xa7);
  awayteam_set_text_colors(0xa4, 0xa2);
  screen_draw_text_alias(0x5a, row_y + 3, label);
  awayteam_set_text_colors(0xa2, 0xa7);
  screen_draw_text_alias(col_x + 5, row_y + 3, (Menu *)(&PTR_s_Pitch_Down_00168344)[param_1]);
}

void help_99c17(int param_1)

{
  undefined4 *puVar1;
  uint local_18;
  int local_14;

  if (g_help_deadline - g_game_clock > 0) {
    local_14 = g_help_deadline - g_game_clock;
  }
  else {
    local_14 = -(g_help_deadline - g_game_clock);
  }
  if (0x110d < local_14) {
    g_help_deadline = g_game_clock;
  }
  if (((*(int *)(param_1 + 0xc) > 0x116) && (0x173 >= *(int *)(param_1 + 0xc)))) {
    local_18 = (uint)(0x144 < *(int *)(param_1 + 0xc));
    if ((0x82 < *(int *)(param_1 + 0x10)) && (*(int *)(param_1 + 0x10) < 0x90)) {
      g_help_gouraud_on = local_18;
      help_9a1f3(1);
      help_99f74(0x82,0x90,local_18,"Off","On");
      if (g_help_gouraud_on != 0) {
        sound_cue_play(0xc,0);
      }
      else {
        sound_cue_play(0xd,0);
      }
    }
    if ((0xac < *(int *)(param_1 + 0x10)) && (*(int *)(param_1 + 0x10) < 0xba)) {
      g_help_saved_flag = local_18;
      help_9a1f3(1);
      runtime_b966c(g_help_saved_flag);
      help_99f74(0xac,0xba,local_18,"1x","2x");
    }
    if ((0xd6 < *(int *)(param_1 + 0x10)) && (*(int *)(param_1 + 0x10) < 0xe4)) {
      g_help_saved_menu_enabled = local_18;
      help_9a1f3(1);
      help_99f74(0xd6,0xe4,local_18,"Off","On");
    }
  }
  else if ((0x19a < *(int *)(param_1 + 0xc)) && ((((*(int *)(param_1 + 0xc) < 0x21a && (0x119 < *(int *)(param_1 + 0x10))) && (*(int *)(param_1 + 0x10) < 0x137)) && (g_help_deadline <= g_game_clock)))) {
    help_9a1f3(1);
    puVar1 = (undefined4 *) (*(int *)(*(int *)(*(int *)(&g_Combat_211380->field_0x10 + g_help_ship_index * 4) + 0xc4) + 0x18) + 4);
    g_help_deadline = g_game_clock + 0x48;
    g_help_flag_388 = g_help_flag_388 + 1;
    if (2 < (int)g_help_flag_388) {
      g_help_flag_388 = 0;
    }
    cpputils_fill_rect(0x19b,0x12a,0x219,0x136,0xa9);
    awayteam_set_text_colors(0xad,0xa9);
    switch (g_help_flag_388) {
      case 0:
        screen_draw_text_alias(0x1b6,300,(Menu *)"High");
        g_help_saved_render_flags = 0;
        *puVar1 = 0;
        break;
      case 1:
        screen_draw_text_alias(0x1b6,300,(Menu *)"Medium");
        g_help_saved_render_flags = 0x3000;
        *puVar1 = 0x3000;
        break;
      case 2:
        screen_draw_text_alias(0x1b6,300,(Menu *)"Low");
        g_help_saved_render_flags = 0x3800;
        *puVar1 = 0x3800;
        break;
    }
    awayteam_update_span_bounds(0x19a,0x119,0x21a,0x137);
    help_gouraud_shading_off();
  }
  return;
}

void help_99f74(int param_1,int param_2,int param_3,Menu *param_4,Menu *param_5)

{
  cpputils_fill_rect(0x117,param_1 + 1,0x173,param_2 + -1,0xa8);
  if (param_3 != 0) {
    cpputils_fill_rect(0x145,param_1 + 1,0x173,param_2 + -1,0xa9);
    awayteam_set_text_colors(0xac,0xa8);
    screen_draw_text_alias(0x11e,param_1 + 3,param_4);
    awayteam_set_text_colors(0xad,0xa9);
    screen_draw_text_alias(0x14c,param_1 + 3,param_5);
  }
  else {
    cpputils_fill_rect(0x117,param_1 + 1,0x143,param_2 + -1,0xa9);
    awayteam_set_text_colors(0xac,0xa8);
    screen_draw_text_alias(0x14c,param_1 + 3,param_5);
    awayteam_set_text_colors(0xad,0xa9);
    screen_draw_text_alias(0x11e,param_1 + 3,param_4);
  }
  screen_draw_vline(0x144,param_1,param_2,0xaa);
  awayteam_update_span_bounds(0x116,param_1,0x174,param_2);
  return;
}

/** @brief Displays the Gouraud shading and texture mapping status for the current detail preset.
 *  @note [asm] DOS VA 0x9a0cc, 295 bytes. */
void help_gouraud_shading_off(void)
{
  awayteam_set_text_colors(0xac,0);
  cpputils_fill_rect(0x193,0x13c,0x21d,0x152,0xa8);
  switch (g_help_flag_388) {
  case 0:
    screen_draw_text_alias(0x198,0x13c,(Menu *)"Gouraud Shading On");
    screen_draw_text_alias(0x198,0x148,(Menu *)"Texture Mapping On");
    break;
  case 1:
    screen_draw_text_alias(0x198,0x13c,(Menu *)"Gouraud Shading On");
    screen_draw_text_alias(0x198,0x148,(Menu *)"Texture Mapping Off");
    break;
  case 2:
    screen_draw_text_alias(0x198,0x13c,(Menu *)"Gouraud Shading Off");
    screen_draw_text_alias(0x198,0x148,(Menu *)"Texture Mapping Off");
    break;
  }
  awayteam_update_span_bounds(0x193,0x13c,0x21d,0x153);
}

/** @brief Plays a debounced help-screen UI sound cue by slot index.
 *  @note [asm] DOS VA 0x9a1f3, 132 bytes. */
void help_9a1f3(int param_1)
{
  if (*(int *)(&g_help_deadlines + param_1 * 4) < (int)g_game_clock) {
    units_control_audio((char *)(&g_warning_sample)[param_1],1,8,0,shiploop_get_dat_102ac4());
    *(int *)(&g_help_deadlines + param_1 * 4) = g_game_clock + 0x48;
  }
  else if (*(int *)(&g_help_deadlines + param_1 * 4) - (int)g_game_clock > 0x48) {
    *(undefined4 *)(&g_help_deadlines + param_1 * 4) = 0;
  }
}

void help_could_save(void)

{
  undefined1 local_118 [256];
  int local_18;
  undefined4 local_14;
  
  local_14 = 0x41322314;
  runtime_b0b03(local_118,"%ssavegame\\options.dat",&g_install_path);
  local_18 = runtime_b0d1e(local_118,"wb");
  if (local_18 != 0) {
    runtime_b1123(&local_14,4,1,local_18);
    runtime_b1123(&g_help_saved_flag,4,1,local_18);
    runtime_b1123(&g_help_gouraud_on,4,1,local_18);
    runtime_b1123(&g_help_saved_render_flags,4,1,local_18);
    runtime_b1123(&g_help_saved_menu_enabled,4,1,local_18);
    runtime_b1123(&g_help_bindings,4,0x10,local_18);
    runtime_b1123(&local_14,4,1,local_18);
    runtime_b0f7e(local_18);
  }
  else {
    mono_print("Could not save to %s\n",local_118);
  }
  return;
}

void help_9a387(void)

{
  undefined1 local_220 [256];
  undefined1 local_120 [256];
  uint local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_18 = 0;
  runtime_b0b03(local_120,"%ssavegame\\options.dat",&g_install_path);
  local_14 = runtime_b0d1e(local_120,"rb");
  if (local_14 != 0) {
    runtime_b0dcd(&local_1c,4,1,local_14);
    if (local_1c != 0x41322314) {
      local_18 = 1;
    }
    else {
      runtime_b0dcd(&g_help_saved_flag,4,1,local_14);
      runtime_b0dcd(&g_help_gouraud_on,4,1,local_14);
      runtime_b0dcd(&g_help_saved_render_flags,4,1,local_14);
      runtime_b0dcd(&g_help_saved_menu_enabled,4,1,local_14);
      runtime_b0dcd(&g_help_bindings,4,0x10,local_14);
      runtime_b0dcd(&local_1c,4,1,local_14);
      if (local_1c != 0x41322314) {
        local_18 = 1;
      }
    }
    runtime_b0f7e(local_14);
  }
  if (local_18 != 0) {
    runtime_b0b03(local_220,"%s is unreadable.  Please delete it before retrying.",local_120);
    mono_print("%s\n",local_220);
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\help.cpp",0x6d7);
    sttng_fatal_error(0,local_220,config_error_exit_code());
  }
  g_space_init_flag_a = g_help_saved_flag;
  g_gouraud_disabled = (uint)(g_help_gouraud_on == 0);
  g_combat_model_render_flags = g_help_saved_render_flags;
  for (local_20 = 0; local_20 < *(uint *)g_Combat_211380; local_20++) {
    *(undefined4 *)
     (*(int *)(*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_20 * 4) + 0xc4) + 0x18) + 4) = g_help_saved_render_flags;
  }
  return;
}

void help_9a5b8(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  runtime_b0b03(param_1,param_2,param_3);
  return;
}

void help_9a5dd(undefined4 param_1,undefined4 param_2,float param_3)

{
  runtime_b0b03(param_1,param_2,(double)param_3);
  return;
}

void help_9a607(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  runtime_b0b03(param_1,param_2,param_3);
  return;
}

void help_9a6a0(void)

{
  runtime_bccf8();
  awayteam_35490();
  awayteam_342db();
  awayteam_3585e();
  runtime_b1bbd(1);
  return;
}

#define PTR_DAT_0010534c (*(char **)&PTR_DAT_0010534c)
/** @brief Configures the 3D renderer viewport dimensions and framebuffer pointer.
 *  @note [asm] DOS VA 0x9a6cf, 117 bytes. */
void help_9a6cf(void)
{
  g_help_view_enabled = 1;
  g_help_view_x = 0;
  g_help_view_width = 0x280;
  g_help_view_icon_w = g_menu_icon_w;
  g_help_view_icon_h = g_menu_icon_h;
  *(undefined4 *)&g_help_view_scale_lo = 0;
  g_help_view_scale_hi = 0x3ff00000;
  g_help_view_framebuffer = *(int *)&PTR_DAT_0010534c + g_space_init_const;
  if (runtime_bcc68() != 0) {
    help_9a6a0();
  }
}
#undef PTR_DAT_0010534c
