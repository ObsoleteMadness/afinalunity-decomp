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
void help_99555(int param_1,Menu *param_2,Menu *param_3,undefined4 param_4);
void help_996e9(void);
bool help_error_duplicates_allowed(void);
void help_gouraud_shading_off(void);
void help_9a387(void);
void help_9a6cf(void);

void f1_help_screen(void)

{
  undefined1 local_314 [768];
  undefined4 local_14;
  
  if (!!(DAT_00210d95)) {
    local_14 = g_game_clock;
    awayteam_save_draw_state();
    awayteam_select_font(0);
    DAT_0020fb70 = 0;
    memcpy(local_314,&DAT_0020f6e8,0x300);
    DAT_00211498 = (undefined4)((Menu *)sound_load_sample("WARNINGC.MAC",0,0));
    DAT_0021149c = DAT_0021092c;
    DAT_002114a0 = DAT_00210924;
    awayteam_set_text_colors(0xad,0xa9);
    help_98042();
    memset(&DAT_0020f9c7,0,0x21);
    cpputils_148f8();
    units_control_audio(0,3,8,0,shiploop_get_dat_102ac4());
    help_run_flight_preview();
    units_control_audio(0,3,8,0,shiploop_get_dat_102ac4());
    help_996e9();
    awayteam_restore_draw_state();
    sound_free_sample(DAT_00211498);
    memcpy(&DAT_0020f6e8,local_314,0x300);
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
    (&DAT_00211404)[local_14] = *(undefined4 *)(&DAT_001680f4 + local_14 * 4);
  }
  return;
}

int key_to_binding_slot(int param_1)

{
  DAT_002113e0 = 0;
  while( true ) {
    if (0xf < DAT_002113e0) {
      return -1;
    }
    if ((&DAT_00211404)[DAT_002113e0] == param_1) break;
    DAT_002113e0 = DAT_002113e0 + 1;
  }
  return DAT_002113e0;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x146714.
 *  @note DOS VA 0x97fec, 86 bytes. */
undefined * help_97fec(int param_1)

{
  uint local_14;
  
  local_14 = 0;
  while( true ) {
    if (0x49 < local_14) {
      return (undefined *)0x0;
    }
    if (*(int *)(&DAT_001680f4 + local_14 * 4) == param_1) break;
    local_14 = local_14 + 1;
  }
  return (&PTR_DAT_0016821c)[local_14];
}

void help_98042(void)

{
  Menu *self;
  void *pvVar1;
  uint local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  int *local_18;
  int local_14;
  
  pvVar1 = util_alloc_zeroed(0xb8,"..\\space\\help.cpp",0x214);
  if (pvVar1 != (void *)0x0) {
    local_18 = sprite_23ce6(pvVar1,"final.spr",0);
  }
  else {
    local_18 = (int *)0x0;
  }
  sprite_2421e(local_18,0x140,0x1a2,0x29a);
  newwins_20d30(local_18);
  newwins_run_window_events(&DAT_0018aa44,0);
  awayteam_update_span_bounds(0,0,0x27f,0x1df);
  if (local_18 != (int *)0x0) {
    self = (Menu *)sprite_destroy(local_18,0);
    util_free(self);
  }
  cpputils_fill_rect(0x55,0x74,0x77,0x154,0xa8);
  for (local_2c = 0; local_2c < 0x11; local_2c++) {
    awayteam_35106(local_2c * 0xe + 0x74,0x55,0xff,0xaa);
  }
  awayteam_35106(0x74,0x55,0xff,0xaa);
  awayteam_35106(0x154,0x55,0xff,0xaa);
  cpputils_fill_rect(399,0x80,0x222,0x10d,0);
  help_98288();
  awayteam_350ce(0x55,0x74,0x154,0xaa);
  awayteam_350ce(0xff,0x74,0x154,0xaa);
  awayteam_350ce(0x78,0x74,0x154,0xaa);
  DAT_0016838c = 399;
  DAT_00168390 = 0x80;
  DAT_00168394 = 0x223;
  DAT_00168398 = 0x10d;
  DAT_0016839c = 0x94;
  DAT_001683a0 = 0x8d;
  DAT_001683a4 = 0x1418f;
  help_9a6cf();
  runtime_b966c(DAT_00210e08);
  runtime_b9744(0,0,0x3f800000,0x3f800000,0x3f000000,0x3f000000,0xaab);
  return;
}

extern char * PTR_s_Pitch_Down_00168344;
void help_98288(void)

{
  int local_1c;
  int local_18;
  undefined *local_14;
  
  for (local_18 = 0; local_18 < 0x10; local_18++) {
    local_14 = help_97fec((&DAT_00211404)[local_18]);
    if (local_14 != (undefined *)0x0) {
      help_99555(local_18,(Menu *)(local_14),(Menu *)((&PTR_s_Pitch_Down_00168344)[local_18]),0);
    }
  }
  awayteam_350ce(0x55,0x74,0x154,0xaa);
  awayteam_350ce(0xff,0x74,0x154,0xaa);
  awayteam_350ce(0x78,0x74,0x154,0xaa);
  awayteam_update_span_bounds(0x55,0x74,0xff,0x154);
  cpputils_fill_rect(0x57,0x156,0xff,0x161,0);
  awayteam_update_span_bounds(0x57,0x156,0xff,0x161);
  return;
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
  DAT_00211494 = 0;
  preview_ship = (int)((HelpCombatShips *)g_Combat_211380)->ships[DAT_00211494];
  model_position = *(float **)(preview_ship + 0xc4);
  DAT_00211490 = *(uint *)(*(int *)(*(int *)(((HelpCombatShips *)g_Combat_211380)->ships[DAT_00211494] + 0xc4) + 0x18) + 4);
  memcpy(&DAT_00211444,&DAT_00211404,0x40);
  camera_position[2] = 0;
  camera_position[1] = camera_position[2];
  camera_position[0] = camera_position[1];
  vec_to_renderer(model_position, camera_position);
  object_set_angles((Object3D *)model_position, pitch, yaw, roll);
  camera_position[0] = *model_position;
  camera_position[1] = model_position[1] - *(float *)(((HelpCombatShips *)g_Combat_211380)->ships[DAT_00211494] + 0x2c) * 1.2;
  camera_position[2] = model_position[2];
  camera_set_position(camera_position);
  camera_set_angles(0, 0, 0);
  for (index = 0; (int)index < 0x50; index++) {
    stars[index] = (util_random_below(DAT_0016839c) + 399) * 0x10000 | util_random_below(DAT_001683a0) + 0x80;
  }
  DAT_00211488 = DAT_00210e08;
  DAT_00168384 = DAT_00210e48 == 0 ? 1 : 0;
  DAT_0021148c = DAT_00211388;
  DAT_00211484 = (uint)DAT_00167f91;
  switch (DAT_00211490) {
  case 0:
    DAT_00168388 = 0;
    awayteam_33e04(0x1b6, 300, (Menu *)"High");
    break;
  case 0x3000:
    DAT_00168388 = 1;
    awayteam_33e04(0x1b6, 300, (Menu *)"Medium");
    break;
  case 0x3800:
    DAT_00168388 = 2;
    awayteam_33e04(0x1b6, 300, (Menu *)"Low");
    break;
  default:
    DAT_00168388 = 0;
    awayteam_33e04(0x1b6, 300, (Menu *)"High");
    break;
  }

  help_gouraud_shading_off();
  awayteam_update_span_bounds(0x19a,0x119,0x21a,0x137);
  help_99f74(0x82,0x90,DAT_00168384,"Off","On");
  help_99f74(0xac,0xba,DAT_00211488,"1x","2x");
  help_99f74(0xd6,0xe4,DAT_00211484,"Off","On");
  previous_tick = g_game_clock;
  do {
    frame_ticks = previous_tick - g_game_clock;
    frame_ticks = frame_ticks > 1 ? frame_ticks : 1;
    frame_ticks = frame_ticks < 0x123 ? frame_ticks : 0x123;
    frame_fraction = (float)frame_ticks / 291.0f;
    previous_tick = g_game_clock;
    cpputils_fill_rect(399,0x80,0x223,0x10d,0);
    awayteam_update_span_bounds(399,0x80,0x223,0x10d);
    if (DAT_00168384 != 0) {
      for (index = 0; (int)index < 0x50; index++) {
        column_x = (int)stars[index] >> 0x10;
        row_y = stars[index] & 0xffff;
        awayteam_3508c(column_x,row_y,0x87);
      }
    }
    if (DAT_00211484 != 0) {
      awayteam_329bc(sprite_x,0x105,*(undefined4 *)(*(int *)(DAT_001896a4 + 0xc) + 0x21c));
      if (next_x_step_tick < (int)g_game_clock) {
        next_x_step_tick = g_game_clock + util_random_below(0x48);
        sprite_x += x_step;
        sprite_x = sprite_x > 0x197 ? sprite_x : 0x197;
        sprite_x = sprite_x < 0x21b ? sprite_x : 0x21b;
      }
      awayteam_329bc(0x21e,sprite_y,*(undefined4 *)(*(int *)(DAT_001896a4 + 0xc) + 0x214));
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
          awayteam_33e04(0x5a,row_y + 3,(Menu *)"????");
          awayteam_set_text_colors(0xa8,0xae);
          awayteam_33e04(column_x + 5,row_y + 3,(Menu *)(&PTR_s_Pitch_Down_00168344)[selected_binding]) ;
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
          binding_label = help_97fec((&DAT_00211404)[selected_binding]);
          if (binding_label != (undefined *)0x0) {
            help_99555(selected_binding,(Menu *)(binding_label),(Menu *)((&PTR_s_Pitch_Down_00168344)[selected_binding]),(signed char)1);
          }
        }
        awayteam_350ce(0x55,0x74,0x154,0xaa);
        awayteam_350ce(0xff,0x74,0x154,0xaa);
        awayteam_350ce(0x78,0x74,0x154,0xaa);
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
          awayteam_33e04(0x57,0x15a,(Menu *)"ERROR: F1 cannot be reassigned.");
          awayteam_update_span_bounds(0x55,0x74,0xff,0x168);
          break;
        }
        if (command == (undefined *)0x100) {
          help_9a1f3(0);
          awayteam_set_text_colors(0xa7,0);
          cpputils_fill_rect(0x57,0x15a,0xff,0x163,0);
          awayteam_33e04(0x57,0x15a,(Menu *)"ERROR: ESC cannot be reassigned.");
          awayteam_update_span_bounds(0x55,0x74,0xff,0x168);
          break;
        }
        if (command == *(undefined **)(&DAT_001680f4 + index * 4)) {
          (&DAT_00211404)[selected_binding] = (undefined4)(command);
          help_98288();
          awayteam_350ce(0x55,0x74,0x154,0xaa);
          awayteam_350ce(0xff,0x74,0x154,0xaa);
          awayteam_350ce(0x78,0x74,0x154,0xaa);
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
          ++DAT_00211494;
          if (DAT_00211494 >= ((HelpCombatShips *)g_Combat_211380)->ship_count) {
            DAT_00211494 = 0;
          }
          preview_ship = (int)((HelpCombatShips *)g_Combat_211380)->ships[DAT_00211494];
          model_position = *(float **)(preview_ship + 0xc4);
          *(undefined4 *)(((int *)model_position)[6] + 4) = DAT_0021148c;
          if (0x2000 <= *(int *)(((HelpCombatShips *)g_Combat_211380)->ships[DAT_00211494] + 0x110)) {
            HelpMeshPart *mesh_part;

            mesh_part = 0;
            mesh_part = *(HelpMeshPart **)(*(int *)(((int *)model_position)[6] + 8) + 0xc);
            for (index = 0;
                (int)index < *(int *)(((HelpCombatShips *)g_Combat_211380)->ships[DAT_00211494] + 0x118);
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
          camera_position[1] = model_position[1] - *(float *)(((HelpCombatShips *)g_Combat_211380)->ships[DAT_00211494] + 0x2c ) * 1.2;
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
          memcpy(&DAT_00211404, &DAT_00211444, 0x40);
          for (index = 0; index < ((HelpCombatShips *)g_Combat_211380)->ship_count; index++) {
            *(uint *)(*(int *)(*(int *)(((HelpCombatShips *)g_Combat_211380)->ships[index] +
                                       0xc4) + 0x18) + 4) = DAT_00211490;
          }
          break;
        default:
          break;
        }
        if (redraw_selection != 0) {
          help_9a1f3(1);
          help_98288();
          binding_label = help_97fec((&DAT_00211404)[selected_binding]);
          if (binding_label != (undefined *)0x0) {
            help_99555(selected_binding,(Menu *)(binding_label),(Menu *)((&PTR_s_Pitch_Down_00168344)[selected_binding]),(signed char)1);
          }
          awayteam_350ce(0x55,0x74,0x154,0xaa);
          awayteam_350ce(0xff,0x74,0x154,0xaa);
          awayteam_350ce(0x78,0x74,0x154,0xaa);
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
    if ((DAT_0020fb70 != 0 && DAT_0010332c != -1) &&
        (((int)DAT_002113fd >> 0x18) == 0 && g_difficulty == 1)) {
      float spawn_position[3];

      spawn_position[0] = (float)(int)util_random_below(5000);
      spawn_position[1] = (float)(int)util_random_below(5000);
      spawn_position[2] = (float)(int)util_random_below(5000);
      if ((int)DAT_0010332c >= 0 && (int)DAT_0010332c <= 7) {
        ((char *)&DAT_002113fd)[3] = (char)DAT_0010332c + 'B';
      }
      else {
        ((char *)&DAT_002113fd)[3] = 0;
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

void help_99555(int param_1,Menu *param_2,Menu *param_3,undefined4 param_4)

{
  int local_18;
  int local_14;
  
  local_14 = param_1 * 0xe;
  local_18 = local_14 + 0x74;
  if ((signed char)param_4 != '\0') {
    cpputils_fill_rect(0x55,local_18,0x77,local_14 + 0x82,0xac);
    cpputils_fill_rect(0x78,local_18,0xff,local_14 + 0x82,0xae);
    awayteam_set_text_colors(0xa9,0xac);
    awayteam_33e04(0x5a,local_14 + 0x77,param_2);
    awayteam_set_text_colors(0xa8,0xae);
    awayteam_33e04(0x7d,local_14 + 0x77,param_3);
  }
  else {
    cpputils_fill_rect(0x55,local_18,0x77,local_14 + 0x82,0xa8);
    cpputils_fill_rect(0x78,local_18,0xff,local_14 + 0x82,0xa9);
    awayteam_set_text_colors(0xac,0xa8);
    awayteam_33e04(0x5a,local_14 + 0x77,param_2);
    awayteam_set_text_colors(0xad,0xa9);
    awayteam_33e04(0x7d,local_14 + 0x77,param_3);
  }
  awayteam_35106(local_18,0x55,0xff,0xaa);
  awayteam_35106(local_14 + 0x82,0x55,0xff,0xaa);
  return;
}

void help_996e9(void)

{
  if (*(signed char *)(DAT_001896a4 + 0x74) != (signed char)'\0') {
    DAT_0016838c = 0x13f;
    DAT_00168390 = 0x17;
    DAT_00168394 = 0x27f;
    DAT_00168398 = 0xf3;
    DAT_0016839c = 0x140;
    DAT_001683a0 = 0xdc;
    DAT_001683a4 = 0x3abf;
    help_9a6cf();
    runtime_b966c(DAT_00210e08);
    runtime_b9744(0,0,0x3f800000,0x3f800000,0x3f000000,0x3f000000,0xaab);
  }
  else {
    DAT_0016838c = 0;
    DAT_00168390 = 0x13;
    DAT_00168394 = 0x280;
    DAT_00168398 = 0x128;
    DAT_0016839c = 0x281;
    DAT_001683a0 = 0x116;
    DAT_001683a4 = 0x2f80;
    help_9a6cf();
    runtime_b966c(DAT_00210e08);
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
      (&DAT_00211404)[local_18] = *(undefined4 *)(&DAT_001680f4 + local_18 * 4);
    }
    DAT_00210e08 = 0;
    DAT_00210e48 = 0;
    DAT_00211388 = 0;
    DAT_00167f91 = 1;
    help_9a1f3(2);
    help_could_save();
    local_14 = 1;
  }
  else {
    if (((*(int *)(param_1 + 0xc) > 0x103) && (0x17a >= *(int *)(param_1 + 0xc)))) {
      memcpy(&DAT_00211404,&DAT_00211444,0x40);
      for (local_18 = 0; local_18 < *(uint *)g_Combat_211380; local_18 = local_18 + 1) {
        *(undefined4 *)
         (*(int *)(*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_18 * 4) + 0xc4) + 0x18) + 4) = DAT_00211490;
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
             (*(int *)(*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_18 * 4) + 0xc4) + 0x18 ) + 4) = DAT_0021148c;
          }
          DAT_00210e08 = DAT_00211488;
          local_1c = (uint)(DAT_00168384 == 0);
          DAT_00210e48 = local_1c;
          DAT_00211388 = DAT_0021148c;
          DAT_00167f91 = (undefined1)DAT_00211484;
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

bool help_error_duplicates_allowed(void)

{
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_18 = -1;
  for (local_1c = 0; local_14 = local_1c, local_1c < 0xf; local_1c = local_1c + 1) {
    do {
      local_20 = local_14 + 1;
      if (0xf < local_20) goto LAB_00099ab7;
      local_14 = local_20;
    } while ((&DAT_00211404)[local_20] != (&DAT_00211404)[local_1c]);
    local_18 = local_20;
LAB_00099ab7:
    if (local_18 != -1) break;
  }
  if (local_18 != -1) {
    help_9a1f3(0);
    help_99b33(local_1c);
    help_99b33(local_20);
    awayteam_set_text_colors(0xa7,0);
    awayteam_33e04(0x57,0x15a,(Menu *)"ERROR: Duplicates not allowed.");
    awayteam_update_span_bounds(0x55,0x74,0xff,0x168);
  }
  return local_18 != -1;
}

extern char * PTR_s_Pitch_Down_00168344;
void help_99b33(int param_1)

{
  int iVar2;
  Menu *pMVar1;
  
  pMVar1 = (Menu *)help_97fec((&DAT_00211404)[param_1]);
  iVar2 = param_1 * 0xe;
  cpputils_fill_rect(0x56,iVar2 + 0x75,0x77,iVar2 + 0x81,0xa2);
  cpputils_fill_rect(0x79,iVar2 + 0x75,0xff,iVar2 + 0x81,0xa7);
  awayteam_set_text_colors(0xa4,0xa2);
  awayteam_33e04(0x5a,iVar2 + 0x77,pMVar1);
  awayteam_set_text_colors(0xa2,0xa7);
  awayteam_33e04(0x7d,iVar2 + 0x77,(Menu *)(&PTR_s_Pitch_Down_00168344)[param_1]);
  return;
}

void help_99c17(int param_1)

{
  undefined4 *puVar1;
  uint local_18;
  int local_14;
  
  if (DAT_002113e4 - g_game_clock >= 1) {
    local_14 = DAT_002113e4 - g_game_clock;
  }
  else {
    local_14 = -(DAT_002113e4 - g_game_clock);
  }
  if (0x110d < local_14) {
    DAT_002113e4 = g_game_clock;
  }
  if (((*(int *)(param_1 + 0xc) > 0x116) && (0x173 >= *(int *)(param_1 + 0xc)))) {
    local_18 = (uint)(0x144 < *(int *)(param_1 + 0xc));
    if ((0x82 < *(int *)(param_1 + 0x10)) && (*(int *)(param_1 + 0x10) < 0x90)) {
      DAT_00168384 = local_18;
      help_9a1f3(1);
      help_99f74(0x82,0x90,local_18,"Off","On");
      if (DAT_00168384 != 0) {
        sound_cue_play(0xc,0);
      }
      else {
        sound_cue_play(0xd,0);
      }
    }
    if ((0xac < *(int *)(param_1 + 0x10)) && (*(int *)(param_1 + 0x10) < 0xba)) {
      DAT_00211488 = local_18;
      help_9a1f3(1);
      runtime_b966c(DAT_00211488);
      help_99f74(0xac,0xba,local_18,"1x","2x");
    }
    if ((0xd6 < *(int *)(param_1 + 0x10)) && (*(int *)(param_1 + 0x10) < 0xe4)) {
      DAT_00211484 = local_18;
      help_9a1f3(1);
      help_99f74(0xd6,0xe4,local_18,"Off","On");
    }
  }
  else {
    if ((0x19a < *(int *)(param_1 + 0xc)) && ((((*(int *)(param_1 + 0xc) < 0x21a && (0x119 < *(int *)(param_1 + 0x10))) && (*(int *)(param_1 + 0x10) < 0x137)) && (DAT_002113e4 <= g_game_clock)))) {
      help_9a1f3(1);
      puVar1 = (undefined4 *) (*(int *)(*(int *)(*(int *)(&g_Combat_211380->field_0x10 + DAT_00211494 * 4) + 0xc4) + 0x18) + 4);
      DAT_002113e4 = g_game_clock + 0x48;
      DAT_00168388 = DAT_00168388 + 1;
      if (2 < (int)DAT_00168388) {
        DAT_00168388 = 0;
      }
      cpputils_fill_rect(0x19b,0x12a,0x219,0x136,0xa9);
      awayteam_set_text_colors(0xad,0xa9);
      if (DAT_00168388 == 0) {
        awayteam_33e04(0x1b6,300,(Menu *)"High");
        DAT_0021148c = 0;
        *puVar1 = 0;
      }
      else if (DAT_00168388 < 2) {
        awayteam_33e04(0x1b6,300,(Menu *)"Medium");
        DAT_0021148c = 0x3000;
        *puVar1 = 0x3000;
      }
      else if (DAT_00168388 == 2) {
        awayteam_33e04(0x1b6,300,(Menu *)"Low");
        DAT_0021148c = 0x3800;
        *puVar1 = 0x3800;
      }
      awayteam_update_span_bounds(0x19a,0x119,0x21a,0x137);
      help_gouraud_shading_off();
    }
  }
  return;
}

void help_99f74(int param_1,int param_2,int param_3,Menu *param_4,Menu *param_5)

{
  cpputils_fill_rect(0x117,param_1 + 1,0x173,param_2 + -1,0xa8);
  if (param_3 != 0) {
    cpputils_fill_rect(0x145,param_1 + 1,0x173,param_2 + -1,0xa9);
    awayteam_set_text_colors(0xac,0xa8);
    awayteam_33e04(0x11e,param_1 + 3,param_4);
    awayteam_set_text_colors(0xad,0xa9);
    awayteam_33e04(0x14c,param_1 + 3,param_5);
  }
  else {
    cpputils_fill_rect(0x117,param_1 + 1,0x143,param_2 + -1,0xa9);
    awayteam_set_text_colors(0xac,0xa8);
    awayteam_33e04(0x14c,param_1 + 3,param_5);
    awayteam_set_text_colors(0xad,0xa9);
    awayteam_33e04(0x11e,param_1 + 3,param_4);
  }
  awayteam_350ce(0x144,param_1,param_2,0xaa);
  awayteam_update_span_bounds(0x116,param_1,0x174,param_2);
  return;
}

void help_gouraud_shading_off(void)

{
  awayteam_set_text_colors(0xac,0);
  cpputils_fill_rect(0x193,0x13c,0x21d,0x152,0xa8);
  if (DAT_00168388 == 0) {
    awayteam_33e04(0x198,0x13c,(Menu *)"Gouraud Shading On");
    awayteam_33e04(0x198,0x148,(Menu *)"Texture Mapping On");
  }
  else if (DAT_00168388 < 2) {
    awayteam_33e04(0x198,0x13c,(Menu *)"Gouraud Shading On");
    awayteam_33e04(0x198,0x148,(Menu *)"Texture Mapping Off");
  }
  else if (DAT_00168388 == 2) {
    awayteam_33e04(0x198,0x13c,(Menu *)"Gouraud Shading Off");
    awayteam_33e04(0x198,0x148,(Menu *)"Texture Mapping Off");
  }
  awayteam_update_span_bounds(0x193,0x13c,0x21d,0x153);
  return;
}

void help_9a1f3(int param_1)

{
  
  if (*(int *)(&DAT_002113e8 + param_1 * 4) < g_game_clock) {
    units_control_audio((&DAT_00211498)[param_1],1,8,0,shiploop_get_dat_102ac4());
    *(int *)(&DAT_002113e8 + param_1 * 4) = g_game_clock + 0x48;
  }
  else if (0x48 < *(int *)(&DAT_002113e8 + param_1 * 4) - g_game_clock) {
    *(undefined4 *)(&DAT_002113e8 + param_1 * 4) = 0;
  }
  return;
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
    runtime_b1123(&DAT_00211488,4,1,local_18);
    runtime_b1123(&DAT_00168384,4,1,local_18);
    runtime_b1123(&DAT_0021148c,4,1,local_18);
    runtime_b1123(&DAT_00211484,4,1,local_18);
    runtime_b1123(&DAT_00211404,4,0x10,local_18);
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
      runtime_b0dcd(&DAT_00211488,4,1,local_14);
      runtime_b0dcd(&DAT_00168384,4,1,local_14);
      runtime_b0dcd(&DAT_0021148c,4,1,local_14);
      runtime_b0dcd(&DAT_00211484,4,1,local_14);
      runtime_b0dcd(&DAT_00211404,4,0x10,local_14);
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
  DAT_00210e08 = DAT_00211488;
  DAT_00210e48 = (uint)(DAT_00168384 == 0);
  DAT_00211388 = DAT_0021148c;
  for (local_20 = 0; local_20 < *(uint *)g_Combat_211380; local_20++) {
    *(undefined4 *)
     (*(int *)(*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_20 * 4) + 0xc4) + 0x18) + 4) = DAT_0021148c;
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
void help_9a6cf(void)

{
  
  DAT_002114b8 = 1;
  DAT_002114bc = 0;
  DAT_002114c0 = 0x280;
  DAT_002114c4 = DAT_0016839c;
  DAT_002114c8 = DAT_001683a0;
  DAT_002114b0 = 0;
  DAT_002114b4 = 0x3ff00000;
  DAT_002114ac = (undefined4)(PTR_DAT_0010534c + DAT_001683a4);
  if (runtime_bcc68() != 0) {
    help_9a6a0();
  }
  return;
}
#undef PTR_DAT_0010534c
