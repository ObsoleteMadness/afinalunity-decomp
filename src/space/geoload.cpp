/** @file geoload.cpp
 *  @brief Loads space-combat models and maintains their geometry and target selection.
 */


#include "fatal.h"
#include "render_flags.h"
#include "minmax.h"
#include "codes.h"
#include "clock.h"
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
#include "camera.h"
#include "config.h"
#include "crt.h"
#include "diff.h"
#include "flight.h"
#include "fx.h"
#include "geoload.h"
#include "gl.h"
#include "lib3d_api.h"
#include "lowlevel.h"
#include "math3d.h"
#include "menu.h"
#include "object.h"
#include "scanner.h"
#include "screen.h"
#include "shields.h"
#include "shiploop.h"
#include "sounds.h"
#include "sttng.h"
#include "tactics.h"
#include "texture.h"
#include "trace.h"
#include "units.h"
#include "util.h"
#include "weapons.h"
#include "space_env.h"
#include "tactical_controls.h"
#include "string_casts.h"
#include "cues.h"
#include "space_view.h"
#include "object_codes.h"
#include <stddef.h>
#define STEERING_SAMPLES 24
#define LONGEST_NAME 10
#define SHIP_TRAIL 30                    /**< places cleared: all but the last of the 31 */
#define SHIELD_FRAME_DELAY 72            /**< a quarter of a second */
#define MOST_MODELS 3
#define SHIP_NAME_LENGTH 25
#define SMALL_ON_SCREEN 20               /**< pixels: a target smaller than this gets a mark round it */
#define SHIP_SLOTS 8
#define MARKER_SCALE 10                  /**< units of space in one of the scripts' places */
#define STATION_STRENGTH 50
#define NORMAL_STRENGTH 100             /**< percent */
#define MODEL_LODS 3                    /**< levels of detail of a ship model */
#define BATTLE_SCRIPTS 0x10             /**< CombatShip::scripts */
#define MODEL_COUNT 11
/* Three objects of battle 0x34 ("Chodak" and two of "Probe"): ships that are not blown up at the start. */
#define BATTLE_ALIEN_SHIP 0x103401
#define BATTLE_PROBE_A 0x103405
#define BATTLE_PROBE_B 0x103406
struct Model;
struct Object3D;
/** What geoload_classify_combat_model returns for a model that is not a ship (else a ShipClass)... */
enum { MODEL_UNKNOWN = -1, MODEL_MARKER = -2 };
/** What the ships of the different classes have, as geoload_classify_combat_model sets it. */
#define FULL_ENTERPRISE (SHIP_HAS_PHASERS | SHIP_HAS_TORPEDOES | SHIP_HAS_DAMAGE_PICTURES | SHIP_HAS_DEBRIS_MODELS | SHIP_HAS_TACTICS | SHIP_HAS_FAR_MODEL)
#define FULL_WARSHIP (FULL_ENTERPRISE | SHIP_HAS_CLOAK)
#define FULL_MOTHER (FULL_WARSHIP & ~SHIP_HAS_FAR_MODEL)
#define FULL_PROBE (SHIP_HAS_PHASERS | SHIP_HAS_TORPEDOES | SHIP_HAS_FAR_MODEL)
/** ...and the flags it gives the markers. */
enum { MARKER_EXIT = 0x10000, MARKER_WARP = 0x20000, MARKER_ENTER = 0x40000 };

extern char explosion_board_name[];
extern char shield_model_name[];
extern char *g_ship_names[];  /**< DOS 0x167ff0 */
extern char *g_text_shield_spr;  /**< DOS 0x168074 */
extern char *g_text_phaser_spr;  /**< DOS 0x168078 */
extern char *g_text_photon_spr;  /**< DOS 0x16807c */
extern char *g_text_phaser_mac;  /**< DOS 0x168080 */
extern char *g_text_photon_mac;  /**< DOS 0x168084 */

/** The tactical and engineering screens are to be drawn again. [asm] (DOS 0x210e04) */
extern char g_space_redraw;  /**< DOS 0x210e04 */

/** While set, anim_tactical_battle_on and anim_tactical_battle_off do nothing. [asm] (DOS 0x210d54) */
extern char g_fight_state_held;  /**< DOS 0x210d54 */

/** Space effect mode passed to fx_set_alert_level; 4 = none. [inf] (DOS 0x210d5c) */
extern int g_alert_level;  /**< DOS 0x210d5c */

/** Target/selection id, 0xffffffff = none. [inf] (DOS 0x166430) */
extern int g_space_target_id;  /**< DOS 0x166430 */

/** Cleared during space initialisation. [inf] (DOS 0x210e08) */
extern int g_space_view_scale;  /**< DOS 0x210e08 */

/** Non-zero while ship explosions need updating. [inf] (DOS 0x167f90) */
extern char g_ship_explosion_active;  /**< DOS 0x167f90 */

/** Flag required (with Combat +4 set) before the space menu is drawn. [inf] (DOS 0x167f91) */
extern byte g_space_menu_enabled;  /**< DOS 0x167f91 */


/** Byte flag set when the menu needs redrawing. [inf] (DOS 0x210d95) */
extern char g_tactic_unlocked;  /**< DOS 0x210d95 */

/** Base render flags for combat ship models (second model ORs 0x3b00). [inf] (DOS 0x211388) */
extern int g_combat_model_render_flags;  /**< DOS 0x211388 */


/** The effects a type of ship has files of its own for: their names begin with its letter. */
struct ShipTypeEffects {
  char letter;                   /**< +0x00 */
  char _pad01[3];
  unsigned int own;              /**< +0x04 OWN_* bits */
};
#define OWN_SHIELD_PICTURES 1
#define OWN_PHASER_PICTURES 2
#define OWN_TORPEDO_PICTURES 4
#define OWN_PHASER_SOUND 8
#define OWN_TORPEDO_SOUND 0x10
extern ShipTypeEffects g_ship_type_effects[];  /**< DOS 0x16801c */

/** Per-ship-class counters decremented when an instance is skipped. [inf] (DOS 0x21138c) */
extern int g_combat_ship_counts[13];  /**< DOS 0x21138c */

/** First letter of the names of a cheat's ship: 'B' to 'I' for the eight cheats, 0 for the usual ships. */
extern signed char g_cheat_ship_letter;  /**< DOS 0x211400 */

/** Non-zero when a ship selection is active in the space screen. [inf] (DOS 0x167f94) */
extern int g_space_selection_active;  /**< DOS 0x167f94 */

/** Non-zero when the target selection box is valid. [inf] (DOS 0x236a08) */
extern "C" int g_dirty;  /**< DOS 0x236a08 */

/** Target selection box right edge. [inf] (DOS 0x236a00) */
extern "C" int g_dirty_x1;  /**< DOS 0x236a00 */

/** Target selection box left edge. [inf] (DOS 0x2369fc) */
extern "C" int g_dirty_x0;  /**< DOS 0x2369fc */

/** Target selection box bottom edge. [inf] (DOS 0x2369f8) */
extern "C" int g_dirty_y1;  /**< DOS 0x2369f8 */

/** Target selection box top edge. [inf] (DOS 0x236a04) */
extern "C" int g_dirty_y0;  /**< DOS 0x236a04 */

/** List of sprites loaded for the combat screen (freed with mem_free). [inf] (DOS 0x211384) */
extern ListNode *g_geoload_sprites;  /**< DOS 0x211384 */


#define WORLD_UNITS_PER_CELL 10.0f   /**< world units per tactical-map cell */
extern int g_billboard_count; /**< DOS 0x2113c0. Live billboard count used to choose resource suffixes. */

/** @brief Loads the shield flash animation of a ship.
 *  @note Mac TrekGame.ppc: 0x14e8c8.
 *  @note DOS VA 0x93a0d, 122 bytes. */
void geoload_load_shield_animation(CombatShip *ship,char *file_name)

{
  ship->shield_bubble->source = anim_load(file_name);
  ship->shield_bubble->source->frame_delay = 0;
  if (ship->shield_bubble->source != 0) {
    ship->shield_bubble->source->decompress_frames(size_t("SHIELD"));
    ship->shield_bubble->source->frame_delay = SHIELD_FRAME_DELAY;
  }
  return;
}

/** @brief Frees the animation of the ship's model.
 *  @note DOS VA 0x93a87, 52 bytes. */
void geoload_free_ship_animation(CombatShip *ship)

{
  if (ship->shield_bubble->source != 0) {
    ship->shield_bubble->source->free_frames();
  }
  return;
}

/** Distance cutoffs for a ship's near and far geometry. */
struct ShipModelRanges {
  unsigned int near_range;
  unsigned int far_range;
};

/** File names, loaded geometry, and resource decisions for one ship load. */

extern const ShipModelRanges ship_model_ranges[]; /* DOS 0x167f98 */
extern const int ship_default_speed[];            /* DOS 0x16808c */
/** Create a combat ship, load its models and effects, and attach its tactics program.
 *  @note DOS VA 0x93ac8, 2865 bytes. */
CombatShip *geoload_create_combat_ship(int ship_type, uint load_flags, char *tactics_filename, int shield_variant)
{
  Vec3f *dimensions;
  char far_material_name[16];
  char near_material_name[16];
  char effect_name[20];
  int model_count;
  ObjectRec *models;
  CombatShip *entity;
  char far_mesh_name[16];
  char near_mesh_name[16];
  char damage_name[16];
#if defined(FIX_1995_BUGS)
  char default_tactics[16];   /* used after the block that the original declares it in */
#endif
  Model *mesh;
  MaterialLib *material_table;

  model_count = 1;
  if ((ship_type <= -1) || (ship_type >= MODEL_COUNT)) {
    FATAL_ERROR("Unkown ship type", "..\\space\\geoload.cpp", 0x16e);
  }
  strcpy(near_material_name,g_ship_names[ship_type]);
  strcpy(far_material_name,g_ship_names[ship_type]);
  strcpy(near_mesh_name,g_ship_names[ship_type]);
  strcpy(far_mesh_name,g_ship_names[ship_type]);
  strcpy(damage_name,g_ship_names[ship_type]);
  strcat(near_material_name,".mtl");
  strcat(far_material_name,".mtr");
  strcat(near_mesh_name,".3dv");
  strcat(far_mesh_name,".3dr");
  strcat(damage_name,".dmg");
  if (ship_type == SHIP_BX) {
    if (g_cheat_ship_letter) {
      near_material_name[0] = g_cheat_ship_letter;
    }
  }
  if (tactics_filename == 0 && (load_flags & SHIP_HAS_TACTICS ? 1 : 0)) {
#if !defined(FIX_1995_BUGS)
    char default_tactics[16];
#endif

    strcpy(default_tactics,g_ship_names[ship_type]);
    strcat(default_tactics,".bin");
    tactics_filename = default_tactics;
  }
  entity = (CombatShip *)(mem_alloc(sizeof(CombatShip),"ENTITY","..\\space\\geoload.cpp",0x18b));
  if (entity == (CombatShip *)(char *)0x0) {
    FATAL_ERROR("Could not create entity.", "..\\space\\geoload.cpp", 0x18c);
  }
  strcpy(entity->name,g_ship_names[ship_type]);
  entity->model = &entity->placed_model;
  /* Load the near mesh and an optional far mesh into the model table. */
  models = (ObjectRec *)(mem_alloc(4 * sizeof(ObjectRec),"OBJLIST","..\\space\\geoload.cpp",0x194));
  mesh = model_load(near_mesh_name);
  if (mesh == 0x0) {
    FATAL_ERROR("Can not load object file!", "..\\space\\geoload.cpp", 0x19f);
  }
  models[0].distance = ship_model_ranges[ship_type].near_range;
  models[0].draw_flags = g_combat_model_render_flags;
  models[0].model = mesh;
  if (load_flags & SHIP_HAS_FAR_MODEL ? 1 : 0) {
    mesh = model_load(far_mesh_name);
  }
  else {
    mesh = 0x0;
  }
  if (mesh == 0) {
    models[1].distance = DRAWN_TO_THE_END;
    models[1].draw_flags = g_combat_model_render_flags | RENDER_FAR;
    models[1].model = models[0].model;
    models[2].distance = 0;
    models[2].draw_flags = 0;
    models[2].model = 0;
    model_count = 2;
  }
  else {
    models[1].distance = ship_model_ranges[ship_type].far_range;
    models[1].draw_flags = g_combat_model_render_flags;
    models[1].model = mesh;
    models[2].distance = DRAWN_TO_THE_END;
    models[2].draw_flags = g_combat_model_render_flags | RENDER_FAR;
    models[2].model = mesh;
    models[3].distance = 0;
    models[3].draw_flags = 0;
    models[3].model = 0;
    model_count = MOST_MODELS;
  }
  entity->model->lods = models;
  material_load(entity->model->lods->model,near_material_name);
  if (model_count >= 2) {
    if (load_flags & SHIP_HAS_FAR_MODEL ? 1 : 0) {
      material_load(entity->model->lods[1].model,far_material_name);
    }
    else {
      material_load(entity->model->lods[1].model,near_material_name);
    }
  }
  if (model_count == MODEL_LODS) {
    material_load(entity->model->lods[2].model,far_material_name);
  }
  if (load_flags & SHIP_HAS_DAMAGE_PICTURES ? 1 : 0) {
    material_table = material_lib_find(near_material_name);
    entity->material_count = material_table->count;
    entity->damage_effects = fx_load_damage_textures(damage_name);
  }
  else {
    entity->material_count = 0;
  }
  /* Initialize motion, targeting, and combat timers in the entity record. */
  entity->ship_class = ship_type;
  entity->motion.velocity.x = 0.0f;
  entity->motion.velocity.y = 0.0f;
  entity->motion.velocity.z = 0.0f;
  entity->motion.desired_speed = 0.0f;
  entity->motion.max_speed = ship_default_speed[ship_type];
  entity->motion.default_speed = ship_default_speed[ship_type];
  entity->motion.speed = 0.0f;
  entity->motion.unused_zeros[0] = 0;
  entity->motion.unused_zeros[1] = 0;
  entity->motion.unused_zeros[2] = 0;
  entity->motion.unused_zeros[3] = 0;
  entity->motion.last_update_tick = 0;
  entity->waypoint.x = 0.0f;
  entity->waypoint.y = 0.0f;
  entity->waypoint.z = 0.0f;
  entity->has_waypoint = 0;
  entity->morph_step = 0;
  entity->morph_tick = 0;
  entity->think_count = 0;
  memset(&entity->explode_tick,0,offsetof(CombatShip,morph_step) - offsetof(CombatShip,explode_tick));   /* all the timers */
  entity->motion.unused_zero = 0;
  memset(entity->trail,0,SHIP_TRAIL * sizeof(ShipPose));
  memset(entity->steering_samples,0,STEERING_SAMPLES * sizeof(float));
  entity->destroyed = 0;
  dimensions = &entity->model->lods->model->centre;
  entity->radius = MAX(MAX(dimensions->x, dimensions->y), dimensions->z);
  entity->dimensions.x = dimensions->x;
  entity->dimensions.y = dimensions->y;
  entity->dimensions.z = dimensions->z;
  gl_ship_create(entity);
  if (entity->systems == 0) {
    FATAL_ERROR("Couldn\'t create ship system.\n", "..\\space\\geoload.cpp", 0x223);
  }
  entity->systems->link_gauges();
  entity->explosion = geoload_create_billboard(explosion_board_name);
  if (entity->explosion == 0) {
    FATAL_ERROR("couldn\'t create billboard\n", "..\\space\\geoload.cpp", 0x22a);
  }
  strcpy(effect_name,g_text_shield_spr);
  if ((g_ship_type_effects[ship_type].own & OWN_SHIELD_PICTURES) != 0) {
    effect_name[0] = g_ship_type_effects[ship_type].letter;
  }
  /* Insert the ship-specific variant into the shield model resource name. */
  {
    char *shield_model = shield_model_name;
    shield_model[7] = shield_variant + '1';
    entity->shield_bubble = geoload_create_billboard(shield_model);
    if (entity->shield_bubble == 0) {
      FATAL_ERROR("couldn\'t create shield\n", "..\\space\\geoload.cpp", 0x23e);
    }
  }
  geoload_load_shield_animation(entity,effect_name);
  strcpy(effect_name,g_text_photon_spr);
  if ((g_ship_type_effects[ship_type].own & OWN_TORPEDO_PICTURES) != 0) {
    effect_name[0] = g_ship_type_effects[ship_type].letter;
  }
  if (load_flags & SHIP_HAS_TORPEDOES ? 1 : 0) {
    weapons_load_torpedo(entity,effect_name);
  }
  strcpy(effect_name,g_text_phaser_spr);
  if ((g_ship_type_effects[ship_type].own & OWN_PHASER_PICTURES) != 0) {
    effect_name[0] = g_ship_type_effects[ship_type].letter;
  }
  if (load_flags & SHIP_HAS_PHASERS ? 1 : 0) {
    weapons_load_phasers(entity,effect_name);
  }
  if ((tactics_filename != 0x0) && (*tactics_filename != '\0')) {
    tactics_attach(entity,tactics_filename);
  }
  strncpy((char *)entity->systems,g_ship_names[ship_type],SHIP_NAME_LENGTH);
  entity->flags = load_flags;
  if (entity->flags & SHIP_FRIENDLY ? 1 : 0) {
    mono_print("Looks friendly. (%s)\n",entity);
  }
  if (ship_type == SHIP_ENTERPRISE) {
    entity->view_flags = CAMERA_SHIP_PLAYER;
  }
  else {
    entity->view_flags = CAMERA_SHIP_OTHER;
  }
  entity->object = 0;
  memset(entity->scripts,0,sizeof(entity->scripts));
  strcpy(effect_name,g_text_phaser_mac);
  if ((g_ship_type_effects[ship_type].own & OWN_PHASER_SOUND) != 0) {
    effect_name[0] = g_ship_type_effects[ship_type].letter;
  }
  entity->phaser_sound = sound_load_sample(effect_name,0,0);
  strcpy(effect_name,g_text_photon_mac);
  if ((g_ship_type_effects[ship_type].own & OWN_TORPEDO_SOUND) != 0) {
    effect_name[0] = g_ship_type_effects[ship_type].letter;
  }
  entity->torpedo_sound = sound_load_sample(effect_name,0,0);
  if (ship_type == SHIP_MOTHER) {
    fx_morph_reset(entity);
  }
  return entity;
}

#if defined(FIX_1995_BUGS)
#include "audio_channel.h"
extern AudioChannel g_unit_audio_slots[3];  /**< DOS 0x164be4 */

/** The Enterprise is still among the ships of the battle. */
static bool geoload_player_is_here(void)
{
  for (int i = 0; i < g_combat_state->ship_count; i++) {
    if (g_combat_state->ships[i] == g_combat_state->player) return g_combat_state->player != 0;
  }
  return false;
}
/** The original leaves a sound in its channel when it frees it with its ship, and stops it later. */
static void geoload_forget_sound(AudioSample *sound)
{
  for (int i = 0; i < 3; i++) {
    if (g_unit_audio_slots[i].sample == sound) g_unit_audio_slots[i].sample = 0;
  }
}
#else
#define geoload_forget_sound(sound)
#endif

/** @brief Removes a ship from the battle and frees what no other ship uses.
 *  @note DOS VA 0x945f9, 1483 bytes. */
void geoload_remove_ship(CombatShip *ship)
{
  uint i;
  uint idx;
  int enemies_left;
  int shared;
  int unused;

  enemies_left = 0;
  shared = 0;
  unused = 0;
  if (ship != 0) {
    idx = -1;
    for (i = 0; i < g_combat_state->ship_count; i++) {
      if (g_combat_state->ships[i] == ship) {
        idx = i;
        break;
      }
    }
    scanner_clear_flag(ship->slot);
    if (idx != -1) {
      if (ship->object != 0) {
        ship->object->unload();
      }
      ship->object = 0;
      if (idx < g_combat_state->ship_count - 1U) {
        for (i = idx; i < g_combat_state->ship_count - 1U; i++) {
          g_combat_state->ships[i] = g_combat_state->ships[i + 1];
        }
      }
      --g_combat_state->ship_count;
      g_combat_state->ships[g_combat_state->ship_count] = 0;
      --g_combat_ship_counts[ship->ship_class];
      if (g_combat_ship_counts[ship->ship_class] != 0) {
        shared = 1;
      }
      if (g_combat_state->ship_count > 1) {
        for (i = 0; i < g_combat_state->ship_count; i++) {
          if ((!(g_combat_state->ships[i]->flags & SHIP_FRIENDLY) ? 1 : 0) && g_combat_state->ships[i]->ship_class != SHIP_ENTERPRISE) {
            enemies_left = 1;
            break;
          }
        }
      }
      if (enemies_left == 0) {
        g_combat_state->target = 0;
#if defined(FIX_1995_BUGS)
        /* space_combat_close removes the Enterprise first.  The original then goes on writing into its freed record. */
        if (ship->ship_class != SHIP_ENTERPRISE && !geoload_player_is_here()) {
          if (g_combat_state->player != 0 && !g_mono_modal_flag) {
            fx_set_alert_level_quiet(0);
            audio_cue_schedule(CUE_GREEN_ALERT,SECONDS(5),0);
          }
        }
        else
#endif
        if (ship->ship_class != SHIP_ENTERPRISE && g_combat_state->player != 0 && !g_mono_modal_flag) {
          ShipSteering *motion = &g_combat_state->player->motion.steering;
          Angles *turn = (Angles *)&motion->axis;
          motion->throttle = 0.0f;
          g_combat_state->player->motion.desired_speed = 0.0f;
          g_combat_state->player->has_waypoint = 0;
          g_combat_state->player->autopilot = 0;
          g_combat_state->player->target = 0;
          turn->yaw = 0;
          turn->pitch = 0;
          turn->roll = 0;
          motion->decay_mode = 1;
          fx_set_alert_level_quiet(0);
          audio_cue_schedule(CUE_GREEN_ALERT,SECONDS(5),0);
        }
      }
#if defined(FIX_1995_BUGS)
      else if (!geoload_player_is_here()) {
        /* The Enterprise was destroyed (the original reads the target at address 0x548) or freed first. */
      }
#endif
      else if (g_combat_state->player->target == ship || g_combat_state->player->target == 0) {
        if (g_combat_state->player->destroyed == 0 && ship->ship_class != SHIP_ENTERPRISE) {
          anim_select_target(g_combat_state->player);
        }
      }
      if (ship->ship_class != SHIP_ENTERPRISE) {
        ship->systems->unlink_gauges();
        ship->systems->free_systems();
      }
      else {
        ship->systems->unlink_gauges();
      }
      ship->systems = 0;
      camera_remove_ship(ship);
      texture_grid_erase_ship(ship);
      if (ship->explosion->animation != 0) {
        texture_anim_free(ship->explosion->animation);
      }
      ship->explosion->animation = 0;
      if (ship->damage_effects != 0) {
        ship->damage_effects->free_textures(shared);
      }
      ship->damage_effects = 0;
      geoload_free_ship_animation(ship);
      if (ship->explosion != 0) {
        geoload_free_billboard(ship->explosion,shared);
      }
      ship->explosion = 0;
      if (ship->shield_bubble != 0) {
        geoload_free_billboard(ship->shield_bubble,shared);
      }
      ship->shield_bubble = 0;
      if (ship->phaser_sound != 0) {
        geoload_forget_sound(ship->phaser_sound);
        sound_free_sample(ship->phaser_sound);
      }
      if (ship->torpedo_sound != 0) {
        geoload_forget_sound(ship->torpedo_sound);
        sound_free_sample(ship->torpedo_sound);
      }
      if ((ship->flags & SHIP_HAS_TORPEDOES) ? 1 : 0) {
        weapons_free_torpedo_model(ship,shared);
      }
      if ((ship->flags & SHIP_HAS_PHASERS) ? 1 : 0) {
        weapons_free_phasers(ship,shared);
      }
      tactics_detach(ship);
      if (ship->model != 0 && shared == 0) {
        model_release(ship->model->lods->model);
      }
      else {
        mono_print("Instance skipped.\n");
      }
      mem_free(ship->model->lods,"..\\space\\geoload.cpp",0x34b);
      if (g_combat_state->ship_count <= 1) {
        g_combat_state->target = 0;
        g_fight_state_held = 0;
        anim_tactical_battle_off();
        g_fight_state_held = 1;
      }
      else if (g_combat_state->ship_count == 2) {
        if (g_combat_state->ships[1]->ship_class == SHIP_SHUTTLE) {
          g_fight_state_held = 0;
          anim_tactical_battle_off();
          g_fight_state_held = 1;
        }
      }
      if (ship->ship_class == SHIP_BX) {
        if (g_cheat_ship_letter != (signed char)0) {
          g_cheat_ship_letter = 0;
        }
      }
      mem_free(ship,"..\\space\\geoload.cpp",0x365);
    }
  }
}

/** @brief Puts a ship at a position and moves its 3D object and its shield object there.
 *  @note Mac TrekGame.ppc: 0x1440b0.
 *  @note DOS VA 0x94bc4, 109 bytes. */
void geoload_place_ship(CombatShip *ship,Vec3f *position)

{
  ship->motion.position.x = position->x;
  ship->motion.position.y = position->z;
  ship->motion.position.z = position->y;
  vec_to_renderer(&ship->model->pos,position);
  vec_to_renderer(&ship->explosion->object->pos,position);
  return;
}

/** @brief Sets a ship's angles and passes them to its model.
 *  @note DOS VA 0x94c31, 82 bytes. */
void geoload_set_ship_angles(CombatShip *ship,int angle_x,int angle_y,int angle_z)

{
  ship->motion.angles.yaw = angle_x;
  ship->motion.angles.pitch = angle_y;
  ship->motion.angles.roll = angle_z;
  object_set_angles(ship->model,angle_x,angle_y,angle_z);
  return;
}

/** @brief Runs one frame of a ship in combat: pickups, power, detonation countdown, destruction, then its position on the display.
 *  @note DOS VA 0x94c83, 982 bytes. */
void geoload_update_ship(CombatShip *ship)

{
  int x1;
  int y1;
  int cx;
  int x2;
  int y2;
  int cy;
  int is_cloak9;

  if (ship->destroyed == 0) {
    if (ship->ship_class == SHIP_STARBASE) {
      menu_update_pickup(ship);
    }
    if (ship->systems != 0) {
      ship->systems->update_power();
    }
    if (ship->explode_tick != 0) {
      fx_detonation_countdown(ship);
    }
    if (ship->cutscene_tick != 0) {
      if (ship->cutscene_tick < g_game_clock) {
        fx_ship_destroyed(ship);
      }
    }
    if ((ship->think_count & 10) == 0) {
      flight_update_max_speed(ship);
    }
    if (ship->think_count >= 100) {
      ship->think_count = 0;
    }
    if (ship->ship_class == SHIP_ENTERPRISE) {
      if ((g_space_env->delegate_on != (signed char)'\0') && (!!g_tactic_unlocked)) {
        ai_update_combat_tactics(ship);
      }
      else {
        if (ship->target == 0) {
          anim_select_target(ship);
        }
        if ((signed char)ship->autopilot != (signed char)'\0') {
          if (ship->tactics != 0) {
            ship->tactics->run_script();
          }
        }
      }
    }
    else {
      if (ship->ship_class == SHIP_MOTHER) {
        if ((ship->flags & SHIP_MORPHING) != 0) {
          is_cloak9 = 1;
        } else {
          is_cloak9 = 0;
        }
        if (is_cloak9 != 0) {
          fx_morph_step(ship,0);
        }
      }
      ai_update_combat_tactics(ship);
    }
    texture_avoid_collision(ship);
    if (ship->cloak_step != 0) {
      fx_update_cloak(ship);
    }
    if ((ship->cloak_level != CLOAK_FULL) && (g_ui_mode == SCREEN_TACTICAL)) {
      fx_apply_damage_textures(ship);
      object_draw(ship->model);
      fx_restore_textures(ship);
      if (((ship == g_combat_state->target) && (g_space_selection_active != 0)) && (!!g_space_menu_enabled)) {
        if (g_dirty != 0 && g_space_view_scale == 0) {
          cx = g_dirty_x1 - g_dirty_x0;
          cy = g_dirty_y1 - g_dirty_y0;
          if (cx < SMALL_ON_SCREEN && cy < SMALL_ON_SCREEN) {
            cx = g_dirty_x0 + ((cx >> 1) + g_space_view.left);
            cy = g_dirty_y0 + ((cy >> 1) + g_space_view.top);
            if (g_space_view.left + 10 < cx && cx < g_space_view.right - 10) if (g_space_view.top + 10 < cy && cy < g_space_view.bottom - 10) {
              x1 = cx - 2;
              y1 = cy - 2;
              x2 = cx + 2;
              y2 = cy + 2;
              screen_draw_vline(x1,y1,y2,ship->marker_color);
              screen_draw_vline(x2,y1,y2,ship->marker_color);
              screen_draw_hline(y1,x1,x2,ship->marker_color);
              screen_draw_hline(y2,x1,x2,ship->marker_color);
            }
          }
        }
        else {
          if (g_dirty == 0) {
            menu_draw_target_arrow();
          }
        }
      }
    }
    else {
      if (ship->cloak_level == CLOAK_FULL) {
        fx_cloak_expire(ship);
      }
    }
    if ((signed char)ship->exploding != (signed char)'\0') {
      fx_explosion_step(ship);
    }
    if ((signed char)ship->shield_shown != (signed char)'\0') {
      shields_update(ship);
    }
    if (ship->beams_firing != 0) {
      weapons_beams_update(ship);
    }
  }
  return;
}

/** @brief Selects an eligible combat target by slot and updates the camera.
 *  @note DOS VA 0x95059, 307 bytes. */
CombatShip *geoload_select_target(int slot)

{
  if (slot >= g_combat_state->ship_count) {
    return 0;
  }
  else {
    if (g_combat_state->ships[slot]->ship_class == SHIP_ENTERPRISE) {
      return 0;
    }
    else if (g_combat_state->ships[slot]->destroyed != 0) {
      return 0;
    }
    else {
      if (!!texture_ship_is_cloaked(g_combat_state->ships[slot])) {
        return 0;
      }
      else {
        if (g_combat_state->target != 0) {
          g_combat_state->target->view_flags = CAMERA_SHIP_OTHER;
        }
        g_combat_state->ship_slot = slot;
        g_combat_state->target =
             g_combat_state->ships[slot];
        g_combat_state->target->view_flags = CAMERA_SHIP_TARGET;
        camera_bind_scanner_ship(g_combat_state->target);
        if (g_combat_state->player != 0) {
          g_combat_state->player->target =
               g_combat_state->target;
        }
        return g_combat_state->target;
      }
    }
  }
}

/** @brief True when more than one ship of type type is alive.
 *  @note DOS VA 0x9518c [asm]. */
bool geoload_type_has_several(int type)

{
  return g_combat_ship_counts[type] > 1;
}


/** @brief Steps through the active combat targets and clears the selection if none qualify.
 *  @note DOS VA 0x951c1, 215 bytes. */
CombatShip *geoload_cycle_target(int direction)

{
  CombatShip *selected_ship;
  int slot;
  int attempts;

  selected_ship = 0;
  slot = g_combat_state->ship_slot;
  attempts = 0;
  do {
    slot = slot + direction;
    if (slot >= g_combat_state->ship_count) {
      slot = 0;
    }
    else if (slot < 0) {
      slot = g_combat_state->ship_count;
    }
    if (g_combat_state->ships[slot] != 0) {
      selected_ship = geoload_select_target(slot);
    }
    attempts++;
  } while ((selected_ship == 0) && (attempts <= SHIP_SLOTS));
  if (selected_ship == 0) {
    g_combat_state->target = 0;
    g_space_env->sensors->left_image = 0;
    g_space_env->sensors->right_image = 0;
    g_space_redraw = 1;
  }
  return selected_ship;
}

/** @brief Loads a textured panel that faces the camera */
ShipBillboard *geoload_create_billboard(char *name)

{
  signed char model_file [16];
  signed char material_file [16];
  ShipBillboard *board;
  ObjectRec *levels;
  Model *model;
  
  if (strcmp(name,"bboard") == 0) {
    mono_print("base_name\n");
#if defined(FIX_1995_BUGS)
    /* The shields' and most explosions' boards are only counted when they go, so the letter came from below 'a'. */
    if (g_billboard_count < 0 || g_billboard_count >= 26) g_billboard_count = 0;
#endif
    *name = g_billboard_count + 'a';
    g_billboard_count = g_billboard_count + 1;
  }
  strcpy(material_file,name);
  strcpy(model_file,name);
  strcat(material_file,".mtl");
  strcat(model_file,".3dv");
  board = (ShipBillboard *)mem_alloc(sizeof(ShipBillboard),"board","..\\space\\geoload.cpp",0x48a);
  if (board == 0x0) {
    FATAL_ERROR("Could not create entity.", "..\\space\\geoload.cpp", 0x48c);
  }
  board->object = (Object3D *)((intptr)board + offsetof(ShipBillboard, placed));
  model = model_load((char *)model_file);
  if (model == 0x0) {
    mem_free(board,"..\\space\\geoload.cpp",0x494);
    lib3d_shutdown();
    FATAL_ERROR("Can not load object file!", "..\\space\\geoload.cpp", 0x496);
  }
  levels = (ObjectRec *)(mem_alloc(2 * sizeof(ObjectRec),"OBJLIST","..\\space\\geoload.cpp",0x49b));
  levels->distance = DRAWN_TO_THE_END;
  levels->draw_flags = RENDER_FACE_LIGHT | RENDER_NO_LIGHT;
  levels->model = model;
  levels[1].distance = 0;
  levels[1].draw_flags = 0;
  levels[1].model = model;
  board->object->lods = levels;
  board->source = 0;
  board->animation = 0;
  material_load(board->object->lods->model,(char *)material_file);
  board->position.x = 0.0f;
  board->position.y = 0.0f;
  board->position.z = 0.0f;
  board->velocity.x = 0.0f;
  board->velocity.y = 0.0f;
  board->velocity.z = 0.0f;
  board->hit_position = 0;
  board->appear_tick = 0;
  return board;
}

/** @brief Frees a billboard instance and updates the live billboard count.
 *  @note DOS VA 0x95500. */
void geoload_free_billboard(ShipBillboard *billboard,int keep_geometry)

{
  if (billboard != 0) {
    if (billboard->animation != 0) {
      texture_anim_free(billboard->animation);
    }
    billboard->animation = 0;
    if (keep_geometry == 0) {
      model_release(billboard->object->lods->model);
    }
    --g_billboard_count;
    mem_free(billboard->object->lods,"..\\space\\geoload.cpp",0x4d5);
    mem_free(billboard,"..\\space\\geoload.cpp",0x4d6);
  }
  return;
}

/** @brief Creates the battle and reads the object tables of the combat world. */
void geoload_create_combat(void)

{
  
  if (g_combat_state != 0x0) {
    mem_free(g_combat_state,"..\\space\\geoload.cpp",0x4e9);
  }
  g_combat_state = (Combat *)(mem_alloc(sizeof(Combat),"combat","..\\space\\geoload.cpp",0x4eb));
  if (g_combat_state == 0x0) {
    FATAL_ERROR("Out of memory.", "..\\space\\geoload.cpp", 0x4ec);
  }
  if (g_geoload_sprites != 0) {
    lists_free(g_geoload_sprites, (ListRelease)mem_free);
    g_geoload_sprites = 0x0;
  }
  g_geoload_sprites = screen_load_world_tables(WORLD_COMBAT);
  if (g_geoload_sprites == 0) {
    FATAL_ERROR("Combat world not found in current beast data.", "..\\space\\geoload.cpp", 0x4f7);
  }
  g_combat_state->unused_marker = -1;
  g_combat_state->enter_marker = 0;
  g_combat_state->exit_marker = 0;
  g_combat_state->warp_marker = 0;
  return;
}

/** @brief Frees the battle and its list of sprites.
 *  @note DOS VA 0x956e6, 109 bytes. */
void geoload_free_combat(void)

{
  if ((g_combat_state != 0) && (g_geoload_sprites != 0)) {
    lists_free(g_geoload_sprites, (ListRelease)mem_free);
    g_geoload_sprites = 0x0;
    mem_free(g_combat_state,"..\\space\\geoload.cpp",0x50b);
    g_combat_state = 0x0;
    g_cheat_ship_letter = 0;
  }
  return;
}

/** Screen records, ship placement, and camera dimensions used during a combat load. */

// Separate DOS constants preserve the two heading conversions.
#define ENTERPRISE_HEADING_DEGREES 360.0
#define ENTERPRISE_HEADING_UNITS 16384.0
#define COMBAT_DIMENSION_COUNT 3.0
#define COMBAT_EFFECT_SCALE 412.667
#define SHIP_HEADING_DEGREES 360.0
#define SHIP_HEADING_UNITS 16384.0
#define COMBAT_CAMERA_SCALE 10.0f
#define COMBAT_CAMERA_EXTENT 2.0f
#define COMBAT_HULL_DIVISOR 100.0


/** Loads the combat screen's ships, mission markers, and initial camera.
 *  @note DOS VA 0x95753, 2836 bytes.
 */
void geoload_load_combat_screen(int room_id)
{
  unsigned int object_index;
  float effect_scale;
  WorldScreen *screen;
  ListNode *screen_node;
  Vec3f *dimensions;
  float camera_offset;
  Vec3f camera;
  int found;
  int ship_type;
  int ship_flags;
  int object_count;
  int ship_count;
  int slot;
  int heading;
  char *scanner_sample;
  char *tactics;
  CombatShip *entity;

  found = 0;
  ship_flags = 0;
  object_count = 0;
  ship_count = 0;
  slot = 0;
  g_space_target_id = room_id;
  if ((g_combat_state != 0) && (g_geoload_sprites != 0)) {
    memset(g_combat_ship_counts,0,sizeof(g_combat_ship_counts));
    for (screen_node = g_geoload_sprites; screen_node != 0;
        screen_node = screen_node->next) {
      screen = (WorldScreen *)screen_node->data;
      if (screen->screen == room_id) {
        found = 1;
        break;
      }
    }
    if (found == 0) {
      char decimal_room_id[8];

      mono_print("Screen %d not found!\n");
      mono_print("Steve... USE HEX!!!\n");
      sprintf(decimal_room_id,"%d",room_id);
      sscanf(decimal_room_id,"%x",&room_id);
      for (screen_node = g_geoload_sprites; screen_node != 0;
          screen_node = screen_node->next) {
        screen = (WorldScreen *)screen_node->data;
        if (screen->screen == room_id) {
          found = 1;
          break;
        }
      }
      if (found == 0) {
        return;
      }
    }
    g_combat_state->enter_marker = 0;
    g_combat_state->exit_marker = 0;
    g_combat_state->warp_marker = 0;
    if ((int)g_combat_state->ship_count != 0) {
      geoload_update_ship_map_cells();
    }
    scanner_sample = units_control_audio("SCANN.MAC",UNIT_AUDIO_STREAM_LOOP,SPEAKER_SOUND,0,shiploop_get_sound_volume());
    object_count = screen->count;
    g_ship_explosion_active = '\x01';
    for (object_index = 0; object_index < object_count; object_index++) {
      Object *marker;
      int strength_scale;

      ship_flags = 0;
      marker = (Object *)object_find(screen->objects[object_index]);
      ship_type = geoload_classify_combat_model(marker->name,(uint *)&ship_flags);
      if ((int)marker->id == BATTLE_ALIEN_SHIP || (int)marker->id == BATTLE_PROBE_A || (int)marker->id == BATTLE_PROBE_B) {
        g_ship_explosion_active = 0;
      }
      if (ship_type == MODEL_MARKER) {
        if (ship_flags == MARKER_ENTER) {
          ((Combat *)g_combat_state)->enter_marker = marker;
          continue;
        }
        else if (ship_flags == MARKER_WARP) {
          g_combat_state->warp_marker = marker;
          continue;
        }
        else if (ship_flags == MARKER_EXIT) {
          g_combat_state->exit_marker = marker;
          g_vmstate->teamLead = marker;
          continue;
        }
      }
      if (ship_type == MODEL_UNKNOWN || ship_type >= MODEL_COUNT) {
        continue;
      }
          if (!((marker->flags.packed & OBJ_ACTIVE) == 0 ? 1 : 0)) {
            tactics = (char *)geoload_tactics_file(marker);
            if ((-1 < ship_type) && (ship_type < MODEL_COUNT)) {
              g_combat_ship_counts[ship_type] += 1;
            }
            if (ship_type == SHIP_ENTERPRISE) {
              if (g_combat_state->ships[0] != 0) {
                mono_print("Screen %d contains multiple enterprise aliases.\n",room_id);
              }
              else {
                ship_flags = FULL_ENTERPRISE;
                g_combat_state->player = geoload_create_combat_ship(2,ship_flags,tactics,0);
                g_combat_state->player->slot = 0;
                g_combat_state->ships[0] =
                     g_combat_state->player;
                if (marker->spriteId != -1) {
                  heading = marker->spriteId / ENTERPRISE_HEADING_DEGREES * ENTERPRISE_HEADING_UNITS;
                }
                geoload_set_ship_angles(g_combat_state->player,heading,0,0);
                mono_print("Radius: %f\n", g_combat_state->player->radius);
                slot = 0;
              }
            }
            else {
              g_combat_state->target = geoload_create_combat_ship(ship_type,ship_flags,tactics,ship_count);
              g_combat_state->target->slot = ship_count;
              g_combat_state->ships[ship_count] = g_combat_state->target;
              entity = g_combat_state->target;
              effect_scale = (entity->dimensions.x + entity->dimensions.y + entity->dimensions.z) / COMBAT_DIMENSION_COUNT;
              effect_scale = effect_scale / COMBAT_EFFECT_SCALE;
              menu_scale_model(entity->explosion->object,effect_scale);
              menu_scale_model(entity->shield_bubble->object,effect_scale);
              slot = ship_count;
              ai_restore_ship_units(g_combat_state->target);
              switch (ship_type) {
                case SHIP_PROBE:
                  if (g_ship_explosion_active) {
                    sound_cue_play(CUE_SENSED_CHODAK_PROBE,0);
                  }
                  break;
                case SHIP_CHODAK:
                  if (g_ship_explosion_active) {
                    sound_cue_play(CUE_SENSED_CHODAK,0);
                  }
                  break;
                case SHIP_FERENGI:
                  sound_cue_play(CUE_SENSED_FERENGI,0);
                  break;
                case SHIP_GARIDIAN:
                  sound_cue_play(CUE_SENSED_GARIDIAN,0);
                  break;
                case SHIP_KLINGON:
                  sound_cue_play(CUE_SENSED_KLINGON,0);
                  break;
                case SHIP_MOTHER:
                  sound_cue_play(CUE_SENSED_KLINGON,0);
                  break;
                case SHIP_ROMULAN:
                  sound_cue_play(CUE_SENSED_ROMULAN,0);
                  break;
                default:
                  break;
              }
            }
            entity = g_combat_state->ships[slot];
            if (marker->spriteId != -1) {
              heading = marker->spriteId / SHIP_HEADING_DEGREES * SHIP_HEADING_UNITS;
            }
            geoload_set_ship_angles(entity,heading,0,0);
            int coordinate;
            Vec3f position;

            coordinate = marker->x * 10;
            position.x = coordinate;
            coordinate = marker->y * 10;
            position.y = coordinate;
            coordinate = marker->z * MARKER_SCALE;
            position.z = coordinate;
            if (ship_type == SHIP_ENTERPRISE) {
              camera.x = position.x * COMBAT_CAMERA_SCALE;
              camera.y = position.y * COMBAT_CAMERA_SCALE;
              camera.z = position.z * COMBAT_CAMERA_SCALE;
              dimensions = &entity->model->lods->model->centre;
              camera_offset = MAX(MAX(dimensions->x, dimensions->y), dimensions->z) * COMBAT_CAMERA_EXTENT;
            }
            geoload_place_ship(entity,&position);
            if (marker->talk[0]) {
              entity->talk = util_strdup(marker->talk);
            }
            else {
              entity->talk = 0;
            }
            if (marker->state > 0 &&
                marker->state < ALERT_LEVELS + 1) {
              entity->alert_level = marker->state - 1;
              if (slot == 0) {
                fx_set_alert_level(entity->alert_level);
              }
            }
            else if (slot == 0) {
              g_alert_level = 0;
            }
            else {
              entity->alert_level = 0;
            }
            if (marker->layer != -1 &&
                marker->layer != 0) {
              fx_set_cloak_level(entity,CLOAK_FULL);
              entity->countdown_tick = g_game_clock + SECONDS(marker->layer);
              entity->advice_tick = g_game_clock + marker->layer * SECOND_PART(2);
              if (marker->layer < 2) {
                audio_cue_schedule(CUE_SHIP_DECLOAKING,SECONDS(1),0);
              }
            }
            else if (marker->layer == -1 ||
                     marker->layer == 0) {
              entity->cloak_level = 0;
            }
            if (marker->phaser != 0x0) {
              strength_scale = marker->phaser->initial_stun_health;
              effect_scale = strength_scale / COMBAT_HULL_DIVISOR;
              entity->max_strength = (int)(strength_scale * effect_scale);
              entity->strength = 100;
              strength_scale = (unsigned char)marker->phaser->max_health;
            }
            else {
              entity->max_strength = STATION_STRENGTH;
              entity->strength = 100;
              strength_scale = NORMAL_STRENGTH;
            }
            if (ship_type != SHIP_ENTERPRISE) {
              switch (g_difficulty) {
                case DIFFICULTY_EASY:
                  strength_scale >>= 1;
                  break;
                case DIFFICULTY_HARD:
                  strength_scale <<= 1;
                default:
                  break;
              }
              if (strength_scale != NORMAL_STRENGTH) {
                entity->systems->scale_power(UNIT_ANY,strength_scale);
                mono_print("Scaled ship system %d\n",strength_scale);
              }
            }
            if (marker->entries[ENT_LOOK] != 0x0) {
              geoload_set_battle_scripts(entity,marker->entries[ENT_LOOK]);
            }
            entity->systems->report.marker_exit_cursor =
                 marker->exitCursor;
            entity->systems->report.marker_exit_flags =
                 marker->exitFlags;
            entity->object = marker;
            ship_count++;
            sounds_service();
          }
    }
    units_control_audio(scanner_sample,UNIT_AUDIO_STOP_ONE,SPEAKER_SOUND,0,shiploop_get_sound_volume());
    g_combat_state->ship_count = ship_count;
    for (object_index = 1; object_index < ship_count; object_index++) {
      g_combat_state->ships[object_index]->target =
           g_combat_state->player;
    }
    if (g_combat_state->ships[0] == 0) {
      FATAL_ERROR("Screen has no enterprise alias.", "..\\space\\geoload.cpp", 0x680);
    }
    sounds_service();
    palette_set((signed char *)g_combat_state->player->model->lods->model->palette);
    sounds_service();
    g_camera->position.x = camera.x;
    g_camera->position.y = camera.z - camera_offset;
    g_camera->position.z = -camera.y;
    camera_set_position(&g_camera->position);
    g_camera->angle_x = 0;
    g_camera->angle_y = 0;
    g_camera->angle_z = 0;
    camera_set_angles(g_camera->angle_x, g_camera->angle_y, g_camera->angle_z);
    g_camera->mode = 0;
    geoload_print_settings();
    if (g_combat_state->enter_marker != 0) {
      ai_use_object(g_combat_state->enter_marker);
    }
    exit_engage_command(2);
    if (g_space_env->open == 0) {
      unsigned char *shield_indicator;

      for (object_index = 0; object_index < ALERT_LEVELS; object_index++) {
        shield_indicator = (unsigned char *)g_space_env->panels[SPACE_PAGE_OVERVIEW].items[object_index + FIRST_ALERT_BOX].widget;
        *shield_indicator = 0;
      }
      shield_indicator = (byte *)g_space_env->panels[SPACE_PAGE_OVERVIEW].items[g_alert_level + FIRST_ALERT_BOX].widget;
      *shield_indicator = 1;
    }
    if (g_combat_state->player != 0) {
      g_combat_state->player->advice_tick = g_game_clock + SECONDS(3);
    }
  }
  return;
}

/** @brief Copies the 16 battle script entries of a list into a ship.
 *  @note DOS VA 0x96267, 131 bytes. */
void geoload_set_battle_scripts(CombatShip *ship,ListNode *scripts)

{
  ListNode *node;
  uint i;
  
  i = 0;
  for (i = 0; i < BATTLE_SCRIPTS; i++) {
    ship->scripts[i] = 0;
  }
  i = 0;
  for (node = scripts; node != 0x0; node = node->next) {
    if (node->data != 0) {
      ship->scripts[i++] = (MajorOrd *)node->data;
    }
  }
  return;
}

/** @brief Copies every ship's position, in map cells, and its visibility to its map marker.
 *  @note DOS VA 0x962ea, 288 bytes. */
void geoload_update_ship_map_cells(void)

{
  Vec3f pos;
  CombatShip *ship;
  uint i;

  if (g_combat_state != 0x0) {
    for (i = 0; i < g_combat_state->ship_count; i++) {
      ship = g_combat_state->ships[i];
      if (ship != 0) {
        vec_from_renderer(&ship->model->pos,&pos);
        if (ship->object != 0) {
          if (ship->destroyed != 0) {
            ship->object->flags.fields.low &= ~OBJ_ACTIVE;
          }
          else {
            ship->object->flags.fields.low |= OBJ_ACTIVE;
          }
          ship->object->x = pos.x / WORLD_UNITS_PER_CELL;
          ship->object->y = pos.y / WORLD_UNITS_PER_CELL;
          ship->object->z = pos.z / WORLD_UNITS_PER_CELL;
          *&ship->object->dirty = 1;
        }
      }
    }
  }
}

/** @brief Prints the combat settings on the monochrome monitor.
 *  @note DOS VA 0x9640a, 200 bytes. */
void geoload_print_settings(void)

{
  uint i;
  
  if (g_combat_state != 0x0) {
    mono_print("Space combat settings\n\n");
    mono_print("---------------------\n");
    mono_print(" number ships: %d\n",g_combat_state->ship_count);
    mono_print("---------------------\n");
    for (i = 0; i < g_combat_state->ship_count; i++) {
      mono_print("[%d] type:%d name:%s\n",i + 1, g_combat_state->ships[i]->ship_class, g_ship_names[g_combat_state->ships[i]->ship_class]);
    }
  }
  return;
}

/** @brief Classifies a model name and fills the flags used by combat object loading.
 *  @note DOS VA 0x964d2. */
int geoload_classify_combat_model(char *resource_name,uint *object_flags)

{
  if (LONGEST_NAME < strlen(resource_name)) {
    resource_name[10] = '\0';
  }
  if (strcmpi(resource_name,"chodak") == 0) {
    *((char *)object_flags + 1) |= FULL_WARSHIP >> 8;
    return SHIP_CHODAK;
  }
  if (strcmpi(resource_name,"romulan") == 0) {
    *((char *)object_flags + 1) |= FULL_WARSHIP >> 8;
    return SHIP_ROMULAN;
  }
  if (strcmpi(resource_name,"enterprise") == 0) {
    *((char *)object_flags + 1) |= FULL_ENTERPRISE >> 8;
    return SHIP_ENTERPRISE;
  }
  if (strcmpi(resource_name,"klingon") == 0) {
    *object_flags = *object_flags | (SHIP_FRIENDLY | FULL_WARSHIP);
    return SHIP_KLINGON;
  }
  if (strcmpi(resource_name,"mother") == 0) {
    *object_flags = *object_flags | (SHIP_FRIENDLY | FULL_MOTHER);
    return SHIP_MOTHER;
  }
  if (strcmpi(resource_name,"probe") == 0) {
    *((char *)object_flags + 1) |= FULL_PROBE >> 8;
    return SHIP_PROBE;
  }
  if (strcmpi(resource_name,"ferengi") == 0) {
    *object_flags = *object_flags | (SHIP_FRIENDLY | FULL_ENTERPRISE);
    return SHIP_FERENGI;
  }
  if (strcmpi(resource_name,"starbase") == 0) {
    *object_flags = *object_flags | (SHIP_FRIENDLY | SHIP_HAS_FAR_MODEL);
    return SHIP_STARBASE;
  }
  if (strcmpi(resource_name,"garidian") == 0) {
    *((char *)object_flags + 1) |= FULL_WARSHIP >> 8;
    return SHIP_GARIDIAN;
  }
  if (strcmpi(resource_name,"shuttle") == 0) {
    *object_flags = *object_flags | (SHIP_FRIENDLY | SHIP_HAS_FAR_MODEL);
    return SHIP_SHUTTLE;
  }
  if (strcmpi(resource_name,"exit") == 0) {
    *object_flags = MARKER_EXIT;
    return MODEL_MARKER;
  }
  if (strcmpi(resource_name,"warp") == 0) {
    *object_flags = MARKER_WARP;
    return MODEL_MARKER;
  }
  if (strcmpi(resource_name,"enter") == 0) {
    *object_flags = MARKER_ENTER;
    return MODEL_MARKER;
  }
  return MODEL_UNKNOWN;
}

/** A ship-id to tactics-file table entry; the table ends with id -1. */
struct TacticsFileEntry {
  int id;           /**< object id of the ship */
  const char *file; /**< tactics script name, e.g. "tybak.bin" */
};
extern TacticsFileEntry g_tactics_files[]; /**< DOS 0x1680b8 */

/** @brief Look up the tactics script file for a ship object; 0 when it has none.
 *  @note DOS VA 0x96723 [asm]. */
const char * geoload_tactics_file(Object *self)

{
  int i;

  i = 0;
  do {
    if (self->id == g_tactics_files[i].id) {
      return g_tactics_files[i].file;
    }
  } while (g_tactics_files[i++].id != -1);
  return 0;
}

/* ---- the globals that this module owns ---- */
/** The model name of a ship's explosion; geoload_create_billboard changes its first letter. */
char explosion_board_name[] = "bboard";
/** The shield model; geoload_create_combat_ship puts the number of the variant in it. */
char shield_model_name[] = "shield_?";
byte g_space_menu_enabled = 1;
int g_space_selection_active = 1;
const ShipModelRanges ship_model_ranges[11] = {{13000, 128000}, {13000, 128000}, {10000, 128000}, {1800, 128000}, {250, 128000}, {5500,
    128000}, {220000, 250000}, {13000, 128000}, {1300, 128000}, {220000, 250000}, {220000, 250000}};
char *g_ship_names[11] = {"chodak", "romulan", "enterprs", "klingon", "probe", "ferengi", "starbase", "garidian", "shuttle", "klingon2",
    "bx"};
ShipTypeEffects g_ship_type_effects[11] = {{67, {0}, 59}, {82, {0}, 51}, {69, {0}, 63}, {75, {0}, 61}, {80, {0}, 35}, {70, {0}, 48},
    {66, {0}, 32}, {82, {0}, 50}, {83, {0}, 32}, {75, {0}, 61}, {95}};
char *g_text_shield_spr = "__SHIELD.SPR";
char *g_text_phaser_spr = "__PHASER.SPR";
char *g_text_photon_spr = "__PHOTON.SPR";
char *g_text_phaser_mac = "__PHASER.MAC";
char *g_text_photon_mac = "__PHOTON.MAC";
const int ship_default_speed[11] = {820, 910, 997, 1200, 650, 770, 0, 921, 680, 1200, 1200};
TacticsFileEntry g_tactics_files[7] = {{0x101001, "tybak.bin"}, {0x101002, "pentara.bin"}, {0x104301, "brodnack.bin"}, {0x104302,
    "pentara2.bin"}, {0x105102, "romulan2.bin"}, {0x105103, "romulan2.bin"}, {-1}};
ListNode *g_geoload_sprites;
int g_combat_model_render_flags;
int g_combat_ship_counts[13];
int g_billboard_count;
