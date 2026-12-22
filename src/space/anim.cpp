/** @file anim.cpp */

#define NOPROTO_anim_fire_phasers
#define NOPROTO_anim_fire_torpedo
#define NOPROTO_anim_next_camera
#define NOPROTO_anim_tactical_ai_enable
#define NOPROTO_anim_tactical_ai_disable
#define NOPROTO_anim_register_callbacks
#define NOPROTO_anim_sliders_full
#define NOPROTO_anim_sliders_zero
#define NOPROTO_anim_toggle_shields
#define NOPROTO_anim_set_shields
#define NOPROTO_anim_toggle_weapons
#define NOPROTO_anim_set_weapons
#define NOPROTO_anim_fire_all
#define NOPROTO_anim_speed_button
#define NOPROTO_anim_engage_menu_item
#define NOPROTO_anim_menu_scroll_up
#define NOPROTO_anim_menu_scroll_down
#define NOPROTO_anim_menu_row_clicked
#define NOPROTO_anim_toggle_full_view
#define NOPROTO_anim_hail_target
#define NOPROTO_anim_alert_box_clicked

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "space_env.h"
#include "math3d.h"
#include "tactics.h"

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */


/** Engineering environment record (freed by mech_engineering_destroy); +0xac is a toggled byte flag here. [asm] (DOS 0x1896a0) */
extern undefined4 g_engineering_env;  /**< DOS 0x1896a0 */

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern undefined4 g_player_ship;  /**< DOS 0x1896a8 */

/** Flag set to 1 in flight_combined_reactor_output. [inf] (DOS 0x210e04) */
extern undefined1 g_space_redraw;  /**< DOS 0x210e04 */

/** Flag cleared in flight_combined_reactor_output. [inf] (DOS 0x210d54) */
extern undefined1 g_space_resume_requested;  /**< DOS 0x210d54 */

/** Current hail request record (who is being hailed and the response state) used by the bridge speech code. [inf] (DOS 0x211580) */
extern undefined4 g_hail_conversation;  /**< DOS 0x211580 */

/** Space animation selector, 0 = none (passed to anim_set_weapons). [inf] (DOS 0x210d60) */
extern undefined1 g_weapons_armed;  /**< DOS 0x210d60 */

/** Space animation byte (passed to anim_set_shields, saved with the combat state). [inf] (DOS 0x210d61) */
extern undefined1 g_shields_raised;  /**< DOS 0x210d61 */

/** Space combat state flags (bit 0 and bit 1 tested in space_run_combat). [inf] (DOS 0x210df4) */
extern undefined1 g_space_flags;  /**< DOS 0x210df4 */

/** Cleared during space initialisation. [inf] (DOS 0x210e08) */
extern undefined4 g_space_init_flag_a;  /**< DOS 0x210e08 */

/** Set to 3 during space initialisation. [inf] (DOS 0x210e18) */
extern undefined4 g_space_init_mode;  /**< DOS 0x210e18 */

/** Block read/written with the save game by space_save_block/bad_file_load (4 bytes). [inf] (DOS 0x210e94) */
extern undefined4 g_space_saved_block;  /**< DOS 0x210e94 */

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

/** Menu entry list (lists_nth by scroll + index). [inf] (DOS 0x2113d0) */
extern undefined4 g_menu_list;  /**< DOS 0x2113d0 */

/** Scroll offset into g_menu_list. [inf] (DOS 0x2113d4) */
extern undefined4 g_menu_scroll;  /**< DOS 0x2113d4 */

/** Selected menu item, 0xffffffff = none. [inf] (DOS 0x1680f0) */
extern undefined4 g_menu_selected;  /**< DOS 0x1680f0 */

/** Lower clip bound compared against param+4 in button_press/28e39/28f0f. [inf] (DOS 0x159554) */
extern undefined4 g_game_clock;  /**< DOS 0x159554 */

/** Constant 0x3abf stored by spcutil_setup_screen. [inf] (DOS 0x1683a4) */
extern undefined4 g_viewport_pixel_offset;  /**< DOS 0x1683a4 */

/** Float distance above which anim_sudden_impact takes the far branch. [inf] (DOS 0xf8ff4) */
extern undefined1 g_anim_distance_threshold;  /**< DOS 0xf8ff4 */
void anim_fire_phasers(void);
void anim_fire_torpedo(void);
void anim_next_camera(void);

int crt_sprintf(...);
float vec_distance(...);
int camera_set_scale(...);
int viewport_set(...);
void anim_tactical_ai_enable(void);
void anim_tactical_ai_disable(void);
void anim_register_callbacks(void);
void anim_sliders_full(void);
void anim_sliders_zero(void);
void anim_toggle_shields(void);
void anim_set_shields(char enable);
void anim_toggle_weapons(void);
void anim_set_weapons(char enable);
void anim_fire_all(void);
void anim_speed_button(int param_1);
void anim_engage_menu_item(int param_1);
void anim_menu_scroll_up(void);
void anim_menu_scroll_down(void);
void anim_menu_row_clicked(int param_1);
void anim_toggle_full_view(undefined4 param_1);
void anim_hail_target(void);
void anim_alert_box_clicked(void);

/** @brief Finds the weakest shield index on a ship (8 shields for player, 2 for enemy).
 *  @note [asm] DOS VA 0x78046, 241 bytes. */
int anim_weakest_shield(int ship_eng)
{
  int section;
  int idx;
  int min_power;
  int best_idx;

  min_power = 9999;
  best_idx = -1;
  if (ship_eng == 0) {
    return -1;
  }
  if (ship_eng == g_player_ship) {
    for (idx = 0; idx <= 7; idx++) {
      section = *(int *)(ship_eng + 0x20) + idx * 0x9c;
      if (*(int *)(section + 0x30) < min_power) {
        min_power = *(int *)(section + 0x30);
        best_idx = idx;
      }
    }
  } else {
    for (idx = 0; idx <= 1; idx++) {
      section = *(int *)(ship_eng + 0x20) + idx * 0x9c;
      if (*(int *)(section + 0x30) < min_power) {
        min_power = *(int *)(section + 0x30);
        best_idx = idx;
      }
    }
  }
  mono_print("%s is targeting weak shield %s\n", ship_eng, *(char **)(ship_eng + 0x20) + best_idx * 0x9c);
  return best_idx;
}

/** @brief Orients an AI ship to present its strongest shield toward its current target.
 *  @note [asm] DOS VA 0x78137, 230 bytes. */
void anim_face_strongest_shield(int ship)
{
  int target;
  float *rot_cmd;
  uint shield_diff;

  target = *(int *)(ship + 0x548);
  rot_cmd = (float *)(ship + 0x160);
  if (target != 0 && *(int *)(target + 0x24) == 0 &&
      (((*(unsigned *)(target + 0x28) & 0x80) != 0) ? 1 : 0) == 0) {
    shield_diff = anim_strongest_shield(*(undefined4 *)(ship + 0x564));
    shield_diff ^= texture_ship_side_of_point(ship, target + 300);
    if ((shield_diff & 1) != 0) {
      rot_cmd[1] = 75.0f;
    } else {
      rot_cmd[1] = 0.0f;
    }
    if ((shield_diff & 2) != 0) {
      rot_cmd[2] = 75.0f;
    } else {
      rot_cmd[2] = 0.0f;
    }
    if ((shield_diff & 4) != 0) {
      rot_cmd[0] = 75.0f;
    } else {
      rot_cmd[0] = 0.0f;
    }
  }
}

/** @brief Finds the strongest shield index on a ship (8 shields for player, 2 for enemy).
 *  @note [asm] DOS VA 0x7821d, 256 bytes. */
int anim_strongest_shield(int ship_eng)
{
  int section;
  int idx;
  int max_power;
  int best_idx;

  max_power = 0;
  best_idx = -1;
  if (ship_eng == 0) {
    return -1;
  }
  if (ship_eng == g_player_ship) {
    for (idx = 0; idx <= 7; idx++) {
      section = *(int *)(ship_eng + 0x20) + idx * 0x9c;
      if (*(int *)(section + 0x30) > max_power) {
        max_power = *(int *)(section + 0x30);
        best_idx = idx;
      }
    }
  } else {
    for (idx = 0; idx <= 1; idx++) {
      section = *(int *)(ship_eng + 0x20) + idx * 0x9c;
      if (*(int *)(section + 0x30) > max_power) {
        max_power = *(int *)(section + 0x30);
        best_idx = idx;
      }
    }
  }
  if (best_idx == -1) {
    return 0;
  }
  mono_print("%s is projecting strong shield %s\n", ship_eng, *(char **)(ship_eng + 0x20) + best_idx * 0x9c);
  return best_idx;
}

/** @brief Executes the AI "sudden impact" attack maneuver toward a ship's target.
 *  @note [asm] DOS VA 0x7831d, 291 bytes. */
void anim_sudden_impact(int ship)
{
  float dist;

  mono_print("%s performing sudden impact.\n", ship);
  dist = vec_distance((float *)(ship + 300), (float *)(*(int *)(ship + 0x548) + 300));
  *(float *)(ship + 0x1b8) = *(float *)(*(int *)(ship + 0x548) + 300);
  *(float *)(ship + 0x1bc) = *(float *)(*(int *)(ship + 0x548) + 0x130);
  *(float *)(ship + 0x1c0) = *(float *)(*(int *)(ship + 0x548) + 0x134);
  *(undefined1 *)(ship + 0x1c4) = 1;
  if (dist > (*(float *)&g_anim_distance_threshold)) {
    *(undefined4 *)(ship + 400) = 0x43fa0000;
    weapons_fire_torpedo(ship, 1, 0);
  } else {
    *(undefined4 *)(ship + 400) = 0;
    if ((((*(unsigned *)(*(int *)(ship + 0x548) + 0x2b) & 8) == 0) ? 1 : 0) != 0) {
      weapons_fire_torpedo(ship, 1, 0);
      weapons_fire_phasers(ship);
    }
  }
}

/** Pick a new target for a ship (+0x548): the first combat ship (not the ship, not its target) that is visible, within
 *  18000 and accepted by texture_ship_is_cloaked, when the ship has none yet or the candidate is more than 0x28 ahead (+0x44).
 *  Ships without flag 4 (+0x28) take none here.  Failing that, with more than one ship, fall back to the last candidate
 *  (type-2 ships) or the player's ship.  Then tell geoload_select_target the target's id.
 *  @note DOS VA 0x78440 [asm]; fx and geoload call it for the player's ship. */
void anim_select_target(int ship)
{
  char *other;
  char *fallback;
  int i;
  char type2;

  other = 0;
  fallback = 0;
  type2 = 0;
  if (*(signed char *)(ship + 0x18) == 2) {
    type2 = 1;
  }
  struct CombatShips { byte pad[0x10]; char *ships[16]; };
  for (i = 0; i < *(unsigned int *)g_combat_state; i++) {
    other = ((CombatShips *)g_combat_state)->ships[i];
    if (other != 0) {
      if (other != *(char **)(ship + 0x548)) {
        if (other != (char *)ship) {
          if (type2) {
            fallback = other;
          }
          else {
            fallback = *(char **)((char *)g_combat_state + 0xc);
          }
          if (((*(int *)(other + 0x2b) & 8) ? 1 : 0) == 0) {
            if ((((*(int *)(ship + 0x28) & 4) == 0) ? 1 : 0) == 0) {
              if (vec_distance((float *)(ship + 0x12c), (float *)(other + 0x12c)) <= 18000.0f) {
                if (!texture_ship_is_cloaked(other)) {
                  if (*(char **)(ship + 0x548) == 0 || *(int *)(other + 0x44) - *(int *)(*(char **)(ship + 0x548) + 0x44) > 0x28) {
                    *(char **)(ship + 0x548) = other;
                    break;
                  }
                }
              }
            }
          }
        }
      }
    }
  }
  if (*(char **)(ship + 0x548) == 0 && *(unsigned int *)g_combat_state > 1) {
    *(char **)(ship + 0x548) = fallback;
  }
  if (*(char **)(ship + 0x548) != 0) {
    geoload_select_target(*(int *)(*(char **)(ship + 0x548) + 0x1c));
  }
}

/** @brief Enables tactical AI mode and hides space/engineering HUD panels when allowed.
 *  @note [asm] DOS VA 0x785e7, 118 bytes. Mac TrekGame.ppc: 0x120c7c. */
void anim_tactical_ai_enable(void)
{
  if (!g_space_resume_requested) {
    if (g_combat_state != (Combat *)0) {
      if (*(int *)g_combat_state == 2) {
        if ((*(int *)(*(int *)&g_combat_state->field_0x14 + 0x15) >> 0x18) == 8) {
          return;
        }
      }
    }
    if ((*(int *)&g_space_flags & 4) != 0) {
      space_panels_hide();
    }
    if ((*(int *)&g_space_flags & 1) != 0) {
      mech_panels_hide();
    }
    if (g_ai_active != 0) {
      g_space_redraw = 1;
    }
    g_ai_active = 1;
  }
}

/** @brief Disables tactical AI mode and restores space/engineering HUD panels.
 *  @note [asm] DOS VA 0x7865d, 80 bytes. Mac TrekGame.ppc: 0x120d48. */
void anim_tactical_ai_disable(void)
{
  if (!g_space_resume_requested) {
    if ((*(int *)&g_space_flags & 4) != 0) {
      space_panels_show();
    }
    if ((*(int *)&g_space_flags & 1) != 0) {
      mech_panels_show();
    }
    if (g_ai_active != 0) {
      g_space_redraw = 1;
    }
    g_ai_active = 0;
  }
}

/** @brief Loads and parses an animation (SPRT) file. */
T3DANIM * anim_load(undefined4 param_1)

{
  T3DANIM *self;
  int local_14;
  
  self = (T3DANIM *)(mem_alloc(0x88,"3DANIM","..\\space\\anim.cpp",0x31));
  if (self == (T3DANIM *)0x0) {
    mono_print("%s\n","Out of memory.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\anim.cpp",0x34);
    sttng_fatal_error(0,"Out of memory.",config_error_exit_code());
  }
  self->field115_0x7c = (int *)resmgr_load(param_1,(SCRIPT *)&local_14);
  if (self->field115_0x7c == (int *)0x0) {
    mono_print("%s\n","ERROR! Reading Anim failed.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\anim.cpp",0x3a);
    sttng_fatal_error(0,"ERROR! Reading Anim failed.",config_error_exit_code());
  }
  self->field116_0x80 = (uint *)((int)self->field115_0x7c + local_14);
  *(undefined4 *)&self->field_0x10 = 0;
  *(undefined4 *)&self->field_0x8 = 0;
  *(undefined4 *)&self->field_0x4 = 0x1e;
  if (!(anim_parse_frames(self))) {
    mono_print("%s\n","Parsing Anim failed.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\anim.cpp",0x49);
    sttng_fatal_error(0,"Parsing Anim failed.",config_error_exit_code());
  }
  self->field_0x84 = 1;
  *(undefined4 *)self = 0x53505254;
  return self;
}

/** @brief Parses a loaded SPRT animation buffer into per-frame pointers and dimensions.
 *  @note [asm] DOS VA 0x78830, 347 bytes. */
undefined1 anim_parse_frames(T3DANIM *self)
{
  uint *cursor;
  uint *reader;
  uint chunk_tag;
  uint chunk_size;
  int frame_count;

  frame_count = 0;
  if (*self->field115_0x7c != 0x53505254) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Not a valid Anim file.\n", "..\\space\\anim.cpp", 0x6f);
    return 0;
  }
  cursor = (uint *)(self->field115_0x7c + 3);
  while (cursor < self->field116_0x80 && chunk_size != 0) {
    reader = cursor;
    chunk_tag = *reader++;
    chunk_size = *reader++;
    switch (chunk_tag) {
    case 0x4c495354:
      cursor += 4;
      break;
    case 0x434f4d50:
      self->field17_0x14 = *reader++;
      self->field18_0x18 = *reader++;
      *(uint **)(&self->field_0x1c + frame_count * 4) = reader;
      cursor = (uint *)((char *)cursor + chunk_size);
      ++frame_count;
      break;
    default:
      cursor = (uint *)((char *)cursor + chunk_size);
      break;
    }
  }
  if (frame_count >= 0x18) {
    mono_print("%s\n", "Too many frames in anim.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\anim.cpp", 0x92);
    sttng_fatal_error(0, "Too many frames in anim.", config_error_exit_code());
  }
  self->field12_0xc = frame_count;
  return 1;
}

/** @brief Loads a resource (passes straight to resmgr_load).
 *  @note DOS VA 0x7898b, 41 bytes. */
undefined4 anim_load_resource(undefined4 param_1,SCRIPT *param_2)

{
  
  return resmgr_load(param_1,param_2);
}

/** @brief Validates and frees a 3D animation object and its backing file buffer.
 *  @note [asm] DOS VA 0x789b4, 257 bytes. */
undefined1 anim_free(int *anim)
{
  if (anim == (int *)0 || *anim != 0x53505254) {
    mono_print("%s\n", "Tried to delete a nonexistent Anim!\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\anim.cpp", 0xbf);
    sttng_fatal_error(0, "Tried to delete a nonexistent Anim!\n", config_error_exit_code());
    return 0;
  }
  *anim = 0;
  if (anim[0x1f] == 0) {
    mono_print("%s\n", "Anim file buffer seems corrupt!\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\anim.cpp", 199);
    sttng_fatal_error(0, "Anim file buffer seems corrupt!\n", config_error_exit_code());
    return 0;
  }
  resmgr_free((Menu *)anim[0x1f]);
  anim[0x1f] = 0;
  mem_free(anim, "..\\space\\anim.cpp", 0xcf);
  return 1;
}

/** @brief Draws the current frame of a 3D animation at (x, y) and advances its frame counter on schedule.
 *  @note [asm] DOS VA 0x78ab5, 315 bytes. */
undefined1 anim_draw_frame(int *anim, int x, int y)
{
  if (*anim != 0x53505254 || anim[3] < 1) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Bad sprite data!\n", "..\\space\\anim.cpp", 0xdb);
    return 0;
  }
  if (anim[4] < 0 || anim[4] > anim[3]) {
    anim[4] = 0;
  }
  if (*(byte *)(anim + 0x21)) {
    screen_draw_packed(x, y, anim[5], anim[6], anim[anim[4] + 7]);
  } else {
    screen_draw_image(x, y, anim[anim[4] + 7]);
  }
  screen_mark_dirty(x, y, x + anim[5], y + anim[6]);
  if (anim[2] + anim[1] < (int)g_game_clock) {
    anim[4]++;
    anim[2] = g_game_clock;
  }
  if (anim[4] >= anim[3]) {
    anim[4] = 0;
    return 0;
  }
  return 1;
}

/** @brief Resets a 3D animation back to frame 0.
 *  @note [asm] DOS VA 0x78bf0, 27 bytes. */
void anim_reset(int anim)
{
  *(undefined4 *)(anim + 0x10) = 0;
}

/** @brief Returns the frame data pointer for a given frame index, or NULL if out of range.
 *  @note [asm] DOS VA 0x78c0b, 63 bytes. */
undefined4 anim_get_frame(int anim, int frame_idx)
{
  if (frame_idx < 0 || frame_idx >= *(int *)(anim + 0xc)) {
    return 0;
  }
  return *(undefined4 *)(frame_idx * 4 + anim + 0x18);
}

/** @brief Decompresses all RLE frames of a 3D animation into a flat memory buffer.
 *  @note [asm] DOS VA 0x78c4a, 403 bytes. */
void anim_decompress_frames(int *anim, size_t tag)
{
  size_t total_bytes;
  Menu *buffer;
  Menu *cursor;
  int frame_idx;

  if (anim[0x1f] != 0) {
    if (*anim != 0x53505254) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Animation seems corrupt!\n", "..\\space\\anim.cpp", 0x121);
    } else if (!*(byte *)(anim + 0x21)) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Animation is already decompressed.\n", "..\\space\\anim.cpp", 0x127);
    } else {
      total_bytes = (anim[5] * anim[6] + 0x10) * anim[3] + anim[3] * 4;
      if (tag != 0) {
        buffer = (Menu *)mem_alloc(total_bytes, (const char *)tag, "..\\space\\anim.cpp", 0x12e);
      } else {
        buffer = (Menu *)mem_alloc(total_bytes, "DECOMP", "..\\space\\anim.cpp", 0x130);
      }
      cursor = buffer;
      for (frame_idx = 0; frame_idx < anim[3]; frame_idx++) {
        image_unpack(anim[5], anim[6], anim[frame_idx + 7], cursor);
        anim[frame_idx + 7] = (int)&cursor->field_0x4;
        cursor = (Menu *)((char *)cursor + anim[5] * anim[6] + 0x10);
      }
      mem_free(anim[0x1f], "..\\space\\anim.cpp", 0x13b);
      anim[0x1f] = (int)buffer;
      anim[0x20] = (int)(&buffer->field0_0x0 + total_bytes);
      *(undefined1 *)(anim + 0x21) = 0;
    }
  }
}

/** @brief Copies raw pixel data into a decompressed animation frame slot.
 *  @note [asm] DOS VA 0x78ddd, 163 bytes. */
void anim_copy_frame(int *anim, void *pixels, int frame_idx)
{
  if (*anim != 0x53505254) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Animation seems corrupt!\n", "..\\space\\anim.cpp", 0x149);
  } else if (!*(byte *)(anim + 0x21)) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Animation must be decompressed.\n", "..\\space\\anim.cpp", 0x14f);
  } else if (frame_idx >= 0 && frame_idx < anim[3]) {
    memcpy((void *)anim[frame_idx + 7], pixels, anim[5] * anim[6]);
  }
}

/** A button of a combat panel (0x54 bytes). */
struct HudButton {
  char field_0x0[0x40];
  code *on_click;          /**< +0x40 */
  char field_0x44[0x10];
};
/** The panels of the combat screen: a row of 0x10-byte records from +0x18 of the space environment. */
struct HudPanel { HudButton *buttons; char field_0x4[0xc]; };
struct HudPages { char field_0x0[0x18]; HudPanel pages[6]; };

/** @brief Registers all tactical/engineering space HUD button callbacks.
 *  @note [asm] DOS VA 0x78e8c, 728 bytes. */
void anim_register_callbacks(void)
{
  uint idx;

  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x18) + 0x9c4) = (code *)(anim_sliders_full);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x18) + 0xa18) = (code *)(anim_sliders_zero);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x28) + 0xb14) = (code *)(anim_speed_button);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x28) + 0xb68) = (code *)(anim_speed_button);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x28) + 0xbbc) = (code *)(anim_speed_button);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x28) + 0xc10) = (code *)(anim_speed_button);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x28) + 0xc64) = (code *)(anim_speed_button);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x28) + 0xcb8) = (code *)(anim_speed_button);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x28) + 0xd0c) = (code *)(anim_speed_button);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x28) + 0xd60) = (code *)(anim_speed_button);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x28) + 0xdb4) = (code *)(anim_speed_button);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x28) + 0xe08) = (code *)(anim_speed_button);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x58) + 0xc64) = (code *)(anim_menu_scroll_up);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x58) + 0xcb8) = (code *)(anim_menu_scroll_down);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x58) + 0xd0c) = (code *)(anim_engage_menu_item);
  for (idx = 0; idx < 7; idx++) {
    (*(HudButton **)((*(undefined4 *)&g_space_env) + 0x58))[idx + 0x1e].on_click = (code *)(anim_menu_row_clicked);
  }
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x48) + 0xb14) = (code *)(anim_toggle_self_destruct);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x48) + 0xa6c) = (code *)(anim_toggle_shields);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x48) + 0xac0) = (code *)(anim_toggle_weapons);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x48) + 0xbbc) = (code *)(anim_alert_box_clicked);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x48) + 0xc10) = (code *)(anim_alert_box_clicked);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x48) + 0xc64) = (code *)(anim_alert_box_clicked);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x48) + 0xcb8) = (code *)(anim_alert_box_clicked);
  *(code **)(*(int *)((*(undefined4 *)&g_space_env) + 0x48) + 0xd0c) = (code *)(anim_alert_box_clicked);
  for (idx = 0; idx < 6; idx++) {
    (*(HudPages **)&(*(undefined4 *)&g_space_env))->pages[idx].buttons[20].on_click = (code *)(anim_toggle_full_view);
    (*(HudPages **)&(*(undefined4 *)&g_space_env))->pages[idx].buttons[19].on_click = (code *)(anim_next_camera);
    (*(HudPages **)&(*(undefined4 *)&g_space_env))->pages[idx].buttons[18].on_click = (code *)(anim_fire_all);
    (*(HudPages **)&(*(undefined4 *)&g_space_env))->pages[idx].buttons[17].on_click = (code *)(anim_fire_torpedo);
    (*(HudPages **)&(*(undefined4 *)&g_space_env))->pages[idx].buttons[16].on_click = (code *)(anim_fire_phasers);
    (*(HudPages **)&(*(undefined4 *)&g_space_env))->pages[idx].buttons[26].on_click = (code *)(texture_grid_zoom_in);
    (*(HudPages **)&(*(undefined4 *)&g_space_env))->pages[idx].buttons[27].on_click = (code *)(texture_grid_zoom_out);
    (*(HudPages **)&(*(undefined4 *)&g_space_env))->pages[idx].buttons[28].on_click = (code *)(anim_hail_target);
  }
}

/** @brief Sets all six engineering power sliders to 100%.
 *  @note [asm] DOS VA 0x79164, 79 bytes. Mac TrekGame.ppc: 0x13a630. */
void anim_sliders_full(void)
{
  uint idx;
  int slider;

  for (idx = 0x1f; idx <= 0x24; idx++) {
    slider = *(int *)(*(int *)((*(undefined4 *)&g_space_env) + 0x18) + idx * 0x54 + 0x20);
    *(undefined4 *)(slider + 4) = 100;
  }
  g_space_redraw = 1;
}

/** @brief Button callback: starts the 20-second self-destruct countdown, or cancels it.
 *  @note DOS VA 0x791b3, 158 bytes. */
void anim_toggle_self_destruct(int param_1)

{
  *(undefined4 *)(param_1 + 4) = 0;
  if (g_countdown_deadline != 0) {
    g_countdown_deadline = 0;
    *(undefined1 *)(param_1 + 1) = 1;
    g_space_redraw = 1;
    audio_cue_stop_speaker(0x56);
    audio_cue_schedule(0x56,0x246,1);
  }
  else {
    g_countdown_deadline = g_game_clock + 0x16bc;
    *(undefined1 *)(param_1 + 1) = 0;
    audio_cue_stop_speaker(0x56);
    audio_cue_schedule(0x55,0x246,1);
  }
  button_press(param_1);
  return;
}

/** @brief Sets all six engineering power sliders to 0%.
 *  @note [asm] DOS VA 0x79251, 79 bytes. */
void anim_sliders_zero(void)
{
  uint idx;
  int slider;

  for (idx = 0x1f; idx <= 0x24; idx++) {
    slider = *(int *)(*(int *)((*(undefined4 *)&g_space_env) + 0x18) + idx * 0x54 + 0x20);
    *(undefined4 *)(slider + 4) = 0;
  }
  g_space_redraw = 1;
}

/** @brief Toggles the player ship's shields on or off and plays the shield toggle cue.
 *  @note [asm] DOS VA 0x792a0, 99 bytes. */
void anim_toggle_shields(void)
{
  (g_shields_raised == 1) ? (g_shields_raised = 0) : (g_shields_raised = 1);
  if ((bool)g_shields_raised) {
    sound_cue_play(0x18, 0);
  }
  anim_set_shields(g_shields_raised);
}

/** @brief Raises or lowers the player ship's shields and updates the tactical HUD indicator.
 *  @note [asm] DOS VA 0x79303, 413 bytes. */
void anim_set_shields(char raise)
{
  int idx;
  char first_raise;
  int widget_or_sec;
  int ship_eng;

  ship_eng = *(int *)(*(int *)&g_combat_state->field_0xc + 0x564);
  widget_or_sec = *(int *)(*(int *)((*(undefined4 *)&g_space_env) + 0x48) + 0xa4c);
  if (raise != '\0') {
    *(undefined1 *)(widget_or_sec + 1) = 1;
    if (g_space_init_mode == 3 && g_ui_mode == 7) {
      panel_button_draw(widget_or_sec);
    }
    scanner_add_message(2, "Shields raised to 100%");
    first_raise = 0;
    if ((((*(unsigned *)(*(int *)&g_combat_state->field_0xc + 0x2b) & 4) == 0) ? 1 : 0) != 0) {
      if (*(byte *)(g_engineering_env + 0xac)) {
        first_raise = 1;
        *(byte *)(*(int *)&g_combat_state->field_0xc + 0x2b) |= 4;
      }
    }
    for (idx = 0; idx < *(int *)(ship_eng + 0x24); idx++) {
      int section = *(int *)(ship_eng + 0x20) + idx * 0x9c;
      if (*(int *)(section + 0x20) == 7) {
        if (*(int *)(section + 0x60) == 0) {
          *(undefined4 *)(section + 0x34) = *(undefined4 *)(section + 0x38);
          *(undefined4 *)(section + 0x98) = *(undefined4 *)(section + 0x38);
          *(undefined4 *)(section + 0x90) = *(undefined4 *)(section + 0x38);
          if (first_raise) {
            *(undefined4 *)(section + 0x30) = *(undefined4 *)(section + 0x38);
          }
          if (*(int *)(section + 0x88) != 0) {
            **(undefined4 **)(section + 0x88) = 100;
          }
        }
      }
    }
    sound_cue_queue(0x60, 0);
  } else {
    *(undefined1 *)(widget_or_sec + 1) = 0;
    if (g_space_init_mode == 3 && g_ui_mode == 7) {
      panel_button_draw(widget_or_sec);
    }
    sound_cue_play(0x61, 0);
  }
}

/** @brief Toggles the player ship's weapon-arming state and updates tactical indicators.
 *  @note [asm] DOS VA 0x794a0, 83 bytes. */
void anim_toggle_weapons(void)
{
  (g_weapons_armed == 0) ? (g_weapons_armed = 1) : (g_weapons_armed = 0);
  anim_set_weapons(g_weapons_armed);
  g_space_redraw = 1;
}

/** @brief Arms or disarms the player ship's weapons and updates the tactical HUD button.
 *  @note [asm] DOS VA 0x794f3, 469 bytes. Mac TrekGame.ppc: 0x13aa64. */
void anim_set_weapons(char arm)
{
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  uint flags;
  int ship_eng;
  int widget;

  widget = *(int *)(*(int *)((*(undefined4 *)&g_space_env) + 0x48) + 0xaa0);
  if (arm != '\0') {
    *(undefined1 *)(widget + 1) = 1;
    if (g_space_init_mode == 3 && g_ui_mode == 7) {
      panel_button_draw(widget);
    }
    ship_eng = *(int *)(*(int *)&g_combat_state->field_0xc + 0x564);
    flags = *(uint *)(*(int *)&g_combat_state->field_0xc + 0x28);
    if ((((flags & 0x800000) != 0) ? 1 : 0) != 0 ||
        (((flags & 0x1000000) != 0) ? 1 : 0) != 0 ||
        *(uint *)g_combat_state <= 1) {
      sound_cue_play(0x6b, 0);
      g_weapons_armed = 0;
      *(undefined1 *)(widget + 1) = 0;
      if (g_space_init_mode == 3 && g_ui_mode == 7) {
        panel_button_draw(widget);
      }
    } else {
      for (local_28 = 0; local_28 < *(int *)(ship_eng + 0x24); local_28++) {
        int section = *(int *)(ship_eng + 0x20) + local_28 * 0x9c;
        if (*(int *)(section + 0x20) == 1 || *(int *)(section + 0x20) == 2) {
          if (*(int *)(section + 0x60) == 0) {
            *(undefined4 *)(section + 0x34) = *(undefined4 *)(section + 0x38);
            *(undefined4 *)(section + 0x98) = *(undefined4 *)(section + 0x38);
            *(undefined4 *)(section + 0x90) = *(undefined4 *)(section + 0x38);
          }
        }
      }
      sound_cue_queue(0x1b, 0);
      if (*(int *)&g_combat_state->field_0x4 != 0) {
        if (*(int *)(*(int *)&g_combat_state->field_0x4 + 0xd0) != 0) {
          ai_run_battle_script(*(undefined4 *)&g_combat_state->field_0x4, 0);
        }
      }
    }
  } else {
    *(undefined1 *)(widget + 1) = 0;
    if (g_space_init_mode == 3 && g_ui_mode == 7) {
      panel_button_draw(widget);
    }
  }
}

/** @brief Button callback: fires the player's phasers.
 *  @note DOS VA 0x796c8, 33 bytes. */
void anim_fire_phasers(void)

{
  weapons_fire_phasers(*(undefined4 *)&g_combat_state->field_0xc);
  return;
}

/** @brief Button callback: fires a photon torpedo.
 *  @note DOS VA 0x796e9, 38 bytes. */
void anim_fire_torpedo(void)

{
  weapons_fire_torpedo(*(undefined4 *)&g_combat_state->field_0xc,0,0);
  return;
}

struct AnimHudBtn {
  byte pad0[0x20];
  undefined4 widget;
  byte pad1[0x14];
  code *on_press;
  undefined4 pad2;
  code *on_click;
  byte pad3[0x10];
};
struct AnimHudSlot {
  AnimHudBtn *btns;
  byte pad0[0xc];
};

/** @brief Fires both phaser and photon torpedo callbacks for the active HUD console.
 *  @note [asm] DOS VA 0x7970f, 169 bytes. */
void anim_fire_all(void)
{
  AnimHudBtn *phaser_btn;
  AnimHudBtn *torp_btn;

  phaser_btn = (AnimHudBtn *)((char *)((AnimHudSlot *)((*(undefined4 *)&g_space_env) + 0x18))[g_space_init_mode].btns + 0x540);
  torp_btn = (AnimHudBtn *)((char *)((AnimHudSlot *)((*(undefined4 *)&g_space_env) + 0x18))[g_space_init_mode].btns + 0x594);
  if (phaser_btn->on_press != (code *)0) {
    (*phaser_btn->on_press)(phaser_btn->widget);
  }
  if (phaser_btn->on_click != (code *)0) {
    (*phaser_btn->on_click)(phaser_btn->widget);
  }
  if (torp_btn->on_press != (code *)0) {
    (*torp_btn->on_press)(torp_btn->widget);
  }
  if (torp_btn->on_click != (code *)0) {
    (*torp_btn->on_click)(torp_btn->widget);
  }
}

/** @brief Handles clicks on the 10 helm impulse speed buttons and updates the speed readout.
 *  @note [asm] DOS VA 0x797b8, 249 bytes. */
void anim_speed_button(int button)
{
  undefined4 *readout;
  uint idx;
  int speed_pct;

  if (!*(byte *)(button + 1)) {
    *(undefined4 *)(button + 4) = 0;
    *(undefined1 *)(button + 1) = 0;
    button_press(button);
  }
  for (idx = 0x21; idx <= 0x2a; idx++) {
    if (*(int *)(*(int *)((*(undefined4 *)&g_space_env) + 0x28) + idx * 0x54 + 0x20) == button) {
      speed_pct = (idx - 0x21) * 5;
      break;
    }
  }
  readout = *(undefined4 **)(*(int *)((*(undefined4 *)&g_space_env) + 0x28) + 0x9f8);
  cpputils_fill_rect(*readout, readout[1], readout[2], readout[3], 0);
  crt_sprintf(readout[4], "%-2d", speed_pct);
  g_space_saved_block = speed_pct * 0x2e;
  label_draw(readout);
  if (speed_pct == 0) {
    sound_cue_play(0x24, 0);
  }
  if (speed_pct == 0x2d) {
    sound_cue_play(0x23, 0);
  }
}

/** @brief Cycles the space combat camera target/view and marks the HUD dirty.
 *  @note [asm] DOS VA 0x798b1, 29 bytes. */
void anim_next_camera(void)
{
  camera_auto_cycle();
  g_space_redraw = 1;
}

/** @brief Engages or cancels the currently highlighted tactical computer menu item.
 *  @note [asm] DOS VA 0x798ce, 304 bytes. */
void anim_engage_menu_item(int button)
{
  int item_widget;
  uint *entry;

  if ((int)g_menu_selected == -1) {
    exit_error_unknown_engage(0);
  } else if (!*(byte *)(button + 1)) {
    exit_error_unknown_engage(0);
    sound_cue_play(0xf, 0);
  } else {
    sound_cue_play(0xe, 0);
    item_widget = *(int *)(((int)g_menu_selected + 0x1e) * 0x54 + *(int *)((*(undefined4 *)&g_space_env) + 0x58) + 0x20);
    entry = *(uint **)(item_widget + 0x40);
    if (entry != (uint *)0) {
      switch (*entry) {
      case 2:
        if (entry[1] != 0) {
          menu_heading_close(entry);
        } else {
          menu_heading_open(entry);
        }
        break;
      case 1:
        mono_print("Branch %s\n", *(undefined4 *)(item_widget + 0x4c));
        exit_error_unknown_engage(1);
        tactics_do_user_branch(*(undefined4 *)(*(int *)&g_combat_state->field_0xc + 0x550), entry[2]);
        *(undefined1 *)(*(int *)&g_combat_state->field_0xc + 0x554) = 1;
        break;
      }
    } else {
      exit_error_unknown_engage(0);
    }
  }
}

/** @brief Scrolls the tactical computer menu selection upward by one row.
 *  @note [asm] DOS VA 0x799fe, 157 bytes. */
void anim_menu_scroll_up(void)
{
  int widget;
  int idx;

  if ((int)g_menu_scroll > 0) {
    g_menu_scroll = (int)g_menu_scroll - 1;
  } else if ((int)g_menu_selected > 0) {
    g_menu_selected = (int)g_menu_selected - 1;
  } else {
    g_menu_selected = 0;
  }
  for (idx = 0; idx < 7; idx++) {
    widget = *(int *)((idx + 0x1e) * 0x54 + *(int *)((*(undefined4 *)&g_space_env) + 0x58) + 0x20);
    *(undefined1 *)(widget + 1) = 0;
  }
  widget = *(int *)(((int)g_menu_selected + 0x1e) * 0x54 + *(int *)((*(undefined4 *)&g_space_env) + 0x58) + 0x20);
  *(undefined1 *)(widget + 1) = 1;
  menu_draw_list();
}

/** @brief Scrolls the tactical computer menu selection downward by one row.
 *  @note [asm] DOS VA 0x79a9b, 184 bytes. */
void anim_menu_scroll_down(void)
{
  int widget;
  int idx;

  if ((int)g_menu_scroll + 7 < (int)lists_count(g_menu_list)) {
    g_menu_scroll = (int)g_menu_scroll + 1;
  } else if ((int)g_menu_selected < 6) {
    g_menu_selected = (int)g_menu_selected + 1;
  } else if ((int)g_menu_selected == -1) {
    g_menu_selected = 6;
  }
  for (idx = 0; idx < 7; idx++) {
    widget = *(int *)((idx + 0x1e) * 0x54 + *(int *)((*(undefined4 *)&g_space_env) + 0x58) + 0x20);
    *(undefined1 *)(widget + 1) = 0;
  }
  widget = *(int *)(((int)g_menu_selected + 0x1e) * 0x54 + *(int *)((*(undefined4 *)&g_space_env) + 0x58) + 0x20);
  *(undefined1 *)(widget + 1) = 1;
  menu_draw_list();
}

/** @brief Highlights the clicked tactical computer menu row and clears all other rows.
 *  @note [asm] DOS VA 0x79b53, 161 bytes. */
void anim_menu_row_clicked(int clicked_widget)
{
  int row_widget;
  int idx;
  int selected;

  selected = -1;
  for (idx = 0; idx < 7; idx++) {
    row_widget = *(int *)((idx + 0x1e) * 0x54 + *(int *)((*(undefined4 *)&g_space_env) + 0x58) + 0x20);
    if (clicked_widget == row_widget) {
      selected = idx;
      *(undefined1 *)(row_widget + 1) = 1;
      panel_button_draw_text(row_widget);
    } else if (*(byte *)(row_widget + 1)) {
      *(undefined1 *)(row_widget + 1) = 0;
      panel_button_draw_text(row_widget);
    }
  }
  if (selected != -1) {
    exit_error_unknown_engage(0);
    g_menu_selected = selected;
  }
}

/** @brief Toggles between full-screen viewscreen mode and tactical console split-screen mode.
 *  @note [asm] DOS VA 0x79bf4, 648 bytes. */
void anim_toggle_full_view(undefined4 unused_arg)
{
  int idx;

  if (*(byte *)((*(undefined4 *)&g_space_env) + 0x74)) {
    *(undefined1 *)((*(undefined4 *)&g_space_env) + 0x74) = 0;
    g_view_left = 0;
    g_view_top = 0x13;
    g_view_right = 0x280;
    g_view_bottom = 0x128;
    g_view_width = 0x281;
    g_view_height = 0x116;
    g_viewport_pixel_offset = 0x2f80;
    for (idx = 0; (unsigned)idx < 6; idx++) {
      *(undefined1 * )(*(int * )(((*(undefined4 *)&g_space_env) + 0x18) + idx * 0x10) + 0x888) = 0;
      *(undefined1 * )(*(int * )(((*(undefined4 *)&g_space_env) + 0x18) + idx * 0x10) + 0x8dc) = 0;
    }
    help_setup_viewport();
    camera_set_scale(g_space_init_flag_a);
    viewport_set(0, 0, 1.0f, 1.0f, 0.5f, 0.5f, 0xaab);
  }
  else {
    *(undefined1 *)((*(undefined4 *)&g_space_env) + 0x74) = 1;
    g_view_left = 0x13f;
    g_view_top = 0x17;
    g_view_right = 0x27f;
    g_view_bottom = 0xf3;
    g_view_width = 0x140;
    g_view_height = 0xdc;
    g_viewport_pixel_offset = 0x3abf;
    cpputils_fill_rect(0, 0, 0x27f, 0x1df, 0);
    help_setup_viewport();
    camera_set_scale(g_space_init_flag_a);
    viewport_set(0, 0, 1.0f, 1.0f, 0.5f, 0.5f, 0xaab);
    fx_load_space_background("spc00a.pic");
    cpputils_fill_rect(0x7d, 0x12e, 0x1dd, 0x1da, 0);
    screen_mark_dirty(0x7d, 0x12e, 0x1dd, 0x1da);
    for (idx = 0; (unsigned)idx < 6; idx++) {
      *(undefined1 * )(*(int * )(((*(undefined4 *)&g_space_env) + 0x18) + idx * 0x10) + 0x888) = 1;
      *(undefined1 *)(*(int *)(0x18 + (*(undefined4 *)&g_space_env) + idx * 0x10) + 0x8dc) = 1;
    }
    for (idx = 0; idx < *(uint *)g_combat_state; idx++) {
      *(undefined1 *)(*(int *)(idx * 4 + (char *)g_combat_state + 0x10) + 0x711) = 0;
    }
    panel_draw((int)&g_space_env->panels[(*(int *)&g_space_init_mode)]);
    screen_mark_dirty(0, 0, 0x27f, 0x1df);
  }
  g_space_redraw = 1;
}

/** @brief Initiates a hail to the currently targeted ship in space combat.
 *  @note [asm] DOS VA 0x79e7c, 317 bytes. */
void anim_hail_target(void)
{
  signed char hailed;

  hailed = '\0';
  if (*(int *)&g_combat_state->field_0x4 == 0 ||
      *(int *)(*(int *)&g_combat_state->field_0x4 + 0x24) != 0 ||
      (((*(unsigned *)(*(int *)&g_combat_state->field_0x4 + 0x28) & 0x80) != 0) ? 1 : 0) != 0) {
    sound_cue_play(0x5b, 0);
  } else {
    if ((*(int *)((char *)&g_hail_conversation + 1) >> 0x18) != -1) {
      if ((*(int *)((char *)&g_hail_conversation + 1) >> 0x18) == 7 ||
          (*(int *)((char *)&g_hail_conversation + 1) >> 0x18) == 8 ||
          (*(int *)((char *)&g_hail_conversation + 1) >> 0x18) == 0xe) {
        (*(undefined1 *)((char *)&g_hail_conversation + 4)) = 7;
        mono_print("Hail type had been previously set\n");
        hailed = ai_handle_pending_screen();
      }
    } else if (*(int *)&g_combat_state->field_0x4 != 0 &&
               *(int *)(*(int *)&g_combat_state->field_0x4 + 0xcc) != 0) {
      if (*(int *)(*(int *)(*(int *)&g_combat_state->field_0x4 + 0xcc) + 0xd8) != 0) {
        mono_print("Hail type had been previously set\n");
        int kind = ai_battle_report_number(*(undefined4 *)&g_combat_state->field_0x4);
        hailed = (signed char)ai_run_ship_script(*(undefined4 *)&g_combat_state->field_0x4, kind);
      }
    }
    if (!hailed) {
      sound_cue_play(0x5b, 0);
    }
  }
}

/** @brief Applies the alert level whose box is lit.
 *  @note DOS VA 0x79fb9, 108 bytes. */
struct Anim79fb9Rec { char pad[0x20]; char *name; char pad2[0x30]; };
struct Anim79fb9Holder { char pad[0x48]; Anim79fb9Rec *recs; };
/** @brief Applies the alert level whose box is lit. */
void anim_alert_box_clicked(void)
{
  char *name;
  int i;
  int found;
  found = -1;
  for (i = 0; i < 5; i++) {
    name = (*(Anim79fb9Holder **)&(*(undefined4 *)&g_space_env))->recs[i + 0x23].name;
    if (*name != (char)0) {
      found = i;
      break;
    }
  }
  if (found != -1)
    fx_set_alert_level(found);
}
