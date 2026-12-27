/** @file anim.cpp */


#include "fatal.h"
#include "codes.h"
#include "hail.h"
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
#include "lowlevel.h"
#include "mech.h"
#include "menu.h"
#include "resmgr.h"
#include "scanner.h"
#include "space.h"
#include "sttng.h"
#include "texture.h"
#include "trace.h"
#include "units.h"
#include "util.h"
#include "weapons.h"
#include "string_casts.h"
#include "space_env.h"
#include "tactical_controls.h"
#include "math3d.h"
#include "tactics.h"
#include "engineering_env.h"
#include "cues.h"
#include "space_view.h"
#include "angles.h"
#include "tactics.h"
#define ROLL_AWAY 75.0f                  /**< how fast a ship turns its strongest shield to the target, about each axis */
#define SIGHT_RANGE 18000.0f             /**< a ship takes a new target within this distance */
#define MORE_THAN_ANY 9999
#define SHIELDS 8                        /**< the first units of the Enterprise */
#define FRAME_DELAY 30                   /**< clock units between two frames: ten a second */
#define FILE_HEADER_WORDS 3
#define LIST_HEADER_WORDS 4
#define FRAME_HEADER_WORDS 4
#define MOST_FRAMES 24
#define SPREAD_MAXIMUM 0x2d             /**< degrees */
#define SPREAD_UNITS_PER_DEGREE 0x2e    /**< of the renderer's 0x4000 a circle */

/* Rectangles of the screen: left, top, right, bottom. */
#define MIDDLE_PANEL 0x7d, 0x12e, 0x1dd, 0x1da   /**< the panel in the middle of the tactical screen */

/** Space environment record (g_space_env in globals.txt); panel items at +0x94. Used by the screen/window item code here. [asm] (DOS 0x1896a4) */


/** Engineering environment record (freed by mech_engineering_destroy); +0xac is a toggled byte flag here. [asm] (DOS 0x1896a0) */
extern EngEnv *g_engineering_env;  /**< DOS 0x1896a0 */

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */

/** The tactical and engineering screens are to be drawn again. [asm] (DOS 0x210e04) */
extern char g_space_redraw;  /**< DOS 0x210e04 */

/** While set, anim_tactical_battle_on and anim_tactical_battle_off do nothing. [asm] (DOS 0x210d54) */
extern char g_fight_state_held;  /**< DOS 0x210d54 */


/** Space animation selector, 0 = none (passed to anim_set_weapons). [inf] (DOS 0x210d60) */
extern byte g_weapons_armed;  /**< DOS 0x210d60 */

/** Space animation byte (passed to anim_set_shields, saved with the combat state). [inf] (DOS 0x210d61) */
extern byte g_shields_raised;  /**< DOS 0x210d61 */

/** Space combat state flags (bit 0 and bit 1 tested in space_run_combat). [inf] (DOS 0x210df4) */
extern int g_space_flags;  /**< DOS 0x210df4 */

/** Cleared during space initialisation. [inf] (DOS 0x210e08) */
extern int g_space_view_scale;  /**< DOS 0x210e08 */

/** The tactical page on show (SpacePage). [dec] (DOS 0x210e18) */
extern int g_space_page;  /**< DOS 0x210e18 */

/** Block read/written with the save game by space_save_block/bad_file_load (4 bytes). [inf] (DOS 0x210e94) */
extern int g_torpedo_spread;  /**< DOS 0x210e94 */


/** Menu entry list (lists_nth by scroll + index). [inf] (DOS 0x2113d0) */
extern ListNode *g_menu_list;  /**< DOS 0x2113d0 */

/** Scroll offset into g_menu_list. [inf] (DOS 0x2113d4) */
extern int g_menu_scroll;  /**< DOS 0x2113d4 */

/** Selected menu item, 0xffffffff = none. [inf] (DOS 0x1680f0) */
extern int g_menu_selected;  /**< DOS 0x1680f0 */

/** Lower clip bound compared against param+4 in button_press/28e39/28f0f. [inf] (DOS 0x159554) */
extern "C" int g_game_clock;  /**< DOS 0x159554 */


#define ANIM_DISTANCE_THRESHOLD 3500.0f


/** @brief Finds the weakest shield index on a ship (8 shields for player, 2 for enemy).
 *  @note [asm] DOS VA 0x78046, 241 bytes. */
int SHIPUNIT::weakest_shield()
{
  EngineeringUnit *section;
  int idx;
  int min_power;
  int best_idx;

  min_power = MORE_THAN_ANY;
  best_idx = -1;
  if (this == 0) {
    return -1;
  }
  if (this == g_player_systems) {
    for (idx = 0; idx <= SHIELDS - 1; idx++) {
      section = &this->units[idx];
      if (section->power < min_power) {
        min_power = section->power;
        best_idx = idx;
      }
    }
  } else {
    for (idx = 0; idx <= 1; idx++) {
      section = &this->units[idx];
      if (section->power < min_power) {
        min_power = section->power;
        best_idx = idx;
      }
    }
  }
  mono_print("%s is targeting weak shield %s\n", this, this->units[best_idx].name);
  return best_idx;
}

/** @brief Orients an AI ship to present its strongest shield toward its current target.
 *  @note [asm] DOS VA 0x78137, 230 bytes. */
void anim_face_strongest_shield(CombatShip *ship)
{
  CombatShip *target;
  TurnRates *rot_cmd;
  uint shield_diff;

  target = ship->target;
  rot_cmd = &ship->motion.steering.axis;
  if (target != 0 && target->destroyed == 0 &&
      (((target->flags & SHIP_BLOWN_UP) != 0) ? 1 : 0) == 0) {
    shield_diff = ship->systems->strongest_shield();
    shield_diff ^= texture_ship_side_of_point(ship, &target->motion.position);
    if ((shield_diff & 1) != 0) {
      rot_cmd->pitch = ROLL_AWAY;
    } else {
      rot_cmd->pitch = 0.0f;
    }
    if ((shield_diff & 2) != 0) {
      rot_cmd->roll = ROLL_AWAY;
    } else {
      rot_cmd->roll = 0.0f;
    }
    if ((shield_diff & 4) != 0) {
      rot_cmd->yaw = ROLL_AWAY;
    } else {
      rot_cmd->yaw = 0.0f;
    }
  }
}

/** @brief Finds the strongest shield index on a ship (8 shields for player, 2 for enemy).
 *  @note [asm] DOS VA 0x7821d, 256 bytes. */
int SHIPUNIT::strongest_shield()
{
  EngineeringUnit *section;
  int idx;
  int max_power;
  int best_idx;

  max_power = 0;
  best_idx = -1;
  if (this == 0) {
    return -1;
  }
  if (this == g_player_systems) {
    for (idx = 0; idx <= SHIELDS - 1; idx++) {
      section = &this->units[idx];
      if (section->power > max_power) {
        max_power = section->power;
        best_idx = idx;
      }
    }
  } else {
    for (idx = 0; idx <= 1; idx++) {
      section = &this->units[idx];
      if (section->power > max_power) {
        max_power = section->power;
        best_idx = idx;
      }
    }
  }
  if (best_idx == -1) {
    return 0;
  }
  mono_print("%s is projecting strong shield %s\n", this, this->units[best_idx].name);
  return best_idx;
}

/** @brief Executes the AI "sudden impact" attack maneuver toward a ship's target.
 *  @note [asm] DOS VA 0x7831d, 291 bytes. */
void anim_sudden_impact(CombatShip *ship)
{
  float dist;

  mono_print("%s performing sudden impact.\n", ship);
  dist = vec_distance(&ship->motion.position, &ship->target->motion.position);
  ship->waypoint.x = ship->target->motion.position.x;
  ship->waypoint.y = ship->target->motion.position.y;
  ship->waypoint.z = ship->target->motion.position.z;
  ship->has_waypoint = 1;
  if (dist > ANIM_DISTANCE_THRESHOLD) {
    ship->motion.desired_speed = 500.0f;
    weapons_fire_torpedo(ship, 1, 0);
  } else {
    ship->motion.desired_speed = 0.0f;
    if (((ship->target->flags & SHIP_FRIENDLY) == 0) != 0) {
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
          if (((other->flags & SHIP_FRIENDLY) ? 1 : 0) == 0) {
            if ((((ship->flags & SHIP_ATTACKING) == 0) ? 1 : 0) == 0) {
              if (vec_distance(&ship->motion.position, &other->motion.position) <= SIGHT_RANGE) {
                if (!texture_ship_is_cloaked(other)) {
                  if (ship->target == 0 || other->strength - ship->target->strength > MUCH_STRONGER) {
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

/** @brief The ships are fighting: hides the close buttons of the tactical and engineering panels.
 *  @note [asm] DOS VA 0x785e7, 118 bytes. Mac TrekGame.ppc: 0x120c7c. */
void anim_tactical_battle_on(void)
{
  if (!g_fight_state_held) {
    if (g_combat_state != 0) {
      if (g_combat_state->ship_count == 2) {
        if (g_combat_state->ships[1]->ship_class == SHIP_SHUTTLE) {
          return;
        }
      }
    }
    if ((g_space_flags & TACTICAL_LOADED) != 0) {
      space_panels_hide();
    }
    if ((g_space_flags & ENGINEERING_LOADED) != 0) {
      mech_panels_hide();
    }
    if (g_fight_on != 0) {
      g_space_redraw = 1;
    }
    g_fight_on = 1;
  }
}

/** @brief The fight is over or far away: shows the close buttons again.
 *  @note [asm] DOS VA 0x7865d, 80 bytes. Mac TrekGame.ppc: 0x120d48. */
void anim_tactical_battle_off(void)
{
  if (!g_fight_state_held) {
    if ((g_space_flags & TACTICAL_LOADED) != 0) {
      space_panels_show();
    }
    if ((g_space_flags & ENGINEERING_LOADED) != 0) {
      mech_panels_show();
    }
    if (g_fight_on != 0) {
      g_space_redraw = 1;
    }
    g_fight_on = 0;
  }
}

/** @brief Loads and parses an animation (SPRT) file. */
T3DANIM * anim_load(char *file_name)

{
  T3DANIM *self;
  int size;
  
  self = (T3DANIM *)(mem_alloc(sizeof(T3DANIM),"3DANIM","..\\space\\anim.cpp",0x31));
  if (self == 0x0) {
    FATAL_ERROR("Out of memory.", "..\\space\\anim.cpp", 0x34);
  }
  self->data = (int *)resmgr_load(file_name,&size);
  if (self->data == 0x0) {
    FATAL_ERROR("ERROR! Reading Anim failed.", "..\\space\\anim.cpp", 0x3a);
  }
  self->data_end = (uint *)((intptr)self->data + size);
  self->frame = 0;
  self->next_tick = 0;
  self->frame_delay = FRAME_DELAY;
  if (!(self->parse_frames())) {
    FATAL_ERROR("Parsing Anim failed.", "..\\space\\anim.cpp", 0x49);
  }
  self->packed = 1;
  self->tag = 'SPRT';
  return self;
}

/** @brief Parses a loaded SPRT animation buffer into per-frame pointers and dimensions.
 *  @note [asm] DOS VA 0x78830, 347 bytes. */
bool T3DANIM::parse_frames()
{
  uint *cursor;
  uint *reader;
  uint chunk_tag;
  uint chunk_size;
  int frame_count;

  frame_count = 0;
  if (FILE_32(*this->data) != 'SPRT') {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Not a valid Anim file.\n", "..\\space\\anim.cpp", 0x6f);
    return 0;
  }
#if defined(FIX_1995_BUGS)
  chunk_size = 1;   /* the original tests it before the first chunk gives it a value */
#endif
  cursor = (uint *)(this->data + FILE_HEADER_WORDS);
  while (cursor < this->data_end && chunk_size != 0) {
    reader = cursor;
    chunk_tag = FILE_32(*reader++);
    chunk_size = FILE_32(*reader++);
    switch (chunk_tag) {
    case 'LIST':
      cursor += LIST_HEADER_WORDS;
      break;
    case 'COMP':
      this->width = FILE_32(*reader++);
      this->height = FILE_32(*reader++);
      this->frames[frame_count] = reader;
      cursor = (uint *)((char *)cursor + chunk_size);
      ++frame_count;
      break;
    default:
      cursor = (uint *)((char *)cursor + chunk_size);
      break;
    }
  }
  if (frame_count >= MOST_FRAMES) {
    FATAL_ERROR("Too many frames in anim.", "..\\space\\anim.cpp", 0x92);
  }
  this->frame_count = frame_count;
  return 1;
}

/** @brief Loads a resource (passes straight to resmgr_load).
 *  @note DOS VA 0x7898b, 41 bytes. */
void *anim_load_resource(char *file_name,int *out_size)

{
  
  return resmgr_load(file_name,out_size);
}

/** @brief Validates and frees a 3D animation object and its backing file buffer.
 *  @note [asm] DOS VA 0x789b4, 257 bytes. */
bool T3DANIM::free_frames()
{
  if (this == 0 || this->tag != 'SPRT') {
    FATAL_ERROR("Tried to delete a nonexistent Anim!\n", "..\\space\\anim.cpp", 0xbf);
    return 0;
  }
  this->tag = 0;
  if (this->data == 0) {
    FATAL_ERROR("Anim file buffer seems corrupt!\n", "..\\space\\anim.cpp", 199);
    return 0;
  }
  resmgr_free(this->data);
  this->data = 0;
  mem_free(this, "..\\space\\anim.cpp", 0xcf);
  return 1;
}

/** @brief Draws the current frame of a 3D animation at (x, y) and advances its frame counter on schedule.
 *  @note [asm] DOS VA 0x78ab5, 315 bytes. */
bool T3DANIM::draw_frame(int x, int y)
{
  if (this->tag != 'SPRT' || this->frame_count < 1) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Bad sprite data!\n", "..\\space\\anim.cpp", 0xdb);
    return 0;
  }
  if (this->frame < 0 || this->frame > this->frame_count) {
    this->frame = 0;
  }
  if (this->packed) {
    screen_draw_packed(x, y, this->width, this->height, this->frames[this->frame]);
  } else {
    screen_draw_image(x, y, this->frames[this->frame]);
  }
  screen_mark_dirty(x, y, x + this->width, y + this->height);
  if (this->next_tick + this->frame_delay < g_game_clock) {
    this->frame++;
    this->next_tick = g_game_clock;
  }
  if (this->frame >= this->frame_count) {
    this->frame = 0;
    return 0;
  }
  return 1;
}

/** @brief Resets a 3D animation back to frame 0.
 *  @note [asm] DOS VA 0x78bf0, 27 bytes. */
void T3DANIM::reset()
{
  this->frame = 0;
}

/** @brief Returns the frame data pointer for a given frame index, or NULL if out of range.
 *  @note [asm] DOS VA 0x78c0b, 63 bytes. */
void *T3DANIM::get_frame(int frame_idx)
{
  if (frame_idx < 0 || frame_idx >= this->frame_count) {
    return 0;
  }
  return (this->frames - 1)[frame_idx];
}

/** @brief Decompresses all RLE frames of a 3D animation into a flat memory buffer.
 *  @note [asm] DOS VA 0x78c4a, 403 bytes. */
void T3DANIM::decompress_frames(size_t tag)
{
  size_t total_bytes;
  char *buffer;
  char *cursor;
  int frame_idx;

  if (this->data != 0) {
    if (this->tag != 'SPRT') {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Animation seems corrupt!\n", "..\\space\\anim.cpp", 0x121);
    } else if (!this->packed) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Animation is already decompressed.\n", "..\\space\\anim.cpp", 0x127);
    } else {
      total_bytes = (this->width * this->height + 0x10) * this->frame_count + this->frame_count * 4;
      if (tag != 0) {
        buffer = (char *)mem_alloc(total_bytes, (const char *)tag, "..\\space\\anim.cpp", 0x12e);
      } else {
        buffer = (char *)mem_alloc(total_bytes, "DECOMP", "..\\space\\anim.cpp", 0x130);
      }
      cursor = buffer;
      for (frame_idx = 0; frame_idx < this->frame_count; frame_idx++) {
        image_unpack(this->width, this->height, this->frames[frame_idx], cursor);
        this->frames[frame_idx] = (unsigned int *)(cursor + FRAME_HEADER_WORDS);
        cursor = cursor + this->width * this->height + 0x10;
      }
      mem_free(this->data, "..\\space\\anim.cpp", 0x13b);
      this->data = (int *)buffer;
      this->data_end = (unsigned int *)(buffer + total_bytes);
      this->packed = 0;
    }
  }
}

/** @brief Copies raw pixel data into a decompressed animation frame slot.
 *  @note [asm] DOS VA 0x78ddd, 163 bytes. */
void T3DANIM::copy_frame(void *pixels, int frame_idx)
{
  if (this->tag != 'SPRT') {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Animation seems corrupt!\n", "..\\space\\anim.cpp", 0x149);
  } else if (!this->packed) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Animation must be decompressed.\n", "..\\space\\anim.cpp", 0x14f);
  } else if (frame_idx >= 0 && frame_idx < this->frame_count) {
    memcpy(this->frames[frame_idx], pixels, this->width * this->height);
  }
}


/** @brief Registers all tactical/engineering space HUD button callbacks.
 *  @note [asm] DOS VA 0x78e8c, 728 bytes. */
void anim_register_callbacks(void)
{
  uint idx;

  g_space_env->panels[SPACE_PAGE_PHASERS].items[CONTROL_SLIDERS_FULL].on_release = (PanelHandler *)(anim_phasers_full);
  g_space_env->panels[SPACE_PAGE_PHASERS].items[CONTROL_SLIDERS_ZERO].on_release = (PanelHandler *)(anim_phasers_zero);
  /* the ten buttons for the torpedo spread */
  g_space_env->panels[SPACE_PAGE_TORPEDOES].items[FIRST_SPREAD_BUTTON].on_release = (PanelHandler *)(anim_spread_button);
  g_space_env->panels[SPACE_PAGE_TORPEDOES].items[FIRST_SPREAD_BUTTON + 1].on_release = (PanelHandler *)(anim_spread_button);
  g_space_env->panels[SPACE_PAGE_TORPEDOES].items[FIRST_SPREAD_BUTTON + 2].on_release = (PanelHandler *)(anim_spread_button);
  g_space_env->panels[SPACE_PAGE_TORPEDOES].items[FIRST_SPREAD_BUTTON + 3].on_release = (PanelHandler *)(anim_spread_button);
  g_space_env->panels[SPACE_PAGE_TORPEDOES].items[FIRST_SPREAD_BUTTON + 4].on_release = (PanelHandler *)(anim_spread_button);
  g_space_env->panels[SPACE_PAGE_TORPEDOES].items[FIRST_SPREAD_BUTTON + 5].on_release = (PanelHandler *)(anim_spread_button);
  g_space_env->panels[SPACE_PAGE_TORPEDOES].items[FIRST_SPREAD_BUTTON + 6].on_release = (PanelHandler *)(anim_spread_button);
  g_space_env->panels[SPACE_PAGE_TORPEDOES].items[FIRST_SPREAD_BUTTON + 7].on_release = (PanelHandler *)(anim_spread_button);
  g_space_env->panels[SPACE_PAGE_TORPEDOES].items[FIRST_SPREAD_BUTTON + 8].on_release = (PanelHandler *)(anim_spread_button);
  g_space_env->panels[SPACE_PAGE_TORPEDOES].items[FIRST_SPREAD_BUTTON + 9].on_release = (PanelHandler *)(anim_spread_button);
  g_space_env->panels[SPACE_PAGE_TACTICS].items[CONTROL_MENU_UP].on_release = (PanelHandler *)(anim_menu_scroll_up);
  g_space_env->panels[SPACE_PAGE_TACTICS].items[CONTROL_MENU_DOWN].on_release = (PanelHandler *)(anim_menu_scroll_down);
  g_space_env->panels[SPACE_PAGE_TACTICS].items[CONTROL_MENU_ENGAGE].on_release = (PanelHandler *)(anim_engage_menu_item);
  for (idx = 0; idx < MENU_ROWS; idx++) {
    g_space_env->panels[SPACE_PAGE_TACTICS].items[idx + FIRST_MENU_ROW].on_release = (PanelHandler *)(anim_menu_row_clicked);
  }
  g_space_env->panels[SPACE_PAGE_OVERVIEW].items[CONTROL_SELF_DESTRUCT].on_release = (PanelHandler *)(anim_toggle_self_destruct);
  g_space_env->panels[SPACE_PAGE_OVERVIEW].items[CONTROL_SHIELDS].on_release = (PanelHandler *)(anim_toggle_shields);
  g_space_env->panels[SPACE_PAGE_OVERVIEW].items[CONTROL_WEAPONS].on_release = (PanelHandler *)(anim_toggle_weapons);
  g_space_env->panels[SPACE_PAGE_OVERVIEW].items[FIRST_ALERT_BOX].on_release = (PanelHandler *)(anim_alert_box_clicked);
  g_space_env->panels[SPACE_PAGE_OVERVIEW].items[FIRST_ALERT_BOX + ALERT_LEVEL_1].on_release = (PanelHandler *)(anim_alert_box_clicked);
  g_space_env->panels[SPACE_PAGE_OVERVIEW].items[FIRST_ALERT_BOX + ALERT_LEVEL_2].on_release = (PanelHandler *)(anim_alert_box_clicked);
  g_space_env->panels[SPACE_PAGE_OVERVIEW].items[FIRST_ALERT_BOX + ALERT_LEVEL_3].on_release = (PanelHandler *)(anim_alert_box_clicked);
  g_space_env->panels[SPACE_PAGE_OVERVIEW].items[FIRST_ALERT_BOX + ALERT_SHIELDS_UP].on_release = (PanelHandler *)(anim_alert_box_clicked);
  for (idx = 0; idx < TACTICAL_PANELS; idx++) {
    g_space_env->panels[idx].items[CONTROL_FULL_VIEW].on_release = (PanelHandler *)(anim_toggle_full_view);
    g_space_env->panels[idx].items[CONTROL_NEXT_CAMERA].on_release = (PanelHandler *)(anim_next_camera);
    g_space_env->panels[idx].items[CONTROL_FIRE_ALL].on_release = (PanelHandler *)(anim_fire_all);
    g_space_env->panels[idx].items[CONTROL_FIRE_TORPEDO].on_release = (PanelHandler *)(anim_fire_torpedo);
    g_space_env->panels[idx].items[CONTROL_FIRE_PHASERS].on_release = (PanelHandler *)(anim_fire_phasers);
    g_space_env->panels[idx].items[CONTROL_GRID_ZOOM_IN].on_release = (PanelHandler *)(texture_grid_zoom_in);
    g_space_env->panels[idx].items[CONTROL_GRID_ZOOM_OUT].on_release = (PanelHandler *)(texture_grid_zoom_out);
    g_space_env->panels[idx].items[CONTROL_ANSWER_HAIL].on_release = (PanelHandler *)(anim_hail_target);
  }
}

/** @brief Sets the six phaser sliders to 100%.
 *  @note [asm] DOS VA 0x79164, 79 bytes. Mac TrekGame.ppc: 0x13a630. */
void anim_phasers_full(void)
{
  uint idx;
  Gauge *slider;

  for (idx = FIRST_PHASER_SLIDER; idx <= LAST_PHASER_SLIDER; idx++) {
    slider = g_space_env->panels[SPACE_PAGE_PHASERS].items[idx].gauge;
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
    audio_cue_stop_speaker(CUE_SELF_DESTRUCT_CANCELLED);
    audio_cue_schedule(CUE_SELF_DESTRUCT_CANCELLED,SECONDS(2),1);
  }
  else {
    g_countdown_deadline = g_game_clock + SECONDS(20);
    button->pressed = 0;
    audio_cue_stop_speaker(CUE_SELF_DESTRUCT_CANCELLED);
    audio_cue_schedule(CUE_SELF_DESTRUCT_STARTED,SECONDS(2),1);
  }
  button_press((PanelButton *)button);
  return;
}

/** @brief Sets the six phaser sliders to 0%.
 *  @note [asm] DOS VA 0x79251, 79 bytes. */
void anim_phasers_zero(void)
{
  uint idx;
  Gauge *slider;

  for (idx = FIRST_PHASER_SLIDER; idx <= LAST_PHASER_SLIDER; idx++) {
    slider = g_space_env->panels[SPACE_PAGE_PHASERS].items[idx].gauge;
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
    sound_cue_play(CUE_RAISING_SHIELDS, 0);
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
  widget_or_sec = g_space_env->panels[SPACE_PAGE_OVERVIEW].items[CONTROL_SHIELDS].text_button;
  if (raise != '\0') {
    widget_or_sec->pressed = 1;
    if (g_space_page == SPACE_PAGE_OVERVIEW && g_ui_mode == SCREEN_TACTICAL) {
      panel_button_draw((PanelButton *)widget_or_sec);
    }
    scanner_add_message(2, "Shields raised to 100%");
    first_raise = 0;
    if (((g_combat_state->player->flags & SHIP_SHIELDS_DELEGATED) == 0) != 0) {
      if (g_engineering_env->delegate_on) {
        first_raise = 1;
        g_combat_state->player->flags |= SHIP_SHIELDS_DELEGATED;
      }
    }
    for (idx = 0; idx < (int)ship_eng->unit_count; idx++) {
      EngineeringUnit *section = &ship_eng->units[idx];
      if (section->type == UNIT_SHIELD) {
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
    sound_cue_queue(CUE_SOUND_SHIELDS_UP, 0);
  } else {
    widget_or_sec->pressed = 0;
    if (g_space_page == SPACE_PAGE_OVERVIEW && g_ui_mode == SCREEN_TACTICAL) {
      panel_button_draw((PanelButton *)widget_or_sec);
    }
    sound_cue_play(CUE_SOUND_SHIELDS_DOWN, 0);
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

  widget = g_space_env->panels[SPACE_PAGE_OVERVIEW].items[CONTROL_WEAPONS].text_button;
  if (arm != '\0') {
    widget->pressed = 1;
    if (g_space_page == SPACE_PAGE_OVERVIEW && g_ui_mode == SCREEN_TACTICAL) {
      panel_button_draw((PanelButton *)widget);
    }
    ship_eng = g_combat_state->player->systems;
    flags = g_combat_state->player->flags;
    if (((flags & SHIP_SENSORS_DEAD) != 0) != 0 ||
        ((flags & SHIP_SENSORS_WEAK) != 0) != 0 ||
        g_combat_state->ship_count <= 1) {
      sound_cue_play(CUE_SOUND_BREACH, 0);
      g_weapons_armed = 0;
      widget->pressed = 0;
      if (g_space_page == SPACE_PAGE_OVERVIEW && g_ui_mode == SCREEN_TACTICAL) {
        panel_button_draw((PanelButton *)widget);
      }
    } else {
      for (i = 0; i < (int)ship_eng->unit_count; i++) {
        EngineeringUnit *section = &ship_eng->units[i];
        if (section->type == UNIT_PHASER || section->type == UNIT_TORPEDO) {
          if (section->damage == 0) {
            section->power_setting = section->max_power;
            section->requested_power = section->max_power;
            section->power_limit = section->max_power;
          }
        }
      }
      sound_cue_queue(CUE_LOCKING_WEAPONS, 0);
      if (g_combat_state->target != 0) {
        if (g_combat_state->target->scripts[BATTLE_WEAPONS_LOCKED] != 0) {
          ai_run_battle_script(g_combat_state->target, BATTLE_WEAPONS_LOCKED);
        }
      }
    }
  } else {
    widget->pressed = 0;
    if (g_space_page == SPACE_PAGE_OVERVIEW && g_ui_mode == SCREEN_TACTICAL) {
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
  weapons_fire_torpedo(g_combat_state->player,0,0);
  return;
}


/** @brief Fires both phaser and photon torpedo callbacks for the active HUD console.
 *  @note [asm] DOS VA 0x7970f, 169 bytes. */
void anim_fire_all(void)
{
  PanelItem *phaser_btn;
  PanelItem *torp_btn;

  phaser_btn = &((Panel *)(intptr)g_space_env->panels)[g_space_page].items[CONTROL_FIRE_PHASERS];
  torp_btn = &((Panel *)(intptr)g_space_env->panels)[g_space_page].items[CONTROL_FIRE_TORPEDO];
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

/** @brief One of the ten buttons for the torpedo spread: shows it and sets it.
 *  @note [asm] DOS VA 0x797b8, 249 bytes. */
void anim_spread_button(PanelTextButton *button)
{
  PanelLabel *readout;
  uint idx;
  int speed_pct;

  if (!button->pressed) {
    button->time = 0;
    button->pressed = 0;
    button_press((PanelButton *)button);
  }
  for (idx = FIRST_SPREAD_BUTTON; idx <= LAST_SPREAD_BUTTON; idx++) {
    if (g_space_env->panels[SPACE_PAGE_TORPEDOES].items[idx].widget == button) {
      speed_pct = (idx - FIRST_SPREAD_BUTTON) * SPREAD_DEGREES;
      break;
    }
  }
  readout = g_space_env->panels[SPACE_PAGE_TORPEDOES].items[CONTROL_SPREAD_TEXT].label;
  cpputils_fill_rect(readout->left, readout->top, readout->right, readout->bottom, 0);
  sprintf(readout->text, "%-2d", speed_pct);
  g_torpedo_spread = speed_pct * SPREAD_UNITS_PER_DEGREE;
  label_draw(readout);
  if (speed_pct == 0) {
    sound_cue_play(CUE_SPREAD_MINIMUM, 0);
  }
  if (speed_pct == SPREAD_MAXIMUM) {
    sound_cue_play(CUE_SPREAD_MAXIMUM, 0);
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
    sound_cue_play(CUE_DISENGAGE_MANEUVER, 0);
  } else {
    sound_cue_play(CUE_ENGAGE_MANEUVER, 0);
    item_widget = g_space_env->panels[SPACE_PAGE_TACTICS].items[(g_menu_selected + FIRST_MENU_ROW)].text_button;
    entry = item_widget->menu;
    if (entry != 0) {
      switch (entry->kind) {
      case MENU_ITEM_HEADING:
        if (entry->open != 0) {
          menu_heading_close(entry);
        } else {
          menu_heading_open(entry);
        }
        break;
      case MENU_ITEM_BUTTON:
        mono_print("Branch %s\n", item_widget->text);
        exit_engage_command(1);
        g_combat_state->player->tactics->do_user_branch((int *)entry->item);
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
  for (idx = 0; idx < MENU_ROWS; idx++) {
    widget = g_space_env->panels[SPACE_PAGE_TACTICS].items[(idx + FIRST_MENU_ROW)].text_button;
    widget->pressed = 0;
  }
  widget = g_space_env->panels[SPACE_PAGE_TACTICS].items[(g_menu_selected + FIRST_MENU_ROW)].text_button;
  widget->pressed = 1;
  menu_draw_list();
}

/** @brief Scrolls the tactical computer menu selection downward by one row.
 *  @note [asm] DOS VA 0x79a9b, 184 bytes. */
void anim_menu_scroll_down(void)
{
  PanelTextButton *widget;
  int idx;

  if (g_menu_scroll + MENU_ROWS < lists_count(g_menu_list)) {
    g_menu_scroll = g_menu_scroll + 1;
  } else if (g_menu_selected < MENU_ROWS - 1) {
    g_menu_selected = g_menu_selected + 1;
  } else if (g_menu_selected == -1) {
    g_menu_selected = MENU_ROWS - 1;
  }
  for (idx = 0; idx < MENU_ROWS; idx++) {
    widget = g_space_env->panels[SPACE_PAGE_TACTICS].items[(idx + FIRST_MENU_ROW)].text_button;
    widget->pressed = 0;
  }
  widget = g_space_env->panels[SPACE_PAGE_TACTICS].items[(g_menu_selected + FIRST_MENU_ROW)].text_button;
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
  for (idx = 0; idx < MENU_ROWS; idx++) {
    row_widget = g_space_env->panels[SPACE_PAGE_TACTICS].items[(idx + FIRST_MENU_ROW)].text_button;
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
    SPACE_VIEW_FULL();
    for (idx = 0; (unsigned)idx < TACTICAL_PANELS; idx++) {
      ((SpcEnv *)((Panel *)g_space_env + idx))->panels[0].items[CONTROL_GRID_ZOOM_IN].visible = 0;
      ((SpcEnv *)((Panel *)g_space_env + idx))->panels[0].items[CONTROL_GRID_ZOOM_OUT].visible = 0;
    }
    help_setup_viewport();
    camera_set_scale(g_space_view_scale);
    viewport_set(0, 0, 1.0f, 1.0f, 0.5f, 0.5f, FIELD_OF_VIEW);
  }
  else {
    g_space_env->full_view = 1;
    SPACE_VIEW_SIDE();
    cpputils_fill_rect(WHOLE_SCREEN, 0);
    help_setup_viewport();
    camera_set_scale(g_space_view_scale);
    viewport_set(0, 0, 1.0f, 1.0f, 0.5f, 0.5f, FIELD_OF_VIEW);
    fx_load_space_background("spc00a.pic");
    cpputils_fill_rect(MIDDLE_PANEL, 0);
    screen_mark_dirty(MIDDLE_PANEL);
    for (idx = 0; (unsigned)idx < TACTICAL_PANELS; idx++) {
      ((SpcEnv *)((Panel *)g_space_env + idx))->panels[0].items[CONTROL_GRID_ZOOM_IN].visible = 1;
      ((SpcEnv *)((Panel *)g_space_env + idx))->panels[0].items[CONTROL_GRID_ZOOM_OUT].visible = 1;
    }
    for (idx = 0; idx < g_combat_state->ship_count; idx++) {
      ((Combat *)(idx * sizeof(CombatShip *) + (char *)g_combat_state))->ships[0]->marker_drawn = 0;  /* ships[idx], in the operand order of the original */
    }
    panel_draw(&g_space_env->panels[g_space_page]);
    screen_mark_dirty(WHOLE_SCREEN);
  }
  g_space_redraw = 1;
}

/** @brief Initiates a hail to the currently targeted ship in space combat.
 *  @note [asm] DOS VA 0x79e7c, 317 bytes. */
void anim_hail_target(void)
{
  signed char hailed;

  hailed = 0;
  if (g_combat_state->target == 0 ||
      g_combat_state->target->destroyed != 0 ||
      ((g_combat_state->target->flags & SHIP_BLOWN_UP) != 0) != 0) {
    sound_cue_play(CUE_NO_RESPONSE, 0);
  } else {
    if (g_pending_hail.type != -1) {
      if (g_pending_hail.type == HAIL_ON_VIEWSCREEN ||
          g_pending_hail.type == HAIL_BRIDGE_LINE ||
          g_pending_hail.type == HAIL_NOTHING) {
        g_pending_hail.type = HAIL_ON_VIEWSCREEN;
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
      sound_cue_play(CUE_NO_RESPONSE, 0);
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
  for (i = 0; i < ALERT_LEVELS; i++) {
    name = (char *)g_space_env->panels[SPACE_PAGE_OVERVIEW].items[i + FIRST_ALERT_BOX].widget;
    if (*name != (char)0) {
      found = i;
      break;
    }
  }
  if (found != -1)
    fx_set_alert_level(found);
}
