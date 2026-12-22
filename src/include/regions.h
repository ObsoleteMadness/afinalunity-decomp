/** @file regions.h
 *  @brief The walk regions of a screen: polygons a crew member may walk in, and the edges that join them. */
#ifndef TREK_REGIONS_H
#define TREK_REGIONS_H
#include "types.h"

/** The walk regions of a screen (WorldObj::screenData). */
#pragma pack(1)
struct RegionPoint { short x, y, reserved_04; };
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
#pragma pack()

#endif
