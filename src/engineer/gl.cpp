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
extern SHIPUNIT *g_player_ship;  /**< DOS 0x1896a8 */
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
int ship_units08_11_percent(SHIPUNIT *ship)
{
  EngineeringUnit *units;
  int power;
  int maximum;

  units = ship->units;
  power = units[8].power;
  maximum = units[8].max_power;
  power += units[9].power;
  maximum += units[9].max_power;
  power += units[10].power;
  maximum += units[10].max_power;
  power += units[11].power;
  maximum += units[11].max_power;
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of units 15-16: their power (+0x30) against their maximum (+0x38).
 *  @note DOS VA 0x6facf [asm]. */
int ship_units15_16_percent(SHIPUNIT *ship)
{
  EngineeringUnit *units;
  int power;
  int maximum;

  units = ship->units;
  power = units[15].power;
  maximum = units[15].max_power;
  power += units[16].power;
  maximum += units[16].max_power;
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of the shield units 0-7: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fb43 [asm]. */
int ship_shield_percent(SHIPUNIT *ship)
{
  EngineeringUnit *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = g_player_ship;
  units = ship->units;
  power = units->power;
  maximum = units->max_power;
  power += units[6].power;
  maximum += units[6].max_power;
  power += units[1].power;
  maximum += units[1].max_power;
  power += units[7].power;
  maximum += units[7].max_power;
  power += units[2].power;
  maximum += units[2].max_power;
  power += units[4].power;
  maximum += units[4].max_power;
  power += units[5].power;
  maximum += units[5].max_power;
  power += units[3].power;
  maximum += units[3].max_power;
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of the power units 32-34: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fc4f [asm]. */
int ship_power_percent(SHIPUNIT *ship)
{
  EngineeringUnit *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = g_player_ship;
  units = ship->units;
  power = units[32].power;
  maximum = units[32].max_power;
  power += units[33].power;
  maximum += units[33].max_power;
  power += units[34].power;
  maximum += units[34].max_power;
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of the weapon units 13-18: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fce9 [asm]. */
int ship_weapons_percent(SHIPUNIT *ship)
{
  EngineeringUnit *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = g_player_ship;
  units = ship->units;
  power = units[13].power;
  maximum = units[13].max_power;
  power += units[14].power;
  maximum += units[14].max_power;
  power += units[15].power;
  maximum += units[15].max_power;
  power += units[16].power;
  maximum += units[16].max_power;
  power += units[17].power;
  maximum += units[17].max_power;
  power += units[18].power;
  maximum += units[18].max_power;
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of the engine units 27-31: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fdcb [asm]. */
int ship_engines_percent(SHIPUNIT *ship)
{
  EngineeringUnit *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = g_player_ship;
  units = ship->units;
  power = units[27].power;
  maximum = units[27].max_power;
  power += units[28].power;
  maximum += units[28].max_power;
  power += units[29].power;
  maximum += units[29].max_power;
  power += units[30].power;
  maximum += units[30].max_power;
  power += units[31].power;
  maximum += units[31].max_power;
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of units 8-12: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fe95 [asm]. */
int ship_units08_12_percent(SHIPUNIT *ship)
{
  EngineeringUnit *units;
  int power;
  int maximum;

  if (ship == 0)
    ship = g_player_ship;
  units = ship->units;
  power = units[8].power;
  maximum = units[8].max_power;
  power += units[9].power;
  maximum += units[9].max_power;
  power += units[10].power;
  maximum += units[10].max_power;
  power += units[11].power;
  maximum += units[11].max_power;
  power += units[12].power;
  maximum += units[12].max_power;
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Percent of all the ship's units: total power (+0x30) against total maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6ff5f [asm]; fx uses it to scale shield damage. */
int ship_total_power_percent(SHIPUNIT *ship)
{
  EngineeringUnit *units;
  int power;
  int maximum;
  int i;

  power = 0;
  maximum = 0;
  if (ship == 0)
    ship = g_player_ship;
  units = ship->units;
  for (i = 0; i < (int)ship->unit_count; i++) {
    power += units[i].power;
    maximum += units[i].max_power;
  }
  if (power == 0)
    return 0;
  return (float)power / maximum * 100.0;
}

/** Set each unit's power request (+0x98) from its type: types 3 and 4 ask for their maximum (+0x38); types 5 and 6 ask
 *  for the maximum scaled by a ship pool value (ship +0x58: +0x14 or +0x30, per 100) and the unit's stability (+0x78,
 *  per 110), and that also becomes the unit's level (+0x90).  The player's ship when ship is 0.
 *  @note DOS VA 0x6fffb [asm]. */
void ship_set_power_requests(SHIPUNIT *ship)
{
  EngineeringUnit *units;
  ShipPower *pools;
  int i;
  int type;

  if (ship == 0)
    ship = g_player_ship;
  units = ship->units;
  pools = &ship->power;
  for (i = 0; i < (int)ship->unit_count; i++) {
    type = units[i].type;
    if (type == 3 || type == 4) {
      units[i].requested_power = units[i].max_power;
    } else if (type == 5) {
      units[i].requested_power = units[i].max_power * (pools->reactors[0].override_level / 100.0) *
                                          (units[i].stability / 110.0);
      units[i].power_limit = units[i].requested_power;
    } else if (type == 6) {
      units[i].requested_power = units[i].max_power * (pools->reactors[1].override_level / 100.0) *
                                          (units[i].stability / 110.0);
      units[i].power_limit = units[i].requested_power;
    }
  }
}

/** @brief Puts all the player's units back in their starting state and the alert level to 0.
 *  @note DOS VA 0x70173, 129 bytes. */
void gl_reset_all_damage(void)

{
  if (g_player_ship != 0) {
    memcpy((void *)g_player_ship->units, enterprise_unit_defaults, g_player_ship->unit_count * 0x9c);
  }
  gl_reset_timers(g_player_ship);
  gl_init_power_block(g_player_ship,&g_player_ship->power);
  mono_print("\n\n\n\nDAMAGE RESET\n\n\n\n");
  fx_set_alert_level_quiet(0);
  g_space_redraw = 1;
  return;
}

extern char g_unit_gauges[];          /**< DOS 0x161364: engineering gauges, 0x30 bytes each */
extern int g_shield_unit_order[8];    /**< DOS 0x164bac: shield gauge i shows unit 0, 6, 1, 7, 2, 4, 5, 3 */



/** Link each engineering unit to its two gauges (0x30-byte records at 0x161364: gauge 2i+1 its power, gauge 2i its
 *  damage; gauges 0-15 show the shields in g_shield_unit_order) and fill them: power % (+0x30 / +0x38 at +4, +0x34 /
 *  +0x38 at +0) and damage (+0x64, +0x60 per 180, in percent).  Non-player ships that have a crew record (+0x4c) get
 *  no gauges.  Then rebuild the hit zones (gl_build_zone_lists) and gl_reset_timers.
 *  @note DOS VA 0x70220 [asm]. */
void gl_link_unit_gauges(SHIPUNIT *self)
{
  EngineeringUnit *units;
  StatusGauge *gauges;
  int power_gauge;
  int damage_gauge;
  unsigned int i;
  int unit;
  int value;

  units = self->units;
  gauges = (StatusGauge *)g_unit_gauges;
  if (self->ship == 0 || self == g_player_ship) {
    for (i = 0; i < self->unit_count; i++) {
      if (i <= 7)
        unit = g_shield_unit_order[i];
      else
        unit = i;
      damage_gauge = i * 2;
      power_gauge = i * 2 + 1;
      units[unit].power_gauge = &gauges[power_gauge];
      units[unit].damage_gauge = &gauges[damage_gauge];
      value = (float)units[unit].power / units[unit].max_power * 100.0;
      gauges[power_gauge].shown_value = value;
      value = (float)units[unit].power_setting / units[unit].max_power * 100.0;
      gauges[power_gauge].value = value;
      value = units[unit].damage_shown / 180.0 * 100.0;
      gauges[damage_gauge].value = value;
      value = units[unit].damage / 180.0 * 100.0;
      gauges[damage_gauge].shown_value = value;
      gauges[power_gauge].unit = &units[unit];
      gauges[damage_gauge].unit = &units[unit];
    }
  } else {
    for (i = 0; i < self->unit_count; i++) {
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
  uint i;
  StatusGauge *power_gauge;
  StatusGauge *damage_gauge;
  EngineeringUnit *units;
  
  units = self->units;
  if (((uint)(self->ship) == (uint)(0)) || ((uint)(self) == (uint)(g_player_ship))) {
    for (i = 0; i < self->unit_count; i++) {
      power_gauge = units[i].power_gauge;
      damage_gauge = units[i].damage_gauge;
      if (power_gauge != 0) {
        power_gauge->unit = 0;
      }
      if (damage_gauge != 0) {
        damage_gauge->unit = 0;
      }
      units[i].power_gauge = 0;
      units[i].damage_gauge = 0;
    }
    self->ship = 0;
    gl_reset_timers(self);
  }
  gl_free_zone_lists(self);
  return;
}

/** @brief Creates a ship's engineering record and its units; the player's record is kept when it exists. */
SHIPUNIT * gl_ship_create(CombatShip *ship)

{
  SHIPUNIT *self;
  EngineeringUnit *units;

  int is_new = 1;
  if ((ship == 0) || (ship->ship_class == 2)) {
    if (g_player_ship != 0) {
      self = (g_player_ship);
      is_new = 0;
    }
    else {
      self = (SHIPUNIT *)(mem_alloc(0xf8,"SHIP UNIT","..\\engineer\\gl.cpp",0xef));
    }
    if (self == (SHIPUNIT *)0x0) {
      mono_print("%s\n","Could not create global enterprise system.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0xf2);
      sttng_fatal_error(0,"Could not create global enterprise system.",config_error_exit_code());
    }
    self->ship_class = 2;
    self->unit_count = 0x23;
    if (is_new) {
      units = (EngineeringUnit *)mem_alloc(0x1554,"Units","..\\engineer\\gl.cpp",0xf9);
      if (units == (EngineeringUnit *)(void *)0x0) {
        mono_print("%s\n","Could not create system units.");
        mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0xfa);
        sttng_fatal_error(0,"Could not create system units.",config_error_exit_code());
      }
      memcpy(units, enterprise_unit_defaults, self->unit_count * 0x9c);
      self->units = units;
    }
    strcpy((char *)self,"Enterprise");
  }
  else {
    self = (SHIPUNIT *)(mem_alloc(0xf8,"SHIP UNIT","..\\engineer\\gl.cpp",0x105));
    if (self == (SHIPUNIT *)0x0) {
      mono_print("%s\n","Could not create ship system.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0x106);
      sttng_fatal_error(0,"Could not create ship system.",config_error_exit_code());
    }
    units = (EngineeringUnit *)mem_alloc(0xc30,"GenUnits","..\\engineer\\gl.cpp",0x108);
    if (units == (EngineeringUnit *)(void *)0x0) {
      mono_print("%s\n","Could not create system units.");
      mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\engineer\\gl.cpp",0x109);
      sttng_fatal_error(0,"Could not create system units.",config_error_exit_code());
    }
    self->ship_class = ship->ship_class;
    self->unit_count = 0x14;
    self->units = units;
    memcpy(units, other_ship_unit_defaults, self->unit_count * 0x9c);
  }
  if (is_new) {
    gl_init_power_block(self,&self->power);
    self->alarm_tick = 0;
    *(undefined4 *)&self->report[0] = 0;
    *(undefined4 *)&self->report[1] = 0;
    *(undefined4 *)&self->report[2] = 0;
    *(undefined4 *)&self->report[3] = 0;
    *(undefined4 *)&self->report[4] = 0;
    *(undefined4 *)&self->report[5] = 0;
    *(undefined4 *)&self->report[6] = 0;
    *(undefined4 *)&self->report[7] = 0;
    *(undefined4 *)&self->report[8] = 0;
    *(undefined4 *)&self->report[9] = 0;
    *(undefined4 *)&self->report[10] = 0;
    *(undefined4 *)&self->report[11] = 0;
    *(undefined4 *)&self->report[12] = 0;
    *(undefined4 *)&self->report[13] = 0;
  }
  if (ship != 0) {
    ship->systems = self;
    self->ship = ship;
  }
  else {
    self->ship = 0;
  }
  ai_hold_current_power(self);
  return self;
}

/** Scale the selected units' current and maximum power by a percentage.
 *  @note DOS VA 0x708ba. */
void gl_units_scale_power(SHIPUNIT *ship, int unit_type, int percent)
{
  int unit;
  float scale;
  unsigned i;

  scale = percent / 100.0;
  for (i = 0; i < ship->unit_count; i++) {
    unit = (int)&ship->units[i];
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
void gl_units_set_power(int self,int type,undefined4 nominal,undefined4 maximum,undefined4 power)

{
  uint i;
  int unit;
  
  for (i = 0; i < *(uint *)(self + 0x24); i++) {
    unit = *(int *)(self + 0x20) + i * 0x9c;
    if ((type == 0x100e) || (*(int *)(unit + 0x20) == type)) {
      *(undefined4 *)(unit + 0x30) = power;
      *(undefined4 *)(unit + 0x38) = maximum;
      *(undefined4 *)(unit + 0x3c) = nominal;
    }
  }
  return;
}

/** @brief Sets damage and its limits for all units of a type (0x100e: every type).
 *  @note DOS VA 0x709cc, 112 bytes. */
void gl_units_set_damage(int self,int type,undefined4 limit_low,undefined4 limit_high,undefined4 damage)

{
  uint i;
  int unit;
  
  for (i = 0; i < *(uint *)(self + 0x24); i++) {
    unit = *(int *)(self + 0x20) + i * 0x9c;
    if ((type == 0x100e) || (*(int *)(unit + 0x20) == type)) {
      *(undefined4 *)(unit + 0x60) = damage;
      *(undefined4 *)(unit + 0x70) = limit_high;
      *(undefined4 *)(unit + 0x6c) = limit_low;
    }
  }
  return;
}

/** @brief Frees a ship's units and the ship's engineering record. */
void gl_ship_free(SHIPUNIT *self)

{
  if (self != (SHIPUNIT *)0x0) {
    if (self->units != 0) {
      mem_free(self->units,"..\\engineer\\gl.cpp",0x188);
    }
    self->units = 0;
    mem_free(self,"..\\engineer\\gl.cpp",0x18c);
  }
  return;
}

/** The n-th engineering unit of the ship: a table of 0x9c-byte SHIPUNIT records. */

/** @brief Makes the eight lists of units that belong with this one [inf]; ships of kind 2 (or without a kind) get other sets than the rest.
 *  @relates SHIPUNIT
 *  @note DOS VA 0x70a96, 3258 bytes. */
void gl_build_zone_lists(SHIPUNIT *self)
{
  EngineeringUnit *units;
  Menu *list;

  units = self->units;
  if ((self->ship == 0) || (self->ship->ship_class == 2)) {
    list = 0;
    list = (Menu *)lists_append(list,units[22].name);
    list = (Menu *)lists_append(list,units[8].name);
    list = (Menu *)lists_append(list,units[13].name);
    list = (Menu *)lists_append(list,units[15].name);
    list = (Menu *)lists_append(list,units[19].name);
    list = (Menu *)lists_append(list,units[0].name);
    list = (Menu *)lists_append(list,units[25].name);
    list = (Menu *)lists_append(list,units[26].name);
    list = (Menu *)lists_append(list,units[32].name);
    list = (Menu *)lists_append(list,units[33].name);
    list = (Menu *)lists_append(list,units[34].name);
    list = (Menu *)lists_append(list,units[23].name);
    self->zones[0] = (ListNode *)list;
    list = 0;
    list = (Menu *)lists_append(list,units[8].name);
    list = (Menu *)lists_append(list,units[29].name);
    list = (Menu *)lists_append(list,units[30].name);
    list = (Menu *)lists_append(list,units[31].name);
    list = (Menu *)lists_append(list,units[13].name);
    list = (Menu *)lists_append(list,units[16].name);
    list = (Menu *)lists_append(list,units[20].name);
    list = (Menu *)lists_append(list,units[25].name);
    list = (Menu *)lists_append(list,units[26].name);
    list = (Menu *)lists_append(list,units[32].name);
    list = (Menu *)lists_append(list,units[33].name);
    list = (Menu *)lists_append(list,units[34].name);
    list = (Menu *)lists_append(list,units[23].name);
    self->zones[6] = (ListNode *)list;
    list = 0;
    list = (Menu *)lists_append(list,units[1].name);
    list = (Menu *)lists_append(list,units[21].name);
    list = (Menu *)lists_append(list,units[9].name);
    list = (Menu *)lists_append(list,units[14].name);
    list = (Menu *)lists_append(list,units[15].name);
    list = (Menu *)lists_append(list,units[19].name);
    list = (Menu *)lists_append(list,units[25].name);
    list = (Menu *)lists_append(list,units[26].name);
    list = (Menu *)lists_append(list,units[32].name);
    list = (Menu *)lists_append(list,units[33].name);
    list = (Menu *)lists_append(list,units[34].name);
    list = (Menu *)lists_append(list,units[23].name);
    self->zones[1] = (ListNode *)list;
    list = 0;
    list = (Menu *)lists_append(list,units[7].name);
    list = (Menu *)lists_append(list,units[9].name);
    list = (Menu *)lists_append(list,units[20].name);
    list = (Menu *)lists_append(list,units[16].name);
    list = (Menu *)lists_append(list,units[25].name);
    list = (Menu *)lists_append(list,units[26].name);
    list = (Menu *)lists_append(list,units[32].name);
    list = (Menu *)lists_append(list,units[33].name);
    list = (Menu *)lists_append(list,units[34].name);
    list = (Menu *)lists_append(list,units[23].name);
    self->zones[7] = (ListNode *)list;
    list = 0;
    list = (Menu *)lists_append(list,units[2].name);
    list = (Menu *)lists_append(list,units[27].name);
    list = (Menu *)lists_append(list,units[17].name);
    list = (Menu *)lists_append(list,units[25].name);
    list = (Menu *)lists_append(list,units[24].name);
    list = (Menu *)lists_append(list,units[10].name);
    self->zones[2] = (ListNode *)list;
    list = 0;
    list = (Menu *)lists_append(list,units[4].name);
    list = (Menu *)lists_append(list,units[28].name);
    list = (Menu *)lists_append(list,units[18].name);
    list = (Menu *)lists_append(list,units[26].name);
    list = (Menu *)lists_append(list,units[24].name);
    list = (Menu *)lists_append(list,units[10].name);
    self->zones[4] = (ListNode *)list;
    list = 0;
    list = (Menu *)lists_append(list,units[5].name);
    list = (Menu *)lists_append(list,units[10].name);
    list = (Menu *)lists_append(list,units[11].name);
    list = (Menu *)lists_append(list,units[12].name);
    list = (Menu *)lists_append(list,units[21].name);
    list = (Menu *)lists_append(list,units[24].name);
    list = (Menu *)lists_append(list,units[33].name);
    list = (Menu *)lists_append(list,units[34].name);
    list = (Menu *)lists_append(list,units[23].name);
    self->zones[5] = (ListNode *)list;
    list = 0;
    list = (Menu *)lists_append(list,units[3].name);
    list = (Menu *)lists_append(list,units[8].name);
    list = (Menu *)lists_append(list,units[12].name);
    list = (Menu *)lists_append(list,units[16].name);
    list = (Menu *)lists_append(list,units[20].name);
    list = (Menu *)lists_append(list,units[32].name);
    self->zones[3] = (ListNode *)list;
  }
  else {
    list = 0;
    list = (Menu *)lists_append(list,units[8].name);
    list = (Menu *)lists_append(list,units[10].name);
    list = (Menu *)lists_append(list,units[7].name);
    list = (Menu *)lists_append(list,units[13].name);
    list = (Menu *)lists_append(list,units[14].name);
    list = (Menu *)lists_append(list,units[17].name);
    list = (Menu *)lists_append(list,units[12].name);
    self->zones[0] = (ListNode *)list;
    list = 0;
    list = (Menu *)lists_append(list,units[9].name);
    list = (Menu *)lists_append(list,units[11].name);
    list = (Menu *)lists_append(list,units[6].name);
    list = (Menu *)lists_append(list,units[12].name);
    list = (Menu *)lists_append(list,units[18].name);
    list = (Menu *)lists_append(list,units[19].name);
    list = (Menu *)lists_append(list,units[15].name);
    list = (Menu *)lists_append(list,units[16].name);
    list = (Menu *)lists_append(list,units[13].name);
    list = (Menu *)lists_append(list,units[14].name);
    list = (Menu *)lists_append(list,units[17].name);
    self->zones[5] = (ListNode *)list;
    list = 0;
    list = (Menu *)lists_append(list,units[10].name);
    list = (Menu *)lists_append(list,units[13].name);
    list = (Menu *)lists_append(list,units[14].name);
    list = (Menu *)lists_append(list,units[17].name);
    list = (Menu *)lists_append(list,units[12].name);
    list = (Menu *)lists_append(list,units[6].name);
    self->zones[4] = (ListNode *)list;
    list = 0;
    list = (Menu *)lists_append(list,units[8].name);
    list = (Menu *)lists_append(list,units[9].name);
    list = (Menu *)lists_append(list,units[13].name);
    list = (Menu *)lists_append(list,units[14].name);
    list = (Menu *)lists_append(list,units[17].name);
    list = (Menu *)lists_append(list,units[12].name);
    list = (Menu *)lists_append(list,units[6].name);
    list = (Menu *)lists_append(list,units[18].name);
    list = (Menu *)lists_append(list,units[19].name);
    list = (Menu *)lists_append(list,units[15].name);
    list = (Menu *)lists_append(list,units[16].name);
    self->zones[1] = (ListNode *)list;
    list = 0;
    list = (Menu *)lists_append(list,units[18].name);
    list = (Menu *)lists_append(list,units[15].name);
    list = (Menu *)lists_append(list,units[16].name);
    list = (Menu *)lists_append(list,units[13].name);
    list = (Menu *)lists_append(list,units[14].name);
    list = (Menu *)lists_append(list,units[17].name);
    self->zones[3] = (ListNode *)list;
    list = 0;
    list = (Menu *)lists_append(list,units[12].name);
    list = (Menu *)lists_append(list,units[6].name);
    list = (Menu *)lists_append(list,units[18].name);
    list = (Menu *)lists_append(list,units[19].name);
    list = (Menu *)lists_append(list,units[15].name);
    list = (Menu *)lists_append(list,units[16].name);
    list = (Menu *)lists_append(list,units[13].name);
    list = (Menu *)lists_append(list,units[14].name);
    list = (Menu *)lists_append(list,units[17].name);
    self->zones[2] = (ListNode *)list;
  }
}

/** @brief Frees the eight zone lists of a ship.
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x125944.
 *  @note DOS VA 0x71750, 536 bytes. */
void gl_free_zone_lists(SHIPUNIT *self)

{
  if (((uint)(self->ship) == (uint)(0)) || ((uint)(self) == (uint)(g_player_ship))) {
    if (self->zones[0] != (ListNode *)(Menu *)0x0) {
      lists_free(self->zones[0],0);
    }
    self->zones[0] = (ListNode *)(Menu *)0x0;
    if (self->zones[6] != (ListNode *)(Menu *)0x0) {
      lists_free(self->zones[6],0);
    }
    self->zones[6] = (ListNode *)(Menu *)0x0;
    if (self->zones[1] != (ListNode *)(Menu *)0x0) {
      lists_free(self->zones[1],0);
    }
    self->zones[1] = (ListNode *)(Menu *)0x0;
    if (self->zones[7] != (ListNode *)(Menu *)0x0) {
      lists_free(self->zones[7],0);
    }
    self->zones[7] = (ListNode *)(Menu *)0x0;
    if (self->zones[2] != (ListNode *)(Menu *)0x0) {
      lists_free(self->zones[2],0);
    }
    self->zones[2] = (ListNode *)(Menu *)0x0;
    if (self->zones[4] != (ListNode *)(Menu *)0x0) {
      lists_free(self->zones[4],0);
    }
    self->zones[4] = (ListNode *)(Menu *)0x0;
    if (self->zones[5] != (ListNode *)(Menu *)0x0) {
      lists_free(self->zones[5],0);
    }
    self->zones[5] = (ListNode *)(Menu *)0x0;
    if (self->zones[3] != (ListNode *)(Menu *)0x0) {
      lists_free(self->zones[3],0);
    }
    self->zones[3] = (ListNode *)(Menu *)0x0;
  }
  else {
    if (self->zones[0] != (ListNode *)(Menu *)0x0) {
      lists_free(self->zones[0],0);
    }
    self->zones[0] = (ListNode *)(Menu *)0x0;
    if (self->zones[5] != (ListNode *)(Menu *)0x0) {
      lists_free(self->zones[5],0);
    }
    self->zones[5] = (ListNode *)(Menu *)0x0;
    if (self->zones[4] != (ListNode *)(Menu *)0x0) {
      lists_free(self->zones[4],0);
    }
    self->zones[4] = (ListNode *)(Menu *)0x0;
    if (self->zones[1] != (ListNode *)(Menu *)0x0) {
      lists_free(self->zones[1],0);
    }
    self->zones[1] = (ListNode *)(Menu *)0x0;
    if (self->zones[3] != (ListNode *)(Menu *)0x0) {
      lists_free(self->zones[3],0);
    }
    self->zones[3] = (ListNode *)(Menu *)0x0;
    if (self->zones[2] != (ListNode *)(Menu *)0x0) {
      lists_free(self->zones[2],0);
    }
    self->zones[2] = (ListNode *)(Menu *)0x0;
  }
  return;
}

/** @brief Clears the unit timers, the gauge table and the ship's power totals; 0 is the player's ship.
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x125b84.
 *  @note DOS VA 0x71968, 215 bytes. */
void gl_reset_timers(SHIPUNIT *self)

{
  int unit;
  int i;
  
  if (self == (SHIPUNIT *)0x0) {
    self = (g_player_ship);
  }
  if (self != (SHIPUNIT *)0x0) {
    for (i = 0; i < (int)self->unit_count; i++) {
      unit = (int)&self->units[i];
      *(undefined4 *)(unit + 0x58) = 0;
      *(undefined4 *)(unit + 0x5c) = 0;
    }
    for (i = 0; i < 0x46; i++) {
      *(undefined4 *)(&g_gl_slot_table + i * 0x30) = 0;
    }
    self->alarm_tick = 0;
    self->power.reactors[0].tick = 0;
    self->power.reactors[0].step_tick = 0;
    self->power.reactors[1].tick = 0;
    self->power.reactors[1].step_tick = 0;
    self->power.grid_tick = 0;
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
void gl_update_diagram_colors(uint *page)
{
  int gauge;
  int unit;
  uint i;
  int color;

  for (i = 0; i < *page; i++) {
    if (*(int *)(page[1] + i * 0x54 + 0x1c) == 4) {
      gauge = *(int *)(page[1] + i * 0x54 + 0x20);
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
void gl_diagram_slot_store(undefined4 *slot,int unit)

{
  *slot = *(undefined4 *)(unit + 0x2c);
  return;
}

/** @brief Returns a unit's palette slot in the diagram.
 *  @note DOS VA 0x71d49, 31 bytes. */
undefined4 gl_diagram_slot_get(int unit)

{
  return *(undefined4 *)(unit + 0x2c);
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
void gl_init_power_block(SHIPUNIT *self,ShipPower *power)

{
  EngineeringUnit *units;
  int i;
  int reactor_a;
  int reactor_b;
  int battery;
  
  if (self == (SHIPUNIT *)0x0) {
    self = (g_player_ship);
  }
  units = self->units;
  for (i = 0; i < (int)self->unit_count; i++) {
    units[i].drain_rate = 0;
    units[i].drain_tick = 0;
  }
  if ((uint)(self) == (uint)(g_player_ship)) {
    reactor_a = 0x21;
    reactor_b = 0x22;
    battery = 0x20;
  }
  else {
    reactor_a = 0x11;
    reactor_b = 0x12;
    battery = 0x13;
  }
  *(unsigned long *)power = 0xffff;
  power->reactors[0].delta = 0x14;
  ((unsigned long *)power)[2] = 0x123;
  power->reactors[0].tick = g_game_clock;
  power->reactors[0].step_tick = g_game_clock;
  power->reactors[0].override_level = 100;
  power->reactors[0].unit = &units[reactor_a];
  ((unsigned long *)power)[7] = 0xffff;
  power->reactors[1].delta = 0x4b;
  ((unsigned long *)power)[9] = 0x123;
  power->reactors[1].tick = g_game_clock;
  power->reactors[1].step_tick = g_game_clock;
  power->reactors[1].override_level = 100;
  power->reactors[1].unit = &units[reactor_b];
  power->reserve = 0x960;
  ((unsigned long *)power)[0xf] = 0x123;
  power->grid_tick = g_game_clock;
  power->torpedoes = 0x113;
  ((unsigned long *)power)[0x13] = 0;
  ((unsigned long *)power)[0x14] = 2;
  power->used = 0;
  power->surplus = 0;
  power->battery_unit = &units[battery];
  return;
}

/** @brief Draws the three power columns (in use, free, needed for repairs) when a value has changed.
 *  @note DOS VA 0x7205a, 998 bytes. */
void gl_draw_power_columns(ShipPower *self)

{
  unsigned row;
  char text [8];
  int value;
  unsigned height;
  
  if (g_gl_drawn_power_used == self->used && g_gl_drawn_power_available == self->reserve && g_gl_drawn_repair_power == self->surplus) {
    ;
  }
  else {
    screen_save_text_state();
    screen_select_font(0);
    cpputils_fill_rect(0x94,0xee,0xee,0x164,0);
    screen_set_text_colors(0xd,0);
    value = self->used;
    if (value < 0) {
      strcpy(text,"---");
    }
    else {
      crt_sprintf(text,"%d",(int)(value / 1.334));
    }
    height = 0;
    if (value > 0) {
      if (0x960 < value) {
        value = 0x960;
      }
      height = (int)(value / 2400.0f * 100.0);
      for (row = 0; row < height; row++) {
        if (((row & 1) != 0) && (row < 100)) {
          screen_draw_hline(0x163 - row,0x9d,0xb1,0xd);
        }
      }
      screen_draw_string(0xa0,0x159 - height,(Menu *)text);
    }
    else {
      screen_draw_string(0xa0,0x159,(Menu *)text);
    }
    value = self->reserve - self->used;
    if (value > 0x960) {
      crt_sprintf(text,"%d+",0x707);
      value = 0x960;
    }
    else {
      if (value < 0) {
        strcpy(text,"---");
      }
      else {
        crt_sprintf(text,"%d",(int)(value / 1.334));
      }
    }
    screen_set_text_colors(0x10,0);
    height = 0;
    if (value > 0) {
      height = (int)(value / 2400.0f * 100.0);
      if ((int)height > 0x61) {
        height = 100;
      }
      for (row = 0; row < height; row++) {
        if (((row & 1) != 0) && (row < 100)) {
          screen_draw_hline(0x163 - row,0xb4,0xcf,0x10);
        }
      }
      screen_draw_string(0xb8,0x159 - height,(Menu *)text);
    }
    else {
      screen_draw_string(0xb8,0x159,(Menu *)text);
    }
    screen_set_text_colors(0x23,0);
    if (self->surplus < 0) {
      strcpy(text,"---");
    }
    else {
      crt_sprintf(text,"%d",(int)(self->surplus / 1.334));
    }
    height = 0;
    if (self->surplus > 0) {
      height = (int)(self->surplus / 10380.0 * 100.0);
      for (row = 0; (row < height && (row < 100));
          row++) {
        if ((row & 1) != 0) {
          screen_draw_hline(0x163 - row,0xd2,0xe6,0x23);
        }
      }
      screen_draw_string(0xd2,0x159 - height,(Menu *)text);
    }
    else {
      screen_draw_string(0xd2,0x159,(Menu *)text);
    }
    screen_mark_dirty(0x94,0xee,0xee,0x164);
    screen_restore_text_state();
    g_gl_drawn_power_used = self->used;
    g_gl_drawn_power_available = self->reserve;
    g_gl_drawn_repair_power = self->surplus;
  }
  return;
}

void mech_draw_unit_info(char *unit, char redraw);   /**< DOS 0x6d22c: second argument is a byte flag */


/** Drag an engineering gauge with the mouse while the button is held. The gauge's value follows the mouse x
 *  from its left edge (+0x10): a 0x1000 gauge (setting in tenths, 101 pixels wide) gives 0..10, others (119
 *  pixels) a percentage. Gauge kind (+0x18 & 0xf0) 0x10 sets the unit's +0x64 from its +0x70, 0x20 its power
 *  setting (+0x34) from its maximum (+0x38; with +0x18 bit 0x200 only while +0x60 is clear), keeping within
 *  the free power (reactor pool +0x20 + +4 for the main unit 0x20/0x11, else +0x38 - +0x60). Each step redraws
 *  ship power, the panel and the pool, blinks three panel lights every 0x12 ticks and updates the screen.
 *  A gauge with +0x18 bit 0x800 is fixed.
 *  @note DOS VA 0x72440 [asm]. */
void gl_gauge_drag(SHIPUNIT *ship, int panel, int *gauge)
{
  EngineeringUnit *unit;
  ShipPower *pool;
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
    pool = &ship->power;
    unit = (EngineeringUnit *)(char *)gauge[0xb];
    if ((char *)&ship->units[unit_index] == (char *)unit)
      avail = pool->reactors[1].delta + pool->reactors[0].delta;
    else
      avail = pool->reserve - pool->used;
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
          power = unit->damage_capacity * frac;
          if (power - unit->damage_shown < avail)
            avail -= power - unit->damage_shown;
          if (value > gauge[1])
            value = gauge[1];
          gauge[0] = value;
          unit->damage_shown = power;
        }
        else if ((gauge[6] & 0xf0) == 0x20) {
          if (gauge[6] & 0x200) {
            if (unit->damage == 0) {
              gauge[0] = value;
              power = unit->max_power * frac;
              unit->power_setting = power;
            }
          }
          else {
            power = unit->max_power * frac;
            if (power - unit->power < avail)
              avail -= power - unit->power;
            gauge[0] = value;
            unit->power_setting = power;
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
        unit->power_setting = value;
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
      mech_draw_unit_info((char *)unit, 0);
      screen_update_frame();
      audio_update();
    }
    gauge[2] = gauge[0];
    gauge[3] = gauge[1];
  }
}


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
  EngineeringUnit *unit;
  unsigned int index;
  int pause_clock_delta;
};

/** Update engineering power totals, ship status, and life-support warnings.
 *  @note DOS VA 0x727c6, 1580 bytes. */
void gl_update_ship_power(SHIPUNIT *ship)
{
  EngineeringPowerTotals *totals;
  ShipPower *reactor;
  EngineeringUnit *unit;
  unsigned int index;

  totals = 0;
  reactor = 0;
  unit = 0;
  if (((int)(g_power_pause_deadline - g_game_clock) > 0 ? (int)(g_power_pause_deadline - g_game_clock) : -(int)(g_power_pause_deadline - g_game_clock)) > 0x110d) {
    g_power_pause_deadline = g_game_clock;
  }
  reactor = &ship->power;
  totals = (EngineeringPowerTotals *)ship->report;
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
    reactor->used = 0;
    for (index = 0; index < ship->unit_count; index++) {
      unit = ship->units + index;
      switch (unit->type) {
        case 2:
        case 5:
        case 6:
        case 13:
          continue;
        default:
          reactor->used += unit->power_setting - unit->power;
          break;
      }
    }
    gl_draw_power_columns(reactor);
    return;
  }

  ship_reactor_tick(ship);
  ship->power.surplus = 0;
  ship->power.used = 0;
  if (ship->alarm_tick < (int)g_game_clock) {
    if (ship != g_player_ship || *(byte *)(g_engineering_env + 0xac)) {
      if (ship->ship != 0) {
        ai_update_ship_condition(ship);
      }
      else {
        ship_status_report(ship, 0);
      }
    }
    else if (ship == g_player_ship) {
      ship_status_report(ship, 0);
    }
    ship->alarm_tick = g_game_clock + 0x5af;
  }
  else {
    if ((ship->alarm_tick - (int)g_game_clock > 0 ? ship->alarm_tick - (int)g_game_clock : -(ship->alarm_tick - (int)g_game_clock)) > 0x110d) {
      ship->alarm_tick = g_game_clock;
    }
  }
  totals->available_power = 0;
  totals->reserve_power = 0;
  totals->maximum_power = 0;
  totals->current_power = 0;
  for (index = 0; index < ship->unit_count; index++) {
    unit = ship->units + index;
    switch (unit->type) {
    case 2:
      totals->available_power += unit->damage_capacity;
      totals->reserve_power += unit->damage;
      totals->maximum_power += unit->max_power;
      totals->current_power += unit->power;
      gl_unit_power_tick(ship, unit);
      gl_unit_damage_tick(ship, unit);
      break;
    case 5:
    case 6:
      totals->available_power += unit->damage_capacity;
      totals->reserve_power += unit->damage;
      units_update_reactor(ship, unit);
      gl_unit_damage_tick(ship, unit);
      break;
    case 13:
      totals->available_power += unit->damage_capacity;
      totals->reserve_power += unit->damage;
      totals->maximum_power += unit->max_power;
      totals->current_power += unit->power;
      gl_unit_damage_tick(ship, unit);
      break;
    default:
      totals->available_power += unit->damage_capacity;
      totals->reserve_power += unit->damage;
      totals->maximum_power += unit->max_power;
      totals->current_power += unit->power;
      gl_unit_power_step(ship, unit);
      gl_unit_damage_tick(ship, unit);
      break;
    }
  }
  if (ship == g_player_ship) {
    unit = &ship->units[23];
    int life_support_percent = (int)((double)unit->power / unit->max_power * 100.0);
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
      if (unit->power <= 0) {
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




/** DOS frame slots for the tick calculation and its x87 scratch values. */
struct ReactorTickFrame {
  int tick_delta;
  EngineeringUnit *system;
  StatusGauge *gauge;
  ShipPower *state;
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
void ship_reactor_tick(SHIPUNIT *ship_address)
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
  frame.state = &ship_address->power;
  /* Integrate the primary feed and adjust its condition under load. */
  frame.tick_delta = (int)g_game_clock - frame.state->reactors[0].tick;
  frame.elapsed = (float)frame.tick_delta;
  if (frame.elapsed > reactor_primary_tick_min) {
    frame.elapsed = frame.elapsed / reactor_primary_tick_scale;
    if (1.0 < frame.elapsed) {
      frame.elapsed = 1.0f;
    }
    frame.state->reactors[0].tick = g_game_clock;
    frame.system = ship_address->units + frame.primary_index;
    frame.load = (float)frame.system->power / (float)frame.system->max_power;
    frame.condition = frame.system->stability / reactor_primary_condition_scale;
    if (frame.load >= reactor_primary_load_threshold) {
      frame.load = (frame.load + reactor_primary_load_offset) * reactor_primary_load_scale + 1.0;
    }
    frame.state->reactors[0].delta = (int)(frame.load * reactor_primary_delta_scale * frame.condition * frame.elapsed);
    if (frame.load > frame.condition) {
      if (frame.state->reactors[0].step_tick < (int)g_game_clock) {
        if (frame.state->reactors[0].override_level == 100) {
          frame.state->reactors[0].override_level = 99;
          frame.state->reactors[0].step_tick = (int)g_game_clock + 0x5af;
        }
        else {
          frame.wear = 1;
          --frame.system->stability;
          if (frame.system->stability < 0) {
            frame.system->stability = 0;
          }
          frame.state->reactors[0].step_tick = (int)g_game_clock + 0x5af - (100 - frame.system->stability) * 4;
        }
      }
    }
    else if (frame.load * reactor_primary_recovery_threshold < frame.condition && frame.state->reserve > 25) {
      if (frame.state->reactors[0].step_tick < (int)g_game_clock) {
        ++frame.system->stability;
        if (frame.system->stability > 95) {
          frame.system->stability = 95;
        }
        frame.state->reactors[0].step_tick = (int)g_game_clock + 0x110d;
      }
    }
    frame.efficiency = (int)(frame.load * frame.condition * reactor_primary_efficiency_scale);
    if (frame.wear) {
      if (ship_address == g_player_ship) {
        if (frame.system->stability <= 0x32 || frame.efficiency < 0x36) {
          reactor_warning(0, frame.efficiency, frame.system->stability);
        }
      }
    }
  }
  else {
    frame.state->reactors[0].delta = 0;
  }
  /* The secondary feed uses its own scaling and wear curve. */
  frame.tick_delta = (int)g_game_clock - frame.state->reactors[1].tick;
  frame.elapsed = (float)frame.tick_delta;
  if (frame.elapsed > reactor_secondary_tick_min) {
    frame.elapsed = frame.elapsed / reactor_secondary_tick_scale;
    if (1.0 < frame.elapsed) {
      frame.elapsed = 1.0f;
    }
    frame.state->reactors[1].tick = g_game_clock;
    frame.system = ship_address->units + frame.secondary_index;
    frame.load = (float)frame.system->power / (float)frame.system->max_power;
    frame.condition = frame.system->stability / reactor_secondary_condition_scale;
    if (frame.load >= reactor_secondary_load_threshold) {
      frame.load = (frame.load + reactor_secondary_load_offset) * reactor_secondary_load_scale + 1.0;
    }
    frame.state->reactors[1].delta = (int)(frame.load * reactor_secondary_delta_scale * frame.condition * frame.elapsed);
    if (frame.load > frame.condition) {
      if (frame.state->reactors[1].step_tick < (int)g_game_clock) {
        if (frame.state->reactors[1].override_level == 100) {
          frame.state->reactors[1].override_level = 99;
          frame.state->reactors[1].step_tick = (int)g_game_clock + 0x5af;
        }
        else {
          frame.wear = 1;
          --frame.system->stability;
          if (frame.system->stability < 0) {
            frame.system->stability = 0;
          }
          frame.tick_delta = (int)((reactor_secondary_wear_base - frame.system->stability) * reactor_secondary_wear_scale);
          frame.state->reactors[1].step_tick = (int)g_game_clock + 0x5af - frame.tick_delta;
        }
      }
    }
    else if (frame.load * reactor_secondary_recovery_threshold < frame.condition && frame.state->reserve > 25) {
      if (frame.state->reactors[1].step_tick < (int)g_game_clock) {
        ++frame.system->stability;
        if (frame.system->stability > 95) {
          frame.system->stability = 95;
        }
        frame.state->reactors[1].step_tick = (int)g_game_clock + 0x110d;
      }
    }
    frame.efficiency = (int)(frame.load * frame.condition * reactor_secondary_efficiency_scale);
    if (frame.wear) {
      if (frame.system->stability <= 0x32 || frame.efficiency < 0x36) {
        if (ship_address == g_player_ship) {
          reactor_warning(1, frame.efficiency, frame.system->stability);
        }
      }
    }
  }
  else {
    frame.state->reactors[1].delta = 0;
  }
  /* Blend the two feeds and cap the reserve by the damage-adjusted capacity. */
  frame.system = ship_address->units + frame.reserve_index;
  frame.damage = (float)frame.system->damage;
  frame.damage_capacity = (float)frame.system->damage_capacity;
  if (frame.system->damage) {
    frame.reserve_capacity = (int)((frame.damage_capacity - frame.damage) / frame.damage_capacity * (float)frame.system->max_power);
  }
  else {
    frame.reserve_capacity = frame.system->max_power;
  }
  frame.state->reserve += (frame.state->reactors[1].delta + frame.state->reactors[0].delta) >> 1;
  frame.state->reserve = frame.state->reserve < frame.reserve_capacity ? frame.state->reserve : frame.reserve_capacity;
  frame.state->reserve = frame.state->reserve > 0 ? frame.state->reserve : 0;
  if (frame.system->damage && frame.system->damage_shown) {
    if ((int)g_game_clock > frame.state->grid_tick) {
      if (frame.state->reactors[1].delta + frame.state->reactors[0].delta > 0 || frame.state->reserve) {
        --frame.system->damage;
        --frame.system->damage_shown;
      }
      frame.state->grid_tick = (int)g_game_clock + 0x123;
    }
  }
  frame.system->power = frame.state->reserve;
  if (frame.system->power_gauge) {
    frame.gauge = frame.system->power_gauge;
    frame.gauge->shown_value = (int)((float)frame.system->power / (float)frame.system->max_power * reactor_gauge_scale);
    if (frame.gauge->shown_value > 97) {
      frame.gauge->shown_value = 100;
    }
  }
}

/** @brief Redraws the gauges of a page whose values have changed.
 *  @note DOS VA 0x733b0, 162 bytes. */
void gl_draw_changed_gauges(uint *page)

{
  uint i;
  int *gauge;
  
  for (i = 0; i < *page; i++) {
    if (*(int *)(page[1] + i * 0x54 + 0x1c) == 4) {
      gauge = *(int **)(page[1] + i * 0x54 + 0x20);
      if (((gauge[2] != *gauge) || (gauge[3] != gauge[1])) || ((*(unsigned *)((char *)gauge + 0x19) & 2) != 0)) {
        gauge_draw(gauge);
      }
      gauge[2] = *gauge;
      gauge[3] = gauge[1];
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
void gl_unit_damage_tick(SHIPUNIT *ship, EngineeringUnit *unit)
{
  StatusGauge *gauge;
  StatusGauge *power_gauge;
  ShipPower *pools;
  int step;
  char player;

  player = 0;
  pools = &ship->power;
  gauge = unit->damage_gauge;
  power_gauge = unit->power_gauge;
  if (ship == g_player_ship)
    player = 1;
  if (ship != g_player_ship || *(char *)(g_engineering_env + 0xac) != (char)0)
  if (unit->repair_target != unit->damage) {
    unit->damage_shown > unit->repair_target ? unit->damage_shown-- :
      unit->damage_shown < unit->repair_target ? unit->damage_shown++ : unit->damage_shown;
    unit->damage_shown = unit->damage_shown > 0 ? unit->damage_shown : 0;
    unit->damage_shown = unit->damage_shown < unit->damage_capacity ? unit->damage_shown : unit->damage_capacity;
  }
  if (unit->damage_shown > unit->damage)
    unit->damage_shown = unit->damage;
  if (unit->damage > unit->damage_capacity)
    unit->damage = unit->damage_capacity;
  if (player) {
    if (*(char *)(g_engineering_env + 0xac) != (char)0) {
      unit->damage_shown = unit->damage;
      if (gauge != 0) {
        gauge->shown_value = (float)unit->damage / unit->damage_capacity * 100.0;
        gauge->value = (float)unit->damage_shown / unit->damage_capacity * 100.0;
      }
    }
  } else {
    unit->damage_shown = unit->damage;
  }
  if (unit->damage_shown > 0) {
    if ((int)g_game_clock > unit->repair_tick &&
        (pools->reserve > 0 || pools->reactors[0].delta > 0 || pools->reactors[1].delta > 0)) {
      step = (int)(g_game_clock - unit->repair_tick) / 291.3f + 0.5;
      ++step;
      step = step < 5 ? step : 5;
      unit->damage_shown -= step;
      unit->damage -= step;
      unit->damage_shown = unit->damage_shown > 0 ? unit->damage_shown : 0;
      unit->damage = unit->damage > 0 ? unit->damage : 0;
      if (pools->reserve != 0)
        pools->reserve -= step;
      else if (pools->reactors[0].delta != 0)
        pools->reactors[0].delta -= step;
      else if (pools->reactors[1].delta != 0)
        pools->reactors[1].delta -= step;
      pools->reserve = pools->reserve > 0 ? pools->reserve : 0;
      pools->reactors[0].delta = pools->reactors[0].delta > 0 ? pools->reactors[0].delta : 0;
      pools->reactors[1].delta = pools->reactors[1].delta > 0 ? pools->reactors[1].delta : 0;
      if (unit->damage == 0 && power_gauge != 0)
        power_gauge->value = (float)unit->power_setting / unit->max_power * 100.0;
      unit->repair_tick = g_game_clock + 0x123;
    }
  }
  if (gauge != 0) {
    gauge->shown_value = (float)unit->damage / unit->damage_capacity * 100.0;
    gauge->value = (float)unit->damage_shown / unit->damage_capacity * 100.0;
  }
  pools->surplus += unit->damage_shown;
  pools->used += unit->damage_shown;
}

/** @brief Steps one engineering unit's power toward its setting.
 *  @note DOS VA 0x7382e, 718 bytes. */

/** Step one engineering unit's power by one unit toward its setting. Unless the unit is disabled (+0x60 > 0,
 *  which zeroes its gauge), once its step time (+0x58) has passed: an enemy ship (or ours with auto power on,
 *  DOS 0x1896a0 +0xac) moves its setting (+0x34) one toward its request (+0x98, capped by +0x90 when set), within
 *  0..maximum (+0x38). Raising power (+0x30) takes 25 from the first reserve that has it (reactor pool +0x38,
 *  then +4, then +0x20) and one from the pool's free count (+0x48); lowering returns 20 to +0x38. The next step
 *  is +0x40 game ticks away (half that when lowering). The unit's gauge (+0x88) shows power and setting in tenths
 *  of the maximum.
 *  @note DOS VA 0x7382e [asm]. */
void gl_unit_power_tick(SHIPUNIT *ship, EngineeringUnit *unit)
{
  StatusGauge *gauge;
  ShipPower *pool;

  pool = &ship->power;
  gauge = unit->power_gauge;
  if (unit->damage > 0) {
    if (gauge != 0) {
      gauge->value = 0;
      gauge->shown_value = 0;
    }
    return;
  }
  if (ship != g_player_ship || *(char *)(g_engineering_env + 0xac) != (char)0) {
    if ((int)g_game_clock > unit->next_tick) {
      if (unit->requested_power != unit->power) {
        if (unit->power_limit != 0)
          unit->requested_power = unit->requested_power < unit->power_limit ? unit->requested_power : unit->power_limit;
        unit->power_setting > unit->requested_power ? unit->power_setting-- : unit->power_setting < unit->requested_power ? unit->power_setting++ : unit->power_setting;
        unit->power_setting = unit->power_setting > 0 ? unit->power_setting : 0;
        unit->power_setting = unit->power_setting < unit->max_power ? unit->power_setting : unit->max_power;
      }
    }
  }
  if (unit->power_setting > unit->power) {
    if (pool->torpedoes > 0) {
      if ((int)g_game_clock > unit->next_tick) {
        if (pool->reserve >= 0x19) {
          pool->torpedoes--;
          pool->reserve -= 0x19;
          unit->power++;
          unit->next_tick = g_game_clock + unit->charge_interval;
        }
        else if (pool->reactors[0].delta >= 0x19) {
          pool->torpedoes--;
          pool->reactors[0].delta -= 0x19;
          unit->power++;
          unit->next_tick = g_game_clock + unit->charge_interval;
        }
        else if (pool->reactors[1].delta >= 0x19) {
          pool->torpedoes--;
          pool->reactors[1].delta -= 0x19;
          unit->power++;
          unit->next_tick = g_game_clock + unit->charge_interval;
        }
      }
    }
  }
  else if (unit->power_setting < unit->power) {
    if ((int)g_game_clock > unit->next_tick) {
      pool->torpedoes++;
      pool->reserve += 0x14;
      unit->power--;
      unit->next_tick = g_game_clock + (unit->charge_interval >> 1);
    }
  }
  if (gauge != 0) {
    gauge->shown_value = (float)unit->power / unit->max_power * 10.0;
    if (*(char *)(g_engineering_env + 0xac) != (char)0)
      gauge->value = (float)unit->power_setting / unit->max_power * 10.0;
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
void gl_unit_power_step(SHIPUNIT *ship, EngineeringUnit *unit)
{
  StatusGauge *gauge;
  ShipPower *pools;
  int step;
  char player;

  player = 0;
  pools = &ship->power;
  gauge = unit->power_gauge;
  if (ship == g_player_ship)
    player = 1;
  if (unit->damage > 0) {
    if (gauge != 0) {
      gauge->value = 0;
      gauge->shown_value = 0;
    }
    return;
  }
  if (!player)
    unit->power_setting = unit->max_power;
  if (unit->drain_rate != 0 && (g_ui_mode == 7 || g_ui_mode == 9)) {
    float drain = (int)(g_game_clock - unit->drain_tick) / 291.3;

    drain = drain < 1.0 ? drain : 1.0;
    drain = unit->drain_rate * drain;
    if (drain >= 1.0) {
      if (pools->reserve >= drain) {
        pools->reserve -= (int)drain;
      } else {
        unit->power -= (int)drain;
        unit->power = unit->power > 0 ? unit->power : 0;
      }
      unit->drain_tick = g_game_clock;
    }
  }
  if (ship != g_player_ship || *(char *)(g_engineering_env + 0xac) != (char)0)
  if ((int)g_game_clock > unit->next_tick) {
    if (unit->requested_power != unit->power) {
      if (unit->power_limit != 0)
        unit->requested_power = unit->requested_power < unit->power_limit ? unit->requested_power : unit->power_limit;
      unit->power_setting > unit->requested_power ? unit->power_setting-- :
        unit->power_setting < unit->requested_power ? unit->power_setting++ : unit->power_setting;
      unit->power_setting = unit->power_setting > 0 ? unit->power_setting : 0;
      unit->power_setting = unit->power_setting < unit->max_power ? unit->power_setting : unit->max_power;
    }
    if (unit->power_gauge != 0)
      units_update_request_gauge(unit, unit->power_gauge);
  }
  if (unit->power_setting > unit->power) {
    if (pools->reserve > 0)
    if ((int)g_game_clock > unit->next_tick) {
      step = (int)(g_game_clock - unit->next_tick) / (float)unit->charge_interval + 0.5;
      ++step;
      step = step < 5 ? step : 5;
      unit->power += step;
      pools->reserve -= step;
      unit->next_tick = g_game_clock + unit->charge_interval;
    }
  } else if (unit->power_setting < unit->power) {
    if ((int)g_game_clock > unit->next_tick) {
      if (pools->battery_unit != 0) {
        EngineeringUnit *donor = pools->battery_unit;
        if (donor->damage != 0 && donor->damage_shown != 0) {
          donor->damage--;
          donor->damage_shown--;
          pools->grid_tick = g_game_clock + 0x123;
        } else {
          pools->reserve++;
        }
      } else {
        pools->reserve++;
      }
      unit->power--;
      unit->next_tick = g_game_clock + (unit->charge_interval >> 1);
    }
  }
  if (gauge != 0)
    units_update_power_gauge(unit, gauge);
  pools->used += unit->power_setting - unit->power;
  pools->surplus += unit->power;
}
