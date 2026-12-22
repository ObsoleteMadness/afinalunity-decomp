/** @file geoload.cpp
 *  @brief Loads space-combat models and maintains their geometry and target selection.
 */

#define NOPROTO_geoload_956e6
#define NOPROTO_geoload_space_combat_settings
#define NOPROTO_geoload_combat_world_found
#define NOPROTO_geoload_update_ship_map_cells
#define NOPROTO_gl_708ba

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** Flag set to 1 in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210e04 (DOS 0x210e04). */
#define g_flight_flag_c (DAT_00210e04)

/** Flag cleared in flight_combined_reactor_output. [inf] Was Ghidra DAT_00210d54 (DOS 0x210d54). */
#define g_flight_flag_d (DAT_00210d54)

/** Space effect mode passed to fx_7a025; 4 = none. [inf] Was Ghidra DAT_00210d5c (DOS 0x210d5c). */
#define g_space_fx_mode (DAT_00210d5c)

/** Target/selection id, 0xffffffff = none. [inf] Was Ghidra DAT_00166430 (DOS 0x166430). */
#define g_space_target_id (DAT_00166430)

/** Cleared during space initialisation. [inf] Was Ghidra DAT_00210e08 (DOS 0x210e08). */
#define g_space_init_flag_a (DAT_00210e08)

/** Non-zero while ship explosions need updating. [inf] Was Ghidra DAT_00167f90 (DOS 0x167f90). */
#define g_ship_explosion_active (DAT_00167f90)

/** Flag required (with Combat +4 set) before the space menu is drawn. [inf] Was Ghidra DAT_00167f91 (DOS 0x167f91). */
#define g_space_menu_enabled (DAT_00167f91)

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

/** Base render flags for combat ship models (second model ORs 0x3b00). [inf] Was Ghidra DAT_00211388 (DOS 0x211388). */
#define g_combat_model_render_flags (DAT_00211388)

/** Per-ship-type flags (stride 8; bit 0 and 2 tested). [inf] Was Ghidra DAT_00168020 (DOS 0x168020). */
#define g_ship_type_flags (DAT_00168020)

/** Per-ship-type effect name (stride 8). [inf] Was Ghidra DAT_0016801c (DOS 0x16801c). */
#define g_ship_type_effect_name (DAT_0016801c)

/** Per-ship-class counters decremented when an instance is skipped. [inf] Was Ghidra DAT_0021138c (DOS 0x21138c). */
#define g_combat_ship_counts (DAT_0021138c)

/** Flag block; byte +3 is the 'class 10 ship present' flag. [inf] Was Ghidra DAT_002113fd (DOS 0x2113fd). */
#define g_geoload_flag_block (DAT_002113fd)

/** Non-zero when a ship selection is active in the space screen. [inf] Was Ghidra DAT_00167f94 (DOS 0x167f94). */
#define g_space_selection_active (DAT_00167f94)

/** Non-zero when the target selection box is valid. [inf] Was Ghidra DAT_00236a08 (DOS 0x236a08). */
#define g_target_box_valid (DAT_00236a08)

/** Target selection box right edge. [inf] Was Ghidra DAT_00236a00 (DOS 0x236a00). */
#define g_target_box_x1 (DAT_00236a00)

/** Target selection box left edge. [inf] Was Ghidra DAT_002369fc (DOS 0x2369fc). */
#define g_target_box_x0 (DAT_002369fc)

/** Target selection box bottom edge. [inf] Was Ghidra DAT_002369f8 (DOS 0x2369f8). */
#define g_target_box_y1 (DAT_002369f8)

/** Target selection box top edge. [inf] Was Ghidra DAT_00236a04 (DOS 0x236a04). */
#define g_target_box_y0 (DAT_00236a04)

/** List of sprites loaded for the combat screen (freed with sprite_free). [inf] Was Ghidra DAT_00211384 (DOS 0x211384). */
#define g_geoload_sprites (DAT_00211384)
int runtime_bb69c(...);
void geoload_956e6(void);
void geoload_space_combat_settings(void);

int runtime_b0b03(...);
int runtime_b2860(...);
int runtime_b2daa(...);
int runtime_b2dfb(...);
int runtime_b5935(...);
int runtime_b96b0(...);
int runtime_b96f8(...);
int runtime_ba4a4(...);
int runtime_ba96c(...);
int runtime_baacc(...);
int runtime_bb1c4(...);
int runtime_bb504(...);
int runtime_bb638(...);
int runtime_bb658(...);
int runtime_bccf8(...);
int runtime_c00c8(...);
void geoload_combat_world_found(void);
void geoload_update_ship_map_cells(void);
void gl_708ba(int ship, int unit_type, int percent);

extern float g_world_units_per_cell; /**< DOS 0xfd0d3: world units per tactical-map cell */
extern int g_billboard_count; /**< DOS 0x2113c0. Live billboard count used to choose resource suffixes. */

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x14e8c8.
 *  @note DOS VA 0x93a0d, 122 bytes. */
void geoload_load_shield_anim(int param_1,undefined4 param_2)

{
  *(T3DANIM **)(*(int *)(param_1 + 0x70c) + 0x2c) = anim_error_reading_anim(param_2);
  *(undefined4 *)(*(int *)(*(int *)(param_1 + 0x70c) + 0x2c) + 4) = 0;
  if (*(int *)(*(int *)(param_1 + 0x70c) + 0x2c) != 0) {
    anim_animation_already_decompressed(*(undefined4 *)(*(int *)(param_1 + 0x70c) + 0x2c),"SHIELD");
    *(undefined4 *)(*(int *)(*(int *)(param_1 + 0x70c) + 0x2c) + 4) = 0x48;
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x93a87, 52 bytes. */
void geoload_93a87(int param_1)

{
  if (*(int *)(*(int *)(param_1 + 0x70c) + 0x2c) != 0) {
    anim_tried_delete_nonexistent(*(undefined4 *)(*(int *)(param_1 + 0x70c) + 0x2c));
  }
  return;
}

extern char * PTR_s___PHASER_MAC_00168080;
extern char * PTR_s___PHASER_SPR_00168078;
extern char * PTR_s___PHOTON_MAC_00168084;
extern char * PTR_s___PHOTON_SPR_0016807c;
extern char * PTR_s___SHIELD_SPR_00168074;
extern char * PTR_s_chodak_00167ff0;
/** Distance cutoffs for a ship's near and far geometry. */
struct ShipModelRanges {
  unsigned int near_range;
  unsigned int far_range;
};

/** One model at a particular level of detail and the range where it is selected. */
struct ShipModelLod {
  unsigned int range;
  unsigned int render_flags;
  undefined4 *geometry;
  char reserved_0c[0x28];
};

/** File names, loaded geometry, and resource decisions for one ship load. */
struct ShipLoadFrame {
  int friendly;
  int include_phaser;
  int include_torpedo;
  char *shield_model;
  char effect_name[20];
  float max_dimension;
  float second_xy_max;
  float xy_max;
  unsigned int load_damage;
  unsigned int use_far_material;
  unsigned int use_far_mesh;
  char default_tactics[16];
  unsigned int use_default_tactics;
  char damage_name[16];
  char far_mesh_name[16];
  char near_mesh_name[16];
  char far_material_name[16];
  char near_material_name[16];
  char *result;
  char *entity;
  float *dimensions;
  int model_count;
  ShipModelLod *models;
  undefined4 *mesh;
};

extern const char *ship_asset_names[];           /* DOS 0x167ff0 */
extern const ShipModelRanges ship_model_ranges[]; /* DOS 0x167f98 */
extern const int ship_default_speed[];            /* DOS 0x16808c */
extern char alternate_ship_prefix;                /* DOS 0x211400 */
extern char shield_model_template[];              /* DOS 0xfcc11 */
void *_ncalloc(unsigned int size, const char *tag, const char *file, int line);
/** Create a combat ship, load its models and effects, and attach its tactics program.
 *  @note DOS VA 0x93ac8, 2865 bytes. */
char *geoload_create_combat_ship(int ship_type, uint load_flags, char *tactics_filename, undefined4 shield_variant)
{
  ShipLoadFrame frame;
  int material_table;

  frame.model_count = 1;
  if ((ship_type <= -1) || (ship_type >= 11)) {
    mono_print("%s\n","Unkown ship type");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\geoload.cpp",0x16e);
    sttng_fatal_error(0,"Unkown ship type",config_error_exit_code());
  }
  strcpy(frame.near_material_name,ship_asset_names[ship_type]);
  strcpy(frame.far_material_name,ship_asset_names[ship_type]);
  strcpy(frame.near_mesh_name,ship_asset_names[ship_type]);
  strcpy(frame.far_mesh_name,ship_asset_names[ship_type]);
  strcpy(frame.damage_name,ship_asset_names[ship_type]);
  strcat(frame.near_material_name,".mtl");
  strcat(frame.far_material_name,".mtr");
  strcat(frame.near_mesh_name,".3dv");
  strcat(frame.far_mesh_name,".3dr");
  strcat(frame.damage_name,".dmg");
  if (ship_type == 10 && alternate_ship_prefix != 0) {
    frame.near_material_name[0] = alternate_ship_prefix;
  }
  if ((tactics_filename == (char *)0x0)) {
    if (load_flags & 0x4000) {
      frame.use_default_tactics = 1;
    }
    else {
      frame.use_default_tactics = 0;
    }
    if ((frame.use_default_tactics != 0)) {
      strcpy(frame.default_tactics,ship_asset_names[ship_type]);
      strcat(frame.default_tactics,".bin");
      tactics_filename = (char *)(frame.default_tactics);
    }
  }
  frame.entity = (char *)(_ncalloc(0x7ec,"ENTITY","..\\space\\geoload.cpp",0x18b));
  if (frame.entity == (char *)0x0) {
    mono_print("%s\n","Could not create entity.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\geoload.cpp",0x18c);
    sttng_fatal_error(0,"Could not create entity.",config_error_exit_code());
  }
  strcpy(frame.entity,ship_asset_names[ship_type]);
  *(char **)(frame.entity + 0xc4) = frame.entity + 0x48;
  /* Load the near mesh and an optional far mesh into the model table. */
  frame.models = (ShipModelLod *)(_ncalloc(4 * sizeof(ShipModelLod),"OBJLIST","..\\space\\geoload.cpp",0x194));
  frame.mesh = (undefined4 *)(runtime_ba4a4(frame.near_mesh_name));
  if (frame.mesh == (undefined4 *)0x0) {
    mono_print("%s\n","Can not load object file!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\geoload.cpp",0x19f);
    sttng_fatal_error(0,"Can not load object file!",config_error_exit_code());
  }
  frame.models[0].range = ship_model_ranges[ship_type].near_range;
  frame.models[0].render_flags = g_combat_model_render_flags;
  frame.models[0].geometry = frame.mesh;
  if (load_flags & 0x8000) {
    frame.use_far_mesh = 1;
  }
  else {
    frame.use_far_mesh = 0;
  }
  if (frame.use_far_mesh != 0) {
    frame.mesh = (undefined4 *)(runtime_ba4a4(frame.far_mesh_name));
  }
  else {
    frame.mesh = (undefined4 *)0x0;
  }
  if (frame.mesh == 0) {
    frame.models[1].range = 0x3e800;
    frame.models[1].render_flags = g_combat_model_render_flags | 0x3b00;
    frame.models[1].geometry = frame.models[0].geometry;
    frame.models[2].range = 0;
    frame.models[2].render_flags = 0;
    frame.models[2].geometry = 0;
    frame.model_count = 2;
  }
  else {
    frame.models[1].range = ship_model_ranges[ship_type].far_range;
    frame.models[1].render_flags = g_combat_model_render_flags;
    frame.models[1].geometry = frame.mesh;
    frame.models[2].range = 0x3e800;
    frame.models[2].render_flags = g_combat_model_render_flags | 0x3b00;
    frame.models[2].geometry = frame.mesh;
    frame.models[3].range = 0;
    frame.models[3].render_flags = 0;
    frame.models[3].geometry = 0;
    frame.model_count = 3;
  }
  *(ShipModelLod **)(*(int *)(frame.entity + 0xc4) + 0x18) = frame.models;
  runtime_baacc(*(undefined4 *)(*(int *)(*(int *)(frame.entity + 0xc4) + 0x18) + 8),frame.near_material_name);
  if (frame.model_count >= 2) {
    if (load_flags & 0x8000) {
      frame.use_far_material = 1;
    }
    else {
      frame.use_far_material = 0;
    }
    if (frame.use_far_material != 0) {
      runtime_baacc(*(undefined4 *)(*(int *)(*(int *)(frame.entity + 0xc4) + 0x18) + 0x3c),frame.far_material_name);
    }
    else {
      runtime_baacc(*(undefined4 *)(*(int *)(*(int *)(frame.entity + 0xc4) + 0x18) + 0x3c),frame.near_material_name);
    }
  }
  if (frame.model_count == 3) {
    runtime_baacc(*(undefined4 *)(*(int *)(*(int *)(frame.entity + 0xc4) + 0x18) + 0x70),frame.far_material_name);
  }
  if (load_flags & 0x800) {
    frame.load_damage = 1;
  }
  else {
    frame.load_damage = 0;
  }
  if (frame.load_damage != 0) {
    material_table = runtime_bb1c4(frame.near_material_name);
    *(undefined4 *)(frame.entity + 0x118) = *(undefined4 *)(material_table + 0x54);
    *(Damage **)(frame.entity + 0x11c) = fx_texture_info(frame.damage_name);
  }
  else {
    *(unsigned int *)(frame.entity + 0x118) = 0;
  }
  /* Initialize motion, targeting, and combat timers in the entity record. */
  frame.entity[0x18] = (signed char)ship_type;
  *(unsigned int *)(frame.entity + 0x138) = 0;
  *(unsigned int *)(frame.entity + 0x13c) = 0;
  *(unsigned int *)(frame.entity + 0x140) = 0;
  *(unsigned int *)(frame.entity + 0x190) = 0;
  *(float *)(frame.entity + 0x1a8) = (float)ship_default_speed[ship_type];
  *(float *)(frame.entity + 0x1ac) = (float)ship_default_speed[ship_type];
  *(unsigned int *)(frame.entity + 0x194) = 0;
  *(unsigned int *)(frame.entity + 0x198) = 0;
  *(unsigned int *)(frame.entity + 0x19c) = 0;
  *(unsigned int *)(frame.entity + 0x1a0) = 0;
  *(unsigned int *)(frame.entity + 0x1a4) = 0;
  *(unsigned int *)(frame.entity + 0x1b4) = 0;
  *(unsigned int *)(frame.entity + 0x1b8) = 0;
  *(unsigned int *)(frame.entity + 0x1bc) = 0;
  *(unsigned int *)(frame.entity + 0x1c0) = 0;
  frame.entity[0x1c4] = 0;
  *(unsigned int *)(frame.entity + 0x7e4) = 0;
  *(unsigned int *)(frame.entity + 0x7e8) = 0;
  *(unsigned int *)(frame.entity + 0x54c) = 0;
  memset(frame.entity + 0x7a8,0,0x3c);
  *(unsigned int *)(frame.entity + 0x18c) = 0;
  memset(frame.entity + 0x1c8,0,0x2d0);
  memset(frame.entity + 0x4c8,0,0x60);
  *(unsigned int *)(frame.entity + 0x24) = 0;
  frame.dimensions = (float *)(*(int *)(*(int *)(*(int *)(frame.entity + 0xc4) + 0x18) + 8) + 0x10);
  if (*frame.dimensions > frame.dimensions[1]) {
    frame.xy_max = *frame.dimensions;
  }
  else {
    frame.xy_max = frame.dimensions[1];
  }
  if (frame.xy_max > frame.dimensions[2]) {
    if (*frame.dimensions > frame.dimensions[1]) {
      frame.second_xy_max = *frame.dimensions;
    }
    else {
      frame.second_xy_max = frame.dimensions[1];
    }
    frame.max_dimension = frame.second_xy_max;
  }
  else {
    frame.max_dimension = frame.dimensions[2];
  }
  *(float *)(frame.entity + 0x2c) = frame.max_dimension;
  *(float *)(frame.entity + 0x30) = *frame.dimensions;
  *(float *)(frame.entity + 0x34) = frame.dimensions[1];
  *(float *)(frame.entity + 0x38) = frame.dimensions[2];
  gl_could_create_global(frame.entity);
  if (*(int *)(frame.entity + 0x564) == 0) {
    mono_print("%s\n","Couldn\'t create ship system.\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\geoload.cpp",0x223);
    sttng_fatal_error(0,"Couldn\'t create ship system.\n",config_error_exit_code());
  }
  gl_link_unit_gauges(*(SHIPUNIT **)(frame.entity + 0x564));
  *(void **)(frame.entity + 0x704) = geoload_base_name("bboard");
  if (*(int *)(frame.entity + 0x704) == 0) {
    mono_print("%s\n","couldn\'t create billboard\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\geoload.cpp",0x22a);
    sttng_fatal_error(0,"couldn\'t create billboard\n",config_error_exit_code());
  }
  strcpy(frame.effect_name,PTR_s___SHIELD_SPR_00168074);
  if ((*(unsigned int *)((char *)&g_ship_type_flags + ship_type * 8) & 1) != 0) {
    frame.effect_name[0] = (&g_ship_type_effect_name)[ship_type * 8];
  }
  /* Insert the ship-specific variant into the shield model resource name. */
  frame.shield_model = shield_model_template;
  frame.shield_model[7] = (signed char)shield_variant + '1';
  *(void **)(frame.entity + 0x70c) = geoload_base_name(frame.shield_model);
  if (*(int *)(frame.entity + 0x70c) == 0) {
    mono_print("%s\n","couldn\'t create shield\n");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\geoload.cpp",0x23e);
    sttng_fatal_error(0,"couldn\'t create shield\n",config_error_exit_code());
  }
  geoload_load_shield_anim(frame.entity,frame.effect_name);
  strcpy(frame.effect_name,PTR_s___PHOTON_SPR_0016807c);
  if ((*(unsigned int *)((char *)&g_ship_type_flags + ship_type * 8) & 4) != 0) {
    frame.effect_name[0] = (&g_ship_type_effect_name)[ship_type * 8];
  }
  if (load_flags & 0x400) {
    frame.include_torpedo = 1;
  }
  else {
    frame.include_torpedo = 0;
  }
  if (frame.include_torpedo) {
    weapons_torpedo_billboard_load(frame.entity,frame.effect_name);
  }
  strcpy(frame.effect_name,PTR_s___PHASER_SPR_00168078);
  if ((*(unsigned int *)((char *)&g_ship_type_flags + ship_type * 8) & 2) != 0) {
    frame.effect_name[0] = (&g_ship_type_effect_name)[ship_type * 8];
  }
  if (load_flags & 0x200) {
    frame.include_phaser = 1;
  }
  else {
    frame.include_phaser = 0;
  }
  if (frame.include_phaser) {
    weapons_could_load_phaser(frame.entity,frame.effect_name);
  }
  if ((tactics_filename != (char *)0x0) && (*tactics_filename != '\0')) {
    tactics_attach(frame.entity,tactics_filename);
  }
  runtime_b2daa(*(undefined4 *)(frame.entity + 0x564),ship_asset_names[ship_type],0x19);
  *(uint *)(frame.entity + 0x28) = load_flags;
  if (*(unsigned int *)(frame.entity + 0x28) & 0x08000000) {
    frame.friendly = 1;
  }
  else {
    frame.friendly = 0;
  }
  if (frame.friendly) {
    mono_print("Looks friendly. (%s)\n",frame.entity);
  }
  if (ship_type == 2) {
    *(int *)(frame.entity + 0xc8) = 4;
  }
  else {
    *(int *)(frame.entity + 0xc8) = 1;
  }
  *(int *)(frame.entity + 0xcc) = 0;
  memset(frame.entity + 0xd0,0,0x40);
  strcpy(frame.effect_name,PTR_s___PHASER_MAC_00168080);
  if ((*(unsigned int *)((char *)&g_ship_type_flags + ship_type * 8) & 8) != 0) {
    frame.effect_name[0] = (&g_ship_type_effect_name)[ship_type * 8];
  }
  *(undefined4 **)(frame.entity + 0x120) = sound_load_sample(frame.effect_name,0,0);
  strcpy(frame.effect_name,PTR_s___PHOTON_MAC_00168084);
  if ((*(unsigned int *)((char *)&g_ship_type_flags + ship_type * 8) & 0x10) != 0) {
    frame.effect_name[0] = (&g_ship_type_effect_name)[ship_type * 8];
  }
  *(undefined4 **)(frame.entity + 0x124) = sound_load_sample(frame.effect_name,0,0);
  if (ship_type == 9) {
    fx_7cd62(frame.entity);
  }
  frame.result = frame.entity;
  return frame.result;
}

int object_unload(...);
/** @brief (inferred [inf]) contains the string "Instance skipped.\\n"
 *  @note DOS VA 0x945f9, 1483 bytes. */
void geoload_instance_skipped(int param_1)

{
  int local_38;
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  uint local_24;
  uint local_20;
  uint local_1c;
  uint local_18;
  int local_14;
  
  local_1c = false;
  local_14 = 0;
  if (param_1 != 0) {
    local_20 = 0xffffffff;
    for (local_24 = 0; local_24 < *(uint *)g_Combat_211380; local_24 = local_24 + 1) {
      if (*(int *)(&g_Combat_211380->field_0x10 + local_24 * 4) == param_1) {
        local_20 = local_24;
        break;
      }
    }
    scanner_clear_flag(*(undefined4 *)(param_1 + 0x1c));
    if (local_20 != 0xffffffff) {
      if (*(int *)(param_1 + 0xcc) != 0) {
        object_unload(*(Menu **)(param_1 + 0xcc));
      }
      *(undefined4 *)(param_1 + 0xcc) = 0;
      if (local_20 < *(int *)g_Combat_211380 - 1U) {
        for (local_24 = local_20; local_24 < *(int *)g_Combat_211380 - 1U; local_24 = local_24 + 1) {
          *(undefined4 *)(&g_Combat_211380->field_0x10 + local_24 * 4) =
               *(undefined4 *)(&g_Combat_211380->field_0x14 + local_24 * 4);
        }
      }
      *(int *)g_Combat_211380 = *(int *)g_Combat_211380 + -1;
      *(undefined4 *)(&g_Combat_211380->field_0x10 + *(int *)g_Combat_211380 * 4) = 0;
      *(int *)(&g_combat_ship_counts + (*(int *)(param_1 + 0x15) >> 0x18) * 4) =
           *(int *)(&g_combat_ship_counts + (*(int *)(param_1 + 0x15) >> 0x18) * 4) + -1;
      local_18 = (uint)(*(int *)(&g_combat_ship_counts + (*(int *)(param_1 + 0x15) >> 0x18) * 4) != 0);
      if (1 < *(uint *)g_Combat_211380) {
        for (local_24 = 0; local_24 < *(uint *)g_Combat_211380; local_24 = local_24 + 1) {
          if (((*(unsigned *)(*(int *)(&g_Combat_211380->field_0x10 + local_24 * 4) + 0x2b) & 8) == 0) && (*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_24 * 4) + 0x15) >> 0x18 != 2 )) {
            local_1c = true;
            break;
          }
        }
      }
      if (!(local_1c)) {
        *(undefined4 *)&g_Combat_211380->field_0x4 = 0;
        if (((*(int *)(param_1 + 0x15) >> 0x18 != 2) && (*(int *)&g_Combat_211380->field_0xc != 0)) && (!(g_mono_modal_flag))) {
          *(undefined4 *)((*(int *)&g_Combat_211380->field_0xc) + 0x16c) = 0;
          *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 400) = 0;
          *(undefined1 *)(*(int *)&g_Combat_211380->field_0xc + 0x1c4) = 0;
          *(undefined1 *)(*(int *)&g_Combat_211380->field_0xc + 0x554) = 0;
          *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x548) = 0;
          *(undefined4 *)((*(int *)&g_Combat_211380->field_0xc) + 0x160) = 0;
          *(undefined4 *)((*(int *)&g_Combat_211380->field_0xc) + 0x164) = 0;
          *(undefined4 *)((*(int *)&g_Combat_211380->field_0xc) + 0x168) = 0;
          *(undefined4 *)((*(int *)&g_Combat_211380->field_0xc) + 0x170) = 1;
          fx_7a2cc(0);
          audio_7515c(0,0x5af,0);
        }
      }
      else {
        if ((((*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x548) == param_1) || (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x548) == 0)) && (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x24) == 0)) && (*(int *)(param_1 + 0x15) >> 0x18 != 2)) {
          anim_select_target(*(undefined4 *)&g_Combat_211380->field_0xc);
        }
      }
      if (*(int *)(param_1 + 0x15) >> 0x18 != 2) {
        gl_70430(*(SHIPUNIT **)(param_1 + 0x564));
        gl_70a3c(*(SHIPUNIT **)(param_1 + 0x564));
      }
      else {
        gl_70430(*(SHIPUNIT **)(param_1 + 0x564));
      }
      *(undefined4 *)(param_1 + 0x564) = 0;
      camera_8f619(param_1);
      texture_8a9c5(param_1);
      if (*(int *)(*(int *)(param_1 + 0x704) + 0x30) != 0) {
        texture_tried_free_null(*(undefined4 *)(*(int *)(param_1 + 0x704) + 0x30));
      }
      *(undefined4 *)(*(int *)(param_1 + 0x704) + 0x30) = 0;
      if (*(int *)(param_1 + 0x11c) != 0) {
        fx_skipping_instanced_textures(*(undefined4 *)(param_1 + 0x11c),local_18);
      }
      *(undefined4 *)(param_1 + 0x11c) = 0;
      geoload_93a87(param_1);
      if (*(int *)(param_1 + 0x704) != 0) {
        geoload_free_billboard(*(undefined4 *)(param_1 + 0x704),local_18);
      }
      *(undefined4 *)(param_1 + 0x704) = 0;
      if (*(int *)(param_1 + 0x70c) != 0) {
        geoload_free_billboard(*(undefined4 *)(param_1 + 0x70c),local_18);
      }
      *(undefined4 *)(param_1 + 0x70c) = 0;
      if (*(int *)(param_1 + 0x120) != 0) {
        sound_free_sample(*(Menu **)(param_1 + 0x120));
      }
      if (*(int *)(param_1 + 0x124) != 0) {
        sound_free_sample(*(Menu **)(param_1 + 0x124));
      }
      if ((*(unsigned *)(param_1 + 0x29) & 4) != 0) {
        weapons_85d5c(param_1,local_18);
      }
      if ((*(unsigned *)(param_1 + 0x29) & 2) != 0) {
        weapons_8879a(param_1,local_18);
      }
      tactics_cannot_dettach_tactic(param_1);
      if (((*(int *)(param_1 + 0xc4) != 0) && (local_18 == 0))) {
        runtime_ba96c(*(undefined4 *)(*(int *)(*(int *)(param_1 + 0xc4) + 0x18) + 8));
      }
      else {
        mono_print("Instance skipped.\n");
      }
      sprite_free(*(undefined4 *)(*(int *)(param_1 + 0xc4) + 0x18),"..\\space\\geoload.cpp",0x34b);
      if (*(uint *)g_Combat_211380 < 2) {
        *(undefined4 *)&g_Combat_211380->field_0x4 = 0;
        g_flight_flag_d = 0;
        anim_7865d();
        g_flight_flag_d = 1;
      }
      else if ((*(int *)g_Combat_211380 == 2) && (*(int *)(*(int *)&g_Combat_211380->field_0x14 + 0x15) >> 0x18 == 8)) {
        g_flight_flag_d = 0;
        anim_7865d();
        g_flight_flag_d = 1;
      }
      if ((*(int *)(param_1 + 0x15) >> 0x18 == 10) && ((*(undefined1 *)((char *)&g_geoload_flag_block + 3)) != '\0')) {
        (*(undefined1 *)((char *)&g_geoload_flag_block + 3)) = '\0';
      }
      sprite_free(param_1,"..\\space\\geoload.cpp",0x365);
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x1440b0.
 *  @note DOS VA 0x94bc4, 109 bytes. */
void geoload_place_ship(int param_1,float *param_2)

{
  *(float *)(param_1 + 300) = param_2[0];
  *(float *)(param_1 + 0x130) = param_2[2];
  *(float *)(param_1 + 0x134) = param_2[1];
  runtime_bb658(*(undefined4 *)(param_1 + 0xc4),param_2);
  runtime_bb658(*(undefined4 *)(*(int *)(param_1 + 0x704) + 0xb0),param_2);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x94c31, 82 bytes. */
void geoload_94c31(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  *(undefined4 *)(param_1 + 0x150) = param_2;
  *(undefined4 *)(param_1 + 0x154) = param_3;
  *(undefined4 *)(param_1 + 0x158) = param_4;
  runtime_bb69c(*(undefined4 *)(param_1 + 0xc4),param_2,param_3,param_4);
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x94c83, 982 bytes. */
void geoload_update_ship(int param_1)

{
  int x1;
  int y1;
  int cx;
  int x2;
  int y2;
  int cy;
  int is_cloak9;

  if (*(int *)(param_1 + 0x24) == 0) {
    if (*(int *)(param_1 + 0x15) >> 0x18 == 6) {
      menu_9677d(param_1);
    }
    if (*(int *)(param_1 + 0x564) != 0) {
      gl_update_ship_power(*(undefined4 *)(param_1 + 0x564));
    }
    if (*(int *)(param_1 + 0x7a8) != 0) {
      fx_seconds_until_detonation(param_1);
    }
    if (*(int *)(param_1 + 0x7c4) != 0) {
      if (*(int *)(param_1 + 0x7c4) < (int)g_game_clock) {
        fx_ship_destroyed(param_1);
      }
    }
    if ((*(unsigned *)(param_1 + 0x54c) & 10) == 0) {
      flight_8dd84(param_1);
    }
    if (*(int *)(param_1 + 0x54c) >= 100) {
      *(undefined4 *)(param_1 + 0x54c) = 0;
    }
    if (*(int *)(param_1 + 0x15) >> 0x18 == 2) {
      if (((*(signed char *)(DAT_001896a4 + 0x75) != (signed char)'\0') && (!!(g_menu_dirty)))) {
        ai_update_combat_tactics(param_1);
      }
      else {
        if (*(int *)(param_1 + 0x548) == 0) {
          anim_select_target(param_1);
        }
        if (*(signed char *)(param_1 + 0x554) != (signed char)'\0') {
          if (*(int *)(param_1 + 0x550) != 0) {
            tactics_run(*(undefined4 *)(param_1 + 0x550));
          }
        }
      }
    }
    else {
      if (*(int *)(param_1 + 0x15) >> 0x18 == 9) {
        if ((*(unsigned *)(param_1 + 0x2b) & 0x10) != 0) {
          is_cloak9 = 1;
        } else {
          is_cloak9 = 0;
        }
        if (is_cloak9 != 0) {
          fx_7cb69(param_1,0);
        }
      }
      ai_update_combat_tactics(param_1);
    }
    texture_collision_imminent(param_1);
    if (*(int *)(param_1 + 0x114) != 0) {
      fx_update_cloak(param_1);
    }
    if (((*(int *)(param_1 + 0x110) != 0x4000) && (g_ui_mode == 7))) {
      fx_7adc9(param_1);
      runtime_bb504(*(undefined4 *)(param_1 + 0xc4));
      fx_7acea(param_1);
      if (((param_1 == *(int *)&g_Combat_211380->field_0x4) && (g_space_selection_active != 0)) && (!!(g_space_menu_enabled))) {
        if (g_target_box_valid != 0 && g_space_init_flag_a == 0) {
          cx = (int)g_target_box_x1 - (int)g_target_box_x0;
          cy = (int)g_target_box_y1 - (int)g_target_box_y0;
          if (cx < 0x14 && cy < 0x14) {
            cx = (int)g_target_box_x0 + ((cx >> 1) + (int)g_menu_rect_x0);
            cy = (int)g_target_box_y0 + ((cy >> 1) + (int)g_menu_rect_y0);
            if (((((int)g_menu_rect_x0 + 10 < cx) && (cx < (int)g_menu_rect_x1 - 10)) && ((int)g_menu_rect_y0 + 10 < cy)) && (cy < (int)g_menu_rect_y1 - 10)) {
              x1 = cx - 2;
              y1 = cy - 2;
              x2 = cx + 2;
              y2 = cy + 2;
              awayteam_350ce(x1,y1,y2,*(undefined4 *)(param_1 + 0x714));
              awayteam_350ce(x2,y1,y2,*(undefined4 *)(param_1 + 0x714));
              awayteam_35106(y1,x1,x2,*(undefined4 *)(param_1 + 0x714));
              awayteam_35106(y2,x1,x2,*(undefined4 *)(param_1 + 0x714));
            }
          }
        }
        else {
          if (g_target_box_valid == 0) {
            menu_9694c();
          }
        }
      }
    }
    else {
      if (*(int *)(param_1 + 0x110) == 0x4000) {
        fx_7c78b(param_1);
      }
    }
    if (*(signed char *)(param_1 + 0x708) != (signed char)'\0') {
      fx_explosion_texture_null(param_1);
    }
    if (*(signed char *)(param_1 + 0x710) != (signed char)'\0') {
      shields_update(param_1);
    }
    if (*(int *)(param_1 + 0x594) != 0) {
      weapons_beams_update(param_1);
    }
  }
  return;
}

/** @brief Selects an eligible combat target by slot and updates the camera.
 *  @note DOS VA 0x95059, 307 bytes. */
uint geoload_select_target(uint slot)

{
  uint selected_ship;
  
  if (slot >= *(uint *)g_Combat_211380) {
    selected_ship = 0;
  }
  else {
    if (*(int *)(*(int *)(&g_Combat_211380->field_0x10 + slot * 4) + 0x15) >> 0x18 == 2) {
      selected_ship = 0;
    }
    else if (*(int *)(*(int *)(&g_Combat_211380->field_0x10 + slot * 4) + 0x24) != 0) {
      selected_ship = 0;
    }
    else {
      if (!!(texture_8ac6f(*(undefined4 *)(&g_Combat_211380->field_0x10 + slot * 4)))) {
        selected_ship = 0;
      }
      else {
        if (*(int *)&g_Combat_211380->field_0x4 != 0) {
          *(undefined4 *)(*(int *)&g_Combat_211380->field_0x4 + 200) = 1;
        }
        *(uint *)&g_Combat_211380->field_0x8 = slot;
        *(undefined4 *)&g_Combat_211380->field_0x4 =
             *(undefined4 *)(&g_Combat_211380->field_0x10 + slot * 4);
        *(undefined4 *)(*(int *)&g_Combat_211380->field_0x4 + 200) = 2;
        camera_91368(*(undefined4 *)&g_Combat_211380->field_0x4);
        if (*(int *)&g_Combat_211380->field_0xc != 0) {
          *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x548) =
               *(undefined4 *)&g_Combat_211380->field_0x4;
        }
        selected_ship = *(uint *)&g_Combat_211380->field_0x4;
      }
    }
  }
  return selected_ship;
}

extern int g_ship_type_count[13]; /**< DOS 0x21138c: live ships per ship type */
/** @brief True when more than one ship of type param_1 is alive.
 *  @note DOS VA 0x9518c [asm]. */
bool geoload_type_has_several(int param_1)

{
  return g_ship_type_count[param_1] > 1;
}

/** Target-selection fields at the start of the combat state. */
struct CombatTargets {
  uint ship_count;
  uint selected_ship;
  uint selected_slot;
  uint player_ship;
  uint ships[8];
};

/** @brief Steps through the active combat targets and clears the selection if none qualify.
 *  @note DOS VA 0x951c1, 215 bytes. */
uint geoload_cycle_target(int direction)

{
  uint selected_ship;
  uint slot;
  int attempts;
  
  selected_ship = 0;
  slot = ((CombatTargets *)g_Combat_211380)->selected_slot;
  attempts = 0;
  do {
    slot = slot + direction;
    if (slot >= ((CombatTargets *)g_Combat_211380)->ship_count) {
      slot = 0;
    }
    else {
      if ((int)slot < 0) {
        slot = ((CombatTargets *)g_Combat_211380)->ship_count;
      }
    }
    if (((CombatTargets *)g_Combat_211380)->ships[slot] != 0) {
      selected_ship = geoload_select_target(slot);
    }
    attempts++;
  } while ((selected_ship == 0) && (attempts <= 8));
  if (selected_ship == 0) {
    ((CombatTargets *)g_Combat_211380)->selected_ship = 0;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x98) + 0x30) = 0;
    *(undefined4 *)(*(int *)(DAT_001896a4 + 0x98) + 0x34) = 0;
    g_flight_flag_c = 1;
  }
  return selected_ship;
}

void * geoload_base_name(char *param_1)

{
  signed char local_3c [16];
  signed char local_2c [16];
  void *local_1c;
  undefined4 *local_18;
  undefined4 *local_14;
  
  if ((int)runtime_b2860(param_1,"bboard") == 0) {
    mono_print("base_name\n");
    *param_1 = g_billboard_count + 'a';
    g_billboard_count = g_billboard_count + 1;
  }
  strcpy(local_2c,param_1);
  strcpy(local_3c,param_1);
  strcat(local_2c,".mtl");
  strcat(local_3c,".3dv");
  local_1c = _ncalloc(0xb4,"board","..\\space\\geoload.cpp",0x48a);
  if (local_1c == (void *)0x0) {
    mono_print("%s\n","Could not create entity.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\geoload.cpp",0x48c);
    sttng_fatal_error(0,"Could not create entity.",config_error_exit_code());
  }
  *(int *)((char *)local_1c + 0xb0) = (int)local_1c + 0x34;
  local_14 = (undefined4 *)(runtime_ba4a4(local_3c));
  if (local_14 == (undefined4 *)0x0) {
    sprite_free(local_1c,"..\\space\\geoload.cpp",0x494);
    runtime_bccf8();
    mono_print("%s\n","Can not load object file!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\geoload.cpp",0x496);
    sttng_fatal_error(0,"Can not load object file!",config_error_exit_code());
  }
  local_18 = (undefined4 *)(_ncalloc(0x68,"OBJLIST","..\\space\\geoload.cpp",0x49b));
  *local_18 = 0x3e800;
  local_18[1] = 0x300;
  local_18[2] = (undefined4)(local_14);
  local_18[0xd] = 0;
  local_18[0xe] = 0;
  local_18[0xf] = (undefined4)(local_14);
  *(undefined4 **)(*(int *)((char *)local_1c + 0xb0) + 0x18) = local_18;
  *(undefined4 *)((char *)local_1c + 0x2c) = 0;
  *(undefined4 *)((char *)local_1c + 0x30) = 0;
  runtime_baacc(*(undefined4 *)(*(int *)(*(int *)((char *)local_1c + 0xb0) + 0x18) + 8),local_2c);
  *(undefined4 *)((char *)local_1c + 4) = 0;
  *(undefined4 *)((char *)local_1c + 8) = 0;
  *(undefined4 *)((char *)local_1c + 0xc) = 0;
  *(undefined4 *)((char *)local_1c + 0x10) = 0;
  *(undefined4 *)((char *)local_1c + 0x14) = 0;
  *(undefined4 *)((char *)local_1c + 0x18) = 0;
  *(undefined4 *)((char *)local_1c + 0x1c) = 0;
  *(undefined4 *)((char *)local_1c + 0x28) = 0;
  return local_1c;
}

/** @brief Frees a billboard instance and updates the live billboard count.
 *  @note DOS VA 0x95500. */
void geoload_free_billboard(int billboard,int keep_geometry)

{
  if (billboard != 0) {
    if (*(int *)(billboard + 0x30) != 0) {
      texture_tried_free_null(*(undefined4 *)(billboard + 0x30));
    }
    *(undefined4 *)(billboard + 0x30) = 0;
    if (keep_geometry == 0) {
      runtime_ba96c(*(undefined4 *)(*(int *)(*(int *)(billboard + 0xb0) + 0x18) + 8));
    }
    --g_billboard_count;
    sprite_free(*(undefined4 *)(*(int *)(billboard + 0xb0) + 0x18),"..\\space\\geoload.cpp",0x4d5);
    sprite_free(billboard,"..\\space\\geoload.cpp",0x4d6);
  }
  return;
}

void geoload_combat_world_found(void)

{
  
  if (g_Combat_211380 != (Combat *)0x0) {
    sprite_free(g_Combat_211380,"..\\space\\geoload.cpp",0x4e9);
  }
  g_Combat_211380 = (Combat *)(_ncalloc(0x40,"combat","..\\space\\geoload.cpp",0x4eb));
  if (g_Combat_211380 == (Combat *)0x0) {
    mono_print("%s\n","Out of memory.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\geoload.cpp",0x4ec);
    sttng_fatal_error(0,"Out of memory.",config_error_exit_code());
  }
  if (g_geoload_sprites != 0) {
    lists_for_each(g_geoload_sprites,sprite_free);
    g_geoload_sprites = (undefined4)((Menu *)0x0);
  }
  g_geoload_sprites = (undefined4)((Menu *)screen_load_world_tables(0x10));
  if (g_geoload_sprites == 0) {
    mono_print("%s\n","Combat world not found in current beast data.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\geoload.cpp",0x4f7);
    sttng_fatal_error(0,"Combat world not found in current beast data.",config_error_exit_code());
  }
  *(undefined4 *)&g_Combat_211380->field_0x3c = 0xffffffff;
  *(undefined4 *)&g_Combat_211380->field_0x30 = 0;
  *(undefined4 *)&g_Combat_211380->field_0x34 = 0;
  *(undefined4 *)&g_Combat_211380->field_0x38 = 0;
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x956e6, 109 bytes. */
void geoload_956e6(void)

{
  if ((g_Combat_211380 != 0) && (g_geoload_sprites != 0)) {
    lists_for_each(g_geoload_sprites,sprite_free);
    g_geoload_sprites = (undefined4)((Menu *)0x0);
    sprite_free(g_Combat_211380,"..\\space\\geoload.cpp",0x50b);
    g_Combat_211380 = (Combat *)0x0;
    (*(undefined1 *)((char *)&g_geoload_flag_block + 3)) = 0;
  }
  return;
}

#define DAT_001896a4 (*(int **)&DAT_001896a4)
/** Screen records, ship placement, and camera dimensions used during a combat load. */
struct CombatScreenLoadFrame {
  unsigned char *shield_indicator;
  unsigned int difficulty;
  float camera_x;
  float camera_y;
  float camera_z;
  float max_xy;
  float max_xyz;
  float second_max_xy;
  float position[3];
  int coordinate;
  int reserved_switch_slot;
  int skip_marker;
  Object *marker;
  int strength_scale;
  unsigned int object_index;
  char decimal_room_id[8];
  int *screen;
  undefined4 *screen_node;
  float *dimensions;
  float camera_offset;
  float effect_scale;
  int found;
  int ship_type;
  int ship_flags;
  unsigned int object_count;
  unsigned int ship_count;
  unsigned int slot;
  int heading;
  char *scanner_sample;
  undefined *tactics;
  int entity;
};

// Separate DOS constants preserve the two heading conversions.
extern const double enterprise_heading_degrees; /* DOS 0xfcff3 */
extern const double enterprise_heading_units;   /* DOS 0xfcffb */
extern const double combat_dimension_count;     /* DOS 0xfd00f */
extern const double combat_effect_scale;        /* DOS 0xfd017 */
extern const double ship_heading_degrees;       /* DOS 0xfd01f */
extern const double ship_heading_units;         /* DOS 0xfd027 */
extern const float combat_camera_scale;         /* DOS 0xfd02f */
extern const float combat_camera_extent;        /* DOS 0xfd033 */
extern const double combat_hull_divisor;        /* DOS 0xfd037 */

// The combat loader compares these marker IDs by their original addresses.
extern char combat_silent_marker_a[];            /* DOS 0x103401 */
extern char combat_silent_marker_b[];            /* DOS 0x103405 */
extern char combat_silent_marker_c[];            /* DOS 0x103406 */

/** Loads the combat screen's ships, mission markers, and initial camera.
 *  @note DOS VA 0x95753, 2836 bytes.
 */
void geoload_load_combat_screen(int room_id)
{
  CombatScreenLoadFrame frame;

  frame.found = 0;
  frame.ship_flags = 0;
  frame.object_count = 0;
  frame.ship_count = 0;
  frame.slot = 0;
  g_space_target_id = room_id;
  if ((g_Combat_211380 != 0) && (g_geoload_sprites != 0)) {
    memset(&g_combat_ship_counts,0,0x34);
    for (frame.screen_node = (undefined4 *)(g_geoload_sprites); frame.screen_node != 0;
        frame.screen_node = (undefined4 *)frame.screen_node[2]) {
      frame.screen = (int *)*frame.screen_node;
      if (*frame.screen == room_id) {
        frame.found = 1;
        break;
      }
    }
    if (frame.found == 0) {
      mono_print("Screen %d not found!\n",room_id);
      mono_print("Steve... USE HEX!!!\n");
      runtime_b0b03(frame.decimal_room_id,"%d",room_id);
      runtime_b5935(frame.decimal_room_id,"%x",&room_id);
      for (frame.screen_node = (undefined4 *)(g_geoload_sprites); frame.screen_node != 0;
          frame.screen_node = (undefined4 *)frame.screen_node[2]) {
        frame.screen = (int *)*frame.screen_node;
        if (*frame.screen == room_id) {
          frame.found = 1;
          break;
        }
      }
      if (frame.found == 0) {
        return;
      }
    }
    // A screen can omit the initial heading on its first ship marker.
    frame.heading = 0;
    *(undefined4 *)&g_Combat_211380->field_0x30 = 0;
    *(undefined4 *)&g_Combat_211380->field_0x34 = 0;
    *(undefined4 *)&g_Combat_211380->field_0x38 = 0;
    if (*(int *)g_Combat_211380 != 0) {
      geoload_update_ship_map_cells();
    }
    frame.scanner_sample = units_control_audio("SCANN.MAC",5,8,0,shiploop_get_dat_102ac4());
    frame.object_count = frame.screen[1];
    g_ship_explosion_active = '\x01';
    for (frame.object_index = 0; frame.object_index < frame.object_count; frame.object_index++) {
      frame.ship_flags = 0;
      frame.marker = (Object *)object_find(frame.screen[frame.object_index + 0xb]);
      frame.ship_type = geoload_classify_combat_model(frame.marker->name,&frame.ship_flags);
      if (((frame.marker->id == (unsigned char *)combat_silent_marker_a) || (frame.marker->id == (unsigned char *)combat_silent_marker_b)) || (frame.marker->id == (unsigned char *)combat_silent_marker_c)) {
        g_ship_explosion_active = '\0';
      }
      if (frame.ship_type == -2) {
        if (frame.ship_flags == 0x40000) {
          *(Object **)&g_Combat_211380->field_0x30 = frame.marker;
        }
        else if (frame.ship_flags == 0x20000) {
          *(Object **)&g_Combat_211380->field_0x38 = frame.marker;
        }
        else {
          if (frame.ship_flags != 0x10000) goto load_ship;
          *(Object **)&g_Combat_211380->field_0x34 = frame.marker;
          g_vmstate->teamLead = frame.marker;
        }
      }
      else {
load_ship:
        if (frame.ship_type != -1 && frame.ship_type < 11) {
          if ((*(unsigned int *)&frame.marker->flags & 0x20) == 0) {
            frame.skip_marker = 1;
          }
          else {
            frame.skip_marker = 0;
          }
          if (!frame.skip_marker) {
            frame.tactics = (undefined *)geoload_tactics_file(frame.marker);
            if ((-1 < frame.ship_type) && (frame.ship_type < 0xb)) {
              *(int *)(&g_combat_ship_counts + frame.ship_type * 4) += 1;
            }
            if (frame.ship_type == 2) {
              if (*(int *)&g_Combat_211380->field_0x10 != 0) {
                mono_print("Screen %d contains multiple enterprise aliases.\n",room_id);
              }
              else {
                frame.ship_flags = 0xde00;
                *(char **)&g_Combat_211380->field_0xc = geoload_create_combat_ship(2,frame.ship_flags,frame.tactics,0);
                *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0x1c) = 0;
                *(undefined4 *)&g_Combat_211380->field_0x10 =
                     *(undefined4 *)&g_Combat_211380->field_0xc;
                if ((*(int *)&frame.marker->anim) >> 0x10 != -1) {
                  frame.heading = (int)((double)frame.marker->spriteId / enterprise_heading_degrees * enterprise_heading_units);
                }
                geoload_94c31(*(undefined4 *)&g_Combat_211380->field_0xc,frame.heading,0,0);
                mono_print("Radius: %f\n", (double)*(float *)(*(int *)&g_Combat_211380->field_0xc + 0x2c));
                frame.slot = 0;
              }
            }
            else {
              *(char **)&g_Combat_211380->field_0x4 = geoload_create_combat_ship(frame.ship_type,frame.ship_flags,frame.tactics,frame.ship_count);
              *(uint *)(*(int *)&g_Combat_211380->field_0x4 + 0x1c) = frame.ship_count;
              *(undefined4 *)(&g_Combat_211380->field_0x10 + frame.ship_count * 4) =
                   *(undefined4 *)&g_Combat_211380->field_0x4;
              frame.entity = *(int *)&g_Combat_211380->field_0x4;
              frame.effect_scale = (*(float *)(frame.entity + 0x30) + *(float *)(frame.entity + 0x34) + *(float *)(frame.entity + 0x38)) / combat_dimension_count;
              frame.effect_scale /= combat_effect_scale;
              menu_96c73(*(int *)(*(int *)(frame.entity + 0x704) + 0xb0),frame.effect_scale);
              menu_96c73(*(int *)(*(int *)(frame.entity + 0x70c) + 0xb0),frame.effect_scale);
              frame.slot = frame.ship_count;
              ai_76aea(*(undefined4 *)&g_Combat_211380->field_0x4);
              switch (frame.ship_type) {
              case 4:
                if (g_ship_explosion_active) {
                  sound_cue_play(0x38,0);
                }
                break;
              case 0:
                if (g_ship_explosion_active) {
                  sound_cue_play(0x39,0);
                }
                break;
              case 5:
                sound_cue_play(0x3a,0);
                break;
              case 7:
                sound_cue_play(0x3b,0);
                break;
              case 3:
                sound_cue_play(0x3c,0);
                break;
              case 9:
                sound_cue_play(0x3c,0);
                break;
              case 1:
                sound_cue_play(0x3d,0);
                break;
              default:
                break;
              }
            }
            frame.entity = *(int *)(&g_Combat_211380->field_0x10 + frame.slot * 4);
            if ((*(int *)&frame.marker->anim) >> 0x10 != -1) {
              frame.heading = (int)((double)frame.marker->spriteId / ship_heading_degrees * ship_heading_units);
            }
            geoload_94c31(frame.entity,frame.heading,0,0);
            frame.coordinate = frame.marker->x * 10;
            frame.position[0] = (float)frame.coordinate;
            frame.coordinate = frame.marker->y * 10;
            frame.position[1] = (float)frame.coordinate;
            frame.coordinate = frame.marker->z * 10;
            frame.position[2] = (float)frame.coordinate;
            if (frame.ship_type == 2) {
              frame.camera_x = frame.position[0] * combat_camera_scale;
              frame.camera_y = frame.position[1] * combat_camera_scale;
              frame.camera_z = frame.position[2] * combat_camera_scale;
              frame.dimensions = (float *)(*(int *)(*(int *)(*(int *)(frame.entity + 0xc4) + 0x18) + 8) + 0x10);
              if (*frame.dimensions > frame.dimensions[1]) {
                frame.max_xy = *frame.dimensions;
              }
              else {
                frame.max_xy = frame.dimensions[1];
              }
              if (frame.max_xy > frame.dimensions[2]) {
                if (*frame.dimensions > frame.dimensions[1]) {
                  frame.second_max_xy = *frame.dimensions;
                }
                else {
                  frame.second_max_xy = frame.dimensions[1];
                }
                frame.max_xyz = frame.second_max_xy;
              }
              else {
                frame.max_xyz = frame.dimensions[2];
              }
              frame.camera_offset = frame.max_xyz * combat_camera_extent;
            }
            geoload_place_ship(frame.entity,frame.position);
            if (frame.marker->talk[0]) {
              *(char **)(frame.entity + 0x14) = util_27a08(frame.marker->talk);
            }
            else {
              *(undefined4 *)(frame.entity + 0x14) = 0;
            }
            // The screen marker stores shield level and cloak timing in its packed state.
            if ((*(int *)&frame.marker->flagsHi >> 24) > 0 &&
                (*(int *)&frame.marker->flagsHi >> 24) < 6) {
              *(int *)(frame.entity + 0x3c) = (*(int *)&frame.marker->flagsHi >> 24) - 1;
              if (frame.slot == 0) {
                fx_7a025(*(undefined4 *)(frame.entity + 0x3c));
              }
            }
            else {
              if (frame.slot == 0) {
                g_space_fx_mode = 0;
              }
              else {
                *(undefined4 *)(frame.entity + 0x3c) = 0;
              }
            }
            if ((*(int *)&frame.marker->state >> 16) != -1 &&
                (*(int *)&frame.marker->state >> 16) != 0) {
              fx_set_cloak_level(frame.entity,0x4000);
              *(int *)(frame.entity + 0x7c0) = g_game_clock + (*(int *)&frame.marker->state >> 16) * 0x123;
              *(int *)(frame.entity + 0x7b8) = g_game_clock + (*(int *)&frame.marker->state >> 16) * 0x91;
              if ((*(int *)&frame.marker->state >> 16) < 2) {
                audio_7515c(0x3f,0x123,0);
              }
            }
            else if ((*(int *)&frame.marker->state >> 16) == -1 ||
                     (*(int *)&frame.marker->state >> 16) == 0) {
              *(undefined4 *)(frame.entity + 0x110) = 0;
            }
            if (frame.marker->phaser != (void *)0x0) {
              frame.strength_scale = (int)*(byte *)((char *)frame.marker->phaser + 8);
              frame.effect_scale = (float)frame.strength_scale / combat_hull_divisor;
              *(int *)(frame.entity + 0x40) = (int)((float)frame.strength_scale * frame.effect_scale);
              *(undefined4 *)(frame.entity + 0x44) = 100;
              frame.strength_scale = (int)*(byte *)((char *)frame.marker->phaser + 6);
            }
            else {
              *(undefined4 *)(frame.entity + 0x40) = 0x32;
              *(undefined4 *)(frame.entity + 0x44) = 100;
              frame.strength_scale = 100;
            }
            if (frame.ship_type != 2) {
              frame.difficulty = g_difficulty;
              if (frame.difficulty == 0) {
                frame.strength_scale >>= 1;
              }
              else if (frame.difficulty == 2) {
                frame.strength_scale <<= 1;
              }
              if (frame.strength_scale != 100) {
                gl_708ba(*(undefined4 *)(frame.entity + 0x564),0x100e,frame.strength_scale);
                mono_print("Scaled ship system %d\n",frame.strength_scale);
              }
            }
            if (frame.marker->lookEntries != (void *)0x0) {
              geoload_collect_marker_ids(frame.entity,frame.marker->lookEntries);
            }
            *(int *)(*(int *)(frame.entity + 0x564) + 0xd0) =
                 *(int *)((int)&frame.marker->field16_0x2c + 2) >> 0x18;
            *(int *)(*(int *)(frame.entity + 0x564) + 0xd4) =
                 *(int *)((int)&frame.marker->field16_0x2c + 3) >> 0x18;
            *(Object **)(frame.entity + 0xcc) = frame.marker;
            frame.ship_count++;
            sounds_sound_confused();
          }
        }
      }
    }
    units_control_audio(frame.scanner_sample,6,8,0,shiploop_get_dat_102ac4());
    *(uint *)g_Combat_211380 = frame.ship_count;
    for (frame.object_index = 1; frame.object_index < frame.ship_count; frame.object_index++) {
      *(undefined4 *)(*(int *)(&g_Combat_211380->field_0x10 + frame.object_index * 4) + 0x548) =
           *(undefined4 *)&g_Combat_211380->field_0xc;
    }
    if (*(int *)&g_Combat_211380->field_0x10 == 0) {
      mono_print("%s\n","Screen has no enterprise alias.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\space\\geoload.cpp",0x680);
      sttng_fatal_error(0,"Screen has no enterprise alias.",config_error_exit_code());
    }
    sounds_sound_confused();
    runtime_c00c8(**(undefined4 **) (*(int *)(*(int *)(*(int *)&g_Combat_211380->field_0xc + 0xc4) + 0x18) + 8));
    sounds_sound_confused();
    *(float *)&g_Camera_211344->field_0x1c = frame.camera_x;
    *(float *)&g_Camera_211344->field_0x20 = frame.camera_z - frame.camera_offset;
    *(float *)&g_Camera_211344->field_0x24 = -frame.camera_y;
    runtime_b96b0(&g_Camera_211344->field_0x1c);
    *(undefined4 *)&g_Camera_211344->field_0x4 = 0;
    *(undefined4 *)&g_Camera_211344->field_0x8 = 0;
    *(undefined4 *)&g_Camera_211344->field_0xc = 0;
    runtime_b96f8(*(undefined4 *)&g_Camera_211344->field_0x4, *(undefined4 *)&g_Camera_211344->field_0x8, *(undefined4 *)&g_Camera_211344->field_0xc);
    *(undefined4 *)g_Camera_211344 = 0;
    geoload_space_combat_settings();
    if (*(int *)&g_Combat_211380->field_0x30 != 0) {
      ai_7696e(*(undefined4 *)&g_Combat_211380->field_0x30);
    }
    exit_error_unknown_engage(2);
    if (*DAT_001896a4 == 0) {
      for (frame.object_index = 0; frame.object_index < 5; frame.object_index++) {
        frame.shield_indicator = *(undefined1 **)(DAT_001896a4[0x12] + (frame.object_index + 0x23) * 0x54 + 0x20);
        *frame.shield_indicator = 0;
      }
      frame.shield_indicator = *(undefined1 **)(DAT_001896a4[0x12] + (g_space_fx_mode + 0x23) * 0x54 + 0x20);
      *frame.shield_indicator = 1;
    }
    if (*(int *)&g_Combat_211380->field_0xc != 0) {
      *(int *)(*(int *)&g_Combat_211380->field_0xc + 0x7b8) = g_game_clock + 0x369;
    }
  }
  return;
}
#undef DAT_001896a4

/** @brief (not yet identified)
 *  @note DOS VA 0x96267, 131 bytes. */
void geoload_collect_marker_ids(int param_1,int *param_2)

{
  int *local_18;
  uint local_14;
  
  local_14 = 0;
  for (local_14 = 0; local_14 < 0x10; local_14++) {
    *(undefined4 *)(local_14 * 4 + param_1 + 0xd0) = 0;
  }
  local_14 = 0;
  for (local_18 = param_2; local_18 != (int *)0x0; local_18 = (int *)local_18[2]) {
    if (*local_18 != 0) {
      *(int *)(local_14++ * 4 + param_1 + 0xd0) = *local_18;
    }
  }
  return;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x962ea, 288 bytes. */
void geoload_update_ship_map_cells(void)

{
  float pos[3];
  int ship;
  uint i;

  if (g_Combat_211380 != (Combat *)0x0) {
    for (i = 0; i < *(uint *)g_Combat_211380; i++) {
      ship = *(int *)(&g_Combat_211380->field_0x10 + i * 4);
      if (ship != 0) {
        runtime_bb638(*(undefined4 *)(ship + 0xc4),pos);
        if (*(int *)(ship + 0xcc) != 0) {
          if (*(int *)(ship + 0x24) != 0) {
            *(unsigned char *)(*(int *)(ship + 0xcc) + 4) &= 0xdf;
          }
          else {
            *(unsigned char *)(*(int *)(ship + 0xcc) + 4) |= 0x20;
          }
          *(int *)(*(int *)(ship + 0xcc) + 0x10) = (int)(pos[0] / g_world_units_per_cell);
          *(int *)(*(int *)(ship + 0xcc) + 0x14) = (int)(pos[1] / g_world_units_per_cell);
          *(int *)(*(int *)(ship + 0xcc) + 0x18) = (int)(pos[2] / g_world_units_per_cell);
          *(undefined4 *)(*(int *)(ship + 0xcc) + 0x104) = 1;
        }
      }
    }
  }
}

extern char * PTR_s_chodak_00167ff0;
/** @brief (inferred [inf]) contains the string "Space combat settings\\n\\n"
 *  @note DOS VA 0x9640a, 200 bytes. */
void geoload_space_combat_settings(void)

{
  uint local_14;
  
  if (g_Combat_211380 != (Combat *)0x0) {
    mono_print("Space combat settings\n\n");
    mono_print("---------------------\n");
    mono_print(" number ships: %d\n",*(undefined4 *)g_Combat_211380);
    mono_print("---------------------\n");
    for (local_14 = 0; local_14 < *(uint *)g_Combat_211380; local_14++) {
      mono_print("[%d] type:%d name:%s\n",local_14 + 1, *(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_14 * 4) + 0x15) >> 0x18, (&PTR_s_chodak_00167ff0) [*(int *)(*(int *)(&g_Combat_211380->field_0x10 + local_14 * 4) + 0x15) >> 0x18]);
    }
  }
  return;
}

/** @brief Classifies a model name and fills the flags used by combat object loading.
 *  @note DOS VA 0x964d2. */
undefined4 geoload_classify_combat_model(char *resource_name,uint *object_flags)

{
  if (10 < strlen(resource_name)) {
    resource_name[10] = '\0';
  }
  if (runtime_b2dfb(resource_name,"chodak") == 0) {
    *(byte *)((char *)object_flags + 1) |= 0xfe;
    return 0;
  }
  if (runtime_b2dfb(resource_name,"romulan") == 0) {
    *(byte *)((char *)object_flags + 1) |= 0xfe;
    return 1;
  }
  if (runtime_b2dfb(resource_name,"enterprise") == 0) {
    *(byte *)((char *)object_flags + 1) |= 0xde;
    return 2;
  }
  if (runtime_b2dfb(resource_name,"klingon") == 0) {
    *object_flags = *object_flags | 0x800fe00;
    return 3;
  }
  if (runtime_b2dfb(resource_name,"mother") == 0) {
    *object_flags = *object_flags | 0x8007e00;
    return 9;
  }
  if (runtime_b2dfb(resource_name,"probe") == 0) {
    *(byte *)((char *)object_flags + 1) |= 0x86;
    return 4;
  }
  if (runtime_b2dfb(resource_name,"ferengi") == 0) {
    *object_flags = *object_flags | 0x800de00;
    return 5;
  }
  if (runtime_b2dfb(resource_name,"starbase") == 0) {
    *object_flags = *object_flags | 0x8008000;
    return 6;
  }
  if (runtime_b2dfb(resource_name,"garidian") == 0) {
    *(byte *)((char *)object_flags + 1) |= 0xfe;
    return 7;
  }
  if (runtime_b2dfb(resource_name,"shuttle") == 0) {
    *object_flags = *object_flags | 0x8008000;
    return 8;
  }
  if (runtime_b2dfb(resource_name,"exit") == 0) {
    *object_flags = 0x10000;
    return 0xfffffffe;
  }
  if (runtime_b2dfb(resource_name,"warp") == 0) {
    *object_flags = 0x20000;
    return 0xfffffffe;
  }
  if (runtime_b2dfb(resource_name,"enter") == 0) {
    *object_flags = 0x40000;
    return 0xfffffffe;
  }
  return 0xffffffff;
}

extern char * PTR_s_tybak_bin_001680bc;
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
    if (self->id == (void *)g_tactics_files[i].id) {
      return g_tactics_files[i].file;
    }
  } while (g_tactics_files[i++].id != -1);
  return 0;
}
