/** @file anim.cpp */

#define NOPROTO_anim_796c8
#define NOPROTO_anim_796e9
#define NOPROTO_anim_798b1
#define NOPROTO_anim_785e7
#define NOPROTO_anim_7865d
#define NOPROTO_anim_78e8c
#define NOPROTO_anim_79164
#define NOPROTO_anim_79251
#define NOPROTO_anim_792a0
#define NOPROTO_anim_79303
#define NOPROTO_anim_794a0
#define NOPROTO_anim_794f3
#define NOPROTO_anim_7970f
#define NOPROTO_anim_797b8
#define NOPROTO_anim_798ce
#define NOPROTO_anim_799fe
#define NOPROTO_anim_79a9b
#define NOPROTO_anim_79b53
#define NOPROTO_anim_79bf4
#define NOPROTO_anim_hail_type_had
#define NOPROTO_anim_79fb9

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

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] Was Ghidra DAT_001896a4 (DOS 0x1896a4). */
#define g_space_env_ptr (DAT_001896a4)

/** Engineering environment record (freed by mech_engineering_destroyed); +0xac is a toggled byte flag here. [asm] Was Ghidra DAT_001896a0 (DOS 0x1896a0). */
#define g_engineering_env (DAT_001896a0)

/** Current ship object compared against in the damage_* routines. [asm] Was Ghidra DAT_001896a8 (DOS 0x1896a8). */
#define g_player_ship (DAT_001896a8)

/** Flag set to 1 in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210e04 (DOS 0x210e04). */
#define g_flight_flag_c (DAT_00210e04)

/** Flag cleared in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210d54 (DOS 0x210d54). */
#define g_flight_flag_d (DAT_00210d54)

/** Current hail request record (who is being hailed and the response state) used by the bridge speech code. [inf] Was Ghidra DAT_00211580 (DOS 0x211580). */
#define g_hail_info (DAT_00211580)

/** Space animation selector, 0 = none (passed to anim_794f3). [inf] Was Ghidra DAT_00210d60 (DOS 0x210d60). */
#define g_space_anim_a (DAT_00210d60)

/** Space animation byte (passed to anim_79303, saved with the combat state). [inf] Was Ghidra DAT_00210d61 (DOS 0x210d61). */
#define g_space_anim_b (DAT_00210d61)

/** Space combat state flags (bit 0 and bit 1 tested in space_80e90). [inf] Was Ghidra DAT_00210df4 (DOS 0x210df4). */
#define g_space_flags (DAT_00210df4)

/** Cleared during space initialisation. [inf] Was Ghidra DAT_00210e08 (DOS 0x210e08). */
#define g_space_init_flag_a (DAT_00210e08)

/** Set to 3 during space initialisation. [inf] Was Ghidra DAT_00210e18 (DOS 0x210e18). */
#define g_space_init_mode (DAT_00210e18)

/** Block read/written with the save game by space_81ab1/bad_file_load (4 bytes). [inf] Was Ghidra DAT_00210e94 (DOS 0x210e94). */
#define g_space_saved_block (DAT_00210e94)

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

/** Menu entry list (lists_nth by scroll + index). [inf] Was Ghidra DAT_002113d0 (DOS 0x2113d0). */
#define g_menu_list (DAT_002113d0)

/** Scroll offset into g_menu_list. [inf] Was Ghidra DAT_002113d4 (DOS 0x2113d4). */
#define g_menu_scroll (DAT_002113d4)

/** Selected menu item, 0xffffffff = none. [inf] Was Ghidra DAT_001680f0 (DOS 0x1680f0). */
#define g_menu_selected (DAT_001680f0)

/** Lower clip bound compared against param+4 in button_press/28e39/28f0f. [inf] Was Ghidra DAT_00159554 (DOS 0x159554). */
#define g_util_clip_limit (DAT_00159554)

/** Constant 0x3abf stored by spcutil_84ec5. [inf] Was Ghidra DAT_001683a4 (DOS 0x1683a4). */
#define g_space_init_const (DAT_001683a4)

/** Float distance above which anim_7831d takes the far branch. [inf] Was Ghidra DAT_000f8ff4 (DOS 0xf8ff4). */
#define g_anim_distance_threshold (DAT_000f8ff4)
void anim_796c8(void);
void anim_796e9(void);
void anim_798b1(void);

int runtime_b0b03(...);
float runtime_b81ec(...);
int runtime_b966c(...);
int runtime_b9744(...);
void anim_785e7(void);
void anim_7865d(void);
void anim_78e8c(void);
void anim_79164(void);
void anim_79251(void);
void anim_792a0(void);
void anim_79303(char enable);
void anim_794a0(void);
void anim_794f3(char enable);
void anim_7970f(void);
void anim_797b8(int param_1);
void anim_798ce(int param_1);
void anim_799fe(void);
void anim_79a9b(void);
void anim_79b53(int param_1);
void anim_79bf4(undefined4 param_1);
void anim_hail_type_had(void);
void anim_79fb9(void);

/** @brief Finds the weakest shield index on a ship (8 shields for player, 2 for enemy).
 *  @note [asm] DOS VA 0x78046, 241 bytes. */
int anim_78046(int ship_eng)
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
void anim_78137(int ship)
{
  int target;
  float *rot_cmd;
  uint shield_diff;

  target = *(int *)(ship + 0x548);
  rot_cmd = (float *)(ship + 0x160);
  if (target != 0 && *(int *)(target + 0x24) == 0 &&
      (((*(unsigned *)(target + 0x28) & 0x80) != 0) ? 1 : 0) == 0) {
    shield_diff = anim_7821d(*(undefined4 *)(ship + 0x564));
    shield_diff ^= texture_8aac1(ship, target + 300);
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
int anim_7821d(int ship_eng)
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
void anim_7831d(int ship)
{
  float dist;

  mono_print("%s performing sudden impact.\n", ship);
  dist = runtime_b81ec((float *)(ship + 300), (float *)(*(int *)(ship + 0x548) + 300));
  *(float *)(ship + 0x1b8) = *(float *)(*(int *)(ship + 0x548) + 300);
  *(float *)(ship + 0x1bc) = *(float *)(*(int *)(ship + 0x548) + 0x130);
  *(float *)(ship + 0x1c0) = *(float *)(*(int *)(ship + 0x548) + 0x134);
  *(undefined1 *)(ship + 0x1c4) = 1;
  if (dist > (*(float *)&g_anim_distance_threshold)) {
    *(undefined4 *)(ship + 400) = 0x43fa0000;
    weapons_target_cloaked_no(ship, 1, 0);
  } else {
    *(undefined4 *)(ship + 400) = 0;
    if ((((*(unsigned *)(*(int *)(ship + 0x548) + 0x2b) & 8) == 0) ? 1 : 0) != 0) {
      weapons_target_cloaked_no(ship, 1, 0);
      weapons_engaging_auto_defenses(ship);
    }
  }
}

/** Pick a new target for a ship (+0x548): the first combat ship (not the ship, not its target) that is visible, within
 *  18000 and accepted by texture_8ac6f, when the ship has none yet or the candidate is more than 0x28 ahead (+0x44).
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
  for (i = 0; i < *(unsigned int *)g_Combat_211380; i++) {
    other = ((CombatShips *)g_Combat_211380)->ships[i];
    if (other != 0) {
      if (other != *(char **)(ship + 0x548)) {
        if (other != (char *)ship) {
          if (type2) {
            fallback = other;
          }
          else {
            fallback = *(char **)((char *)g_Combat_211380 + 0xc);
          }
          if (((*(int *)(other + 0x2b) & 8) ? 1 : 0) == 0) {
            if ((((*(int *)(ship + 0x28) & 4) == 0) ? 1 : 0) == 0) {
              if (vec_distance((float *)(ship + 0x12c), (float *)(other + 0x12c)) <= 18000.0f) {
                if (!texture_8ac6f(other)) {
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
  if (*(char **)(ship + 0x548) == 0 && *(unsigned int *)g_Combat_211380 > 1) {
    *(char **)(ship + 0x548) = fallback;
  }
  if (*(char **)(ship + 0x548) != 0) {
    geoload_select_target(*(int *)(*(char **)(ship + 0x548) + 0x1c));
  }
}

/** @brief Enables tactical AI mode and hides space/engineering HUD panels when allowed.
 *  @note [asm] DOS VA 0x785e7, 118 bytes. Mac TrekGame.ppc: 0x120c7c. */
void anim_785e7(void)
{
  if (!g_flight_flag_d) {
    if (g_Combat_211380 != (Combat *)0) {
      if (*(int *)g_Combat_211380 == 2) {
        if ((*(int *)(*(int *)&g_Combat_211380->field_0x14 + 0x15) >> 0x18) == 8) {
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
      g_flight_flag_c = 1;
    }
    g_ai_active = 1;
  }
}

/** @brief Disables tactical AI mode and restores space/engineering HUD panels.
 *  @note [asm] DOS VA 0x7865d, 80 bytes. Mac TrekGame.ppc: 0x120d48. */
void anim_7865d(void)
{
  if (!g_flight_flag_d) {
    if ((*(int *)&g_space_flags & 4) != 0) {
      space_panels_show();
    }
    if ((*(int *)&g_space_flags & 1) != 0) {
      mech_panels_show();
    }
    if (g_ai_active != 0) {
      g_flight_flag_c = 1;
    }
    g_ai_active = 0;
  }
}

T3DANIM * anim_error_reading_anim(undefined4 param_1)

{
  T3DANIM *self;
  int local_14;
  
  self = (T3DANIM *)(_ncalloc(0x88,"3DANIM","..\\space\\anim.cpp",0x31));
  if (self == (T3DANIM *)0x0) {
    mono_print("%s\n","Out of memory.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\anim.cpp",0x34);
    sttng_fatal_error(0,"Out of memory.",config_error_exit_code());
  }
  self->field115_0x7c = (int *)resmgr_2160c(param_1,(SCRIPT *)&local_14);
  if (self->field115_0x7c == (int *)0x0) {
    mono_print("%s\n","ERROR! Reading Anim failed.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\anim.cpp",0x3a);
    sttng_fatal_error(0,"ERROR! Reading Anim failed.",config_error_exit_code());
  }
  self->field116_0x80 = (uint *)((int)self->field115_0x7c + local_14);
  *(undefined4 *)&self->field_0x10 = 0;
  *(undefined4 *)&self->field_0x8 = 0;
  *(undefined4 *)&self->field_0x4 = 0x1e;
  if (!(anim_too_many_frames(self))) {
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
undefined1 anim_too_many_frames(T3DANIM *self)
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

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x7898b, 41 bytes. */
undefined4 anim_7898b(undefined4 param_1,SCRIPT *param_2)

{
  
  return resmgr_2160c(param_1,param_2);
}

/** @brief Validates and frees a 3D animation object and its backing file buffer.
 *  @note [asm] DOS VA 0x789b4, 257 bytes. */
undefined1 anim_tried_delete_nonexistent(int *anim)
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
  sprite_free(anim, "..\\space\\anim.cpp", 0xcf);
  return 1;
}

extern undefined4 DAT_00159554;
/** @brief Draws the current frame of a 3D animation at (x, y) and advances its frame counter on schedule.
 *  @note [asm] DOS VA 0x78ab5, 315 bytes. */
undefined1 anim_78ab5(int *anim, int x, int y)
{
  if (*anim != 0x53505254 || anim[3] < 1) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Bad sprite data!\n", "..\\space\\anim.cpp", 0xdb);
    return 0;
  }
  if (anim[4] < 0 || anim[4] > anim[3]) {
    anim[4] = 0;
  }
  if (*(byte *)(anim + 0x21)) {
    awayteam_337df(x, y, anim[5], anim[6], anim[anim[4] + 7]);
  } else {
    screen_draw_image(x, y, anim[anim[4] + 7]);
  }
  awayteam_update_span_bounds(x, y, x + anim[5], y + anim[6]);
  if (anim[2] + anim[1] < (int)g_util_clip_limit) {
    anim[4]++;
    anim[2] = g_util_clip_limit;
  }
  if (anim[4] >= anim[3]) {
    anim[4] = 0;
    return 0;
  }
  return 1;
}

/** @brief Resets a 3D animation back to frame 0.
 *  @note [asm] DOS VA 0x78bf0, 27 bytes. */
void anim_78bf0(int anim)
{
  *(undefined4 *)(anim + 0x10) = 0;
}

/** @brief Returns the frame data pointer for a given frame index, or NULL if out of range.
 *  @note [asm] DOS VA 0x78c0b, 63 bytes. */
undefined4 anim_78c0b(int anim, int frame_idx)
{
  if (frame_idx < 0 || frame_idx >= *(int *)(anim + 0xc)) {
    return 0;
  }
  return *(undefined4 *)(frame_idx * 4 + anim + 0x18);
}

/** @brief Decompresses all RLE frames of a 3D animation into a flat memory buffer.
 *  @note [asm] DOS VA 0x78c4a, 403 bytes. */
void anim_animation_already_decompressed(int *anim, size_t tag)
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
        buffer = (Menu *)_ncalloc(total_bytes, (const char *)tag, "..\\space\\anim.cpp", 0x12e);
      } else {
        buffer = (Menu *)_ncalloc(total_bytes, "DECOMP", "..\\space\\anim.cpp", 0x130);
      }
      cursor = buffer;
      for (frame_idx = 0; frame_idx < anim[3]; frame_idx++) {
        awayteam_333ad(anim[5], anim[6], anim[frame_idx + 7], cursor);
        anim[frame_idx + 7] = (int)&cursor->field_0x4;
        cursor = (Menu *)((char *)cursor + anim[5] * anim[6] + 0x10);
      }
      sprite_free(anim[0x1f], "..\\space\\anim.cpp", 0x13b);
      anim[0x1f] = (int)buffer;
      anim[0x20] = (int)(&buffer->field0_0x0 + total_bytes);
      *(undefined1 *)(anim + 0x21) = 0;
    }
  }
}

/** @brief Copies raw pixel data into a decompressed animation frame slot.
 *  @note [asm] DOS VA 0x78ddd, 163 bytes. */
void anim_78ddd(int *anim, void *pixels, int frame_idx)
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
void anim_78e8c(void)
{
  uint idx;

  *(code **)(*(int *)(g_space_env_ptr + 0x18) + 0x9c4) = (code *)(anim_79164);
  *(code **)(*(int *)(g_space_env_ptr + 0x18) + 0xa18) = (code *)(anim_79251);
  *(code **)(*(int *)(g_space_env_ptr + 0x28) + 0xb14) = (code *)(anim_797b8);
  *(code **)(*(int *)(g_space_env_ptr + 0x28) + 0xb68) = (code *)(anim_797b8);
  *(code **)(*(int *)(g_space_env_ptr + 0x28) + 0xbbc) = (code *)(anim_797b8);
  *(code **)(*(int *)(g_space_env_ptr + 0x28) + 0xc10) = (code *)(anim_797b8);
  *(code **)(*(int *)(g_space_env_ptr + 0x28) + 0xc64) = (code *)(anim_797b8);
  *(code **)(*(int *)(g_space_env_ptr + 0x28) + 0xcb8) = (code *)(anim_797b8);
  *(code **)(*(int *)(g_space_env_ptr + 0x28) + 0xd0c) = (code *)(anim_797b8);
  *(code **)(*(int *)(g_space_env_ptr + 0x28) + 0xd60) = (code *)(anim_797b8);
  *(code **)(*(int *)(g_space_env_ptr + 0x28) + 0xdb4) = (code *)(anim_797b8);
  *(code **)(*(int *)(g_space_env_ptr + 0x28) + 0xe08) = (code *)(anim_797b8);
  *(code **)(*(int *)(g_space_env_ptr + 0x58) + 0xc64) = (code *)(anim_799fe);
  *(code **)(*(int *)(g_space_env_ptr + 0x58) + 0xcb8) = (code *)(anim_79a9b);
  *(code **)(*(int *)(g_space_env_ptr + 0x58) + 0xd0c) = (code *)(anim_798ce);
  for (idx = 0; idx < 7; idx++) {
    (*(HudButton **)(g_space_env_ptr + 0x58))[idx + 0x1e].on_click = (code *)(anim_79b53);
  }
  *(code **)(*(int *)(g_space_env_ptr + 0x48) + 0xb14) = (code *)(anim_791b3);
  *(code **)(*(int *)(g_space_env_ptr + 0x48) + 0xa6c) = (code *)(anim_792a0);
  *(code **)(*(int *)(g_space_env_ptr + 0x48) + 0xac0) = (code *)(anim_794a0);
  *(code **)(*(int *)(g_space_env_ptr + 0x48) + 0xbbc) = (code *)(anim_79fb9);
  *(code **)(*(int *)(g_space_env_ptr + 0x48) + 0xc10) = (code *)(anim_79fb9);
  *(code **)(*(int *)(g_space_env_ptr + 0x48) + 0xc64) = (code *)(anim_79fb9);
  *(code **)(*(int *)(g_space_env_ptr + 0x48) + 0xcb8) = (code *)(anim_79fb9);
  *(code **)(*(int *)(g_space_env_ptr + 0x48) + 0xd0c) = (code *)(anim_79fb9);
  for (idx = 0; idx < 6; idx++) {
    (*(HudPages **)&g_space_env_ptr)->pages[idx].buttons[20].on_click = (code *)(anim_79bf4);
    (*(HudPages **)&g_space_env_ptr)->pages[idx].buttons[19].on_click = (code *)(anim_798b1);
    (*(HudPages **)&g_space_env_ptr)->pages[idx].buttons[18].on_click = (code *)(anim_7970f);
    (*(HudPages **)&g_space_env_ptr)->pages[idx].buttons[17].on_click = (code *)(anim_796e9);
    (*(HudPages **)&g_space_env_ptr)->pages[idx].buttons[16].on_click = (code *)(anim_796c8);
    (*(HudPages **)&g_space_env_ptr)->pages[idx].buttons[26].on_click = (code *)(texture_grid_zoom_in);
    (*(HudPages **)&g_space_env_ptr)->pages[idx].buttons[27].on_click = (code *)(texture_grid_zoom_out);
    (*(HudPages **)&g_space_env_ptr)->pages[idx].buttons[28].on_click = (code *)(anim_hail_type_had);
  }
}

/** @brief Sets all six engineering power sliders to 100%.
 *  @note [asm] DOS VA 0x79164, 79 bytes. Mac TrekGame.ppc: 0x13a630. */
void anim_79164(void)
{
  uint idx;
  int slider;

  for (idx = 0x1f; idx <= 0x24; idx++) {
    slider = *(int *)(*(int *)(g_space_env_ptr + 0x18) + idx * 0x54 + 0x20);
    *(undefined4 *)(slider + 4) = 100;
  }
  g_flight_flag_c = 1;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x791b3, 158 bytes. */
void anim_791b3(int param_1)

{
  *(undefined4 *)(param_1 + 4) = 0;
  if (g_countdown_deadline != 0) {
    g_countdown_deadline = 0;
    *(undefined1 *)(param_1 + 1) = 1;
    g_flight_flag_c = 1;
    audio_751e0(0x56);
    audio_7515c(0x56,0x246,1);
  }
  else {
    g_countdown_deadline = g_game_clock + 0x16bc;
    *(undefined1 *)(param_1 + 1) = 0;
    audio_751e0(0x56);
    audio_7515c(0x55,0x246,1);
  }
  button_press(param_1);
  return;
}

/** @brief Sets all six engineering power sliders to 0%.
 *  @note [asm] DOS VA 0x79251, 79 bytes. */
void anim_79251(void)
{
  uint idx;
  int slider;

  for (idx = 0x1f; idx <= 0x24; idx++) {
    slider = *(int *)(*(int *)(g_space_env_ptr + 0x18) + idx * 0x54 + 0x20);
    *(undefined4 *)(slider + 4) = 0;
  }
  g_flight_flag_c = 1;
}

/** @brief Toggles the player ship's shields on or off and plays the shield toggle cue.
 *  @note [asm] DOS VA 0x792a0, 99 bytes. */
void anim_792a0(void)
{
  (g_space_anim_b == 1) ? (g_space_anim_b = 0) : (g_space_anim_b = 1);
  if ((bool)g_space_anim_b) {
    sound_cue_play(0x18, 0);
  }
  anim_79303(g_space_anim_b);
}

/** @brief Raises or lowers the player ship's shields and updates the tactical HUD indicator.
 *  @note [asm] DOS VA 0x79303, 413 bytes. */
void anim_79303(char raise)
{
  int idx;
  char first_raise;
  int widget_or_sec;
  int ship_eng;

  ship_eng = *(int *)(*(int *)&g_Combat_211380->field_0xc + 0x564);
  widget_or_sec = *(int *)(*(int *)(g_space_env_ptr + 0x48) + 0xa4c);
  if (raise != '\0') {
    *(undefined1 *)(widget_or_sec + 1) = 1;
    if (g_space_init_mode == 3 && g_ui_mode == 7) {
      panel_button_draw(widget_or_sec);
    }
    scanner_92bc8(2, "Shields raised to 100%");
    first_raise = 0;
    if ((((*(unsigned *)(*(int *)&g_Combat_211380->field_0xc + 0x2b) & 4) == 0) ? 1 : 0) != 0) {
      if (*(byte *)(g_engineering_env + 0xac)) {
        first_raise = 1;
        *(byte *)(*(int *)&g_Combat_211380->field_0xc + 0x2b) |= 4;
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
void anim_794a0(void)
{
  (g_space_anim_a == 0) ? (g_space_anim_a = 1) : (g_space_anim_a = 0);
  anim_794f3(g_space_anim_a);
  g_flight_flag_c = 1;
}

/** @brief Arms or disarms the player ship's weapons and updates the tactical HUD button.
 *  @note [asm] DOS VA 0x794f3, 469 bytes. Mac TrekGame.ppc: 0x13aa64. */
void anim_794f3(char arm)
{
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  uint flags;
  int ship_eng;
  int widget;

  widget = *(int *)(*(int *)(g_space_env_ptr + 0x48) + 0xaa0);
  if (arm != '\0') {
    *(undefined1 *)(widget + 1) = 1;
    if (g_space_init_mode == 3 && g_ui_mode == 7) {
      panel_button_draw(widget);
    }
    ship_eng = *(int *)(*(int *)&g_Combat_211380->field_0xc + 0x564);
    flags = *(uint *)(*(int *)&g_Combat_211380->field_0xc + 0x28);
    if ((((flags & 0x800000) != 0) ? 1 : 0) != 0 ||
        (((flags & 0x1000000) != 0) ? 1 : 0) != 0 ||
        *(uint *)g_Combat_211380 <= 1) {
      sound_cue_play(0x6b, 0);
      g_space_anim_a = 0;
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
      if (*(int *)&g_Combat_211380->field_0x4 != 0) {
        if (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0xd0) != 0) {
          ai_770b2(*(undefined4 *)&g_Combat_211380->field_0x4, 0);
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

/** @brief (not yet identified)
 *  @note DOS VA 0x796c8, 33 bytes. */
void anim_796c8(void)

{
  weapons_engaging_auto_defenses(*(undefined4 *)&g_Combat_211380->field_0xc);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x796e9, 38 bytes. */
void anim_796e9(void)

{
  weapons_target_cloaked_no(*(undefined4 *)&g_Combat_211380->field_0xc,0,0);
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
void anim_7970f(void)
{
  AnimHudBtn *phaser_btn;
  AnimHudBtn *torp_btn;

  phaser_btn = (AnimHudBtn *)((char *)((AnimHudSlot *)(g_space_env_ptr + 0x18))[g_space_init_mode].btns + 0x540);
  torp_btn = (AnimHudBtn *)((char *)((AnimHudSlot *)(g_space_env_ptr + 0x18))[g_space_init_mode].btns + 0x594);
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
void anim_797b8(int button)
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
    if (*(int *)(*(int *)(g_space_env_ptr + 0x28) + idx * 0x54 + 0x20) == button) {
      speed_pct = (idx - 0x21) * 5;
      break;
    }
  }
  readout = *(undefined4 **)(*(int *)(g_space_env_ptr + 0x28) + 0x9f8);
  cpputils_fill_rect(*readout, readout[1], readout[2], readout[3], 0);
  runtime_b0b03(readout[4], "%-2d", speed_pct);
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
void anim_798b1(void)
{
  camera_8f924();
  g_flight_flag_c = 1;
}

/** @brief Engages or cancels the currently highlighted tactical computer menu item.
 *  @note [asm] DOS VA 0x798ce, 304 bytes. */
void anim_798ce(int button)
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
    item_widget = *(int *)(((int)g_menu_selected + 0x1e) * 0x54 + *(int *)(g_space_env_ptr + 0x58) + 0x20);
    entry = *(uint **)(item_widget + 0x40);
    if (entry != (uint *)0) {
      switch (*entry) {
      case 2:
        if (entry[1] != 0) {
          menu_96ea7(entry);
        } else {
          menu_96e6e(entry);
        }
        break;
      case 1:
        mono_print("Branch %s\n", *(undefined4 *)(item_widget + 0x4c));
        exit_error_unknown_engage(1);
        tactics_tactic_user_branch(*(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x550), entry[2]);
        *(undefined1 *)(*(int *)&g_Combat_211380->field_0xc + 0x554) = 1;
        break;
      }
    } else {
      exit_error_unknown_engage(0);
    }
  }
}

/** @brief Scrolls the tactical computer menu selection upward by one row.
 *  @note [asm] DOS VA 0x799fe, 157 bytes. */
void anim_799fe(void)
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
    widget = *(int *)((idx + 0x1e) * 0x54 + *(int *)(g_space_env_ptr + 0x58) + 0x20);
    *(undefined1 *)(widget + 1) = 0;
  }
  widget = *(int *)(((int)g_menu_selected + 0x1e) * 0x54 + *(int *)(g_space_env_ptr + 0x58) + 0x20);
  *(undefined1 *)(widget + 1) = 1;
  menu_unknown_menu_item();
}

/** @brief Scrolls the tactical computer menu selection downward by one row.
 *  @note [asm] DOS VA 0x79a9b, 184 bytes. */
void anim_79a9b(void)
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
    widget = *(int *)((idx + 0x1e) * 0x54 + *(int *)(g_space_env_ptr + 0x58) + 0x20);
    *(undefined1 *)(widget + 1) = 0;
  }
  widget = *(int *)(((int)g_menu_selected + 0x1e) * 0x54 + *(int *)(g_space_env_ptr + 0x58) + 0x20);
  *(undefined1 *)(widget + 1) = 1;
  menu_unknown_menu_item();
}

/** @brief Highlights the clicked tactical computer menu row and clears all other rows.
 *  @note [asm] DOS VA 0x79b53, 161 bytes. */
void anim_79b53(int clicked_widget)
{
  int row_widget;
  int idx;
  int selected;

  selected = -1;
  for (idx = 0; idx < 7; idx++) {
    row_widget = *(int *)((idx + 0x1e) * 0x54 + *(int *)(g_space_env_ptr + 0x58) + 0x20);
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
void anim_79bf4(undefined4 unused_arg)
{
  int idx;

  if (*(byte *)(g_space_env_ptr + 0x74)) {
    *(undefined1 *)(g_space_env_ptr + 0x74) = 0;
    g_menu_rect_x0 = 0;
    g_menu_rect_y0 = 0x13;
    g_menu_rect_x1 = 0x280;
    g_menu_rect_y1 = 0x128;
    g_menu_icon_w = 0x281;
    g_menu_icon_h = 0x116;
    g_space_init_const = 0x2f80;
    for (idx = 0; (unsigned)idx < 6; idx++) {
      *(undefined1 * )(*(int * )((g_space_env_ptr + 0x18) + idx * 0x10) + 0x888) = 0;
      *(undefined1 * )(*(int * )((g_space_env_ptr + 0x18) + idx * 0x10) + 0x8dc) = 0;
    }
    help_9a6cf();
    runtime_b966c(g_space_init_flag_a);
    runtime_b9744(0, 0, 0x3f800000, 0x3f800000, 0x3f000000, 0x3f000000, 0xaab);
  }
  else {
    *(undefined1 *)(g_space_env_ptr + 0x74) = 1;
    g_menu_rect_x0 = 0x13f;
    g_menu_rect_y0 = 0x17;
    g_menu_rect_x1 = 0x27f;
    g_menu_rect_y1 = 0xf3;
    g_menu_icon_w = 0x140;
    g_menu_icon_h = 0xdc;
    g_space_init_const = 0x3abf;
    cpputils_fill_rect(0, 0, 0x27f, 0x1df, 0);
    help_9a6cf();
    runtime_b966c(g_space_init_flag_a);
    runtime_b9744(0, 0, 0x3f800000, 0x3f800000, 0x3f000000, 0x3f000000, 0xaab);
    fx_load_space_background("spc00a.pic");
    cpputils_fill_rect(0x7d, 0x12e, 0x1dd, 0x1da, 0);
    awayteam_update_span_bounds(0x7d, 0x12e, 0x1dd, 0x1da);
    for (idx = 0; (unsigned)idx < 6; idx++) {
      *(undefined1 * )(*(int * )((g_space_env_ptr + 0x18) + idx * 0x10) + 0x888) = 1;
      *(undefined1 *)(*(int *)(0x18 + g_space_env_ptr + idx * 0x10) + 0x8dc) = 1;
    }
    for (idx = 0; idx < *(uint *)g_Combat_211380; idx++) {
      *(undefined1 *)(*(int *)(idx * 4 + (char *)g_Combat_211380 + 0x10) + 0x711) = 0;
    }
    panel_draw((int)&g_space->panels[(*(int *)&DAT_00210e18)]);
    awayteam_update_span_bounds(0, 0, 0x27f, 0x1df);
  }
  g_flight_flag_c = 1;
}

/** @brief Initiates a hail to the currently targeted ship in space combat.
 *  @note [asm] DOS VA 0x79e7c, 317 bytes. */
void anim_hail_type_had(void)
{
  signed char hailed;

  hailed = '\0';
  if (*(int *)&g_Combat_211380->field_0x4 == 0 ||
      *(int *)(*(int *)&g_Combat_211380->field_0x4 + 0x24) != 0 ||
      (((*(unsigned *)(*(int *)&g_Combat_211380->field_0x4 + 0x28) & 0x80) != 0) ? 1 : 0) != 0) {
    sound_cue_play(0x5b, 0);
  } else {
    if ((*(int *)((char *)&g_hail_info + 1) >> 0x18) != -1) {
      if ((*(int *)((char *)&g_hail_info + 1) >> 0x18) == 7 ||
          (*(int *)((char *)&g_hail_info + 1) >> 0x18) == 8 ||
          (*(int *)((char *)&g_hail_info + 1) >> 0x18) == 0xe) {
        (*(undefined1 *)((char *)&g_hail_info + 4)) = 7;
        mono_print("Hail type had been previously set\n");
        hailed = ai_76ca6();
      }
    } else if (*(int *)&g_Combat_211380->field_0x4 != 0 &&
               *(int *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc) != 0) {
      if (*(int *)(*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc) + 0xd8) != 0) {
        mono_print("Hail type had been previously set\n");
        int kind = ai_768b7(*(undefined4 *)&g_Combat_211380->field_0x4);
        hailed = (signed char)ai_769ad(*(undefined4 *)&g_Combat_211380->field_0x4, kind);
      }
    }
    if (!hailed) {
      sound_cue_play(0x5b, 0);
    }
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x79fb9, 108 bytes. */
struct Anim79fb9Rec { char pad[0x20]; char *name; char pad2[0x30]; };
struct Anim79fb9Holder { char pad[0x48]; Anim79fb9Rec *recs; };
void anim_79fb9(void)
{
  char *name;
  int i;
  int found;
  found = -1;
  for (i = 0; i < 5; i++) {
    name = (*(Anim79fb9Holder **)&g_space_env_ptr)->recs[i + 0x23].name;
    if (*name != (char)0) {
      found = i;
      break;
    }
  }
  if (found != -1)
    fx_7a025(found);
}
