/** @file regions.h
 *  @brief The walk regions of a screen: polygons a crew member may walk in, and the edges that join them. */
#ifndef TREK_REGIONS_H
#define TREK_REGIONS_H
#include "types.h"

/** The walk regions of a screen (WorldObj::screenData). */
#pragma pack(1)
struct RegionPoint { short x, y, depth; };   /* depth: the size of a person who stands there, 0x100 = 1 */
struct RegionShape {
    byte reserved_00;
    char visited;                  /**< +0x01 depth of the path search that is in it, 0 for none (awaycurs_search_regions) */
    byte reserved_02;
    signed char count;             /**< +0x03 */
    RegionPoint points[1];         /**< +0x04 */
};
struct ScreenRegion {
    int id;
    RegionShape *shape;
};
struct ScreenRegions {
    short count;
    ScreenRegion regions[1];       /**< +0x02 */
};

/** Where the four people of the away team stand when they come in by one entrance. */
struct EntrancePlaces {
    short reserved_00;
    struct { short x, y; } places[4];
};
/** The entrances of a screen. */
struct ScreenEntrances {
    byte reserved_00[0x1c];
    byte count;                    /**< +0x1c */
    EntrancePlaces entrances[1];
};
/** The table sl<world>.scr of the entrances of a world's screens; its offsets are made pointers. */
struct WorldEntrances {
    short count;
    struct { int screen; ScreenEntrances *entrances; } screens[1];
};
#pragma pack()

#endif
