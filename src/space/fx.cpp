/** @file fx.cpp */

#define NOPROTO_fx_free_alert_levels
#define NOPROTO_fx_free_ship_explosions
#define NOPROTO_fx_detonation_countdown
#define NOPROTO_fx_free_tactics
#define NOPROTO_fx_raise_shields_full
#define NOPROTO_fx_load_explosions
#define NOPROTO_fx_free_explosions
#define NOPROTO_fx_update_ship_explosions
#define NOPROTO_fx_update_self_destruct
#define NOPROTO_fx_morph_step
#define NOPROTO_units_control_audio

#include "fatal.h"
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
#include "results.h"
#include "cues.h"
#define WRECK_PIECES 6                  /**< what a ship breaks into */
/* The mother ship opens in six steps.  Its model has a set of nine parts for each step, of which one set is drawn. */
#define MORPH_STEPS 6
#define MORPH_PARTS 9
#define MORPH_FIRST_PART 0xc
#define MORPH_LAST_PART 0x4a
struct Model;
struct Object3D;
extern void *g_frame_buffer;  /**< DOS 0x10534c */
extern char *g_text_boom_spr[];  /**< DOS 0x165874 */
extern SpcEnv *g_space_env;  /**< DOS 0x1896a4 */

/** Current ship object compared against in the damage_* routines. [asm] (DOS 0x1896a8) */
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */

/** Linked list of loaded tactics scripts (tactics_load pushes onto it). [dec] (DOS 0x210d98) */
extern ListNode *g_tactics_scripts;  /**< DOS 0x210d98 */

/** Flag set to 1 in flight_combined_reactor_output. [inf] (DOS 0x210e04) */
extern byte g_space_redraw;  /**< DOS 0x210e04 */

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
extern byte g_ship_explosion_active;  /**< DOS 0x167f90 */

/** Double divisor in the fx_update_self_destruct distance scale. [inf] (DOS 0xf9af7) */
extern double g_fx_scale_divisor;  /**< DOS 0xf9af7 */

/** Double threshold compared against the scaled value in fx_update_self_destruct. [inf] (DOS 0xf9aff) */
extern double g_fx_threshold;  /**< DOS 0xf9aff */

/** Float upper bound of effect band 1 (fx_update_self_destruct). [inf] (DOS 0xf9b1d) */
extern float g_destruct_band1_max_seconds;  /**< DOS 0xf9b1d */

/** Float lower bound of effect band 1. [inf] (DOS 0xf9b21) */
extern float g_destruct_band1_min_seconds;  /**< DOS 0xf9b21 */

/** Float upper bound of effect band 2. [inf] (DOS 0xf9b25) */
extern float g_destruct_band2_max_seconds;  /**< DOS 0xf9b25 */

/** Float lower bound of effect band 2. [inf] (DOS 0xf9b29) */
extern float g_destruct_band2_min_seconds;  /**< DOS 0xf9b29 */

/** Float upper bound of effect band 3. [inf] (DOS 0xf9b2d) */
extern float g_destruct_band3_max_seconds;  /**< DOS 0xf9b2d */

/** Float lower bound of effect band 3. [inf] (DOS 0xf9b31) */
extern float g_destruct_band3_min_seconds;  /**< DOS 0xf9b31 */
extern "C" void model_release(Model *m);
void fx_free_alert_levels(void);
void fx_free_ship_explosions(void);
void fx_detonation_countdown(CombatShip *ship);
void fx_free_tactics(void);

int crt_sprintf(char *text, const char *format, ...);
char *crt_itoa(int value, char *text, int radix);
extern "C" Model *model_load(char *name);
extern "C" void model_flag_set(Model *m, int i);
extern "C" void model_flag_clear(Model *m, int i);
extern "C" void object_draw(Object3D *obj);
extern "C" void vec_to_renderer(float *out, float *in);
extern "C" void object_set_angles(Object3D *obj, int a, int b, int c);
void fx_raise_shields_full(void);
void fx_load_explosions(void);
void fx_free_explosions(void);
void fx_update_ship_explosions(void);
void fx_update_self_destruct(void);
void fx_morph_step(CombatShip *ship, char reverse);
void units_control_audio(void *name, int a, int b, unsigned char c, int d);


/** @brief Frees the five alert level tables (level0.dat to level4.dat).
 *  @note DOS VA 0x7a497, 93 bytes. */
void fx_free_alert_levels(void)

{
  int level;
  
  for (level = 0; level < 5; level++) {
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
    ((byte *)&ship->flags)[2] |= FX_SHIP_FLAG_DESTROYED;
    fx_ship_destroyed(ship);
    return;
  }
  ticks_remaining = ship->explode_tick - g_game_clock;
  if (ticks_remaining % FX_TICKS_PER_SECOND > FX_COUNTDOWN_WINDOW) {
    return;
  }
  ship_label = ship->slot;
  ticks_remaining = ticks_remaining / FX_TICKS_PER_SECOND;
  switch (ticks_remaining) {   /* plain numbers: seconds left */
  case 7:
    scanner_add_message(ship_label, "7 seconds until detonation");
    break;
  case 5:
    scanner_add_message(ship_label, "5 seconds until detonation");
    break;
  case 3:
    scanner_add_message(ship_label, "3 seconds until detonation");
    break;
  case 1:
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
  float positions[6][3];
  float velocities[6][3];
  int rotations[6][3];
  int spin[6][3];
  unsigned int fade_count;
  int fade_tick;
  int expire_tick;
  CombatShip *ship;
};

/** Linked-list entry for an active ship explosion. */


/** Debris setup, scripted destruction, and shield damage for one destroyed ship. */


typedef char CheckShipExplosionSize[sizeof(ShipExplosion) == 0x430 ? 1 : -1];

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
  
  if (level >= 0 && level <= 4) {
    if (g_player_systems != 0) {
      if (level != g_alert_level) {
      if (g_alert_level_powers[level] != 0) {
        powers = g_alert_level_powers[level];
      }
      else {
        crt_itoa(level,digits,10);
        strcpy(file_name,"level");
        strcat(file_name,digits);
        strcat(file_name,".dat");
        g_alert_level_powers[level] = (int *)resmgr_load(file_name,resource_size_unused());
        if (g_alert_level_powers[level] == 0) {
          return;
        }
        powers = g_alert_level_powers[level];
      }
      for (i = 0; i < (int)g_player_systems->unit_count; i++) {
        unit = &g_player_systems->units[i];
        unit->requested_power = powers[i];
        unit->power_limit = powers[i];
      }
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
      if (level < 4) {
        g_shields_raised = 0;
        if (g_space_env->open == 0) {
          shield_button = g_space_env->panels[3].items[31].button;
          shield_button->pressed = 0;
          if ((g_space_page == SPACE_PAGE_OVERVIEW) && (g_ui_mode == SCREEN_TACTICAL)) {
            panel_button_draw(shield_button);
          }
              }
      }
    }
    if (g_space_env->open == 0) {
      for (i = 0; i < 5; i++) {
        light = (unsigned char *)g_space_env->panels[3].items[(i + 0x23)].widget;
        *light = 0;
      }
      light = (unsigned char *)g_space_env->panels[3].items[(level + 0x23)].widget;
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
  
  if (level >= 0 && level <= 4) {
    if (g_alert_level_powers[level] != 0) {
      powers = g_alert_level_powers[level];
    }
    else {
      crt_itoa(level,digits,10);
      strcpy(file_name,"level");
      strcat(file_name,digits);
      strcat(file_name,".dat");
      g_alert_level_powers[level] = (int *)resmgr_load(file_name,resource_size_unused());
      if (g_alert_level_powers[level] == 0) {
        return;
      }
      powers = g_alert_level_powers[level];
    }
    for (i = 0; i < (int)g_player_systems->unit_count; i++) {
      unit = &g_player_systems->units[i];
      unit->requested_power = powers[i];
      unit->power_limit = powers[i];
    }
    if ((level == 4) && (!g_shields_raised)) {
      fx_raise_shields_full();
    }
    if (g_space_env->open == 0) {
      for (i = 0; i < 5; i++) {
        light = (unsigned char *)g_space_env->panels[3].items[(i + 0x23)].widget;
        *light = 0;
      }
      light = (unsigned char *)g_space_env->panels[3].items[(level + 0x23)].widget;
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
  cpputils_set_palette(picture,0x80,0,(signed char)fractal_no_fade());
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
    btn = g_space_env->panels[3].items[31].button;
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
    audio_cue_schedule(CUE_RAISING_SHIELDS, 0x1b4, 0);
    audio_cue_schedule(CUE_SOUND_SHIELDS_UP, 0x2d7, 0);
  }
  g_shields_raised = 1;
  g_shields_raised_full = 1;
}

/** @brief Starts an animated billboard explosion on a ship and triggers a random explosion sound.
 *  @note [asm] DOS VA 0x7a6e0, 326 bytes. */
void fx_explosion_start(CombatShip *ship)
{
  char *snd_name;

  snd_name = "1_EXPLO.MAC";
  if ((signed char)ship->exploding == (signed char)'\0') {
    ship->flags |= SHIP_FLAG_8;
    ship->flags |= SHIP_FLAG_10;
    ship->explosion->animation = texture_anim_create(g_explosion_anim_table[util_random_below(3)], (size_t)"e->brd->txtr");
    if (ship->explosion->animation == 0) {
      mono_print("ERROR: %s\nFILE: %s\nLINE: %d\n", "Could not create animated texture\n", "..\\space\\fx.cpp", 0xc3);
      ship->exploding = 0;
    } else {
      texture_bind_animation(ship->explosion->object, ship->explosion->animation, "BOOM.LBM");
      snd_name[0] = util_random_below(4) + '0';
      units_control_audio(snd_name, UNIT_AUDIO_STREAM, SPEAKER_SOUND, 1, shiploop_get_sound_volume());
      ship->explosion->position[0] = ship->position[0];
      ship->explosion->position[1] = ship->position[1];
      ship->explosion->position[2] = ship->position[2];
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

  for (idx = 0; idx < 4; idx++) {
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
  for (idx = 0; idx < 4; idx++) {
    if (g_explosion_anim_table[idx] != 0) {
      g_explosion_anim_table[idx]->free_frames();
    }
    g_explosion_anim_table[idx] = 0;
  }
}

/** A material in a .3DR model file. */
struct MaterialRecord {
  char reserved_00[0x10];
  char texture_name[0x14];       /**< +0x10 empty for a plain colour */
};

/** @brief Loads a ship's damaged-hull materials. */
Damage * fx_load_damage_textures(char *file_name)

{
  MaterialRecord *materials;
  Damage *damage;
  void *buffer;
  int i;
  size_t size;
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
    buffer = mem_alloc(size,"tmp","..\\space\\fx.cpp",0x145);
    if (buffer == 0x0) {
      FATAL_ERROR("Couldn\'t create buffer for material.\n", "..\\space\\fx.cpp", 0x146);
    }
    sttng3d_read(&count,4);
    sttng3d_read(&i,2);
    sttng3d_seek(0x1e,0);
    sttng3d_read(buffer,size);
    sttng3d_close();
    materials = (MaterialRecord *)buffer;
    damage->count = count;
    damage->good_textures = (Bitmap **)mem_alloc(count * sizeof(Bitmap *),"GoodTxt","..\\space\\fx.cpp",0x157);
    damage->bad_textures = (Bitmap **)mem_alloc(count * sizeof(Bitmap *),"BadTxt","..\\space\\fx.cpp",0x158);
    damage->texture_pointers = (Bitmap ***)mem_alloc(count * sizeof(Bitmap **),"TxtPtr","..\\space\\fx.cpp",0x159);
    for (i = 0; i < count; i++) {
      if ((signed char)materials[i].texture_name[0] != (signed char)'\0') {
        damage->good_textures[i] = (Bitmap *)texture_load_file(materials[i].texture_name);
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
        mat[tex_idx].bitmap = dmg_tex->good_textures[tex_idx];
        dmg_tex->texture_pointers[tex_idx] = &mat[tex_idx].bitmap;
        dbgmenu_tools_memory_sanity_check();
        mono_print("Swapped %s\n", mat[tex_idx].texture);
      }
    }
  }
}


extern const float debris_inherited_speed;        /* DOS 0xf9a82 */
extern const double debris_velocity_offset;      /* DOS 0xf9a86 */
extern unsigned int destruction_event_state;      /* DOS 0x211581 */
void *mem_alloc(size_t size, const char *tag, const char *file, int line);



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
  float vec_distance(float *position, float *target);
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
      event_index = 0xb;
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
          if ((int)destruction_event_state >> 24 == 7) {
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
      levels->distance = 0x5b8d8;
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
      effect->spin[piece][0] = util_random_below(0xa80) - 0x564;
      effect->spin[piece][1] = util_random_below(0xa80) - 0x564;
      effect->spin[piece][2] = util_random_below(0xa80) - 0x564;
      effect->rotations[piece][0] = ship->angles[0];
      effect->rotations[piece][1] = ship->angles[1];
      effect->rotations[piece][2] = ship->angles[2];
      effect->positions[piece][0] = ship->position[0];
      effect->positions[piece][1] = ship->position[1];
      effect->positions[piece][2] = ship->position[2];
      effect->velocities[piece][0] = ship->velocity[0] * debris_inherited_speed + ((int)util_random_below(500) - 250.0);
      effect->velocities[piece][1] = ship->velocity[1] * debris_inherited_speed + ((int)util_random_below(500) - 250.0);
      effect->velocities[piece][2] = ship->velocity[2] * debris_inherited_speed + ((float)(int)util_random_below(500) - 250.0);
      vec_to_renderer((float *)(&effect->parts[piece]),ship->position);
      object_set_angles(&effect->parts[piece], effect->rotations[piece][0], effect->rotations[piece][1], effect->rotations[piece][2]);
      if (model_scale != 0.0f) {
        menu_scale_model(&effect->parts[piece],model_scale);
      }
      if (g_ui_mode == SCREEN_TACTICAL) {
        object_draw(&effect->parts[piece]);
      }
      effect->billboards[piece] = geoload_base_name("bboard");
      effect->billboards[piece]->animation = texture_anim_create(g_explosion_anim_table[util_random_below(3)],(size_t)"dbrs->txt");
      effect->billboards[piece]->visible = 0;
      effect->billboards[piece]->appear_tick = util_random_below(SECONDS(2)) + g_game_clock;
      texture_bind_animation(effect->billboards[piece]->object, effect->billboards[piece]->animation,"BOOM.LBM");
      effect->billboards[piece]->position[0] =
         effect->positions[piece][0];
      effect->billboards[piece]->position[1] =
         effect->positions[piece][1];
      effect->billboards[piece]->position[2] =
         effect->positions[piece][2];
    }
    effect->fade_tick = g_game_clock + SECONDS(2);
    effect->expire_tick = g_game_clock + SECONDS(10);
    effect->fade_count = ship->material_count;
    effect->ship = ship;
    g_ship_explosions = lists_push_front(g_ship_explosions,effect);
    audio_cue_schedule(CUE_SOUND_EXPLOSION_0,0x246,0);
    audio_cue_schedule(CUE_SOUND_EXPLOSION_1,0x369,0);
    audio_cue_schedule(CUE_SOUND_EXPLOSION_2,0x48c,1);
    audio_cue_schedule(CUE_SOUND_EXPLOSION_3,0x5af,0);
    ship->flags |= SHIP_BLOWN_UP;
    if (ship->flags & SHIP_BLAST_HURTS ? 1 : 0) {
      if (ship->target != 0) {
        SHIPUNIT *target_systems;
        int shield_index;
        int distance;
        int shield_damage;

        target_systems = ship->target->systems;
        shield_index = texture_ship_side_of_point(ship,ship->target->position);
        if (ship->target->ship_class != SHIP_ENTERPRISE) {
          if (shield_index == 6) {
            shield_index = 5;
          }
          else if (shield_index == 7) {
            shield_index = 1;
          }
        }
        distance = vec_distance(ship->position,ship->target->position);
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
        effect->rotations[piece][0] += (int)((float)effect->spin[piece][0] * g_frame_seconds);
        effect->rotations[piece][1] += (int)(effect->spin[piece][1] * g_frame_seconds);
        effect->rotations[piece][2] += (int)((float)effect->spin[piece][2] * g_frame_seconds);
        effect->positions[piece][0] += g_frame_seconds * effect->velocities[piece][0];
        effect->positions[piece][1] += g_frame_seconds * effect->velocities[piece][1];
        effect->positions[piece][2] += g_frame_seconds * effect->velocities[piece][2];
        vec_to_renderer((float *)(&effect->parts[piece]),effect->positions[piece] );
        object_set_angles(&effect->parts[piece], effect->rotations[piece][0], effect->rotations[piece][1], effect->rotations[piece][2]);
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
              effect->billboards[piece]->position[0] = effect->positions[piece][0];
              effect->billboards[piece]->position[1] = effect->positions[piece][1];
              effect->billboards[piece]->position[2] = effect->positions[piece][2];
              texture_move_billboard(effect->billboards[piece]);
              if (g_ui_mode == SCREEN_TACTICAL) {
                object_draw(effect->billboards[piece]->object);
              }
            }
          }
        }
        else if (effect->billboards[piece]->appear_tick < g_game_clock) {
          effect->billboards[piece]->visible = true;
          audio_cue_schedule(CUE_SOUND_EXPLOSION_2,0x48,1);
        }
      }
      if (effect->fade_tick < g_game_clock) {
        fade_mesh = effect->parts[0].lods->model->materials;
        if (fade_mesh != 0) {
          for (piece = 0; piece < effect->fade_count; piece++) {
            if ((fade_mesh != 0) && (fade_mesh->colour < 0x3dde)) {
              fade_mesh->colour += 0x222;
            }
            else {
              fade_mesh->colour = 0x4000;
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
      ship->cloak_step = 0x444;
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
      ship->cloak_step = 0xfffffbbc;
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
  secs = secs / g_fx_scale_divisor;
  if (secs >= g_fx_threshold) {
    crt_sprintf((char *)digits, "%03.05f", secs);
  } else {
    crt_sprintf((char *)digits, "0%02.05f", secs);
  }
  if (g_game_clock > g_countdown_deadline) {
    g_combat_state->player->flags |= SHIP_BLAST_HURTS;
    fx_ship_destroyed(g_combat_state->player);
    g_countdown_deadline = 0;
    crt_sprintf((char *)digits, "%08d", 0);
  }
  if (secs < g_destruct_band1_max_seconds && secs > g_destruct_band1_min_seconds) {
    audio_cue_schedule(CUE_SELF_DESTRUCT_15, 0x123, 0);
  }
  if (secs < g_destruct_band2_max_seconds && secs > g_destruct_band2_min_seconds) {
    sound_cue_play(CUE_SELF_DESTRUCT_10, 0);
  }
  if (secs < g_destruct_band3_max_seconds && secs > g_destruct_band3_min_seconds) {
    sound_cue_play(CUE_SELF_DESTRUCT_5, 0);
  }
  if (g_space_page == SPACE_PAGE_OVERVIEW && g_ui_mode == SCREEN_TACTICAL) {
    for (idx = 0; idx < 8; idx++) {
      digits[idx] -= '0';
      if (digits[idx] >= 0 && digits[idx] <= 9) {
        screen_draw_image_clipped(idx * 0xe + 0x96, 0x1b7, g_space_env->art[digits[idx] + 115]);
      } else {
        screen_draw_image_clipped(idx * 0xe + 0x96, 0x1b7, g_space_env->art[128]);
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
