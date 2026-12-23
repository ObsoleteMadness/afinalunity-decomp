/** @file units.h
 *  @brief Functions of engineer/units.cpp. */
#ifndef TREK_UNITS_H
#define TREK_UNITS_H
#include "types.h"

/** EngineeringUnit::type. */
enum UnitType {
    UNIT_PHASER = 1, UNIT_TORPEDO = 2, UNIT_IMPULSE = 3, UNIT_WARP = 4, UNIT_FUSION_REACTOR = 5, UNIT_WARP_CORE = 6,
    UNIT_SHIELD = 7, UNIT_SENSOR = 8, UNIT_TRACTOR = 9, UNIT_LIFE_SUPPORT = 10, UNIT_COMPUTER = 11, UNIT_TYPE_12 = 12,
    UNIT_POWER_GRID = 13,
    UNIT_ANY = 0x100e              /**< every type, for the functions that change all units of a type */
};

/** The Enterprise's engineering units, in the order of SHIPUNIT::units (names from the unit table, tools/re/ship_units.py). */
enum EnterpriseUnit {
    ENT_DORSAL_FORE_SHIELD = 0, ENT_VENTRAL_FORE_SHIELD, ENT_NACELLE_PORT_SHIELD, ENT_LATERAL_SHIELD,
    ENT_NACELLE_STARBOARD_SHIELD, ENT_HULL_SHIELD, ENT_DORSAL_AFT_SHIELD, ENT_VENTRAL_AFT_SHIELD, ENT_LATERAL_SENSOR,
    ENT_LONG_RANGE_SENSOR, ENT_HULL_LATERAL_SENSOR, ENT_LOWER_PLATFORM_SENSOR, ENT_AFT_LATERAL_SENSOR,
    ENT_DORSAL_PHASERS, ENT_VENTRAL_PHASERS, ENT_FORE_PHASERS, ENT_AFT_PHASERS, ENT_PORT_PHASERS,
    ENT_STARBOARD_PHASERS, ENT_FORE_TORPEDO, ENT_AFT_TORPEDO, ENT_MAIN_TRACTOR, ENT_FORE_TRACTOR, ENT_LIFE_SUPPORT,
    ENT_ENGINEERING_COMPUTER, ENT_PORT_COMPUTER, ENT_STARBOARD_COMPUTER, ENT_PORT_WARP, ENT_STARBOARD_WARP,
    ENT_MAIN_IMPULSE, ENT_PORT_IMPULSE, ENT_STARBOARD_IMPULSE, ENT_POWER_GRID, ENT_FUSION_REACTOR, ENT_WARP_CORE,
    ENT_UNIT_COUNT
};

/** The engineering units of every other ship. */
enum OtherShipUnit {
    SHIP_FORE_SHIELD = 0, SHIP_PORT_SHIELD, SHIP_DORSAL_SHIELD, SHIP_AFT_SHIELD, SHIP_STARBOARD_SHIELD,
    SHIP_VENTRAL_SHIELD, SHIP_SHORT_RANGE_SENSOR, SHIP_LONG_RANGE_SENSOR, SHIP_FORE_PHASERS, SHIP_AFT_PHASERS,
    SHIP_FORE_TORPEDO, SHIP_AFT_TORPEDO, SHIP_TRACTOR, SHIP_LIFE_SUPPORT, SHIP_COMPUTER, SHIP_WARP, SHIP_IMPULSE,
    SHIP_POWER_GRID, SHIP_FUSION_REACTOR, SHIP_WARP_CORE, SHIP_UNIT_COUNT
};

/** units_control_audio's mode; a playing slot remembers it as its state. */
enum UnitAudioMode {
    UNIT_AUDIO_AMBIENT = 0,        /**< change the ambient track */
    UNIT_AUDIO_SAMPLE = 1,         /**< play a loaded sample */
    UNIT_AUDIO_STREAM = 2,         /**< play a file once */
    UNIT_AUDIO_STOP_ALL = 3,
    UNIT_AUDIO_STREAM_KEPT = 4,    /**< as 2, but the sample is not freed when it is stopped */
    UNIT_AUDIO_STREAM_LOOP = 5,
    UNIT_AUDIO_STOP_ONE = 6
};

/** AudioCueDef::speaker_id: one speaker says one thing at a time.  0..6 are the crew by object id. */
enum { SPEAKER_COMPUTER = 7, SPEAKER_SOUND = 8 };

struct EngineeringUnit;
struct Gauge;
struct ListNode;

void reactor_warning(int side, int countdown, unsigned int stage);
void sound_cue_play(int cue, unsigned char flags);
char *units_control_audio(char *resource, int mode, int speaker, unsigned char priority, unsigned long volume);
ListNode *units_filter_by_zone(ListNode *units,int zone);
EngineeringUnit *units_pick_random_target(ListNode *self);
void units_update_power_gauge(EngineeringUnit *unit, Gauge *gauge);
void units_update_request_gauge(EngineeringUnit *unit, Gauge *gauge);

#endif
