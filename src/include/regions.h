/** @file regions.h
 *  @brief The walk regions of a screen: polygons a crew member may walk in, and the edges that join them. */
#ifndef TREK_REGIONS_H
#define TREK_REGIONS_H
#include "types.h"

/** The walk regions of a screen (WorldObj::screenData). */
#pragma pack(1)
struct RegionPoint { short x, y, depth; };   /* depth: the size of a person who stands there, 0x100 = 1 */
struct RegionShape {
    byte initial_flags;            /**< +0x00 the region flags on the first visit: 1 open, 0 closed, 4 on one region of each screen */
    char visited;                  /**< +0x01 depth of the path search that is in it, 0 for none (awaycurs_search_regions) */
    byte _pad02;                   /* 0 in every file */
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
    byte entrance;                 /**< its number: the same as its index */
    byte reserved_01;              /**< 1 in every entry but one */
    struct { short x, y; } places[4];
};
/** The entrances of a screen. */
struct ScreenEntrances {
    byte picture_name_length;      /**< +0x00 always 13 */
    char picture_file[13];         /**< +0x01 sb<world><screen>.scr, the screen's picture */
    byte regions_name_length;      /**< +0x0e always 13 */
    char regions_file[13];         /**< +0x0f st<world><screen>.scr, the walk regions (ScreenRegions) */
    byte count;                    /**< +0x1c */
    EntrancePlaces entrances[1];
};
/** The table sl<world>.scr of the entrances of a world's screens; its offsets are made pointers. */
struct WorldEntrances {
    short count;
    struct { int screen; ScreenEntrances *entrances; } screens[1];
};
#pragma pack()

#include <stdio.h>

/* functions of regions */
void regions_count_replay_pages(void);
void regions_disable(int id);
void regions_enable(int id);
int regions_find_index(int id);
signed char *regions_flag_ptr(int id);
void regions_load_screen(int world, int screen);
int saveio_screen_regions(FILE *f, int size);
#endif
