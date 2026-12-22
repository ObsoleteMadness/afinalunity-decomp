/** @file fractal.cpp */

#define NOPROTO_fractal_no_fade
#define NOPROTO_fractal_generate_planet
#define NOPROTO_fractal_render_globe
#define NOPROTO_fractal_euler_matrix

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** Height at or below which the terrain shading band is forced to flat (50): the water/lowland level. [inf] Was Ghidra DAT_0015c4f0 (DOS 0x15c4f0). */
#define g_terrain_flat_height (DAT_0015c4f0)
undefined1 fractal_no_fade(void);

int crt_rand(...);
int crt_srand(...);
int crt_atan(...);
void fractal_generate_planet(int planet, char show);
void fractal_render_globe(int planet, char background);
void fractal_euler_matrix(short yaw, short pitch, short roll, float *m);

extern short g_fractal_width;           /**< DOS 0x210804 */
extern short g_fractal_height;          /**< DOS 0x210806 */
extern float g_fractal_scale;           /**< DOS 0x15a4cc */
extern char *g_fractal_map;             /**< DOS 0x210808: the map being drawn */

extern int g_fractal_roughness;      /**< DOS 0x2107fc */
extern int g_fractal_level;          /**< DOS 0x210800: 18 */
extern int g_fractal_random_range;   /**< DOS 0x15a4c8: 256 */

/** A random height for the plasma fractal at the current level. */
#define FRACTAL_RANDOM() (rand() / g_fractal_random_range * (g_fractal_random_range - 1) >> (g_fractal_level - 11))

/** Start a plasma-fractal height map: roughness from the planet's scale (x8), random corner heights (the right column
 *  repeats the left so the map wraps), then midpoint displacement over the whole map (encountr_fractal_subdivide).
 *  @note DOS VA 0x588fb [asm]. */
void fractal_plasma(int planet)
{
  g_fractal_roughness = g_fractal_scale * 8.0f;
  g_fractal_level = 0x12;
  *g_fractal_map = FRACTAL_RANDOM() + 1;
  g_fractal_map[(*(short *)(planet + 0xa) << 8) - 0x100] = FRACTAL_RANDOM() + 1;
  g_fractal_map[*(short *)(planet + 0xa) - 1] = *g_fractal_map;
  g_fractal_map[(*(short *)(planet + 0xa) << 8) + *(short *)(planet + 0xa) - 0x101] =
      g_fractal_map[(*(short *)(planet + 0xa) << 8) - 0x100];
  awayteam_pump(1);
  encountr_fractal_subdivide(0, 0, *(short *)(planet + 0xa) - 1, *(short *)(planet + 0xa) - 1);
  awayteam_pump(1);
}


/** A planet class (0x14 bytes, table at 0x15b0f0, indexed by seed >> 8). */
struct PlanetClass {
  short detail;            /**< palette: below 8000 a preset (g_planet_palettes), 8000 the hue ramp, else random */
  char unknown2;
  char kind;               /**< +3: 's', 'm', 'b', 'a', 'y', 'c' or 'n': which generator draws the surface */
  double scale;            /**< +4: height scale (x 3.5) */
  unsigned short hue_from; /**< +0xc: palette ramp start hue (0..240, 40 a sextant) */
  unsigned char sat_from;  /**< +0xe: start saturation */
  unsigned char val_from;  /**< +0xf: start brightness */
  unsigned short hue_to;   /**< +0x10: ramp end hue */
  unsigned char sat_to;    /**< +0x12 */
  unsigned char val_to;    /**< +0x13 */
};

extern unsigned char *g_planet_palettes[];   /**< DOS 0x15b0d0: preset 128-colour RGB palettes by class detail < 8000 */

extern PlanetClass g_planet_classes[];   /**< DOS 0x15b0f0 */
extern unsigned char g_game_palette[768];   /**< DOS 0x20f6e8: the screen palette */

/** Generate a planet's surface image (256 x 168, 3 bytes a pixel): the seed (+0x10) comes from the planet's
 *  coordinates (+4, +6, +8), its high byte picks the planet class, whose kind selects the generators drawing the
 *  height map (+0x304, in the buffer at +0x14) and, unless the kind is 'n', a work map (+0x308, freed after).  The
 *  palette (+0x184, 128 RGB) is brought to 6 bits, then either given to fractal_remap_surface (show) or loaded to the DAC.
 *  @note DOS VA 0x58a35 [asm]; astro and astromap call it for the planet at 0x21035c. */
void fractal_generate_planet(int planet, char show)
{
  int i;
  unsigned char *palette;
  PlanetClass *cls;
  int class_index;

  *(short *)(planet + 0xa) = 0x100;
  *(short *)(planet + 0xc) = 0xa8;
  *(short *)(planet + 0xe) = 3;
  g_fractal_width = *(short *)(planet + 0xa);
  g_fractal_height = *(short *)(planet + 0xc);
  *(int *)(planet + 0x10) = *(short *)(planet + 8) + (*(short *)(planet + 6) << 8) + (*(short *)(planet + 4) << 12);
  class_index = *(int *)(planet + 0x10) >> 8;
  cls = (PlanetClass *)((char *)g_planet_classes + class_index * 0x14);
  g_fractal_scale = cls->scale * 3.5;
  fractal_build_palette(planet, cls->detail);
  *(char **)(planet + 0x304) = *(char **)(planet + 0x14) + 4;
  memset(*(void **)(planet + 0x304), 0, 0x10000);
  g_fractal_map = *(char **)(planet + 0x304);
  if (cls->kind == 's')
    cls->kind = 'c';
  if (cls->kind != 'n') {
    *(void **)(planet + 0x308) = mem_alloc(*(short *)(planet + 0xa) * *(short *)(planet + 0xa), "fract",
                                          "..\\astro\\fractal.cpp", 0x461);
    memset(*(void **)(planet + 0x308), 0, 0x10000);
  }
  crt_srand(*(int *)(planet + 0x10));
  switch (cls->kind) {
  case 's':
    g_fractal_map = *(char **)(planet + 0x308);
    fractal_plasma(planet);
    fractal_shade_terrain(planet);
    break;
  case 'm':
    fractal_draw_craters(planet);
    fractal_halve_heights(planet);
    break;
  case 'b':
    fractal_soft_bands(planet);
    break;
  case 'a':
    fractal_banded(planet);
    break;
  case 'y':
    fractal_eroded_bands(planet);
    break;
  case 'c':
    fractal_plasma(planet);
    fractal_draw_clouds(planet);
    break;
  case 'n':
    fractal_plasma(planet);
    fractal_halve_heights(planet);
    break;
  default:
    break;
  }
  awayteam_pump(1);
  if (*(int *)(planet + 0x308) != 0) {
    mem_free(*(void **)(planet + 0x308), "..\\astro\\fractal.cpp", 0x48f);
    *(int *)(planet + 0x308) = 0;
  }
  palette = (unsigned char *)(planet + 0x184);
  for (i = 0; i < 0x80; i++) {
    *palette++ = *palette >> 2;
    *palette++ = *palette >> 2;
    *palette++ = *palette >> 2;
  }
  if (show != (char)0)
    fractal_remap_surface(planet);
  else
    cpputils_set_palette(planet + 0x187, 0x7f, 1, (signed char)fractal_no_fade());
}

/** Set palette entry index of the planet's 128-colour palette (+0x184, RGB bytes).
 *  @note DOS VA 0x58d9e [asm]. */
void fractal_set_color(int planet, short index, short red, short green, short blue)
{
  *(char *)(index * 3 + planet + 0x184) = red;
  *(char *)(index * 3 + planet + 0x185) = green;
  *(char *)(index * 3 + planet + 0x186) = blue;
}

/** Build the planet's 128-colour palette.  detail below 8000 copies preset palette g_planet_palettes[detail];
 *  otherwise colours ramp from one (hue, saturation, brightness) to another, taken from the planet class
 *  (detail 8000) or rolled at random.  Hue runs 0..240 round the colour wheel (40 per sextant); the ramp's
 *  brightness is at least 20.
 *  @note DOS VA 0x58de8 [asm]. */
void fractal_build_palette(int planet, short detail)
{
  int t;
  unsigned char *src;
  int i;
  int red;
  int green;
  int blue;
  PlanetClass *cls;
  int hue_from;
  int sat_from;
  int val_from;
  int hue_to;
  int sat_to;
  int val_to;
  int hue;
  unsigned sat;
  int val;

  crt_srand(*(int *)(planet + 0x10));
  if (detail < (short)8000) {
    src = g_planet_palettes[detail];
    for (i = 0; i < 0x80; i++) {
      red = *src++;
      green = *src++;
      blue = *src++;
      fractal_set_color(planet, i, red, green, blue);
    }
  } else {
    cls = &g_planet_classes[*(int *)(planet + 0x10) >> 8];
    if (detail == (short)8000) {
      hue_from = cls->hue_from;
      sat_from = cls->sat_from;
      val_from = cls->val_from;
      hue_to = cls->hue_to;
      sat_to = cls->sat_to;
      val_to = cls->val_to;
    } else {
      hue_from = crt_rand() & 0xff;
      sat_from = crt_rand() & 0xff;
      val_from = crt_rand() & 0xff;
      hue_to = crt_rand() & 0xff;
      sat_to = crt_rand() & 0xff;
      val_to = crt_rand() & 0xff;
    }
    if (hue_from > 0xf0)
      hue_from = 0xf0;
    if (hue_to > 0xf0)
      hue_to = 0xf0;
    if (hue_to < hue_from)
      hue_to += 0xf0;
    if (val_from > val_to) {
      t = val_from;
      val_from = val_to;
      val_to = t;
    }
    if (val_to < 0x14)
      val_to = 0x14;
    for (i = 0; i < 0x80; i++) {
      hue = hue_from + (hue_to - hue_from) * i / 0x7f;
      sat = sat_from + (sat_to - sat_from) * i / 0x7f;
      val = val_from + (val_to - val_from) * i / 0x7f;
      if (hue > 0xf0)
        hue -= 0xf0;
      if (hue <= 0x28) {
        red = 0xff;
        green = hue * 0xff / 0x28;
        blue = 0;
      } else if (hue <= 0x50) {
        hue -= 0x28;
        red = 0xff - hue * 0xff / 0x28;
        green = 0xff;
        blue = 0;
      } else if (hue <= 0x78) {
        hue -= 0x50;
        red = 0;
        green = 0xff;
        blue = hue * 0xff / 0x28;
      } else if (hue <= 0xa0) {
        hue -= 0x78;
        red = 0;
        green = 0xff - hue * 0xff / 0x28;
        blue = 0xff;
      } else if (hue <= 0xc8) {
        hue -= 0xa0;
        red = hue * 0xff / 0x28;
        green = 0;
        blue = 0xff;
      } else if (hue <= 0xf0) {
        hue -= 0xc8;
        red = 0xff;
        green = 0;
        blue = 0xff - hue * 0xff / 0x28;
      }
      red += (0xff - red) * (0xff - sat) / 0xff;
      green += (0xff - green) * (0xff - sat) / 0xff;
      blue += (0xff - blue) * (0xff - sat) / 0xff;
      red = red * val / 0xff;
      green = green * val / 0xff;
      blue = blue * val / 0xff;
      fractal_set_color(planet, i, red, green, blue);
    }
  }
}

/** A packed red, green, blue entry in the source palette. */
struct TerrainPaletteColor {
  unsigned char red;
  unsigned char green;
  unsigned char blue;
};

extern const unsigned char *terrain_height_map; /* DOS 0x210808 */

/** Planet class 's': shade the plasma height map.  Builds a five-band palette from 25 sampled colours
 *  (half, 3/4, as-is and two lighter steps), then writes each pixel as its height band (0..24) plus a shade
 *  band from the slope to the pixel two right and two down (0 dark .. 100 light; 50 at or below sea level).
 *  @note DOS VA 0x59224 [asm]. */
void fractal_shade_terrain(int texture)
{
  unsigned char *output;
  TerrainPaletteColor palette[128];
  const unsigned char *height_cursor;
  short x;
  short red_headroom;
  short green_headroom;
  short y;
  short height_band;
  short color_index;
  short blue;
  short height;
  short neighbor;
  short shade_band;
  short step_x;
  short step_y;
  short blue_headroom;
  short red;
  short green;

  for (color_index = 0; (short)color_index < 128; color_index++) {
    palette[(short)color_index].red = *(unsigned char *)((short)color_index * 3 + texture + 0x184);
    palette[(short)color_index].green = *(unsigned char *)((short)color_index * 3 + texture + 0x185);
    palette[(short)color_index].blue = *(unsigned char *)((short)color_index * 3 + texture + 0x186);
  }

  // Sample 25 colors, then build two darker and two lighter copies.
  for (color_index = 0; (short)color_index < 25; color_index++) {
    red = palette[(short)color_index * 5 + 2].red;
    green = palette[(short)color_index * 5 + 2].green;
    blue = palette[(short)color_index * 5 + 2].blue;
    fractal_set_color(texture, (short)(color_index + 50), (short)red, (short)green, (short)blue);
    fractal_set_color(texture, (short)color_index,
                  (short)((short)red * 2 / 4),
                  (short)((short)green * 2 / 4),
                  (short)((short)blue * 2 / 4));
    fractal_set_color(texture, (short)(color_index + 25),
                  (short)((short)red * 3 / 4),
                  (short)((short)green * 3 / 4),
                  (short)((short)blue * 3 / 4));
    red_headroom = 255 - red;
    green_headroom = 255 - green;
    blue_headroom = 255 - blue;
    fractal_set_color(texture, (short)(color_index + 100),
                  (short)((short)red_headroom / 2 + (short)red),
                  (short)((short)green_headroom / 2 + (short)green),
                  (short)((short)blue_headroom / 2 + (short)blue));
    fractal_set_color(texture, (short)(color_index + 75),
                  (short)((short)red_headroom / 4 + (short)red),
                  (short)((short)green_headroom / 4 + (short)green),
                  (short)((short)blue_headroom / 4 + (short)blue));
  }

  output = *(unsigned char **)(texture + 0x304);
  height_cursor = (const unsigned char *)terrain_height_map;
  for (y = 0; (short)y < *(short *)(texture + 0xc); y++) {
    for (x = 0; (short)x < *(short *)(texture + 0xa); x++) {
      height = *height_cursor++;
      height_band = (short)height * 24 / 255;

      // Wrap the two-pixel offset at each edge of the height map.
      step_x = 2;
      if ((short)x >= (*(int *)(texture + 8) >> 16) - 2)
        step_x -= *(short *)(texture + 0xa);
      step_y = 2;
      if ((short)y >= (*(int *)(texture + 0xa) >> 16) - 2)
        step_y -= *(short *)(texture + 0xc);
      neighbor = terrain_height_map[((short)y + (short)step_y) * 256 + (short)x + (short)step_x];

      if ((short)neighbor > (short)height + 14)
        shade_band = 100;
      else if ((short)neighbor > (short)height + 7)
        shade_band = 75;
      else if ((short)neighbor < (short)height - 14)
        shade_band = 0;
      else if ((short)neighbor < (short)height - 7)
        shade_band = 25;
      else
        shade_band = 50;

      if ((short)height <= (int)g_terrain_flat_height)
        shade_band = 50;
      height_band += shade_band;
      *output++ = (unsigned char)height_band;
    }
  }
}

/** Halve every height of the map, keeping it at least 1.
 *  @note DOS VA 0x59642 [asm]. */
void fractal_halve_heights(int planet)
{
  int i;
  unsigned char *p;

  p = (unsigned char *)g_fractal_map;
  for (i = 0; i < *(short *)(planet + 0xc) * *(short *)(planet + 0xa); i++) {
    *p >>= 1;
    if (*p == (unsigned char)0)
      (*p)++;
    p++;
  }
  awayteam_pump(1);
}

/** Dig a crater: every height-map pixel within the radius of (x, y) is lowered by 0x10, wrapping at the map edges.
 *  The depth argument is not used.
 *  @note DOS VA 0x596aa [asm]. */
void fractal_crater(int planet, short x, short y, short radius, short depth)
{
  int radius2;
  int dy;
  int dx;

  radius2 = radius * radius;
  for (dy = -radius; dy < radius; dy++) {
    for (dx = -radius; dx < radius; dx++) {
      if (dy * dy + dx * dx < radius2)
        g_fractal_map[((dx + y + 100) % *(short *)(planet + 0xc) << 8) + (x + dy + 100) % *(short *)(planet + 0xa)] -= 0x10;
    }
  }
}

/** Raise an elliptical mound (twice as wide as high) at (x, y): each pixel inside moves toward the height in
 *  proportion to its closeness to the centre, wrapping at the map edges.
 *  @note DOS VA 0x59767 [asm]. */
void fractal_mound(int planet, short x, short y, short radius, short height)
{
  int radius2;
  int dx;
  int dy;
  int distance;
  unsigned char *p;
  int level;
  int rise;

  radius2 = radius * radius;
  for (dx = -radius * 2; dx < radius * 2; dx++) {
    for (dy = -radius; dy < radius; dy++) {
      distance = dx * dx / 4 + dy * dy;
      if (distance < radius2) {
        p = (unsigned char *)g_fractal_map + (((y + dy + 100) % *(short *)(planet + 0xc) << 8) +
                                              (dx + x + 100) % *(short *)(planet + 0xa));
        distance = radius2 - distance;
        level = *p;
        rise = height - level;
        level += rise * distance / (radius2 * 2);
        *p = level;
      }
    }
  }
}

/** Erode along a random walk from (x, y): each step lowers the pixel by 4 (when it can) and moves one pixel at
 *  random, wrapping at the map edges.
 *  @note DOS VA 0x59880 [asm]. */
void fractal_erode_walk(int planet, short start_x, short start_y, short unused, short steps)
{
  short i;
  short r;
  unsigned short x;
  unsigned short y;

  x = start_x;
  y = start_y;
  for (i = 0; i < steps; i++) {
    if (((unsigned char *)g_fractal_map)[(y << 8) + x] >= 4)
      g_fractal_map[(y << 8) + x] -= 4;
    r = rand();
    if ((short)(r & 1))
      x++;
    else if ((short)(r & 2))
      x--;
    if ((short)(r & 4))
      y++;
    else if ((short)(r & 8))
      y--;
    x %= (unsigned short)g_fractal_width;
    y %= (unsigned short)g_fractal_height;
  }
}

/** Fill count pixels of a height-map row with a value.
 *  @note DOS VA 0x59967 [asm]. */
void fractal_fill_row(short row, short count, short value)
{
  memset(g_fractal_map + (row << 8), value, count);
}

#define DAT_00210808 (*(int **)&DAT_00210808)
/** Draw a cratered (kind 'm') surface: the height map is filled with 0xf0, then up to 59 large, 80 middle and 1200
 *  small craters (fractal_crater) are punched in, the work map (+0x308) gets the slope shading (192 plus half the rise
 *  to the pixel two down and right, clamped to 0..255) and fractal_smooth finishes the image.
 *  @note DOS VA 0x5999a [asm]. */
void fractal_draw_craters(int planet)
{
  unsigned char *dst;
  int count;
  int depth;
  int i;
  int radius;
  int dx;
  int dy;
  int rise;
  int here;
  int neighbour;
  unsigned char *src;
  short y;
  short x;

  g_fractal_map = *(char **)(planet + 0x304);
  memset(g_fractal_map, 0xf0, *(short *)(planet + 0xc) * *(short *)(planet + 0xa));
  awayteam_pump(1);
  count = rand() % 0x3c;
  for (i = 0; i < count; i++) {
    x = rand() & 0x7fff;
    y = rand() & 0x7fff;
    depth = rand() & 0xff;
    radius = rand() & 0x1f;
    x = (short)x % *(short *)(planet + 0xa);
    y = (short)y % *(short *)(planet + 0xc);
    fractal_crater(planet, (short)x, (short)y, (short)radius, (short)depth);
  }
  awayteam_pump(1);
  count = rand() % 0x64;
  for (i = 0; i < 0x50; i++) {
    x = rand() & 0x7fff;
    y = rand() & 0x7fff;
    depth = rand() & 0xff;
    radius = rand() & 0xf;
    x = (short)x % *(short *)(planet + 0xa);
    y = (short)y % *(short *)(planet + 0xc);
    fractal_crater(planet, (short)x, (short)y, (short)radius, (short)depth);
  }
  count = rand() % 0x4b0;
  for (i = 0; i < 0x4b0; i++) {
    x = rand() & 0x7fff;
    y = rand() & 0x7fff;
    depth = (short)rand() & 0xff;
    radius = (short)(rand() % 8);
    x = (short)x % *(short *)(planet + 0xa);
    y = (short)y % *(short *)(planet + 0xc);
    fractal_crater(planet, (short)x, (short)y, (short)radius, (short)depth);
  }
  awayteam_pump(1);
  dst = *(unsigned char **)(planet + 0x308);
  src = (unsigned char *)g_fractal_map;
  for (y = 0; (short)y < *(short *)(planet + 0xc); y++) {
    for (x = 0; (short)x < *(short *)(planet + 0xa); x++) {
      here = *src++;
      dx = 2;
      if ((short)x >= *(short *)(planet + 0xa) - 2)
        dx -= *(short *)(planet + 0xa);
      dy = 2;
      if ((short)y >= *(short *)(planet + 0xc) - 2)
        dy -= *(short *)(planet + 0xc);
      neighbour = ((unsigned char *)g_fractal_map)[(y + dy << 8) + x + dx];
      rise = neighbour - here;
      if (rise > 0)
        rise >>= 1;
      depth = rise + 0xc0;
      if (depth > 0xff)
        depth = 0xff;
      if (depth < 0)
        depth = 0;
      *dst++ = depth;
    }
  }
  g_fractal_map = *(char **)(planet + 0x308);
  fractal_smooth(planet, *(int *)(planet + 0x304));
}
#undef DAT_00210808

/** Blur the height map sideways into dst: each pixel is the mean of the samples at x+2, x+1, x and x again
 *  (wrapping; the original reads x twice rather than x-1); the last row is left out.  dst becomes the map.
 *  @note DOS VA 0x59d67 [asm]. */
void fractal_blur_rows(int planet, unsigned char *dst)
{
  int x;
  int y;
  int x1;
  int sum;
  unsigned char *out;

  out = dst;
  for (y = 0; y < *(short *)(planet + 0xc) - 1; y++) {
    for (x = 0; x < *(short *)(planet + 0xa); x++) {
      x1 = x + 2;
      if (x1 >= *(short *)(planet + 0xa))
        x1 -= *(short *)(planet + 0xa);
      sum = ((unsigned char *)g_fractal_map)[(y << 8) + x1];
      x1--;
      if (x1 < 0)
        x1 += *(short *)(planet + 0xa);
      sum += ((unsigned char *)g_fractal_map)[(y << 8) + x1];
      x1--;
      if (x1 < 0)
        x1 += *(short *)(planet + 0xa);
      sum += ((unsigned char *)g_fractal_map)[x1 + (y << 8)];
      if (x1 < 0)
        x1 += *(short *)(planet + 0xa);
      sum += ((unsigned char *)g_fractal_map)[x1 + (y << 8)];
      *out++ = sum >> 2;
    }
  }
  g_fractal_map = (char *)dst;
}

/** Smooth the height map into dst: each pixel is the average of its 2 x 2 box (wrapping across, not down); the
 *  last row is left out.  dst becomes the current map.
 *  @note DOS VA 0x59eb5 [asm]. */
void fractal_smooth(int planet, unsigned char *dst)
{
  int x;
  int y;
  int x1;
  int sum;
  unsigned char *out;

  out = dst;
  for (y = 0; y < *(short *)(planet + 0xc) - 1; y++) {
    for (x = 0; x < *(short *)(planet + 0xa); x++) {
      x1 = x;
      sum = ((unsigned char *)g_fractal_map)[(y << 8) + x1];
      sum += ((unsigned char *)g_fractal_map)[(y << 8) + x1 + 0x100];
      x1++;
      if (x1 == *(short *)(planet + 0xa))
        x1 -= *(short *)(planet + 0xa);
      sum += ((unsigned char *)g_fractal_map)[(y << 8) + x1];
      sum += ((unsigned char *)g_fractal_map)[x1 + (y << 8) + 0x100];
      *out++ = sum >> 2;
    }
  }
  g_fractal_map = (char *)dst;
}

/** Streak the height map sideways into dst: each pixel is the average of 8 samples 3 pixels apart leading left
 *  (wrapping); the last row is left out.  dst becomes the current map.
 *  @note DOS VA 0x59fcb [asm]. */
void fractal_streak(int planet, unsigned char *dst)
{
  unsigned char *out;
  unsigned char *row;
  short x;
  short sum;
  short step;
  short y;
  short sx;

  out = dst;
  step = 3;
  for (y = 0; y < *(short *)(planet + 0xc) - 1; y++) {
    row = (unsigned char *)g_fractal_map + (y << 8);
    for (x = 0; x < *(short *)(planet + 0xa); x++) {
      sx = x;
      sum = row[sx];
      sx -= step;
      if (sx < 0)
        sx += *(short *)(planet + 0xa);
      sum += row[sx];
      sx -= step;
      if (sx < 0)
        sx += *(short *)(planet + 0xa);
      sum += row[sx];
      sx -= step;
      if (sx < 0)
        sx += *(short *)(planet + 0xa);
      sum += row[sx];
      sx -= step;
      if (sx < 0)
        sx += *(short *)(planet + 0xa);
      sum += row[sx];
      sx -= step;
      if (sx < 0)
        sx += *(short *)(planet + 0xa);
      sum += row[sx];
      sx -= step;
      if (sx < 0)
        sx += *(short *)(planet + 0xa);
      sum += row[sx];
      sx -= step;
      if (sx < 0)
        sx += *(short *)(planet + 0xa);
      sum += row[sx];
      *out++ = sum >> 3;
    }
  }
  g_fractal_map = (char *)dst;
}

/** Planet class 'b': soft latitude bands.  Rows are filled in bands of height/24, each band a gradient from
 *  the previous band's shade to a new random one; 40 random mounds are raised and the map is blurred
 *  sideways into the work map (+0x308).
 *  @note DOS VA 0x5a182 [asm]. */
void fractal_soft_bands(int planet)
{
  int x;
  int y;
  int height;
  int i;
  int radius;
  int prev;
  int next;
  int band;

  prev = crt_rand() & 0x7f;
  band = *(short *)(planet + 0xc) / 0x18;
  for (y = 0; y < *(short *)(planet + 0xc); y += band) {
    next = crt_rand() & 0x7f;
    next = (prev * 3 + next) >> 2;
    for (i = 0; i < band; i++)
      fractal_fill_row(y + i, *(short *)(planet + 0xa), (next * i + (band - i) * prev) / band);
    prev = next;
  }
  for (i = 0; i < 0x28; i++) {
    x = crt_rand() & 0x7fff;
    y = crt_rand() & 0x7fff;
    height = crt_rand() & 0x7f;
    radius = crt_rand() & 7;
    x %= *(short *)(planet + 0xa);
    y %= *(short *)(planet + 0xc);
    fractal_mound(planet, x, y, radius, height);
  }
  fractal_blur_rows(planet, *(unsigned char **)(planet + 0x308));
}

/** Planet class 'a': latitude bands.  Rows are filled in bands of height/24, each band a gradient from the
 *  previous band's shade to a new random one; then random speckle (density picked at random) is added to
 *  each pixel and the one below it, the map is smoothed, up to 127 random mounds are raised, and the
 *  result is finished by fractal_blur_rows into the second surface (+0x304).
 *  @note DOS VA 0x5a2ff [asm]. */
void fractal_banded(int planet)
{
  unsigned char *p0;
  unsigned char *p1;
  short prev;
  short x;
  short radius;
  short y;
  short next;
  short band;
  short r;
  short mask;
  short height;
  short i;

  prev = crt_rand() & 0x3f;
  band = *(short *)(planet + 0xc) / 0x18;
  for (y = 0; y < *(short *)(planet + 0xc); y += band) {
    next = crt_rand() & 0x3f;
    next = (prev * 3 + next) >> 2;
    for (i = 0; i < band; i++)
      fractal_fill_row(y + i, *(short *)(planet + 0xa), (prev * (band - i) + next * i) / band);
    prev = next;
  }
  p0 = (unsigned char *)g_fractal_map;
  p1 = (unsigned char *)g_fractal_map + 0x100;
  r = crt_rand();
  r &= 3;
  mask = (1 << r) - 1;
  for (y = 0; y < *(short *)(planet + 0xc) - 1; y++) {
    for (x = 0; x < *(short *)(planet + 0xa); x++) {
      r = crt_rand();
      if ((r & mask) == 0) {
        *p0++ += r & 0x1f;
        *p1++ += r & 0x1f;
      } else {
        p0++;
        p1++;
      }
    }
  }
  fractal_smooth(planet, *(unsigned char **)(planet + 0x308));
  r = crt_rand();
  r &= 0x7f;
  for (i = 0; i < r; i++) {
    x = crt_rand() & 0x7fff;
    y = crt_rand() & 0x7fff;
    height = crt_rand() & 0x7f;
    radius = crt_rand() & 7;
    x = x % (int)*(short *)(planet + 0xa);
    y = y % (int)*(short *)(planet + 0xc);
    fractal_mound(planet, x, y, radius, height);
  }
  fractal_blur_rows(planet, *(undefined1 **)(planet + 0x304));
}

/** Planet class 'y': eroded bands.  Rows are filled in band gradients as in fractal_soft_bands, then 160
 *  random erosion walks of up to 15 steps are cut and the map is blurred sideways into the surface (+0x304).
 *  @note DOS VA 0x5a569 [asm]. */
void fractal_eroded_bands(int planet)
{
  int x;
  int y;
  int depth;
  int i;
  int steps;
  int prev;
  int next;
  int band;

  prev = crt_rand() & 0x7f;
  band = *(short *)(planet + 0xc) / 0x18;
  for (y = 0; y < *(short *)(planet + 0xc); y += band) {
    next = crt_rand() & 0x7f;
    next = (prev * 3 + next) >> 2;
    for (i = 0; i < band; i++)
      fractal_fill_row(y + i, *(short *)(planet + 0xa), (next * i + (band - i) * prev) / band);
    prev = next;
  }
  for (i = 0; i < 0xa0; i++) {
    x = crt_rand() & 0x7fff;
    y = crt_rand() & 0x7fff;
    steps = crt_rand() & 0xf;
    depth = crt_rand() & 0x7f;
    x %= *(short *)(planet + 0xa);
    y %= *(short *)(planet + 0xc);
    fractal_erode_walk(planet, x, y, depth, steps);
  }
  fractal_blur_rows(planet, *(unsigned char **)(planet + 0x304));
}

/** Colour a cloud-covered (kind 'c') planet: the height scale is raised by half, a cloud layer is drawn into the work
 *  map (+0x308) with the next seed, the palette becomes 16 bands of 8 shades fading each band's middle colour to white
 *  (fractal_set_color), and every pixel is a dithered height band (x8) plus a dithered cloud shade (0..7), never 0.
 *  @note DOS VA 0x5a6e9 [asm]. */
void fractal_draw_clouds(int planet)
{
  int green;
  int red;
  int fade;
  unsigned char palette[0x80 * 3];
  int i;
  int blue;
  int t;
  int x;
  int y;
  int height;
  int cloud;
  int band;
  unsigned char *dst;
  unsigned char *heights;
  unsigned char *clouds;

  g_fractal_scale *= 1.5;
  (*(int *)(planet + 0x10))++;
  crt_srand(*(int *)(planet + 0x10));
  g_fractal_map = *(char **)(planet + 0x308);
  fractal_plasma(planet);
  g_fractal_map = *(char **)(planet + 0x304);
  for (i = 0; i < 0x80; i++) {
    palette[i * 3] = *(unsigned char *)(i * 3 + planet + 0x184);
    palette[i * 3 + 1] = *(unsigned char *)(i * 3 + planet + 0x185);
    palette[i * 3 + 2] = *(unsigned char *)(i * 3 + planet + 0x186);
  }
  for (i = 0; i < 0x80; i++) {
    fade = i & 7;
    band = i >> 3;
    red = palette[((band << 3) + 4) * 3];
    green = palette[((band << 3) + 4) * 3 + 1];
    blue = palette[((band << 3) + 4) * 3 + 2];
    t = 0xff - red;
    red += t * fade / 7;
    t = 0xff - green;
    green += t * fade / 7;
    t = 0xff - blue;
    blue += t * fade / 7;
    fractal_set_color(planet, (short)i, (short)red, (short)green, (short)blue);
  }
  dst = (unsigned char *)g_fractal_map;
  heights = *(unsigned char **)(planet + 0x304);
  clouds = *(unsigned char **)(planet + 0x308);
  for (y = 0; y < *(short *)(planet + 0xc); y++) {
    for (x = 0; x < *(short *)(planet + 0xa); x++) {
      height = *heights++;
      if ((rand() & 0xf) < (height & 0xf) && height < 0xf0)
        height += 0x10;
      height >>= 4;
      height <<= 3;
      cloud = *clouds++;
      if (cloud < 0)
        cloud = 0;
      if ((rand() & 0x1f) < (cloud & 0x1f) && cloud < 0xe0)
        cloud += 0x20;
      cloud >>= 5;
      *dst = (char)height + (char)cloud;
      if (*dst == (unsigned char)0)
        *dst = 1;
      dst++;
    }
  }
}

/** Build the globe projection tables used by fractal_render_globe: 60 row buffers (+0x94, 120 shorts each)
 *  giving, for every pixel of a 120 x 120 disc of radius 60, the surface column (longitude scaled to the map
 *  width; -1 off the disc), and per row the surface row (latitude scaled to the map height) at +0x1c.
 *  Gives up quietly if a row buffer cannot be allocated.
 *  @note DOS VA 0x5a9ea [asm]. */
void fractal_build_globe_tables(int planet)
{
  int v;
  double lat;
  double lon;
  double z;
  double fy;
  double fx;
  int x;
  int y;
  int u;
  short *row;
  short *rows;

  for (x = 0; x < 60; x++) {
    *(short **)(x * 4 + planet + 0x94) = (short *)mem_alloc(0xf0, "fract", "..\\astro\\fractal.cpp", 0x7fe);
    if (*(short **)(x * 4 + planet + 0x94) == 0)
      return;
  }
  rows = (short *)(planet + 0x1c);
  for (y = -60; y < 0; y++) {
    row = *(short **)(y * 4 + planet + 0x184);
    for (x = -60; x < 60; x++) {
      fx = x + 0.5;
      fy = y + 0.5;
      if (fx * fx + fy * fy <= 3600.0) {
        z = sqrt(3600.0 - fx * fx - fy * fy);
        lon = atan(fx / z) * 180.0 / 3.141592653589793;
        u = *(short *)(planet + 0xa) / 360.0 * (lon + 90.0);
        lat = atan(fy / sqrt(z * z + fx * fx)) * 180.0 / 3.141592653589793;
        v = *(short *)(planet + 0xc) / 180.0 * (lat + 90.0);
        *row++ = u;
        *rows = v;
      } else {
        *row++ = -1;
      }
    }
    rows++;
  }
}

/** Draw the planet as a 120 x 120 globe image (header 120, 120 at the buffer +0xa804) from its surface map: each
 *  row of the disc maps through its texture offsets (+0x184 rows, -1 = off the globe) into a surface row (+0x1c / +0x92
 *  tables), turned by the rotation (+0x1a).  Off-globe pixels take the background colour, or are left as they are when
 *  the background is 0.  The offset tables are built once (fractal_build_globe_tables, flag +2).
 *  @note DOS VA 0x5abf4 [asm]; astro and astromap call it. */
void fractal_render_globe(int planet, char background)
{
  short *src;
  char *dst;
  short *rows;
  int y;
  int row;
  char *line;
  int x;
  int u;

  if (*(char *)(planet + 2) == (char)0) {
    fractal_build_globe_tables(planet);
    *(char *)(planet + 2) = 1;
  }
  src = (short *)(*(char **)(planet + 0x14) + 0xa804);
  *src++ = 0x78;
  *src++ = 0x78;
  dst = (char *)src;
  if (background) {
    rows = (short *)(planet + 0x1c);
    for (y = -60; y < 0; y++) {
      src = *(short **)(y * 4 + planet + 0x184);
      row = *rows++;
      line = *(char **)(planet + 0x14) + ((row << 8) + 4);
      for (x = -60; x < 60; x++) {
        u = *src++;
        if (u != -1) {
          u += *(short *)(planet + 0x1a);
          u &= 0xff;
          *dst++ = line[u];
        } else {
          *dst++ = background;
        }
      }
    }
    rows = (short *)(planet + 0x92);
    for (y = 0; y < 60; y++) {
      src = *(short **)((0x3b - y) * 4 + planet + 0x94);
      row = 0xa8 - *rows--;
      line = *(char **)(planet + 0x14) + ((row << 8) + 4);
      for (x = -60; x < 60; x++) {
        u = *src++;
        if (u != -1) {
          u += *(short *)(planet + 0x1a);
          u &= 0xff;
          *dst++ = line[u];
        } else {
          *dst++ = background;
        }
      }
    }
  } else {
    rows = (short *)(planet + 0x1c);
    for (y = -60; y < 0; y++) {
      src = *(short **)(y * 4 + planet + 0x184);
      row = *rows++;
      line = *(char **)(planet + 0x14) + ((row << 8) + 4);
      for (x = -60; x < 60; x++) {
        u = *src++;
        if (u != -1) {
          u += *(short *)(planet + 0x1a);
          u &= 0xff;
          *dst++ = line[u];
        } else {
          dst++;
        }
      }
    }
    rows = (short *)(planet + 0x92);
    for (y = 0; y < 60; y++) {
      src = *(short **)((0x3b - y) * 4 + planet + 0x94);
      row = 0xa8 - *rows--;
      line = *(char **)(planet + 0x14) + ((row << 8) + 4);
      for (x = -60; x < 60; x++) {
        u = *src++;
        if (u != -1) {
          u += *(short *)(planet + 0x1a);
          u &= 0xff;
          *dst++ = line[u];
        } else {
          dst++;
        }
      }
    }
  }
}

/** Turn the planet with the clock: its rotation (+0x1a) is the game clock / 16.
 *  @note DOS VA 0x5af40 [asm]. */
void fractal_spin(int planet)
{
  *(short *)(planet + 0x1a) = (int)g_game_clock >> 4;
}

/** Allocate a planet's surface buffer (+0x14): a 256 x 168 image header and 0x10000 bytes.
 *  @note DOS VA 0x5af61 [asm]; astro and astromap call it for the planet at 0x21035c. */
void fractal_alloc_surface(int planet)
{
  int size;
  short *p;

  size = 0x10004;
  *(void **)(planet + 0x14) = mem_alloc(size, "fract", "..\\astro\\fractal.cpp", 0x8bc);
  p = *(short **)(planet + 0x14);
  *p++ = 0x100;
  *p++ = 0xa8;
}

/** @brief Frees the generator's work buffer.
 *  @note Mac TrekGame.ppc: 0x1183cc.
 *  @note DOS VA 0x5afc1, 61 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 97% identical).
 */
void fractal_free_buffer(int param_1)

{
  if (*(int *)(param_1 + 0x14) != 0) {
    mem_free(*(undefined4 *)(param_1 + 0x14),"..\\astro\\fractal.cpp",0x8cf);
    *(undefined4 *)(param_1 + 0x14) = 0;
  }
  return;
}

/** @brief Returns the finished picture inside the work buffer (+0xa804).
 *  @note DOS VA 0x5affe, 36 bytes. */
int fractal_image_pixels(int param_1)

{
  return *(int *)(param_1 + 0x14) + 0xa804;
}

/** @brief Adds an amount to the globe's rotation.
 *  @note DOS VA 0x5b022, 27 bytes. */
void fractal_advance_rotation(int param_1,short param_2)

{
  *(short *)(param_1 + 0xe) = *(short *)(param_1 + 0xe) + param_2;
  return;
}

/** Remap the planet image (+0x14) from the planet's palette onto the screen palette: each of the 128 planet colours
 *  takes the nearest screen colour by summed RGB distance.  The "colour 0xd stays 0xd" entry is written one past the
 *  128-entry map, over the loop counter, so it has no effect (as the original).
 *  @note DOS VA 0x5b03d [asm]. */
void fractal_remap_surface(int planet)
{
  unsigned char map[0x80];
  int i;
  unsigned char *p;
  int count;
  short d;
  short best_distance;
  short b;
  short g;
  short r;
  short distance;
  short j;
  short best;

  for (i = 0; i < 0x80; i++) {
    best_distance = 16000;
    best = 0;
    p = g_game_palette;
    b = *(unsigned char *)(i * 3 + planet + 0x186);
    g = *(unsigned char *)(i * 3 + planet + 0x185);
    r = *(unsigned char *)(i * 3 + planet + 0x184);
    for (j = 0; j < 0x100; j++) {
      distance = 0;
      d = r - *p++;
      if (d < 0)
        distance -= d;
      else
        distance = d;
      d = g - *p++;
      if (d < 0)
        distance -= d;
      else
        distance += d;
      d = b - *p++;
      if (d < 0)
        distance -= d;
      else
        distance += d;
      if (distance < best_distance) {
        best_distance = distance;
        best = j;
      }
    }
    map[i] = (unsigned char)best;
  }
  p = *(unsigned char **)(planet + 0x14) + 4;
  count = 0xa800;
  map[0x80] = 0xd;
  for (i = 0; i < count; i++)
    *p++ = map[*p];
}

/** @brief Returns 0: the palette is set without a fade.
 *  @note DOS VA 0x5b1f0, 26 bytes. */
undefined1 fractal_no_fade(void)

{
  return 0;
}

/** Build a 3x3 rotation matrix (row-major floats) from yaw, pitch and roll (angles 0x4000 = 360 degrees).
 *  @note DOS VA 0x5b20c [asm]; astgrid_set_view builds the star map view with it. */
void fractal_euler_matrix(short yaw, short pitch, short roll, float *m)
{
  float t2;
  float t1;
  float s3;
  float c3;
  float s2;
  float c2;
  float s1;
  float c1;

  fractal_sin_cos(&s1, &c1, yaw);
  fractal_sin_cos(&s2, &c2, pitch);
  fractal_sin_cos(&s3, &c3, roll);
  t1 = s2 * s1;
  t2 = s2 * c1;
  m[0] = c1 * c3 + t1 * s3;
  m[1] = c2 * s3;
  m[2] = t2 * s3 - s1 * c3;
  m[3] = t1 * c3 - c1 * s3;
  m[4] = c2 * c3;
  m[5] = s1 * s3 + t2 * c3;
  m[6] = c2 * s1;
  m[7] = -s2;
  m[8] = c2 * c1;
}

extern float g_quarter_sine[0x1001];   /**< DOS 0x15c4f4: sin over a quarter turn (0x1000 steps) */

/** Sine and cosine of an angle (0x4000 = a full turn) from the quarter-wave table, by quadrant.
 *  @note DOS VA 0x5b2fa [asm]. */
void fractal_sin_cos(float *sine, float *cosine, short angle)
{
  angle &= 0x3fff;
  if ((short)(angle & 0x1000)) {
    if ((short)(angle & 0x2000)) {
      *sine = -g_quarter_sine[angle - 0x3000];
      *cosine = g_quarter_sine[0x4000 - angle];
    } else {
      *sine = g_quarter_sine[angle - 0x1000];
      *cosine = -g_quarter_sine[0x2000 - angle];
    }
  } else if ((short)(angle & 0x2000)) {
    *sine = -g_quarter_sine[0x3000 - angle];
    *cosine = -g_quarter_sine[angle - 0x2000];
  } else {
    *sine = g_quarter_sine[0x1000 - angle];
    *cosine = g_quarter_sine[angle];
  }
}

/** out = v x m for a row vector and a 3 x 3 matrix (row-major).
 *  @note DOS VA 0x5b3ec [asm]. */
void fractal_vec_mul_matrix(float *out, float *v, float *m)
{
  out[0] = v[1] * m[3] + v[0] * m[0] + v[2] * m[6];
  out[1] = v[1] * m[4] + v[0] * m[1] + v[2] * m[7];
  out[2] = v[1] * m[5] + v[0] * m[2] + v[2] * m[8];
}

/** An arctangent approximation for 0 <= a, b: the angle of (b, a) in 0..0x1000 (an eighth of a turn each side of the
 *  diagonal), from a / b with a quadratic correction.
 *  @note DOS VA 0x5b482 [asm]. */
short fractal_atan(int a, int b)
{
  int angle;

  if (a < b) {
    angle = (a << 14) / b;
    angle += (0x4000 - angle) * angle / 0xb400;
    angle >>= 3;
  } else {
    angle = (b << 14) / a;
    angle += (0x4000 - angle) * angle / 0xb400;
    angle = 0x1000 - (angle >> 3);
  }
  return angle;
}

short fractal_atan(...);
/** Full-circle angle of the vector (x, y), 0x4000 = 360 degrees: 0 along +y, 0x1000 along +x, 0x2000 along
 *  -y, 0x3000 along -x; the first-quadrant angle comes from fractal_atan and is folded by the signs.
 *  @note DOS VA 0x5b514 [asm]; astgrid uses it to aim the star map. */
short fractal_atan2(int x, int y)
{
  short xneg;
  short yneg;
  short angle;

  if (x == 0) {
    if (y < 0)
      return 0x2000;
    else
      return 0;
  } else if (y == 0) {
    if (x < 0)
      return 0x3000;
    else
      return 0x1000;
  } else {
    if (x < 0) {
      xneg = 1;
      x = -x;
    } else {
      xneg = 0;
    }
    if (y < 0) {
      yneg = 1;
      y = -y;
    } else {
      yneg = 0;
    }
    angle = fractal_atan(x, y);
    if (angle == (short)0) {
      if (yneg)
        return 0x2000;
      else
        return 0;
    } else {
      if (xneg) {
        if (yneg)
          angle += 0x2000;
        else
          angle = 0x4000 - angle;
      } else if (yneg) {
        angle += 0x1000;
      }
      return angle;
    }
  }
}

/** A point on a sphere: radius, longitude a and latitude b (0x4000 a turn) to x, y, z.
 *  @note DOS VA 0x5b60f [asm]. */
void fractal_sphere_point(float *v, short radius, short a, short b)
{
  float ring;
  float sin_b;
  float cos_b;
  float sin_a;
  float cos_a;

  fractal_sin_cos(&sin_a, &cos_a, a);
  fractal_sin_cos(&sin_b, &cos_b, b);
  v[2] = radius * sin_b;
  ring = radius * cos_b;
  v[0] = sin_a * ring;
  v[1] = cos_a * ring;
}
