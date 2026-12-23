/** @file globe.h  The rotating picture of a planet (astro/fractal.cpp). */
#ifndef TREK_GLOBE_H
#define TREK_GLOBE_H

/** A planet's surface map and the tables that wrap it round a globe (g_globe_gen_params, DOS 0x21035c). */
struct PlanetGlobe {   /* 0x30c bytes */
    PlanetGlobe();                 /**< DOS 0x588b0: no planet chosen */
    signed char stale;             /**< +0x00 another planet was chosen: generate it before drawing [inf] */
    char unused_01;
    char tables_built;             /**< +0x02 texture_rows and surface_rows are filled */
    char reserved_03;
    short kind;                    /**< +0x04 the planet's coordinates; the seed is made of these three */
    short system;                  /**< +0x06 */
    short picture;                 /**< +0x08 */
    short width, height;           /**< +0x0a of the map: 256 x 168 */
    short depth;                   /**< +0x0e 3 */
    int seed;                      /**< +0x10 its high byte is the planet class */
    char *pixels;                  /**< +0x14 the map after a 4-byte size, then at +0xa804 the picture of the globe */
    short reserved_18;
    short rotation;                /**< +0x1a */
    short surface_rows[60];        /**< +0x1c the map row for each row of the upper half */
    short *texture_rows[60];       /**< +0x94 for each of them the map column of its 120 pixels, -1 off the globe */
    unsigned char palette[128][3]; /**< +0x184 red, green, blue */
    char *height_map;              /**< +0x304 */
    char *work_map;                /**< +0x308 */
};
typedef char check_sizeof_PlanetGlobe[sizeof(PlanetGlobe) == 0x30c ? 1 : -1];

#endif
