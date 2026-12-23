/** @file globe.h  The rotating picture of a planet (astro/fractal.cpp). */
#ifndef TREK_GLOBE_H
#define TREK_GLOBE_H

/** A planet's surface map and the tables that wrap it round a globe (g_globe_gen_params, DOS 0x21035c). */
struct PlanetGlobe {   /* 0x30c bytes */
    PlanetGlobe();                 /**< DOS 0x588b0: no planet chosen */
    signed char stale;             /**< +0x00 another planet was chosen: generate it before drawing [inf] */
    byte outdated;                 /**< +0x01 generate the map before the next drawing */
    char tables_built;             /**< +0x02 texture_rows and surface_rows are filled */
    char _pad03;
    short kind;                    /**< +0x04 the planet's coordinates; the seed is made of these three */
    short system;                  /**< +0x06 */
    short picture;                 /**< +0x08 */
    short width, height;           /**< +0x0a of the map: 256 x 168 */
    short depth;                   /**< +0x0e 3 */
    int seed;                      /**< +0x10 its high byte is the planet class */
    unsigned char *pixels;                  /**< +0x14 the map after a 4-byte size, then at +0xa804 the picture of the globe */
    short untouched_after_pixels;   /**< +0x18 */
    short rotation;                /**< +0x1a */
    short surface_rows[60];        /**< +0x1c the map row for each row of the upper half */
    short *texture_rows[60];       /**< +0x94 for each of them the map column of its 120 pixels, -1 off the globe */
    unsigned char palette[128][3]; /**< +0x184 red, green, blue */
    unsigned char *height_map;              /**< +0x304 */
    unsigned char *work_map;                /**< +0x308 */
    void set_picture(int value);   /**< DOS 0x50a7c: Sets the short field at offset +0x08 (e.g. planet index). */
    void set_system(int value);   /**< DOS 0x50a98: Sets the short field at offset +0x06 (e.g. system index). */
    void set_kind(int value);   /**< DOS 0x50ab4: Sets the signed short field at offset +0x04 from a signed char argument (e.g. sector... */
    void plasma();   /**< DOS 0x588fb:  */
    void generate(char show);   /**< DOS 0x58a35:  */
    void set_color(short index, short red, short green, short blue);   /**< DOS 0x58d9e:  */
    void build_palette(short detail);   /**< DOS 0x58de8:  */
    void shade_terrain();   /**< DOS 0x59224:  */
    void halve_heights();   /**< DOS 0x59642:  */
    void crater(short x, short y, short radius, short depth);   /**< DOS 0x596aa:  */
    void mound(short x, short y, short radius, short height);   /**< DOS 0x59767:  */
    void erode_walk(short start_x, short start_y, short unused, short steps);   /**< DOS 0x59880:  */
    void draw_craters();   /**< DOS 0x5999a:  */
    void blur_rows(unsigned char *dst);   /**< DOS 0x59d67:  */
    void smooth(unsigned char *dst);   /**< DOS 0x59eb5:  */
    void streak(unsigned char *dst);   /**< DOS 0x59fcb:  */
    void soft_bands();   /**< DOS 0x5a182:  */
    void banded();   /**< DOS 0x5a2ff:  */
    void eroded_bands();   /**< DOS 0x5a569:  */
    void draw_clouds();   /**< DOS 0x5a6e9:  */
    void build_globe_tables();   /**< DOS 0x5a9ea:  */
    void render(char background);   /**< DOS 0x5abf4:  */
    void spin();   /**< DOS 0x5af40:  */
    void alloc_surface();   /**< DOS 0x5af61:  */
    void free_buffer();   /**< DOS 0x5afc1: Frees the generator's work buffer. */
    unsigned char *image_pixels();   /**< DOS 0x5affe: Returns the finished picture inside the work buffer (+0xa804). */
    void advance_rotation(short amount);   /**< DOS 0x5b022: Adds an amount to the globe's rotation. */
    void remap_surface();   /**< DOS 0x5b03d:  */
    unsigned char *get_palette();   /**< DOS 0x50a58: Returns pointer to the embedded sub-struct at offset +0x184. */
};
typedef char check_sizeof_PlanetGlobe[DOS_SIZE(PlanetGlobe, 0x30c) ? 1 : -1];

#endif
