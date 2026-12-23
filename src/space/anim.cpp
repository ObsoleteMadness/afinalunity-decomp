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

#include "codes.h"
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
#include "engineering_env.h"

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */


/** Engineering environment record (freed by mech_engineering_destroy); +0xac is a toggled byte flag here. [asm] (DOS 0x1896a0) */
extern EngEnv *g_engineering_env;  /**< DOS 0x1896a0 */

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_ship;  /**< DOS 0x1896a8 */

/** Flag set to 1 in flight_combined_reactor_output. [inf] (DOS 0x210e04) */
extern byte g_space_redraw;  /**< DOS 0x210e04 */

/** Flag cleared in flight_combined_reactor_output. [inf] (DOS 0x210d54) */
extern byte g_space_resume_requested;  /**< DOS 0x210d54 */

/** Current hail request record (who is being hailed and the response state) used by the bridge speech code. [inf] (DOS 0x211580) */
extern HailInfo g_hail_conversation;  /**< DOS 0x211580 */

/** Space animation selector, 0 = none (passed to anim_set_weapons). [inf] (DOS 0x210d60) */
extern byte g_weapons_armed;  /**< DOS 0x210d60 */

/** Space animation byte (passed to anim_set_shields, saved with the combat state). [inf] (DOS 0x210d61) */
extern byte g_shields_raised;  /**< DOS 0x210d61 */

/** Space combat state flags (bit 0 and bit 1 tested in space_run_combat). [inf] (DOS 0x210df4) */
extern byte g_space_flags;  /**< DOS 0x210df4 */

/** Cleared during space initialisation. [inf] (DOS 0x210e08) */
extern int g_space_view_scale;  /**< DOS 0x210e08 */

/** Set to 3 during space initialisation. [inf] (DOS 0x210e18) */
extern int g_space_page;  /**< DOS 0x210e18 */

/** Block read/written with the save game by space_save_block/bad_file_load (4 bytes). [inf] (DOS 0x210e94) */
extern int g_torpedo_spread;  /**< DOS 0x210e94 */

/** Width of a menu icon; centred as (w >> 1) - 6. [inf] (DOS 0x16839c) */
extern int g_view_width;  /**< DOS 0x16839c */

/** Height of a menu icon. [inf] (DOS 0x1683a0) */
extern int g_view_height;  /**< DOS 0x1683a0 */

/** Left of the menu layout rectangle. [inf] (DOS 0x16838c) */
extern int g_view_left;  /**< DOS 0x16838c */

/** Right of the menu layout rectangle. [inf] (DOS 0x168394) */
extern int g_view_right;  /**< DOS 0x168394 */

/** Top of the menu layout rectangle. [inf] (DOS 0x168390) */
extern int g_view_top;  /**< DOS 0x168390 */

/** Bottom of the menu layout rectangle. [inf] (DOS 0x168398) */
extern int g_view_bottom;  /**< DOS 0x168398 */

/** Menu entry list (lists_nth by scroll + index). [inf] (DOS 0x2113d0) */
extern ListNode *g_menu_list;  /**< DOS 0x2113d0 */

/** Scroll offset into g_menu_list. [inf] (DOS 0x2113d4) */
extern int g_menu_scroll;  /**< DOS 0x2113d4 */

/** Selected menu item, 0xffffffff = none. [inf] (DOS 0x1680f0) */
extern int g_menu_selected;  /**< DOS 0x1680f0 */

/** Lower clip bound compared against param+4 in button_press/28e39/28f0f. [inf] (DOS 0x159554) */
extern dword g_game_clock;  /**< DOS 0x159554 */

/** Constant 0x3abf stored by spcutil_setup_screen. [inf] (DOS 0x1683a4) */
extern int g_viewport_pixel_offset;  /**< DOS 0x1683a4 */

/** Float distance above which anim_sudden_impact takes the far branch. [inf] (DOS 0xf8ff4) */
extern byte g_anim_distance_threshold;  /**< DOS 0xf8ff4 */
void anim_fire_phasers(void);
void anim_fire_torpedo(void);
void anim_next_camera(void);

int crt_sprintf(char *text, const char *format, ...);
extern "C" float vec_distance(float *a, float *b);
extern "C" void camera_set_scale(int scale);
extern "C" void viewport_set(float x0, float y0, float x1, float y1, float cx, float cy, int fov);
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
void anim_speed_button(PanelTextButton *button);
void anim_engage_menu_item(PanelTextButton *button);
void anim_menu_scroll_up(void);
void anim_menu_scroll_down(void);
void anim_menu_row_clicked(PanelTextButton *clicked_widget);
void anim_toggle_full_view(int unused_arg);
void anim_hail_target(void);
void anim_alert_box_clicked(void);

/** @brief Finds the weakest shield index on a ship (8 shields for player, 2 for enemy).
 *  @note [asm] DOS VA 0x78046, 241 bytes. */
int anim_weakest_shield(SHIPUNIT *ship_eng)
{
  EngineeringUnit *section;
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
      section = &ship_eng->units[idx];
      if (section->power < min_power) {
        min_power = section->power;
        best_idx = idx;
      }
    }
  } else {
    for (idx = 0; idx <= 1; idx++) {
      section = &ship_eng->units[idx];
      if (section->power < min_power) {
        min_power = section->power;
        best_idx = idx;
      }
    }
  }
  mono_print("%s is targeting weak shield %s\n", ship_eng, ship_eng->units[best_idx].name);
  return best_idx;
}

/** @brief Orients an AI ship to present its strongest shield toward its current target.
 *  @note [asm] DOS VA 0x78137, 230 bytes. */
void anim_face_strongest_shield(CombatShip *ship)
{
  CombatShip *target;
  float *rot_cmd;
  uint shield_diff;

  target = ship->target;
  rot_cmd = ship->steering.axis;
  if (target != 0 && target->destroyed == 0 &&
      (((target->flags & 0x80) != 0) ? 1 : 0) == 0) {
    shield_diff = anim_strongest_shield(ship->systems);
    shield_diff ^= texture_ship_side_of_point(ship, target->position);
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
int anim_strongest_shield(SHIPUNIT *ship_eng)
{
  EngineeringUnit *section;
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
      section = &ship_eng->units[idx];
      if (section->power > max_power) {
        max_power = section->power;
        best_idx = idx;
      }
    }
  } else {
    for (idx = 0; idx <= 1; idx++) {
      section = &ship_eng->units[idx];
      if (section->power > max_power) {
        max_power = section->power;
        best_idx = idx;
      }
    }
  }
  if (best_idx == -1) {
    return 0;
  }
  mono_print("%s is projecting strong shield %s\n", ship_eng, ship_eng->units[best_idx].name);
  return best_idx;
}

/** @brief Executes the AI "sudden impact" attack maneuver toward a ship's target.
 *  @note [asm] DOS VA 0x7831d, 291 bytes. */
void anim_sudden_impact(CombatShip *ship)
{
  float dist;

  mono_print("%s performing sudden impact.\n", ship);
  dist = vec_distance(ship->position, ship->target->position);
  ship->waypoint[0] = ship->target->position[0];
  ship->waypoint[1] = ship->target->position[1];
  ship->waypoint[2] = ship->target->position[2];
  ship->has_waypoint = 1;
  if (dist > (*(float *)&g_anim_distance_threshold)) {
    ship->desired_speed = 500.0f;
    weapons_fire_torpedo((int)ship, 1, 0);
  } else {
    ship->desired_speed = 0.0f;
    if ((((ship->target->flags & 0x8000000) == 0) ? 1 : 0) != 0) {
      weapons_fire_torpedo((int)ship, 1, 0);
      weapons_fire_phasers(ship);
    }
  }
}

/** Pick a new target for a ship (+0x548): the first combat ship (not the ship, not its target) that is visible, within
 *  18000 and accepted by texture_ship_is_cloaked, when the ship has none yet or the candidate is more than 0x28 ahead (+0x44).
 *  Ships without flag 4 (+0x28) take none here.  Failing that, with more than one ship, fall back to the last candidate
 *  (type-2 ships) or the player's ship.  Then tell geoload_select_target the target's id.
 *  @note DOS VA 0x78440 [asm]; fx and geoload call it for the player's ship. */
void anim_select_target(CombatShip *ship)
{
  CombatShip *other;
  CombatShip *fallback;
  int i;
  char type2;

  other = 0;
  fallback = 0;
  type2 = 0;
  if (ship->ship_class == SHIP_ENTERPRISE) {
    type2 = 1;
  }
  for (i = 0; i < g_combat_state->ship_count; i++) {
    other = g_combat_state->ships[i];
    if (other != 0) {
      if (other != ship->target) {
        if (other != ship) {
          if (type2) {
            fallback = other;
          }
          else {
            fallback = g_combat_state->player;
          }
          if (((other->flags & 0x8000000) ? 1 : 0) == 0) {
            if ((((ship->flags & 4) == 0) ? 1 : 0) == 0) {
              if (vec_distance(ship->position, other->position) <= 18000.0f) {
                if (!texture_ship_is_cloaked(other)) {
                  if (ship->target == 0 || other->strength - ship->target->strength > 0x28) {
                    ship->target = other;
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
  if (ship->target == 0 && g_combat_state->ship_count > 1) {
    ship->target = fallback;
  }
  if (ship->target != 0) {
    geoload_select_target(ship->target->slot);
  }
}

/** @brief Enables tactical AI mode and hides space/engineering HUD panels when allowed.
 *  @note [asm] DOS VA 0x785e7, 118 bytes. Mac TrekGame.ppc: 0x120c7c. */
void anim_tactical_ai_enable(void)
{
  if (!g_space_resume_requested) {
    if (g_combat_state != 0) {
      if (g_combat_state->ship_count == 2) {
        if (g_combat_state->ships[1]->ship_class == SHIP_SHUTTLE) {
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
T3DANIM * anim_load(char *file_name)

{
  T3DANIM *self;
  int size;
  
  self = (T3DANIM *)(mem_alloc(0x88,"3DANIM","..\\space\\anim.cpp",0x31));
  if (self == 0x0) {
    mono_print("%s\n","Out of memory.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\anim.cpp",0x34);
    sttng_fatal_error(0,"Out of memory.",config_error_exit_code());
  }
  self->data = (int *)resmgr_load(file_name,(SCRIPT *)&size);
  if (self->data == 0x0) {
    mono_print("%s\n","ERROR! Reading Anim failed.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\anim.cpp",0x3a);
    sttng_fatal_error(0,"ERROR! Reading Anim failed.",config_error_exit_code());
  }
  self->data_end = (uint *)((int)self->data + size);
  self->frame = 0;
  self->next_tick = 0;
  self->frame_delay = 0x1e;
  if (!(anim_parse_frames(self))) {
    mono_print("%s\n","Parsing Anim failed.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\anim.cpp",0x49);
    sttng_fatal_error(0,"Parsing Anim failed.",config_error_exit_code());
  }
  self->packed = 1;
  self->tag = 'SPRT';
  return self;
}

/** @brief Parses a loaded SPRT animation buffer into per-frame pointers and dimensions.
 *  @note [asm] DOS VA 0x78830, 347 bytes. */
bool anim_parse_frames(T3DANIM *self)
{
  uint *cursor;
  uint *reader;
  uint chunk_tag;
  uint chunk_size;
  int frame_count;

  frame_count = 0;
  if (*self->data != 'SPRT') {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Not a valid Anim file.\n", "..\\space\\anim.cpp", 0x6f);
    return 0;
  }
  cursor = (uint *)(self->data + 3);
  while (cursor < self->data_end && chunk_size != 0) {
    reader = cursor;
    chunk_tag = *reader++;
    chunk_size = *reader++;
    switch (chunk_tag) {
    case 'LIST':
      cursor += 4;
      break;
    case 'COMP':
      self->width = *reader++;
      self->height = *reader++;
      self->frames[frame_count] = reader;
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
  self->frame_count = frame_count;
  return 1;
}

/** @brief Loads a resource (passes straight to resmgr_load).
 *  @note DOS VA 0x7898b, 41 bytes. */
int anim_load_resource(int file_name,SCRIPT *out_size)

{
  
  return resmgr_load((char *)file_name,out_size);
}

/** @brief Validates and frees a 3D animation object and its backing file buffer.
 *  @note [asm] DOS VA 0x789b4, 257 bytes. */
bool anim_free(T3DANIM *anim)
{
  if (anim == (T3DANIM *)(int *)0 || anim->tag != 'SPRT') {
    mono_print("%s\n", "Tried to delete a nonexistent Anim!\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\anim.cpp", 0xbf);
    sttng_fatal_error(0, "Tried to delete a nonexistent Anim!\n", config_error_exit_code());
    return 0;
  }
  anim->tag = 0;
  if (anim->data == 0) {
    mono_print("%s\n", "Anim file buffer seems corrupt!\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\anim.cpp", 199);
    sttng_fatal_error(0, "Anim file buffer seems corrupt!\n", config_error_exit_code());
    return 0;
  }
  resmgr_free((ListNode *)anim->data);
  anim->data = 0;
  mem_free((int)anim, "..\\space\\anim.cpp", 0xcf);
  return 1;
}

/** @brief Draws the current frame of a 3D animation at (x, y) and advances its frame counter on schedule.
 *  @note [asm] DOS VA 0x78ab5, 315 bytes. */
bool anim_draw_frame(T3DANIM *anim, int x, int y)
{
  if (anim->tag != 'SPRT' || anim->frame_count < 1) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Bad sprite data!\n", "..\\space\\anim.cpp", 0xdb);
    return 0;
  }
  if (anim->frame < 0 || anim->frame > anim->frame_count) {
    anim->frame = 0;
  }
  if (anim->packed) {
    screen_draw_packed(x, y, anim->width, anim->height, anim->frames[anim->frame]);
  } else {
    screen_draw_image(x, y, anim->frames[anim->frame]);
  }
  screen_mark_dirty(x, y, x + anim->width, y + anim->height);
  if (anim->next_tick + anim->frame_delay < (int)g_game_clock) {
    anim->frame++;
    anim->next_tick = g_game_clock;
  }
  if (anim->frame >= anim->frame_count) {
    anim->frame = 0;
    return 0;
  }
  return 1;
}

/** @brief Resets a 3D animation back to frame 0.
 *  @note [asm] DOS VA 0x78bf0, 27 bytes. */
void anim_reset(T3DANIM *anim)
{
  anim->frame = 0;
}

/** @brief Returns the frame data pointer for a given frame index, or NULL if out of range.
 *  @note [asm] DOS VA 0x78c0b, 63 bytes. */
int anim_get_frame(T3DANIM *anim, int frame_idx)
{
  if (frame_idx < 0 || frame_idx >= anim->frame_count) {
    return 0;
  }
  return (int)(anim->frames - 1)[frame_idx];
}

/** @brief Decompresses all RLE frames of a 3D animation into a flat memory buffer.
 *  @note [asm] DOS VA 0x78c4a, 403 bytes. */
void anim_decompress_frames(T3DANIM *anim, size_t tag)
{
  size_t total_bytes;
  ListNode *buffer;
  ListNode *cursor;
  int frame_idx;

  if (anim->data != 0) {
    if (anim->tag != 'SPRT') {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Animation seems corrupt!\n", "..\\space\\anim.cpp", 0x121);
    } else if (!anim->packed) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Animation is already decompressed.\n", "..\\space\\anim.cpp", 0x127);
    } else {
      total_bytes = (anim->width * anim->height + 0x10) * anim->frame_count + anim->frame_count * 4;
      if (tag != 0) {
        buffer = (ListNode *)mem_alloc(total_bytes, (const char *)tag, "..\\space\\anim.cpp", 0x12e);
      } else {
        buffer = (ListNode *)mem_alloc(total_bytes, "DECOMP", "..\\space\\anim.cpp", 0x130);
      }
      cursor = buffer;
      for (frame_idx = 0; frame_idx < anim->frame_count; frame_idx++) {
        image_unpack(anim->width, anim->height, anim->frames[frame_idx], cursor);
        anim->frames[frame_idx] = (unsigned int *)((char *)cursor + 4);
        cursor = (ListNode *)((char *)cursor + anim->width * anim->height + 0x10);
      }
      mem_free((int)anim->data, "..\\space\\anim.cpp", 0x13b);
      anim->data = (int *)buffer;
      anim->data_end = (unsigned int *)((char *)buffer + total_bytes);
      anim->packed = 0;
    }
  }
}

/** @brief Copies raw pixel data into a decompressed animation frame slot.
 *  @note [asm] DOS VA 0x78ddd, 163 bytes. */
void anim_copy_frame(T3DANIM *anim, void *pixels, int frame_idx)
{
  if (anim->tag != 'SPRT') {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Animation seems corrupt!\n", "..\\space\\anim.cpp", 0x149);
  } else if (!anim->packed) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Animation must be decompressed.\n", "..\\space\\anim.cpp", 0x14f);
  } else if (frame_idx >= 0 && frame_idx < anim->frame_count) {
    memcpy(anim->frames[frame_idx], pixels, anim->width * anim->height);
  }
}


/** @brief Registers all tactical/engineering space HUD button callbacks.
 *  @note [asm] DOS VA 0x78e8c, 728 bytes. */
void anim_register_callbacks(void)
{
  uint idx;

  g_space_env->panels[0].items[29].on_release = (code *)(anim_sliders_full);
  g_space_env->panels[0].items[30].on_release = (code *)(anim_sliders_zero);
  g_space_env->panels[1].items[33].on_release = (code *)(anim_speed_button);
  g_space_env->panels[1].items[34].on_release = (code *)(anim_speed_button);
  g_space_env->panels[1].items[35].on_release = (code *)(anim_speed_button);
  g_space_env->panels[1].items[36].on_release = (code *)(anim_speed_button);
  g_space_env->panels[1].items[37].on_release = (code *)(anim_speed_button);
  g_space_env->panels[1].items[38].on_release = (code *)(anim_speed_button);
  g_space_env->panels[1].items[39].on_release = (code *)(anim_speed_button);
  g_space_env->panels[1].items[40].on_release = (code *)(anim_speed_button);
  g_space_env->panels[1].items[41].on_release = (code *)(anim_speed_button);
  g_space_env->panels[1].items[42].on_release = (code *)(anim_speed_button);
  g_space_env->panels[4].items[37].on_release = (code *)(anim_menu_scroll_up);
  g_space_env->panels[4].items[38].on_release = (code *)(anim_menu_scroll_down);
  g_space_env->panels[4].items[39].on_release = (code *)(anim_engage_menu_item);
  for (idx = 0; idx < 7; idx++) {
    g_space_env->panels[4].items[idx + 0x1e].on_release = (code *)(anim_menu_row_clicked);
  }
  g_space_env->panels[3].items[33].on_release = (code *)(anim_toggle_self_destruct);
  g_space_env->panels[3].items[31].on_release = (code *)(anim_toggle_shields);
  g_space_env->panels[3].items[32].on_release = (code *)(anim_toggle_weapons);
  g_space_env->panels[3].items[35].on_release = (code *)(anim_alert_box_clicked);
  g_space_env->panels[3].items[36].on_release = (code *)(anim_alert_box_clicked);
  g_space_env->panels[3].items[37].on_release = (code *)(anim_alert_box_clicked);
  g_space_env->panels[3].items[38].on_release = (code *)(anim_alert_box_clicked);
  g_space_env->panels[3].items[39].on_release = (code *)(anim_alert_box_clicked);
  for (idx = 0; idx < 6; idx++) {
    g_space_env->panels[idx].items[20].on_release = (code *)(anim_toggle_full_view);
    g_space_env->panels[idx].items[19].on_release = (code *)(anim_next_camera);
    g_space_env->panels[idx].items[18].on_release = (code *)(anim_fire_all);
    g_space_env->panels[idx].items[17].on_release = (code *)(anim_fire_torpedo);
    g_space_env->panels[idx].items[16].on_release = (code *)(anim_fire_phasers);
    g_space_env->panels[idx].items[26].on_release = (code *)(texture_grid_zoom_in);
    g_space_env->panels[idx].items[27].on_release = (code *)(texture_grid_zoom_out);
    g_space_env->panels[idx].items[28].on_release = (code *)(anim_hail_target);
  }
}

/** @brief Sets all six engineering power sliders to 100%.
 *  @note [asm] DOS VA 0x79164, 79 bytes. Mac TrekGame.ppc: 0x13a630. */
void anim_sliders_full(void)
{
  uint idx;
  Gauge *slider;

  for (idx = 0x1f; idx <= 0x24; idx++) {
    slider = (Gauge *)g_space_env->panels[0].items[idx].widget;
    slider->value = 100;
  }
  g_space_redraw = 1;
}

/** @brief Button callback: starts the 20-second self-destruct countdown, or cancels it.
 *  @note DOS VA 0x791b3, 158 bytes. */
void anim_toggle_self_destruct(PanelTextButton *button)

{
  button->time = 0;
  if (g_countdown_deadline != 0) {
    g_countdown_deadline = 0;
    button->pressed = 1;
    g_space_redraw = 1;
    audio_cue_stop_speaker(0x56);
    audio_cue_schedule(0x56,0x246,1);
  }
  else {
    g_countdown_deadline = g_game_clock + 0x16bc;
    button->pressed = 0;
    audio_cue_stop_speaker(0x56);
    audio_cue_schedule(0x55,0x246,1);
  }
  button_press((PanelButton *)button);
  return;
}

/** @brief Sets all six engineering power sliders to 0%.
 *  @note [asm] DOS VA 0x79251, 79 bytes. */
void anim_sliders_zero(void)
{
  uint idx;
  Gauge *slider;

  for (idx = 0x1f; idx <= 0x24; idx++) {
    slider = (Gauge *)g_space_env->panels[0].items[idx].widget;
    slider->value = 0;
  }
  g_space_redraw = 1;
}

/** @brief Toggles the player ship's shields on or off and plays the shield toggle cue.
 *  @note [asm] DOS VA 0x792a0, 99 bytes. */
void anim_toggle_shields(void)
{
  (g_shields_raised == 1) ? (g_shields_raised = 0) : (g_shields_raised = 1);
  if (g_shields_raised) {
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
  PanelTextButton *widget_or_sec;
  SHIPUNIT *ship_eng;

  ship_eng = g_combat_state->player->systems;
  widget_or_sec = (PanelTextButton *)g_space_env->panels[3].items[31].widget;
  if (raise != '\0') {
    widget_or_sec->pressed = 1;
    if (g_space_page == SPACE_PAGE_OVERVIEW && g_ui_mode == 7) {
      panel_button_draw((PanelButton *)widget_or_sec);
    }
    scanner_add_message(2, "Shields raised to 100%");
    first_raise = 0;
    if ((((g_combat_state->player->flags & 0x4000000) == 0) ? 1 : 0) != 0) {
      if (g_engineering_env->delegate_on) {
        first_raise = 1;
        g_combat_state->player->flags |= 0x4000000;
      }
    }
    for (idx = 0; idx < (int)ship_eng->unit_count; idx++) {
      EngineeringUnit *section = &ship_eng->units[idx];
      if (section->type == 7) {
        if (section->damage == 0) {
          section->power_setting = section->max_power;
          section->requested_power = section->max_power;
          section->power_limit = section->max_power;
          if (first_raise) {
            section->power = section->max_power;
          }
          if (section->power_gauge != 0) {
            section->power_gauge->marker = 100;
          }
        }
      }
    }
    sound_cue_queue(0x60, 0);
  } else {
    widget_or_sec->pressed = 0;
    if (g_space_page == SPACE_PAGE_OVERVIEW && g_ui_mode == 7) {
      panel_button_draw((PanelButton *)widget_or_sec);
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
  int unused_a;
  int i;
  int unused_b;
  int unused_c;
  uint flags;
  SHIPUNIT *ship_eng;
  PanelTextButton *widget;

  widget = (PanelTextButton *)g_space_env->panels[3].items[32].widget;
  if (arm != '\0') {
    widget->pressed = 1;
    if (g_space_page == SPACE_PAGE_OVERVIEW && g_ui_mode == 7) {
      panel_button_draw((PanelButton *)widget);
    }
    ship_eng = g_combat_state->player->systems;
    flags = g_combat_state->player->flags;
    if ((((flags & 0x800000) != 0) ? 1 : 0) != 0 ||
        (((flags & 0x1000000) != 0) ? 1 : 0) != 0 ||
        g_combat_state->ship_count <= 1) {
      sound_cue_play(0x6b, 0);
      g_weapons_armed = 0;
      widget->pressed = 0;
      if (g_space_page == SPACE_PAGE_OVERVIEW && g_ui_mode == 7) {
        panel_button_draw((PanelButton *)widget);
      }
    } else {
      for (i = 0; i < (int)ship_eng->unit_count; i++) {
        EngineeringUnit *section = &ship_eng->units[i];
        if (section->type == 1 || section->type == 2) {
          if (section->damage == 0) {
            section->power_setting = section->max_power;
            section->requested_power = section->max_power;
            section->power_limit = section->max_power;
          }
        }
      }
      sound_cue_queue(0x1b, 0);
      if (g_combat_state->target != 0) {
        if (g_combat_state->target->scripts[0] != 0) {
          ai_run_battle_script(g_combat_state->target, 0);
        }
      }
    }
  } else {
    widget->pressed = 0;
    if (g_space_page == SPACE_PAGE_OVERVIEW && g_ui_mode == 7) {
      panel_button_draw((PanelButton *)widget);
    }
  }
}

/** @brief Button callback: fires the player's phasers.
 *  @note DOS VA 0x796c8, 33 bytes. */
void anim_fire_phasers(void)

{
  weapons_fire_phasers(g_combat_state->player);
  return;
}

/** @brief Button callback: fires a photon torpedo.
 *  @note DOS VA 0x796e9, 38 bytes. */
void anim_fire_torpedo(void)

{
  weapons_fire_torpedo((int)g_combat_state->player,0,0);
  return;
}


/** @brief Fires both phaser and photon torpedo callbacks for the active HUD console.
 *  @note [asm] DOS VA 0x7970f, 169 bytes. */
void anim_fire_all(void)
{
  PanelItem *phaser_btn;
  PanelItem *torp_btn;

  phaser_btn = &((Panel *)(int)g_space_env->panels)[g_space_page].items[16];
  torp_btn = &((Panel *)(int)g_space_env->panels)[g_space_page].items[17];
  if (phaser_btn->on_press != 0) {
    (*phaser_btn->on_press)(phaser_btn->widget);
  }
  if (phaser_btn->on_release != 0) {
    (*phaser_btn->on_release)(phaser_btn->widget);
  }
  if (torp_btn->on_press != 0) {
    (*torp_btn->on_press)(torp_btn->widget);
  }
  if (torp_btn->on_release != 0) {
    (*torp_btn->on_release)(torp_btn->widget);
  }
}

/** @brief Handles clicks on the 10 helm impulse speed buttons and updates the speed readout.
 *  @note [asm] DOS VA 0x797b8, 249 bytes. */
void anim_speed_button(PanelTextButton *button)
{
  int *readout;
  uint idx;
  int speed_pct;

  if (!button->pressed) {
    button->time = 0;
    button->pressed = 0;
    button_press((PanelButton *)button);
  }
  for (idx = 0x21; idx <= 0x2a; idx++) {
    if ((PanelTextButton *)g_space_env->panels[1].items[idx].widget == button) {
      speed_pct = (idx - 0x21) * 5;
      break;
    }
  }
  readout = (int *)g_space_env->panels[1].items[30].widget;
  cpputils_fill_rect(*readout, readout[1], readout[2], readout[3], 0);
  crt_sprintf((char *)readout[4], "%-2d", speed_pct);
  g_torpedo_spread = speed_pct * 0x2e;
  label_draw((PanelLabel *)readout);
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
void anim_engage_menu_item(PanelTextButton *button)
{
  PanelTextButton *item_widget;
  MenuHeading *entry;

  if (g_menu_selected == -1) {
    exit_engage_command(0);
  } else if (!button->pressed) {
    exit_engage_command(0);
    sound_cue_play(0xf, 0);
  } else {
    sound_cue_play(0xe, 0);
    item_widget = (PanelTextButton *)g_space_env->panels[4].items[(g_menu_selected + 0x1e)].widget;
    entry = item_widget->menu;
    if (entry != 0) {
      switch (entry->kind) {
      case MENU_ITEM_HEADING:
        if ((unsigned int)entry->open != 0) {
          menu_heading_close(entry);
        } else {
          menu_heading_open(entry);
        }
        break;
      case MENU_ITEM_BUTTON:
        mono_print("Branch %s\n", item_widget->text);
        exit_engage_command(1);
        tactics_do_user_branch(g_combat_state->player->tactics, (int *)entry->item);
        g_combat_state->player->autopilot = 1;
        break;
      }
    } else {
      exit_engage_command(0);
    }
  }
}

/** @brief Scrolls the tactical computer menu selection upward by one row.
 *  @note [asm] DOS VA 0x799fe, 157 bytes. */
void anim_menu_scroll_up(void)
{
  PanelTextButton *widget;
  int idx;

  if (g_menu_scroll > 0) {
    g_menu_scroll = g_menu_scroll - 1;
  } else if (g_menu_selected > 0) {
    g_menu_selected = g_menu_selected - 1;
  } else {
    g_menu_selected = 0;
  }
  for (idx = 0; idx < 7; idx++) {
    widget = (PanelTextButton *)g_space_env->panels[4].items[(idx + 0x1e)].widget;
    widget->pressed = 0;
  }
  widget = (PanelTextButton *)g_space_env->panels[4].items[(g_menu_selected + 0x1e)].widget;
  widget->pressed = 1;
  menu_draw_list();
}

/** @brief Scrolls the tactical computer menu selection downward by one row.
 *  @note [asm] DOS VA 0x79a9b, 184 bytes. */
void anim_menu_scroll_down(void)
{
  PanelTextButton *widget;
  int idx;

  if (g_menu_scroll + 7 < lists_count(g_menu_list)) {
    g_menu_scroll = g_menu_scroll + 1;
  } else if (g_menu_selected < 6) {
    g_menu_selected = g_menu_selected + 1;
  } else if (g_menu_selected == -1) {
    g_menu_selected = 6;
  }
  for (idx = 0; idx < 7; idx++) {
    widget = (PanelTextButton *)g_space_env->panels[4].items[(idx + 0x1e)].widget;
    widget->pressed = 0;
  }
  widget = (PanelTextButton *)g_space_env->panels[4].items[(g_menu_selected + 0x1e)].widget;
  widget->pressed = 1;
  menu_draw_list();
}

/** @brief Highlights the clicked tactical computer menu row and clears all other rows.
 *  @note [asm] DOS VA 0x79b53, 161 bytes. */
void anim_menu_row_clicked(PanelTextButton *clicked_widget)
{
  PanelTextButton *row_widget;
  int idx;
  int selected;

  selected = -1;
  for (idx = 0; idx < 7; idx++) {
    row_widget = (PanelTextButton *)g_space_env->panels[4].items[(idx + 0x1e)].widget;
    if (clicked_widget == row_widget) {
      selected = idx;
      row_widget->pressed = 1;
      panel_button_draw_text(row_widget);
    } else if (row_widget->pressed) {
      row_widget->pressed = 0;
      panel_button_draw_text(row_widget);
    }
  }
  if (selected != -1) {
    exit_engage_command(0);
    g_menu_selected = selected;
  }
}

/** @brief Toggles between full-screen viewscreen mode and tactical console split-screen mode.
 *  @note [asm] DOS VA 0x79bf4, 648 bytes. */
void anim_toggle_full_view(int unused_arg)
{
  int idx;

  if (g_space_env->full_view) {
    g_space_env->full_view = 0;
    g_view_left = 0;
    g_view_top = 0x13;
    g_view_right = 0x280;
    g_view_bottom = 0x128;
    g_view_width = 0x281;
    g_view_height = 0x116;
    g_viewport_pixel_offset = 0x2f80;
    for (idx = 0; (unsigned)idx < 6; idx++) {
      ((SpcEnv *)((Panel *)g_space_env + idx))->panels[0].items[26].visible = 0;
      ((SpcEnv *)((Panel *)g_space_env + idx))->panels[0].items[27].visible = 0;
    }
    help_setup_viewport();
    camera_set_scale(g_space_view_scale);
    viewport_set(0, 0, 1.0f, 1.0f, 0.5f, 0.5f, 0xaab);
  }
  else {
    g_space_env->full_view = 1;
    g_view_left = 0x13f;
    g_view_top = 0x17;
    g_view_right = 0x27f;
    g_view_bottom = 0xf3;
    g_view_width = 0x140;
    g_view_height = 0xdc;
    g_viewport_pixel_offset = 0x3abf;
    cpputils_fill_rect(0, 0, 0x27f, 0x1df, 0);
    help_setup_viewport();
    camera_set_scale(g_space_view_scale);
    viewport_set(0, 0, 1.0f, 1.0f, 0.5f, 0.5f, 0xaab);
    fx_load_space_background("spc00a.pic");
    cpputils_fill_rect(0x7d, 0x12e, 0x1dd, 0x1da, 0);
    screen_mark_dirty(0x7d, 0x12e, 0x1dd, 0x1da);
    for (idx = 0; (unsigned)idx < 6; idx++) {
      ((SpcEnv *)((Panel *)g_space_env + idx))->panels[0].items[26].visible = 1;
      ((SpcEnv *)((Panel *)g_space_env + idx))->panels[0].items[27].visible = 1;
    }
    for (idx = 0; idx < g_combat_state->ship_count; idx++) {
      ((Combat *)(idx * 4 + (char *)g_combat_state))->ships[0]->marker_drawn = 0;  /* ships[idx], in the operand order of the original */
    }
    panel_draw(&g_space_env->panels[(*&g_space_page)]);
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
  if (g_combat_state->target == 0 ||
      g_combat_state->target->destroyed != 0 ||
      (((g_combat_state->target->flags & 0x80) != 0) ? 1 : 0) != 0) {
    sound_cue_play(0x5b, 0);
  } else {
    if (g_hail_conversation.hail_type != -1) {
      if (g_hail_conversation.hail_type == HAIL_ON_VIEWSCREEN ||
          g_hail_conversation.hail_type == HAIL_BRIDGE_LINE ||
          g_hail_conversation.hail_type == HAIL_NOTHING) {
        g_hail_conversation.hail_type = HAIL_ON_VIEWSCREEN;
        mono_print("Hail type had been previously set\n");
        hailed = ai_handle_pending_screen();
      }
    } else if (g_combat_state->target != 0 &&
               g_combat_state->target->object != 0) {
      if (g_combat_state->target->object->entries[ENT_USE] != 0) {
        mono_print("Hail type had been previously set\n");
        int kind = ai_battle_report_number(g_combat_state->target);
        hailed = ai_run_ship_script(g_combat_state->target, kind);
      }
    }
    if (!hailed) {
      sound_cue_play(0x5b, 0);
    }
  }
}

/** @brief Applies the alert level whose box is lit.
 *  @note DOS VA 0x79fb9, 108 bytes. */
void anim_alert_box_clicked(void)
{
  char *name;
  int i;
  int found;
  found = -1;
  for (i = 0; i < 5; i++) {
    name = (char *)g_space_env->panels[3].items[i + 35].widget;
    if (*name != (char)0) {
      found = i;
      break;
    }
  }
  if (found != -1)
    fx_set_alert_level(found);
}
