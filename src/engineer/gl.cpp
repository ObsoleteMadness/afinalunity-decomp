/** @file gl.cpp */

#define NOPROTO_gl_reset_all_damage
#define NOPROTO_mech_draw_unit_info
#define NOPROTO_gl_debug_stub_a
#define NOPROTO_gl_debug_stub_b
#define NOPROTO_gl_debug_stub_c
#define NOPROTO_gl_palette_flush
#define NOPROTO_gl_palette_queue_init

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "space_env.h"
extern undefined4 g_player_ship;  /**< DOS 0x1896a8 */
extern undefined1 g_pal_queue_buf;  /**< DOS 0x210b38 */

/** Engineering environment record (freed by mech_engineering_destroy); +0xac is a toggled byte flag here. [asm] (DOS 0x1896a0) */
extern undefined4 g_engineering_env;  /**< DOS 0x1896a0 */

/** Mouse pointer X. [asm] (DOS 0x158384) */
extern undefined4 g_mouse_x;  /**< DOS 0x158384 */

/** Shadow VGA palette, 256 x 3 bytes (0x300). [asm] (DOS 0x20f6e8) */
extern undefined1 g_palette;  /**< DOS 0x20f6e8 */

/** Green byte of palette colour 0 (g_palette + 1). [asm] (DOS 0x20f6e9) */
extern undefined1 g_palette_c0_g;  /**< DOS 0x20f6e9 */

/** Blue byte of palette colour 0 (g_palette + 2). [asm] (DOS 0x20f6ea) */
extern undefined1 g_palette_c0_b;  /**< DOS 0x20f6ea */

/** Flag set to 1 in flight_combined_reactor_output. [inf] (DOS 0x210e04) */
extern undefined1 g_space_redraw;  /**< DOS 0x210e04 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern undefined4 g_reactor_warning_active;  /**< DOS 0x210df8 */

/** First data byte of the palette-change queue buffer. [inf] (DOS 0x210b39) */
extern undefined1 g_pal_queue_buf_data;  /**< DOS 0x210b39 */

/** Table of 0x30-byte slot records cleared by gl_reset_timers. [inf] (DOS 0x161388) */
extern undefined1 g_gl_slot_table;  /**< DOS 0x161388 */

/** Palette colour 1 onwards (g_palette + 3), queued by gl_update_diagram_colors (0xc bytes). [asm] (DOS 0x20f6eb) */
extern undefined1 g_palette_c1;  /**< DOS 0x20f6eb */

/** Cached copy of object field +0x60 used to skip redundant updates in gl_draw_power_columns. [inf] (DOS 0x164bd0) */
extern undefined4 g_gl_drawn_power_used;  /**< DOS 0x164bd0 */

/** Cached copy of object field +0x38. [inf] (DOS 0x164bd4) */
extern undefined4 g_gl_drawn_power_available;  /**< DOS 0x164bd4 */

/** Cached copy of object field +0x64. [inf] (DOS 0x164bd8) */
extern undefined4 g_gl_drawn_repair_power;  /**< DOS 0x164bd8 */

/** Game-clock deadline until which the ship power update is paused. [inf] (DOS 0x210d48) */
extern undefined4 g_power_pause_deadline;  /**< DOS 0x210d48 */

/** Non-zero while the power screen is up (checked with ui mode 9). [inf] (DOS 0x210ae4) */
extern undefined1 g_power_screen_active;  /**< DOS 0x210ae4 */

/** Set to 1 once the first power update has run. [inf] (DOS 0x210d44) */
extern undefined4 g_power_update_started;  /**< DOS 0x210d44 */
void gl_reset_all_damage(void);
void gl_debug_stub_a(void);
void gl_debug_stub_b(void);
void gl_debug_stub_c(void);


int crt_sprintf(...);
void gl_palette_flush(void);
void gl_palette_queue_init(void);

extern const byte enterprise_unit_defaults[35 * 0x9c];  /**< DOS 0x162a28 */
extern const byte other_ship_unit_defaults[20 * 0x9c];  /**< DOS 0x163f7c */

/** Percent of units 8-11: their power (+0x30) against their maximum (+0x38).
 *  @note DOS VA 0x6fa2b [asm]. */
int ship_units08_11_percent(int ship)
{
  char *units;
  int power;
  int maximum;

  units = *(char **)(ship + 0x20);
  power = *(int *)(units + 0x510);
  maximum = *(int *)(units + 0x518);
  power += *(int *)(units + 0x5ac);
  maximum += *(int *)(units + 0x5b4);
  power += *(int *)(units + 0x648);
  maximum += *(int *)(units + 0x650);
  power += *(int *)(units + 0x6e4);
  maximum += *(int *)(units + 0x6ec);
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of units 15-16: their power (+0x30) against their maximum (+0x38).
 *  @note DOS VA 0x6facf [asm]. */
int ship_units15_16_percent(int ship)
{
  char *units;
  int power;
  int maximum;

  units = *(char **)(ship + 0x20);
  power = *(int *)(units + 0x954);
  maximum = *(int *)(units + 0x95c);
  power += *(int *)(units + 0x9f0);
  maximum += *(int *)(units + 0x9f8);
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of the shield units 0-7: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fb43 [asm]. */
int ship_shield_percent(int ship)
{
  char *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = g_player_ship;
  units = *(char **)(ship + 0x20);
  power = *(int *)(units + 0x30);
  maximum = *(int *)(units + 0x38);
  power += *(int *)(units + 0x3d8);
  maximum += *(int *)(units + 0x3e0);
  power += *(int *)(units + 0xcc);
  maximum += *(int *)(units + 0xd4);
  power += *(int *)(units + 0x474);
  maximum += *(int *)(units + 0x47c);
  power += *(int *)(units + 0x168);
  maximum += *(int *)(units + 0x170);
  power += *(int *)(units + 0x2a0);
  maximum += *(int *)(units + 0x2a8);
  power += *(int *)(units + 0x33c);
  maximum += *(int *)(units + 0x344);
  power += *(int *)(units + 0x204);
  maximum += *(int *)(units + 0x20c);
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of the power units 32-34: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fc4f [asm]. */
int ship_power_percent(int ship)
{
  char *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = g_player_ship;
  units = *(char **)(ship + 0x20);
  power = *(int *)(units + 0x13b0);
  maximum = *(int *)(units + 0x13b8);
  power += *(int *)(units + 0x144c);
  maximum += *(int *)(units + 0x1454);
  power += *(int *)(units + 0x14e8);
  maximum += *(int *)(units + 0x14f0);
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of the weapon units 13-18: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fce9 [asm]. */
int ship_weapons_percent(int ship)
{
  char *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = g_player_ship;
  units = *(char **)(ship + 0x20);
  power = *(int *)(units + 0x81c);
  maximum = *(int *)(units + 0x824);
  power += *(int *)(units + 0x8b8);
  maximum += *(int *)(units + 0x8c0);
  power += *(int *)(units + 0x954);
  maximum += *(int *)(units + 0x95c);
  power += *(int *)(units + 0x9f0);
  maximum += *(int *)(units + 0x9f8);
  power += *(int *)(units + 0xa8c);
  maximum += *(int *)(units + 0xa94);
  power += *(int *)(units + 0xb28);
  maximum += *(int *)(units + 0xb30);
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of the engine units 27-31: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fdcb [asm]. */
int ship_engines_percent(int ship)
{
  char *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = g_player_ship;
  units = *(char **)(ship + 0x20);
  power = *(int *)(units + 0x10a4);
  maximum = *(int *)(units + 0x10ac);
  power += *(int *)(units + 0x1140);
  maximum += *(int *)(units + 0x1148);
  power += *(int *)(units + 0x11dc);
  maximum += *(int *)(units + 0x11e4);
  power += *(int *)(units + 0x1278);
  maximum += *(int *)(units + 0x1280);
  power += *(int *)(units + 0x1314);
  maximum += *(int *)(units + 0x131c);
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of units 8-12: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fe95 [asm]. */
int ship_units08_12_percent(int ship)
{
  char *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = g_player_ship;
  units = *(char **)(ship + 0x20);
  power = *(int *)(units + 0x510);
  maximum = *(int *)(units + 0x518);
  power += *(int *)(units + 0x5ac);
  maximum += *(int *)(units + 0x5b4);
  power += *(int *)(units + 0x648);
  maximum += *(int *)(units + 0x650);
  power += *(int *)(units + 0x6e4);
  maximum += *(int *)(units + 0x6ec);
  power += *(int *)(units + 0x780);
  maximum += *(int *)(units + 0x788);
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of all the ship's units: total power (+0x30) against total maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6ff5f [asm]; fx uses it to scale shield damage. */
int ship_total_power_percent(int ship)
{
  char *units;
  int power;
  int maximum;
  int i;

  power = 0;
  maximum = 0;
  if (ship == 0)
    ship = g_player_ship;
  units = *(char **)(ship + 0x20);
  for (i = 0; i < *(int *)(ship + 0x24); i++) {
    power += *(int *)(i * 0x9c + units + 0x30);
    maximum += *(int *)(i * 0x9c + units + 0x38);
  }
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Set each unit's power request (+0x98) from its type: types 3 and 4 ask for their maximum (+0x38); types 5 and 6 ask
 *  for the maximum scaled by a ship pool value (ship +0x58: +0x14 or +0x30, per 100) and the unit's stability (+0x78,
 *  per 110), and that also becomes the unit's level (+0x90).  The player's ship when ship is 0.
 *  @note DOS VA 0x6fffb [asm]. */
void ship_set_power_requests(int ship)
{
  char *units;
  char *pools;
  int i;
  int type;

  if (ship == 0)
    ship = g_player_ship;
  units = *(char **)(ship + 0x20);
  pools = (char *)(ship + 0x58);
  for (i = 0; i < *(int *)(ship + 0x24); i++) {
    type = *(int *)(i * 0x9c + units + 0x20);
    if (type == 3 || type == 4) {
      *(int *)(i * 0x9c + units + 0x98) = *(int *)(i * 0x9c + units + 0x38);
    } else if (type == 5) {
      *(int *)(i * 0x9c + units + 0x98) = *(int *)(i * 0x9c + units + 0x38) * (*(int *)(pools + 0x14) / 100.0) *
                                          (*(int *)(i * 0x9c + units + 0x78) / 110.0);
      *(int *)(i * 0x9c + units + 0x90) = *(int *)(i * 0x9c + units + 0x98);
    } else if (type == 6) {
      *(int *)(i * 0x9c + units + 0x98) = *(int *)(i * 0x9c + units + 0x38) * (*(int *)(pools + 0x30) / 100.0) *
                                          (*(int *)(i * 0x9c + units + 0x78) / 110.0);
      *(int *)(i * 0x9c + units + 0x90) = *(int *)(i * 0x9c + units + 0x98);
    }
  }
}

/** @brief Puts all the player's units back in their starting state and the alert level to 0.
 *  @note DOS VA 0x70173, 129 bytes. */
void gl_reset_all_damage(void)

{
  if ((*(SHIPUNIT **)&g_player_ship) != 0) {
    memcpy((void *)(*(SHIPUNIT **)&g_player_ship)->field32_0x20, enterprise_unit_defaults, (*(SHIPUNIT **)&g_player_ship)->field33_0x24 * 0x9c);
  }
  gl_reset_timers((*(SHIPUNIT **)&g_player_ship));
  gl_init_power_block((*(SHIPUNIT **)&g_player_ship),&(*(SHIPUNIT **)&g_player_ship)->field_0x58);
  mono_print("\n\n\n\nDAMAGE RESET\n\n\n\n");
  fx_set_alert_level_quiet(0);
  g_space_redraw = 1;
  return;
}

extern char g_unit_gauges[];          /**< DOS 0x161364: engineering gauges, 0x30 bytes each */
extern int g_shield_unit_order[8];    /**< DOS 0x164bac: shield gauge i shows unit 0, 6, 1, 7, 2, 4, 5, 3 */

/** One gauge of the engineering display (g_unit_gauges). [asm] gl_link_unit_gauges */
struct GaugeRecord { int limit; int percent; byte unknown_08[0x24]; char *unit; /**< +0x2c */ };

/** One engineering unit of a ship (0x9c bytes, list at ship +0x20). [asm] gl_link_unit_gauges */
struct EngineeringUnitRecord {
  byte unknown_00[0x30];
  int power, power_limit, power_max;   /**< +0x30 */
  byte unknown_3c[0x24];
  int damage, damage_limit;            /**< +0x60, out of 180 */
  byte unknown_68[0x20];
  GaugeRecord *power_gauge, *damage_gauge;   /**< +0x88 */
  byte unknown_90[0xc];
};

/** Link each engineering unit to its two gauges (0x30-byte records at 0x161364: gauge 2i+1 its power, gauge 2i its
 *  damage; gauges 0-15 show the shields in g_shield_unit_order) and fill them: power % (+0x30 / +0x38 at +4, +0x34 /
 *  +0x38 at +0) and damage (+0x64, +0x60 per 180, in percent).  Non-player ships that have a crew record (+0x4c) get
 *  no gauges.  Then rebuild the hit zones (gl_build_zone_lists) and gl_reset_timers.
 *  @note DOS VA 0x70220 [asm]. */
void gl_link_unit_gauges(SHIPUNIT *self)
{
  EngineeringUnitRecord *units;
  GaugeRecord *gauges;
  int power_gauge;
  int damage_gauge;
  unsigned int i;
  int unit;
  int value;

  units = *(EngineeringUnitRecord **)((char *)self + 0x20);
  gauges = (GaugeRecord *)g_unit_gauges;
  if (*(int *)((char *)self + 0x4c) == 0 || (int)self == g_player_ship) {
    for (i = 0; i < *(unsigned int *)((char *)self + 0x24); i++) {
      if (i <= 7)
        unit = g_shield_unit_order[i];
      else
        unit = i;
      damage_gauge = i * 2;
      power_gauge = i * 2 + 1;
      units[unit].power_gauge = &gauges[power_gauge];
      units[unit].damage_gauge = &gauges[damage_gauge];
      value = (float)units[unit].power / units[unit].power_max * 100.0;
      gauges[power_gauge].percent = value;
      value = (float)units[unit].power_limit / units[unit].power_max * 100.0;
      gauges[power_gauge].limit = value;
      value = units[unit].damage_limit / 180.0 * 100.0;
      gauges[damage_gauge].limit = value;
      value = units[unit].damage / 180.0 * 100.0;
      gauges[damage_gauge].percent = value;
      gauges[power_gauge].unit = (char *)&units[unit];
      gauges[damage_gauge].unit = (char *)&units[unit];
    }
  } else {
    for (i = 0; i < *(unsigned int *)((char *)self + 0x24); i++) {
      units[i].power_gauge = 0;
      units[i].damage_gauge = 0;
    }
  }
  gl_build_zone_lists(self);
  gl_reset_timers(self);
}

/** @brief Detaches the gauges from the ship's units and frees its zone lists.
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x12497c.
 *  @note DOS VA 0x70430, 227 bytes. */
void gl_ship_unlink_gauges(SHIPUNIT *self)

{
  uint local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  local_14 = self->field32_0x20;
  if (((uint)(self->field46_0x4c) == (uint)(0)) || ((uint)(self) == (uint)(g_player_ship))) {
    for (local_20 = 0; local_20 < self->field33_0x24; local_20++) {
      local_1c = *(int *)(local_20 * 0x9c + local_14 + 0x88);
      local_18 = *(int *)(local_20 * 0x9c + local_14 + 0x8c);
      if (local_1c != 0) {
        *(undefined4 *)(local_1c + 0x2c) = 0;
      }
      if (local_18 != 0) {
        *(undefined4 *)(local_18 + 0x2c) = 0;
      }
      *(undefined4 *)(local_20 * 0x9c + local_14 + 0x88) = 0;
      *(undefined4 *)(local_20 * 0x9c + local_14 + 0x8c) = 0;
    }
    self->field46_0x4c = 0;
    gl_reset_timers(self);
  }
  gl_free_zone_lists(self);
  return;
}

/** @brief Creates a ship's engineering record and its units; the player's record is kept when it exists. */
SHIPUNIT * gl_ship_create(int param_1)

{
  SHIPUNIT *local_1c;
  void *pvVar2;

  int bVar3 = 1;
  if ((param_1 == 0) || (*(int *)(param_1 + 0x15) >> 0x18 == 2)) {
    if (g_player_ship != 0) {
      local_1c = (SHIPUNIT *)(g_player_ship);
      bVar3 = 0;
    }
    else {
      local_1c = (SHIPUNIT *)(mem_alloc(0xf8,"SHIP UNIT","..\\engineer\\gl.cpp",0xef));
    }
    if (local_1c == (SHIPUNIT *)0x0) {
      mono_print("%s\n","Could not create global enterprise system.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0xf2);
      sttng_fatal_error(0,"Could not create global enterprise system.",config_error_exit_code());
    }
    *(undefined4 *)&local_1c->field_0x50 = 2;
    local_1c->field33_0x24 = 0x23;
    if (bVar3) {
      pvVar2 = mem_alloc(0x1554,"Units","..\\engineer\\gl.cpp",0xf9);
      if (pvVar2 == (void *)0x0) {
        mono_print("%s\n","Could not create system units.");
        mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0xfa);
        sttng_fatal_error(0,"Could not create system units.",config_error_exit_code());
      }
      memcpy(pvVar2, enterprise_unit_defaults, local_1c->field33_0x24 * 0x9c);
      local_1c->field32_0x20 = (int)pvVar2;
    }
    strcpy((char *)local_1c,"Enterprise");
  }
  else {
    local_1c = (SHIPUNIT *)(mem_alloc(0xf8,"SHIP UNIT","..\\engineer\\gl.cpp",0x105));
    if (local_1c == (SHIPUNIT *)0x0) {
      mono_print("%s\n","Could not create ship system.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0x106);
      sttng_fatal_error(0,"Could not create ship system.",config_error_exit_code());
    }
    pvVar2 = mem_alloc(0xc30,"GenUnits","..\\engineer\\gl.cpp",0x108);
    if (pvVar2 == (void *)0x0) {
      mono_print("%s\n","Could not create system units.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0x109);
      sttng_fatal_error(0,"Could not create system units.",config_error_exit_code());
    }
    *(int *)&local_1c->field_0x50 = *(signed char *)(param_1 + 0x18);
    local_1c->field33_0x24 = 0x14;
    local_1c->field32_0x20 = (int)pvVar2;
    memcpy(pvVar2, other_ship_unit_defaults, local_1c->field33_0x24 * 0x9c);
  }
  if (bVar3) {
    gl_init_power_block(local_1c,&local_1c->field_0x58);
    local_1c->field51_0x54 = 0;
    *(undefined4 *)&local_1c->field_0xc0 = 0;
    *(undefined4 *)&local_1c->field_0xc4 = 0;
    *(undefined4 *)&local_1c->field_0xc8 = 0;
    *(undefined4 *)&local_1c->field_0xcc = 0;
    *(undefined4 *)&local_1c->field_0xd0 = 0;
    *(undefined4 *)&local_1c->field_0xd4 = 0;
    *(undefined4 *)&local_1c->field_0xd8 = 0;
    *(undefined4 *)&local_1c->field_0xdc = 0;
    *(undefined4 *)&local_1c->field_0xe0 = 0;
    *(undefined4 *)&local_1c->field_0xe4 = 0;
    *(undefined4 *)&local_1c->field_0xe8 = 0;
    *(undefined4 *)&local_1c->field_0xec = 0;
    *(undefined4 *)&local_1c->field_0xf0 = 0;
    *(undefined4 *)&local_1c->field_0xf4 = 0;
  }
  if (param_1 != 0) {
    *(SHIPUNIT **)(param_1 + 0x564) = local_1c;
    local_1c->field46_0x4c = param_1;
  }
  else {
    local_1c->field46_0x4c = 0;
  }
  ai_hold_current_power(local_1c);
  return local_1c;
}

/** Scale the selected units' current and maximum power by a percentage.
 *  @note DOS VA 0x708ba. */
void gl_units_scale_power(int ship, int unit_type, int percent)
{
  int unit;
  float scale;
  unsigned i;

  scale = percent / 100.0;
  for (i = 0; i < *(unsigned *)(ship + 0x24); i++) {
    unit = *(int *)(ship + 0x20) + i * 0x9c;
    if (unit_type == 0x100e || *(int *)(unit + 0x20) == unit_type) {
      *(int *)(unit + 0x30) = *(int *)(unit + 0x30) * scale;
      *(int *)(unit + 0x38) = *(int *)(unit + 0x38) * scale;
      *(int *)(unit + 0x98) = *(int *)(unit + 0x38);
      *(int *)(unit + 0x60) = 0;
    }
  }
}

/** @brief Sets power, maximum and nominal power of all units of a type (0x100e: every type).
 *  @note DOS VA 0x7095c, 112 bytes. */
void gl_units_set_power(int param_1,int param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5)

{
  uint uStack_18;
  int local_14;
  
  for (uStack_18 = 0; uStack_18 < *(uint *)(param_1 + 0x24); uStack_18++) {
    local_14 = *(int *)(param_1 + 0x20) + uStack_18 * 0x9c;
    if ((param_2 == 0x100e) || (*(int *)(local_14 + 0x20) == param_2)) {
      *(undefined4 *)(local_14 + 0x30) = param_5;
      *(undefined4 *)(local_14 + 0x38) = param_4;
      *(undefined4 *)(local_14 + 0x3c) = param_3;
    }
  }
  return;
}

/** @brief Sets damage and its limits for all units of a type (0x100e: every type).
 *  @note DOS VA 0x709cc, 112 bytes. */
void gl_units_set_damage(int param_1,int param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5)

{
  uint uStack_18;
  int local_14;
  
  for (uStack_18 = 0; uStack_18 < *(uint *)(param_1 + 0x24); uStack_18++) {
    local_14 = *(int *)(param_1 + 0x20) + uStack_18 * 0x9c;
    if ((param_2 == 0x100e) || (*(int *)(local_14 + 0x20) == param_2)) {
      *(undefined4 *)(local_14 + 0x60) = param_5;
      *(undefined4 *)(local_14 + 0x70) = param_4;
      *(undefined4 *)(local_14 + 0x6c) = param_3;
    }
  }
  return;
}

/** @brief Frees a ship's units and the ship's engineering record. */
void gl_ship_free(SHIPUNIT *self)

{
  if (self != (SHIPUNIT *)0x0) {
    if (self->field32_0x20 != 0) {
      mem_free(self->field32_0x20,"..\\engineer\\gl.cpp",0x188);
    }
    self->field32_0x20 = 0;
    mem_free(self,"..\\engineer\\gl.cpp",0x18c);
  }
  return;
}

/** The n-th engineering unit of the ship: a table of 0x9c-byte SHIPUNIT records. */
#define UNIT(n) (units + (n) * 0x9c)

/** @brief Makes the eight lists of units that belong with this one [inf]; ships of kind 2 (or without a kind) get other sets than the rest.
 *  @relates SHIPUNIT
 *  @note DOS VA 0x70a96, 3258 bytes. */
void gl_build_zone_lists(SHIPUNIT *self)
{
  int units;
  Menu *list;

  units = self->field32_0x20;
  if ((self->field46_0x4c == 0) || (*(int *)(self->field46_0x4c + 0x15) >> 0x18 == 2)) {
    list = 0;
    list = (Menu *)lists_append(list,UNIT(22));
    list = (Menu *)lists_append(list,UNIT(8));
    list = (Menu *)lists_append(list,UNIT(13));
    list = (Menu *)lists_append(list,UNIT(15));
    list = (Menu *)lists_append(list,UNIT(19));
    list = (Menu *)lists_append(list,UNIT(0));
    list = (Menu *)lists_append(list,UNIT(25));
    list = (Menu *)lists_append(list,UNIT(26));
    list = (Menu *)lists_append(list,UNIT(32));
    list = (Menu *)lists_append(list,UNIT(33));
    list = (Menu *)lists_append(list,UNIT(34));
    list = (Menu *)lists_append(list,UNIT(23));
    self->field34_0x28 = list;
    list = 0;
    list = (Menu *)lists_append(list,UNIT(8));
    list = (Menu *)lists_append(list,UNIT(29));
    list = (Menu *)lists_append(list,UNIT(30));
    list = (Menu *)lists_append(list,UNIT(31));
    list = (Menu *)lists_append(list,UNIT(13));
    list = (Menu *)lists_append(list,UNIT(16));
    list = (Menu *)lists_append(list,UNIT(20));
    list = (Menu *)lists_append(list,UNIT(25));
    list = (Menu *)lists_append(list,UNIT(26));
    list = (Menu *)lists_append(list,UNIT(32));
    list = (Menu *)lists_append(list,UNIT(33));
    list = (Menu *)lists_append(list,UNIT(34));
    list = (Menu *)lists_append(list,UNIT(23));
    self->field40_0x40 = list;
    list = 0;
    list = (Menu *)lists_append(list,UNIT(1));
    list = (Menu *)lists_append(list,UNIT(21));
    list = (Menu *)lists_append(list,UNIT(9));
    list = (Menu *)lists_append(list,UNIT(14));
    list = (Menu *)lists_append(list,UNIT(15));
    list = (Menu *)lists_append(list,UNIT(19));
    list = (Menu *)lists_append(list,UNIT(25));
    list = (Menu *)lists_append(list,UNIT(26));
    list = (Menu *)lists_append(list,UNIT(32));
    list = (Menu *)lists_append(list,UNIT(33));
    list = (Menu *)lists_append(list,UNIT(34));
    list = (Menu *)lists_append(list,UNIT(23));
    self->field35_0x2c = list;
    list = 0;
    list = (Menu *)lists_append(list,UNIT(7));
    list = (Menu *)lists_append(list,UNIT(9));
    list = (Menu *)lists_append(list,UNIT(20));
    list = (Menu *)lists_append(list,UNIT(16));
    list = (Menu *)lists_append(list,UNIT(25));
    list = (Menu *)lists_append(list,UNIT(26));
    list = (Menu *)lists_append(list,UNIT(32));
    list = (Menu *)lists_append(list,UNIT(33));
    list = (Menu *)lists_append(list,UNIT(34));
    list = (Menu *)lists_append(list,UNIT(23));
    self->field41_0x44 = list;
    list = 0;
    list = (Menu *)lists_append(list,UNIT(2));
    list = (Menu *)lists_append(list,UNIT(27));
    list = (Menu *)lists_append(list,UNIT(17));
    list = (Menu *)lists_append(list,UNIT(25));
    list = (Menu *)lists_append(list,UNIT(24));
    list = (Menu *)lists_append(list,UNIT(10));
    self->field36_0x30 = list;
    list = 0;
    list = (Menu *)lists_append(list,UNIT(4));
    list = (Menu *)lists_append(list,UNIT(28));
    list = (Menu *)lists_append(list,UNIT(18));
    list = (Menu *)lists_append(list,UNIT(26));
    list = (Menu *)lists_append(list,UNIT(24));
    list = (Menu *)lists_append(list,UNIT(10));
    self->field38_0x38 = list;
    list = 0;
    list = (Menu *)lists_append(list,UNIT(5));
    list = (Menu *)lists_append(list,UNIT(10));
    list = (Menu *)lists_append(list,UNIT(11));
    list = (Menu *)lists_append(list,UNIT(12));
    list = (Menu *)lists_append(list,UNIT(21));
    list = (Menu *)lists_append(list,UNIT(24));
    list = (Menu *)lists_append(list,UNIT(33));
    list = (Menu *)lists_append(list,UNIT(34));
    list = (Menu *)lists_append(list,UNIT(23));
    self->field39_0x3c = list;
    list = 0;
    list = (Menu *)lists_append(list,UNIT(3));
    list = (Menu *)lists_append(list,UNIT(8));
    list = (Menu *)lists_append(list,UNIT(12));
    list = (Menu *)lists_append(list,UNIT(16));
    list = (Menu *)lists_append(list,UNIT(20));
    list = (Menu *)lists_append(list,UNIT(32));
    self->field37_0x34 = list;
  }
  else {
    list = 0;
    list = (Menu *)lists_append(list,UNIT(8));
    list = (Menu *)lists_append(list,UNIT(10));
    list = (Menu *)lists_append(list,UNIT(7));
    list = (Menu *)lists_append(list,UNIT(13));
    list = (Menu *)lists_append(list,UNIT(14));
    list = (Menu *)lists_append(list,UNIT(17));
    list = (Menu *)lists_append(list,UNIT(12));
    self->field34_0x28 = list;
    list = 0;
    list = (Menu *)lists_append(list,UNIT(9));
    list = (Menu *)lists_append(list,UNIT(11));
    list = (Menu *)lists_append(list,UNIT(6));
    list = (Menu *)lists_append(list,UNIT(12));
    list = (Menu *)lists_append(list,UNIT(18));
    list = (Menu *)lists_append(list,UNIT(19));
    list = (Menu *)lists_append(list,UNIT(15));
    list = (Menu *)lists_append(list,UNIT(16));
    list = (Menu *)lists_append(list,UNIT(13));
    list = (Menu *)lists_append(list,UNIT(14));
    list = (Menu *)lists_append(list,UNIT(17));
    self->field39_0x3c = list;
    list = 0;
    list = (Menu *)lists_append(list,UNIT(10));
    list = (Menu *)lists_append(list,UNIT(13));
    list = (Menu *)lists_append(list,UNIT(14));
    list = (Menu *)lists_append(list,UNIT(17));
    list = (Menu *)lists_append(list,UNIT(12));
    list = (Menu *)lists_append(list,UNIT(6));
    self->field38_0x38 = list;
    list = 0;
    list = (Menu *)lists_append(list,UNIT(8));
    list = (Menu *)lists_append(list,UNIT(9));
    list = (Menu *)lists_append(list,UNIT(13));
    list = (Menu *)lists_append(list,UNIT(14));
    list = (Menu *)lists_append(list,UNIT(17));
    list = (Menu *)lists_append(list,UNIT(12));
    list = (Menu *)lists_append(list,UNIT(6));
    list = (Menu *)lists_append(list,UNIT(18));
    list = (Menu *)lists_append(list,UNIT(19));
    list = (Menu *)lists_append(list,UNIT(15));
    list = (Menu *)lists_append(list,UNIT(16));
    self->field35_0x2c = list;
    list = 0;
    list = (Menu *)lists_append(list,UNIT(18));
    list = (Menu *)lists_append(list,UNIT(15));
    list = (Menu *)lists_append(list,UNIT(16));
    list = (Menu *)lists_append(list,UNIT(13));
    list = (Menu *)lists_append(list,UNIT(14));
    list = (Menu *)lists_append(list,UNIT(17));
    self->field37_0x34 = list;
    list = 0;
    list = (Menu *)lists_append(list,UNIT(12));
    list = (Menu *)lists_append(list,UNIT(6));
    list = (Menu *)lists_append(list,UNIT(18));
    list = (Menu *)lists_append(list,UNIT(19));
    list = (Menu *)lists_append(list,UNIT(15));
    list = (Menu *)lists_append(list,UNIT(16));
    list = (Menu *)lists_append(list,UNIT(13));
    list = (Menu *)lists_append(list,UNIT(14));
    list = (Menu *)lists_append(list,UNIT(17));
    self->field36_0x30 = list;
  }
}

/** @brief Frees the eight zone lists of a ship.
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x125944.
 *  @note DOS VA 0x71750, 536 bytes. */
void gl_free_zone_lists(SHIPUNIT *self)

{
  if (((uint)(self->field46_0x4c) == (uint)(0)) || ((uint)(self) == (uint)(g_player_ship))) {
    if (self->field34_0x28 != (Menu *)0x0) {
      lists_free(self->field34_0x28,0);
    }
    self->field34_0x28 = (Menu *)0x0;
    if (self->field40_0x40 != (Menu *)0x0) {
      lists_free(self->field40_0x40,0);
    }
    self->field40_0x40 = (Menu *)0x0;
    if (self->field35_0x2c != (Menu *)0x0) {
      lists_free(self->field35_0x2c,0);
    }
    self->field35_0x2c = (Menu *)0x0;
    if (self->field41_0x44 != (Menu *)0x0) {
      lists_free(self->field41_0x44,0);
    }
    self->field41_0x44 = (Menu *)0x0;
    if (self->field36_0x30 != (Menu *)0x0) {
      lists_free(self->field36_0x30,0);
    }
    self->field36_0x30 = (Menu *)0x0;
    if (self->field38_0x38 != (Menu *)0x0) {
      lists_free(self->field38_0x38,0);
    }
    self->field38_0x38 = (Menu *)0x0;
    if (self->field39_0x3c != (Menu *)0x0) {
      lists_free(self->field39_0x3c,0);
    }
    self->field39_0x3c = (Menu *)0x0;
    if (self->field37_0x34 != (Menu *)0x0) {
      lists_free(self->field37_0x34,0);
    }
    self->field37_0x34 = (Menu *)0x0;
  }
  else {
    if (self->field34_0x28 != (Menu *)0x0) {
      lists_free(self->field34_0x28,0);
    }
    self->field34_0x28 = (Menu *)0x0;
    if (self->field39_0x3c != (Menu *)0x0) {
      lists_free(self->field39_0x3c,0);
    }
    self->field39_0x3c = (Menu *)0x0;
    if (self->field38_0x38 != (Menu *)0x0) {
      lists_free(self->field38_0x38,0);
    }
    self->field38_0x38 = (Menu *)0x0;
    if (self->field35_0x2c != (Menu *)0x0) {
      lists_free(self->field35_0x2c,0);
    }
    self->field35_0x2c = (Menu *)0x0;
    if (self->field37_0x34 != (Menu *)0x0) {
      lists_free(self->field37_0x34,0);
    }
    self->field37_0x34 = (Menu *)0x0;
    if (self->field36_0x30 != (Menu *)0x0) {
      lists_free(self->field36_0x30,0);
    }
    self->field36_0x30 = (Menu *)0x0;
  }
  return;
}

/** @brief Clears the unit timers, the gauge table and the ship's power totals; 0 is the player's ship.
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x125b84.
 *  @note DOS VA 0x71968, 215 bytes. */
void gl_reset_timers(SHIPUNIT *self)

{
  int iVar1;
  int local_14;
  
  if (self == (SHIPUNIT *)0x0) {
    self = (SHIPUNIT *)(g_player_ship);
  }
  if (self != (SHIPUNIT *)0x0) {
    for (local_14 = 0; local_14 < (int)self->field33_0x24; local_14++) {
      iVar1 = self->field32_0x20 + local_14 * 0x9c;
      *(undefined4 *)(iVar1 + 0x58) = 0;
      *(undefined4 *)(iVar1 + 0x5c) = 0;
    }
    for (local_14 = 0; local_14 < 0x46; local_14++) {
      *(undefined4 *)(&g_gl_slot_table + local_14 * 0x30) = 0;
    }
    self->field51_0x54 = 0;
    self->field64_0x64 = 0;
    self->field65_0x68 = 0;
    self->field86_0x80 = 0;
    self->field87_0x84 = 0;
    self->field104_0x98 = 0;
  }
  return;
}

extern char *g_pal_queue_count;  /**< DOS 0x210d38: the queue's entry-count byte */
/** Pointer to the end of the palette-change queue buffer (g_pal_queue_buf + 1). [inf] (DOS 0x210d3c) */
extern char *g_pal_queue_end;  /**< DOS 0x210d3c: where the next entry goes */
/** Queue a palette change for the next flush (gl_palette_flush): an entry of count, first colour and count RGB triples,
 *  starting the queue (gl_palette_queue_init) when it is empty.
 *  @note DOS VA 0x71a4c [asm]. */
void gl_palette_queue(int first, int count, char *rgb)
{
  int i;

  if (g_pal_queue_end == 0)
    gl_palette_queue_init();
  (*g_pal_queue_count)++;
  *g_pal_queue_end++ = count;
  *g_pal_queue_end++ = first;
  for (i = 0; i < count * 3; i++)
    *g_pal_queue_end++ = *rgb++;
}

/** Send the queued palette changes (DOS 0x210b38: count byte, then entries) to the display (palette_write_queue)
 *  and empty the queue.
 *  @note DOS VA 0x71ac8 [asm]. */
void gl_palette_flush(void)
{
  palette_write_queue(&g_pal_queue_buf);
  (*(undefined4 *)&g_pal_queue_end) = (undefined4)(&g_pal_queue_buf_data);
  **(char **)&(*(int **)((undefined4 *)&g_pal_queue_count)) = 0;
}

/** @brief Empties the palette queue.
 *  @note DOS VA 0x71af9, 45 bytes. */
void gl_palette_queue_init(void)

{
  (*(undefined4 *)&g_pal_queue_count) = (undefined4)(&g_pal_queue_buf);
  (*(undefined4 *)&g_pal_queue_end) = (undefined4)(&g_pal_queue_buf_data);
  *(char *)(*(undefined4 *)&g_pal_queue_count) = 0;
  return;
}

/** One palette colour, 6-bit VGA components. */
struct PaletteRgb {
  char r;
  char g;
  char b;
};
extern PaletteRgb g_gl_palette[256];   /**< DOS 0x20f6e8: the engineering screen's palette */

/** Move palette colour `from` to slot `to`, shifting the colours between by one (the panel lights' cycling),
 *  and queue the changed range for the display.
 *  @note DOS VA 0x71b26 [asm]. */
void gl_palette_rotate(int from, int to)
{
  int n;
  char r;
  char g;
  char b;

  n = (to - from) * 3;
  r = g_gl_palette[from].r;
  g = g_gl_palette[from].g;
  b = g_gl_palette[from].b;
  if (n > 0)
    memmove(&g_gl_palette[from], &g_gl_palette[from + 1], n);
  else
    memmove(&g_gl_palette[to + 1], &g_gl_palette[to], -n);
  g_gl_palette[to].r = r;
  g_gl_palette[to].g = g;
  g_gl_palette[to].b = b;
  if (to < from) {
    from ^= to;
    to ^= from;
    from ^= to;
  }
  gl_palette_queue(from, to - from + 1, (char *)&g_gl_palette[from]);
}

/** @brief Colours each unit's part of the ship diagram: red when damaged, green when not.
 *  @note DOS VA 0x71c37, 246 bytes. */
void gl_update_diagram_colors(uint *param_1)
{
  int gauge;
  int unit;
  uint i;
  int color;

  for (i = 0; i < *param_1; i++) {
    if (*(int *)(param_1[1] + i * 0x54 + 0x1c) == 4) {
      gauge = *(int *)(param_1[1] + i * 0x54 + 0x20);
      if (*(int *)(gauge + 0x2c) != 0 && (bool)(*(byte *)(gauge + 0x18) & 0x10)) {
        unit = *(int *)(gauge + 0x2c);
        if (*(int *)(unit + 0x60) > 0) {
          color = 0x10;
        }
        else {
          color = 0x23;
        }
        color *= 3;
        (&g_palette)[*(int *)(unit + 0x2c) * 3] = (&g_palette)[color];
        (&g_palette_c0_g)[*(int *)(unit + 0x2c) * 3] = (&g_palette_c0_g)[color];
        (&g_palette_c0_b)[*(int *)(unit + 0x2c) * 3] = (&g_palette_c0_b)[color];
      }
    }
  }
  gl_palette_queue(1,0xc,&g_palette_c1);
}

/** @brief Stores a unit's palette slot in the diagram.
 *  @note DOS VA 0x71d2d, 28 bytes. */
void gl_diagram_slot_store(undefined4 *param_1,int param_2)

{
  *param_1 = *(undefined4 *)(param_2 + 0x2c);
  return;
}

/** @brief Returns a unit's palette slot in the diagram.
 *  @note DOS VA 0x71d49, 31 bytes. */
undefined4 gl_diagram_slot_get(int param_1)

{
  return *(undefined4 *)(param_1 + 0x2c);
}

/** A palette colour with signed components (the light's saved colour, DOS 0x210b34). */
struct PaletteRgbS {
  signed char r;
  signed char g;
  signed char b;
};
extern PaletteRgbS g_light_saved[];   /**< DOS 0x210b34: [0] the lit colour of the light last switched */
extern int g_light_saved_index;       /**< DOS 0x164bcc: palette offset (index * 3) whose colour is saved, or -1 */

/** Switch one of the 12 engineering panel lights (palette colours 1-12) off (grey 0x20) or back on. The first
 *  time a light is touched its lit colour is saved, unless the bytes at saved +i read grey (the original indexes
 *  the one-entry save buffer by the light's palette offset, so it tests unrelated bytes).
 *  @note DOS VA 0x71d68 [asm]. */
void gl_panel_light(int light, int on)
{
  int i;

  if (light < 1 || light > 0xc)
    return;
  i = light * 3;
  if (i != g_light_saved_index) {
    if (((signed char *)g_light_saved)[i] != 0x20 || ((signed char *)g_light_saved)[i + 1] != 0x20) {
      g_light_saved[0].r = ((char *)g_gl_palette)[i];
      g_light_saved[0].g = ((char *)g_gl_palette)[i + 1];
      g_light_saved[0].b = ((char *)g_gl_palette)[i + 2];
      g_light_saved_index = i;
    }
    else
      g_light_saved_index = -1;
  }
  if (on != 0) {
    if (g_light_saved_index != -1) {
      ((char *)g_gl_palette)[i] = g_light_saved[0].r;
      ((char *)g_gl_palette)[i + 1] = g_light_saved[0].g;
      ((char *)g_gl_palette)[i + 2] = g_light_saved[0].b;
    }
  }
  else {
    ((char *)g_gl_palette)[i] = 0x20;
    ((char *)g_gl_palette)[i + 1] = 0x20;
    ((char *)g_gl_palette)[i + 2] = 0x20;
  }
  gl_palette_queue(light, 1, (char *)g_gl_palette + i);
}

/** @brief Does nothing in this build.
 *  @note DOS VA 0x71e73, 17 bytes. */
void gl_debug_stub_a(void)

{
  return;
}

/** @brief Does nothing in this build.
 *  @note DOS VA 0x71e84, 17 bytes. */
void gl_debug_stub_b(void)

{
  return;
}

/** @brief Does nothing in this build.
 *  @note DOS VA 0x71e95, 17 bytes. */
void gl_debug_stub_c(void)

{
  return;
}

/** @brief Sets the starting state of the ship's reactors and battery and clears the unit timers. */
void gl_init_power_block(SHIPUNIT *self,undefined4 *param_2)

{
  int iVar1;
  int local_20;
  int local_1c;
  int local_18;
  int local_14;
  
  if (self == (SHIPUNIT *)0x0) {
    self = (SHIPUNIT *)(g_player_ship);
  }
  iVar1 = self->field32_0x20;
  for (local_20 = 0; local_20 < (int)self->field33_0x24; local_20++) {
    *(undefined4 *)(local_20 * 0x9c + iVar1 + 0x4c) = 0;
    *(undefined4 *)(local_20 * 0x9c + iVar1 + 0x48) = 0;
  }
  if ((uint)(self) == (uint)(g_player_ship)) {
    local_1c = 0x21;
    local_18 = 0x22;
    local_14 = 0x20;
  }
  else {
    local_1c = 0x11;
    local_18 = 0x12;
    local_14 = 0x13;
  }
  *param_2 = 0xffff;
  param_2[1] = 0x14;
  param_2[2] = 0x123;
  param_2[3] = g_game_clock;
  param_2[4] = g_game_clock;
  param_2[5] = 100;
  param_2[6] = iVar1 + local_1c * 0x9c;
  param_2[7] = 0xffff;
  param_2[8] = 0x4b;
  param_2[9] = 0x123;
  param_2[10] = g_game_clock;
  param_2[0xb] = g_game_clock;
  param_2[0xc] = 100;
  param_2[0xd] = iVar1 + local_18 * 0x9c;
  param_2[0xe] = 0x960;
  param_2[0xf] = 0x123;
  param_2[0x10] = g_game_clock;
  param_2[0x12] = 0x113;
  param_2[0x13] = 0;
  param_2[0x14] = 2;
  param_2[0x18] = 0;
  param_2[0x19] = 0;
  param_2[0x11] = iVar1 + local_14 * 0x9c;
  return;
}

/** @brief Draws the three power columns (in use, free, needed for repairs) when a value has changed.
 *  @note DOS VA 0x7205a, 998 bytes. */
void gl_draw_power_columns(int param_1)

{
  unsigned local_28;
  char local_20 [8];
  int local_18;
  unsigned local_14;
  
  if (g_gl_drawn_power_used == *(int *)(param_1 + 0x60) && g_gl_drawn_power_available == *(int *)(param_1 + 0x38) && g_gl_drawn_repair_power == *(int *)(param_1 + 100)) {
    ;
  }
  else {
    screen_save_text_state();
    screen_select_font(0);
    cpputils_fill_rect(0x94,0xee,0xee,0x164,0);
    screen_set_text_colors(0xd,0);
    local_18 = *(int *)(param_1 + 0x60);
    if (local_18 < 0) {
      strcpy(local_20,"---");
    }
    else {
      crt_sprintf(local_20,"%d",(int)(local_18 / 1.334));
    }
    local_14 = 0;
    if (local_18 > 0) {
      if (0x960 < local_18) {
        local_18 = 0x960;
      }
      local_14 = (int)(local_18 / 2400.0f * 100.0);
      for (local_28 = 0; local_28 < local_14; local_28++) {
        if (((local_28 & 1) != 0) && (local_28 < 100)) {
          screen_draw_hline(0x163 - local_28,0x9d,0xb1,0xd);
        }
      }
      screen_draw_string(0xa0,0x159 - local_14,(Menu *)local_20);
    }
    else {
      screen_draw_string(0xa0,0x159,(Menu *)local_20);
    }
    local_18 = *(int *)(param_1 + 0x38) - *(int *)(param_1 + 0x60);
    if (local_18 > 0x960) {
      crt_sprintf(local_20,"%d+",0x707);
      local_18 = 0x960;
    }
    else {
      if (local_18 < 0) {
        strcpy(local_20,"---");
      }
      else {
        crt_sprintf(local_20,"%d",(int)(local_18 / 1.334));
      }
    }
    screen_set_text_colors(0x10,0);
    local_14 = 0;
    if (local_18 > 0) {
      local_14 = (int)(local_18 / 2400.0f * 100.0);
      if ((int)local_14 > 0x61) {
        local_14 = 100;
      }
      for (local_28 = 0; local_28 < local_14; local_28++) {
        if (((local_28 & 1) != 0) && (local_28 < 100)) {
          screen_draw_hline(0x163 - local_28,0xb4,0xcf,0x10);
        }
      }
      screen_draw_string(0xb8,0x159 - local_14,(Menu *)local_20);
    }
    else {
      screen_draw_string(0xb8,0x159,(Menu *)local_20);
    }
    screen_set_text_colors(0x23,0);
    if (*(int *)(param_1 + 100) < 0) {
      strcpy(local_20,"---");
    }
    else {
      crt_sprintf(local_20,"%d",(int)(*(int *)(param_1 + 100) / 1.334));
    }
    local_14 = 0;
    if (*(int *)(param_1 + 100) > 0) {
      local_14 = (int)(*(int *)(param_1 + 100) / 10380.0 * 100.0);
      for (local_28 = 0; (local_28 < local_14 && (local_28 < 100));
          local_28++) {
        if ((local_28 & 1) != 0) {
          screen_draw_hline(0x163 - local_28,0xd2,0xe6,0x23);
        }
      }
      screen_draw_string(0xd2,0x159 - local_14,(Menu *)local_20);
    }
    else {
      screen_draw_string(0xd2,0x159,(Menu *)local_20);
    }
    screen_mark_dirty(0x94,0xee,0xee,0x164);
    screen_restore_text_state();
    g_gl_drawn_power_used = *(int *)(param_1 + 0x60);
    g_gl_drawn_power_available = *(int *)(param_1 + 0x38);
    g_gl_drawn_repair_power = *(int *)(param_1 + 100);
  }
  return;
}

void mech_draw_unit_info(char *unit, char redraw);   /**< DOS 0x6d22c: second argument is a byte flag */

/** One 0x9c-byte engineering unit record, for indexing. */
struct UnitRecord { char bytes[0x9c]; };

/** Drag an engineering gauge with the mouse while the button is held. The gauge's value follows the mouse x
 *  from its left edge (+0x10): a 0x1000 gauge (setting in tenths, 101 pixels wide) gives 0..10, others (119
 *  pixels) a percentage. Gauge kind (+0x18 & 0xf0) 0x10 sets the unit's +0x64 from its +0x70, 0x20 its power
 *  setting (+0x34) from its maximum (+0x38; with +0x18 bit 0x200 only while +0x60 is clear), keeping within
 *  the free power (reactor pool +0x20 + +4 for the main unit 0x20/0x11, else +0x38 - +0x60). Each step redraws
 *  ship power, the panel and the pool, blinks three panel lights every 0x12 ticks and updates the screen.
 *  A gauge with +0x18 bit 0x800 is fixed.
 *  @note DOS VA 0x72440 [asm]. */
void gl_gauge_drag(int ship, int panel, int *gauge)
{
  char *unit;
  int *pool;
  int unit_index;
  int next_blink;
  int mouse_x;
  int old_value;
  int value;
  int power;
  int avail;
  float scaled;
  float frac;

  if (ship == g_player_ship)
    unit_index = 0x20;
  else
    unit_index = 0x11;
  next_blink = 0;
  if ((gauge[6] & 0x800) == 0) {
    pool = (int *)(ship + 0x58);
    unit = (char *)gauge[0xb];
    if ((char *)&(*(UnitRecord **)(ship + 0x20))[unit_index] == unit)
      avail = pool[8] + pool[1];
    else
      avail = pool[0xe] - pool[0x18];
    while (g_mouse_buttons != 0) {
      mouse_x = g_mouse_x;
      old_value = gauge[0];
      if (mouse_x <= gauge[4]) {
        value = 0;
        frac = 0;
      }
      else if (gauge[6] == 0x1000) {
        if (gauge[4] + 100 <= mouse_x) {
          value = 10;
          frac = 1.0f;
        }
        else if (gauge[4] + 1 > mouse_x) {
          value = 0;
          frac = 0;
        }
        else if (gauge[4] + 9 > mouse_x) {
          value = 1;
          frac = 0.1f;
        }
        else {
          mouse_x -= gauge[4];
          frac = mouse_x / 101.0;
          scaled = frac * 10.0 + 0.5;
          value = scaled;
        }
      }
      else if (gauge[4] + 0x77 <= mouse_x) {
        value = 100;
        frac = 1.0f;
      }
      else {
        mouse_x -= gauge[4];
        scaled = mouse_x / 119.0 * 100.0;
        value = scaled;
        frac = value / 98.0;
      }
      if (gauge[6] & 0xf) {
        if ((gauge[6] & 0xf0) == 0x10) {
          power = *(int *)(unit + 0x70) * frac;
          if (power - *(int *)(unit + 0x64) < avail)
            avail -= power - *(int *)(unit + 0x64);
          if (value > gauge[1])
            value = gauge[1];
          gauge[0] = value;
          *(int *)(unit + 0x64) = power;
        }
        else if ((gauge[6] & 0xf0) == 0x20) {
          if (gauge[6] & 0x200) {
            if (*(int *)(unit + 0x60) == 0) {
              gauge[0] = value;
              power = *(int *)(unit + 0x38) * frac;
              *(int *)(unit + 0x34) = power;
            }
          }
          else {
            power = *(int *)(unit + 0x38) * frac;
            if (power - *(int *)(unit + 0x30) < avail)
              avail -= power - *(int *)(unit + 0x30);
            gauge[0] = value;
            *(int *)(unit + 0x34) = power;
          }
        }
      }
      if (gauge[6] == 0x1000) {
        if (value <= 0)
          gauge[0] = 0;
        else if (value >= 10)
          gauge[0] = 10;
        else
          gauge[0] = value;
        *(int *)(unit + 0x34) = value;
      }
      gl_update_ship_power(ship);
      gl_draw_changed_gauges(panel);
      gl_draw_power_columns(pool);
      if (next_blink < (int)g_game_clock) {
        gl_palette_rotate(0x77, 0x7f);
        gl_palette_rotate(0x72, 0x68);
        gl_palette_rotate(0x48, 0x52);
        next_blink = g_game_clock + 0x12;
        gl_palette_flush();
      }
      mech_draw_unit_info(unit, 0);
      screen_update_frame();
      audio_update();
    }
    gauge[2] = gauge[0];
    gauge[3] = gauge[1];
  }
}

/** Power and condition fields from one 0x9c-byte engineering unit. */
struct EngineeringPowerUnit {
  char reserved_00[0x20];
  unsigned int kind;
  char reserved_24[0xc];
  int current_power;
  int desired_power;
  int maximum_power;
  char reserved_3c[0x24];
  int reserve_power;
  char reserved_64[0xc];
  int available_power;
  char reserved_74[0x28];
};

/** Running ship power totals stored at ship offset 0xc0. */
struct EngineeringPowerTotals {
  char reserved_00[0x1c];
  int reserve_power;
  int available_power;
  int current_power;
  int maximum_power;
};

/** Scratch state for updating ship power and the life-support alarm. */
struct ShipPowerFrame {
  int report_clock_delta;
  unsigned int paused_unit_kind;
  unsigned long *pause_flash_flag;  /**< Saved flag address from the DOS flash branch. */
  EngineeringPowerTotals *totals;
  int *reactor;
  EngineeringPowerUnit *unit;
  unsigned int index;
  int pause_clock_delta;
};

/** Update engineering power totals, ship status, and life-support warnings.
 *  @note DOS VA 0x727c6, 1580 bytes. */
void gl_update_ship_power(int ship)
{
  EngineeringPowerTotals *totals;
  int *reactor;
  EngineeringPowerUnit *unit;
  unsigned int index;

  totals = 0;
  reactor = 0;
  unit = 0;
  if (((int)(g_power_pause_deadline - g_game_clock) > 0 ? (int)(g_power_pause_deadline - g_game_clock) : -(int)(g_power_pause_deadline - g_game_clock)) > 0x110d) {
    g_power_pause_deadline = g_game_clock;
  }
  reactor = (int *)(ship + 0x58);
  totals = (EngineeringPowerTotals *)(ship + 0xc0);
  if (g_power_screen_active && g_ui_mode == 9) {
    cpputils_fill_rect(0x94, 0xe6, 0xed, 0xf4, 0);
    screen_draw_hline(0xe6, 0x94, 0xed, 0x10);
    screen_draw_hline(0xf4, 0x94, 0xed, 0x10);
    screen_draw_vline(0x94, 0xe6, 0xf4, 0x10);
    screen_draw_vline(0xed, 0xe6, 0xf4, 0x10);
    if ((int)g_power_pause_deadline < (int)g_game_clock) {
      g_power_update_started == 0 ? (g_power_update_started = 1) : (g_power_update_started = 0);
      g_power_pause_deadline = g_game_clock + 0x48;
    }
    screen_save_text_state();
    screen_select_font(0);
    screen_set_text_colors(0xff, 0);
    if (g_power_update_started != 0) {
      screen_draw_string(0xa5, 0xe9, (Menu *)"Time Paused");
    }
    screen_mark_dirty(0x94, 0xe6, 0xed, 0xf4);
    reactor[0x18] = 0;
    for (index = 0; index < *(unsigned int *)(ship + 0x24); index++) {
      unit = (EngineeringPowerUnit *)*(int *)(ship + 0x20) + index;
      switch (unit->kind) {
        case 2:
        case 5:
        case 6:
        case 13:
          continue;
        default:
          reactor[0x18] += unit->desired_power - unit->current_power;
          break;
      }
    }
    gl_draw_power_columns(reactor);
    return;
  }

  ship_reactor_tick(ship);
  *(int *)(ship + 0xbc) = 0;
  *(int *)(ship + 0xb8) = 0;
  if (*(int *)(ship + 0x54) < (int)g_game_clock) {
    if (ship != g_player_ship || *(byte *)(g_engineering_env + 0xac)) {
      if (*(int *)(ship + 0x4c) != 0) {
        ai_update_ship_condition(ship);
      }
      else {
        ship_status_report(ship, 0);
      }
    }
    else if (ship == g_player_ship) {
      ship_status_report(ship, 0);
    }
    *(int *)(ship + 0x54) = g_game_clock + 0x5af;
  }
  else {
    if ((*(int *)(ship + 0x54) - (int)g_game_clock > 0 ? *(int *)(ship + 0x54) - (int)g_game_clock : -(*(int *)(ship + 0x54) - (int)g_game_clock)) > 0x110d) {
      *(int *)(ship + 0x54) = g_game_clock;
    }
  }
  totals->available_power = 0;
  totals->reserve_power = 0;
  totals->maximum_power = 0;
  totals->current_power = 0;
  for (index = 0; index < *(unsigned int *)(ship + 0x24); index++) {
    unit = (EngineeringPowerUnit *)*(int *)(ship + 0x20) + index;
    switch (unit->kind) {
    case 2:
      totals->available_power += unit->available_power;
      totals->reserve_power += unit->reserve_power;
      totals->maximum_power += unit->maximum_power;
      totals->current_power += unit->current_power;
      gl_unit_power_tick(ship, (char *)unit);
      gl_unit_damage_tick(ship, (char *)unit);
      break;
    case 5:
    case 6:
      totals->available_power += unit->available_power;
      totals->reserve_power += unit->reserve_power;
      units_update_reactor(ship, unit);
      gl_unit_damage_tick(ship, (char *)unit);
      break;
    case 13:
      totals->available_power += unit->available_power;
      totals->reserve_power += unit->reserve_power;
      totals->maximum_power += unit->maximum_power;
      totals->current_power += unit->current_power;
      gl_unit_damage_tick(ship, (char *)unit);
      break;
    default:
      totals->available_power += unit->available_power;
      totals->reserve_power += unit->reserve_power;
      totals->maximum_power += unit->maximum_power;
      totals->current_power += unit->current_power;
      gl_unit_power_step(ship, (char *)unit);
      gl_unit_damage_tick(ship, (char *)unit);
      break;
    }
  }
  if (ship == g_player_ship) {
    unit = (EngineeringPowerUnit *)(*(int *)(ship + 0x20) + 0xe04);
    int life_support_percent = (int)((double)unit->current_power / unit->maximum_power * 100.0);
    if (life_support_percent <= (int)g_life_support_last) {
      g_life_support_last = life_support_percent;
      if (life_support_percent > 0x30 && life_support_percent < 0x34) {
        sound_cue_play(0x6b, 0);
        sound_cue_queue(0x5c, 0);
      }
      else if (life_support_percent > 0x17 && life_support_percent < 0x1b) {
        sound_cue_play(0x6b, 0);
        sound_cue_queue(0x5d, 0);
      }
      else if (life_support_percent > 0 && life_support_percent < 3) {
        sound_cue_play(0x6b, 0);
        sound_cue_queue(0x5e, 0);
      }
      if (unit->current_power <= 0) {
        if (g_life_support_timer == 0) {
          g_life_support_timer = g_game_clock + 0x16bc;
          sound_cue_play(0x6b, 0);
          sound_cue_queue(0x5f, 0);
        }
        else {
          sound_cue_play(0x6b, 0);
          if ((int)g_game_clock > (int)g_life_support_timer) {
            g_space_mode = 0x1fe;
            g_reactor_warning_active = 1;
          }
        }
      }
      else {
        g_life_support_timer = 0;
      }
    }
  }
}

/** The ship fields used by the reactor, starting at ship offset 0x58. */
struct ShipReactorState {
  char reserved_00[4];
  int primary_delta;
  char reserved_08[4];
  int primary_tick;
  int primary_wear_tick;
  int primary_override;
  char reserved_18[8];
  int secondary_delta;
  char reserved_24[4];
  int secondary_tick;
  int secondary_wear_tick;
  int secondary_override;
  char reserved_34[4];
  int reserve;
  char reserved_3c[4];
  int repair_tick;
};

/** The percentage field on a reactor's attached gauge record. */
struct ReactorGauge {
  char reserved_00[4];
  int percentage;
};

/** Engineering system table entry used by the two reactor feeds and the reserve. */
struct ReactorSystem {
  char reserved_00[0x30];
  int output;
  char reserved_34[4];
  int max_output;
  char reserved_3c[0x24];
  int damage;
  int repair_remaining;
  char reserved_68[8];
  int damage_capacity;
  char reserved_74[4];
  int condition;
  char reserved_7c[0xc];
  ReactorGauge *gauge;
  char reserved_8c[0x10];
};

/** DOS frame slots for the tick calculation and its x87 scratch values. */
struct ReactorTickFrame {
  int tick_delta;
  ReactorSystem *system;
  ReactorGauge *gauge;
  ShipReactorState *state;
  float load;
  float condition;
  float elapsed;
  int wear;
  int efficiency;
  int enterprise;         /**< DOS retains the ship-class selection in this slot. */
  int reserve_index;
  int primary_index;
  int secondary_index;
  int reserve_capacity;
  float damage;
  float damage_capacity;
};

extern const float reactor_primary_tick_min;            /* DOS 0xf8559 */
extern const double reactor_primary_tick_scale;         /* DOS 0xf855d */
extern const double reactor_primary_condition_scale;    /* DOS 0xf8565 */
extern const double reactor_primary_load_threshold;     /* DOS 0xf856d */
extern const double reactor_primary_load_offset;        /* DOS 0xf8575 */
extern const double reactor_primary_load_scale;         /* DOS 0xf857d */
extern const double reactor_primary_delta_scale;        /* DOS 0xf8585 */
extern const float reactor_primary_recovery_threshold;  /* DOS 0xf858d */
extern const double reactor_primary_efficiency_scale;   /* DOS 0xf8591 */
extern const float reactor_secondary_tick_min;          /* DOS 0xf8599 */
extern const double reactor_secondary_tick_scale;       /* DOS 0xf859d */
extern const double reactor_secondary_condition_scale;  /* DOS 0xf85a5 */
extern const double reactor_secondary_load_threshold;   /* DOS 0xf85ad */
extern const double reactor_secondary_load_offset;      /* DOS 0xf85b5 */
extern const double reactor_secondary_load_scale;       /* DOS 0xf85bd */
extern const double reactor_secondary_delta_scale;      /* DOS 0xf85c5 */
extern const double reactor_secondary_wear_base;        /* DOS 0xf85cd */
extern const double reactor_secondary_wear_scale;       /* DOS 0xf85d5 */
extern const float reactor_secondary_recovery_threshold; /* DOS 0xf85dd */
extern const double reactor_secondary_efficiency_scale; /* DOS 0xf85e1 */
extern const double reactor_gauge_scale;                 /* DOS 0xf85e9 */
void reactor_warning(int channel, int efficiency, unsigned int condition);

/** Update the reactor feeds, reserve, and damage from elapsed game ticks.
 *  @note DOS VA 0x72df2, 1470 bytes. */
void ship_reactor_tick(int ship_address)
{
  ReactorTickFrame frame;

  frame.wear = 0;
  frame.enterprise = 0;
  if (ship_address == g_player_ship) {
    frame.reserve_index = 0x20;
    frame.primary_index = 0x22;
    frame.secondary_index = 0x21;
    frame.enterprise = 1;
  }
  else {
    frame.reserve_index = 0x11;
    frame.primary_index = 0x13;
    frame.secondary_index = 0x12;
  }
  frame.state = (ShipReactorState *)(ship_address + 0x58);
  /* Integrate the primary feed and adjust its condition under load. */
  frame.tick_delta = (int)g_game_clock - frame.state->primary_tick;
  frame.elapsed = (float)frame.tick_delta;
  if (frame.elapsed > reactor_primary_tick_min) {
    frame.elapsed = frame.elapsed / reactor_primary_tick_scale;
    if (1.0 < frame.elapsed) {
      frame.elapsed = 1.0f;
    }
    frame.state->primary_tick = g_game_clock;
    frame.system = (ReactorSystem *)*(int *)(ship_address + 0x20) + frame.primary_index;
    frame.load = (float)frame.system->output / (float)frame.system->max_output;
    frame.condition = frame.system->condition / reactor_primary_condition_scale;
    if (frame.load >= reactor_primary_load_threshold) {
      frame.load = (frame.load + reactor_primary_load_offset) * reactor_primary_load_scale + 1.0;
    }
    frame.state->primary_delta = (int)(frame.load * reactor_primary_delta_scale * frame.condition * frame.elapsed);
    if (frame.load > frame.condition) {
      if (frame.state->primary_wear_tick < (int)g_game_clock) {
        if (frame.state->primary_override == 100) {
          frame.state->primary_override = 99;
          frame.state->primary_wear_tick = (int)g_game_clock + 0x5af;
        }
        else {
          frame.wear = 1;
          --frame.system->condition;
          if (frame.system->condition < 0) {
            frame.system->condition = 0;
          }
          frame.state->primary_wear_tick = (int)g_game_clock + 0x5af - (100 - frame.system->condition) * 4;
        }
      }
    }
    else if (frame.load * reactor_primary_recovery_threshold < frame.condition && frame.state->reserve > 25) {
      if (frame.state->primary_wear_tick < (int)g_game_clock) {
        ++frame.system->condition;
        if (frame.system->condition > 95) {
          frame.system->condition = 95;
        }
        frame.state->primary_wear_tick = (int)g_game_clock + 0x110d;
      }
    }
    frame.efficiency = (int)(frame.load * frame.condition * reactor_primary_efficiency_scale);
    if (frame.wear) {
      if (ship_address == g_player_ship) {
        if (frame.system->condition <= 0x32 || frame.efficiency < 0x36) {
          reactor_warning(0, frame.efficiency, frame.system->condition);
        }
      }
    }
  }
  else {
    frame.state->primary_delta = 0;
  }
  /* The secondary feed uses its own scaling and wear curve. */
  frame.tick_delta = (int)g_game_clock - frame.state->secondary_tick;
  frame.elapsed = (float)frame.tick_delta;
  if (frame.elapsed > reactor_secondary_tick_min) {
    frame.elapsed = frame.elapsed / reactor_secondary_tick_scale;
    if (1.0 < frame.elapsed) {
      frame.elapsed = 1.0f;
    }
    frame.state->secondary_tick = g_game_clock;
    frame.system = (ReactorSystem *)*(int *)(ship_address + 0x20) + frame.secondary_index;
    frame.load = (float)frame.system->output / (float)frame.system->max_output;
    frame.condition = frame.system->condition / reactor_secondary_condition_scale;
    if (frame.load >= reactor_secondary_load_threshold) {
      frame.load = (frame.load + reactor_secondary_load_offset) * reactor_secondary_load_scale + 1.0;
    }
    frame.state->secondary_delta = (int)(frame.load * reactor_secondary_delta_scale * frame.condition * frame.elapsed);
    if (frame.load > frame.condition) {
      if (frame.state->secondary_wear_tick < (int)g_game_clock) {
        if (frame.state->secondary_override == 100) {
          frame.state->secondary_override = 99;
          frame.state->secondary_wear_tick = (int)g_game_clock + 0x5af;
        }
        else {
          frame.wear = 1;
          --frame.system->condition;
          if (frame.system->condition < 0) {
            frame.system->condition = 0;
          }
          frame.tick_delta = (int)((reactor_secondary_wear_base - frame.system->condition) * reactor_secondary_wear_scale);
          frame.state->secondary_wear_tick = (int)g_game_clock + 0x5af - frame.tick_delta;
        }
      }
    }
    else if (frame.load * reactor_secondary_recovery_threshold < frame.condition && frame.state->reserve > 25) {
      if (frame.state->secondary_wear_tick < (int)g_game_clock) {
        ++frame.system->condition;
        if (frame.system->condition > 95) {
          frame.system->condition = 95;
        }
        frame.state->secondary_wear_tick = (int)g_game_clock + 0x110d;
      }
    }
    frame.efficiency = (int)(frame.load * frame.condition * reactor_secondary_efficiency_scale);
    if (frame.wear) {
      if (frame.system->condition <= 0x32 || frame.efficiency < 0x36) {
        if (ship_address == g_player_ship) {
          reactor_warning(1, frame.efficiency, frame.system->condition);
        }
      }
    }
  }
  else {
    frame.state->secondary_delta = 0;
  }
  /* Blend the two feeds and cap the reserve by the damage-adjusted capacity. */
  frame.system = (ReactorSystem *)*(int *)(ship_address + 0x20) + frame.reserve_index;
  frame.damage = (float)frame.system->damage;
  frame.damage_capacity = (float)frame.system->damage_capacity;
  if (frame.system->damage) {
    frame.reserve_capacity = (int)((frame.damage_capacity - frame.damage) / frame.damage_capacity * (float)frame.system->max_output);
  }
  else {
    frame.reserve_capacity = frame.system->max_output;
  }
  frame.state->reserve += (frame.state->secondary_delta + frame.state->primary_delta) >> 1;
  frame.state->reserve = frame.state->reserve < frame.reserve_capacity ? frame.state->reserve : frame.reserve_capacity;
  frame.state->reserve = frame.state->reserve > 0 ? frame.state->reserve : 0;
  if (frame.system->damage && frame.system->repair_remaining) {
    if ((int)g_game_clock > frame.state->repair_tick) {
      if (frame.state->secondary_delta + frame.state->primary_delta > 0 || frame.state->reserve) {
        --frame.system->damage;
        --frame.system->repair_remaining;
      }
      frame.state->repair_tick = (int)g_game_clock + 0x123;
    }
  }
  frame.system->output = frame.state->reserve;
  if (frame.system->gauge) {
    frame.gauge = frame.system->gauge;
    frame.gauge->percentage = (int)((float)frame.system->output / (float)frame.system->max_output * reactor_gauge_scale);
    if (frame.gauge->percentage > 97) {
      frame.gauge->percentage = 100;
    }
  }
}

/** @brief Redraws the gauges of a page whose values have changed.
 *  @note DOS VA 0x733b0, 162 bytes. */
void gl_draw_changed_gauges(uint *param_1)

{
  uint local_18;
  int *local_14;
  
  for (local_18 = 0; local_18 < *param_1; local_18++) {
    if (*(int *)(param_1[1] + local_18 * 0x54 + 0x1c) == 4) {
      local_14 = *(int **)(param_1[1] + local_18 * 0x54 + 0x20);
      if (((local_14[2] != *local_14) || (local_14[3] != local_14[1])) || ((*(unsigned *)((char *)local_14 + 0x19) & 2) != 0)) {
        gauge_draw(local_14);
      }
      local_14[2] = *local_14;
      local_14[3] = local_14[1];
    }
  }
  return;
}

/** One tick of an engineering unit's damage (unit +0x60, displayed +0x64, target +0x94, maximum +0x70): the display
 *  steps towards the target, both are clamped; on the player's ship (with the engineering screen's flag +0xac) the
 *  display follows the damage at once and the unit's gauges (+0x8c: damage %, display %) are updated.  While damaged,
 *  every second (timer +0x5c) the unit repairs by up to 5 at the cost of the first non-empty ship power pool (ship
 *  +0x58: +0x38, +4, +0x20), and an undamaged unit's power gauge (+0x88) shows +0x34 against +0x38.  The displayed
 *  damage is added to the ship totals (+0xbc, +0xb8).
 *  @note DOS VA 0x73452 [asm]. */
void gl_unit_damage_tick(int ship, char *unit)
{
  int *gauge;
  int *power_gauge;
  char *pools;
  int step;
  char player;

  player = 0;
  pools = (char *)(ship + 0x58);
  gauge = *(int **)(unit + 0x8c);
  power_gauge = *(int **)(unit + 0x88);
  if (ship == g_player_ship)
    player = 1;
  if (ship != g_player_ship || *(char *)(g_engineering_env + 0xac) != (char)0)
  if (*(int *)(unit + 0x94) != *(int *)(unit + 0x60)) {
    *(int *)(unit + 0x64) > *(int *)(unit + 0x94) ? (*(int *)(unit + 0x64))-- :
      *(int *)(unit + 0x64) < *(int *)(unit + 0x94) ? (*(int *)(unit + 0x64))++ : *(int *)(unit + 0x64);
    *(int *)(unit + 0x64) = *(int *)(unit + 0x64) > 0 ? *(int *)(unit + 0x64) : 0;
    *(int *)(unit + 0x64) = *(int *)(unit + 0x64) < *(int *)(unit + 0x70) ? *(int *)(unit + 0x64) : *(int *)(unit + 0x70);
  }
  if (*(int *)(unit + 0x64) > *(int *)(unit + 0x60))
    *(int *)(unit + 0x64) = *(int *)(unit + 0x60);
  if (*(int *)(unit + 0x60) > *(int *)(unit + 0x70))
    *(int *)(unit + 0x60) = *(int *)(unit + 0x70);
  if (player) {
    if (*(char *)(g_engineering_env + 0xac) != (char)0) {
      *(int *)(unit + 0x64) = *(int *)(unit + 0x60);
      if (gauge != 0) {
        gauge[1] = (float)*(int *)(unit + 0x60) / *(int *)(unit + 0x70) * 100.0;
        gauge[0] = (float)*(int *)(unit + 0x64) / *(int *)(unit + 0x70) * 100.0;
      }
    }
  } else {
    *(int *)(unit + 0x64) = *(int *)(unit + 0x60);
  }
  if (*(int *)(unit + 0x64) > 0) {
    if ((int)g_game_clock > *(int *)(unit + 0x5c) &&
        (*(int *)(pools + 0x38) > 0 || *(int *)(pools + 4) > 0 || *(int *)(pools + 0x20) > 0)) {
      step = (int)(g_game_clock - *(int *)(unit + 0x5c)) / 291.3f + 0.5;
      ++step;
      step = step < 5 ? step : 5;
      *(int *)(unit + 0x64) -= step;
      *(int *)(unit + 0x60) -= step;
      *(int *)(unit + 0x64) = *(int *)(unit + 0x64) > 0 ? *(int *)(unit + 0x64) : 0;
      *(int *)(unit + 0x60) = *(int *)(unit + 0x60) > 0 ? *(int *)(unit + 0x60) : 0;
      if (*(int *)(pools + 0x38) != 0)
        *(int *)(pools + 0x38) -= step;
      else if (*(int *)(pools + 4) != 0)
        *(int *)(pools + 4) -= step;
      else if (*(int *)(pools + 0x20) != 0)
        *(int *)(pools + 0x20) -= step;
      *(int *)(pools + 0x38) = *(int *)(pools + 0x38) > 0 ? *(int *)(pools + 0x38) : 0;
      *(int *)(pools + 4) = *(int *)(pools + 4) > 0 ? *(int *)(pools + 4) : 0;
      *(int *)(pools + 0x20) = *(int *)(pools + 0x20) > 0 ? *(int *)(pools + 0x20) : 0;
      if (*(int *)(unit + 0x60) == 0 && power_gauge != 0)
        *power_gauge = (float)*(int *)(unit + 0x34) / *(int *)(unit + 0x38) * 100.0;
      *(int *)(unit + 0x5c) = g_game_clock + 0x123;
    }
  }
  if (gauge != 0) {
    gauge[1] = (float)*(int *)(unit + 0x60) / *(int *)(unit + 0x70) * 100.0;
    gauge[0] = (float)*(int *)(unit + 0x64) / *(int *)(unit + 0x70) * 100.0;
  }
  *(int *)(pools + 0x64) += *(int *)(unit + 0x64);
  *(int *)(pools + 0x60) += *(int *)(unit + 0x64);
}

/** @brief (not yet identified)
 *  @note DOS VA 0x7382e, 718 bytes. */
#define U(o) (*(int *)(unit + (o)))

/** Step one engineering unit's power by one unit toward its setting. Unless the unit is disabled (+0x60 > 0,
 *  which zeroes its gauge), once its step time (+0x58) has passed: an enemy ship (or ours with auto power on,
 *  DOS 0x1896a0 +0xac) moves its setting (+0x34) one toward its request (+0x98, capped by +0x90 when set), within
 *  0..maximum (+0x38). Raising power (+0x30) takes 25 from the first reserve that has it (reactor pool +0x38,
 *  then +4, then +0x20) and one from the pool's free count (+0x48); lowering returns 20 to +0x38. The next step
 *  is +0x40 game ticks away (half that when lowering). The unit's gauge (+0x88) shows power and setting in tenths
 *  of the maximum.
 *  @note DOS VA 0x7382e [asm]. */
void gl_unit_power_tick(int ship, char *unit)
{
  int *gauge;
  int *pool;

  pool = (int *)(ship + 0x58);
  gauge = *(int **)(unit + 0x88);
  if (U(0x60) > 0) {
    if (gauge != 0) {
      gauge[0] = 0;
      gauge[1] = 0;
    }
    return;
  }
  if (ship != g_player_ship || *(char *)(g_engineering_env + 0xac) != (char)0) {
    if ((int)g_game_clock > U(0x58)) {
      if (U(0x98) != U(0x30)) {
        if (U(0x90) != 0)
          U(0x98) = U(0x98) < U(0x90) ? U(0x98) : U(0x90);
        U(0x34) > U(0x98) ? U(0x34)-- : U(0x34) < U(0x98) ? U(0x34)++ : U(0x34);
        U(0x34) = U(0x34) > 0 ? U(0x34) : 0;
        U(0x34) = U(0x34) < U(0x38) ? U(0x34) : U(0x38);
      }
    }
  }
  if (U(0x34) > U(0x30)) {
    if (pool[0x12] > 0) {
      if ((int)g_game_clock > U(0x58)) {
        if (pool[0xe] >= 0x19) {
          pool[0x12]--;
          pool[0xe] -= 0x19;
          U(0x30)++;
          U(0x58) = g_game_clock + U(0x40);
        }
        else if (pool[1] >= 0x19) {
          pool[0x12]--;
          pool[1] -= 0x19;
          U(0x30)++;
          U(0x58) = g_game_clock + U(0x40);
        }
        else if (pool[8] >= 0x19) {
          pool[0x12]--;
          pool[8] -= 0x19;
          U(0x30)++;
          U(0x58) = g_game_clock + U(0x40);
        }
      }
    }
  }
  else if (U(0x34) < U(0x30)) {
    if ((int)g_game_clock > U(0x58)) {
      pool[0x12]++;
      pool[0xe] += 0x14;
      U(0x30)--;
      U(0x58) = g_game_clock + (U(0x40) >> 1);
    }
  }
  if (gauge != 0) {
    gauge[1] = (float)U(0x30) / U(0x38) * 10.0;
    if (*(char *)(g_engineering_env + 0xac) != (char)0)
      gauge[0] = (float)U(0x34) / U(0x38) * 10.0;
  }
}
#undef U

/** One tick of an engineering unit's power (level +0x30, display +0x34, maximum +0x38, request +0x98, cap +0x90): a
 *  damaged unit (+0x60) just clears its gauge.  Otherwise, in the tactical or engineering view, a unit with a drain
 *  (+0x4c) takes it once a second from the ship's free pool (ship +0x58: +0x38) or, when that is short, from its own
 *  level; the display steps towards the request; and every +0x40 ticks the level moves 1-5 towards the display,
 *  to or from the free pool (a lowered level may first draw on the unit at pools +0x44).  The ship totals (+0xb8,
 *  +0xbc) get the difference and the level.
 *  @note DOS VA 0x73afc [asm]. */
void gl_unit_power_step(int ship, char *unit)
{
  int *gauge;
  char *pools;
  int step;
  char player;

  player = 0;
  pools = (char *)(ship + 0x58);
  gauge = *(int **)(unit + 0x88);
  if (ship == g_player_ship)
    player = 1;
  if (*(int *)(unit + 0x60) > 0) {
    if (gauge != 0) {
      gauge[0] = 0;
      gauge[1] = 0;
    }
    return;
  }
  if (!player)
    *(int *)(unit + 0x34) = *(int *)(unit + 0x38);
  if (*(int *)(unit + 0x4c) != 0 && (g_ui_mode == 7 || g_ui_mode == 9)) {
    float drain = (int)(g_game_clock - *(int *)(unit + 0x48)) / 291.3;

    drain = drain < 1.0 ? drain : 1.0;
    drain = *(int *)(unit + 0x4c) * drain;
    if (drain >= 1.0) {
      if (*(int *)(pools + 0x38) >= drain) {
        *(int *)(pools + 0x38) -= (int)drain;
      } else {
        *(int *)(unit + 0x30) -= (int)drain;
        *(int *)(unit + 0x30) = *(int *)(unit + 0x30) > 0 ? *(int *)(unit + 0x30) : 0;
      }
      *(int *)(unit + 0x48) = g_game_clock;
    }
  }
  if (ship != g_player_ship || *(char *)(g_engineering_env + 0xac) != (char)0)
  if ((int)g_game_clock > *(int *)(unit + 0x58)) {
    if (*(int *)(unit + 0x98) != *(int *)(unit + 0x30)) {
      if (*(int *)(unit + 0x90) != 0)
        *(int *)(unit + 0x98) = *(int *)(unit + 0x98) < *(int *)(unit + 0x90) ? *(int *)(unit + 0x98) : *(int *)(unit + 0x90);
      *(int *)(unit + 0x34) > *(int *)(unit + 0x98) ? (*(int *)(unit + 0x34))-- :
        *(int *)(unit + 0x34) < *(int *)(unit + 0x98) ? (*(int *)(unit + 0x34))++ : *(int *)(unit + 0x34);
      *(int *)(unit + 0x34) = *(int *)(unit + 0x34) > 0 ? *(int *)(unit + 0x34) : 0;
      *(int *)(unit + 0x34) = *(int *)(unit + 0x34) < *(int *)(unit + 0x38) ? *(int *)(unit + 0x34) : *(int *)(unit + 0x38);
    }
    if (*(int *)(unit + 0x88) != 0)
      units_update_request_gauge(unit, *(int *)(unit + 0x88));
  }
  if (*(int *)(unit + 0x34) > *(int *)(unit + 0x30)) {
    if (*(int *)(pools + 0x38) > 0)
    if ((int)g_game_clock > *(int *)(unit + 0x58)) {
      step = (int)(g_game_clock - *(int *)(unit + 0x58)) / (float)*(int *)(unit + 0x40) + 0.5;
      ++step;
      step = step < 5 ? step : 5;
      *(int *)(unit + 0x30) += step;
      *(int *)(pools + 0x38) -= step;
      *(int *)(unit + 0x58) = g_game_clock + *(int *)(unit + 0x40);
    }
  } else if (*(int *)(unit + 0x34) < *(int *)(unit + 0x30)) {
    if ((int)g_game_clock > *(int *)(unit + 0x58)) {
      if (*(int *)(pools + 0x44) != 0) {
        char *donor = *(char **)(pools + 0x44);
        if (*(int *)(donor + 0x60) != 0 && *(int *)(donor + 0x64) != 0) {
          (*(int *)(donor + 0x60))--;
          (*(int *)(donor + 0x64))--;
          *(int *)(pools + 0x40) = g_game_clock + 0x123;
        } else {
          (*(int *)(pools + 0x38))++;
        }
      } else {
        (*(int *)(pools + 0x38))++;
      }
      (*(int *)(unit + 0x30))--;
      *(int *)(unit + 0x58) = g_game_clock + (*(int *)(unit + 0x40) >> 1);
    }
  }
  if (gauge != 0)
    units_update_power_gauge(unit, gauge);
  *(int *)(pools + 0x60) += *(int *)(unit + 0x34) - *(int *)(unit + 0x30);
  *(int *)(pools + 0x64) += *(int *)(unit + 0x30);
}
