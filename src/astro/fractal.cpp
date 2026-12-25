/** @file fractal.cpp */


#include "math3d.h"
#include "map_picture.h"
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
#include "awayteam.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "encountr.h"
#include "fractal.h"
#include "util.h"
#include "string_casts.h"
#include "globe.h"
#include "astro_codes.h"
#define PI 3.141592653589793
#define START_LEVEL 18
#define PIXEL_LIGHTS 3
#define RAMP_STEP 5                      /**< every fifth colour of a ramp is used, */
#define RAMP_MIDDLE 2                    /**< the middle one of the five */
#define SHORT_BANDS 40                   /**< clouds drawn on a planet */
#define LONG_BANDS 160
#define CLOUD_SHADES 8                   /**< shades of each colour from clear to cloud */
#define SURFACE_HEADER 4                 /**< a picture's width and height come before its pixels */
#define SURFACE_BYTES (256 * 256)
#define RAMP_LAST 127                    /**< last colour of a palette ramp */
#define DARKEST 20                       /**< a ramp never ends below this brightness */
#define SHADE_STEPS 25                   /**< colours of one shade; a globe has four: dark, dim, full and bright */
#define CRATER_GROUND 0xf0               /**< height of a cratered world before the craters */
#define MOST_BIG_CRATERS 60
#define MIDDLE_CRATERS 80
#define SMALL_CRATERS 1200
#define LIT_FROM_THE_SIDE 0xc0           /**< brightness of level ground; slopes are lighter or darker */
#define FARTHER_THAN_ANY 16000           /**< start of a search for the nearest colour */
#define PIXEL_OUTSIDE 0x80               /**< a globe's pixel that shows no ground */
#define COLOR_BACKDROP 0xd
#define ATAN_BEND 0xb400                 /**< corrects the straight line of the arctangent */
#define MAP_WIDTH 256                    /**< a planet's map: once round it, */
#define MAP_HEIGHT 168                   /**< pole to pole */
#define HUE_CIRCLE 240                  /**< all the hues */
#define HUE_SIXTH (HUE_CIRCLE / 6)
#define MAP_BYTES (MAP_WIDTH * MAP_HEIGHT)           /**< of a planet's surface map; its size comes before it (4 bytes) */
#define DETAIL_HUE_RAMP 8000            /**< PlanetLook::detail: the palette is a ramp between two colours; below it, a preset */
#define PLANET_COLOURS 128
#define GLOBE_RADIUS 60                 /**< of the picture of a planet, in pixels */

/** Height at or below which the terrain shading band is forced to flat (50): the water/lowland level. [inf] (DOS 0x15c4f0) */
extern int g_terrain_flat_height;  /**< DOS 0x15c4f0 */


extern short g_fractal_width;           /**< DOS 0x210804 */
extern short g_fractal_height;          /**< DOS 0x210806 */
extern float g_fractal_scale;           /**< DOS 0x15a4cc */
extern unsigned char *g_fractal_map;             /**< DOS 0x210808: the map being drawn */

extern int g_fractal_roughness;      /**< DOS 0x2107fc */
extern int g_fractal_level;          /**< DOS 0x210800: 18 */
extern int g_fractal_random_range;   /**< DOS 0x15a4c8: 256 */

/** A random height for the plasma fractal at the current level. */
#define FRACTAL_RANDOM() (rand() / g_fractal_random_range * (g_fractal_random_range - 1) >> (g_fractal_level - 11))

/** Start a plasma-fractal height map: roughness from the planet's scale (x8), random corner heights (the right column
 *  repeats the left so the map wraps), then midpoint displacement over the whole map (encountr_fractal_subdivide).
 *  @note DOS VA 0x588fb [asm]. */
void PlanetGlobe::plasma()
{
  g_fractal_roughness = g_fractal_scale * 8.0f;
  g_fractal_level = START_LEVEL;
  *g_fractal_map = FRACTAL_RANDOM() + 1;
  g_fractal_map[MAP_ROW(this->width) - MAP_WIDTH] = FRACTAL_RANDOM() + 1;
  g_fractal_map[this->width - 1] = *g_fractal_map;
  g_fractal_map[MAP_ROW(this->width) + this->width - 0x101] =
      g_fractal_map[MAP_ROW(this->width) - MAP_WIDTH];
  awayteam_pump(1);
  encountr_fractal_subdivide(0, 0, this->width - 1, this->width - 1);
  awayteam_pump(1);
}


/** A planet class (0x14 bytes, table at 0x15b0f0, indexed by seed >> 8). */
struct PlanetLook {
  short detail;            /**< palette: below 8000 a preset (g_planet_palettes), 8000 the hue ramp, else random */
  char unused_digit;       /**< '0', '2', '4' or '6': never read [data] */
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

extern PlanetLook g_planet_classes[];   /**< DOS 0x15b0f0 */

/** Generate a planet's surface image (256 x 168, 3 bytes a pixel): the seed (+0x10) comes from the planet's
 *  coordinates (+4, +6, +8), its high byte picks the planet class, whose kind selects the generators drawing the
 *  height map (+0x304, in the buffer at +0x14) and, unless the kind is 'n', a work map (+0x308, freed after).  The
 *  palette (+0x184, 128 RGB) is brought to 6 bits, then either given to fractal_remap_surface (show) or loaded to the DAC.
 *  @note DOS VA 0x58a35 [asm]; astro and astromap call it for the planet at 0x21035c. */
void PlanetGlobe::generate(char show)
{
  int i;
  unsigned char *palette;
  PlanetLook *cls;
  int class_index;

  this->width = MAP_WIDTH;
  this->height = MAP_HEIGHT;
  this->depth = PIXEL_LIGHTS;
  g_fractal_width = this->width;
  g_fractal_height = this->height;
  this->seed = this->picture + (this->system << 8) + (this->kind << 12);
  class_index = this->seed >> 8;
  cls = (PlanetLook *)((char *)g_planet_classes + class_index * sizeof(PlanetLook));
  g_fractal_scale = cls->scale * 3.5;
  this->build_palette(cls->detail);
  this->height_map = this->pixels + SURFACE_HEADER;
  memset(this->height_map, 0, SURFACE_BYTES);
  g_fractal_map = this->height_map;
  if (cls->kind == 's')
    cls->kind = 'c';
  if (cls->kind != 'n') {
    this->work_map = (unsigned char *)mem_alloc(this->width * this->width, "fract",
                                          "..\\astro\\fractal.cpp", 0x461);
    memset(this->work_map, 0, SURFACE_BYTES);
  }
  srand(this->seed);
  switch (cls->kind) {
  case 's':
    g_fractal_map = this->work_map;
    this->plasma();
    this->shade_terrain();
    break;
  case 'm':
    this->draw_craters();
    this->halve_heights();
    break;
  case 'b':
    this->soft_bands();
    break;
  case 'a':
    this->banded();
    break;
  case 'y':
    this->eroded_bands();
    break;
  case 'c':
    this->plasma();
    this->draw_clouds();
    break;
  case 'n':
    this->plasma();
    this->halve_heights();
    break;
  default:
    break;
  }
  awayteam_pump(1);
  if (this->work_map != 0) {
    mem_free(this->work_map, "..\\astro\\fractal.cpp", 0x48f);
    this->work_map = 0;
  }
  palette = &this->palette[0][0];
  for (i = 0; i < PLANET_COLOURS; i++) {
    *palette++ = *palette >> 2;
    *palette++ = *palette >> 2;
    *palette++ = *palette >> 2;
  }
  if (show != (char)0)
    this->remap_surface();
  else
    cpputils_set_palette(this->palette[1], PLANET_COLOURS - 1, 1, (signed char)fractal_no_fade());
}

/** Set palette entry index of the planet's 128-colour palette (+0x184, RGB bytes).
 *  @note DOS VA 0x58d9e [asm]. */
void PlanetGlobe::set_color(short index, short red, short green, short blue)
{
  this->palette[index][0] = red;
  this->palette[index][1] = green;
  this->palette[index][2] = blue;
}

/** Build the planet's 128-colour palette.  detail below 8000 copies preset palette g_planet_palettes[detail];
 *  otherwise colours ramp from one (hue, saturation, brightness) to another, taken from the planet class
 *  (detail 8000) or rolled at random.  Hue runs 0..240 round the colour wheel (40 per sextant); the ramp's
 *  brightness is at least 20.
 *  @note DOS VA 0x58de8 [asm]. */
void PlanetGlobe::build_palette(short detail)
{
  int t;
  unsigned char *src;
  int i;
  int red;
  int green;
  int blue;
  PlanetLook *cls;
  int hue_from;
  int sat_from;
  int val_from;
  int hue_to;
  int sat_to;
  int val_to;
  int hue;
  unsigned sat;
  int val;

  srand(this->seed);
  if (detail < (short)DETAIL_HUE_RAMP) {
    src = g_planet_palettes[detail];
    for (i = 0; i < PLANET_COLOURS; i++) {
      red = *src++;
      green = *src++;
      blue = *src++;
      this->set_color(i, red, green, blue);
    }
  } else {
    cls = &g_planet_classes[this->seed >> 8];
    if (detail == (short)DETAIL_HUE_RAMP) {
      hue_from = cls->hue_from;
      sat_from = cls->sat_from;
      val_from = cls->val_from;
      hue_to = cls->hue_to;
      sat_to = cls->sat_to;
      val_to = cls->val_to;
    } else {
      hue_from = rand() & 0xff;
      sat_from = rand() & 0xff;
      val_from = rand() & 0xff;
      hue_to = rand() & 0xff;
      sat_to = rand() & 0xff;
      val_to = rand() & 0xff;
    }
    if (hue_from > HUE_CIRCLE)
      hue_from = HUE_CIRCLE;
    if (hue_to > HUE_CIRCLE)
      hue_to = HUE_CIRCLE;
    if (hue_to < hue_from)
      hue_to += HUE_CIRCLE;
    if (val_from > val_to) {
      t = val_from;
      val_from = val_to;
      val_to = t;
    }
    if (val_to < DARKEST)
      val_to = DARKEST;
    for (i = 0; i < PLANET_COLOURS; i++) {
      hue = hue_from + (hue_to - hue_from) * i / RAMP_LAST;
      sat = sat_from + (sat_to - sat_from) * i / RAMP_LAST;
      val = val_from + (val_to - val_from) * i / RAMP_LAST;
      if (hue > HUE_CIRCLE)
        hue -= HUE_CIRCLE;
      if (hue <= HUE_SIXTH) {
        red = 255;
        green = hue * 255 / HUE_SIXTH;
        blue = 0;
      } else if (hue <= 2 * HUE_SIXTH) {
        hue -= HUE_SIXTH;
        red = 255 - hue * 255 / HUE_SIXTH;
        green = 255;
        blue = 0;
      } else if (hue <= 3 * HUE_SIXTH) {
        hue -= 2 * HUE_SIXTH;
        red = 0;
        green = 255;
        blue = hue * 255 / HUE_SIXTH;
      } else if (hue <= 4 * HUE_SIXTH) {
        hue -= 3 * HUE_SIXTH;
        red = 0;
        green = 255 - hue * 255 / HUE_SIXTH;
        blue = 255;
      } else if (hue <= 5 * HUE_SIXTH) {
        hue -= 4 * HUE_SIXTH;
        red = hue * 255 / HUE_SIXTH;
        green = 0;
        blue = 255;
      } else if (hue <= HUE_CIRCLE) {
        hue -= 5 * HUE_SIXTH;
        red = 255;
        green = 0;
        blue = 255 - hue * 255 / HUE_SIXTH;
      }
      red += (255 - red) * (255 - sat) / 255;
      green += (255 - green) * (255 - sat) / 255;
      blue += (255 - blue) * (255 - sat) / 255;
      red = red * val / 255;
      green = green * val / 255;
      blue = blue * val / 255;
      this->set_color(i, red, green, blue);
    }
  }
}

/** A packed red, green, blue entry in the source palette. */
struct TerrainPaletteColor {
  unsigned char red;
  unsigned char green;
  unsigned char blue;
};


/** Planet class 's': shade the plasma height map.  Builds a five-band palette from 25 sampled colours
 *  (half, 3/4, as-is and two lighter steps), then writes each pixel as its height band (0..24) plus a shade
 *  band from the slope to the pixel two right and two down (0 dark .. 100 light; 50 at or below sea level).
 *  @note DOS VA 0x59224 [asm]. */
void PlanetGlobe::shade_terrain()
{
  unsigned char *output;
  TerrainPaletteColor palette[PLANET_COLOURS];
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

  for (color_index = 0; color_index < PLANET_COLOURS; color_index++) {
    palette[color_index].red = this->palette[color_index][0];
    palette[color_index].green = this->palette[color_index][1];
    palette[color_index].blue = this->palette[color_index][2];
  }

  // Sample 25 colors, then build two darker and two lighter copies.
  for (color_index = 0; color_index < SHADE_STEPS; color_index++) {
    red = palette[color_index * RAMP_STEP + RAMP_MIDDLE].red;
    green = palette[color_index * RAMP_STEP + RAMP_MIDDLE].green;
    blue = palette[color_index * RAMP_STEP + RAMP_MIDDLE].blue;
    this->set_color(color_index + 2 * SHADE_STEPS, red, green, blue);
    this->set_color(color_index,
                  red * 2 / 4,
                  green * 2 / 4,
                  blue * 2 / 4);
    this->set_color(color_index + SHADE_STEPS,
                  red * 3 / 4,
                  green * 3 / 4,
                  blue * 3 / 4);
    red_headroom = 255 - red;
    green_headroom = 255 - green;
    blue_headroom = 255 - blue;
    this->set_color(color_index + 100,
                  red_headroom / 2 + red,
                  green_headroom / 2 + green,
                  blue_headroom / 2 + blue);
    this->set_color(color_index + 3 * SHADE_STEPS,
                  red_headroom / 4 + red,
                  green_headroom / 4 + green,
                  blue_headroom / 4 + blue);
  }

  output = this->height_map;
  height_cursor = g_fractal_map;
  for (y = 0; y < this->height; y++) {
    for (x = 0; x < this->width; x++) {
      height = *height_cursor++;
      height_band = height * 24 / 255;

      // Wrap the two-pixel offset at each edge of the height map.
      step_x = 2;
      if (x >= this->width - 2)
        step_x -= this->width;
      step_y = 2;
      if (y >= this->height - 2)
        step_y -= this->height;
      neighbor = g_fractal_map[(y + step_y) * 256 + x + step_x];

      if (neighbor > height + 14)
        shade_band = 100;
      else if (neighbor > height + 7)
        shade_band = 3 * SHADE_STEPS;
      else if (neighbor < height - 14)
        shade_band = 0;
      else if (neighbor < height - 7)
        shade_band = SHADE_STEPS;
      else
        shade_band = 2 * SHADE_STEPS;

      if (height <= g_terrain_flat_height)
        shade_band = 2 * SHADE_STEPS;
      height_band += shade_band;
      *output++ = height_band;
    }
  }
}

/** Halve every height of the map, keeping it at least 1.
 *  @note DOS VA 0x59642 [asm]. */
void PlanetGlobe::halve_heights()
{
  int i;
  unsigned char *p;

  p = g_fractal_map;
  for (i = 0; i < this->height * this->width; i++) {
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
void PlanetGlobe::crater(short x, short y, short radius, short depth)
{
  int radius2;
  int dy;
  int dx;

  radius2 = radius * radius;
  for (dy = -radius; dy < radius; dy++) {
    for (dx = -radius; dx < radius; dx++) {
      if (dy * dy + dx * dx < radius2)
        g_fractal_map[((dx + y + 100) % this->height << 8) + (x + dy + 100) % this->width] -= 0x10;
    }
  }
}

/** Raise an elliptical mound (twice as wide as high) at (x, y): each pixel inside moves toward the height in
 *  proportion to its closeness to the centre, wrapping at the map edges.
 *  @note DOS VA 0x59767 [asm]. */
void PlanetGlobe::mound(short x, short y, short radius, short height)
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
        p = g_fractal_map + (((y + dy + 100) % this->height << 8) +
                                              (dx + x + 100) % this->width);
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
void PlanetGlobe::erode_walk(short start_x, short start_y, short unused, short steps)
{
  short i;
  short r;
  unsigned short x;
  unsigned short y;

  x = start_x;
  y = start_y;
  for (i = 0; i < steps; i++) {
    if (g_fractal_map[MAP_ROW(y) + x] >= 4)
      g_fractal_map[MAP_ROW(y) + x] -= 4;
    r = rand();
    if ((short)(r & 1))
      x++;
    else if ((short)(r & 2))
      x--;
    if ((short)(r & 4))
      y++;
    else if ((short)(r & 8))
      y--;
    x %= g_fractal_width;
    y %= g_fractal_height;
  }
}

/** Fill count pixels of a height-map row with a value.
 *  @note DOS VA 0x59967 [asm]. */
void fractal_fill_row(short row, short count, short value)
{
  memset(g_fractal_map + MAP_ROW(row), value, count);
}

/** Draw a cratered (kind 'm') surface: the height map is filled with 0xf0, then up to 59 large, 80 middle and 1200
 *  small craters (fractal_crater) are punched in, the work map (+0x308) gets the slope shading (192 plus half the rise
 *  to the pixel two down and right, clamped to 0..255) and fractal_smooth finishes the image.
 *  @note DOS VA 0x5999a [asm]. */
void PlanetGlobe::draw_craters()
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

  g_fractal_map = this->height_map;
  memset(g_fractal_map, CRATER_GROUND, this->height * this->width);
  awayteam_pump(1);
  count = rand() % MOST_BIG_CRATERS;
  for (i = 0; i < count; i++) {
    x = rand() & 0x7fff;
    y = rand() & 0x7fff;
    depth = rand() & 0xff;
    radius = rand() & 0x1f;
    x = x % this->width;
    y = y % this->height;
    this->crater(x, y, radius, depth);
  }
  awayteam_pump(1);
  count = rand() % 0x64;
  for (i = 0; i < MIDDLE_CRATERS; i++) {
    x = rand() & 0x7fff;
    y = rand() & 0x7fff;
    depth = rand() & 0xff;
    radius = rand() & 0xf;
    x = x % this->width;
    y = y % this->height;
    this->crater(x, y, radius, depth);
  }
  count = rand() % SMALL_CRATERS;
  for (i = 0; i < SMALL_CRATERS; i++) {
    x = rand() & 0x7fff;
    y = rand() & 0x7fff;
    depth = (short)rand() & 0xff;
    radius = (short)(rand() % 8);
    x = x % this->width;
    y = y % this->height;
    this->crater(x, y, radius, depth);
  }
  awayteam_pump(1);
  dst = this->work_map;
  src = g_fractal_map;
  for (y = 0; y < this->height; y++) {
    for (x = 0; x < this->width; x++) {
      here = *src++;
      dx = 2;
      if (x >= this->width - 2)
        dx -= this->width;
      dy = 2;
      if (y >= this->height - 2)
        dy -= this->height;
      neighbour = g_fractal_map[MAP_ROW(y + dy) + x + dx];
      rise = neighbour - here;
      if (rise > 0)
        rise >>= 1;
      depth = rise + LIT_FROM_THE_SIDE;
      if (depth > 255)
        depth = 255;
      if (depth < 0)
        depth = 0;
      *dst++ = depth;
    }
  }
  g_fractal_map = this->work_map;
  this->smooth(this->height_map);
}

/** Blur the height map sideways into dst: each pixel is the mean of the samples at x+2, x+1, x and x again
 *  (wrapping; the original reads x twice rather than x-1); the last row is left out.  dst becomes the map.
 *  @note DOS VA 0x59d67 [asm]. */
void PlanetGlobe::blur_rows(unsigned char *dst)
{
  int x;
  int y;
  int x1;
  int sum;
  unsigned char *out;

  out = dst;
  for (y = 0; y < this->height - 1; y++) {
    for (x = 0; x < this->width; x++) {
      x1 = x + 2;
      if (x1 >= this->width)
        x1 -= this->width;
      sum = g_fractal_map[MAP_ROW(y) + x1];
      x1--;
      if (x1 < 0)
        x1 += this->width;
      sum += g_fractal_map[MAP_ROW(y) + x1];
      x1--;
      if (x1 < 0)
        x1 += this->width;
      sum += g_fractal_map[x1 + MAP_ROW(y)];
      if (x1 < 0)
        x1 += this->width;
      sum += g_fractal_map[x1 + MAP_ROW(y)];
      *out++ = sum >> 2;
    }
  }
  g_fractal_map = dst;
}

/** Smooth the height map into dst: each pixel is the average of its 2 x 2 box (wrapping across, not down); the
 *  last row is left out.  dst becomes the current map.
 *  @note DOS VA 0x59eb5 [asm]. */
void PlanetGlobe::smooth(unsigned char *dst)
{
  int x;
  int y;
  int x1;
  int sum;
  unsigned char *out;

  out = dst;
  for (y = 0; y < this->height - 1; y++) {
    for (x = 0; x < this->width; x++) {
      x1 = x;
      sum = g_fractal_map[MAP_ROW(y) + x1];
      sum += g_fractal_map[MAP_ROW(y) + x1 + MAP_WIDTH];
      x1++;
      if (x1 == this->width)
        x1 -= this->width;
      sum += g_fractal_map[MAP_ROW(y) + x1];
      sum += g_fractal_map[x1 + MAP_ROW(y) + MAP_WIDTH];
      *out++ = sum >> 2;
    }
  }
  g_fractal_map = dst;
}

/** Adds the map point `step` columns to the left, round the planet. */
#define ADD_WEST_NEIGHBOUR() \
  sx -= step; \
  if (sx < 0) \
    sx += this->width; \
  sum += row[sx]

/** Streak the height map sideways into dst: each pixel is the average of 8 samples 3 pixels apart leading left
 *  (wrapping); the last row is left out.  dst becomes the current map.
 *  @note DOS VA 0x59fcb [asm]. */
void PlanetGlobe::streak(unsigned char *dst)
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
  for (y = 0; y < this->height - 1; y++) {
    row = g_fractal_map + MAP_ROW(y);
    for (x = 0; x < this->width; x++) {
      sx = x;
      sum = row[sx];
      ADD_WEST_NEIGHBOUR();
      ADD_WEST_NEIGHBOUR();
      ADD_WEST_NEIGHBOUR();
      ADD_WEST_NEIGHBOUR();
      ADD_WEST_NEIGHBOUR();
      ADD_WEST_NEIGHBOUR();
      ADD_WEST_NEIGHBOUR();
      *out++ = sum >> 3;
    }
  }
  g_fractal_map = dst;
}

/** Fills the picture with 24 horizontal bands of random height that run into each other. */
#define DRAW_ROUGH_BANDS() \
  prev = rand() & 0x7f; \
  band = this->height / 0x18; \
  for (y = 0; y < this->height; y += band) { \
    next = rand() & 0x7f; \
    next = (prev * 3 + next) >> 2; \
    for (i = 0; i < band; i++) \
      fractal_fill_row(y + i, this->width, (next * i + (band - i) * prev) / band); \
    prev = next; \
  }

/** Planet class 'b': soft latitude bands.  Rows are filled in bands of height/24, each band a gradient from
 *  the previous band's shade to a new random one; 40 random mounds are raised and the map is blurred
 *  sideways into the work map (+0x308).
 *  @note DOS VA 0x5a182 [asm]. */
void PlanetGlobe::soft_bands()
{
  int x;
  int y;
  int height;
  int i;
  int radius;
  int prev;
  int next;
  int band;

  DRAW_ROUGH_BANDS();
  for (i = 0; i < SHORT_BANDS; i++) {
    x = rand() & 0x7fff;
    y = rand() & 0x7fff;
    height = rand() & 0x7f;
    radius = rand() & 7;
    x %= this->width;
    y %= this->height;
    this->mound(x, y, radius, height);
  }
  this->blur_rows(this->work_map);
}

/** Planet class 'a': latitude bands.  Rows are filled in bands of height/24, each band a gradient from the
 *  previous band's shade to a new random one; then random speckle (density picked at random) is added to
 *  each pixel and the one below it, the map is smoothed, up to 127 random mounds are raised, and the
 *  result is finished by fractal_blur_rows into the second surface (+0x304).
 *  @note DOS VA 0x5a2ff [asm]. */
void PlanetGlobe::banded()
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

  prev = rand() & 0x3f;
  band = this->height / 0x18;
  for (y = 0; y < this->height; y += band) {
    next = rand() & 0x3f;
    next = (prev * 3 + next) >> 2;
    for (i = 0; i < band; i++)
      fractal_fill_row(y + i, this->width, (prev * (band - i) + next * i) / band);
    prev = next;
  }
  p0 = g_fractal_map;
  p1 = g_fractal_map + MAP_WIDTH;
  r = rand();
  r &= 3;
  mask = (1 << r) - 1;
  for (y = 0; y < this->height - 1; y++) {
    for (x = 0; x < this->width; x++) {
      r = rand();
      if ((r & mask) == 0) {
        *p0++ += r & 0x1f;
        *p1++ += r & 0x1f;
      } else {
        p0++;
        p1++;
      }
    }
  }
  this->smooth(this->work_map);
  r = rand();
  r &= 0x7f;
  for (i = 0; i < r; i++) {
    x = rand() & 0x7fff;
    y = rand() & 0x7fff;
    height = rand() & 0x7f;
    radius = rand() & 7;
    x = x % this->width;
    y = y % this->height;
    this->mound(x, y, radius, height);
  }
  this->blur_rows(this->height_map);
}

/** Planet class 'y': eroded bands.  Rows are filled in band gradients as in fractal_soft_bands, then 160
 *  random erosion walks of up to 15 steps are cut and the map is blurred sideways into the surface (+0x304).
 *  @note DOS VA 0x5a569 [asm]. */
void PlanetGlobe::eroded_bands()
{
  int x;
  int y;
  int depth;
  int i;
  int steps;
  int prev;
  int next;
  int band;

  DRAW_ROUGH_BANDS();
  for (i = 0; i < LONG_BANDS; i++) {
    x = rand() & 0x7fff;
    y = rand() & 0x7fff;
    steps = rand() & 0xf;
    depth = rand() & 0x7f;
    x %= this->width;
    y %= this->height;
    this->erode_walk(x, y, depth, steps);
  }
  this->blur_rows(this->height_map);
}

/** Colour a cloud-covered (kind 'c') planet: the height scale is raised by half, a cloud layer is drawn into the work
 *  map (+0x308) with the next seed, the palette becomes 16 bands of 8 shades fading each band's middle colour to white
 *  (fractal_set_color), and every pixel is a dithered height band (x8) plus a dithered cloud shade (0..7), never 0.
 *  @note DOS VA 0x5a6e9 [asm]. */
void PlanetGlobe::draw_clouds()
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
  this->seed++;
  srand(this->seed);
  g_fractal_map = this->work_map;
  this->plasma();
  g_fractal_map = this->height_map;
  for (i = 0; i < PLANET_COLOURS; i++) {
    palette[i * sizeof(PaletteRgb)] = this->palette[i][0];
    palette[i * sizeof(PaletteRgb) + 1] = this->palette[i][1];
    palette[i * sizeof(PaletteRgb) + 2] = this->palette[i][2];
  }
  for (i = 0; i < PLANET_COLOURS; i++) {
    fade = i & (CLOUD_SHADES - 1);
    band = i >> 3;
    red = palette[((band << 3) + 4) * sizeof(PaletteRgb)];
    green = palette[((band << 3) + 4) * sizeof(PaletteRgb) + 1];
    blue = palette[((band << 3) + 4) * sizeof(PaletteRgb) + 2];
    t = 255 - red;
    red += t * fade / (CLOUD_SHADES - 1);
    t = 255 - green;
    green += t * fade / (CLOUD_SHADES - 1);
    t = 255 - blue;
    blue += t * fade / (CLOUD_SHADES - 1);
    this->set_color(i, red, green, blue);
  }
  dst = g_fractal_map;
  heights = this->height_map;
  clouds = this->work_map;
  for (y = 0; y < this->height; y++) {
    for (x = 0; x < this->width; x++) {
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
      *dst = height + cloud;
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
void PlanetGlobe::build_globe_tables()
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

  for (x = 0; x < GLOBE_RADIUS; x++) {
    this->texture_rows[x] = (short *)mem_alloc(120 * sizeof(short), "fract", "..\\astro\\fractal.cpp", 0x7fe);
    if (this->texture_rows[x] == 0)
      return;
  }
  rows = this->surface_rows;
  for (y = -GLOBE_RADIUS; y < 0; y++) {
    row = this->texture_rows[y + GLOBE_RADIUS];
    for (x = -GLOBE_RADIUS; x < GLOBE_RADIUS; x++) {
      fx = x + 0.5;
      fy = y + 0.5;
      if (fx * fx + fy * fy <= (double)(GLOBE_RADIUS * GLOBE_RADIUS)) {
        z = sqrt((double)(GLOBE_RADIUS * GLOBE_RADIUS) - fx * fx - fy * fy);
        lon = atan(fx / z) * 180.0 / PI;
        u = this->width / 360.0 * (lon + 90.0);
        lat = atan(fy / sqrt(z * z + fx * fx)) * 180.0 / PI;
        v = this->height / 180.0 * (lat + 90.0);
        *row++ = u;
        *rows = v;
      } else {
        *row++ = -1;
      }
    }
    rows++;
  }
}

/** Draws one row of the turned globe; the rest of the picture stays. */
#define GLOBE_ROW_OVER() \
  line = this->pixels + (MAP_ROW(row) + 4); \
  for (x = -GLOBE_RADIUS; x < GLOBE_RADIUS; x++) { \
    u = *src++; \
    if (u != -1) { \
      u += this->rotation; \
      u &= 0xff; \
      *dst++ = line[u]; \
    } else { \
      dst++; \
    } \
  }

/** Draws one row of the turned globe; the rest gets the background. */
#define GLOBE_ROW() \
  line = this->pixels + (MAP_ROW(row) + 4); \
  for (x = -GLOBE_RADIUS; x < GLOBE_RADIUS; x++) { \
    u = *src++; \
    if (u != -1) { \
      u += this->rotation; \
      u &= 0xff; \
      *dst++ = line[u]; \
    } else { \
      *dst++ = background; \
    } \
  }

/** Draw the planet as a 120 x 120 globe image (header 120, 120 at the buffer +4 + MAP_BYTES) from its surface map: each
 *  row of the disc maps through its texture offsets (+0x184 rows, -1 = off the globe) into a surface row (+0x1c / +0x92
 *  tables), turned by the rotation (+0x1a).  Off-globe pixels take the background colour, or are left as they are when
 *  the background is 0.  The offset tables are built once (fractal_build_globe_tables, flag +2).
 *  @note DOS VA 0x5abf4 [asm]; astro and astromap call it. */
void PlanetGlobe::render(char background)
{
  short *src;
  char *dst;
  short *rows;
  int y;
  int row;
  unsigned char *line;
  int x;
  int u;

  if (this->tables_built == (char)0) {
    this->build_globe_tables();
    this->tables_built = 1;
  }
  src = (short *)(this->pixels + SURFACE_HEADER + MAP_BYTES);
  *src++ = GLOBE_RADIUS * 2;
  *src++ = GLOBE_RADIUS * 2;
  dst = (char *)src;
  if (background) {
    rows = this->surface_rows;
    for (y = -GLOBE_RADIUS; y < 0; y++) {
      src = this->texture_rows[y + GLOBE_RADIUS];
      row = *rows++;
      GLOBE_ROW();
    }
    rows = &this->surface_rows[GLOBE_RADIUS - 1];
    for (y = 0; y < GLOBE_RADIUS; y++) {
      src = this->texture_rows[GLOBE_RADIUS - 1 - y];
      row = MAP_HEIGHT - *rows--;
      GLOBE_ROW();
    }
  } else {
    rows = this->surface_rows;
    for (y = -GLOBE_RADIUS; y < 0; y++) {
      src = this->texture_rows[y + GLOBE_RADIUS];
      row = *rows++;
      GLOBE_ROW_OVER();
    }
    rows = &this->surface_rows[GLOBE_RADIUS - 1];
    for (y = 0; y < GLOBE_RADIUS; y++) {
      src = this->texture_rows[GLOBE_RADIUS - 1 - y];
      row = MAP_HEIGHT - *rows--;
      GLOBE_ROW_OVER();
    }
  }
}

/** Turn the planet with the clock: its rotation (+0x1a) is the game clock / 16.
 *  @note DOS VA 0x5af40 [asm]. */
void PlanetGlobe::spin()
{
  this->rotation = g_game_clock >> 4;
}

/** Allocate a planet's surface buffer (+0x14): a 256 x 168 image header and 0x10000 bytes.
 *  @note DOS VA 0x5af61 [asm]; astro and astromap call it for the planet at 0x21035c. */
void PlanetGlobe::alloc_surface()
{
  int size;
  short *p;

  size = SURFACE_HEADER + SURFACE_BYTES;
  this->pixels = (unsigned char *)mem_alloc(size, "fract", "..\\astro\\fractal.cpp", 0x8bc);
  p = (short *)this->pixels;
  *p++ = MAP_WIDTH;
  *p++ = MAP_HEIGHT;
}

/** @brief Frees the generator's work buffer.
 *  @note Mac TrekGame.ppc: 0x1183cc.
 *  @note DOS VA 0x5afc1, 61 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 97% identical).
 */
void PlanetGlobe::free_buffer()

{
  if (this->pixels != 0) {
    mem_free(this->pixels,"..\\astro\\fractal.cpp",0x8cf);
    this->pixels = 0;
  }
  return;
}

/** @brief Returns the finished picture inside the work buffer (+4 + MAP_BYTES).
 *  @note DOS VA 0x5affe, 36 bytes. */
unsigned char *PlanetGlobe::image_pixels()

{
  return (unsigned char *)(this->pixels + SURFACE_HEADER + MAP_BYTES);
}

/** @brief Adds an amount to the globe's rotation.
 *  @note DOS VA 0x5b022, 27 bytes. */
void PlanetGlobe::advance_rotation(short amount)

{
  this->depth = this->depth + amount;
  return;
}

/** Remap the planet image (+0x14) from the planet's palette onto the screen palette: each of the 128 planet colours
 *  takes the nearest screen colour by summed RGB distance.  The "colour 0xd stays 0xd" entry is written one past the
 *  128-entry map, over the loop counter, so it has no effect (as the original).
 *  @note DOS VA 0x5b03d [asm]. */
void PlanetGlobe::remap_surface()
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

  for (i = 0; i < PLANET_COLOURS; i++) {
    best_distance = FARTHER_THAN_ANY;
    best = 0;
    p = &g_palette[0].r;
    b = this->palette[i][2];
    g = this->palette[i][1];
    r = this->palette[i][0];
    for (j = 0; j < MAP_WIDTH; j++) {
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
    map[i] = best;
  }
  p = this->pixels + SURFACE_HEADER;
  count = MAP_BYTES;
  map[PIXEL_OUTSIDE] = COLOR_BACKDROP;
  for (i = 0; i < count; i++)
    *p++ = map[*p];
}

/** @brief Returns 0: the palette is set without a fade.
 *  @note DOS VA 0x5b1f0, 26 bytes. */
bool fractal_no_fade(void)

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

/** Angles: 0x4000 is a full turn. */
#define QUARTER_TURN 0x1000
#define HALF_TURN 0x2000
#define THREE_QUARTER_TURN 0x3000
#define FULL_TURN 0x4000
extern float g_quarter_sine[QUARTER_TURN + 1];   /**< DOS 0x15c4f4: the cosine over a quarter turn (0x1000 steps), from 1 to 0 */

/** Sine and cosine of an angle (0x4000 = a full turn) from the quarter-wave table, by quadrant.
 *  @note DOS VA 0x5b2fa [asm]. */
void fractal_sin_cos(float *sine, float *cosine, short angle)
{
  angle &= ANGLE_MASK;
  if ((short)(angle & QUARTER_TURN)) {
    if ((short)(angle & HALF_TURN)) {
      *sine = -g_quarter_sine[angle - THREE_QUARTER_TURN];
      *cosine = g_quarter_sine[FULL_TURN - angle];
    } else {
      *sine = g_quarter_sine[angle - QUARTER_TURN];
      *cosine = -g_quarter_sine[HALF_TURN - angle];
    }
  } else if ((short)(angle & HALF_TURN)) {
    *sine = -g_quarter_sine[THREE_QUARTER_TURN - angle];
    *cosine = -g_quarter_sine[angle - HALF_TURN];
  } else {
    *sine = g_quarter_sine[QUARTER_TURN - angle];
    *cosine = g_quarter_sine[angle];
  }
}

/** out = v x m for a row vector and a 3 x 3 matrix (row-major).
 *  @note DOS VA 0x5b3ec [asm]. */
void fractal_vec_mul_matrix(Vec3f *out, Vec3f *v, float *m)
{
  out->x = v->y * m[3] + v->x * m[0] + v->z * m[6];
  out->y = v->y * m[4] + v->x * m[1] + v->z * m[7];
  out->z = v->y * m[5] + v->x * m[2] + v->z * m[8];
}

/** An arctangent approximation for 0 <= a, b: the angle of (b, a) in 0..0x1000 (an eighth of a turn each side of the
 *  diagonal), from a / b with a quadratic correction.
 *  @note DOS VA 0x5b482 [asm]. */
short fractal_atan(int a, int b)
{
  int angle;

  if (a < b) {
    angle = (a << TURN_BITS) / b;
    angle += (FULL_TURN - angle) * angle / ATAN_BEND;
    angle >>= 3;
  } else {
    angle = (b << TURN_BITS) / a;
    angle += (FULL_TURN - angle) * angle / ATAN_BEND;
    angle = QUARTER_TURN - (angle >> 3);
  }
  return angle;
}

short fractal_atan(int a, int b);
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
      return 2 * QUARTER_TURN;
    else
      return 0;
  } else if (y == 0) {
    if (x < 0)
      return 3 * QUARTER_TURN;
    else
      return QUARTER_TURN;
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
        return 2 * QUARTER_TURN;
      else
        return 0;
    } else {
      if (xneg) {
        if (yneg)
          angle += HALF_TURN;
        else
          angle = FULL_TURN - angle;
      } else if (yneg) {
        angle += QUARTER_TURN;
      }
      return angle;
    }
  }
}

/** A point on a sphere: radius, longitude a and latitude b (0x4000 a turn) to x, y, z.
 *  @note DOS VA 0x5b60f [asm]. */
void fractal_sphere_point(Vec3f *v, short radius, short a, short b)
{
  float ring;
  float sin_b;
  float cos_b;
  float sin_a;
  float cos_a;

  fractal_sin_cos(&sin_a, &cos_a, a);
  fractal_sin_cos(&sin_b, &cos_b, b);
  v->z = radius * sin_b;
  ring = radius * cos_b;
  v->x = sin_a * ring;
  v->y = cos_a * ring;
}

/* ---- the globals that this module owns ---- */
/** A preset planet palette: 128 RGB colours. */
static unsigned char planet_palette_0[384] = {
    60, 60, 60, 72, 60, 60, 84, 56, 56, 96, 52, 52, 108, 48, 48, 120, 44, 44, 132, 40, 40, 144, 36, 36,
    156, 32, 32, 168, 28, 28, 180, 24, 24, 196, 20, 20, 208, 16, 16, 220, 12, 12, 232, 8, 8, 244, 4, 4,
    252, 4, 0, 252, 20, 0, 252, 36, 0, 252, 52, 0, 252, 68, 0, 252, 84, 0, 252, 100, 0, 252, 116, 0,
    252, 132, 0, 252, 148, 0, 252, 164, 0, 252, 180, 0, 252, 196, 0, 252, 212, 0, 252, 228, 0, 252, 244, 0,
    252, 252, 4, 252, 252, 20, 252, 252, 36, 252, 252, 52, 252, 252, 68, 252, 252, 84, 252, 252, 100, 252, 252, 116,
    252, 252, 132, 252, 252, 148, 252, 252, 164, 252, 252, 180, 252, 252, 196, 252, 252, 212, 252, 252, 228, 252, 252, 244,
    252, 252, 252, 252, 248, 244, 252, 244, 236, 252, 240, 228, 252, 236, 220, 252, 232, 212, 252, 228, 204, 252, 224, 196,
    252, 220, 188, 252, 216, 180, 252, 212, 172, 252, 208, 164, 252, 204, 156, 252, 200, 148, 252, 196, 140, 252, 192, 132,
    252, 184, 124, 252, 180, 116, 252, 176, 108, 252, 172, 100, 252, 168, 92, 252, 164, 84, 252, 160, 76, 252, 156, 68,
    252, 152, 60, 252, 148, 52, 252, 144, 44, 252, 140, 36, 252, 136, 28, 252, 132, 20, 252, 128, 12, 252, 124, 4,
    252, 120, 0, 252, 112, 0, 252, 104, 0, 252, 96, 0, 252, 88, 0, 252, 80, 0, 252, 72, 0, 252, 64, 0,
    252, 60, 0, 252, 52, 0, 252, 44, 0, 252, 36, 0, 252, 28, 0, 252, 20, 0, 252, 12, 0, 252, 4, 0,
    252, 0, 0, 244, 0, 0, 240, 0, 0, 232, 0, 0, 228, 0, 0, 224, 0, 0, 216, 0, 0, 212, 0, 0,
    204, 0, 0, 200, 0, 0, 192, 0, 0, 188, 0, 0, 184, 0, 0, 176, 0, 0, 172, 0, 0, 164, 0, 0,
    160, 0, 0, 152, 4, 4, 144, 8, 8, 140, 12, 12, 132, 16, 16, 124, 20, 20, 120, 24, 24, 112, 28, 28,
    104, 32, 32, 100, 36, 36, 92, 40, 40, 84, 44, 44, 80, 48, 48, 72, 52, 52, 64, 56, 56, 60, 60, 60,
};
/** A preset planet palette: 128 RGB colours. */
static unsigned char planet_palette_1[384] = {
    0, 0, 168, 4, 8, 172, 4, 16, 172, 8, 24, 176, 12, 32, 176, 16, 40, 184, 20, 48, 184, 24, 56, 192,
    28, 64, 192, 32, 72, 200, 36, 80, 200, 40, 88, 208, 44, 96, 208, 48, 104, 216, 52, 112, 216, 56, 120, 224,
    60, 128, 224, 64, 136, 232, 68, 136, 232, 68, 144, 232, 72, 152, 240, 76, 160, 240, 80, 168, 248, 84, 176, 248,
    40, 124, 0, 44, 124, 0, 44, 124, 4, 44, 128, 4, 48, 128, 4, 48, 128, 8, 48, 132, 8, 52, 132, 8,
    56, 132, 12, 60, 132, 12, 60, 136, 12, 60, 136, 16, 60, 140, 16, 64, 140, 16, 64, 140, 20, 64, 144, 20,
    68, 144, 20, 68, 144, 24, 72, 148, 24, 72, 152, 28, 76, 152, 32, 80, 156, 32, 80, 160, 36, 84, 160, 40,
    88, 164, 40, 88, 168, 44, 92, 168, 48, 96, 172, 48, 96, 176, 52, 100, 176, 56, 100, 180, 56, 104, 184, 60,
    108, 184, 64, 108, 188, 68, 112, 188, 72, 112, 192, 76, 116, 196, 76, 120, 196, 80, 120, 200, 84, 124, 204, 84,
    128, 204, 88, 128, 208, 92, 132, 212, 92, 136, 212, 96, 136, 216, 100, 140, 220, 100, 144, 220, 104, 144, 224, 108,
    148, 228, 108, 152, 228, 108, 156, 228, 108, 164, 228, 108, 168, 228, 108, 172, 228, 108, 176, 228, 108, 180, 228, 108,
    184, 228, 108, 188, 228, 108, 196, 228, 108, 200, 228, 108, 204, 228, 108, 208, 228, 108, 212, 228, 108, 220, 228, 108,
    224, 228, 108, 228, 228, 108, 232, 228, 108, 232, 228, 104, 232, 228, 100, 232, 228, 96, 232, 224, 92, 232, 220, 88,
    232, 216, 80, 232, 212, 76, 232, 204, 72, 232, 200, 68, 232, 200, 64, 232, 196, 60, 232, 192, 56, 232, 188, 52,
    232, 184, 48, 232, 180, 44, 232, 176, 44, 232, 176, 40, 232, 172, 40, 232, 168, 36, 228, 164, 32, 228, 160, 32,
    224, 156, 28, 224, 152, 24, 220, 148, 20, 220, 140, 16, 216, 132, 16, 216, 124, 8, 128, 128, 128, 252, 252, 252,
    252, 252, 252, 252, 252, 252, 252, 252, 252, 192, 192, 192, 252, 252, 252, 252, 252, 252, 252, 252, 252, 252, 252, 252,
};
/** A preset planet palette: 128 RGB colours. */
static unsigned char planet_palette_2[384] = {
    144, 255, 216, 150, 255, 216, 156, 255, 216, 162, 255, 216, 168, 255, 216, 174, 255, 216, 180, 255, 216, 186, 255, 216,
    191, 255, 216, 197, 255, 216, 202, 255, 216, 207, 255, 216, 212, 255, 216, 216, 255, 216, 221, 255, 216, 225, 255, 216,
    229, 255, 216, 232, 255, 216, 236, 255, 216, 239, 255, 216, 242, 255, 216, 245, 255, 216, 247, 255, 216, 249, 255, 216,
    251, 255, 216, 252, 255, 216, 253, 255, 216, 254, 255, 216, 255, 255, 216, 255, 255, 216, 255, 255, 216, 255, 255, 216,
    254, 255, 216, 253, 255, 216, 252, 255, 216, 250, 255, 216, 248, 255, 216, 246, 255, 216, 243, 255, 216, 241, 255, 216,
    238, 255, 216, 234, 255, 216, 231, 255, 216, 227, 255, 216, 223, 255, 216, 218, 255, 216, 214, 255, 216, 209, 255, 216,
    204, 255, 216, 199, 255, 216, 194, 255, 216, 189, 255, 216, 183, 255, 216, 177, 255, 216, 171, 255, 216, 165, 255, 216,
    159, 255, 216, 153, 255, 216, 147, 255, 216, 141, 255, 216, 135, 255, 216, 128, 255, 216, 122, 255, 216, 116, 255, 216,
    109, 255, 216, 103, 255, 216, 97, 255, 216, 91, 255, 216, 85, 255, 216, 79, 255, 216, 73, 255, 216, 68, 255, 216,
    62, 255, 216, 57, 255, 216, 52, 255, 216, 47, 255, 216, 42, 255, 216, 38, 255, 216, 33, 255, 216, 29, 255, 216,
    25, 255, 216, 22, 255, 216, 18, 255, 216, 15, 255, 216, 12, 255, 216, 10, 255, 216, 8, 255, 216, 6, 255, 216,
    4, 255, 216, 2, 255, 216, 1, 255, 216, 1, 255, 216, 0, 255, 216, 0, 255, 216, 0, 255, 216, 1, 255, 216,
    1, 255, 216, 2, 255, 216, 4, 255, 216, 6, 255, 216, 8, 255, 216, 10, 255, 216, 12, 255, 216, 15, 255, 216,
    18, 255, 216, 22, 255, 216, 25, 255, 216, 29, 255, 216, 33, 255, 216, 38, 255, 216, 42, 255, 216, 47, 255, 216,
    52, 255, 216, 57, 255, 216, 62, 255, 216, 68, 255, 216, 73, 255, 216, 79, 255, 216, 85, 255, 216, 91, 255, 216,
    97, 255, 216, 103, 255, 216, 109, 255, 216, 116, 255, 216, 122, 255, 216, 128, 255, 216, 135, 255, 216, 141, 255, 216,
};
/** A preset planet palette: 128 RGB colours. */
static unsigned char planet_palette_3[384] = {
    0, 0, 0, 0, 0, 12, 0, 0, 24, 0, 0, 36, 0, 0, 48, 0, 0, 64, 0, 0, 76, 0, 0, 88,
    0, 0, 100, 0, 0, 116, 0, 0, 128, 0, 0, 140, 0, 0, 152, 0, 0, 164, 0, 0, 180, 0, 0, 192,
    0, 4, 200, 0, 16, 204, 0, 28, 208, 0, 40, 208, 0, 56, 212, 0, 68, 216, 0, 80, 220, 0, 92, 224,
    0, 104, 224, 0, 116, 228, 0, 128, 232, 0, 140, 236, 0, 156, 240, 0, 168, 240, 0, 180, 244, 0, 192, 248,
    4, 200, 252, 20, 204, 252, 36, 208, 252, 52, 208, 252, 68, 212, 252, 84, 216, 252, 100, 220, 252, 116, 224, 252,
    132, 224, 252, 148, 228, 252, 164, 232, 252, 180, 236, 252, 196, 240, 252, 212, 240, 252, 228, 244, 252, 244, 248, 252,
    248, 252, 252, 240, 252, 252, 228, 252, 252, 216, 252, 252, 208, 252, 252, 196, 252, 252, 184, 252, 252, 176, 252, 252,
    164, 252, 252, 156, 252, 252, 144, 252, 252, 132, 252, 252, 124, 252, 252, 112, 252, 252, 100, 252, 252, 92, 252, 252,
    80, 252, 252, 72, 252, 252, 60, 252, 252, 48, 252, 252, 40, 252, 252, 28, 252, 252, 16, 252, 252, 8, 252, 252,
    0, 248, 252, 0, 240, 252, 0, 228, 252, 0, 216, 252, 0, 208, 252, 0, 196, 252, 0, 184, 252, 0, 176, 252,
    0, 164, 252, 0, 156, 252, 0, 144, 252, 0, 132, 252, 0, 124, 252, 0, 112, 252, 0, 100, 252, 0, 92, 252,
    0, 80, 252, 0, 72, 252, 0, 60, 252, 0, 48, 252, 0, 40, 252, 0, 28, 252, 0, 16, 252, 0, 8, 252,
    0, 0, 248, 0, 0, 240, 0, 0, 232, 0, 0, 224, 0, 0, 216, 0, 0, 208, 0, 0, 200, 0, 0, 192,
    0, 0, 184, 0, 0, 176, 0, 0, 168, 0, 0, 160, 0, 0, 152, 0, 0, 144, 0, 0, 136, 0, 0, 128,
    0, 0, 120, 0, 0, 112, 0, 0, 104, 0, 0, 96, 0, 0, 88, 0, 0, 80, 0, 0, 72, 0, 0, 64,
    0, 0, 56, 0, 0, 48, 0, 0, 40, 0, 0, 32, 0, 0, 24, 0, 0, 16, 0, 0, 8, 0, 0, 0,
};
/** A preset planet palette: 128 RGB colours. */
static unsigned char planet_palette_4[384] = {
    0, 0, 0, 0, 12, 0, 0, 24, 0, 0, 36, 0, 0, 48, 0, 0, 64, 0, 0, 76, 0, 0, 88, 0,
    0, 100, 0, 0, 116, 0, 0, 128, 0, 0, 140, 0, 0, 152, 0, 0, 164, 0, 0, 180, 0, 0, 192, 0,
    0, 200, 4, 0, 204, 16, 0, 208, 28, 0, 208, 40, 0, 212, 56, 0, 216, 68, 0, 220, 80, 0, 224, 92,
    0, 224, 104, 0, 228, 116, 0, 232, 128, 0, 236, 140, 0, 240, 156, 0, 240, 168, 0, 244, 180, 0, 248, 192,
    4, 252, 200, 20, 252, 204, 36, 252, 208, 52, 252, 208, 68, 252, 212, 84, 252, 216, 100, 252, 220, 116, 252, 224,
    132, 252, 224, 148, 252, 228, 164, 252, 232, 180, 252, 236, 196, 252, 240, 212, 252, 240, 228, 252, 244, 244, 252, 248,
    248, 252, 252, 240, 252, 252, 228, 252, 252, 216, 252, 252, 208, 252, 252, 196, 252, 252, 184, 252, 252, 176, 252, 252,
    164, 252, 252, 156, 252, 252, 144, 252, 252, 132, 252, 252, 124, 252, 252, 112, 252, 252, 100, 252, 252, 92, 252, 252,
    80, 252, 252, 72, 252, 252, 60, 252, 252, 48, 252, 252, 40, 252, 252, 28, 252, 252, 16, 252, 252, 8, 252, 252,
    0, 252, 248, 0, 252, 240, 0, 252, 228, 0, 252, 216, 0, 252, 208, 0, 252, 196, 0, 252, 184, 0, 252, 176,
    0, 252, 164, 0, 252, 156, 0, 252, 144, 0, 252, 132, 0, 252, 124, 0, 252, 112, 0, 252, 100, 0, 252, 92,
    0, 252, 80, 0, 252, 72, 0, 252, 60, 0, 252, 48, 0, 252, 40, 0, 252, 28, 0, 252, 16, 0, 252, 8,
    0, 248, 0, 0, 240, 0, 0, 232, 0, 0, 224, 0, 0, 216, 0, 0, 208, 0, 0, 200, 0, 0, 192, 0,
    0, 184, 0, 0, 176, 0, 0, 168, 0, 0, 160, 0, 0, 152, 0, 0, 144, 0, 0, 136, 0, 0, 128, 0,
    0, 120, 0, 0, 112, 0, 0, 104, 0, 0, 96, 0, 0, 88, 0, 0, 80, 0, 0, 72, 0, 0, 64, 0,
    0, 56, 0, 0, 48, 0, 0, 40, 0, 0, 32, 0, 0, 24, 0, 0, 16, 0, 0, 8, 0, 0, 0, 0,
};
/** A preset planet palette: 128 RGB colours. */
static unsigned char planet_palette_5[384] = {
    0, 0, 0, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168,
    0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168,
    0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168,
    0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168,
    0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168,
    0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168, 0, 0, 168,
    0, 0, 168, 0, 0, 168, 64, 90, 0, 64, 89, 0, 64, 87, 0, 64, 85, 0, 64, 83, 0, 64, 81, 0,
    64, 79, 0, 64, 77, 0, 64, 75, 0, 64, 73, 0, 64, 71, 0, 64, 69, 0, 64, 67, 0, 64, 65, 0,
    64, 63, 0, 64, 61, 0, 64, 59, 0, 64, 57, 0, 64, 55, 0, 64, 53, 0, 64, 51, 0, 64, 49, 0,
    64, 47, 0, 64, 45, 0, 64, 43, 0, 64, 41, 0, 64, 39, 0, 64, 37, 0, 64, 35, 0, 64, 33, 0,
    64, 31, 0, 64, 29, 0, 64, 27, 0, 64, 25, 0, 64, 23, 0, 64, 21, 0, 64, 19, 0, 64, 17, 0,
    64, 16, 0, 64, 15, 0, 64, 14, 0, 64, 13, 0, 64, 12, 0, 64, 11, 0, 64, 10, 0, 64, 9, 0,
    64, 8, 0, 64, 7, 0, 64, 6, 0, 64, 5, 0, 64, 4, 0, 64, 3, 0, 64, 2, 0, 64, 1, 0,
    64, 0, 0, 200, 200, 255, 200, 200, 255, 205, 205, 255, 205, 205, 255, 210, 210, 255, 210, 210, 255, 215, 215, 255,
    215, 215, 255, 220, 220, 255, 220, 220, 255, 225, 225, 255, 225, 225, 255, 230, 230, 255, 230, 230, 255, 235, 235, 255,
    235, 235, 255, 240, 240, 255, 240, 240, 255, 245, 245, 255, 245, 245, 255, 250, 250, 255, 250, 250, 255, 255, 255, 255,
};
/** A preset planet palette: 128 RGB colours. */
static unsigned char planet_palette_6[384] = {
    0, 84, 168, 0, 84, 168, 0, 84, 168, 0, 84, 168, 0, 84, 168, 0, 84, 168, 0, 84, 168, 0, 80, 168,
    0, 80, 168, 0, 80, 172, 0, 80, 172, 0, 76, 176, 0, 76, 176, 0, 76, 180, 0, 76, 180, 0, 72, 180,
    0, 72, 184, 0, 72, 184, 0, 68, 188, 0, 68, 188, 0, 68, 192, 0, 64, 192, 0, 64, 192, 0, 64, 196,
    0, 60, 196, 0, 60, 200, 0, 56, 200, 0, 56, 204, 0, 52, 204, 0, 52, 204, 0, 52, 208, 0, 48, 208,
    0, 48, 212, 0, 44, 212, 0, 44, 216, 0, 40, 216, 0, 40, 216, 0, 36, 220, 0, 36, 220, 0, 32, 224,
    0, 32, 224, 0, 28, 228, 0, 28, 228, 0, 24, 228, 0, 20, 232, 0, 20, 232, 0, 16, 236, 0, 16, 236,
    0, 12, 240, 0, 8, 240, 0, 8, 240, 0, 4, 244, 0, 4, 244, 0, 0, 248, 0, 0, 248, 0, 0, 252,
    4, 16, 252, 8, 36, 252, 16, 56, 252, 20, 76, 252, 28, 96, 252, 36, 112, 252, 40, 132, 252, 48, 144, 252,
    56, 160, 252, 60, 176, 252, 68, 188, 252, 76, 204, 252, 80, 216, 252, 88, 224, 252, 96, 236, 252, 100, 244, 252,
    108, 252, 248, 116, 252, 240, 120, 252, 232, 128, 252, 224, 136, 252, 220, 140, 252, 216, 148, 252, 208, 156, 252, 208,
    160, 252, 204, 168, 252, 204, 176, 252, 204, 180, 252, 204, 188, 252, 204, 196, 252, 204, 200, 252, 208, 208, 252, 212,
    216, 252, 216, 204, 248, 204, 196, 240, 192, 188, 236, 184, 184, 232, 172, 176, 228, 164, 172, 224, 152, 164, 220, 144,
    160, 216, 136, 156, 212, 128, 152, 208, 116, 152, 204, 108, 148, 196, 100, 144, 192, 96, 144, 188, 88, 144, 184, 80,
    140, 180, 72, 140, 176, 64, 140, 172, 60, 140, 168, 52, 140, 164, 44, 140, 160, 40, 140, 152, 36, 140, 148, 28,
    140, 144, 24, 140, 140, 20, 136, 132, 12, 132, 124, 8, 128, 112, 4, 124, 104, 4, 120, 96, 0, 116, 88, 0,
    112, 84, 0, 112, 80, 0, 112, 76, 0, 112, 72, 0, 108, 68, 0, 108, 64, 0, 108, 60, 0, 108, 60, 0,
};
/** A preset planet palette: 128 RGB colours. */
static unsigned char planet_palette_7[384] = {
    108, 160, 208, 104, 156, 204, 100, 152, 204, 96, 148, 200, 92, 144, 200, 88, 140, 196, 84, 136, 196, 80, 136, 192,
    76, 132, 192, 72, 128, 188, 68, 124, 188, 68, 120, 184, 64, 116, 184, 60, 112, 180, 56, 108, 180, 52, 104, 180,
    52, 104, 176, 48, 100, 176, 44, 96, 172, 40, 92, 172, 40, 88, 168, 36, 84, 168, 32, 80, 164, 28, 76, 164,
    28, 76, 160, 24, 72, 160, 20, 68, 156, 20, 64, 156, 16, 60, 152, 16, 60, 152, 12, 56, 148, 8, 52, 148,
    8, 48, 144, 4, 44, 144, 4, 44, 144, 4, 40, 140, 0, 36, 140, 0, 32, 136, 0, 32, 136, 0, 32, 136,
    0, 36, 140, 0, 40, 140, 4, 48, 144, 4, 52, 148, 4, 60, 152, 8, 64, 156, 8, 72, 160, 12, 76, 164,
    16, 84, 168, 16, 88, 172, 20, 96, 176, 24, 104, 180, 24, 108, 180, 28, 116, 184, 32, 124, 188, 36, 132, 192,
    36, 136, 196, 40, 144, 200, 44, 152, 204, 48, 160, 208, 52, 164, 212, 56, 172, 216, 60, 180, 216, 64, 188, 220,
    68, 192, 224, 72, 200, 228, 76, 208, 232, 80, 216, 236, 84, 220, 240, 88, 228, 244, 92, 236, 248, 100, 244, 252,
    108, 252, 248, 116, 252, 240, 112, 252, 228, 112, 252, 216, 112, 252, 204, 112, 252, 192, 112, 252, 180, 108, 252, 168,
    108, 252, 152, 108, 252, 140, 108, 252, 128, 104, 252, 116, 108, 252, 104, 120, 252, 104, 132, 252, 104, 144, 252, 104,
    144, 248, 100, 148, 248, 96, 152, 248, 92, 156, 248, 88, 156, 244, 88, 160, 244, 84, 164, 244, 80, 168, 244, 76,
    172, 240, 76, 176, 240, 72, 180, 240, 68, 188, 240, 68, 192, 236, 64, 196, 236, 60, 200, 236, 56, 204, 236, 56,
    212, 232, 52, 216, 232, 48, 220, 232, 48, 228, 232, 44, 228, 228, 40, 228, 220, 40, 228, 212, 36, 228, 204, 32,
    224, 196, 32, 224, 188, 28, 224, 180, 24, 224, 172, 24, 220, 164, 20, 220, 152, 20, 220, 144, 16, 220, 136, 12,
    216, 128, 12, 216, 120, 8, 216, 108, 4, 216, 100, 4, 212, 92, 4, 212, 80, 0, 212, 72, 0, 212, 64, 0,
};
float g_fractal_scale = 2.0f;
unsigned char *g_planet_palettes[8] = {(unsigned char *)planet_palette_0, (unsigned char *)planet_palette_1,
    (unsigned char *)planet_palette_2, (unsigned char *)planet_palette_3, (unsigned char *)planet_palette_5,
    (unsigned char *)planet_palette_4, (unsigned char *)planet_palette_6, (unsigned char *)planet_palette_7};
/** How planets look: 16 looks for each PlanetClass; the third digit of the planet's picture number picks one (PICTURE_SYSTEM).  The kinds:
 *  's' and 'c' clouds over a plasma (generate changes 's' into 'c'), 'n' a plasma, 'm' craters, 'b' soft bands, 'a' bands, 'y' worn bands.
 *  The two colours count only where the palette is 8000 (DETAIL_HUE_RAMP); other rows name a palette of g_planet_palettes. */
PlanetLook g_planet_classes[256] = {
    /* palette, unused, kind, height scale, from hue, saturation, brightness, to hue, saturation, brightness */
    /* CLASS_A */
    {8000, '0', 'b',    12.375, 160, 240, 128, 200, 255},      /* 0 */
    {8000, '2', 'a',  7.285156,  76, 186, 149, 109, 172, 222}, /* 1 */
    {8000, '6', 'a',  5.174316,  77,  22,  25, 112, 137, 100}, /* 2 */
    {8000, '0', 'y',  1.935791, 200, 249,   3, 260, 175, 104}, /* 3 */
    {8000, '2', 'b',  8.473633, 230, 192,   0, 283,  48, 111}, /* 4 */
    {8000, '4', 'y',  1.909668, 123,   4,  44, 152, 187, 169}, /* 5 */
    {8000, '6', 'a',  1.023926,  50, 136, 207,  53, 180, 234}, /* 6 */
    {8000, '0', 'y', 17.465332,  93, 168, 156, 148, 158, 219}, /* 7 */
    {8000, '2', 'b',  1.989746,   5, 190, 174,  31, 199, 197}, /* 8 */
    {8000, '4', 'a',  1.237793, 132,  26,  11, 220, 137, 125}, /* 9 */
    {8000, '6', 'a',  1.794678, 168,  73,  41, 172, 137, 248}, /* 10 */
    {8000, '0', 'y',  1.561523,  20,   3, 168, 176, 145, 207}, /* 11 */
    {8000, '2', 'b',  1.899658, 203, 194,  43, 227, 187, 131}, /* 12 */
    {8000, '4', 'y',  1.302734, 114, 204,  54, 317, 204, 180}, /* 13 */
    {8000, '6', 'a',  1.621338, 199,  40, 176, 355,  16, 183}, /* 14 */
    {8000, '4', 'y',  1.402734,   0, 204,  54,   0, 204, 180}, /* 15 */
    /* CLASS_B */
    {8000, '0', 'a',  1.469239, 207, 235,  10, 437, 142, 174}, /* 0 */
    {8000, '2', 'y',  1.910889,  55, 100,  58,  55, 188, 136}, /* 1 */
    {8000, '4', 'b',  1.787598, 185, 163, 205, 275, 243, 250}, /* 2 */
    {8000, '6', 'y',  1.067627, 143,  53, 182, 352,  97, 248}, /* 3 */
    {8000, '0', 'a',  1.334961,  11,   7,  15, 227,   0, 153}, /* 4 */
    {8000, '2', 'a',  7.083008,   0, 235,  10,  20, 242, 234}, /* 5 */
    {8000, '4', 'b', 15.150879,  10, 195,  28,  30, 188, 234}, /* 6 */
    {8000, '6', 'y', 11.273926,  20, 223, 205,  40, 243, 250}, /* 7 */
    {8000, '0', 'a',  2.532227, 160, 253,  82, 165, 222, 234}, /* 8 */
    {8000, '2', 'y',  1.709473, 180, 150,  15, 185, 180, 253}, /* 9 */
    {8000, '4', 'b',  1.875977,  11,   7,  15, 227,   0, 153}, /* 10 */
    {8000, '6', 'y',   1.92334,   0, 235,  10,  20, 242, 234}, /* 11 */
    {8000, '0', 'a',  1.806641,  10, 195,  28,  30, 188, 234}, /* 12 */
    {8000, '2', 'y',  2.258301,  20, 223, 205,  40, 243},      /* 13 */
    {8000, '4', 'b',   1.84375, 160, 253, 182, 165, 222, 234}, /* 14 */
    {8000, '6', 'a',  1.647461, 180, 150,  15, 185, 180, 253}, /* 15 */
    /* CLASS_C */
    {   0, '0', 'n',   6.40332},                               /* 0 */
    {8000, '2', 'n',  1.101318, 187, 235,  10, 437, 142, 174}, /* 1 */
    {   2, '4', 'n',  5.160645},                               /* 2 */
    {   3, '6', 'n',  5.583008},                               /* 3 */
    {   0, '0', 'c',  1.262451},                               /* 4 */
    {   5, '2', 'c',   8.59082},                               /* 5 */
    {   2, '4', 'c',  1.494141},                               /* 6 */
    {   3, '6', 'c',  1.616943},                               /* 7 */
    {8000, '0', 's',  4.132813,  55,  50,  58,  85, 188, 156}, /* 8 */
    {8000, '2', 's',   7.10791, 195, 163, 205, 305, 243,  80}, /* 9 */
    {   2, '4', 's',  3.368164},                               /* 10 */
    {   3, '6', 's',  3.437012},                               /* 11 */
    {   5, '0', 'b',  1.837402},                               /* 12 */
    {8000, '2', 'b',  1.563965,   0,  53, 182, 120,  97, 248}, /* 13 */
    {   2, '4', 'a', 16.439941},                               /* 14 */
    {   3, '6', 'a', 17.643555},                               /* 15 */
    /* CLASS_D */
    {   6, '0', 'n',  9.352539},                               /* 0 */
    {   4, '2', 'n',  5.373535},                               /* 1 */
    {   2, '4', 'n', 10.004395},                               /* 2 */
    {   3, '6', 'n',  1.617676},                               /* 3 */
    {   0, '0', 'c',  8.446777},                               /* 4 */
    {   5, '2', 'c',  1.307373},                               /* 5 */
    {   2, '4', 'c', 16.962402},                               /* 6 */
    {   3, '6', 'c',   3.14917},                               /* 7 */
    {   0, '0', 's',   1.94751},                               /* 8 */
    {   5, '2', 's',  7.859375},                               /* 9 */
    {   2, '4', 's', 15.114258},                               /* 10 */
    {   3, '6', 's',  11.22483},                               /* 11 */
    {   6, '0', 'b', 6.5738594},                               /* 12 */
    {   6, '2', 'b', 4.7395874},                               /* 13 */
    {   2, '4', 'a', 1.1923835},                               /* 14 */
    {   3, '6', 'a', 15.226563},                               /* 15 */
    /* CLASS_E */
    {8000, '0', 'n',  2.741211,   4, 126,  28, 236,   3,  85}, /* 0 */
    {8000, '2', 'n', 16.659668, 138,  96, 155, 213, 128, 226}, /* 1 */
    {8000, '4', 'n',  1.221924,  79,  83,   0, 136,  83, 232}, /* 2 */
    {8000, '6', 'n',   1.33374,  40, 201,  22, 229, 101,  80}, /* 3 */
    {8000, '0', 'c',   6.77832,  65, 253,  43, 178, 172, 190}, /* 4 */
    {8000, '2', 'c',  6.666992,  16,   8, 159, 156, 141, 182}, /* 5 */
    {8000, '4', 'c', 13.129395, 237, 244,  97, 240, 212, 176}, /* 6 */
    {8000, '6', 'c',  7.338379,  21,  87, 118,  22, 153, 238}, /* 7 */
    {8000, '0', 's',   3.92334, 131, 251,  48, 178, 161,  87}, /* 8 */
    {8000, '2', 's',  3.038818,  19,  65,  24, 106, 126, 189}, /* 9 */
    {8000, '4', 's',  5.041016, 203, 189, 104, 240, 231, 225}, /* 10 */
    {8000, '6', 's', 16.166504,  43, 195,  27,  77, 194, 182}, /* 11 */
    {8000, '0', 'b',  1.136719, 210, 109,  72, 220, 214,  90}, /* 12 */
    {8000, '2', 'b', 15.243652, 121, 168,  15, 240, 114, 108}, /* 13 */
    {8000, '4', 'b', 12.790039,  47,  17,  68,  56,   2, 109}, /* 14 */
    {8000, '6', 'b', 3.7485693, 215, 219, 200, 230,   0, 248}, /* 15 */
    /* CLASS_F */
    {   0, '0', 'n',  6.974609},                               /* 0 */
    {   4, '2', 'n',  1.283203},                               /* 1 */
    {   2, '4', 'n',  1.427979},                               /* 2 */
    {   3, '6', 'n',  1.991455},                               /* 3 */
    {   6, '0', 'c',  1.491943},                               /* 4 */
    {   5, '2', 'c',  6.628906},                               /* 5 */
    {   2, '4', 'c',  1.616699},                               /* 6 */
    {   3, '6', 'c',  1.147705},                               /* 7 */
    {   0, '0', 's',  1.412598},                               /* 8 */
    {   6, '2', 's',   7.02832},                               /* 9 */
    {   2, '4', 's',     6.125},                               /* 10 */
    {   3, '6', 's',  6.505859},                               /* 11 */
    {   5, '0', 'a',  1.587646},                               /* 12 */
    {   1, '2', 'a',   3.26416},                               /* 13 */
    {   6, '4', 'b', 17.394531},                               /* 14 */
    {   3, '6', 'b',  6.271484},                               /* 15 */
    /* CLASS_G */
    {   0, '0', 'n',  8.148926},                               /* 0 */
    {   6, '2', 'n',  2.146484},                               /* 1 */
    {   4, '4', 'c',  7.741211},                               /* 2 */
    {   3, '6', 'n',    1.4646},                               /* 3 */
    {   0, '0', 'c',  6.056152},                               /* 4 */
    {   5, '2', 'c',  3.010742},                               /* 5 */
    {   2, '4', 'c',  6.858887},                               /* 6 */
    {   3, '6', 'c',  3.179199},                               /* 7 */
    {   6, '0', 's',  1.115967},                               /* 8 */
    {   6, '2', 's', 11.249512},                               /* 9 */
    {   2, '4', 's',  1.443604},                               /* 10 */
    {   3, '6', 's', 15.211914},                               /* 11 */
    {   5, '0', 'b',  4.094727},                               /* 12 */
    {   1, '2', 'a', 16.693848},                               /* 13 */
    {   2, '4', 'b',  5.263672},                               /* 14 */
    {   4, '6', 'c',  5.619629},                               /* 15 */
    /* CLASS_H */
    {   4, '0', 'c',  2.237305},                               /* 0 */
    {   6, '2', 'n',  1.726563},                               /* 1 */
    {   2, '4', 'n', 15.290039},                               /* 2 */
    {   4, '6', 'c',  4.400391},                               /* 3 */
    {   0, '0', 'c',  2.572754},                               /* 4 */
    {   1, '2', 'c',  6.656738},                               /* 5 */
    {   5, '4', 'c',  1.399658},                               /* 6 */
    {   6, '6', 'c',  8.053711},                               /* 7 */
    {   5, '0', 's',  2.249023},                               /* 8 */
    {   4, '2', 'c',  3.612793},                               /* 9 */
    {   2, '4', 's',  1.429688},                               /* 10 */
    {   3, '6', 's',  3.015137},                               /* 11 */
    {   4, '0', 'c',  1.351807},                               /* 12 */
    {   6, '2', 'b',  11.07373},                               /* 13 */
    {   2, '4', 'a',  1.443848},                               /* 14 */
    {   4, '6', 'c',  2.833496},                               /* 15 */
    /* CLASS_I */
    {8000, '0', 'm',  1.792725, 200, 113,   0, 240, 216, 170}, /* 0 */
    {8000, '2', 'm',  9.931152,  10, 192,   7, 129, 186,  97}, /* 1 */
    {8000, '4', 'm',  1.780518, 125, 209,  12, 153,   9, 171}, /* 2 */
    {8000, '6', 'm',  4.436035, 239, 201,  79, 240, 168, 107}, /* 3 */
    {8000, '0', 'm',  1.921631,  42,   2,  30, 179, 157, 201}, /* 4 */
    {8000, '2', 'm',  1.541748,  91, 240, 170, 204,  12, 212}, /* 5 */
    {8000, '4', 'm', 10.629395,  10,  82,  46,  19, 104, 172}, /* 6 */
    {8000, '6', 'm',  1.911377,  73,  82, 155,  92, 133, 197}, /* 7 */
    {8000, '0', 'm',  1.439453, 121,   7,   9, 135, 237, 174}, /* 8 */
    {8000, '2', 'm', 11.713379, 188,  74, 225, 237,   4,  25}, /* 9 */
    {8000, '4', 'm',  2.169922, 151, 210, 200, 240,  97,  42}, /* 10 */
    {8000, '6', 'm', 15.780762,  99,  35,  42, 132, 213, 194}, /* 11 */
    {8000, '0', 'm',  1.060059,  36,  12,  45, 110, 154, 188}, /* 12 */
    {8000, '2', 'm', 13.769043,  36,  72,  36,  66, 118, 248}, /* 13 */
    {8000, '4', 'm', 17.074707,  23,  70,  18,  40, 123, 221}, /* 14 */
    {8000, '6', 'm', 12.155273,  54,  91,  61,  56,  69, 117}, /* 15 */
    /* CLASS_J */
    {8000, '0', 'm',  2.307617, 107,  79,  66, 136, 160, 230}, /* 0 */
    {8000, '2', 'm',  2.884766, 127,  10, 125, 229,  37, 181}, /* 1 */
    {8000, '4', 'm', 13.178223, 125, 209,  12, 153,   9, 171}, /* 2 */
    {8000, '6', 'm',  4.436035, 220, 255,   0,  10, 168, 224}, /* 3 */
    {8000, '0', 'm',  7.871094,  42,   2,  30, 179,  87, 201}, /* 4 */
    {8000, '2', 'm', 12.267578,  91, 240, 170, 204,  12, 212}, /* 5 */
    {8000, '4', 'm',  1.620605,  10,  82, 146,  19, 104, 172}, /* 6 */
    {8000, '6', 'm',  5.647461,  73,  82, 155,  92, 133, 197}, /* 7 */
    {8000, '0', 'm',  1.435547, 121,   7,  59, 135, 237, 104}, /* 8 */
    {8000, '2', 'm',   1.01001, 188,  74,  56, 237,   4, 105}, /* 9 */
    {8000, '4', 'm',  3.592285, 151, 210, 100, 240,  97, 242}, /* 10 */
    {8000, '6', 'm', 16.317871,  99,  35,  42, 132, 213,  94}, /* 11 */
    {8000, '0', 'm', 15.053223,  36,  12,  45, 110, 154, 188}, /* 12 */
    {8000, '2', 'm',  2.735352,  36,  72,  36,  66, 118, 248}, /* 13 */
    {8000, '4', 'm',  1.887939,  23,  70,  18,  40, 123, 221}, /* 14 */
    {8000, '6', 'm',  1.922852,  54,  91,  61,  56,  69, 117}, /* 15 */
    /* CLASS_K */
    {8000, '0', 'n',  1.042725, 189, 146, 125, 202, 157, 216}, /* 0 */
    {8000, '2', 'n',  3.086914, 103,  98, 129, 105, 103, 135}, /* 1 */
    {8000, '4', 'n', 15.504883, 140,  18,  15, 234, 114, 105}, /* 2 */
    {8000, '6', 'n',  3.790039,  69,  61, 130, 153,   4, 202}, /* 3 */
    {8000, '0', 'c',  1.134766, 174,  66, 200, 240,  43, 241}, /* 4 */
    {8000, '2', 'c',  7.269043,   8, 171, 175,  43, 162, 251}, /* 5 */
    {8000, '4', 'c',  2.394043, 225,  92,  58, 234, 217, 151}, /* 6 */
    {8000, '6', 'c',  7.963379,  24, 201, 124,  36, 174, 186}, /* 7 */
    {8000, '0', 's', 10.131348,   6,  65, 232, 138, 114, 237}, /* 8 */
    {8000, '2', 's',  1.127686, 109, 185,  36, 110,  51, 119}, /* 9 */
    {8000, '4', 's',  1.678711, 152, 224,  80, 217, 148, 201}, /* 10 */
    {8000, '6', 's',   4.05957,  46, 235, 225,  47, 149, 250}, /* 11 */
    {8000, '0', 'a',  1.203857,   9, 147,  16,   9, 105, 136}, /* 12 */
    {8000, '2', 'a',  4.797852, 109, 185,  67, 110,  51, 119}, /* 13 */
    {8000, '4', 'b',  1.654541, 152, 224,  80, 217, 148, 128}, /* 14 */
    {8000, '6', 'b',  1.741455,  23, 235, 225,  47, 149, 250}, /* 15 */
    /* CLASS_L */
    {   0, '0', 'n',   6.63916},                               /* 0 */
    {   1, '2', 'n',  1.479248},                               /* 1 */
    {   2, '4', 'n',  4.740723},                               /* 2 */
    {   3, '6', 'n',  1.984131},                               /* 3 */
    {   0, '0', 'c', 11.967285},                               /* 4 */
    {   5, '2', 'c', 13.063477},                               /* 5 */
    {   2, '4', 'c',  1.372559},                               /* 6 */
    {   6, '6', 'c', 16.752441},                               /* 7 */
    {   0, '0', 's',  1.489502},                               /* 8 */
    {   1, '2', 's',  3.602539},                               /* 9 */
    {   2, '4', 's', 17.584961},                               /* 10 */
    {   3, '6', 's',  1.140625},                               /* 11 */
    {   5, '0', 'b',  1.585205},                               /* 12 */
    {   6, '2', 'b',   2.79248},                               /* 13 */
    {   2, '4', 'a',  1.184326},                               /* 14 */
    {   3, '6', 'a',  1.746094},                               /* 15 */
    /* CLASS_M */
    {   4, '0', 'c',  1.134277,  55, 229,  13, 149,  72, 116}, /* 0 */
    {   6, '2', 'c',  1.445557, 112, 111,  26, 232,  77, 212}, /* 1 */
    {   2, '4', 'c',  1.661133, 128, 107, 167, 188,  71, 215}, /* 2 */
    {   4, '6', 'c',   1.05127, 134, 240, 112, 205,  49, 143}, /* 3 */
    {   6, '0', 'c', 11.696289,  46, 151,   4, 172, 216,  49}, /* 4 */
    {   5, '2', 'c',  1.621582,  55, 223,  47, 197,  11, 221}, /* 5 */
    {   4, '4', 'c',  3.568848,  10, 213,  45,  25, 188, 251}, /* 6 */
    {   3, '6', 'c',  2.818848,  35, 219,  41, 128,  69, 198}, /* 7 */
    {   5, '0', 'c',  1.048828,   8, 168, 126, 197, 112, 182}, /* 8 */
    {   4, '2', 'c',  4.445313,  13, 208, 110,  93,   9, 172}, /* 9 */
    {   6, '4', 'c',  1.312744,   6, 135,  21,  95, 235, 209}, /* 10 */
    {   3, '6', 'c', 11.757324,  19,  65,  24, 106, 126, 189}, /* 11 */
    {   4, '0', 'n',  5.835938, 106, 118, 162, 131, 144, 247}, /* 12 */
    {   1, '2', 'n', 12.858398,  14, 223, 178,  48,  30, 195}, /* 13 */
    {   2, '4', 'n', 14.479492, 113, 231,  74, 115,  81,  81}, /* 14 */
    {   4, '6', 'n',  2.931641,  94, 188,  80, 176, 198, 183}, /* 15 */
    /* CLASS_N */
    {   6, '0', 'n',  9.809082},                               /* 0 */
    {   1, '2', 'n',  9.835938},                               /* 1 */
    {   2, '4', 'n',  1.349365},                               /* 2 */
    {   3, '6', 'n',  1.670898},                               /* 3 */
    {   6, '0', 'c',  2.383789},                               /* 4 */
    {   5, '2', 'c',  8.517578},                               /* 5 */
    {   2, '4', 'c',   1.82373},                               /* 6 */
    {   3, '6', 'c', 10.932129},                               /* 7 */
    {   6, '0', 's', 15.236328},                               /* 8 */
    {   1, '2', 's',  1.373535},                               /* 9 */
    {   2, '4', 's',  8.473633},                               /* 10 */
    {   3, '6', 's',   1.80835},                               /* 11 */
    {   5, '0', 'b',  2.899414},                               /* 12 */
    {   1, '2', 'b',  1.887939},                               /* 13 */
    {   2, '4', 'a',   7.66748},                               /* 14 */
    {   3, '6', 'b',  1.879883},                               /* 15 */
    /* CLASS_S */
    {   0, '0', 'n', 11.684082},                               /* 0 */
    {   1, '2', 'n',  5.969727},                               /* 1 */
    {   2, '4', 'n',   1.71582},                               /* 2 */
    {   3, '6', 'n', 10.099609},                               /* 3 */
    {   0, '0', 'c',   3.08252},                               /* 4 */
    {   5, '2', 'c',  1.030029},                               /* 5 */
    {   2, '4', 'c',   1.92749},                               /* 6 */
    {   3, '6', 'c',  1.330566},                               /* 7 */
    {   0, '0', 's',  3.990723},                               /* 8 */
    {   6, '2', 's', 15.199707},                               /* 9 */
    {   2, '4', 's', 15.585449},                               /* 10 */
    {   3, '6', 's', 14.098633},                               /* 11 */
    {   5, '0', 'b',  1.118652},                               /* 12 */
    {   1, '2', 'b',   1.80957},                               /* 13 */
    {   2, '4', 'a', 15.780762},                               /* 14 */
    {   3, '6', 'a',  8.705566},                               /* 15 */
    /* CLASS_T */
    {   0, '0', 'n',  2.729492},                               /* 0 */
    {   1, '2', 'n',  17.65332},                               /* 1 */
    {   6, '4', 'n',   1.13916},                               /* 2 */
    {   3, '6', 'n', 13.432129},                               /* 3 */
    {   0, '0', 'c',  1.327148},                               /* 4 */
    {   5, '2', 'c',  1.984131},                               /* 5 */
    {   2, '4', 'c',  7.312988},                               /* 6 */
    {   3, '6', 'c',  1.443359},                               /* 7 */
    {   0, '0', 's', 10.600098},                               /* 8 */
    {   1, '2', 's',  3.289063},                               /* 9 */
    {   6, '4', 's',  8.715332},                               /* 10 */
    {   3, '6', 's',  1.470459},                               /* 11 */
    {   5, '0', 'b',  6.768066},                               /* 12 */
    {   1, '2', 'b',   1.38208},                               /* 13 */
    {   2, '4', 'a',  1.984131},                               /* 14 */
    {   3, '6', 'a',  7.312988}                                /* 15 */
};
int g_terrain_flat_height = 48;
float g_quarter_sine[QUARTER_TURN + 1] = {1.0f, 1.0f, 1.0f, 0.999999f, 0.999999f, 0.999998f, 0.999997f, 0.999996f, 0.999995f, 0.999994f,
    0.999993f, 0.999991f, 0.999989f, 0.999988f, 0.999986f, 0.999983f, 0.999981f, 0.999979f, 0.999976f, 0.999973f, 0.999971f, 0.999968f,
    0.999964f, 0.999961f, 0.999958f, 0.999954f, 0.99995f, 0.999946f, 0.999942f, 0.999938f, 0.999934f, 0.999929f, 0.999925f, 0.99992f,
    0.999915f, 0.99991f, 0.999905f, 0.999899f, 0.999894f, 0.999888f, 0.999882f, 0.999876f, 0.99987f, 0.999864f, 0.999858f, 0.999851f,
    0.999844f, 0.999838f, 0.999831f, 0.999823f, 0.999816f, 0.999809f, 0.999801f, 0.999793f, 0.999786f, 0.999778f, 0.999769f, 0.999761f,
    0.999753f, 0.999744f, 0.999735f, 0.999726f, 0.999717f, 0.999708f, 0.999699f, 0.999689f, 0.99968f, 0.99967f, 0.99966f, 0.99965f,
    0.99964f, 0.999629f, 0.999619f, 0.999608f, 0.999597f, 0.999586f, 0.999575f, 0.999564f, 0.999553f, 0.999541f, 0.999529f, 0.999518f,
    0.999506f, 0.999493f, 0.999481f, 0.999469f, 0.999456f, 0.999443f, 0.999431f, 0.999418f, 0.999404f, 0.999391f, 0.999378f, 0.999364f,
    0.99935f, 0.999336f, 0.999322f, 0.999308f, 0.999294f, 0.999279f, 0.999265f, 0.99925f, 0.999235f, 0.99922f, 0.999205f, 0.999189f,
    0.999174f, 0.999158f, 0.999142f, 0.999126f, 0.99911f, 0.999094f, 0.999078f, 0.999061f, 0.999045f, 0.999028f, 0.999011f, 0.998994f,
    0.998976f, 0.998959f, 0.998941f, 0.998924f, 0.998906f, 0.998888f, 0.99887f, 0.998851f, 0.998833f, 0.998814f, 0.998795f, 0.998777f,
    0.998758f, 0.998738f, 0.998719f, 0.9987f, 0.99868f, 0.99866f, 0.99864f, 0.99862f, 0.9986f, 0.99858f, 0.998559f, 0.998538f,
    0.998518f, 0.998497f, 0.998476f, 0.998454f, 0.998433f, 0.998411f, 0.99839f, 0.998368f, 0.998346f, 0.998324f, 0.998302f, 0.998279f,
    0.998257f, 0.998234f, 0.998211f, 0.998188f, 0.998165f, 0.998142f, 0.998118f, 0.998095f, 0.998071f, 0.998047f, 0.998023f, 0.997999f,
    0.997974f, 0.99795f, 0.997925f, 0.997901f, 0.997876f, 0.997851f, 0.997825f, 0.9978f, 0.997775f, 0.997749f, 0.997723f, 0.997697f,
    0.997671f, 0.997645f, 0.997618f, 0.997592f, 0.997565f, 0.997538f, 0.997511f, 0.997484f, 0.997457f, 0.99743f, 0.997402f, 0.997374f,
    0.997347f, 0.997319f, 0.99729f, 0.997262f, 0.997234f, 0.997205f, 0.997176f, 0.997148f, 0.997119f, 0.997089f, 0.99706f, 0.997031f,
    0.997001f, 0.996971f, 0.996941f, 0.996911f, 0.996881f, 0.996851f, 0.99682f, 0.99679f, 0.996759f, 0.996728f, 0.996697f, 0.996666f,
    0.996634f, 0.996603f, 0.996571f, 0.996539f, 0.996507f, 0.996475f, 0.996443f, 0.996411f, 0.996378f, 0.996345f, 0.996313f, 0.99628f,
    0.996247f, 0.996213f, 0.99618f, 0.996146f, 0.996113f, 0.996079f, 0.996045f, 0.996011f, 0.995976f, 0.995942f, 0.995907f, 0.995872f,
    0.995838f, 0.995803f, 0.995767f, 0.995732f, 0.995697f, 0.995661f, 0.995625f, 0.995589f, 0.995553f, 0.995517f, 0.995481f, 0.995444f,
    0.995408f, 0.995371f, 0.995334f, 0.995297f, 0.99526f, 0.995222f, 0.995185f, 0.995147f, 0.995109f, 0.995071f, 0.995033f, 0.994995f,
    0.994957f, 0.994918f, 0.994879f, 0.99484f, 0.994802f, 0.994762f, 0.994723f, 0.994684f, 0.994644f, 0.994604f, 0.994565f, 0.994525f,
    0.994484f, 0.994444f, 0.994404f, 0.994363f, 0.994322f, 0.994281f, 0.99424f, 0.994199f, 0.994158f, 0.994116f, 0.994075f, 0.994033f,
    0.993991f, 0.993949f, 0.993907f, 0.993865f, 0.993822f, 0.99378f, 0.993737f, 0.993694f, 0.993651f, 0.993608f, 0.993564f, 0.993521f,
    0.993477f, 0.993433f, 0.993389f, 0.993345f, 0.993301f, 0.993256f, 0.993212f, 0.993167f, 0.993122f, 0.993077f, 0.993032f, 0.992987f,
    0.992942f, 0.992896f, 0.99285f, 0.992805f, 0.992759f, 0.992712f, 0.992666f, 0.99262f, 0.992573f, 0.992526f, 0.99248f, 0.992433f,
    0.992385f, 0.992338f, 0.992291f, 0.992243f, 0.992195f, 0.992147f, 0.992099f, 0.992051f, 0.992003f, 0.991954f, 0.991906f, 0.991857f,
    0.991808f, 0.991759f, 0.99171f, 0.99166f, 0.991611f, 0.991561f, 0.991511f, 0.991462f, 0.991411f, 0.991361f, 0.991311f, 0.99126f,
    0.99121f, 0.991159f, 0.991108f, 0.991057f, 0.991006f, 0.990954f, 0.990903f, 0.990851f, 0.990799f, 0.990747f, 0.990695f, 0.990643f,
    0.99059f, 0.990538f, 0.990485f, 0.990432f, 0.990379f, 0.990326f, 0.990273f, 0.990219f, 0.990166f, 0.990112f, 0.990058f, 0.990004f,
    0.98995f, 0.989896f, 0.989841f, 0.989787f, 0.989732f, 0.989677f, 0.989622f, 0.989567f, 0.989512f, 0.989456f, 0.9894f, 0.989345f,
    0.989289f, 0.989233f, 0.989177f, 0.98912f, 0.989064f, 0.989007f, 0.98895f, 0.988893f, 0.988836f, 0.988779f, 0.988722f, 0.988664f,
    0.988607f, 0.988549f, 0.988491f, 0.988433f, 0.988374f, 0.988316f, 0.988258f, 0.988199f, 0.98814f, 0.988081f, 0.988022f, 0.987963f,
    0.987903f, 0.987844f, 0.987784f, 0.987724f, 0.987664f, 0.987604f, 0.987544f, 0.987484f, 0.987423f, 0.987362f, 0.987301f, 0.98724f,
    0.987179f, 0.987118f, 0.987057f, 0.986995f, 0.986933f, 0.986871f, 0.986809f, 0.986747f, 0.986685f, 0.986623f, 0.98656f, 0.986497f,
    0.986434f, 0.986371f, 0.986308f, 0.986245f, 0.986181f, 0.986118f, 0.986054f, 0.98599f, 0.985926f, 0.985862f, 0.985798f, 0.985733f,
    0.985668f, 0.985604f, 0.985539f, 0.985474f, 0.985408f, 0.985343f, 0.985278f, 0.985212f, 0.985146f, 0.98508f, 0.985014f, 0.984948f,
    0.984882f, 0.984815f, 0.984749f, 0.984682f, 0.984615f, 0.984548f, 0.98448f, 0.984413f, 0.984346f, 0.984278f, 0.98421f, 0.984142f,
    0.984074f, 0.984006f, 0.983937f, 0.983869f, 0.9838f, 0.983731f, 0.983662f, 0.983593f, 0.983524f, 0.983455f, 0.983385f, 0.983315f,
    0.983246f, 0.983176f, 0.983105f, 0.983035f, 0.982965f, 0.982894f, 0.982824f, 0.982753f, 0.982682f, 0.982611f, 0.982539f, 0.982468f,
    0.982396f, 0.982325f, 0.982253f, 0.982181f, 0.982109f, 0.982036f, 0.981964f, 0.981891f, 0.981819f, 0.981746f, 0.981673f, 0.9816f,
    0.981526f, 0.981453f, 0.981379f, 0.981305f, 0.981232f, 0.981158f, 0.981083f, 0.981009f, 0.980935f, 0.98086f, 0.980785f, 0.98071f,
    0.980635f, 0.98056f, 0.980485f, 0.980409f, 0.980334f, 0.980258f, 0.980182f, 0.980106f, 0.98003f, 0.979954f, 0.979877f, 0.9798f,
    0.979724f, 0.979647f, 0.97957f, 0.979493f, 0.979415f, 0.979338f, 0.97926f, 0.979182f, 0.979104f, 0.979026f, 0.978948f, 0.97887f,
    0.978791f, 0.978713f, 0.978634f, 0.978555f, 0.978476f, 0.978397f, 0.978317f, 0.978238f, 0.978158f, 0.978078f, 0.977999f, 0.977918f,
    0.977838f, 0.977758f, 0.977677f, 0.977597f, 0.977516f, 0.977435f, 0.977354f, 0.977273f, 0.977191f, 0.97711f, 0.977028f, 0.976946f,
    0.976864f, 0.976782f, 0.9767f, 0.976618f, 0.976535f, 0.976453f, 0.97637f, 0.976287f, 0.976204f, 0.97612f, 0.976037f, 0.975954f,
    0.97587f, 0.975786f, 0.975702f, 0.975618f, 0.975534f, 0.975449f, 0.975365f, 0.97528f, 0.975195f, 0.97511f, 0.975025f, 0.97494f,
    0.974855f, 0.974769f, 0.974684f, 0.974598f, 0.974512f, 0.974426f, 0.974339f, 0.974253f, 0.974166f, 0.97408f, 0.973993f, 0.973906f,
    0.973819f, 0.973732f, 0.973644f, 0.973557f, 0.973469f, 0.973381f, 0.973293f, 0.973205f, 0.973117f, 0.973028f, 0.97294f, 0.972851f,
    0.972762f, 0.972673f, 0.972584f, 0.972495f, 0.972406f, 0.972316f, 0.972226f, 0.972137f, 0.972047f, 0.971957f, 0.971866f, 0.971776f,
    0.971685f, 0.971595f, 0.971504f, 0.971413f, 0.971322f, 0.971231f, 0.971139f, 0.971048f, 0.970956f, 0.970864f, 0.970772f, 0.97068f,
    0.970588f, 0.970495f, 0.970403f, 0.97031f, 0.970217f, 0.970124f, 0.970031f, 0.969938f, 0.969845f, 0.969751f, 0.969657f, 0.969564f,
    0.96947f, 0.969375f, 0.969281f, 0.969187f, 0.969092f, 0.968998f, 0.968903f, 0.968808f, 0.968713f, 0.968617f, 0.968522f, 0.968427f,
    0.968331f, 0.968235f, 0.968139f, 0.968043f, 0.967947f, 0.96785f, 0.967754f, 0.967657f, 0.96756f, 0.967463f, 0.967366f, 0.967269f,
    0.967172f, 0.967074f, 0.966976f, 0.966879f, 0.966781f, 0.966683f, 0.966584f, 0.966486f, 0.966387f, 0.966289f, 0.96619f, 0.966091f,
    0.965992f, 0.965893f, 0.965793f, 0.965694f, 0.965594f, 0.965494f, 0.965394f, 0.965294f, 0.965194f, 0.965094f, 0.964993f, 0.964893f,
    0.964792f, 0.964691f, 0.96459f, 0.964489f, 0.964387f, 0.964286f, 0.964184f, 0.964082f, 0.96398f, 0.963878f, 0.963776f, 0.963674f,
    0.963571f, 0.963469f, 0.963366f, 0.963263f, 0.96316f, 0.963057f, 0.962953f, 0.96285f, 0.962746f, 0.962642f, 0.962538f, 0.962434f,
    0.96233f, 0.962226f, 0.962121f, 0.962017f, 0.961912f, 0.961807f, 0.961702f, 0.961597f, 0.961492f, 0.961386f, 0.96128f, 0.961175f,
    0.961069f, 0.960963f, 0.960857f, 0.96075f, 0.960644f, 0.960537f, 0.960431f, 0.960324f, 0.960217f, 0.960109f, 0.960002f, 0.959895f,
    0.959787f, 0.959679f, 0.959572f, 0.959464f, 0.959355f, 0.959247f, 0.959139f, 0.95903f, 0.958921f, 0.958812f, 0.958703f, 0.958594f,
    0.958485f, 0.958376f, 0.958266f, 0.958156f, 0.958047f, 0.957937f, 0.957826f, 0.957716f, 0.957606f, 0.957495f, 0.957385f, 0.957274f,
    0.957163f, 0.957052f, 0.95694f, 0.956829f, 0.956717f, 0.956606f, 0.956494f, 0.956382f, 0.95627f, 0.956158f, 0.956045f, 0.955933f,
    0.95582f, 0.955707f, 0.955594f, 0.955481f, 0.955368f, 0.955255f, 0.955141f, 0.955028f, 0.954914f, 0.9548f, 0.954686f, 0.954572f,
    0.954457f, 0.954343f, 0.954228f, 0.954113f, 0.953998f, 0.953883f, 0.953768f, 0.953653f, 0.953537f, 0.953422f, 0.953306f, 0.95319f,
    0.953074f, 0.952958f, 0.952842f, 0.952725f, 0.952609f, 0.952492f, 0.952375f, 0.952258f, 0.952141f, 0.952024f, 0.951906f, 0.951789f,
    0.951671f, 0.951553f, 0.951435f, 0.951317f, 0.951199f, 0.95108f, 0.950962f, 0.950843f, 0.950724f, 0.950605f, 0.950486f, 0.950367f,
    0.950247f, 0.950128f, 0.950008f, 0.949888f, 0.949768f, 0.949648f, 0.949528f, 0.949408f, 0.949287f, 0.949167f, 0.949046f, 0.948925f,
    0.948804f, 0.948683f, 0.948561f, 0.94844f, 0.948318f, 0.948196f, 0.948075f, 0.947953f, 0.94783f, 0.947708f, 0.947586f, 0.947463f,
    0.94734f, 0.947217f, 0.947094f, 0.946971f, 0.946848f, 0.946724f, 0.946601f, 0.946477f, 0.946353f, 0.946229f, 0.946105f, 0.945981f,
    0.945857f, 0.945732f, 0.945607f, 0.945483f, 0.945358f, 0.945232f, 0.945107f, 0.944982f, 0.944856f, 0.944731f, 0.944605f, 0.944479f,
    0.944353f, 0.944227f, 0.9441f, 0.943974f, 0.943847f, 0.94372f, 0.943593f, 0.943466f, 0.943339f, 0.943212f, 0.943084f, 0.942957f,
    0.942829f, 0.942701f, 0.942573f, 0.942445f, 0.942317f, 0.942188f, 0.94206f, 0.941931f, 0.941802f, 0.941673f, 0.941544f, 0.941415f,
    0.941285f, 0.941156f, 0.941026f, 0.940896f, 0.940766f, 0.940636f, 0.940506f, 0.940376f, 0.940245f, 0.940115f, 0.939984f, 0.939853f,
    0.939722f, 0.939591f, 0.939459f, 0.939328f, 0.939196f, 0.939064f, 0.938932f, 0.9388f, 0.938668f, 0.938536f, 0.938404f, 0.938271f,
    0.938138f, 0.938005f, 0.937872f, 0.937739f, 0.937606f, 0.937473f, 0.937339f, 0.937205f, 0.937072f, 0.936938f, 0.936803f, 0.936669f,
    0.936535f, 0.9364f, 0.936266f, 0.936131f, 0.935996f, 0.935861f, 0.935726f, 0.93559f, 0.935455f, 0.935319f, 0.935184f, 0.935048f,
    0.934912f, 0.934775f, 0.934639f, 0.934503f, 0.934366f, 0.934229f, 0.934093f, 0.933956f, 0.933818f, 0.933681f, 0.933544f, 0.933406f,
    0.933269f, 0.933131f, 0.932993f, 0.932855f, 0.932716f, 0.932578f, 0.93244f, 0.932301f, 0.932162f, 0.932023f, 0.931884f, 0.931745f,
    0.931606f, 0.931466f, 0.931327f, 0.931187f, 0.931047f, 0.930907f, 0.930767f, 0.930627f, 0.930486f, 0.930346f, 0.930205f, 0.930064f,
    0.929923f, 0.929782f, 0.929641f, 0.9295f, 0.929358f, 0.929216f, 0.929075f, 0.928933f, 0.928791f, 0.928648f, 0.928506f, 0.928364f,
    0.928221f, 0.928078f, 0.927935f, 0.927792f, 0.927649f, 0.927506f, 0.927363f, 0.927219f, 0.927075f, 0.926931f, 0.926787f, 0.926643f,
    0.926499f, 0.926355f, 0.92621f, 0.926066f, 0.925921f, 0.925776f, 0.925631f, 0.925486f, 0.92534f, 0.925195f, 0.925049f, 0.924904f,
    0.924758f, 0.924612f, 0.924465f, 0.924319f, 0.924173f, 0.924026f, 0.92388f, 0.923733f, 0.923586f, 0.923439f, 0.923291f, 0.923144f,
    0.922997f, 0.922849f, 0.922701f, 0.922553f, 0.922405f, 0.922257f, 0.922109f, 0.92196f, 0.921812f, 0.921663f, 0.921514f, 0.921365f,
    0.921216f, 0.921067f, 0.920917f, 0.920768f, 0.920618f, 0.920468f, 0.920318f, 0.920168f, 0.920018f, 0.919868f, 0.919717f, 0.919567f,
    0.919416f, 0.919265f, 0.919114f, 0.918963f, 0.918811f, 0.91866f, 0.918508f, 0.918357f, 0.918205f, 0.918053f, 0.917901f, 0.917749f,
    0.917596f, 0.917444f, 0.917291f, 0.917138f, 0.916985f, 0.916832f, 0.916679f, 0.916526f, 0.916372f, 0.916219f, 0.916065f, 0.915911f,
    0.915757f, 0.915603f, 0.915449f, 0.915294f, 0.91514f, 0.914985f, 0.91483f, 0.914675f, 0.91452f, 0.914365f, 0.91421f, 0.914054f,
    0.913899f, 0.913743f, 0.913587f, 0.913431f, 0.913275f, 0.913119f, 0.912962f, 0.912806f, 0.912649f, 0.912492f, 0.912335f, 0.912178f,
    0.912021f, 0.911864f, 0.911706f, 0.911548f, 0.911391f, 0.911233f, 0.911075f, 0.910917f, 0.910758f, 0.9106f, 0.910441f, 0.910283f,
    0.910124f, 0.909965f, 0.909806f, 0.909646f, 0.909487f, 0.909328f, 0.909168f, 0.909008f, 0.908848f, 0.908688f, 0.908528f, 0.908368f,
    0.908207f, 0.908047f, 0.907886f, 0.907725f, 0.907564f, 0.907403f, 0.907242f, 0.907081f, 0.906919f, 0.906757f, 0.906596f, 0.906434f,
    0.906272f, 0.90611f, 0.905947f, 0.905785f, 0.905622f, 0.90546f, 0.905297f, 0.905134f, 0.904971f, 0.904807f, 0.904644f, 0.904481f,
    0.904317f, 0.904153f, 0.903989f, 0.903825f, 0.903661f, 0.903497f, 0.903332f, 0.903168f, 0.903003f, 0.902838f, 0.902673f, 0.902508f,
    0.902343f, 0.902178f, 0.902012f, 0.901847f, 0.901681f, 0.901515f, 0.901349f, 0.901183f, 0.901016f, 0.90085f, 0.900683f, 0.900517f,
    0.90035f, 0.900183f, 0.900016f, 0.899849f, 0.899681f, 0.899514f, 0.899346f, 0.899178f, 0.899011f, 0.898843f, 0.898674f, 0.898506f,
    0.898338f, 0.898169f, 0.898001f, 0.897832f, 0.897663f, 0.897494f, 0.897325f, 0.897155f, 0.896986f, 0.896816f, 0.896646f, 0.896477f,
    0.896307f, 0.896137f, 0.895966f, 0.895796f, 0.895625f, 0.895455f, 0.895284f, 0.895113f, 0.894942f, 0.894771f, 0.894599f, 0.894428f,
    0.894256f, 0.894085f, 0.893913f, 0.893741f, 0.893569f, 0.893397f, 0.893224f, 0.893052f, 0.892879f, 0.892706f, 0.892534f, 0.892361f,
    0.892187f, 0.892014f, 0.891841f, 0.891667f, 0.891493f, 0.89132f, 0.891146f, 0.890972f, 0.890798f, 0.890623f, 0.890449f, 0.890274f,
    0.890099f, 0.889925f, 0.88975f, 0.889574f, 0.889399f, 0.889224f, 0.889048f, 0.888873f, 0.888697f, 0.888521f, 0.888345f, 0.888169f,
    0.887993f, 0.887816f, 0.88764f, 0.887463f, 0.887286f, 0.887109f, 0.886932f, 0.886755f, 0.886578f, 0.8864f, 0.886223f, 0.886045f,
    0.885867f, 0.885689f, 0.885511f, 0.885333f, 0.885154f, 0.884976f, 0.884797f, 0.884618f, 0.884439f, 0.88426f, 0.884081f, 0.883902f,
    0.883723f, 0.883543f, 0.883363f, 0.883184f, 0.883004f, 0.882824f, 0.882643f, 0.882463f, 0.882283f, 0.882102f, 0.881921f, 0.88174f,
    0.881559f, 0.881378f, 0.881197f, 0.881016f, 0.880834f, 0.880653f, 0.880471f, 0.880289f, 0.880107f, 0.879925f, 0.879743f, 0.87956f,
    0.879378f, 0.879195f, 0.879012f, 0.878829f, 0.878646f, 0.878463f, 0.87828f, 0.878096f, 0.877913f, 0.877729f, 0.877545f, 0.877361f,
    0.877177f, 0.876993f, 0.876809f, 0.876624f, 0.87644f, 0.876255f, 0.87607f, 0.875885f, 0.8757f, 0.875515f, 0.875329f, 0.875144f,
    0.874958f, 0.874773f, 0.874587f, 0.874401f, 0.874215f, 0.874028f, 0.873842f, 0.873655f, 0.873469f, 0.873282f, 0.873095f, 0.872908f,
    0.872721f, 0.872533f, 0.872346f, 0.872159f, 0.871971f, 0.871783f, 0.871595f, 0.871407f, 0.871219f, 0.871031f, 0.870842f, 0.870653f,
    0.870465f, 0.870276f, 0.870087f, 0.869898f, 0.869709f, 0.869519f, 0.86933f, 0.86914f, 0.868951f, 0.868761f, 0.868571f, 0.868381f,
    0.86819f, 0.868f, 0.867809f, 0.867619f, 0.867428f, 0.867237f, 0.867046f, 0.866855f, 0.866664f, 0.866472f, 0.866281f, 0.866089f,
    0.865898f, 0.865706f, 0.865514f, 0.865321f, 0.865129f, 0.864937f, 0.864744f, 0.864552f, 0.864359f, 0.864166f, 0.863973f, 0.86378f,
    0.863586f, 0.863393f, 0.863199f, 0.863006f, 0.862812f, 0.862618f, 0.862424f, 0.86223f, 0.862035f, 0.861841f, 0.861646f, 0.861452f,
    0.861257f, 0.861062f, 0.860867f, 0.860672f, 0.860476f, 0.860281f, 0.860085f, 0.85989f, 0.859694f, 0.859498f, 0.859302f, 0.859106f,
    0.858909f, 0.858713f, 0.858516f, 0.85832f, 0.858123f, 0.857926f, 0.857729f, 0.857531f, 0.857334f, 0.857137f, 0.856939f, 0.856741f,
    0.856543f, 0.856345f, 0.856147f, 0.855949f, 0.855751f, 0.855552f, 0.855354f, 0.855155f, 0.854956f, 0.854757f, 0.854558f, 0.854359f,
    0.854159f, 0.85396f, 0.85376f, 0.853561f, 0.853361f, 0.853161f, 0.852961f, 0.85276f, 0.85256f, 0.85236f, 0.852159f, 0.851958f,
    0.851757f, 0.851556f, 0.851355f, 0.851154f, 0.850953f, 0.850751f, 0.850549f, 0.850348f, 0.850146f, 0.849944f, 0.849742f, 0.84954f,
    0.849337f, 0.849135f, 0.848932f, 0.848729f, 0.848526f, 0.848323f, 0.84812f, 0.847917f, 0.847714f, 0.84751f, 0.847307f, 0.847103f,
    0.846899f, 0.846695f, 0.846491f, 0.846287f, 0.846082f, 0.845878f, 0.845673f, 0.845469f, 0.845264f, 0.845059f, 0.844854f, 0.844648f,
    0.844443f, 0.844237f, 0.844032f, 0.843826f, 0.84362f, 0.843414f, 0.843208f, 0.843002f, 0.842796f, 0.842589f, 0.842383f, 0.842176f,
    0.841969f, 0.841762f, 0.841555f, 0.841348f, 0.84114f, 0.840933f, 0.840725f, 0.840518f, 0.84031f, 0.840102f, 0.839894f, 0.839686f,
    0.839477f, 0.839269f, 0.83906f, 0.838852f, 0.838643f, 0.838434f, 0.838225f, 0.838016f, 0.837806f, 0.837597f, 0.837387f, 0.837178f,
    0.836968f, 0.836758f, 0.836548f, 0.836338f, 0.836127f, 0.835917f, 0.835706f, 0.835496f, 0.835285f, 0.835074f, 0.834863f, 0.834652f,
    0.83444f, 0.834229f, 0.834018f, 0.833806f, 0.833594f, 0.833382f, 0.83317f, 0.832958f, 0.832746f, 0.832533f, 0.832321f, 0.832108f,
    0.831895f, 0.831683f, 0.83147f, 0.831256f, 0.831043f, 0.83083f, 0.830616f, 0.830403f, 0.830189f, 0.829975f, 0.829761f, 0.829547f,
    0.829333f, 0.829119f, 0.828904f, 0.82869f, 0.828475f, 0.82826f, 0.828045f, 0.82783f, 0.827615f, 0.827399f, 0.827184f, 0.826968f,
    0.826753f, 0.826537f, 0.826321f, 0.826105f, 0.825889f, 0.825673f, 0.825456f, 0.82524f, 0.825023f, 0.824806f, 0.824589f, 0.824372f,
    0.824155f, 0.823938f, 0.823721f, 0.823503f, 0.823285f, 0.823068f, 0.82285f, 0.822632f, 0.822414f, 0.822195f, 0.821977f, 0.821759f,
    0.82154f, 0.821321f, 0.821103f, 0.820884f, 0.820664f, 0.820445f, 0.820226f, 0.820007f, 0.819787f, 0.819567f, 0.819348f, 0.819128f,
    0.818908f, 0.818687f, 0.818467f, 0.818247f, 0.818026f, 0.817806f, 0.817585f, 0.817364f, 0.817143f, 0.816922f, 0.816701f, 0.816479f,
    0.816258f, 0.816036f, 0.815814f, 0.815593f, 0.815371f, 0.815149f, 0.814926f, 0.814704f, 0.814482f, 0.814259f, 0.814036f, 0.813814f,
    0.813591f, 0.813368f, 0.813144f, 0.812921f, 0.812698f, 0.812474f, 0.812251f, 0.812027f, 0.811803f, 0.811579f, 0.811355f, 0.811131f,
    0.810906f, 0.810682f, 0.810457f, 0.810232f, 0.810008f, 0.809783f, 0.809558f, 0.809332f, 0.809107f, 0.808882f, 0.808656f, 0.808431f,
    0.808205f, 0.807979f, 0.807753f, 0.807527f, 0.8073f, 0.807074f, 0.806848f, 0.806621f, 0.806394f, 0.806167f, 0.80594f, 0.805713f,
    0.805486f, 0.805259f, 0.805031f, 0.804804f, 0.804576f, 0.804348f, 0.80412f, 0.803892f, 0.803664f, 0.803436f, 0.803208f, 0.802979f,
    0.80275f, 0.802522f, 0.802293f, 0.802064f, 0.801835f, 0.801606f, 0.801376f, 0.801147f, 0.800917f, 0.800687f, 0.800458f, 0.800228f,
    0.799998f, 0.799768f, 0.799537f, 0.799307f, 0.799076f, 0.798846f, 0.798615f, 0.798384f, 0.798153f, 0.797922f, 0.797691f, 0.79746f,
    0.797228f, 0.796996f, 0.796765f, 0.796533f, 0.796301f, 0.796069f, 0.795837f, 0.795605f, 0.795372f, 0.79514f, 0.794907f, 0.794674f,
    0.794442f, 0.794209f, 0.793975f, 0.793742f, 0.793509f, 0.793276f, 0.793042f, 0.792808f, 0.792575f, 0.792341f, 0.792107f, 0.791872f,
    0.791638f, 0.791404f, 0.791169f, 0.790935f, 0.7907f, 0.790465f, 0.79023f, 0.789995f, 0.78976f, 0.789525f, 0.789289f, 0.789054f,
    0.788818f, 0.788582f, 0.788346f, 0.78811f, 0.787874f, 0.787638f, 0.787402f, 0.787165f, 0.786929f, 0.786692f, 0.786455f, 0.786218f,
    0.785981f, 0.785744f, 0.785507f, 0.785269f, 0.785032f, 0.784794f, 0.784557f, 0.784319f, 0.784081f, 0.783843f, 0.783605f, 0.783366f,
    0.783128f, 0.782889f, 0.782651f, 0.782412f, 0.782173f, 0.781934f, 0.781695f, 0.781456f, 0.781216f, 0.780977f, 0.780737f, 0.780498f,
    0.780258f, 0.780018f, 0.779778f, 0.779538f, 0.779297f, 0.779057f, 0.778817f, 0.778576f, 0.778335f, 0.778094f, 0.777853f, 0.777612f,
    0.777371f, 0.77713f, 0.776888f, 0.776647f, 0.776405f, 0.776164f, 0.775922f, 0.77568f, 0.775438f, 0.775195f, 0.774953f, 0.774711f,
    0.774468f, 0.774225f, 0.773983f, 0.77374f, 0.773497f, 0.773254f, 0.77301f, 0.772767f, 0.772524f, 0.77228f, 0.772036f, 0.771793f,
    0.771549f, 0.771305f, 0.771061f, 0.770816f, 0.770572f, 0.770327f, 0.770083f, 0.769838f, 0.769593f, 0.769348f, 0.769103f, 0.768858f,
    0.768613f, 0.768368f, 0.768122f, 0.767876f, 0.767631f, 0.767385f, 0.767139f, 0.766893f, 0.766647f, 0.7664f, 0.766154f, 0.765907f,
    0.765661f, 0.765414f, 0.765167f, 0.76492f, 0.764673f, 0.764426f, 0.764179f, 0.763931f, 0.763684f, 0.763436f, 0.763188f, 0.762941f,
    0.762693f, 0.762444f, 0.762196f, 0.761948f, 0.7617f, 0.761451f, 0.761202f, 0.760954f, 0.760705f, 0.760456f, 0.760207f, 0.759957f,
    0.759708f, 0.759459f, 0.759209f, 0.75896f, 0.75871f, 0.75846f, 0.75821f, 0.75796f, 0.75771f, 0.757459f, 0.757209f, 0.756958f,
    0.756708f, 0.756457f, 0.756206f, 0.755955f, 0.755704f, 0.755453f, 0.755201f, 0.75495f, 0.754698f, 0.754447f, 0.754195f, 0.753943f,
    0.753691f, 0.753439f, 0.753187f, 0.752934f, 0.752682f, 0.75243f, 0.752177f, 0.751924f, 0.751671f, 0.751418f, 0.751165f, 0.750912f,
    0.750659f, 0.750405f, 0.750152f, 0.749898f, 0.749644f, 0.74939f, 0.749136f, 0.748882f, 0.748628f, 0.748374f, 0.748119f, 0.747865f,
    0.74761f, 0.747355f, 0.747101f, 0.746846f, 0.746591f, 0.746335f, 0.74608f, 0.745825f, 0.745569f, 0.745314f, 0.745058f, 0.744802f,
    0.744546f, 0.74429f, 0.744034f, 0.743777f, 0.743521f, 0.743265f, 0.743008f, 0.742751f, 0.742494f, 0.742237f, 0.74198f, 0.741723f,
    0.741466f, 0.741209f, 0.740951f, 0.740694f, 0.740436f, 0.740178f, 0.73992f, 0.739662f, 0.739404f, 0.739146f, 0.738887f, 0.738629f,
    0.73837f, 0.738112f, 0.737853f, 0.737594f, 0.737335f, 0.737076f, 0.736817f, 0.736557f, 0.736298f, 0.736038f, 0.735779f, 0.735519f,
    0.735259f, 0.734999f, 0.734739f, 0.734479f, 0.734218f, 0.733958f, 0.733697f, 0.733437f, 0.733176f, 0.732915f, 0.732654f, 0.732393f,
    0.732132f, 0.731871f, 0.731609f, 0.731348f, 0.731086f, 0.730825f, 0.730563f, 0.730301f, 0.730039f, 0.729777f, 0.729514f, 0.729252f,
    0.72899f, 0.728727f, 0.728464f, 0.728202f, 0.727939f, 0.727676f, 0.727413f, 0.727149f, 0.726886f, 0.726623f, 0.726359f, 0.726096f,
    0.725832f, 0.725568f, 0.725304f, 0.72504f, 0.724776f, 0.724511f, 0.724247f, 0.723983f, 0.723718f, 0.723453f, 0.723188f, 0.722924f,
    0.722659f, 0.722393f, 0.722128f, 0.721863f, 0.721597f, 0.721332f, 0.721066f, 0.7208f, 0.720535f, 0.720269f, 0.720003f, 0.719736f,
    0.71947f, 0.719204f, 0.718937f, 0.718671f, 0.718404f, 0.718137f, 0.71787f, 0.717603f, 0.717336f, 0.717069f, 0.716801f, 0.716534f,
    0.716266f, 0.715999f, 0.715731f, 0.715463f, 0.715195f, 0.714927f, 0.714659f, 0.71439f, 0.714122f, 0.713853f, 0.713585f, 0.713316f,
    0.713047f, 0.712778f, 0.712509f, 0.71224f, 0.711971f, 0.711702f, 0.711432f, 0.711163f, 0.710893f, 0.710623f, 0.710353f, 0.710083f,
    0.709813f, 0.709543f, 0.709273f, 0.709002f, 0.708732f, 0.708461f, 0.708191f, 0.70792f, 0.707649f, 0.707378f, 0.707107f, 0.706836f,
    0.706564f, 0.706293f, 0.706021f, 0.70575f, 0.705478f, 0.705206f, 0.704934f, 0.704662f, 0.70439f, 0.704118f, 0.703845f, 0.703573f,
    0.7033f, 0.703028f, 0.702755f, 0.702482f, 0.702209f, 0.701936f, 0.701663f, 0.701389f, 0.701116f, 0.700842f, 0.700569f, 0.700295f,
    0.700021f, 0.699747f, 0.699473f, 0.699199f, 0.698925f, 0.698651f, 0.698376f, 0.698102f, 0.697827f, 0.697552f, 0.697278f, 0.697003f,
    0.696728f, 0.696452f, 0.696177f, 0.695902f, 0.695626f, 0.695351f, 0.695075f, 0.694799f, 0.694523f, 0.694248f, 0.693971f, 0.693695f,
    0.693419f, 0.693143f, 0.692866f, 0.69259f, 0.692313f, 0.692036f, 0.691759f, 0.691482f, 0.691205f, 0.690928f, 0.690651f, 0.690373f,
    0.690096f, 0.689818f, 0.689541f, 0.689263f, 0.688985f, 0.688707f, 0.688429f, 0.688151f, 0.687872f, 0.687594f, 0.687315f, 0.687037f,
    0.686758f, 0.686479f, 0.6862f, 0.685921f, 0.685642f, 0.685363f, 0.685084f, 0.684804f, 0.684525f, 0.684245f, 0.683965f, 0.683686f,
    0.683406f, 0.683126f, 0.682846f, 0.682565f, 0.682285f, 0.682005f, 0.681724f, 0.681443f, 0.681163f, 0.680882f, 0.680601f, 0.68032f,
    0.680039f, 0.679758f, 0.679476f, 0.679195f, 0.678913f, 0.678632f, 0.67835f, 0.678068f, 0.677786f, 0.677504f, 0.677222f, 0.67694f,
    0.676658f, 0.676375f, 0.676093f, 0.67581f, 0.675527f, 0.675245f, 0.674962f, 0.674679f, 0.674396f, 0.674112f, 0.673829f, 0.673546f,
    0.673262f, 0.672978f, 0.672695f, 0.672411f, 0.672127f, 0.671843f, 0.671559f, 0.671275f, 0.67099f, 0.670706f, 0.670422f, 0.670137f,
    0.669852f, 0.669567f, 0.669283f, 0.668998f, 0.668713f, 0.668427f, 0.668142f, 0.667857f, 0.667571f, 0.667286f, 0.667f, 0.666714f,
    0.666428f, 0.666142f, 0.665856f, 0.66557f, 0.665284f, 0.664997f, 0.664711f, 0.664424f, 0.664138f, 0.663851f, 0.663564f, 0.663277f,
    0.66299f, 0.662703f, 0.662416f, 0.662128f, 0.661841f, 0.661553f, 0.661266f, 0.660978f, 0.66069f, 0.660402f, 0.660114f, 0.659826f,
    0.659538f, 0.65925f, 0.658961f, 0.658673f, 0.658384f, 0.658095f, 0.657807f, 0.657518f, 0.657229f, 0.65694f, 0.656651f, 0.656361f,
    0.656072f, 0.655782f, 0.655493f, 0.655203f, 0.654913f, 0.654624f, 0.654334f, 0.654044f, 0.653753f, 0.653463f, 0.653173f, 0.652882f,
    0.652592f, 0.652301f, 0.652011f, 0.65172f, 0.651429f, 0.651138f, 0.650847f, 0.650555f, 0.650264f, 0.649973f, 0.649681f, 0.64939f,
    0.649098f, 0.648806f, 0.648514f, 0.648222f, 0.64793f, 0.647638f, 0.647346f, 0.647054f, 0.646761f, 0.646469f, 0.646176f, 0.645883f,
    0.64559f, 0.645298f, 0.645005f, 0.644711f, 0.644418f, 0.644125f, 0.643832f, 0.643538f, 0.643244f, 0.642951f, 0.642657f, 0.642363f,
    0.642069f, 0.641775f, 0.641481f, 0.641187f, 0.640892f, 0.640598f, 0.640303f, 0.640009f, 0.639714f, 0.639419f, 0.639124f, 0.638829f,
    0.638534f, 0.638239f, 0.637944f, 0.637649f, 0.637353f, 0.637058f, 0.636762f, 0.636466f, 0.63617f, 0.635874f, 0.635578f, 0.635282f,
    0.634986f, 0.63469f, 0.634393f, 0.634097f, 0.6338f, 0.633504f, 0.633207f, 0.63291f, 0.632613f, 0.632316f, 0.632019f, 0.631721f,
    0.631424f, 0.631127f, 0.630829f, 0.630532f, 0.630234f, 0.629936f, 0.629638f, 0.62934f, 0.629042f, 0.628744f, 0.628446f, 0.628147f,
    0.627849f, 0.62755f, 0.627252f, 0.626953f, 0.626654f, 0.626355f, 0.626056f, 0.625757f, 0.625458f, 0.625159f, 0.624859f, 0.62456f,
    0.62426f, 0.623961f, 0.623661f, 0.623361f, 0.623061f, 0.622761f, 0.622461f, 0.622161f, 0.621861f, 0.62156f, 0.62126f, 0.620959f,
    0.620659f, 0.620358f, 0.620057f, 0.619756f, 0.619455f, 0.619154f, 0.618853f, 0.618552f, 0.61825f, 0.617949f, 0.617647f, 0.617346f,
    0.617044f, 0.616742f, 0.61644f, 0.616138f, 0.615836f, 0.615534f, 0.615232f, 0.614929f, 0.614627f, 0.614324f, 0.614022f, 0.613719f,
    0.613416f, 0.613113f, 0.61281f, 0.612507f, 0.612204f, 0.611901f, 0.611597f, 0.611294f, 0.61099f, 0.610687f, 0.610383f, 0.610079f,
    0.609775f, 0.609471f, 0.609167f, 0.608863f, 0.608559f, 0.608254f, 0.60795f, 0.607645f, 0.607341f, 0.607036f, 0.606731f, 0.606426f,
    0.606121f, 0.605816f, 0.605511f, 0.605206f, 0.6049f, 0.604595f, 0.60429f, 0.603984f, 0.603678f, 0.603372f, 0.603067f, 0.602761f,
    0.602455f, 0.602148f, 0.601842f, 0.601536f, 0.60123f, 0.600923f, 0.600616f, 0.60031f, 0.600003f, 0.599696f, 0.599389f, 0.599082f,
    0.598775f, 0.598468f, 0.598161f, 0.597853f, 0.597546f, 0.597238f, 0.596931f, 0.596623f, 0.596315f, 0.596007f, 0.595699f, 0.595391f,
    0.595083f, 0.594775f, 0.594466f, 0.594158f, 0.59385f, 0.593541f, 0.593232f, 0.592924f, 0.592615f, 0.592306f, 0.591997f, 0.591688f,
    0.591378f, 0.591069f, 0.59076f, 0.59045f, 0.590141f, 0.589831f, 0.589521f, 0.589212f, 0.588902f, 0.588592f, 0.588282f, 0.587971f,
    0.587661f, 0.587351f, 0.58704f, 0.58673f, 0.586419f, 0.586109f, 0.585798f, 0.585487f, 0.585176f, 0.584865f, 0.584554f, 0.584243f,
    0.583931f, 0.58362f, 0.583309f, 0.582997f, 0.582685f, 0.582374f, 0.582062f, 0.58175f, 0.581438f, 0.581126f, 0.580814f, 0.580502f,
    0.580189f, 0.579877f, 0.579565f, 0.579252f, 0.578939f, 0.578627f, 0.578314f, 0.578001f, 0.577688f, 0.577375f, 0.577062f, 0.576748f,
    0.576435f, 0.576122f, 0.575808f, 0.575495f, 0.575181f, 0.574867f, 0.574553f, 0.574239f, 0.573925f, 0.573611f, 0.573297f, 0.572983f,
    0.572669f, 0.572354f, 0.57204f, 0.571725f, 0.57141f, 0.571096f, 0.570781f, 0.570466f, 0.570151f, 0.569836f, 0.569521f, 0.569205f,
    0.56889f, 0.568574f, 0.568259f, 0.567943f, 0.567628f, 0.567312f, 0.566996f, 0.56668f, 0.566364f, 0.566048f, 0.565732f, 0.565416f,
    0.565099f, 0.564783f, 0.564466f, 0.56415f, 0.563833f, 0.563516f, 0.563199f, 0.562882f, 0.562565f, 0.562248f, 0.561931f, 0.561614f,
    0.561297f, 0.560979f, 0.560662f, 0.560344f, 0.560026f, 0.559709f, 0.559391f, 0.559073f, 0.558755f, 0.558437f, 0.558119f, 0.5578f,
    0.557482f, 0.557164f, 0.556845f, 0.556526f, 0.556208f, 0.555889f, 0.55557f, 0.555251f, 0.554932f, 0.554613f, 0.554294f, 0.553975f,
    0.553656f, 0.553336f, 0.553017f, 0.552697f, 0.552378f, 0.552058f, 0.551738f, 0.551418f, 0.551098f, 0.550778f, 0.550458f, 0.550138f,
    0.549817f, 0.549497f, 0.549177f, 0.548856f, 0.548536f, 0.548215f, 0.547894f, 0.547573f, 0.547252f, 0.546931f, 0.54661f, 0.546289f,
    0.545968f, 0.545646f, 0.545325f, 0.545003f, 0.544682f, 0.54436f, 0.544039f, 0.543717f, 0.543395f, 0.543073f, 0.542751f, 0.542429f,
    0.542106f, 0.541784f, 0.541462f, 0.541139f, 0.540817f, 0.540494f, 0.540171f, 0.539849f, 0.539526f, 0.539203f, 0.53888f, 0.538557f,
    0.538234f, 0.53791f, 0.537587f, 0.537264f, 0.53694f, 0.536617f, 0.536293f, 0.535969f, 0.535645f, 0.535322f, 0.534998f, 0.534674f,
    0.534349f, 0.534025f, 0.533701f, 0.533377f, 0.533052f, 0.532728f, 0.532403f, 0.532078f, 0.531754f, 0.531429f, 0.531104f, 0.530779f,
    0.530454f, 0.530129f, 0.529804f, 0.529478f, 0.529153f, 0.528828f, 0.528502f, 0.528176f, 0.527851f, 0.527525f, 0.527199f, 0.526873f,
    0.526547f, 0.526221f, 0.525895f, 0.525569f, 0.525243f, 0.524916f, 0.52459f, 0.524263f, 0.523937f, 0.52361f, 0.523283f, 0.522956f,
    0.522629f, 0.522302f, 0.521975f, 0.521648f, 0.521321f, 0.520994f, 0.520666f, 0.520339f, 0.520011f, 0.519684f, 0.519356f, 0.519028f,
    0.5187f, 0.518372f, 0.518045f, 0.517716f, 0.517388f, 0.51706f, 0.516732f, 0.516403f, 0.516075f, 0.515746f, 0.515418f, 0.515089f,
    0.51476f, 0.514432f, 0.514103f, 0.513774f, 0.513445f, 0.513116f, 0.512786f, 0.512457f, 0.512128f, 0.511798f, 0.511469f, 0.511139f,
    0.51081f, 0.51048f, 0.51015f, 0.50982f, 0.50949f, 0.50916f, 0.50883f, 0.5085f, 0.50817f, 0.507839f, 0.507509f, 0.507179f, 0.506848f,
    0.506517f, 0.506187f, 0.505856f, 0.505525f, 0.505194f, 0.504863f, 0.504532f, 0.504201f, 0.50387f, 0.503538f, 0.503207f, 0.502876f,
    0.502544f, 0.502212f, 0.501881f, 0.501549f, 0.501217f, 0.500885f, 0.500553f, 0.500221f, 0.499889f, 0.499557f, 0.499225f, 0.498893f,
    0.49856f, 0.498228f, 0.497895f, 0.497563f, 0.49723f, 0.496897f, 0.496564f, 0.496231f, 0.495898f, 0.495565f, 0.495232f, 0.494899f,
    0.494566f, 0.494232f, 0.493899f, 0.493565f, 0.493232f, 0.492898f, 0.492564f, 0.492231f, 0.491897f, 0.491563f, 0.491229f, 0.490895f,
    0.490561f, 0.490226f, 0.489892f, 0.489558f, 0.489223f, 0.488889f, 0.488554f, 0.48822f, 0.487885f, 0.48755f, 0.487215f, 0.48688f,
    0.486545f, 0.48621f, 0.485875f, 0.48554f, 0.485205f, 0.484869f, 0.484534f, 0.484198f, 0.483863f, 0.483527f, 0.483191f, 0.482856f,
    0.48252f, 0.482184f, 0.481848f, 0.481512f, 0.481176f, 0.480839f, 0.480503f, 0.480167f, 0.47983f, 0.479494f, 0.479157f, 0.478821f,
    0.478484f, 0.478147f, 0.47781f, 0.477473f, 0.477136f, 0.476799f, 0.476462f, 0.476125f, 0.475788f, 0.47545f, 0.475113f, 0.474775f,
    0.474438f, 0.4741f, 0.473763f, 0.473425f, 0.473087f, 0.472749f, 0.472411f, 0.472073f, 0.471735f, 0.471397f, 0.471058f, 0.47072f,
    0.470382f, 0.470043f, 0.469705f, 0.469366f, 0.469028f, 0.468689f, 0.46835f, 0.468011f, 0.467672f, 0.467333f, 0.466994f, 0.466655f,
    0.466316f, 0.465976f, 0.465637f, 0.465298f, 0.464958f, 0.464619f, 0.464279f, 0.463939f, 0.4636f, 0.46326f, 0.46292f, 0.46258f,
    0.46224f, 0.4619f, 0.46156f, 0.461219f, 0.460879f, 0.460539f, 0.460198f, 0.459858f, 0.459517f, 0.459177f, 0.458836f, 0.458495f,
    0.458154f, 0.457813f, 0.457472f, 0.457131f, 0.45679f, 0.456449f, 0.456108f, 0.455766f, 0.455425f, 0.455084f, 0.454742f, 0.4544f,
    0.454059f, 0.453717f, 0.453375f, 0.453033f, 0.452692f, 0.45235f, 0.452008f, 0.451665f, 0.451323f, 0.450981f, 0.450639f, 0.450296f,
    0.449954f, 0.449611f, 0.449269f, 0.448926f, 0.448583f, 0.448241f, 0.447898f, 0.447555f, 0.447212f, 0.446869f, 0.446526f, 0.446183f,
    0.445839f, 0.445496f, 0.445153f, 0.444809f, 0.444466f, 0.444122f, 0.443779f, 0.443435f, 0.443091f, 0.442747f, 0.442403f, 0.442059f,
    0.441715f, 0.441371f, 0.441027f, 0.440683f, 0.440339f, 0.439994f, 0.43965f, 0.439305f, 0.438961f, 0.438616f, 0.438272f, 0.437927f,
    0.437582f, 0.437237f, 0.436892f, 0.436547f, 0.436202f, 0.435857f, 0.435512f, 0.435167f, 0.434821f, 0.434476f, 0.434131f, 0.433785f,
    0.433439f, 0.433094f, 0.432748f, 0.432402f, 0.432057f, 0.431711f, 0.431365f, 0.431019f, 0.430673f, 0.430326f, 0.42998f, 0.429634f,
    0.429288f, 0.428941f, 0.428595f, 0.428248f, 0.427902f, 0.427555f, 0.427208f, 0.426862f, 0.426515f, 0.426168f, 0.425821f, 0.425474f,
    0.425127f, 0.42478f, 0.424432f, 0.424085f, 0.423738f, 0.42339f, 0.423043f, 0.422695f, 0.422348f, 0.422f, 0.421653f, 0.421305f,
    0.420957f, 0.420609f, 0.420261f, 0.419913f, 0.419565f, 0.419217f, 0.418869f, 0.41852f, 0.418172f, 0.417824f, 0.417475f, 0.417127f,
    0.416778f, 0.41643f, 0.416081f, 0.415732f, 0.415383f, 0.415034f, 0.414685f, 0.414336f, 0.413987f, 0.413638f, 0.413289f, 0.41294f,
    0.412591f, 0.412241f, 0.411892f, 0.411542f, 0.411193f, 0.410843f, 0.410494f, 0.410144f, 0.409794f, 0.409444f, 0.409094f, 0.408744f,
    0.408394f, 0.408044f, 0.407694f, 0.407344f, 0.406994f, 0.406643f, 0.406293f, 0.405942f, 0.405592f, 0.405241f, 0.404891f, 0.40454f,
    0.404189f, 0.403838f, 0.403488f, 0.403137f, 0.402786f, 0.402435f, 0.402084f, 0.401732f, 0.401381f, 0.40103f, 0.400679f, 0.400327f,
    0.399976f, 0.399624f, 0.399273f, 0.398921f, 0.398569f, 0.398218f, 0.397866f, 0.397514f, 0.397162f, 0.39681f, 0.396458f, 0.396106f,
    0.395754f, 0.395401f, 0.395049f, 0.394697f, 0.394344f, 0.393992f, 0.39364f, 0.393287f, 0.392934f, 0.392582f, 0.392229f, 0.391876f,
    0.391523f, 0.39117f, 0.390817f, 0.390464f, 0.390111f, 0.389758f, 0.389405f, 0.389052f, 0.388698f, 0.388345f, 0.387992f, 0.387638f,
    0.387285f, 0.386931f, 0.386577f, 0.386224f, 0.38587f, 0.385516f, 0.385162f, 0.384808f, 0.384454f, 0.3841f, 0.383746f, 0.383392f,
    0.383038f, 0.382683f, 0.382329f, 0.381975f, 0.38162f, 0.381266f, 0.380911f, 0.380557f, 0.380202f, 0.379847f, 0.379492f, 0.379138f,
    0.378783f, 0.378428f, 0.378073f, 0.377718f, 0.377363f, 0.377007f, 0.376652f, 0.376297f, 0.375942f, 0.375586f, 0.375231f, 0.374875f,
    0.37452f, 0.374164f, 0.373808f, 0.373453f, 0.373097f, 0.372741f, 0.372385f, 0.372029f, 0.371673f, 0.371317f, 0.370961f, 0.370605f,
    0.370249f, 0.369892f, 0.369536f, 0.36918f, 0.368823f, 0.368467f, 0.36811f, 0.367754f, 0.367397f, 0.36704f, 0.366684f, 0.366327f,
    0.36597f, 0.365613f, 0.365256f, 0.364899f, 0.364542f, 0.364185f, 0.363828f, 0.36347f, 0.363113f, 0.362756f, 0.362398f, 0.362041f,
    0.361683f, 0.361326f, 0.360968f, 0.360611f, 0.360253f, 0.359895f, 0.359537f, 0.359179f, 0.358821f, 0.358463f, 0.358105f, 0.357747f,
    0.357389f, 0.357031f, 0.356673f, 0.356314f, 0.355956f, 0.355598f, 0.355239f, 0.354881f, 0.354522f, 0.354164f, 0.353805f, 0.353446f,
    0.353087f, 0.352729f, 0.35237f, 0.352011f, 0.351652f, 0.351293f, 0.350934f, 0.350575f, 0.350215f, 0.349856f, 0.349497f, 0.349138f,
    0.348778f, 0.348419f, 0.348059f, 0.3477f, 0.34734f, 0.34698f, 0.346621f, 0.346261f, 0.345901f, 0.345541f, 0.345181f, 0.344821f,
    0.344461f, 0.344101f, 0.343741f, 0.343381f, 0.343021f, 0.342661f, 0.3423f, 0.34194f, 0.34158f, 0.341219f, 0.340859f, 0.340498f,
    0.340138f, 0.339777f, 0.339416f, 0.339055f, 0.338695f, 0.338334f, 0.337973f, 0.337612f, 0.337251f, 0.33689f, 0.336529f, 0.336168f,
    0.335806f, 0.335445f, 0.335084f, 0.334722f, 0.334361f, 0.334f, 0.333638f, 0.333277f, 0.332915f, 0.332553f, 0.332192f, 0.33183f,
    0.331468f, 0.331106f, 0.330744f, 0.330382f, 0.33002f, 0.329658f, 0.329296f, 0.328934f, 0.328572f, 0.32821f, 0.327848f, 0.327485f,
    0.327123f, 0.32676f, 0.326398f, 0.326035f, 0.325673f, 0.32531f, 0.324948f, 0.324585f, 0.324222f, 0.323859f, 0.323497f, 0.323134f,
    0.322771f, 0.322408f, 0.322045f, 0.321682f, 0.321318f, 0.320955f, 0.320592f, 0.320229f, 0.319865f, 0.319502f, 0.319139f, 0.318775f,
    0.318412f, 0.318048f, 0.317684f, 0.317321f, 0.316957f, 0.316593f, 0.31623f, 0.315866f, 0.315502f, 0.315138f, 0.314774f, 0.31441f,
    0.314046f, 0.313682f, 0.313318f, 0.312953f, 0.312589f, 0.312225f, 0.31186f, 0.311496f, 0.311132f, 0.310767f, 0.310403f, 0.310038f,
    0.309673f, 0.309309f, 0.308944f, 0.308579f, 0.308214f, 0.30785f, 0.307485f, 0.30712f, 0.306755f, 0.30639f, 0.306025f, 0.30566f,
    0.305294f, 0.304929f, 0.304564f, 0.304199f, 0.303833f, 0.303468f, 0.303103f, 0.302737f, 0.302372f, 0.302006f, 0.30164f, 0.301275f,
    0.300909f, 0.300543f, 0.300177f, 0.299812f, 0.299446f, 0.29908f, 0.298714f, 0.298348f, 0.297982f, 0.297616f, 0.29725f, 0.296883f,
    0.296517f, 0.296151f, 0.295785f, 0.295418f, 0.295052f, 0.294685f, 0.294319f, 0.293952f, 0.293586f, 0.293219f, 0.292853f, 0.292486f,
    0.292119f, 0.291752f, 0.291385f, 0.291019f, 0.290652f, 0.290285f, 0.289918f, 0.289551f, 0.289184f, 0.288816f, 0.288449f, 0.288082f,
    0.287715f, 0.287347f, 0.28698f, 0.286613f, 0.286245f, 0.285878f, 0.28551f, 0.285143f, 0.284775f, 0.284408f, 0.28404f, 0.283672f,
    0.283304f, 0.282937f, 0.282569f, 0.282201f, 0.281833f, 0.281465f, 0.281097f, 0.280729f, 0.280361f, 0.279993f, 0.279624f, 0.279256f,
    0.278888f, 0.27852f, 0.278151f, 0.277783f, 0.277415f, 0.277046f, 0.276678f, 0.276309f, 0.27594f, 0.275572f, 0.275203f, 0.274834f,
    0.274466f, 0.274097f, 0.273728f, 0.273359f, 0.27299f, 0.272621f, 0.272252f, 0.271883f, 0.271514f, 0.271145f, 0.270776f, 0.270407f,
    0.270038f, 0.269668f, 0.269299f, 0.26893f, 0.26856f, 0.268191f, 0.267821f, 0.267452f, 0.267082f, 0.266713f, 0.266343f, 0.265973f,
    0.265604f, 0.265234f, 0.264864f, 0.264494f, 0.264125f, 0.263755f, 0.263385f, 0.263015f, 0.262645f, 0.262275f, 0.261905f, 0.261534f,
    0.261164f, 0.260794f, 0.260424f, 0.260054f, 0.259683f, 0.259313f, 0.258943f, 0.258572f, 0.258202f, 0.257831f, 0.257461f, 0.25709f,
    0.256719f, 0.256349f, 0.255978f, 0.255607f, 0.255236f, 0.254866f, 0.254495f, 0.254124f, 0.253753f, 0.253382f, 0.253011f, 0.25264f,
    0.252269f, 0.251898f, 0.251527f, 0.251155f, 0.250784f, 0.250413f, 0.250042f, 0.24967f, 0.249299f, 0.248928f, 0.248556f, 0.248185f,
    0.247813f, 0.247442f, 0.24707f, 0.246698f, 0.246327f, 0.245955f, 0.245583f, 0.245212f, 0.24484f, 0.244468f, 0.244096f, 0.243724f,
    0.243352f, 0.24298f, 0.242608f, 0.242236f, 0.241864f, 0.241492f, 0.24112f, 0.240748f, 0.240375f, 0.240003f, 0.239631f, 0.239258f,
    0.238886f, 0.238514f, 0.238141f, 0.237769f, 0.237396f, 0.237024f, 0.236651f, 0.236278f, 0.235906f, 0.235533f, 0.23516f, 0.234788f,
    0.234415f, 0.234042f, 0.233669f, 0.233296f, 0.232923f, 0.23255f, 0.232177f, 0.231804f, 0.231431f, 0.231058f, 0.230685f, 0.230312f,
    0.229939f, 0.229565f, 0.229192f, 0.228819f, 0.228445f, 0.228072f, 0.227699f, 0.227325f, 0.226952f, 0.226578f, 0.226205f, 0.225831f,
    0.225458f, 0.225084f, 0.22471f, 0.224337f, 0.223963f, 0.223589f, 0.223215f, 0.222841f, 0.222468f, 0.222094f, 0.22172f, 0.221346f,
    0.220972f, 0.220598f, 0.220224f, 0.21985f, 0.219475f, 0.219101f, 0.218727f, 0.218353f, 0.217979f, 0.217604f, 0.21723f, 0.216856f,
    0.216481f, 0.216107f, 0.215732f, 0.215358f, 0.214983f, 0.214609f, 0.214234f, 0.21386f, 0.213485f, 0.21311f, 0.212736f, 0.212361f,
    0.211986f, 0.211611f, 0.211237f, 0.210862f, 0.210487f, 0.210112f, 0.209737f, 0.209362f, 0.208987f, 0.208612f, 0.208237f, 0.207862f,
    0.207487f, 0.207111f, 0.206736f, 0.206361f, 0.205986f, 0.20561f, 0.205235f, 0.20486f, 0.204484f, 0.204109f, 0.203734f, 0.203358f,
    0.202983f, 0.202607f, 0.202231f, 0.201856f, 0.20148f, 0.201105f, 0.200729f, 0.200353f, 0.199978f, 0.199602f, 0.199226f, 0.19885f,
    0.198474f, 0.198098f, 0.197723f, 0.197347f, 0.196971f, 0.196595f, 0.196219f, 0.195843f, 0.195466f, 0.19509f, 0.194714f, 0.194338f,
    0.193962f, 0.193586f, 0.193209f, 0.192833f, 0.192457f, 0.19208f, 0.191704f, 0.191328f, 0.190951f, 0.190575f, 0.190198f, 0.189822f,
    0.189445f, 0.189069f, 0.188692f, 0.188315f, 0.187939f, 0.187562f, 0.187185f, 0.186809f, 0.186432f, 0.186055f, 0.185678f, 0.185301f,
    0.184925f, 0.184548f, 0.184171f, 0.183794f, 0.183417f, 0.18304f, 0.182663f, 0.182286f, 0.181909f, 0.181532f, 0.181154f, 0.180777f,
    0.1804f, 0.180023f, 0.179646f, 0.179268f, 0.178891f, 0.178514f, 0.178136f, 0.177759f, 0.177382f, 0.177004f, 0.176627f, 0.176249f,
    0.175872f, 0.175494f, 0.175117f, 0.174739f, 0.174362f, 0.173984f, 0.173606f, 0.173229f, 0.172851f, 0.172473f, 0.172095f, 0.171718f,
    0.17134f, 0.170962f, 0.170584f, 0.170206f, 0.169828f, 0.16945f, 0.169072f, 0.168694f, 0.168316f, 0.167938f, 0.16756f, 0.167182f,
    0.166804f, 0.166426f, 0.166048f, 0.16567f, 0.165291f, 0.164913f, 0.164535f, 0.164157f, 0.163778f, 0.1634f, 0.163022f, 0.162643f,
    0.162265f, 0.161886f, 0.161508f, 0.161129f, 0.160751f, 0.160372f, 0.159994f, 0.159615f, 0.159237f, 0.158858f, 0.15848f, 0.158101f,
    0.157722f, 0.157343f, 0.156965f, 0.156586f, 0.156207f, 0.155828f, 0.15545f, 0.155071f, 0.154692f, 0.154313f, 0.153934f, 0.153555f,
    0.153176f, 0.152797f, 0.152418f, 0.152039f, 0.15166f, 0.151281f, 0.150902f, 0.150523f, 0.150144f, 0.149765f, 0.149385f, 0.149006f,
    0.148627f, 0.148248f, 0.147868f, 0.147489f, 0.14711f, 0.14673f, 0.146351f, 0.145972f, 0.145592f, 0.145213f, 0.144833f, 0.144454f,
    0.144075f, 0.143695f, 0.143316f, 0.142936f, 0.142556f, 0.142177f, 0.141797f, 0.141418f, 0.141038f, 0.140658f, 0.140279f, 0.139899f,
    0.139519f, 0.139139f, 0.13876f, 0.13838f, 0.138f, 0.13762f, 0.13724f, 0.13686f, 0.13648f, 0.136101f, 0.135721f, 0.135341f,
    0.134961f, 0.134581f, 0.134201f, 0.133821f, 0.133441f, 0.133061f, 0.13268f, 0.1323f, 0.13192f, 0.13154f, 0.13116f, 0.13078f,
    0.130399f, 0.130019f, 0.129639f, 0.129259f, 0.128878f, 0.128498f, 0.128118f, 0.127737f, 0.127357f, 0.126977f, 0.126596f, 0.126216f,
    0.125835f, 0.125455f, 0.125075f, 0.124694f, 0.124314f, 0.123933f, 0.123552f, 0.123172f, 0.122791f, 0.122411f, 0.12203f, 0.121649f,
    0.121269f, 0.120888f, 0.120507f, 0.120127f, 0.119746f, 0.119365f, 0.118984f, 0.118604f, 0.118223f, 0.117842f, 0.117461f, 0.11708f,
    0.1167f, 0.116319f, 0.115938f, 0.115557f, 0.115176f, 0.114795f, 0.114414f, 0.114033f, 0.113652f, 0.113271f, 0.11289f, 0.112509f,
    0.112128f, 0.111747f, 0.111366f, 0.110984f, 0.110603f, 0.110222f, 0.109841f, 0.10946f, 0.109079f, 0.108697f, 0.108316f, 0.107935f,
    0.107554f, 0.107172f, 0.106791f, 0.10641f, 0.106028f, 0.105647f, 0.105266f, 0.104884f, 0.104503f, 0.104122f, 0.10374f, 0.103359f,
    0.102977f, 0.102596f, 0.102214f, 0.101833f, 0.101451f, 0.10107f, 0.100688f, 0.100307f, 0.099925f, 0.099544f, 0.099162f, 0.09878f,
    0.098399f, 0.098017f, 0.097635f, 0.097254f, 0.096872f, 0.09649f, 0.096109f, 0.095727f, 0.095345f, 0.094963f, 0.094582f, 0.0942f,
    0.093818f, 0.093436f, 0.093055f, 0.092673f, 0.092291f, 0.091909f, 0.091527f, 0.091145f, 0.090763f, 0.090381f, 0.089999f, 0.089617f,
    0.089236f, 0.088854f, 0.088472f, 0.08809f, 0.087708f, 0.087326f, 0.086943f, 0.086561f, 0.086179f, 0.085797f, 0.085415f, 0.085033f,
    0.084651f, 0.084269f, 0.083887f, 0.083505f, 0.083122f, 0.08274f, 0.082358f, 0.081976f, 0.081594f, 0.081211f, 0.080829f, 0.080447f,
    0.080065f, 0.079682f, 0.0793f, 0.078918f, 0.078536f, 0.078153f, 0.077771f, 0.077389f, 0.077006f, 0.076624f, 0.076241f, 0.075859f,
    0.075477f, 0.075094f, 0.074712f, 0.074329f, 0.073947f, 0.073565f, 0.073182f, 0.0728f, 0.072417f, 0.072035f, 0.071652f, 0.07127f,
    0.070887f, 0.070505f, 0.070122f, 0.069739f, 0.069357f, 0.068974f, 0.068592f, 0.068209f, 0.067827f, 0.067444f, 0.067061f, 0.066679f,
    0.066296f, 0.065913f, 0.065531f, 0.065148f, 0.064765f, 0.064383f, 0.064f, 0.063617f, 0.063234f, 0.062852f, 0.062469f, 0.062086f,
    0.061704f, 0.061321f, 0.060938f, 0.060555f, 0.060172f, 0.05979f, 0.059407f, 0.059024f, 0.058641f, 0.058258f, 0.057875f, 0.057493f,
    0.05711f, 0.056727f, 0.056344f, 0.055961f, 0.055578f, 0.055195f, 0.054812f, 0.054429f, 0.054046f, 0.053664f, 0.053281f, 0.052898f,
    0.052515f, 0.052132f, 0.051749f, 0.051366f, 0.050983f, 0.0506f, 0.050217f, 0.049834f, 0.049451f, 0.049068f, 0.048685f, 0.048302f,
    0.047919f, 0.047535f, 0.047152f, 0.046769f, 0.046386f, 0.046003f, 0.04562f, 0.045237f, 0.044854f, 0.044471f, 0.044088f, 0.043705f,
    0.043321f, 0.042938f, 0.042555f, 0.042172f, 0.041789f, 0.041406f, 0.041022f, 0.040639f, 0.040256f, 0.039873f, 0.03949f, 0.039107f,
    0.038723f, 0.03834f, 0.037957f, 0.037574f, 0.03719f, 0.036807f, 0.036424f, 0.036041f, 0.035657f, 0.035274f, 0.034891f, 0.034508f,
    0.034124f, 0.033741f, 0.033358f, 0.032975f, 0.032591f, 0.032208f, 0.031825f, 0.031441f, 0.031058f, 0.030675f, 0.030291f, 0.029908f,
    0.029525f, 0.029142f, 0.028758f, 0.028375f, 0.027991f, 0.027608f, 0.027225f, 0.026841f, 0.026458f, 0.026075f, 0.025691f, 0.025308f,
    0.024925f, 0.024541f, 0.024158f, 0.023774f, 0.023391f, 0.023008f, 0.022624f, 0.022241f, 0.021857f, 0.021474f, 0.021091f, 0.020707f,
    0.020324f, 0.01994f, 0.019557f, 0.019174f, 0.01879f, 0.018407f, 0.018023f, 0.01764f, 0.017256f, 0.016873f, 0.01649f, 0.016106f,
    0.015723f, 0.015339f, 0.014956f, 0.014572f, 0.014189f, 0.013805f, 0.013422f, 0.013038f, 0.012655f, 0.012272f, 0.011888f, 0.011505f,
    0.011121f, 0.010738f, 0.010354f, 0.009971f, 0.009587f, 0.009204f, 0.00882f, 0.008437f, 0.008053f, 0.00767f, 0.007286f, 0.006903f,
    0.006519f, 0.006136f, 0.005752f, 0.005369f, 0.004985f, 0.004602f, 0.004218f, 0.003835f, 0.003451f, 0.003068f, 0.002684f, 0.002301f,
    0.001917f, 0.001534f, 0.00115f, 0.000767f, 0.000383f};
short g_fractal_height;
unsigned char *g_fractal_map;
