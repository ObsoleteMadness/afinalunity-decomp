/** @file gl.cpp */


#include "colors.h"
#include "fatal.h"
#include "minmax.h"
#include "codes.h"
#include "clock.h"
#include "geoload.h"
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
#include "audio.h"
#include "config.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "fx.h"
#include "gl.h"
#include "lowlevel.h"
#include "mech.h"
#include "sprite.h"
#include "sttng.h"
#include "trace.h"
#include "units.h"
#include "util.h"
#include "draft_compat.h"
#include "space_env.h"
#include "engineering_env.h"
#include "cues.h"
#include "texture.h"
#include "texture.h"
#include "palette.h"
#define FULL_DAMAGE 180.0                /**< a unit's damage gauge is full at this many seconds of repair */
#define CLOCK_RATE 291.3                 /**< game clock units a second */
#define CLOCK_RATE_F 291.3f
#define STABLE 110.0                     /**< a reactor's power falls in proportion below this stability */
#define GAUGE_TENTHS 10                  /**< the marks of a GAUGE_TEN gauge */
#define ALL_BITS 0xffff
#define FUSION_DELTA 20
#define WARP_CORE_DELTA 75
#define WARN_STABILITY 50                /**< the computer speaks of a reactor that is below one of these */
#define WARN_EFFICIENCY 54
#define RECOVERY_RESERVE 25              /**< a reactor recovers only while the pool has more */
#define NEARLY_FULL 97                   /**< percent: the gauge shows it as full */
#define TORPEDO_POWER 20                 /**< given back by a torpedo that is unloaded */
/* The runs of palette colours that turn for the moving lights of the engineering panel: from, to. */
#define LIGHTS_FORWARD_A 0x77, 0x7f
#define LIGHTS_BACKWARD 0x72, 0x68
#define LIGHTS_FORWARD_B 0x48, 0x52
#define COLUMN_FOOT 0x163                /**< the three power columns */
#define SUPPLY_COLUMN 0x9d,0xb1
#define RESERVE_COLUMN 0xb4,0xcf
#define SURPLUS_COLUMN 0xd2,0xe6
#define PANEL_LIGHTS 12                 /**< palette colours 1 to 12 are lights of the engineering panels */
#define LIGHT_OFF 0x20                  /**< the grey of a light that is off: each component */
#define BLEED_STEP 25                   /**< power taken from one source at a time */
#define POWER_COLUMN_FULL 2400          /**< the height of a power column stands for this much */
#define FULL_OUTPUT 100                 /**< percent of a reactor's output */
#define OVERLOAD_STABILITY 95           /**< a reactor that is run above its rating is at most this stable */

/* Rectangles of the screen: left, top, right, bottom. */
#define POWER_GRAPH 0x94, 0xee, 0xee, 0x164   /**< the bars of the power output, use and surplus */
#define PAUSE_BOX 0x94, 0xe6, 0xed, 0xf4   /**< the "Time Paused" box */

/** The unit table of a ship, the player's when ship is 0. */
#define SHIP_UNITS(ship, units) \
  if (ship == 0) \
    ship = g_player_systems; \
  units = ship->units;
/** Ends a gauge function: the power in percent of the maximum. */
#define RETURN_PERCENT(power, maximum) \
  if (power == 0) \
    return 0; \
  return (float)power / maximum * 100.0;
extern SHIPUNIT *g_player_systems;  /**< DOS 0x1896a8 */
extern char g_pal_queue[];  /**< DOS 0x210b38 */

/** Engineering environment record (freed by mech_engineering_destroy); +0xac is a toggled byte flag here. [asm] (DOS 0x1896a0) */
extern EngEnv *g_engineering_env;  /**< DOS 0x1896a0 */

/** Mouse pointer X. [asm] (DOS 0x158384) */
extern "C" int g_mouse_x;  /**< DOS 0x158384 */

/** Flag set to 1 in flight_combined_reactor_output. [inf] (DOS 0x210e04) */
extern char g_space_redraw;  /**< DOS 0x210e04 */

/** Set to 1 by reactor_warning while the warning is showing. [inf] (DOS 0x210df8) */
extern int g_reactor_warning_active;  /**< DOS 0x210df8 */


#define STARTING_RESERVE 2400        /**< power in the ship\'s reserve */
#define STARTING_TORPEDOES 275

/** Cached copy of object field +0x60 used to skip redundant updates in gl_draw_power_columns. [inf] (DOS 0x164bd0) */
extern int g_gl_drawn_power_used;  /**< DOS 0x164bd0 */

/** Cached copy of object field +0x38. [inf] (DOS 0x164bd4) */
extern int g_gl_drawn_power_available;  /**< DOS 0x164bd4 */

/** Cached copy of object field +0x64. [inf] (DOS 0x164bd8) */
extern int g_gl_drawn_repair_power;  /**< DOS 0x164bd8 */

/** Game-clock deadline until which the ship power update is paused. [inf] (DOS 0x210d48) */
extern int g_power_pause_deadline;  /**< DOS 0x210d48 */

/** Non-zero while the power screen is up (checked with ui mode 9). [inf] (DOS 0x210ae4) */
extern byte g_power_screen_active;  /**< DOS 0x210ae4 */

/** Set to 1 once the first power update has run. [inf] (DOS 0x210d44) */
extern int g_power_update_started;  /**< DOS 0x210d44 */
void gl_debug_stub_a(void);
void gl_debug_stub_b(void);


extern const byte enterprise_unit_defaults[35 * 0x9c];  /**< DOS 0x162a28 */
extern const byte other_ship_unit_defaults[20 * 0x9c];  /**< DOS 0x163f7c */

/** Start and continue the sums of the power and the greatest power of some units. */
#define FIRST_POWER(unit) power = units[unit].power; maximum = units[unit].max_power
#define ADD_POWER(unit) power += units[unit].power; maximum += units[unit].max_power

/** Another ship's phasers and torpedoes in percent: their power (+0x30) against their maximum (+0x38).
 *  @note DOS VA 0x6fa2b [asm]. */
int SHIPUNIT::other_weapons_percent()
{
  EngineeringUnit *units;
  int power;
  int maximum;

  units = this->units;
  FIRST_POWER(SHIP_FORE_PHASERS);
  ADD_POWER(SHIP_AFT_PHASERS);
  ADD_POWER(SHIP_FORE_TORPEDO);
  ADD_POWER(SHIP_AFT_TORPEDO);
  RETURN_PERCENT(power, maximum);
}

/** Another ship's warp and impulse engines in percent: their power (+0x30) against their maximum (+0x38).
 *  @note DOS VA 0x6facf [asm]. */
int SHIPUNIT::other_engines_percent()
{
  EngineeringUnit *units;
  int power;
  int maximum;

  units = this->units;
  FIRST_POWER(SHIP_WARP);
  ADD_POWER(SHIP_IMPULSE);
  RETURN_PERCENT(power, maximum);
}

/** Percent of the shield units 0-7: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fb43 [asm]. */
int ship_shield_percent(SHIPUNIT *ship)
{
  EngineeringUnit *units;
  int power;
  int maximum;

  SHIP_UNITS(ship, units);
  power = units->power;
  maximum = units->max_power;
  ADD_POWER(ENT_DORSAL_AFT_SHIELD);
  ADD_POWER(ENT_VENTRAL_FORE_SHIELD);
  ADD_POWER(ENT_VENTRAL_AFT_SHIELD);
  ADD_POWER(ENT_NACELLE_PORT_SHIELD);
  ADD_POWER(ENT_NACELLE_STARBOARD_SHIELD);
  ADD_POWER(ENT_HULL_SHIELD);
  ADD_POWER(ENT_LATERAL_SHIELD);
  RETURN_PERCENT(power, maximum);
}

/** Percent of the power units 32-34: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fc4f [asm]. */
int ship_power_percent(SHIPUNIT *ship)
{
  EngineeringUnit *units;
  int power;
  int maximum;

  SHIP_UNITS(ship, units);
  FIRST_POWER(ENT_POWER_GRID);
  ADD_POWER(ENT_FUSION_REACTOR);
  ADD_POWER(ENT_WARP_CORE);
  RETURN_PERCENT(power, maximum);
}

/** Percent of the weapon units 13-18: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fce9 [asm]. */
int ship_weapons_percent(SHIPUNIT *ship)
{
  EngineeringUnit *units;
  int power;
  int maximum;

  SHIP_UNITS(ship, units);
  FIRST_POWER(ENT_DORSAL_PHASERS);
  ADD_POWER(ENT_VENTRAL_PHASERS);
  ADD_POWER(ENT_FORE_PHASERS);
  ADD_POWER(ENT_AFT_PHASERS);
  ADD_POWER(ENT_PORT_PHASERS);
  ADD_POWER(ENT_STARBOARD_PHASERS);
  RETURN_PERCENT(power, maximum);
}

/** Percent of the engine units 27-31: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fdcb [asm]. */
int ship_engines_percent(SHIPUNIT *ship)
{
  EngineeringUnit *units;
  int power;
  int maximum;

  SHIP_UNITS(ship, units);
  FIRST_POWER(ENT_PORT_WARP);
  ADD_POWER(ENT_STARBOARD_WARP);
  ADD_POWER(ENT_MAIN_IMPULSE);
  ADD_POWER(ENT_PORT_IMPULSE);
  ADD_POWER(ENT_STARBOARD_IMPULSE);
  RETURN_PERCENT(power, maximum);
}

/** The Enterprise's sensors in percent: their power (+0x30) against their maximum (+0x38); the player's ship when ship is 0.
 *  @note DOS VA 0x6fe95 [asm]. */
int ship_sensors_percent(SHIPUNIT *ship)
{
  EngineeringUnit *units;
  int power;
  int maximum;

  SHIP_UNITS(ship, units);
  FIRST_POWER(ENT_LATERAL_SENSOR);
  ADD_POWER(ENT_LONG_RANGE_SENSOR);
  ADD_POWER(ENT_HULL_LATERAL_SENSOR);
  ADD_POWER(ENT_LOWER_PLATFORM_SENSOR);
  ADD_POWER(ENT_AFT_LATERAL_SENSOR);
  RETURN_PERCENT(power, maximum);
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
  SHIP_UNITS(ship, units);
  for (i = 0; i < (int)ship->unit_count; i++) {
    power += units[i].power;
    maximum += units[i].max_power;
  }
  RETURN_PERCENT(power, maximum);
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

  SHIP_UNITS(ship, units);
  pools = &ship->power;
  for (i = 0; i < (int)ship->unit_count; i++) {
    type = units[i].type;
    if (type == UNIT_IMPULSE || type == UNIT_WARP) {
      units[i].requested_power = units[i].max_power;
    } else if (type == UNIT_FUSION_REACTOR) {
      units[i].requested_power = units[i].max_power * (pools->reactors[0].override_level / 100.0) *
                                          (units[i].stability / STABLE);
      units[i].power_limit = units[i].requested_power;
    } else if (type == UNIT_WARP_CORE) {
      units[i].requested_power = units[i].max_power * (pools->reactors[1].override_level / 100.0) *
                                          (units[i].stability / STABLE);
      units[i].power_limit = units[i].requested_power;
    }
  }
}

/** @brief Puts all the player's units back in their starting state and the alert level to 0.
 *  @note DOS VA 0x70173, 129 bytes. */
void gl_reset_all_damage(void)

{
  if (g_player_systems != 0) {
    memcpy(g_player_systems->units, enterprise_unit_defaults, g_player_systems->unit_count * sizeof(EngineeringUnit));
  }
  gl_reset_timers(g_player_systems);
  gl_init_power_block(g_player_systems,&g_player_systems->power);
  mono_print("\n\n\n\nDAMAGE RESET\n\n\n\n");
  fx_set_alert_level_quiet(0);
  g_space_redraw = 1;
  return;
}

extern int g_shield_unit_order[8];    /**< DOS 0x164bac: shield gauge i shows unit 0, 6, 1, 7, 2, 4, 5, 3 */


/** Link each engineering unit to its two gauges (0x30-byte records at 0x161364: gauge 2i+1 its power, gauge 2i its
 *  damage; gauges 0-15 show the shields in g_shield_unit_order) and fill them: power % (+0x30 / +0x38 at +4, +0x34 /
 *  +0x38 at +0) and damage (+0x64, +0x60 per 180, in percent).  Non-player ships that have a crew record (+0x4c) get
 *  no gauges.  Then rebuild the hit zones (gl_build_zone_lists) and gl_reset_timers.
 *  @note DOS VA 0x70220 [asm]. */
void SHIPUNIT::link_gauges()
{
  EngineeringUnit *units;
  Gauge *gauges;
  int power_gauge;
  int damage_gauge;
  unsigned int i;
  int unit;
  int value;

  units = this->units;
  gauges = g_unit_gauges;
  if (this->ship == 0 || this == g_player_systems) {
    for (i = 0; i < this->unit_count; i++) {
      if (i <= SIDE_VENTRAL_AFT)
        unit = g_shield_unit_order[i];
      else
        unit = i;
      damage_gauge = i * 2;
      power_gauge = i * 2 + 1;
      units[unit].power_gauge = &gauges[power_gauge];
      units[unit].damage_gauge = &gauges[damage_gauge];
      value = (float)units[unit].power / units[unit].max_power * 100.0;
      gauges[power_gauge].value = value;
      value = (float)units[unit].power_setting / units[unit].max_power * 100.0;
      gauges[power_gauge].marker = value;
      value = units[unit].damage_shown / FULL_DAMAGE * 100.0;
      gauges[damage_gauge].marker = value;
      value = units[unit].damage / FULL_DAMAGE * 100.0;
      gauges[damage_gauge].value = value;
      gauges[power_gauge].unit = &units[unit];
      gauges[damage_gauge].unit = &units[unit];
    }
  } else {
    for (i = 0; i < this->unit_count; i++) {
      units[i].power_gauge = 0;
      units[i].damage_gauge = 0;
    }
  }
  this->build_zone_lists();
  gl_reset_timers(this);
}

/** @brief Detaches the gauges from the ship's units and frees its zone lists.
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x12497c.
 *  @note DOS VA 0x70430, 227 bytes. */
void SHIPUNIT::unlink_gauges()

{
  uint i;
  Gauge *power_gauge;
  Gauge *damage_gauge;
  EngineeringUnit *units;
  
  units = this->units;
  if ((this->ship == 0) || (this == g_player_systems)) {
    for (i = 0; i < this->unit_count; i++) {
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
    this->ship = 0;
    gl_reset_timers(this);
  }
  this->free_zone_lists();
  return;
}

/** @brief Creates a ship's engineering record and its units; the player's record is kept when it exists. */
SHIPUNIT * gl_ship_create(CombatShip *ship)

{
  SHIPUNIT *self;
  EngineeringUnit *units;

  int is_new = 1;
  if ((ship == 0) || (ship->ship_class == SHIP_ENTERPRISE)) {
    if (g_player_systems != 0) {
      self = g_player_systems;
      is_new = 0;
    }
    else {
      self = (SHIPUNIT *)(mem_alloc(sizeof(SHIPUNIT),"SHIP UNIT","..\\engineer\\gl.cpp",0xef));
    }
    if (self == 0x0) {
      FATAL_ERROR("Could not create global enterprise system.", "..\\engineer\\gl.cpp", 0xf2);
    }
    self->ship_class = SHIP_ENTERPRISE;
    self->unit_count = ENT_UNIT_COUNT;
    if (is_new) {
      units = (EngineeringUnit *)mem_alloc(35 * sizeof(EngineeringUnit),"Units","..\\engineer\\gl.cpp",0xf9);
      if (units == 0x0) {
        FATAL_ERROR("Could not create system units.", "..\\engineer\\gl.cpp", 0xfa);
      }
      memcpy(units, enterprise_unit_defaults, self->unit_count * sizeof(EngineeringUnit));
      self->units = units;
    }
    strcpy(self,"Enterprise");
  }
  else {
    self = (SHIPUNIT *)(mem_alloc(sizeof(SHIPUNIT),"SHIP UNIT","..\\engineer\\gl.cpp",0x105));
    if (self == 0x0) {
      FATAL_ERROR("Could not create ship system.", "..\\engineer\\gl.cpp", 0x106);
    }
    units = (EngineeringUnit *)mem_alloc(20 * sizeof(EngineeringUnit),"GenUnits","..\\engineer\\gl.cpp",0x108);
    if (units == 0x0) {
      FATAL_ERROR("Could not create system units.", "..\\engineer\\gl.cpp", 0x109);
    }
    self->ship_class = ship->ship_class;
    self->unit_count = SHIP_UNIT_COUNT;
    self->units = units;
    memcpy(units, other_ship_unit_defaults, self->unit_count * sizeof(EngineeringUnit));
  }
  if (is_new) {
    gl_init_power_block(self,&self->power);
    self->alarm_tick = 0;
    self->report.state = 0;
    self->report.unused_zero = 0;
    self->report.reported = 0;
    self->report.unused_marker_value = 0;
    self->report.marker_exit_cursor = 0;
    self->report.marker_exit_flags = 0;
    self->report.unused_value = 0;
    self->report.damage = 0;
    self->report.damage_capacity = 0;
    self->report.power = 0;
    self->report.maximum_power = 0;
    self->report.damage_percent = 0;
    self->report.power_percent = 0;
    self->report.health = 0;
  }
  if (ship != 0) {
    ship->systems = self;
    self->ship = ship;
  }
  else {
    self->ship = 0;
  }
  self->hold_current_power();
  return self;
}

/** Scale the selected units' current and maximum power by a percentage.
 *  @note DOS VA 0x708ba. */
void SHIPUNIT::scale_power(int unit_type, int percent)
{
  EngineeringUnit *unit;
  float scale;
  unsigned i;

  scale = percent / 100.0;
  for (i = 0; i < this->unit_count; i++) {
    unit = &this->units[i];
    if (unit_type == UNIT_ANY || unit->type == unit_type) {
      unit->power = unit->power * scale;
      unit->max_power = unit->max_power * scale;
      unit->requested_power = unit->max_power;
      unit->damage = 0;
    }
  }
}

/** @brief Sets power, maximum and nominal power of all units of a type (0x100e: every type).
 *  @note DOS VA 0x7095c, 112 bytes. */
void SHIPUNIT::set_unit_power(int type,int nominal,int maximum,int power)

{
  uint i;
  EngineeringUnit *unit;
  
  for (i = 0; i < this->unit_count; i++) {
    unit = (EngineeringUnit *)this->units[i].name;
    if ((type == UNIT_ANY) || (unit->type == type)) {
      unit->power = power;
      unit->max_power = maximum;
      unit->nominal_draw = nominal;
    }
  }
  return;
}

/** @brief Sets damage and its limits for all units of a type (0x100e: every type).
 *  @note DOS VA 0x709cc, 112 bytes. */
void SHIPUNIT::set_unit_damage(int type,int limit_low,int limit_high,int damage)

{
  uint i;
  EngineeringUnit *unit;
  
  for (i = 0; i < this->unit_count; i++) {
    unit = (EngineeringUnit *)this->units[i].name;
    if ((type == UNIT_ANY) || (unit->type == type)) {
      unit->damage = damage;
      unit->damage_capacity = limit_high;
      unit->minimum_damage = limit_low;
    }
  }
  return;
}

/** @brief Frees a ship's units and the ship's engineering record. */
void SHIPUNIT::free_systems()

{
  if (this != 0x0) {
    if (this->units != 0) {
      mem_free(this->units,"..\\engineer\\gl.cpp",0x188);
    }
    this->units = 0;
    mem_free(this,"..\\engineer\\gl.cpp",0x18c);
  }
  return;
}

/** The units inside the saucer and the engineering hull, which every hull zone shares. */
#define ADD_CORE_UNITS() \
  ADD_UNIT(ENT_PORT_COMPUTER); \
  ADD_UNIT(ENT_STARBOARD_COMPUTER); \
  ADD_UNIT(ENT_POWER_GRID); \
  ADD_UNIT(ENT_FUSION_REACTOR); \
  ADD_UNIT(ENT_WARP_CORE); \
  ADD_UNIT(ENT_LIFE_SUPPORT)

/** The n-th engineering unit of the ship: a table of 0x9c-byte SHIPUNIT records. */

/** Appends one of the ship\'s units to the list being made (a unit starts with its name). */
#define ADD_UNIT(unit) list = lists_append(list,units[unit].name)

/** @brief Makes the eight lists of units that belong with this one [inf]; ships of kind 2 (or without a kind) get other sets than the rest.
 *  @relates SHIPUNIT
 *  @note DOS VA 0x70a96, 3258 bytes. */
void SHIPUNIT::build_zone_lists()
{
  EngineeringUnit *units;
  ListNode *list;

  units = this->units;
  if ((this->ship == 0) || (this->ship->ship_class == SHIP_ENTERPRISE)) {
    list = 0;
    ADD_UNIT(ENT_FORE_TRACTOR);
    ADD_UNIT(ENT_LATERAL_SENSOR);
    ADD_UNIT(ENT_DORSAL_PHASERS);
    ADD_UNIT(ENT_FORE_PHASERS);
    ADD_UNIT(ENT_FORE_TORPEDO);
    ADD_UNIT(ENT_DORSAL_FORE_SHIELD);
    ADD_CORE_UNITS();
    this->zones[SIDE_DORSAL_FORE] = list;
    list = 0;
    ADD_UNIT(ENT_LATERAL_SENSOR);
    ADD_UNIT(ENT_MAIN_IMPULSE);
    ADD_UNIT(ENT_PORT_IMPULSE);
    ADD_UNIT(ENT_STARBOARD_IMPULSE);
    ADD_UNIT(ENT_DORSAL_PHASERS);
    ADD_UNIT(ENT_AFT_PHASERS);
    ADD_UNIT(ENT_AFT_TORPEDO);
    ADD_CORE_UNITS();
    this->zones[SIDE_DORSAL_AFT] = list;
    list = 0;
    ADD_UNIT(ENT_VENTRAL_FORE_SHIELD);
    ADD_UNIT(ENT_MAIN_TRACTOR);
    ADD_UNIT(ENT_LONG_RANGE_SENSOR);
    ADD_UNIT(ENT_VENTRAL_PHASERS);
    ADD_UNIT(ENT_FORE_PHASERS);
    ADD_UNIT(ENT_FORE_TORPEDO);
    ADD_CORE_UNITS();
    this->zones[SIDE_VENTRAL_FORE] = list;
    list = 0;
    ADD_UNIT(ENT_VENTRAL_AFT_SHIELD);
    ADD_UNIT(ENT_LONG_RANGE_SENSOR);
    ADD_UNIT(ENT_AFT_TORPEDO);
    ADD_UNIT(ENT_AFT_PHASERS);
    ADD_CORE_UNITS();
    this->zones[SIDE_VENTRAL_AFT] = list;
    list = 0;
    ADD_UNIT(ENT_NACELLE_PORT_SHIELD);
    ADD_UNIT(ENT_PORT_WARP);
    ADD_UNIT(ENT_PORT_PHASERS);
    ADD_UNIT(ENT_PORT_COMPUTER);
    ADD_UNIT(ENT_ENGINEERING_COMPUTER);
    ADD_UNIT(ENT_HULL_LATERAL_SENSOR);
    this->zones[SIDE_NACELLE_PORT] = list;
    list = 0;
    ADD_UNIT(ENT_NACELLE_STARBOARD_SHIELD);
    ADD_UNIT(ENT_STARBOARD_WARP);
    ADD_UNIT(ENT_STARBOARD_PHASERS);
    ADD_UNIT(ENT_STARBOARD_COMPUTER);
    ADD_UNIT(ENT_ENGINEERING_COMPUTER);
    ADD_UNIT(ENT_HULL_LATERAL_SENSOR);
    this->zones[SIDE_NACELLE_STARBOARD] = list;
    list = 0;
    ADD_UNIT(ENT_HULL_SHIELD);
    ADD_UNIT(ENT_HULL_LATERAL_SENSOR);
    ADD_UNIT(ENT_LOWER_PLATFORM_SENSOR);
    ADD_UNIT(ENT_AFT_LATERAL_SENSOR);
    ADD_UNIT(ENT_MAIN_TRACTOR);
    ADD_UNIT(ENT_ENGINEERING_COMPUTER);
    ADD_UNIT(ENT_FUSION_REACTOR);
    ADD_UNIT(ENT_WARP_CORE);
    ADD_UNIT(ENT_LIFE_SUPPORT);
    this->zones[SIDE_ENGINEERING] = list;
    list = 0;
    ADD_UNIT(ENT_LATERAL_SHIELD);
    ADD_UNIT(ENT_LATERAL_SENSOR);
    ADD_UNIT(ENT_AFT_LATERAL_SENSOR);
    ADD_UNIT(ENT_AFT_PHASERS);
    ADD_UNIT(ENT_AFT_TORPEDO);
    ADD_UNIT(ENT_POWER_GRID);
    this->zones[SIDE_LATERAL] = list;
  }
  else {
    list = 0;
    ADD_UNIT(SHIP_FORE_PHASERS);
    ADD_UNIT(SHIP_FORE_TORPEDO);
    ADD_UNIT(SHIP_LONG_RANGE_SENSOR);
    ADD_UNIT(SHIP_LIFE_SUPPORT);
    ADD_UNIT(SHIP_COMPUTER);
    ADD_UNIT(SHIP_POWER_GRID);
    ADD_UNIT(SHIP_TRACTOR);
    this->zones[SIDE_DORSAL_FORE] = list;
    list = 0;
    ADD_UNIT(SHIP_AFT_PHASERS);
    ADD_UNIT(SHIP_AFT_TORPEDO);
    ADD_UNIT(SHIP_SHORT_RANGE_SENSOR);
    ADD_UNIT(SHIP_TRACTOR);
    ADD_UNIT(SHIP_FUSION_REACTOR);
    ADD_UNIT(SHIP_WARP_CORE);
    ADD_UNIT(SHIP_WARP);
    ADD_UNIT(SHIP_IMPULSE);
    ADD_UNIT(SHIP_LIFE_SUPPORT);
    ADD_UNIT(SHIP_COMPUTER);
    ADD_UNIT(SHIP_POWER_GRID);
    this->zones[SIDE_ENGINEERING] = list;
    list = 0;
    ADD_UNIT(SHIP_FORE_TORPEDO);
    ADD_UNIT(SHIP_LIFE_SUPPORT);
    ADD_UNIT(SHIP_COMPUTER);
    ADD_UNIT(SHIP_POWER_GRID);
    ADD_UNIT(SHIP_TRACTOR);
    ADD_UNIT(SHIP_SHORT_RANGE_SENSOR);
    this->zones[SIDE_NACELLE_STARBOARD] = list;
    list = 0;
    ADD_UNIT(SHIP_FORE_PHASERS);
    ADD_UNIT(SHIP_AFT_PHASERS);
    ADD_UNIT(SHIP_LIFE_SUPPORT);
    ADD_UNIT(SHIP_COMPUTER);
    ADD_UNIT(SHIP_POWER_GRID);
    ADD_UNIT(SHIP_TRACTOR);
    ADD_UNIT(SHIP_SHORT_RANGE_SENSOR);
    ADD_UNIT(SHIP_FUSION_REACTOR);
    ADD_UNIT(SHIP_WARP_CORE);
    ADD_UNIT(SHIP_WARP);
    ADD_UNIT(SHIP_IMPULSE);
    this->zones[SIDE_VENTRAL_FORE] = list;
    list = 0;
    ADD_UNIT(SHIP_FUSION_REACTOR);
    ADD_UNIT(SHIP_WARP);
    ADD_UNIT(SHIP_IMPULSE);
    ADD_UNIT(SHIP_LIFE_SUPPORT);
    ADD_UNIT(SHIP_COMPUTER);
    ADD_UNIT(SHIP_POWER_GRID);
    this->zones[SIDE_LATERAL] = list;
    list = 0;
    ADD_UNIT(SHIP_TRACTOR);
    ADD_UNIT(SHIP_SHORT_RANGE_SENSOR);
    ADD_UNIT(SHIP_FUSION_REACTOR);
    ADD_UNIT(SHIP_WARP_CORE);
    ADD_UNIT(SHIP_WARP);
    ADD_UNIT(SHIP_IMPULSE);
    ADD_UNIT(SHIP_LIFE_SUPPORT);
    ADD_UNIT(SHIP_COMPUTER);
    ADD_UNIT(SHIP_POWER_GRID);
    this->zones[SIDE_NACELLE_PORT] = list;
  }
}

/** Frees one list of build_zone_lists. */
#define FREE_ZONE(n) \
    if (this->zones[n] != 0x0) { \
      lists_free(this->zones[n],0); \
    } \
    this->zones[n] = 0x0

/** @brief Frees the eight zone lists of a ship.
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x125944.
 *  @note DOS VA 0x71750, 536 bytes. */
void SHIPUNIT::free_zone_lists()

{
  if ((this->ship == 0) || (this == g_player_systems)) {
    FREE_ZONE(SIDE_DORSAL_FORE);
    FREE_ZONE(SIDE_DORSAL_AFT);
    FREE_ZONE(SIDE_VENTRAL_FORE);
    FREE_ZONE(SIDE_VENTRAL_AFT);
    FREE_ZONE(SIDE_NACELLE_PORT);
    FREE_ZONE(SIDE_NACELLE_STARBOARD);
    FREE_ZONE(SIDE_ENGINEERING);
    FREE_ZONE(SIDE_LATERAL);
  }
  else {
    FREE_ZONE(SIDE_DORSAL_FORE);
    FREE_ZONE(SIDE_ENGINEERING);
    FREE_ZONE(SIDE_NACELLE_STARBOARD);
    FREE_ZONE(SIDE_VENTRAL_FORE);
    FREE_ZONE(SIDE_LATERAL);
    FREE_ZONE(SIDE_NACELLE_PORT);
  }
  return;
}

/** @brief Clears the unit timers, the gauge table and the ship's power totals; 0 is the player's ship.
 *  @relates SHIPUNIT
 *  @note Mac TrekGame.ppc: 0x125b84.
 *  @note DOS VA 0x71968, 215 bytes. */
void gl_reset_timers(SHIPUNIT *self)

{
  EngineeringUnit *unit;
  int i;
  
  DEFAULT_SHIP(self);
  if (self != 0x0) {
    for (i = 0; i < (int)self->unit_count; i++) {
      unit = &self->units[i];
      unit->next_tick = 0;
      unit->repair_tick = 0;
    }
    for (i = 0; i < GAUGE_COUNT; i++) {
      g_unit_gauges[i].unused_timer = 0;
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
  for (i = 0; i < count * (int)sizeof(PaletteRgb); i++)
    *g_pal_queue_end++ = *rgb++;
}

/** Send the queued palette changes (DOS 0x210b38: count byte, then entries) to the display (palette_write_queue)
 *  and empty the queue.
 *  @note DOS VA 0x71ac8 [asm]. */
void gl_palette_flush(void)
{
  palette_write_queue(g_pal_queue);
  g_pal_queue_end = &g_pal_queue[1];
  *g_pal_queue_count = 0;
}

/** @brief Empties the palette queue.
 *  @note DOS VA 0x71af9, 45 bytes. */
void gl_palette_queue_init(void)

{
  g_pal_queue_count = g_pal_queue;
  g_pal_queue_end = &g_pal_queue[1];
  *g_pal_queue_count = 0;
  return;
}

/** Move palette colour `from` to slot `to`, shifting the colours between by one (the panel lights' cycling),
 *  and queue the changed range for the display.
 *  @note DOS VA 0x71b26 [asm]. */
void gl_palette_rotate(int from, int to)
{
  int n;
  char r;
  char g;
  char b;

  n = (to - from) * sizeof(PaletteRgb);
  r = g_palette[from].r;
  g = g_palette[from].g;
  b = g_palette[from].b;
  if (n > 0)
    memmove(&g_palette[from], &g_palette[from + 1], n);
  else
    memmove(&g_palette[to + 1], &g_palette[to], -n);
  g_palette[to].r = r;
  g_palette[to].g = g;
  g_palette[to].b = b;
  if (to < from) {
    from ^= to;
    to ^= from;
    from ^= to;
  }
  gl_palette_queue(from, to - from + 1, (char *)(&g_palette[from]));
}

/** @brief Colours each unit's part of the ship diagram: red when damaged, green when not.
 *  @note DOS VA 0x71c37, 246 bytes. */
void gl_update_diagram_colors(Panel *page)
{
  Gauge *gauge;
  EngineeringUnit *unit;
  uint i;
  int color;

  for (i = 0; i < page->count; i++) {
    if (page->items[i].type == PANEL_GAUGE) {
      gauge = page->items[i].gauge;
      if (gauge->unit != 0 && (gauge->flags & GAUGE_SMALL_KNOB)) {
        unit = gauge->unit;
        if (unit->damage > 0) {
          color = ENG_RED;
        }
        else {
          color = ENG_GREEN;
        }
        color *= sizeof(PaletteRgb);
        g_palette[unit->index].r = (&g_palette[0].r)[color];
        g_palette[unit->index].g = (&g_palette[0].g)[color];
        g_palette[unit->index].b = (&g_palette[0].b)[color];
      }
    }
  }
  gl_palette_queue(1,PANEL_LIGHTS,(char *)&g_palette[1]);
}

/** @brief Stores a unit's palette slot in the diagram.
 *  @note DOS VA 0x71d2d, 28 bytes. */
void gl_diagram_slot_store(int *slot,EngineeringUnit *unit)

{
  *slot = unit->index;
  return;
}

/** @brief Returns a unit's palette slot in the diagram.
 *  @note DOS VA 0x71d49, 31 bytes. */
int gl_diagram_slot_get(EngineeringUnit *unit)

{
  return unit->index;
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

  if (light < 1 || light > PANEL_LIGHTS)
    return;
  i = light * sizeof(PaletteRgb);
  if (i != g_light_saved_index) {
    if (((signed char *)g_light_saved)[i] != LIGHT_OFF || ((signed char *)g_light_saved)[i + 1] != LIGHT_OFF) {
      g_light_saved[0].r = ((char *)g_palette)[i];
      g_light_saved[0].g = ((char *)g_palette)[i + 1];
      g_light_saved[0].b = ((char *)g_palette)[i + 2];
      g_light_saved_index = i;
    }
    else
      g_light_saved_index = -1;
  }
  if (on != 0) {
    if (g_light_saved_index != -1) {
      ((char *)g_palette)[i] = g_light_saved[0].r;
      ((char *)g_palette)[i + 1] = g_light_saved[0].g;
      ((char *)g_palette)[i + 2] = g_light_saved[0].b;
    }
  }
  else {
    ((char *)g_palette)[i] = LIGHT_OFF;
    ((char *)g_palette)[i + 1] = LIGHT_OFF;
    ((char *)g_palette)[i + 2] = LIGHT_OFF;
  }
  gl_palette_queue(light, 1, (char *)g_palette + i);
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
  
  DEFAULT_SHIP(self);
  units = self->units;
  for (i = 0; i < (int)self->unit_count; i++) {
    units[i].drain_rate = 0;
    units[i].drain_tick = 0;
  }
  if (self == g_player_systems) {
    reactor_a = ENT_FUSION_REACTOR;
    reactor_b = ENT_WARP_CORE;
    battery = ENT_POWER_GRID;
  }
  else {
    reactor_a = SHIP_POWER_GRID;
    reactor_b = SHIP_FUSION_REACTOR;
    battery = SHIP_WARP_CORE;
  }
  power->reactors[0].unused_mask = ALL_BITS;
  power->reactors[0].delta = FUSION_DELTA;
  power->reactors[0].step_interval = SECONDS(1);
  power->reactors[0].tick = g_game_clock;
  power->reactors[0].step_tick = g_game_clock;
  power->reactors[0].override_level = FULL_OUTPUT;
  power->reactors[0].unit = &units[reactor_a];
  power->reactors[1].unused_mask = ALL_BITS;
  power->reactors[1].delta = WARP_CORE_DELTA;
  power->reactors[1].step_interval = SECONDS(1);
  power->reactors[1].tick = g_game_clock;
  power->reactors[1].step_tick = g_game_clock;
  power->reactors[1].override_level = FULL_OUTPUT;
  power->reactors[1].unit = &units[reactor_b];
  power->reserve = STARTING_RESERVE;
  power->grid_interval = SECONDS(1);
  power->grid_tick = g_game_clock;
  power->torpedoes = STARTING_TORPEDOES;
  power->unused_counts[0] = 0;
  power->unused_counts[1] = 2;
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
    screen_select_font(FONT_SMALL);
    cpputils_fill_rect(POWER_GRAPH,0);
    screen_set_text_colors(ENG_BLUE,0);
    value = self->used;
    if (value < 0) {
      strcpy(text,"---");
    }
    else {
      crt_sprintf(text,"%d",(int)(value / 1.334));
    }
    height = 0;
    if (value > 0) {
      if (POWER_COLUMN_FULL < value) {
        value = POWER_COLUMN_FULL;
      }
      height = (int)(value / 2400.0f * 100.0);
      for (row = 0; row < height; row++) {
        if (((row & 1) != 0) && (row < 100)) {
          screen_draw_hline(COLUMN_FOOT - row,SUPPLY_COLUMN,ENG_BLUE);
        }
      }
      screen_draw_string(0xa0,COLUMN_FOOT - 10 - height,text);
    }
    else {
      screen_draw_string(0xa0,COLUMN_FOOT - 10,text);
    }
    value = self->reserve - self->used;
    if (value > STARTING_RESERVE) {
      crt_sprintf(text,"%d+",0x707);
      value = POWER_COLUMN_FULL;
    }
    else {
      if (value < 0) {
        strcpy(text,"---");
      }
      else {
        crt_sprintf(text,"%d",(int)(value / 1.334));
      }
    }
    screen_set_text_colors(ENG_RED,0);
    height = 0;
    if (value > 0) {
      height = (int)(value / 2400.0f * 100.0);
      if ((int)height > 0x61) {
        height = 100;
      }
      for (row = 0; row < height; row++) {
        if (((row & 1) != 0) && (row < 100)) {
          screen_draw_hline(COLUMN_FOOT - row,RESERVE_COLUMN,ENG_RED);
        }
      }
      screen_draw_string(0xb8,COLUMN_FOOT - 10 - height,text);
    }
    else {
      screen_draw_string(0xb8,COLUMN_FOOT - 10,text);
    }
    screen_set_text_colors(ENG_GREEN,0);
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
          screen_draw_hline(COLUMN_FOOT - row,SURPLUS_COLUMN,ENG_GREEN);
        }
      }
      screen_draw_string(0xd2,COLUMN_FOOT - 10 - height,text);
    }
    else {
      screen_draw_string(0xd2,COLUMN_FOOT - 10,text);
    }
    screen_mark_dirty(POWER_GRAPH);
    screen_restore_text_state();
    g_gl_drawn_power_used = self->used;
    g_gl_drawn_power_available = self->reserve;
    g_gl_drawn_repair_power = self->surplus;
  }
  return;
}


/** Drag an engineering gauge with the mouse while the button is held. The gauge's value follows the mouse x
 *  from its left edge (+0x10): a 0x1000 gauge (setting in tenths, 101 pixels wide) gives 0..10, others (119
 *  pixels) a percentage. Gauge kind (+0x18 & 0xf0) 0x10 sets the unit's +0x64 from its +0x70, 0x20 its power
 *  setting (+0x34) from its maximum (+0x38; with +0x18 bit 0x200 only while +0x60 is clear), keeping within
 *  the free power (reactor pool +0x20 + +4 for the main unit 0x20/0x11, else +0x38 - +0x60). Each step redraws
 *  ship power, the panel and the pool, blinks three panel lights every 0x12 ticks and updates the screen.
 *  A gauge with +0x18 bit 0x800 is fixed.
 *  @note DOS VA 0x72440 [asm]. */
void SHIPUNIT::gauge_drag(Panel *panel, Gauge *gauge)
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

  if (this == g_player_systems)
    unit_index = ENT_POWER_GRID;
  else
    unit_index = SHIP_POWER_GRID;
  next_blink = 0;
  if ((gauge->flags & GAUGE_FIXED) == 0) {
    pool = &this->power;
    unit = gauge->unit;
    if (&this->units[unit_index] == unit)
      avail = pool->reactors[1].delta + pool->reactors[0].delta;
    else
      avail = pool->reserve - pool->used;
    while (g_mouse_buttons != 0) {
      mouse_x = g_mouse_x;
      old_value = gauge->marker;
      if (mouse_x <= gauge->left) {
        value = 0;
        frac = 0;
      }
      else if (gauge->flags == GAUGE_TEN) {
        if (gauge->left + 100 <= mouse_x) {
          value = GAUGE_TENTHS;
          frac = 1.0f;
        }
        else if (gauge->left + 1 > mouse_x) {
          value = 0;
          frac = 0;
        }
        else if (gauge->left + 9 > mouse_x) {
          value = 1;
          frac = 0.1f;
        }
        else {
          mouse_x -= gauge->left;
          frac = mouse_x / 101.0;
          scaled = frac * 10.0 + 0.5;
          value = scaled;
        }
      }
      else if (gauge->left + 0x77 <= mouse_x) {
        value = 100;
        frac = 1.0f;
      }
      else {
        mouse_x -= gauge->left;
        scaled = mouse_x / 119.0 * 100.0;
        value = scaled;
        frac = value / 98.0;
      }
      if (gauge->flags & GAUGE_SETS_UNIT) {
        if ((gauge->flags & GAUGE_KNOB_SIZE) == GAUGE_SMALL_KNOB) {
          power = unit->damage_capacity * frac;
          if (power - unit->damage_shown < avail)
            avail -= power - unit->damage_shown;
          if (value > gauge->value)
            value = gauge->value;
          gauge->marker = value;
          unit->damage_shown = power;
        }
        else if ((gauge->flags & GAUGE_KNOB_SIZE) == GAUGE_LARGE_KNOB) {
          if (gauge->flags & GAUGE_TARGET) {
            if (unit->damage == 0) {
              gauge->marker = value;
              power = unit->max_power * frac;
              unit->power_setting = power;
            }
          }
          else {
            power = unit->max_power * frac;
            if (power - unit->power < avail)
              avail -= power - unit->power;
            gauge->marker = value;
            unit->power_setting = power;
          }
        }
      }
      if (gauge->flags == GAUGE_TEN) {
        if (value <= 0)
          gauge->marker = 0;
        else if (value >= GAUGE_TENTHS)
          gauge->marker = GAUGE_TENTHS;
        else
          gauge->marker = value;
        unit->power_setting = value;
      }
      this->update_power();
      gl_draw_changed_gauges(panel);
      gl_draw_power_columns(pool);
      if (next_blink < g_game_clock) {
        gl_palette_rotate(LIGHTS_FORWARD_A);
        gl_palette_rotate(LIGHTS_BACKWARD);
        gl_palette_rotate(LIGHTS_FORWARD_B);
        next_blink = g_game_clock + SECOND_PART(16);
        gl_palette_flush();
      }
      mech_draw_unit_info(unit, 0);
      screen_update_frame();
      audio_update();
    }
    gauge->drawn_marker = gauge->marker;
    gauge->drawn_value = gauge->value;
  }
}


/** Scratch state for updating ship power and the life-support alarm. */
struct ShipPowerFrame {
  int report_clock_delta;
  unsigned int paused_unit_kind;
  unsigned long *pause_flash_flag;  /**< Saved flag address from the DOS flash branch. */
  ShipReport *totals;
  int *reactor;
  EngineeringUnit *unit;
  unsigned int index;
  int pause_clock_delta;
};

/** Update engineering power totals, ship status, and life-support warnings.
 *  @note DOS VA 0x727c6, 1580 bytes. */
void SHIPUNIT::update_power()
{
  ShipReport *totals;
  ShipPower *reactor;
  EngineeringUnit *unit;
  unsigned int index;

  totals = 0;
  reactor = 0;
  unit = 0;
  if (CLOCK_DISTANCE(g_power_pause_deadline) > SECONDS(15)) {
    g_power_pause_deadline = g_game_clock;
  }
  reactor = &this->power;
  totals = &this->report;
  if (g_power_screen_active && g_ui_mode == SCREEN_ENGINEERING) {
    cpputils_fill_rect(PAUSE_BOX, 0);
    screen_draw_hline(0xe6, 0x94, 0xed, ENG_RED);
    screen_draw_hline(0xf4, 0x94, 0xed, ENG_RED);
    screen_draw_vline(0x94, 0xe6, 0xf4, ENG_RED);
    screen_draw_vline(0xed, 0xe6, 0xf4, ENG_RED);
    if (g_power_pause_deadline < g_game_clock) {
      g_power_update_started == 0 ? (g_power_update_started = 1) : (g_power_update_started = 0);
      g_power_pause_deadline = g_game_clock + SECOND_PART(4);
    }
    screen_save_text_state();
    screen_select_font(FONT_SMALL);
    screen_set_text_colors(COLOR_WHITE_LAST, 0);
    if (g_power_update_started != 0) {
      screen_draw_string(0xa5, 0xe9, "Time Paused");
    }
    screen_mark_dirty(PAUSE_BOX);
    reactor->used = 0;
    for (index = 0; index < this->unit_count; index++) {
      unit = this->units + index;
      switch (unit->type) {
        case UNIT_TORPEDO:
        case UNIT_FUSION_REACTOR:
        case UNIT_WARP_CORE:
        case UNIT_POWER_GRID:
          continue;
        default:
          reactor->used += unit->power_setting - unit->power;
          break;
      }
    }
    gl_draw_power_columns(reactor);
    return;
  }

  this->reactor_tick();
  this->power.surplus = 0;
  this->power.used = 0;
  if (this->alarm_tick < g_game_clock) {
    if (this != g_player_systems || g_engineering_env->delegate_on) {
      if (this->ship != 0) {
        this->update_condition();
      }
      else {
        this->status_report(0);
      }
    }
    else if (this == g_player_systems) {
      this->status_report(0);
    }
    this->alarm_tick = g_game_clock + SECONDS(5);
  }
  else {
    if ((this->alarm_tick - g_game_clock > 0 ? this->alarm_tick - g_game_clock : -(this->alarm_tick - g_game_clock)) > SECONDS(15)) {
      this->alarm_tick = g_game_clock;
    }
  }
  totals->damage_capacity = 0;
  totals->damage = 0;
  totals->maximum_power = 0;
  totals->power = 0;
  for (index = 0; index < this->unit_count; index++) {
    unit = this->units + index;
    switch (unit->type) {
    case UNIT_TORPEDO:
      totals->damage_capacity += unit->damage_capacity;
      totals->damage += unit->damage;
      totals->maximum_power += unit->max_power;
      totals->power += unit->power;
      this->unit_power_tick(unit);
      this->unit_damage_tick(unit);
      break;
    case UNIT_FUSION_REACTOR:
    case UNIT_WARP_CORE:
      totals->damage_capacity += unit->damage_capacity;
      totals->damage += unit->damage;
      this->update_reactor(unit);
      this->unit_damage_tick(unit);
      break;
    case UNIT_POWER_GRID:
      totals->damage_capacity += unit->damage_capacity;
      totals->damage += unit->damage;
      totals->maximum_power += unit->max_power;
      totals->power += unit->power;
      this->unit_damage_tick(unit);
      break;
    default:
      totals->damage_capacity += unit->damage_capacity;
      totals->damage += unit->damage;
      totals->maximum_power += unit->max_power;
      totals->power += unit->power;
      this->unit_power_step(unit);
      this->unit_damage_tick(unit);
      break;
    }
  }
  if (this == g_player_systems) {
    unit = &this->units[ENT_LIFE_SUPPORT];
    int life_support_percent = (int)((double)unit->power / unit->max_power * 100.0);
    if (life_support_percent <= g_life_support_last) {
      g_life_support_last = life_support_percent;
      if (life_support_percent > 48 && life_support_percent < 52) {
        sound_cue_play(CUE_SOUND_BREACH, 0);
        sound_cue_queue(CUE_LIFE_SUPPORT_50, 0);
      }
      else if (life_support_percent > 23 && life_support_percent < 27) {
        sound_cue_play(CUE_SOUND_BREACH, 0);
        sound_cue_queue(CUE_LIFE_SUPPORT_25, 0);
      }
      else if (life_support_percent > 0 && life_support_percent < 3) {
        sound_cue_play(CUE_SOUND_BREACH, 0);
        sound_cue_queue(CUE_LIFE_SUPPORT_FAILING, 0);
      }
      if (unit->power <= 0) {
        if (g_life_support_timer == 0) {
          g_life_support_timer = g_game_clock + SECONDS(20);
          sound_cue_play(CUE_SOUND_BREACH, 0);
          sound_cue_queue(CUE_LIFE_SUPPORT_DOWN, 0);
        }
        else {
          sound_cue_play(CUE_SOUND_BREACH, 0);
          if (g_game_clock > g_life_support_timer) {
            g_space_mode = SCREEN_WITH_ARG(SCREEN_ENDING, 1);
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
  Gauge *gauge;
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

#define REACTOR_PRIMARY_TICK_MIN 145.0f
#define REACTOR_PRIMARY_TICK_SCALE 291.3
#define REACTOR_PRIMARY_CONDITION_SCALE 100.0
#define REACTOR_PRIMARY_LOAD_THRESHOLD 0.95
#define REACTOR_PRIMARY_LOAD_OFFSET (-0.95)
#define REACTOR_PRIMARY_LOAD_SCALE 8.0
#define REACTOR_PRIMARY_DELTA_SCALE 25.0
#define REACTOR_PRIMARY_RECOVERY_THRESHOLD 2.0f
#define REACTOR_PRIMARY_EFFICIENCY_SCALE 100.0
#define REACTOR_SECONDARY_TICK_MIN 145.0f
#define REACTOR_SECONDARY_TICK_SCALE 291.3
#define REACTOR_SECONDARY_CONDITION_SCALE 100.0
#define REACTOR_SECONDARY_LOAD_THRESHOLD 0.95
#define REACTOR_SECONDARY_LOAD_OFFSET (-0.95)
#define REACTOR_SECONDARY_LOAD_SCALE 16.0
#define REACTOR_SECONDARY_DELTA_SCALE 100.0
#define REACTOR_SECONDARY_WEAR_BASE 100.0
#define REACTOR_SECONDARY_WEAR_SCALE 10.0
#define REACTOR_SECONDARY_RECOVERY_THRESHOLD 2.0f
#define REACTOR_SECONDARY_EFFICIENCY_SCALE 100.0
#define REACTOR_GAUGE_SCALE 100.0

/** Update the reactor feeds, reserve, and damage from elapsed game ticks.
 *  @note DOS VA 0x72df2, 1470 bytes. */
void SHIPUNIT::reactor_tick()
{
  ReactorTickFrame frame;

  frame.wear = 0;
  frame.enterprise = 0;
  if (this == g_player_systems) {
    frame.reserve_index = ENT_POWER_GRID;
    frame.primary_index = ENT_WARP_CORE;
    frame.secondary_index = ENT_FUSION_REACTOR;
    frame.enterprise = 1;
  }
  else {
    frame.reserve_index = SHIP_POWER_GRID;
    frame.primary_index = SHIP_WARP_CORE;
    frame.secondary_index = SHIP_FUSION_REACTOR;
  }
  frame.state = &this->power;
  /* Integrate the primary feed and adjust its condition under load. */
  frame.tick_delta = g_game_clock - frame.state->reactors[0].tick;
  frame.elapsed = frame.tick_delta;
  if (frame.elapsed > REACTOR_PRIMARY_TICK_MIN) {
    frame.elapsed = frame.elapsed / REACTOR_PRIMARY_TICK_SCALE;
    if (1.0 < frame.elapsed) {
      frame.elapsed = 1.0f;
    }
    frame.state->reactors[0].tick = g_game_clock;
    frame.system = this->units + frame.primary_index;
    frame.load = frame.system->power / (float)frame.system->max_power;
    frame.condition = frame.system->stability / REACTOR_PRIMARY_CONDITION_SCALE;
    if (frame.load >= REACTOR_PRIMARY_LOAD_THRESHOLD) {
      frame.load = (frame.load + REACTOR_PRIMARY_LOAD_OFFSET) * REACTOR_PRIMARY_LOAD_SCALE + 1.0;
    }
    frame.state->reactors[0].delta = (int)(frame.load * REACTOR_PRIMARY_DELTA_SCALE * frame.condition * frame.elapsed);
    if (frame.load > frame.condition) {
      if (frame.state->reactors[0].step_tick < g_game_clock) {
        if (frame.state->reactors[0].override_level == FULL_OUTPUT) {
          frame.state->reactors[0].override_level = FULL_OUTPUT - 1;
          frame.state->reactors[0].step_tick = g_game_clock + SECONDS(5);
        }
        else {
          frame.wear = 1;
          --frame.system->stability;
          if (frame.system->stability < 0) {
            frame.system->stability = 0;
          }
          frame.state->reactors[0].step_tick = g_game_clock + SECONDS(5) - (100 - frame.system->stability) * 4 /* sooner the worse it is */;
        }
      }
    }
    else if (frame.load * REACTOR_PRIMARY_RECOVERY_THRESHOLD < frame.condition && frame.state->reserve > RECOVERY_RESERVE) {
      if (frame.state->reactors[0].step_tick < g_game_clock) {
        ++frame.system->stability;
        if (frame.system->stability > OVERLOAD_STABILITY) {
          frame.system->stability = OVERLOAD_STABILITY;
        }
        frame.state->reactors[0].step_tick = g_game_clock + SECONDS(15);
      }
    }
    frame.efficiency = (int)(frame.load * frame.condition * REACTOR_PRIMARY_EFFICIENCY_SCALE);
    if (frame.wear) {
      if (this == g_player_systems) {
        if (frame.system->stability <= WARN_STABILITY || frame.efficiency < WARN_EFFICIENCY) {
          reactor_warning(0, frame.efficiency, frame.system->stability);
        }
      }
    }
  }
  else {
    frame.state->reactors[0].delta = 0;
  }
  /* The secondary feed uses its own scaling and wear curve. */
  frame.tick_delta = g_game_clock - frame.state->reactors[1].tick;
  frame.elapsed = frame.tick_delta;
  if (frame.elapsed > REACTOR_SECONDARY_TICK_MIN) {
    frame.elapsed = frame.elapsed / REACTOR_SECONDARY_TICK_SCALE;
    if (1.0 < frame.elapsed) {
      frame.elapsed = 1.0f;
    }
    frame.state->reactors[1].tick = g_game_clock;
    frame.system = this->units + frame.secondary_index;
    frame.load = frame.system->power / (float)frame.system->max_power;
    frame.condition = frame.system->stability / REACTOR_SECONDARY_CONDITION_SCALE;
    if (frame.load >= REACTOR_SECONDARY_LOAD_THRESHOLD) {
      frame.load = (frame.load + REACTOR_SECONDARY_LOAD_OFFSET) * REACTOR_SECONDARY_LOAD_SCALE + 1.0;
    }
    frame.state->reactors[1].delta = (int)(frame.load * REACTOR_SECONDARY_DELTA_SCALE * frame.condition * frame.elapsed);
    if (frame.load > frame.condition) {
      if (frame.state->reactors[1].step_tick < g_game_clock) {
        if (frame.state->reactors[1].override_level == FULL_OUTPUT) {
          frame.state->reactors[1].override_level = FULL_OUTPUT - 1;
          frame.state->reactors[1].step_tick = g_game_clock + SECONDS(5);
        }
        else {
          frame.wear = 1;
          --frame.system->stability;
          if (frame.system->stability < 0) {
            frame.system->stability = 0;
          }
          frame.tick_delta = (int)((REACTOR_SECONDARY_WEAR_BASE - frame.system->stability) * REACTOR_SECONDARY_WEAR_SCALE);
          frame.state->reactors[1].step_tick = g_game_clock + SECONDS(5) - frame.tick_delta;
        }
      }
    }
    else if (frame.load * REACTOR_SECONDARY_RECOVERY_THRESHOLD < frame.condition && frame.state->reserve > RECOVERY_RESERVE) {
      if (frame.state->reactors[1].step_tick < g_game_clock) {
        ++frame.system->stability;
        if (frame.system->stability > OVERLOAD_STABILITY) {
          frame.system->stability = OVERLOAD_STABILITY;
        }
        frame.state->reactors[1].step_tick = g_game_clock + SECONDS(15);
      }
    }
    frame.efficiency = (int)(frame.load * frame.condition * REACTOR_SECONDARY_EFFICIENCY_SCALE);
    if (frame.wear) {
      if (frame.system->stability <= WARN_STABILITY || frame.efficiency < WARN_EFFICIENCY) {
        if (this == g_player_systems) {
          reactor_warning(1, frame.efficiency, frame.system->stability);
        }
      }
    }
  }
  else {
    frame.state->reactors[1].delta = 0;
  }
  /* Blend the two feeds and cap the reserve by the damage-adjusted capacity. */
  frame.system = this->units + frame.reserve_index;
  frame.damage = frame.system->damage;
  frame.damage_capacity = frame.system->damage_capacity;
  if (frame.system->damage) {
    frame.reserve_capacity = (frame.damage_capacity - frame.damage) / frame.damage_capacity * frame.system->max_power;
  }
  else {
    frame.reserve_capacity = frame.system->max_power;
  }
  frame.state->reserve += (frame.state->reactors[1].delta + frame.state->reactors[0].delta) >> 1;
  frame.state->reserve = MIN(frame.state->reserve, frame.reserve_capacity);
  frame.state->reserve = MAX(frame.state->reserve, 0);
  if (frame.system->damage && frame.system->damage_shown) {
    if (g_game_clock > frame.state->grid_tick) {
      if (frame.state->reactors[1].delta + frame.state->reactors[0].delta > 0 || frame.state->reserve) {
        --frame.system->damage;
        --frame.system->damage_shown;
      }
      frame.state->grid_tick = g_game_clock + SECONDS(1);
    }
  }
  frame.system->power = frame.state->reserve;
  if (frame.system->power_gauge) {
    frame.gauge = frame.system->power_gauge;
    frame.gauge->value = (int)(frame.system->power / (float)frame.system->max_power * REACTOR_GAUGE_SCALE);
    if (frame.gauge->value > NEARLY_FULL) {
      frame.gauge->value = 100;
    }
  }
}

/** @brief Redraws the gauges of a page whose values have changed.
 *  @note DOS VA 0x733b0, 162 bytes. */
void gl_draw_changed_gauges(Panel *page)

{
  uint i;
  Gauge *gauge;
  
  for (i = 0; i < page->count; i++) {
    if (page->items[i].type == PANEL_GAUGE) {
      gauge = page->items[i].gauge;
      if (((gauge->drawn_marker != gauge->marker) || (gauge->drawn_value != gauge->value)) || ((gauge->flags & GAUGE_TARGET) != 0)) {
        gauge->draw();
      }
      gauge->drawn_marker = gauge->marker;
      gauge->drawn_value = gauge->value;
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
void SHIPUNIT::unit_damage_tick(EngineeringUnit *unit)
{
  Gauge *gauge;
  Gauge *power_gauge;
  ShipPower *pools;
  int step;
  char player;

  player = 0;
  pools = &this->power;
  gauge = unit->damage_gauge;
  power_gauge = unit->power_gauge;
  if (this == g_player_systems)
    player = 1;
  if (this != g_player_systems || (char)g_engineering_env->delegate_on != (char)0)
  if (unit->repair_target != unit->damage) {
    unit->damage_shown > unit->repair_target ? unit->damage_shown-- :
      unit->damage_shown < unit->repair_target ? unit->damage_shown++ : unit->damage_shown;
    unit->damage_shown = MAX(unit->damage_shown, 0);
    unit->damage_shown = MIN(unit->damage_shown, unit->damage_capacity);
  }
  if (unit->damage_shown > unit->damage)
    unit->damage_shown = unit->damage;
  if (unit->damage > unit->damage_capacity)
    unit->damage = unit->damage_capacity;
  if (player) {
    if ((char)g_engineering_env->delegate_on != (char)0) {
      unit->damage_shown = unit->damage;
      if (gauge != 0) {
        gauge->value = (float)unit->damage / unit->damage_capacity * 100.0;
        gauge->marker = (float)unit->damage_shown / unit->damage_capacity * 100.0;
      }
    }
  } else {
    unit->damage_shown = unit->damage;
  }
  if (unit->damage_shown > 0) {
    if (g_game_clock > unit->repair_tick &&
        (pools->reserve > 0 || pools->reactors[0].delta > 0 || pools->reactors[1].delta > 0)) {
      step = (g_game_clock - unit->repair_tick) / CLOCK_RATE_F + 0.5;
      ++step;
      step = MIN(step, MOST_POWER_STEP);
      unit->damage_shown -= step;
      unit->damage -= step;
      unit->damage_shown = MAX(unit->damage_shown, 0);
      unit->damage = MAX(unit->damage, 0);
      if (pools->reserve != 0)
        pools->reserve -= step;
      else if (pools->reactors[0].delta != 0)
        pools->reactors[0].delta -= step;
      else if (pools->reactors[1].delta != 0)
        pools->reactors[1].delta -= step;
      pools->reserve = MAX(pools->reserve, 0);
      pools->reactors[0].delta = MAX(pools->reactors[0].delta, 0);
      pools->reactors[1].delta = MAX(pools->reactors[1].delta, 0);
      if (unit->damage == 0 && power_gauge != 0)
        power_gauge->marker = (float)unit->power_setting / unit->max_power * 100.0;
      unit->repair_tick = g_game_clock + SECONDS(1);
    }
  }
  if (gauge != 0) {
    gauge->value = (float)unit->damage / unit->damage_capacity * 100.0;
    gauge->marker = (float)unit->damage_shown / unit->damage_capacity * 100.0;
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
void SHIPUNIT::unit_power_tick(EngineeringUnit *unit)
{
  Gauge *gauge;
  ShipPower *pool;

  pool = &this->power;
  gauge = unit->power_gauge;
  if (unit->damage > 0) {
    if (gauge != 0) {
      gauge->marker = 0;
      gauge->value = 0;
    }
    return;
  }
  if (this != g_player_systems || (char)g_engineering_env->delegate_on != (char)0) {
    if (g_game_clock > unit->next_tick) {
      if (unit->requested_power != unit->power) {
        if (unit->power_limit != 0)
          unit->requested_power = MIN(unit->requested_power, unit->power_limit);
        unit->power_setting > unit->requested_power ? unit->power_setting-- : unit->power_setting < unit->requested_power ? unit->power_setting++ : unit->power_setting;
        unit->power_setting = MAX(unit->power_setting, 0);
        unit->power_setting = MIN(unit->power_setting, unit->max_power);
      }
    }
  }
  if (unit->power_setting > unit->power) {
    if (pool->torpedoes > 0) {
      if (g_game_clock > unit->next_tick) {
        if (pool->reserve >= BLEED_STEP) {
          pool->torpedoes--;
          pool->reserve -= BLEED_STEP;
          unit->power++;
          unit->next_tick = g_game_clock + unit->charge_interval;
        }
        else if (pool->reactors[0].delta >= BLEED_STEP) {
          pool->torpedoes--;
          pool->reactors[0].delta -= BLEED_STEP;
          unit->power++;
          unit->next_tick = g_game_clock + unit->charge_interval;
        }
        else if (pool->reactors[1].delta >= BLEED_STEP) {
          pool->torpedoes--;
          pool->reactors[1].delta -= BLEED_STEP;
          unit->power++;
          unit->next_tick = g_game_clock + unit->charge_interval;
        }
      }
    }
  }
  else if (unit->power_setting < unit->power) {
    if (g_game_clock > unit->next_tick) {
      pool->torpedoes++;
      pool->reserve += TORPEDO_POWER;
      unit->power--;
      unit->next_tick = g_game_clock + (unit->charge_interval >> 1);
    }
  }
  if (gauge != 0) {
    gauge->value = (float)unit->power / unit->max_power * 10.0;
    if ((char)g_engineering_env->delegate_on != (char)0)
      gauge->marker = (float)unit->power_setting / unit->max_power * 10.0;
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
void SHIPUNIT::unit_power_step(EngineeringUnit *unit)
{
  Gauge *gauge;
  ShipPower *pools;
  int step;
  char player;

  player = 0;
  pools = &this->power;
  gauge = unit->power_gauge;
  if (this == g_player_systems)
    player = 1;
  if (unit->damage > 0) {
    if (gauge != 0) {
      gauge->marker = 0;
      gauge->value = 0;
    }
    return;
  }
  if (!player)
    unit->power_setting = unit->max_power;
  if (unit->drain_rate != 0 && (g_ui_mode == SCREEN_TACTICAL || g_ui_mode == SCREEN_ENGINEERING)) {
    float drain = (g_game_clock - unit->drain_tick) / CLOCK_RATE;

    drain = MIN(drain, 1.0);
    drain = unit->drain_rate * drain;
    if (drain >= 1.0) {
      if (pools->reserve >= drain) {
        pools->reserve -= (int)drain;
      } else {
        unit->power -= (int)drain;
        unit->power = MAX(unit->power, 0);
      }
      unit->drain_tick = g_game_clock;
    }
  }
  if (this != g_player_systems || (char)g_engineering_env->delegate_on != (char)0)
  if (g_game_clock > unit->next_tick) {
    if (unit->requested_power != unit->power) {
      if (unit->power_limit != 0)
        unit->requested_power = MIN(unit->requested_power, unit->power_limit);
      unit->power_setting > unit->requested_power ? unit->power_setting-- :
        unit->power_setting < unit->requested_power ? unit->power_setting++ : unit->power_setting;
      unit->power_setting = MAX(unit->power_setting, 0);
      unit->power_setting = MIN(unit->power_setting, unit->max_power);
    }
    if (unit->power_gauge != 0)
      units_update_request_gauge(unit, unit->power_gauge);
  }
  if (unit->power_setting > unit->power) {
    if (pools->reserve > 0)
    if (g_game_clock > unit->next_tick) {
      step = (g_game_clock - unit->next_tick) / (float)unit->charge_interval + 0.5;
      ++step;
      step = MIN(step, MOST_POWER_STEP);
      unit->power += step;
      pools->reserve -= step;
      unit->next_tick = g_game_clock + unit->charge_interval;
    }
  } else if (unit->power_setting < unit->power) {
    if (g_game_clock > unit->next_tick) {
      if (pools->battery_unit != 0) {
        EngineeringUnit *donor = pools->battery_unit;
        if (donor->damage != 0 && donor->damage_shown != 0) {
          donor->damage--;
          donor->damage_shown--;
          pools->grid_tick = g_game_clock + SECONDS(1);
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

/* ---- the globals that this module owns ---- */
const byte enterprise_unit_defaults[35 * 0x9c] = {68, 111, 114, 115, 97, 108, 32, 102, 111, 114, 101, 32, 115, 104, 105, 101, 108, 100,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 1, 0, 0, 0, 88, 2, 0, 0, 88, 2, 0, 0, 32, 3,
    0, 0, 20, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 30, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 80, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 86, 101, 110, 116, 114, 97, 108, 32, 102, 111, 114, 101, 32, 115, 104, 105, 101,
    108, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 3, 0, 0, 0, 88, 2, 0, 0, 88, 2, 0, 0,
    32, 3, 0, 0, 40, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 24, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 80, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 78, 97, 99, 101, 108, 108, 101, 32, 112, 111, 114, 116, 32, 115, 104, 105,
    101, 108, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 6, 0, 0, 0, 200, 0, 0, 0, 200, 0,
    0, 0, 144, 1, 0, 0, 20, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 24, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 40, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 76, 97, 116, 101, 114, 97, 108, 32, 115, 104, 105, 101, 108, 100, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 8, 0, 0, 0, 100, 0, 0, 0, 100, 0, 0, 0,
    200, 0, 0, 0, 10, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 24, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 78, 97, 99, 101, 108, 108, 101, 32, 115, 116, 97, 114, 98, 111, 97, 114, 100,
    32, 115, 104, 105, 101, 108, 100, 0, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 5, 0, 0, 0, 200, 0, 0, 0, 200,
    0, 0, 0, 144, 1, 0, 0, 20, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 24, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 40, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 69, 110, 103, 105, 110, 101, 101, 114, 105, 110, 103, 32, 104, 117,
    108, 108, 32, 115, 104, 105, 101, 108, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 7, 0, 0, 0, 200,
    0, 0, 0, 200, 0, 0, 0, 144, 1, 0, 0, 20, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 24, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 68, 111, 114, 115, 97, 108, 32, 97, 102, 116, 32,
    115, 104, 105, 101, 108, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 2, 0, 0, 0,
    200, 0, 0, 0, 200, 0, 0, 0, 144, 1, 0, 0, 20, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 24, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 86, 101, 110, 116, 114, 97, 108, 32, 97, 102,
    116, 32, 115, 104, 105, 101, 108, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 4, 0,
    0, 0, 50, 0, 0, 0, 50, 0, 0, 0, 200, 0, 0, 0, 10, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 24, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 76, 97, 116, 101, 114, 97, 108, 32, 115,
    101, 110, 115, 111, 114, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 0, 1, 0, 0,
    0, 100, 0, 0, 0, 100, 0, 0, 0, 200, 0, 0, 0, 20, 0, 0, 0, 18, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 24, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 76, 111, 110, 103, 32, 114, 97, 110, 103,
    101, 32, 115, 101, 110, 115, 111, 114, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 0, 2,
    0, 0, 0, 44, 1, 0, 0, 44, 1, 0, 0, 244, 1, 0, 0, 50, 0, 0, 0, 9, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 60, 0, 0, 0, 24, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 69, 46, 32, 104, 117, 108, 108, 32, 108,
    97, 116, 101, 114, 97, 108, 32, 115, 101, 110, 115, 111, 114, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 255, 255, 255, 255, 0, 0, 0,
    0, 3, 0, 0, 0, 50, 0, 0, 0, 50, 0, 0, 0, 100, 0, 0, 0, 10, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0,
    50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 24, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 76, 111, 119, 101, 114, 32, 112,
    108, 97, 116, 102, 111, 114, 109, 32, 115, 101, 110, 115, 111, 114, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 255, 255, 255, 255,
    0, 0, 0, 0, 4, 0, 0, 0, 50, 0, 0, 0, 50, 0, 0, 0, 100, 0, 0, 0, 10, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20,
    0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 24, 0, 0, 0, 255, 255, 255, 255, 40,
    0, 0, 0, 20, 0, 0, 0, 10, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 65, 102, 116, 32, 108,
    97, 116, 101, 114, 97, 108, 32, 115, 101, 110, 115, 111, 114, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 255, 255, 255,
    255, 0, 0, 0, 0, 5, 0, 0, 0, 50, 0, 0, 0, 50, 0, 0, 0, 100, 0, 0, 0, 10, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 24, 0, 0, 0, 255, 255, 255, 255,
    40, 0, 0, 0, 20, 0, 0, 0, 10, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 68, 111, 114, 115,
    97, 108, 32, 112, 104, 97, 115, 101, 114, 32, 97, 114, 114, 97, 121, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 255, 255,
    255, 255, 0, 0, 0, 0, 2, 0, 0, 0, 30, 0, 0, 0, 30, 0, 0, 0, 90, 0, 0, 0, 12, 0, 0, 0, 72, 0, 0, 0, 18, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 48, 0, 0, 0, 255, 255, 255,
    255, 0, 0, 0, 0, 90, 0, 0, 0, 54, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 86, 101, 110,
    116, 114, 97, 108, 32, 112, 104, 97, 115, 101, 114, 32, 97, 114, 114, 97, 121, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 255,
    255, 255, 255, 0, 0, 0, 0, 3, 0, 0, 0, 30, 0, 0, 0, 30, 0, 0, 0, 90, 0, 0, 0, 12, 0, 0, 0, 72, 0, 0, 0, 18, 0, 0, 0, 75, 0, 0, 0,
    20, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 48, 0, 0, 0, 255,
    255, 255, 255, 255, 255, 255, 255, 90, 0, 0, 0, 54, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 70, 111, 114, 101, 32, 112, 104, 97, 115, 101, 114, 32, 97, 114, 114, 97, 121, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0,
    0, 0, 255, 255, 255, 255, 0, 0, 0, 0, 4, 0, 0, 0, 65, 0, 0, 0, 65, 0, 0, 0, 125, 0, 0, 0, 13, 0, 0, 0, 18, 0, 0, 0, 25, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 48, 0, 0, 0,
    255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    65, 102, 116, 32, 112, 104, 97, 115, 101, 114, 32, 97, 114, 114, 97, 121, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0,
    0, 255, 255, 255, 255, 0, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 30, 0, 0, 0, 50, 0, 0, 0, 7, 0, 0, 0, 72, 0, 0, 0, 13, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 48, 0, 0, 0, 255,
    255, 255, 255, 40, 0, 0, 0, 50, 0, 0, 0, 30, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 80,
    111, 114, 116, 32, 112, 104, 97, 115, 101, 114, 32, 97, 114, 114, 97, 121, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0,
    255, 255, 255, 255, 0, 0, 0, 0, 6, 0, 0, 0, 30, 0, 0, 0, 30, 0, 0, 0, 50, 0, 0, 0, 7, 0, 0, 0, 108, 0, 0, 0, 13, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 48, 0, 0, 0, 255,
    255, 255, 255, 40, 0, 0, 0, 50, 0, 0, 0, 30, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 83,
    116, 97, 114, 98, 111, 97, 114, 100, 32, 112, 104, 97, 115, 101, 114, 32, 97, 114, 114, 97, 121, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0,
    0, 0, 255, 255, 255, 255, 0, 0, 0, 0, 5, 0, 0, 0, 30, 0, 0, 0, 30, 0, 0, 0, 50, 0, 0, 0, 7, 0, 0, 0, 108, 0, 0, 0, 13, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 48, 0, 0, 0,
    255, 255, 255, 255, 255, 255, 255, 255, 50, 0, 0, 0, 30, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 70, 111, 114, 101, 32, 116, 111, 114, 112, 101, 100, 111, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0,
    0, 255, 255, 255, 255, 1, 0, 0, 0, 7, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 10, 0, 0, 0, 2, 0, 0, 0, 70, 2, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 48, 0, 0, 0, 255,
    255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 65,
    102, 116, 32, 116, 111, 114, 112, 101, 100, 111, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 255,
    255, 255, 255, 1, 0, 0, 0, 8, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 10, 0, 0, 0, 2, 0, 0, 0, 70, 2, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 48, 0, 0, 0, 255, 255, 255,
    255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 77, 97, 105, 110,
    32, 116, 114, 97, 99, 116, 111, 114, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9, 0, 0, 0, 255, 255, 255, 255, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 232, 3, 0, 0, 100, 0, 0, 0, 18, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0,
    0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 120, 0, 0, 0, 180, 0, 0, 0, 255, 255, 255, 255, 40, 0,
    0, 0, 200, 0, 0, 0, 120, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 70, 111, 114, 101, 32,
    116, 114, 97, 99, 116, 111, 114, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9, 0, 0, 0, 255, 255, 255, 255, 0, 0,
    0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 244, 1, 0, 0, 100, 0, 0, 0, 18, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0,
    50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 120, 0, 0, 0, 180, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 76, 105, 102, 101, 32, 115, 117,
    112, 112, 111, 114, 116, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 255, 255, 255, 255, 2, 0, 0, 0, 3,
    0, 0, 0, 250, 0, 0, 0, 250, 0, 0, 0, 250, 0, 0, 0, 100, 0, 0, 0, 145, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 200,
    0, 0, 0, 120, 0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 69, 110, 103, 105, 110, 101,
    101, 114, 105, 110, 103, 32, 99, 111, 109, 112, 117, 116, 101, 114, 32, 99, 111, 114, 101, 0, 0, 0, 0, 0, 0, 0, 11, 0, 0, 0, 255,
    255, 255, 255, 2, 0, 0, 0, 4, 0, 0, 0, 100, 0, 0, 0, 100, 0, 0, 0, 100, 0, 0, 0, 50, 0, 0, 0, 145, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 180, 0, 0, 0, 255,
    255, 255, 255, 40, 0, 0, 0, 100, 0, 0, 0, 60, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 80,
    111, 114, 116, 32, 99, 111, 109, 112, 117, 116, 101, 114, 32, 99, 111, 114, 101, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 11, 0, 0,
    0, 255, 255, 255, 255, 1, 0, 0, 0, 5, 0, 0, 0, 100, 0, 0, 0, 100, 0, 0, 0, 100, 0, 0, 0, 50, 0, 0, 0, 145, 0, 0, 0, 30, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 180, 0, 0,
    0, 255, 255, 255, 255, 40, 0, 0, 0, 100, 0, 0, 0, 60, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 83, 116, 97, 114, 98, 111, 97, 114, 100, 32, 99, 111, 109, 112, 117, 116, 101, 114, 32, 99, 111, 114, 101, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 11, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 6, 0, 0, 0, 100, 0, 0, 0, 100, 0, 0, 0, 100, 0, 0, 0, 50, 0, 0, 0, 145, 0, 0, 0,
    30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0,
    0, 180, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 100, 0, 0, 0, 60, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 80, 111, 114, 116, 32, 119, 97, 114, 112, 32, 101, 110, 103, 105, 110, 101, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 4, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 6, 0, 0, 0, 232, 3, 0, 0, 232, 3, 0, 0, 232, 3, 0, 0, 244, 1, 0, 0, 18, 0, 0,
    0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 60, 0,
    0, 0, 180, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 120, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 83, 116, 97, 114, 98, 111, 97, 114, 100, 32, 119, 97, 114, 112, 32, 101, 110, 103, 105, 110, 101, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 7, 0, 0, 0, 232, 3, 0, 0, 232, 3, 0, 0, 232, 3, 0, 0, 244, 1, 0, 0,
    18, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0,
    0, 15, 0, 0, 0, 180, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 120, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 77, 97, 105, 110, 32, 105, 109, 112, 117, 108, 115, 101, 32, 101, 110, 103, 105, 110, 101, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 255, 255, 255, 255, 2, 0, 0, 0, 1, 0, 0, 0, 253, 2, 0, 0, 253, 2, 0, 0, 253, 2, 0, 0, 20, 0,
    0, 0, 18, 0, 0, 0, 14, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    0, 0, 0, 15, 0, 0, 0, 180, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 40, 0, 0, 0, 24, 0, 0, 0, 60, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 80, 111, 114, 116, 32, 105, 109, 112, 117, 108, 115, 101, 32, 101, 110, 103, 105, 110, 101, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 2, 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255, 0, 0,
    0, 20, 0, 0, 0, 72, 0, 0, 0, 14, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 180, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 40, 0, 0, 0, 24, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 83, 116, 97, 114, 98, 111, 97, 114, 100, 32, 105, 109, 112, 117, 108, 115, 101, 32,
    101, 110, 103, 105, 110, 101, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 3, 0, 0, 0, 255, 0, 0, 0, 255, 0,
    0, 0, 255, 0, 0, 0, 20, 0, 0, 0, 72, 0, 0, 0, 14, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 180, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 40, 0, 0, 0, 24, 0, 0, 0, 40, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 69, 112, 115, 32, 112, 111, 119, 101, 114, 32, 103, 114, 105, 100, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 13, 0, 0, 0, 255, 255, 255, 255, 2, 0, 0, 0, 8, 0, 0, 0, 89, 6, 0, 0, 0, 0, 0, 0,
    89, 6, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 180, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 80, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 70, 117, 115, 105, 111, 110, 32, 114, 101, 97, 99, 116, 111, 114, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 255, 255, 255, 255, 2, 0, 0, 0, 4, 0, 0, 0, 20, 0, 0, 0, 20, 0, 0, 0, 25, 0,
    0, 0, 0, 0, 0, 0, 145, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 180, 0, 0, 0, 255, 255, 255, 255, 95, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 77, 97, 116, 116, 101, 114, 47, 97, 110, 116, 105, 109, 97, 116, 116, 101, 114, 32,
    114, 101, 97, 99, 116, 111, 114, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 255, 255, 255, 255, 2, 0, 0, 0, 9, 0, 0, 0, 60, 0, 0, 0, 60, 0, 0,
    0, 100, 0, 0, 0, 0, 0, 0, 0, 108, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 180, 0, 0, 0, 255, 255, 255, 255, 95, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20};
const byte other_ship_unit_defaults[20 * 0x9c] = {70, 111, 114, 101, 32, 115, 104, 105, 101, 108, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 1, 0, 0, 0, 32, 3, 0, 0, 0, 0, 0, 0, 32, 3, 0, 0, 20, 0,
    0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    0, 0, 0, 15, 0, 0, 0, 24, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 80, 111, 114, 116, 32, 115, 104, 105, 101, 108, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 5, 0, 0, 0, 144, 1, 0, 0, 0, 0, 0, 0, 144, 1, 0, 0, 20, 0, 0, 0, 72,
    0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0,
    15, 0, 0, 0, 24, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 68, 111, 114, 115, 97, 108, 32, 115, 104, 105, 101, 108, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 7, 0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 3, 0, 0, 0, 32, 3, 0, 0, 0, 0, 0, 0, 32, 3, 0, 0, 40, 0, 0, 0, 72, 0, 0, 0,
    30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0,
    0, 24, 0, 0, 0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 65, 102, 116, 32, 115, 104, 105, 101, 108, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7,
    0, 0, 0, 255, 255, 255, 255, 1, 0, 0, 0, 2, 0, 0, 0, 144, 1, 0, 0, 0, 0, 0, 0, 144, 1, 0, 0, 20, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 24, 0, 0,
    0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    83, 116, 97, 114, 98, 111, 97, 114, 100, 32, 115, 104, 105, 101, 108, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0,
    0, 255, 255, 255, 255, 1, 0, 0, 0, 6, 0, 0, 0, 144, 1, 0, 0, 0, 0, 0, 0, 144, 1, 0, 0, 20, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 24, 0, 0, 0,
    255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    86, 101, 110, 116, 114, 97, 108, 32, 115, 104, 105, 101, 108, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0,
    255, 255, 255, 255, 1, 0, 0, 0, 4, 0, 0, 0, 200, 0, 0, 0, 0, 0, 0, 0, 200, 0, 0, 0, 10, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 24, 0, 0, 0, 255,
    255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 83,
    104, 111, 114, 116, 32, 114, 97, 110, 103, 101, 32, 115, 101, 110, 115, 111, 114, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0,
    0, 255, 255, 255, 255, 0, 0, 0, 0, 1, 0, 0, 0, 200, 0, 0, 0, 0, 0, 0, 0, 200, 0, 0, 0, 20, 0, 0, 0, 108, 0, 0, 0, 30, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 180, 0, 0, 0,
    255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    76, 111, 110, 103, 32, 114, 97, 110, 103, 101, 32, 115, 101, 110, 115, 111, 114, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0,
    0, 0, 255, 255, 255, 255, 0, 0, 0, 0, 2, 0, 0, 0, 244, 1, 0, 0, 0, 0, 0, 0, 244, 1, 0, 0, 50, 0, 0, 0, 108, 0, 0, 0, 30, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 60, 0, 0, 0, 180, 0, 0,
    0, 255, 255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    70, 111, 114, 119, 97, 114, 100, 32, 112, 104, 97, 115, 101, 114, 32, 97, 114, 114, 97, 121, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 0, 2, 0, 0, 0, 90, 0, 0, 0, 0, 0, 0, 0, 90, 0, 0, 0, 12, 0, 0, 0, 9, 0, 0, 0, 18, 0, 0, 0, 5,
    0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 48, 0, 0, 0,
    255, 255, 255, 255, 0, 0, 0, 0, 90, 0, 0, 0, 54, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    97, 102, 116, 32, 112, 104, 97, 115, 101, 114, 32, 97, 114, 114, 97, 121, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0,
    0, 255, 255, 255, 255, 0, 0, 0, 0, 3, 0, 0, 0, 90, 0, 0, 0, 0, 0, 0, 0, 90, 0, 0, 0, 12, 0, 0, 0, 72, 0, 0, 0, 18, 0, 0, 0, 5, 0, 0,
    0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 48, 0, 0, 0, 255,
    255, 255, 255, 255, 255, 255, 255, 90, 0, 0, 0, 54, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 70, 111, 114, 101, 32, 116, 111, 114, 112, 101, 100, 111, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0,
    255, 255, 255, 255, 1, 0, 0, 0, 7, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 2, 0, 0, 0, 70, 2, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 48, 0, 0, 0, 255,
    255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 65,
    102, 116, 32, 116, 111, 114, 112, 101, 100, 111, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 255,
    255, 255, 255, 1, 0, 0, 0, 8, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 2, 0, 0, 0, 70, 2, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 180, 0, 0, 0, 255, 255,
    255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 77, 97, 105,
    110, 32, 116, 114, 97, 99, 116, 111, 114, 32, 97, 114, 114, 97, 121, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9, 0, 0, 0, 255, 255,
    255, 255, 0, 0, 0, 0, 1, 0, 0, 0, 232, 3, 0, 0, 0, 0, 0, 0, 232, 3, 0, 0, 100, 0, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 120, 0, 0, 0, 180, 0, 0, 0, 255, 255,
    255, 255, 40, 0, 0, 0, 200, 0, 0, 0, 120, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 76, 105,
    102, 101, 32, 115, 117, 112, 112, 111, 114, 116, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 255, 255,
    255, 255, 2, 0, 0, 0, 3, 0, 0, 0, 250, 0, 0, 0, 0, 0, 0, 0, 250, 0, 0, 0, 100, 0, 0, 0, 145, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 255, 255, 255,
    255, 40, 0, 0, 0, 200, 0, 0, 0, 120, 0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 67,
    111, 109, 112, 117, 116, 101, 114, 32, 99, 111, 114, 101, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 11, 0, 0, 0, 255,
    255, 255, 255, 2, 0, 0, 0, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 100, 0, 0, 0, 50, 0, 0, 0, 145, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 180, 0, 0, 0, 255,
    255, 255, 255, 40, 0, 0, 0, 100, 0, 0, 0, 60, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 87,
    97, 114, 112, 32, 101, 110, 103, 105, 110, 101, 115, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 255,
    255, 255, 255, 1, 0, 0, 0, 6, 0, 0, 0, 232, 3, 0, 0, 0, 0, 0, 0, 232, 3, 0, 0, 244, 1, 0, 0, 72, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 10, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 60, 0, 0, 0, 180, 0, 0, 0, 255,
    255, 255, 255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 120, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 73,
    109, 112, 117, 108, 115, 101, 32, 101, 110, 103, 105, 110, 101, 115, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0,
    255, 255, 255, 255, 2, 0, 0, 0, 1, 0, 0, 0, 253, 2, 0, 0, 0, 0, 0, 0, 253, 2, 0, 0, 20, 0, 0, 0, 72, 0, 0, 0, 14, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 180, 0, 0, 0, 255,
    255, 255, 255, 40, 0, 0, 0, 40, 0, 0, 0, 24, 0, 0, 0, 60, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 66,
    97, 116, 116, 101, 114, 105, 101, 115, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 13, 0, 0, 0, 255, 255,
    255, 255, 2, 0, 0, 0, 8, 0, 0, 0, 89, 6, 0, 0, 0, 0, 0, 0, 89, 6, 0, 0, 0, 0, 0, 0, 108, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 180, 0, 0, 0, 255, 255, 255,
    255, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 70, 117, 115,
    105, 111, 110, 32, 114, 101, 97, 99, 116, 111, 114, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 255, 255, 255,
    255, 2, 0, 0, 0, 9, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0, 0, 108, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 180, 0, 0, 0, 255, 255, 255, 255,
    90, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 77, 97, 116, 116, 101,
    114, 47, 65, 110, 116, 105, 109, 97, 116, 116, 101, 114, 32, 114, 101, 97, 99, 116, 111, 114, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 255,
    255, 255, 255, 2, 0, 0, 0, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 108, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 20, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 15, 0, 0, 0, 180, 0, 0, 0, 255, 255,
    255, 255, 90, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20};
int g_shield_unit_order[8] = {0, 6, 1, 7, 2, 4, 5, 3};
int g_light_saved_index = -1;
int g_gl_drawn_power_used = -1;
int g_gl_drawn_power_available = -1;
int g_gl_drawn_repair_power = -1;
int g_life_support_last = 100;
PaletteRgbS g_light_saved[1];
char g_pal_queue[512];
char *g_pal_queue_count;
char *g_pal_queue_end;
int g_life_support_timer;
int g_power_update_started;
int g_power_pause_deadline;
