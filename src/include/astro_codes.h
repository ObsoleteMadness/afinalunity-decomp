/** @file astro_codes.h
 *  @brief Named values of the star map: kinds of place, body states, system flags, angles, distances and speeds. */
#ifndef TREK_ASTRO_CODES_H
#define TREK_ASTRO_CODES_H

/* The kind byte of a place (AstroObjectKind) is a group bit with a number in it; 0xff is open space. */
#define KIND_NONE 0xff
#define KIND_GROUP 0xf0                 /**< masks the group: 0x20 systems, 0x40 bodies, 0x80 stations, 0x90 a ship */
#define KIND_GROUP_BODY 0x40
#define KIND_STATION_BITS 0x90          /**< of these a station has 0x80 only, the Enterprise both */
#define KIND_IS_SYSTEM(kind) ((unsigned char)(kind) != KIND_NONE && ((bool)((kind) & 0x20)))
#define KIND_IS_BODY(kind) ((unsigned char)(kind) != KIND_NONE && ((bool)((kind) & KIND_GROUP_BODY)))
#define KIND_IS_STATION(kind) ((unsigned char)(kind) != KIND_NONE && (char)((kind) & KIND_STATION_BITS) == (char)0x80)
#define KIND_IS_ENTERPRISE(kind) ((unsigned char)(kind) != KIND_NONE && (char)((kind) & KIND_STATION_BITS) == (char)0x90)
/** What astro_place_kind returns for a body in a planet's place. */
#define ASTRO_KIND_ORBITING_BODY 0x47

/** Bits of a word of g_body_states, one word per system, planet, moon, station and body. */
enum BodyState {
    BODY_KNOWN = 1,                     /**< it is on the map */
    BODY_LISTED = 2,                    /**< [inf] only the click-box filter looks at it */
    BODY_SCANNED = 4,                   /**< its star has been scanned */
    BODY_EXPLORED = 8,                  /**< its planets are known */
    BODY_STORY_TOLD = 0x10,             /**< the story has given its planet a name and a text (astro_mark_body) */
    BODY_VISITED = BODY_SCANNED | BODY_EXPLORED
};

/** Bits of AstroSystem::flags. */
enum SystemFlag {
    SYSTEM_WHITE_DWARF = 1, SYSTEM_BINARY = 2, SYSTEM_HAS_STATION = 4, SYSTEM_HAS_STARBASE = 8, SYSTEM_INHABITED = 0x10
};

/** Bits of AstroPlanet::flags; a moon keeps the last in AstroMoon::moon_flags.  The system view calls the place that
 *  PLANET_BEFORE_BELT adds "Asteroid belt"; 30% of the systems have one. [asm] */
enum PlanetFlag { PLANET_BEFORE_BELT = 1, PLANET_RINGED = 2 /* 40% [inf] */, PLANET_INHABITED = 0x10 };
enum { MOON_KNOWN = 2 };                /* AstroMoon::flags: passed on as the course's "known" [inf] */

/** Bits of a click box's filter. */
enum BoxFilter { BOX_INHABITED = 1, BOX_LISTED = 2, BOX_STARBASE = 4 };

#define ALL_ALLEGIANCES 0x1f            /**< a bit per Allegiance */
#define NOWHERE 0xffff                  /**< an index of a location that is not that specific */

#define DEGREES 360                     /**< in a full turn */
/* The 3D code's angles: 0x4000 to the turn. */
#define TURN_BITS 14
#include "angles.h"

#define CELL_LIGHT_YEARS 20             /**< the side of a sector */
#define GALAXY_CELLS 0xa0                /**< the side of the galaxy map: 8 sectors of 20 */
#define SECTOR_COUNT 512                /**< 8 x 8 x 8 */
#define START_SECTOR 0x124
#define START_CELL 90                   /**< the Enterprise starts at 90, 90, 90 */

/* Warp factors are kept times 100, impulse speed in tenths of full impulse. */
#define WARP(factor) ((factor) * 100)
#define MAX_WARP 990                    /**< the speed buttons stop at 9.9; as a course's warp: as fast as possible */
#define MAX_CRUISE_WARP 940             /**< the engines give no more than 9.4 */
#define FULL_IMPULSE 10
#define SPEED_DELAY_SLOW 100            /**< clock units between two steps of a speed button that is held down */
#define SPEED_DELAY_FAST 24
#endif
