/** @file fx.cpp */


#include "fatal.h"
#include "codes.h"
#include "clock.h"
#include "hail.h"
#include "space.h"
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
#include "fractal.h"
#include "fvfaudio.h"
#include "fx.h"
#include "geoload.h"
#include "gl.h"
#include "lib3d_api.h"
#include "lowlevel.h"
#include "math3d.h"
#include "menu.h"
#include "resmgr.h"
#include "result.h"
#include "scanner.h"
#include "shiploop.h"
#include "sounds.h"
#include "sttng.h"
#include "sttng3d.h"
#include "texture.h"
#include "trace.h"
#include "units.h"
#include "util.h"
#include "weapons.h"
#include "string_casts.h"
#include "space_env.h"
#include "tactical_controls.h"
#include "results.h"
#include "cues.h"
#include "combat_art.h"
#include "palette.h"
#define DAMAGE_COLOURS_AT 30             /**< where the colours start in a damage file */
enum DetonationCall { CALL_AT_7_SECONDS = 7, CALL_AT_5_SECONDS = 5, CALL_AT_3_SECONDS = 3, CALL_AT_1_SECOND = 1 };
#define DEBRIS_SPIN 2688                 /**< range of the spin of a piece of wreck, */
#define DEBRIS_SPIN_BACK 1380            /**< which can go either way */
#define DEBRIS_SPEED 500                 /**< range of the speed added to the ship's own */
#define DEBRIS_SEEN_TO 375000            /**< distance to which the pieces are drawn */
#define CLOAK_STEP 0x444                /**< change of the cloak level at a time: 15 steps */
#define STARDATE_DIGITS 8               /**< digits of the counter */
#define EXPLOSION_ANIMS 4               /**< boom sprites */
#define WRECK_PIECES 6                  /**< what a ship breaks into */
/* The mother ship opens in six steps.  Its model has a set of nine parts for each step, of which one set is drawn. */
#define MORPH_STEPS 6
#define MORPH_PARTS 9
#define MORPH_FIRST_PART 0xc
#define MORPH_LAST_PART 0x4a
struct Model;
struct Object3D;
extern char debris_board_name[];
extern char g_explosion_sound_name[];
extern "C" void *g_frame_buffer;  /**< DOS 0x10534c */
extern char *g_text_boom_spr[];  /**< DOS 0x165874 */
extern SpcEnv *g_space_env;  /**< DOS 0x1896a4 */

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */

/** Linked list of loaded tactics scripts (tactics_load pushes onto it). [dec] (DOS 0x210d98) */
extern ListNode *g_tactics_scripts;  /**< DOS 0x210d98 */

/** The tactical and engineering screens are to be drawn again. [asm] (DOS 0x210e04) */
extern char g_space_redraw;  /**< DOS 0x210e04 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern int g_reactor_warning_active;  /**< DOS 0x210df8 */

/** Space effect mode passed to fx_set_alert_level; 4 = none. [inf] (DOS 0x210d5c) */
extern int g_alert_level;  /**< DOS 0x210d5c */

/** Space animation byte (passed to anim_set_shields, saved with the combat state). [inf] (DOS 0x210d61) */
extern byte g_shields_raised;  /**< DOS 0x210d61 */

/** The tactical page on show (SpacePage). [dec] (DOS 0x210e18) */
extern int g_space_page;  /**< DOS 0x210e18 */

/** Cleared during space initialisation. [inf] (DOS 0x210d58) */
extern byte g_shields_raised_full;  /**< DOS 0x210d58 */

/** Table of loaded effect resources (freed by fx_set_alert_level/7a2cc/7a497). [inf] (DOS 0x210d64) */
extern int *g_alert_level_powers[];  /**< DOS 0x210d64 */

/** Linked list of active effects, walked and freed by fx_free_ship_explosions. [inf] (DOS 0x210d88) */
extern ListNode *g_ship_explosions;  /**< DOS 0x210d88 */

/** Second linked list of effects freed by fx_free_tactics. [inf] (DOS 0x210dac) */
extern ListNode *g_tactic_buttons;  /**< DOS 0x210dac */

/** Table of animated explosion textures (T3DANIM*), picked at random for ship destruction. [inf] (DOS 0x210d78) */
extern T3DANIM *g_explosion_anim_table[];  /**< DOS 0x210d78 */

/** Non-zero while ship explosions need updating. [inf] (DOS 0x167f90) */
extern char g_ship_explosion_active;  /**< DOS 0x167f90 */

#define FX_SCALE_DIVISOR 291.3

#define FX_THRESHOLD 10.0

#define DESTRUCT_BAND1_MAX_SECONDS 16.0f

#define DESTRUCT_BAND1_MIN_SECONDS 14.0f

#define DESTRUCT_BAND2_MAX_SECONDS 11.0f

#define DESTRUCT_BAND2_MIN_SECONDS 10.0f

#define DESTRUCT_BAND3_MAX_SECONDS 6.0f

#define DESTRUCT_BAND3_MIN_SECONDS 4.0f


/** @brief Frees the five alert level tables (level0.dat to level4.dat).
 *  @note DOS VA 0x7a497, 93 bytes. */
void fx_free_alert_levels(void)

{
  int level;
  
  for (level = 0; level < ALERT_LEVELS; level++) {
    if (g_alert_level_powers[level] != 0) {
      resmgr_free(g_alert_level_powers[level]);
    }
    g_alert_level_powers[level] = 0;
  }
  return;
}

enum {
  FX_TICKS_PER_SECOND      = SECONDS(1), /**< game clock rate: 291 ticks/sec */
  FX_COUNTDOWN_WINDOW      = 0x24,  /**< announce only in first 36 ticks of each second */
  FX_SHIP_FLAG_DESTROYED   = 0x08
};
/** @brief Updates a ship's self-destruct / detonation timer: destroys the ship once
 *  @c ship+0x7a8 passes @c g_game_clock, or posts scanner warnings at 7, 5, 3, and 1 seconds.
 *  @param ship  pointer to the combat ship record (detonation tick at +0x7a8, flags at +0x2a,
 *               scanner label handle at +0x1c).
 *  @note [asm] DOS VA 0x7ca4d, 284 bytes. */
void fx_detonation_countdown(CombatShip *ship)

{
  int ticks_remaining;
  int ship_label;

  if (ship->explode_tick < g_game_clock) {
    BYTE_OF(ship->flags, 2) |= FX_SHIP_FLAG_DESTROYED;
    fx_ship_destroyed(ship);
    return;
  }
  ticks_remaining = ship->explode_tick - g_game_clock;
  if (ticks_remaining % FX_TICKS_PER_SECOND > FX_COUNTDOWN_WINDOW) {
    return;
  }
  ship_label = ship->slot;
  ticks_remaining = ticks_remaining / FX_TICKS_PER_SECOND;
  switch (ticks_remaining) {
  case CALL_AT_7_SECONDS:
    scanner_add_message(ship_label, "7 seconds until detonation");
    break;
  case CALL_AT_5_SECONDS:
    scanner_add_message(ship_label, "5 seconds until detonation");
    break;
  case CALL_AT_3_SECONDS:
    scanner_add_message(ship_label, "3 seconds until detonation");
    break;
  case CALL_AT_1_SECOND:
    scanner_add_message(ship_label, "1 seconds until detonation");
    break;
  default:
    break;
  }
}

extern const char *ship_debris_prefixes[]; /* DOS 0x165840 */
/** Six moving debris fragments and their timers, models, and owner. */
struct ShipExplosion {
  Object3D parts[6];
  ShipBillboard *billboards[6];
  Vec3f positions[6];
  Vec3f velocities[6];
  Angles rotations[6];
  Angles spin[6];
  unsigned int fade_count;
  int fade_tick;
  int expire_tick;
  CombatShip *ship;
};

/** Linked-list entry for an active ship explosion. */


/** Debris setup, scripted destruction, and shield damage for one destroyed ship. */


typedef char CheckShipExplosionSize[DOS_SIZE(ShipExplosion, 0x430) ? 1 : -1];

/** @brief Frees all running ship explosions.
 *  @note DOS VA 0x7c45d, 247 bytes. */
void fx_free_ship_explosions(void)

{
  ShipExplosion *explosion;
  ListNode *node;
  int part;
  
  for (node = g_ship_explosions; node != 0x0;
      node = node->next) {
    explosion = (ShipExplosion *)node->data;
    for (part = 0; part < WRECK_PIECES; part++) {
      geoload_free_billboard(explosion->billboards[part],0);
      explosion->billboards[part] = 0;
      explosion->parts[part].lods->model->materials = 0;
      model_release(explosion->parts[part].lods->model);
      mem_free(explosion->parts[part].lods,"..\\space\\fx.cpp",0x411);
    }
    mem_free(explosion,"..\\space\\fx.cpp",0x414);
  }
  lists_free(g_ship_explosions, 0);
  g_ship_explosions = 0x0;
  return;
}

/** @brief Runs fx_apply_damage_texture on every part of a ship's model.
 *  @note DOS VA 0x7cddc, 86 bytes. */
void fx_break_off_all_parts(CombatShip *ship)

{
  int part;
  int part_count;
  
  if (ship->damage_effects != 0) {
    part_count = ship->damage_effects->count;
    for (part = 0; part < part_count; part++) {
      fx_apply_damage_texture(ship,part);
    }
  }
  return;
}

/** @brief Frees every ship's tactics and the script lists.
 *  @note DOS VA 0x7ce40, 228 bytes. */
void fx_free_tactics(void)

{
  uint i;
  
  for (i = 0; i < g_combat_state->ship_count; i++) {
    if (g_combat_state->ships[i] != 0) {
      if (g_combat_state->ships[i]->tactics != 0) {
        g_combat_state->ships[i]->tactics->release() ;
      }
      g_combat_state->ships[i]->tactics = 0;
    }
  }
  exit_reset();
  if (g_tactic_buttons != 0) {
    lists_free(g_tactic_buttons, 0);
  }
  if (g_tactics_scripts != 0) {
    lists_free(g_tactics_scripts, 0);
  }
  g_tactics_scripts = 0x0;
  g_tactic_buttons = 0x0;
  return;
}

/** Gives every unit the power that LEVELn.DAT lists for an alert level; reads the file the first time. */
#define TAKE_ALERT_POWERS(level) \
  if (g_alert_level_powers[level] != 0) { \
    powers = g_alert_level_powers[level]; \
  } \
  else { \
    itoa(level,digits,10); \
    strcpy(file_name,"level"); \
    strcat(file_name,digits); \
    strcat(file_name,".dat"); \
    g_alert_level_powers[level] = (int *)resmgr_load(file_name,resource_size_unused()); \
    if (g_alert_level_powers[level] == 0) { \
      return; \
    } \
    powers = g_alert_level_powers[level]; \
  } \
  for (i = 0; i < (int)g_player_systems->unit_count; i++) { \
    unit = &g_player_systems->units[i]; \
    unit->requested_power = FILE_32(powers[i]); \
    unit->power_limit = FILE_32(powers[i]); \
  }

/** @brief Changes to an alert level: loads its unit powers, plays its cue, raises shields for level 4 and lights its box. */
void fx_set_alert_level(int level)

{
  PanelButton *shield_button;
  byte *light;
  int i;
  char file_name [16];
  int *powers;
  EngineeringUnit *unit;
  char digits [4];
  
  if (level >= 0 && level <= ALERT_SHIELDS_UP) {
    if (g_player_systems != 0) {
      if (level != g_alert_level) {
      TAKE_ALERT_POWERS(level);
      switch(level) {
      case ALERT_LEVEL_0:
        sound_cue_play(CUE_GREEN_ALERT,0);
        break;
      case ALERT_LEVEL_1:
        sound_cue_play(CUE_ALERT_LEVEL_2,0);
        break;
      case ALERT_LEVEL_2:
        sound_cue_play(CUE_YELLOW_ALERT,0);
        break;
      case ALERT_LEVEL_3:
        sound_cue_play(CUE_ALERT_LEVEL_4,0);
        break;
      case ALERT_SHIELDS_UP:
        fx_raise_shields_full();
        sound_cue_play(CUE_GO_TO_RED_ALERT,0);
        break;
      }
      if (level < ALERT_SHIELDS_UP) {
        g_shields_raised = 0;
        if (g_space_env->open == 0) {
          shield_button = g_space_env->panels[SPACE_PAGE_OVERVIEW].items[CONTROL_SHIELDS].button;
          shield_button->pressed = 0;
          if ((g_space_page == SPACE_PAGE_OVERVIEW) && (g_ui_mode == SCREEN_TACTICAL)) {
            panel_button_draw(shield_button);
          }
              }
      }
    }
    if (g_space_env->open == 0) {
      for (i = 0; i < ALERT_LEVELS; i++) {
        light = (unsigned char *)g_space_env->panels[SPACE_PAGE_OVERVIEW].items[(i + FIRST_ALERT_BOX)].widget;
        *light = 0;
      }
      light = (unsigned char *)g_space_env->panels[SPACE_PAGE_OVERVIEW].items[(level + FIRST_ALERT_BOX)].widget;
      *light = 1;
      if ((g_space_page == SPACE_PAGE_OVERVIEW) && (g_ui_mode == SCREEN_TACTICAL)) {
        color_box_draw((PanelCheckbox *)light);
      }
    }
    g_alert_level = level;
    }
  }
  return;
}


/** @brief Same as fx_set_alert_level without the voice cue. */
void fx_set_alert_level_quiet(int level)

{
  byte *light;
  int i;
  char file_name [16];
  int *powers;
  EngineeringUnit *unit;
  char digits [4];
  
  if (level >= 0 && level <= ALERT_SHIELDS_UP) {
    TAKE_ALERT_POWERS(level);
    if ((level == ALERT_SHIELDS_UP) && (!g_shields_raised)) {
      fx_raise_shields_full();
    }
    if (g_space_env->open == 0) {
      for (i = 0; i < ALERT_LEVELS; i++) {
        light = (unsigned char *)g_space_env->panels[SPACE_PAGE_OVERVIEW].items[(i + FIRST_ALERT_BOX)].widget;
        *light = 0;
      }
      light = (unsigned char *)g_space_env->panels[SPACE_PAGE_OVERVIEW].items[(level + FIRST_ALERT_BOX)].widget;
      *light = 1;
      if ((g_space_page == SPACE_PAGE_OVERVIEW) && (g_ui_mode == SCREEN_TACTICAL)) {
        color_box_draw((PanelCheckbox *)light);
      }
    }
    g_alert_level = level;
  }
  return;
}

/** @brief Loads the space background palette and copies the pixels into the rendering buffer.
 *  @note DOS VA 0x7a4f4, 108 bytes. */
void fx_load_space_background(const char *picture_name)
{
  ListNode *picture;
  
  picture = (ListNode *)resmgr_load(picture_name,resource_size_unused());
  cpputils_set_palette(picture,PALETTE_COLORS / 2,0,(signed char)fractal_no_fade());
  memcpy(g_frame_buffer,(char *)picture + PALETTE_BYTES,FRAME_BYTES);
  resmgr_free(picture);
  return;
}

/** @brief Raises player ship shields to 100%, updates engineering shield units, and plays shield-up cues.
 *  @note [asm] DOS VA 0x7a560, 371 bytes. */
void fx_raise_shields_full(void)
{
  SHIPUNIT *ship;
  PanelButton *btn;
  EngineeringUnit *unit;
  int idx;

  ship = g_player_systems;
  if (g_space_env != 0 && g_space_env->open == 0) {
    btn = g_space_env->panels[SPACE_PAGE_OVERVIEW].items[CONTROL_SHIELDS].button;
    btn->pressed = 1;
    if (g_space_page == SPACE_PAGE_OVERVIEW && g_ui_mode == SCREEN_TACTICAL) {
      panel_button_draw(btn);
    }
    if (g_ui_mode == SCREEN_TACTICAL) {
      scanner_add_message(2, "Shields raised to 100%");
    }
  }
  for (idx = 0; idx < (int)ship->unit_count; idx++) {
    unit = &ship->units[idx];
    if (unit->type == UNIT_SHIELD) {
      if (unit->damage == 0) {
        if (g_shields_raised_full == 0) {
          unit->power = unit->max_power;
        }
        unit->power_setting = unit->max_power;
        unit->requested_power = unit->max_power;
        unit->power_limit = 0;
        if (unit->power_gauge != 0) {
          unit->power_gauge->marker = 100;
        }
      }
    }
  }
  if (!g_shields_raised && (g_ui_mode == SCREEN_TACTICAL || g_ui_mode == SCREEN_ENGINEERING)) {
    audio_cue_schedule(CUE_RAISING_SHIELDS, HALF_SECONDS(3), 0);
    audio_cue_schedule(CUE_SOUND_SHIELDS_UP, HALF_SECONDS(5), 0);
  }
  g_shields_raised = 1;
  g_shields_raised_full = 1;
}

/** @brief Starts an animated billboard explosion on a ship and triggers a random explosion sound.
 *  @note [asm] DOS VA 0x7a6e0, 326 bytes. */
void fx_explosion_start(CombatShip *ship)
{
  char *snd_name;

  snd_name = g_explosion_sound_name;
  if ((signed char)ship->exploding == (signed char)'\0') {
    ship->flags |= SHIP_FLAG_8;
    ship->flags |= SHIP_FLAG_10;
    ship->explosion->animation = texture_anim_create(g_explosion_anim_table[util_random_below(3)], "e->brd->txtr");
    if (ship->explosion->animation == 0) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Could not create animated texture\n", "..\\space\\fx.cpp", 0xc3);
      ship->exploding = 0;
    } else {
      texture_bind_animation(ship->explosion->object, ship->explosion->animation, "BOOM.LBM");
      snd_name[0] = util_random_below(4) + '0';
      units_control_audio(snd_name, UNIT_AUDIO_STREAM, SPEAKER_SOUND, 1, shiploop_get_sound_volume());
      ship->explosion->position.x = ship->motion.position.x;
      ship->explosion->position.y = ship->motion.position.y;
      ship->explosion->position.z = ship->motion.position.z;
      ship->exploding = 1;
    }
  }
}

/** @brief Advances a ship's billboard explosion animation, freeing it when complete.
 *  @note [asm] DOS VA 0x7a826, 283 bytes. */
void fx_explosion_step(CombatShip *ship)
{
  if (ship->explosion->animation == 0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Explosion texture is NULL!\n", "..\\space\\fx.cpp", 0xdb);
    ship->exploding = 0;
  } else {
    if (texture_anim_step(ship->explosion->animation) == 0) {
      texture_anim_free(ship->explosion->animation);
      ship->explosion->animation = 0;
      ship->exploding = 0;
    } else {
      if (ship->explosion->animation->source->frame_count - 1 == ship->explosion->animation->frame) {
        if (ship->damage_effects != 0) {
          fx_apply_damage_texture(ship, util_random_below(ship->damage_effects->count - 1));
        }
      }
      texture_move_billboard(ship->explosion);
      if (g_ui_mode == SCREEN_TACTICAL) {
        object_draw(ship->explosion->object);
      }
    }
  }
}

/** @brief Loads and decompresses the four explosion sprite animations into g_explosion_anim_table.
 *  @note [asm] DOS VA 0x7a941, 146 bytes. */
void fx_load_explosions(void)
{
  uint idx;

  for (idx = 0; idx < EXPLOSION_ANIMS; idx++) {
    g_explosion_anim_table[idx] = anim_load(g_text_boom_spr[idx]);
    if (g_explosion_anim_table[idx] == 0) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Problem creating explosion animation.\n", "..\\space\\fx.cpp", 0x10c);
    }
    g_explosion_anim_table[idx]->decompress_frames(size_t("EXPLODE"));
  }
}

/** @brief Frees all active explosion debris and the four explosion sprite animations.
 *  @note [asm] DOS VA 0x7a9d3, 98 bytes. */
void fx_free_explosions(void)
{
  uint idx;

  fx_free_ship_explosions();
  for (idx = 0; idx < EXPLOSION_ANIMS; idx++) {
    if (g_explosion_anim_table[idx] != 0) {
      g_explosion_anim_table[idx]->free_frames();
    }
    g_explosion_anim_table[idx] = 0;
  }
}


/** @brief Loads a ship's damaged-hull materials. */
Damage * fx_load_damage_textures(char *file_name)

{
  Material *materials;
  Damage *damage;
  void *buffer;
  int i;
  int size;
  int count;

  count = 0;
  i = sttng3d_open(file_name,"rb");
  if (i == 0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n","No damage material file found.\n", "..\\space\\fx.cpp",0x13d);
    return 0;
  }
  else {
    damage = (Damage *)(mem_alloc(sizeof(Damage),"Damage","..\\space\\fx.cpp",0x141));
    sttng3d_read(&size,4);
    FILE_ORDER(size);
    buffer = mem_alloc(LAYOUT_SPACE(size),"tmp","..\\space\\fx.cpp",0x145);
    if (buffer == 0x0) {
      FATAL_ERROR("Couldn\'t create buffer for material.\n", "..\\space\\fx.cpp", 0x146);
    }
    sttng3d_read(&count,sizeof(count));
    FILE_ORDER(count);
    sttng3d_read(&i,2);
    sttng3d_seek(DAMAGE_COLOURS_AT,0);
    sttng3d_read(buffer,size);
    sttng3d_close();
#if !defined(PLATFORM_DOS)
    {
      void *file = mem_alloc(size,"tmp","..\\space\\fx.cpp",0x145);
      memcpy(file,buffer,size);
      layout_load(buffer,file,MATERIAL_FIELDS,count);
      mem_free(file,"..\\space\\fx.cpp",0x16d);
    }
#endif
    materials = (Material *)buffer;
    damage->count = count;
    damage->good_textures = (Bitmap **)mem_alloc(count * sizeof(Bitmap *),"GoodTxt","..\\space\\fx.cpp",0x157);
    damage->bad_textures = (Bitmap **)mem_alloc(count * sizeof(Bitmap *),"BadTxt","..\\space\\fx.cpp",0x158);
    damage->texture_pointers = (Bitmap ***)mem_alloc(count * sizeof(Bitmap **),"TxtPtr","..\\space\\fx.cpp",0x159);
    for (i = 0; i < count; i++) {
      if ((signed char)materials[i].texture[0] != (signed char)'\0') {
        damage->good_textures[i] = (Bitmap *)texture_load_file(materials[i].texture);
        damage->bad_textures[i] = 0;
        damage->texture_pointers[i] = 0;
        mono_print("Texture info:   %d\n", *(int *)damage->good_textures[i]);
      }
      else {
        damage->good_textures[i] = 0;
        damage->bad_textures[i] = 0;
        damage->texture_pointers[i] = 0;
      }
    }
    mem_free(buffer,"..\\space\\fx.cpp",0x16d);
    dbgmenu_tools_memory_sanity_check();
  }
  return damage;
}


/** @brief Restores original ship textures and resets material cloak levels to 0.
 *  @note [asm] Mac TrekGame.ppc: 0x140e28; DOS VA 0x7acea, 223 bytes. */
void fx_restore_textures(CombatShip *ship)
{
  Damage *dmg_tex;
  Material *mat;
  int idx;

  if (ship->damage_effects != 0) {
    dmg_tex = ship->damage_effects;
    for (idx = 0; idx < dmg_tex->count; idx++) {
      if (dmg_tex->bad_textures[idx] != 0 && dmg_tex->texture_pointers[idx] != 0) {
        *dmg_tex->texture_pointers[idx] = dmg_tex->bad_textures[idx];
      }
    }
  }
  mat = ship->model->lods->model->materials;
  for (idx = 0; idx < ship->material_count; idx++) {
    if (mat != 0) {
      mat->colour = 0;
    }
    mat++;
  }
}

/** @brief Applies damaged ship textures and current ship cloak level to all mesh materials.
 *  @note [asm] DOS VA 0x7adc9, 317 bytes. */
void fx_apply_damage_textures(CombatShip *ship)
{
  Material *mat;
  Damage *dmg_tex;
  int idx;

  if (ship->damage_effects != 0) {
    dmg_tex = ship->damage_effects;
    for (idx = 0; idx < dmg_tex->count; idx++) {
      if (dmg_tex->good_textures[idx] != 0 && dmg_tex->texture_pointers[idx] != 0) {
        *dmg_tex->texture_pointers[idx] = dmg_tex->good_textures[idx];
      }
    }
  }
  if (ship->cloak_level != 0) {
    mat = ship->model->lods->model->materials;
    if (mat == 0) {
      FATAL_ERROR("No material.", "..\\space\\fx.cpp", 0x1a8);
    }
    for (idx = 0; idx < ship->material_count; idx++) {
      if (mat != 0) {
        mat->colour = ship->cloak_level;
      }
      mat++;
    }
  }
}

/** @brief Restores swapped textures and frees a ship's damage-texture descriptor.
 *  @note [asm] DOS VA 0x7af06, 298 bytes. */
void Damage::free_textures(char verbose)
{
  int idx;

  if (this != (Damage *)(int *)0) {
    if (verbose) {
      mono_print("Skipping instanced textures\n");
    }
    for (idx = 0; idx < this->count; idx++) {
      if (this->bad_textures[idx] != 0 && this->texture_pointers[idx] != 0) {
        *this->texture_pointers[idx] = this->bad_textures[idx];
      }
      if (this->good_textures[idx] != 0) {
        texture_free(this->good_textures[idx]);
      }
    }
    mem_free(this->good_textures, "..\\space\\fx.cpp", 0x1c9);
    mem_free(this->bad_textures, "..\\space\\fx.cpp", 0x1ca);
    mem_free(this->texture_pointers, "..\\space\\fx.cpp", 0x1cb);
    mem_free(this, "..\\space\\fx.cpp", 0x1cc);
  }
}

/** @brief Swaps a damaged texture onto a ship's material slot by index.
 *  @note [asm] DOS VA 0x7b030, 407 bytes. */
void fx_apply_damage_texture(CombatShip *ship, int tex_idx)
{
  Material *mat;
  Damage *dmg_tex;

  mat = 0;
  if (((ship->flags & SHIP_HAS_DAMAGE_PICTURES) == 0) ? 1 : 0) {
    return;
  }
  dmg_tex = ship->damage_effects;
  if (dmg_tex == (Damage *)(int *)0) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "No damage texture available.\n", "..\\space\\fx.cpp", 0x1df);
  } else if (tex_idx >= dmg_tex->count) {
    mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Invalid texture id for swap.\n", "..\\space\\fx.cpp", 0x1e5);
  } else {
    mat = ship->model->lods->model->materials;
    if (mat == 0) {
      FATAL_ERROR("No material.", "..\\space\\fx.cpp", 0x1eb);
    }
    if (dmg_tex->good_textures[tex_idx] != 0) {
      if (dmg_tex->bad_textures[tex_idx] == 0) {
        dmg_tex->bad_textures[tex_idx] = mat[tex_idx].bitmap;
#if defined(FIX_1995_BUGS)
        {   /* ships of a class share the model: it may show the damage of another ship, whose picture goes with that ship */
          int other;
          for (other = 0; other < g_combat_state->ship_count; other++) {
            Damage *theirs = g_combat_state->ships[other] != 0 ? g_combat_state->ships[other]->damage_effects : 0;
            if (theirs != 0 && theirs != dmg_tex && tex_idx < theirs->count && theirs->texture_pointers[tex_idx] == &mat[tex_idx].bitmap &&
                theirs->good_textures[tex_idx] == mat[tex_idx].bitmap) {
              dmg_tex->bad_textures[tex_idx] = theirs->bad_textures[tex_idx];
            }
          }
        }
#endif
        mat[tex_idx].bitmap = dmg_tex->good_textures[tex_idx];
        dmg_tex->texture_pointers[tex_idx] = &mat[tex_idx].bitmap;
        dbgmenu_tools_memory_sanity_check();
        mono_print("Swapped %s\n", mat[tex_idx].texture);
      }
    }
  }
}


extern float debris_inherited_speed;   /**< DOS 0xf9a82: 2.0; written as a number it makes fx_ship_destroyed differ in the order of one sum */


/** Runs destruction scripts and starts timed debris and shockwave effects.
 *  @note DOS VA 0x7b1c7, 3023 bytes.
 */
void fx_ship_destroyed(CombatShip *ship)
{
  char debris_file[16];
  char debris_prefix[12];
  char fragment_suffix[8];
  int piece;
  char fragment_digit;
  char delayed_for_cutscene;
  float model_scale;
  ShipExplosion *effect;
  int *mesh_resource;
  ObjectRec *levels;
  Material *material;
  unsigned int mesh_owner;

  void sound_cue_play(int cue, unsigned char channel);
  float vec_distance(Vec3f *position, Vec3f *target);
  fragment_digit = '1';
  delayed_for_cutscene = 0;
  model_scale = 0.0;
  material = 0;
  if (ship != 0 && !(ship->flags & SHIP_BLOWN_UP ? 1 : 0) && ship->destroyed == 0) {
    camera_cut_to(ship,CAMERA_OVER_SHOULDER);
    if (ship->cloak_level != 0) {
      material = ship->model->lods->model->materials;
      for (piece = 0; piece < ship->material_count; piece++) {
        if (material != 0) {
          material->colour = 0;
        }
        material++;
      }
      ship->cloak_level = 0;
    }
    if (ship->ship_class == SHIP_ENTERPRISE) {
      if (ship->target != 0 && ((ship->flags & SHIP_BLOWN_UP) == 0 ? 1 : 0)) {
        ai_run_battle_script(ship->target,BATTLE_PLAYER_AHEAD);
      }
      for (piece = 0; piece < g_combat_state->ship_count; piece++) {
        CombatShip *current_ship = g_combat_state->ships[piece];
        if (current_ship->ship_class == SHIP_MOTHER) {
          fx_morph_step(current_ship,1);
        }
      }
    }
    else {
      unsigned int script_result;
      unsigned int event_index;
      ShipReport *report;
      unsigned int event_bit;
      CTX event;
      MajorOrd *destroyed_script;

      script_result = 0;
      event_index = BATTLE_SHIP_DESTROYED;
      if ((ship->object != 0) && (ship->scripts[event_index] != 0)) {
        report = &ship->systems->report;
        event_bit = 1U << event_index;
        if ((report->reported & event_bit) == 0) {
          report->reported |= event_bit;
          event.action = ENT_LOOK;
          event.my = ship->object;
          event.other = -1;
          event.who = 0;
          event.x = -1;
          event.y = -1;
          destroyed_script = ship->scripts[event_index];
          if (destroyed_script->condition != 0) {
            script_result |= result_check_condition(&event,destroyed_script->condition);
            if (RESULT_FAILED(script_result) == 0) {
              result_run_list(&event,destroyed_script->results);
            }
          }
          else {
            result_run_list(&event,destroyed_script->results);
          }
          if (g_pending_hail.type == HAIL_ON_VIEWSCREEN) {
            delayed_for_cutscene = '\x01';
          }
          ai_handle_pending_screen();
          if (((g_combat_state->player->object->flags.packed & OBJ_ACTIVE) == 0 ? 1 : 0) &&
            ((g_combat_state->player->flags & SHIP_BLOWN_UP) == 0 ? 1 : 0) && ship->explode_tick == 0) {
            camera_cut_to(ship,CAMERA_OVER_SHOULDER);
            ship->explode_tick = g_game_clock + SECONDS(10);
            return;
          }
          if (delayed_for_cutscene && ship->cutscene_tick == 0) {
            camera_cut_to(ship,CAMERA_OVER_SHOULDER);
            ship->cutscene_tick = g_game_clock + SECONDS(5);
            return;
          }
        }
      }
    }
    if (ship->flags & SHIP_HAS_DEBRIS_MODELS ? 1 : 0) {
      strcpy(debris_prefix,ship_debris_prefixes[ship->ship_class]);
    }
    else {
      strcpy(debris_prefix,"generic");
      model_scale = ship->radius / g_combat_state->player->radius;
    }
    strcpy(fragment_suffix,".pc1");
    effect = (ShipExplosion *)mem_alloc(sizeof(ShipExplosion),"Debris","..\\space\\fx.cpp",0x29d);
    camera_request(ship,CAMERA_ON_SHIP_DESTROYED,ship->view_flags | CAMERA_RANK_DESTROYED);
    ship->destroyed = 1;
    if (ship->object != 0) {
      ship->object->flags.fields.low &= ~OBJ_ACTIVE;
      *&ship->object->dirty = 2;
    }
    fx_explosion_start(ship);
    sound_cue_play(CUE_SOUND_EXPLOSION_4,1);
    mesh_owner = ship->model->lods->draw_flags;
    for (piece = 0; piece < WRECK_PIECES; piece++) {
      fragment_suffix[3] = fragment_digit + piece;
      strcpy(debris_file,debris_prefix);
      strcat(debris_file,fragment_suffix);
      mesh_resource = (int *)(model_load(debris_file));
      if (mesh_resource == 0) {
        strcpy(debris_prefix,"DAMAGE");
        strcpy(debris_file,"DAMAGE");
        strcat(debris_file,".pcn");
        mesh_resource = (int *)(model_load(debris_file));
        if (mesh_resource == 0) {
          FATAL_ERROR("No default damage file.", "..\\space\\fx.cpp", 0x2c1);
        }
      }
      levels = (ObjectRec *)mem_alloc(2 * sizeof(ObjectRec),"OBJLIST","..\\space\\fx.cpp",0x2c4);
      levels->distance = DEBRIS_SEEN_TO;
      levels->draw_flags = mesh_owner;
      levels->model = (Model *)mesh_resource;
      levels[1].distance = 0;
      levels[1].draw_flags = 0;
      levels[1].model = (Model *)mesh_resource;
      effect->parts[piece].lods = levels;
      if (ship->model->lods->model->materials != 0) {
        effect->parts[piece].lods->model->materials =
           ship->model->lods->model->materials;
      }
      else {
        FATAL_ERROR("No material.", "..\\space\\fx.cpp", 0x2d7);
      }
      effect->spin[piece].yaw = util_random_below(DEBRIS_SPIN) - DEBRIS_SPIN_BACK;
      effect->spin[piece].pitch = util_random_below(DEBRIS_SPIN) - DEBRIS_SPIN_BACK;
      effect->spin[piece].roll = util_random_below(DEBRIS_SPIN) - DEBRIS_SPIN_BACK;
      effect->rotations[piece].yaw = ship->motion.angles.yaw;
      effect->rotations[piece].pitch = ship->motion.angles.pitch;
      effect->rotations[piece].roll = ship->motion.angles.roll;
      effect->positions[piece].x = ship->motion.position.x;
      effect->positions[piece].y = ship->motion.position.y;
      effect->positions[piece].z = ship->motion.position.z;
      effect->velocities[piece].x = ship->motion.velocity.x * debris_inherited_speed + ((int)util_random_below(DEBRIS_SPEED) - DEBRIS_SPEED / 2.0);
      effect->velocities[piece].y = ship->motion.velocity.y * debris_inherited_speed + ((int)util_random_below(DEBRIS_SPEED) - DEBRIS_SPEED / 2.0);
      effect->velocities[piece].z = ship->motion.velocity.z * debris_inherited_speed + ((float)(int)util_random_below(DEBRIS_SPEED) - DEBRIS_SPEED / 2.0);
      vec_to_renderer(&effect->parts[piece].pos,&ship->motion.position);
      object_set_angles(&effect->parts[piece], effect->rotations[piece].yaw, effect->rotations[piece].pitch, effect->rotations[piece].roll);
      if (model_scale != 0.0f) {
        menu_scale_model(&effect->parts[piece],model_scale);
      }
      if (g_ui_mode == SCREEN_TACTICAL) {
        object_draw(&effect->parts[piece]);
      }
      effect->billboards[piece] = geoload_create_billboard(debris_board_name);
      effect->billboards[piece]->animation = texture_anim_create(g_explosion_anim_table[util_random_below(3)],"dbrs->txt");
      effect->billboards[piece]->visible = 0;
      effect->billboards[piece]->appear_tick = util_random_below(SECONDS(2)) + g_game_clock;
      texture_bind_animation(effect->billboards[piece]->object, effect->billboards[piece]->animation,"BOOM.LBM");
      effect->billboards[piece]->position.x =
         effect->positions[piece].x;
      effect->billboards[piece]->position.y =
         effect->positions[piece].y;
      effect->billboards[piece]->position.z =
         effect->positions[piece].z;
    }
    effect->fade_tick = g_game_clock + SECONDS(2);
    effect->expire_tick = g_game_clock + SECONDS(10);
    effect->fade_count = ship->material_count;
    effect->ship = ship;
    g_ship_explosions = lists_push_front(g_ship_explosions,effect);
    audio_cue_schedule(CUE_SOUND_EXPLOSION_0,SECONDS(2),0);
    audio_cue_schedule(CUE_SOUND_EXPLOSION_1,SECONDS(3),0);
    audio_cue_schedule(CUE_SOUND_EXPLOSION_2,SECONDS(4),1);
    audio_cue_schedule(CUE_SOUND_EXPLOSION_3,SECONDS(5),0);
    ship->flags |= SHIP_BLOWN_UP;
    if (ship->flags & SHIP_BLAST_HURTS ? 1 : 0) {
      if (ship->target != 0) {
        SHIPUNIT *target_systems;
        int shield_index;
        int distance;
        int shield_damage;

        target_systems = ship->target->systems;
        shield_index = texture_ship_side_of_point(ship,&ship->target->motion.position);
        if (ship->target->ship_class != SHIP_ENTERPRISE) {
          if (shield_index == SIDE_DORSAL_AFT) {
            shield_index = SIDE_ENGINEERING;
          }
          else if (shield_index == SIDE_VENTRAL_AFT) {
            shield_index = SIDE_VENTRAL_FORE;
          }
        }
        distance = vec_distance(&ship->motion.position,&ship->target->motion.position);
        distance >>= 1;
        shield_damage = weapons_beam_damage(distance,ship_total_power_percent(ship->systems) << 6);
        target_systems->apply_beam_hit(shield_index,shield_damage);
        target_systems->apply_beam_hit(shield_index,shield_damage);
        target_systems->apply_beam_hit(shield_index,shield_damage);
      }
    }
    scanner_add_message(ship->slot,"SHIP DESTROYED");
    scanner_set_flag(ship->slot);
  }
}


/** Per-update storage for timed fade, rotation, and the removal notification. */

extern float g_frame_seconds;                  /* DOS 0x210e00 */

/** Advance debris and fire effects, then retire expired ships from combat.
 *  @note DOS VA 0x7bd96, 1735 bytes. */
void fx_update_ship_explosions(void)
{
  void sound_cue_play(int cue, unsigned char channel);
  Material *fade_mesh;
  ListNode *node;
  ShipExplosion *effect;
  unsigned int piece;

  fade_mesh = 0;
  node = g_ship_explosions;
  for (; node != 0; node = node->next) {
update_effect:
      effect = (ShipExplosion *)node->data;
      /* Move and rotate each fragment, then update its timed billboard. */
      for (piece = 0; piece < WRECK_PIECES; piece++) {
        effect->rotations[piece].yaw += (int)((float)effect->spin[piece].yaw * g_frame_seconds);
        effect->rotations[piece].pitch += (int)(effect->spin[piece].pitch * g_frame_seconds);
        effect->rotations[piece].roll += (int)((float)effect->spin[piece].roll * g_frame_seconds);
        effect->positions[piece].x += g_frame_seconds * effect->velocities[piece].x;
        effect->positions[piece].y += g_frame_seconds * effect->velocities[piece].y;
        effect->positions[piece].z += g_frame_seconds * effect->velocities[piece].z;
        vec_to_renderer(&effect->parts[piece].pos,&effect->positions[piece]);
        object_set_angles(&effect->parts[piece], effect->rotations[piece].yaw, effect->rotations[piece].pitch, effect->rotations[piece].roll);
        if (g_ui_mode == SCREEN_TACTICAL) {
          object_draw(&effect->parts[piece]);
        }
        if (effect->billboards[piece]->visible) {
          if (!effect->billboards[piece]->animation) continue;
          { if (!texture_anim_step(effect->billboards[piece]->animation)) {
              texture_anim_free(effect->billboards[piece]->animation);
              effect->billboards[piece]->animation = 0;
            }
            else {
              effect->billboards[piece]->position.x = effect->positions[piece].x;
              effect->billboards[piece]->position.y = effect->positions[piece].y;
              effect->billboards[piece]->position.z = effect->positions[piece].z;
              texture_move_billboard(effect->billboards[piece]);
              if (g_ui_mode == SCREEN_TACTICAL) {
                object_draw(effect->billboards[piece]->object);
              }
            }
          }
        }
        else if (effect->billboards[piece]->appear_tick < g_game_clock) {
          effect->billboards[piece]->visible = true;
          audio_cue_schedule(CUE_SOUND_EXPLOSION_2,SECOND_PART(4),1);
        }
      }
      if (effect->fade_tick < g_game_clock) {
        fade_mesh = effect->parts[0].lods->model->materials;
        if (fade_mesh != 0) {
          for (piece = 0; piece < effect->fade_count; piece++) {
            if ((fade_mesh != 0) && (fade_mesh->colour < CLOAK_FULL - CLOAK_STEP / 2)) {
              fade_mesh->colour += CLOAK_STEP / 2;
            }
            else {
              fade_mesh->colour = CLOAK_FULL;
            }
            fade_mesh++;
          }
        }
      }
      /* Retire parts once their effect expires, then notify targeting and AI. */
      if (effect->expire_tick < g_game_clock) {
      unsigned int preserve_model;
      int ship_role;

      ship_role = effect->ship->ship_class;
      preserve_model = geoload_type_has_several(ship_role) & 0xff;
      if (((ship_role == SHIP_FERENGI) || (ship_role == SHIP_PROBE)) || (ship_role == SHIP_SHUTTLE)) {
        ship_role = SHIP_FERENGI;
      }
      for (piece = 0; piece < WRECK_PIECES; piece++) {
        geoload_free_billboard(effect->billboards[piece],preserve_model);
        effect->billboards[piece] = 0;
        if (preserve_model == 0) {
          effect->parts[piece].lods->model->materials = 0;
          model_release(effect->parts[piece].lods->model);
        }
        mem_free(effect->parts[piece].lods,"..\\space\\fx.cpp",0x3a1);
      }
      if (g_combat_state->target == effect->ship) {
        geoload_cycle_target(1);
      }
      if (g_combat_state->ship_count == 1) {
        g_combat_state->target = 0;
        g_space_env->sensors->left_image = 0;
        g_space_env->sensors->right_image = 0;
        g_space_redraw = 1;
      }
      switch (effect->ship->ship_class) {
      case SHIP_CHODAK:
        if (!!g_ship_explosion_active) {
          sound_cue_play(CUE_DESTROYED_CHODAK,1);
        }
        break;
      case SHIP_ROMULAN:
        sound_cue_play(CUE_DESTROYED_ROMULAN,1);
        break;
      case SHIP_KLINGON:
      case SHIP_MOTHER:
        sound_cue_play(CUE_DESTROYED_KLINGON,1);
        break;
      case SHIP_PROBE:
        if (!!g_ship_explosion_active) {
          sound_cue_play(CUE_DESTROYED_CHODAK_PROBE,1);
        }
        break;
      case SHIP_FERENGI:
        sound_cue_play(CUE_DESTROYED_FERENGI,1);
        break;
      case SHIP_GARIDIAN:
        sound_cue_play(CUE_DESTROYED_GARIDIAN,1);
        break;
      default:
        break;
      }
      if ((effect->ship->object != 0) && (effect->ship->object->phaser != 0)) {
        CTX removal;

        removal.action = ACTION_TALK_BATTLE;
        removal.my = effect->ship->object;
        removal.other = -1;
        removal.who = 0;
        removal.x = -1;
        removal.y = -1;
        ai_run_destroyed_script(&removal);
      }
      geoload_remove_ship(effect->ship);
      effect->ship = 0;
      if (ship_role == 2) {
        sounds_fade(FADE_OUT, FADE_SOUND | FADE_SCREEN);
        g_combat_state->player = 0;
        g_space_mode = SCREEN_WITH_ARG(SCREEN_ENDING, 1);
        g_reactor_warning_active = 1;
      }
      node = node->next;
      g_ship_explosions = lists_remove(g_ship_explosions, effect);
      mem_free(effect,"..\\space\\fx.cpp",0x3f1);
      if (node != 0) goto update_effect;
      return;
      }
  }
}

/** @brief Begins cloaking a ship if it has a cloaking device and is not yet fully cloaked.
 *  @note [asm] DOS VA 0x7c554, 91 bytes. */
void fx_cloak_begin(CombatShip *ship)
{
  if (ship->cloak_level != CLOAK_FULL) {
    if (((ship->flags & SHIP_HAS_CLOAK) != 0) ? 1 : 0) {
      ship->cloak_step = CLOAK_STEP;
      sound_cue_play(CUE_SHIP_CLOAKING, 0);
    }
  }
}

/** @brief Begins decloaking a ship and clears its cloak-expiration timer.
 *  @note [asm] DOS VA 0x7c5af, 101 bytes. */
void fx_decloak_begin(CombatShip *ship)
{
  if (ship->cloak_level != 0) {
    if (((ship->flags & SHIP_HAS_CLOAK) != 0) ? 1 : 0) {
      ship->cloak_step = -CLOAK_STEP;
      sound_cue_play(CUE_SHIP_DECLOAKING, 0);
    }
    ship->countdown_tick = 0;
  }
}


/** @brief Advances the ship cloak transition and updates its mesh parts.
 *  @note DOS VA 0x7c614, 263 bytes. */
void fx_update_cloak(CombatShip *ship)
{
  int part_index;
  Material *part;

  part = 0;
  
  ship->cloak_level += ship->cloak_step;
  if (ship->cloak_level >= CLOAK_FULL) {
    ship->cloak_step = 0;
    ship->cloak_level = CLOAK_FULL;
    ship->countdown_tick = g_game_clock + SECONDS(20);
  }
  if (ship->cloak_level <= 0) {
    ship->cloak_step = 0;
    ship->cloak_level = 0;
    ship->countdown_tick = 0;
    camera_bind_scanner_ship(ship);
    anim_select_target(g_combat_state->player);
  }
  part = ship->model->lods->model->materials;
  for (part_index = 0; part_index < ship->material_count; part_index++) {
    if (part != 0) {
      part->colour = ship->cloak_level;
    }
    part++;
  }
  return;
}

/** @brief Sets the ship's cloak level and applies it to each mesh part.
 *  @note DOS VA 0x7c71b, 112 bytes. */
void fx_set_cloak_level(CombatShip *ship, int cloak_level)
{
  int part_index;
  Material *part;

  part = 0;
  part = ship->model->lods->model->materials;
  for (part_index = 0; part_index < ship->material_count; part_index++) {
    if (part != 0) {
      part->colour = cloak_level;
    }
    part++;
  }
  ship->cloak_level = cloak_level;
}

/** @brief Forces a ship to decloak and drains its shields once its cloak timer expires.
 *  @note [asm] DOS VA 0x7c78b, 169 bytes. */
void fx_cloak_expire(CombatShip *ship)
{
  SHIPUNIT *eng;
  EngineeringUnit *unit;
  uint idx;

  if (ship->countdown_tick <= g_game_clock) {
    fx_decloak_begin(ship);
    eng = ship->systems;
    for (idx = 0; idx < eng->unit_count; idx++) {
      unit = &eng->units[idx];
      if (unit->type == UNIT_SHIELD) {
        do {
          unit->power = util_random_below(0x14);
          ++idx;
          unit = &eng->units[idx];
        } while (unit->type == UNIT_SHIELD);
        return;
      }
    }
  }
}

/** @brief Updates the self-destruct digital countdown timer display and triggers warnings/detonation.
 *  @note [asm] DOS VA 0x7c834, 537 bytes. */
void fx_update_self_destruct(void)
{
  signed char digits[12];  // signed: "- 48" may go below 0
  int idx;
  float secs;

  secs = g_countdown_deadline - g_game_clock;
  secs = secs / FX_SCALE_DIVISOR;
  if (secs >= FX_THRESHOLD) {
    sprintf((char *)digits, "%03.05f", secs);
  } else {
    sprintf((char *)digits, "0%02.05f", secs);
  }
  if (g_game_clock > g_countdown_deadline) {
    g_combat_state->player->flags |= SHIP_BLAST_HURTS;
    fx_ship_destroyed(g_combat_state->player);
    g_countdown_deadline = 0;
    sprintf((char *)digits, "%08d", 0);
  }
  if (secs < DESTRUCT_BAND1_MAX_SECONDS && secs > DESTRUCT_BAND1_MIN_SECONDS) {
    audio_cue_schedule(CUE_SELF_DESTRUCT_15, SECONDS(1), 0);
  }
  if (secs < DESTRUCT_BAND2_MAX_SECONDS && secs > DESTRUCT_BAND2_MIN_SECONDS) {
    sound_cue_play(CUE_SELF_DESTRUCT_10, 0);
  }
  if (secs < DESTRUCT_BAND3_MAX_SECONDS && secs > DESTRUCT_BAND3_MIN_SECONDS) {
    sound_cue_play(CUE_SELF_DESTRUCT_5, 0);
  }
  if (g_space_page == SPACE_PAGE_OVERVIEW && g_ui_mode == SCREEN_TACTICAL) {
    for (idx = 0; idx < STARDATE_DIGITS; idx++) {
      digits[idx] -= '0';
      if (digits[idx] >= 0 && digits[idx] <= 9) {
        screen_draw_image_clipped(idx * 0xe + 0x96, 0x1b7, g_space_env->art[digits[idx] + ART_DIGITS]);
      } else {
        screen_draw_image_clipped(idx * 0xe + 0x96, 0x1b7, g_space_env->art[ART_POINT]);
      }
    }
    screen_mark_dirty(0x91, 0x1aa, 0xff, 0x1be);
  }
}

/** @brief Steps a ship's multi-part animated sub-mesh (e.g., morphing/opening hull) forward or backward.
 *  @note [asm] DOS VA 0x7cb69, 505 bytes. */
void fx_morph_step(CombatShip *ship, char reverse)
{
  int idx;
  int base;

  if (ship->cloak_level == 0) {
    if (ship->morph_step < 0 || ship->morph_step > MORPH_STEPS) {
      ship->morph_step = 0;
    }
    if (ship->morph_tick <= g_game_clock) {
      camera_cut_to(ship, CAMERA_OVER_SHOULDER);
      ship->morph_tick = (g_game_clock + SECOND_PART(2)) >> 1;
      if (reverse == 0) {
        if (ship->morph_step == MORPH_STEPS) {
          ship->flags &= ~SHIP_MORPHING;
          return;
        }
        base = ship->morph_step++ * MORPH_PARTS + MORPH_FIRST_PART;
        for (idx = 0; idx < MORPH_PARTS; idx++) {
          model_flag_set(ship->model->lods->model, idx + base);
        }
        base = ship->morph_step * MORPH_PARTS + MORPH_FIRST_PART;
        for (idx = 0; idx < MORPH_PARTS; idx++) {
          model_flag_clear(ship->model->lods->model, idx + base);
        }
      } else {
        if (ship->morph_step == 0) {
          ship->flags &= ~SHIP_MORPHING;
          return;
        }
        base = ship->morph_step-- * MORPH_PARTS + MORPH_FIRST_PART;
        for (idx = 0; idx < MORPH_PARTS; idx++) {
          model_flag_set(ship->model->lods->model, idx + base);
        }
        base = ship->morph_step * MORPH_PARTS + MORPH_FIRST_PART;
        for (idx = 0; idx < MORPH_PARTS; idx++) {
          model_flag_clear(ship->model->lods->model, idx + base);
        }
      }
      ship->flags |= SHIP_MORPHING;
    }
  }
}

/** @brief Resets a ship's morphing sub-mesh visibility to its initial frame (parts 0x0c..0x14).
 *  @note [asm] Mac TrekGame.ppc: 0x143060; DOS VA 0x7cd62, 122 bytes. */
void fx_morph_reset(CombatShip *ship)
{
  int idx;

  for (idx = MORPH_FIRST_PART; idx <= MORPH_LAST_PART; idx++) {
    model_flag_set(ship->model->lods->model, idx);
  }
  for (idx = 0; idx < MORPH_PARTS; idx++) {
    model_flag_clear(ship->model->lods->model, idx + MORPH_FIRST_PART);
  }
}

/* ---- the globals that this module owns ---- */
/** The model name of the debris billboards; geoload_create_billboard changes its first letter. */
char debris_board_name[] = "bboard";
/** One of the four explosion sounds; fx_explosion_start changes its number. */
char g_explosion_sound_name[] = "1_EXPLO.MAC";
float debris_inherited_speed = 2.0f;
const char *ship_debris_prefixes[11] = {"chodak", "romulan", "enterprs", "klingon", "probe", "ferengi", "starbase", "garidian",
    "shuttle", "klingon2", "bx"};
char *g_text_boom_spr[4] = {"__BOOM.SPR", "1_BOOM.SPR", "2_BOOM.SPR", "3_BOOM.SPR"};
byte g_shields_raised_full;
int g_alert_level;
byte g_shields_raised;
int *g_alert_level_powers[5];
T3DANIM *g_explosion_anim_table[4];
ListNode *g_ship_explosions;
int g_countdown_deadline;
