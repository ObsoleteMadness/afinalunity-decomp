/** @file astromap.cpp
 *  @brief astro\astromap.cpp: map positions of the star chart (a sector coordinate pair, a clear/copyable position record) and the
 *  description record built from the star-chart data.
 *
 *  DOS STTNG.OVL 0x50b28-0x522b0.  Layouts recovered from the field accesses; the 0xffff fill means "no position".  Game logic is
 *  the same on DOS and Mac; nothing here is platform code.  Compiled with Watcom 10.0a `-3s -od -d2 -s` and compared by
 *  tools/src/verify_trek.py. */

#include <stddef.h>
#include "exit_codes.h"
#include "platform.h"
#include "astro_codes.h"
#include "map_picture.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "aststruc.h"
#include "config.h"
#include "crt.h"
#include "diff.h"
#include "fvfaudio.h"
#include "lowlevel.h"
#include "sprite.h"
#include "sttng.h"
#include "universe.h"
#include "util.h"
#include "draft_compat.h"
#include "resmgr.h"
#include "astro.h"
#include "globe.h"
#include "screen_point.h"
#include "astro_course.h"
#define PER_MILLE 1000
#define SMALLEST_STAR 840                /**< per mille of its class's size, before the chance part */
#define SMALLEST_BODY 750
#define BODY_PICTURE 120                 /**< side of a planet's or moon's picture */
#define STAR_PICTURE 100                 /**< side of a star's */
#define SECONDS_PER_MINUTE 60            /**< of an angle, as positions are written */
#define SECONDS_PER_DEGREE 3600
#define MAP_UNITS_PER_SECOND 300
#define COLOR_BACKDROP 0xd               /**< the colour round a planet; it is not remapped */
#define FARTHER_THAN_ANY 16000           /**< start of a search for the nearest colour */


/** @brief A point at (px, py).
 *  @note DOS VA 0x50b28. */
ScreenPoint::ScreenPoint(short px, short py)
{
  x = px;
  y = py;
}

/** @brief Sets the cell.
 *  @note DOS VA 0x51e4c. */
void SpaceCorner::set(unsigned short x, unsigned short y, unsigned short z)
{
  this->x = x;
  this->y = y;
  this->z = z;
}

/** @brief Sets the cell.
 *  @note DOS VA 0x51ed8. */
void SectorCorner::set(unsigned short z, unsigned short y, unsigned short x)
{
  this->z = z;
  this->y = y;
  this->x = x;
}

/** @brief A click box or a selection with no place.
 *  @note DOS VA 0x51f64. */
AstroBox::AstroBox()
{
  clear();
}

/** @brief Copies the place, the position and the size.
 *  @note DOS VA 0x51f8c. */
AstroBox &AstroBox::operator=(const AstroBox &source)
{
  x = source.x;
  y = source.y;
  base_y = source.base_y;
  w = source.w;
  h = source.h;
  loc.sector = source.loc.sector;
  loc.system = source.loc.system;
  loc.planet = source.loc.planet;
  loc.moon = source.loc.moon;
  loc.station = source.loc.station;
  loc.body = source.loc.body;
  special = source.special;
  return *this;
}

/** @brief Selects nothing: every index -1, position and size 0.
 *  @note DOS VA 0x5204c. */
void AstroBox::clear()
{
  x = 0;
  y = 0;
  base_y = 0;
  w = 0;
  h = 0;
  loc.sector = -1;
  loc.system = -1;
  loc.planet = -1;
  loc.moon = -1;
  loc.station = -1;
  loc.body = -1;
  special = -1;
}

/** @brief Clears a selection but for its sector.
 *  @note DOS VA 0x520c9. */
void AstroBox::clear_places()
{
  x = 0;
  y = 0;
  base_y = 0;
  w = 0;
  h = 0;
  loc.system = -1;
  loc.planet = -1;
  loc.moon = -1;
  loc.station = -1;
  loc.body = -1;
  special = -1;
}

/** @brief Clears a selection but for its sector and system.
 *  @note DOS VA 0x5213e. */
void AstroBox::clear_inside_sector()
{
  x = 0;
  y = 0;
  base_y = 0;
  w = 0;
  h = 0;
  loc.planet = -1;
  loc.moon = -1;
  loc.station = -1;
  loc.body = -1;
  special = -1;
}

/** @brief Both corners from the default ones (0, 0, 0).
 *  @note DOS VA 0x51ad4. */
AstroCoordPair::AstroCoordPair()
{
  space.set(aststruc_first_default_z(), aststruc_first_default_y(), aststruc_first_default_x());
  sector.set(aststruc_second_default_z(), aststruc_second_default_y(), aststruc_second_default_x());
}

/** @brief Sets both corners.
 *  @note DOS VA 0x51b81. */
void AstroCoordPair::set(short a0, short a1, short a2, short b0, short b1, short b2)
{
  space.set(a0, a1, a2);
  sector.set(b0, b1, b2);
}

/** @brief A destination with its own copy of the name (0 for none).
 *  @note DOS VA 0x5223d. */
AstroCourse::AstroCourse(char *name, AstroPoint from, AstroPoint to, TriggerHandlerFunction encounter, long unused_id, short sector, signed char kind,
                         short system, short planet, signed char flag, signed char unused_default_flag)
{
  if (name != 0) this->name = util_strdup(name); else this->name = 0;
  this->from = from;
  this->to = to;
  this->encounter = encounter;
  this->unused_id = unused_id;
  this->sector = sector;
  this->kind = kind;
  this->system = system;
  this->planet = planet;
  this->flag = flag;
  this->unused_default_flag = unused_default_flag;
}


/** Scratch planet/moon globe generator record (first byte set to 1 before fractal_generate_planet; address passed to the fractal_* and astro_50a* setters). [inf] (DOS 0x21035c) */
extern PlanetGlobe g_globe_gen_params;  /**< DOS 0x21035c */
void astromap_nop(void);


/** Remap an image (width, height, then pixels) from its own palette onto the screen palette: colours first..first+count
 *  of the image take the nearest screen colour by summed RGB distance, colour 0xd stays 0xd, the rest map to 0.
 *  @note DOS VA 0x50b58 [asm]; astromap uses it for the star-chart image (128 colours from 128). */
void astromap_remap_image(short *image, signed char *palette, int count, int first)
{
  unsigned char map[256];
  int i;
  unsigned char *p;
  short *q;
  int pixels;
  short b;
  short best_distance;
  short r;
  short distance;
  short j;
  short best;
  short d;
  short width;
  short height;
  short g;

  for (i = 0; i < count; i++) {
    best_distance = FARTHER_THAN_ANY;
    best = 0;
    p = &g_palette[0].r;
    b = palette[i * sizeof(PaletteRgb) + 2];
    g = palette[i * sizeof(PaletteRgb) + 1];
    r = palette[i * sizeof(PaletteRgb)];
    for (j = 0; j < 256; j++) {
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
    map[i + first] = best;
  }
  q = image;
  width = *q++;
  height = *q++;
  p = (unsigned char *)q;
  pixels = width * height;
  map[COLOR_BACKDROP] = COLOR_BACKDROP;
  for (i = 0; i < pixels; i++)
    *p++ = map[*p];
}

ListNode *astromap_build_system_images(AstroSystem *system);
/** @brief Reads the sector that holds a cell from astromap.db and builds the images of the system at that cell; 0 when there is none.
 *  @note DOS VA 0x50d03, 498 bytes. */
ListNode *astromap_find_system_images(int x,int y,int z)
{
  int first;
  int next;
  int file;
  int i;
  int size;
  AstroSector *sector;
  AstroSystem *system;
  int cell;
  char unused;

  if (x < 0 || x >= GALAXY_CELLS) {
    sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
  }
  if (y < 0 || y >= GALAXY_CELLS) {
    sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
  }
  if (z < 0 || z >= GALAXY_CELLS) {
    sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
  }
  cell = x / CELL_LIGHT_YEARS + y / CELL_LIGHT_YEARS * 8 + z / CELL_LIGHT_YEARS * 64;
  file = resmgr_stream_open("astromap.db",&size);
  resmgr_stream_seek(file,cell << 2,0);
  resmgr_stream_read(file,&first,sizeof(first));
  resmgr_stream_read(file,&next,sizeof(next));
  FILE_ORDER(first);
  FILE_ORDER(next);
  size = next - first;
  sector = (AstroSector *)mem_alloc(LAYOUT_SPACE(size),"astromap","..\\astro\\astromap.cpp",0xad);
  resmgr_stream_seek(file,first,0);
  resmgr_stream_read(file,sector,size);
  resmgr_stream_close(file);
#if !defined(PLATFORM_DOS)
  {
    char *image = (char *)mem_alloc(size,"astromap","..\\astro\\astromap.cpp",__LINE__);
    memcpy(image,sector,size);
    RECORDS_COPY(sector + 1,RECORDS_COPY(sector,image,AstroSector,1),AstroSystem,sector->system_count);
    mem_free(image,"..\\astro\\astromap.cpp",__LINE__);
  }
#endif
  unused = 0;
  system = (AstroSystem *)(sector + 1);
  for (i = 0; i < sector->system_count; i++) {
    if (system->pos.x == x && system->pos.y == y && system->pos.z == z) {
      return astromap_build_system_images(system);
    }
    system++;
  }
  mem_free(sector,"..\\astro\\astromap.cpp",0xbe);
  return 0;
}

/** A rendered star, planet, or moon and its position on the system map. */
struct AstromapBodyImage {
  AstroPoint position;
  int radius;
  short *bitmap;
};

/** @brief Frees a list of system images with their bitmaps.
 *  @note DOS VA 0x50ef5, 95 bytes. */
void astromap_free_images(ListNode *images)
{
  ListNode *node;
  AstromapBodyImage *image;

  for (node = images; node != 0; node = node->next) {
    image = (AstromapBodyImage *)node->data;
    mem_free(image->bitmap,"..\\astro\\astromap.cpp",0xcb);
  }
  lists_free(images, (ListRelease)mem_free);
}

extern int astromap_star_radii[];  /**< DOS 0x15a18c */
extern int astromap_body_radii[];  /**< DOS 0x15a1a8 */


/** @brief Builds the image list for a star and its planets and moons.
 *  @note DOS VA 0x50f54, 2893 bytes. */
ListNode *astromap_build_system_images(AstroSystem *system)
{
  void *resmgr_load(const char *name, int *size);
  void resmgr_free(void *buffer);
  void universe_gen_planets(AstroSystem *system, int sector_index);
  int planet_index;
  int moon_index;
  int sector_index;
  ListNode *images;
  AstromapBodyImage *image;
  AstroPlanet *planet;
  AstroMoon *moon;

  images = 0;
  image = (AstromapBodyImage *)mem_alloc(sizeof(AstromapBodyImage), "astromap", "..\\astro\\astromap.cpp", 0xe2);
  image->position.z = 0;
  image->position.y = image->position.z;
  image->position.x = image->position.y;
  image->bitmap = (short *)mem_alloc(2 * sizeof(short) + STAR_PICTURE * STAR_PICTURE, "astromap", "..\\astro\\astromap.cpp", 0xe4);
  AstroPoint planet_position;

  short *star_dimensions = image->bitmap;
  *star_dimensions++ = 100;
  *star_dimensions = 100;
  image->radius = astromap_star_radii[system->star_class / STAR_SUBCLASSES];
  int star_radius_variation = crt_rand() % (2 * (PER_MILLE - SMALLEST_STAR));
  star_radius_variation += SMALLEST_STAR;
  image->radius = image->radius * star_radius_variation / PER_MILLE;
  MrgFile *stars_archive = new ("..\\astro\\astromap.cpp", 0xf4) MrgFile("bstars.mrg");
  if (system->star_class / STAR_SUBCLASSES < 0 ||
      system->star_class / STAR_SUBCLASSES > STAR_M / STAR_SUBCLASSES) {
    sttng_fatal_error(EXIT_INTERNAL_ERROR, "Internal Error\n", config_error_exit_code());
  }
  int *star_picture = (int *)stars_archive->entry(system->star_class / STAR_SUBCLASSES);
  memcpy(image->bitmap, star_picture, 2 * sizeof(short) + STAR_PICTURE * STAR_PICTURE);
  delete stars_archive;
  screen_draw_image(0, 0, image->bitmap);
  screen_mark_dirty(0, 0, BODY_PICTURE, BODY_PICTURE);
  screen_update_frame();
  ListNode *palette = (ListNode *)resmgr_load("STANDARD.PAL", resource_size_unused());
  astromap_remap_image(image->bitmap, (signed char *)palette, 128, 128);
  resmgr_free(palette);
  screen_draw_image(0, 0, image->bitmap);
  screen_mark_dirty(0, 0, BODY_PICTURE, BODY_PICTURE);
  screen_update_frame();
  images = lists_push_front(images, image);
  sector_index = system->pos.y * 8 + system->pos.x + system->pos.z * 0x40;
  system->name = 0;
  system->story_planet_name = 0;
  universe_gen_planets(system, sector_index);
  g_globe_gen_params.alloc_surface();
  for (planet_index = 0; planet_index < system->planet_count; planet_index++) {
    planet = &system->planets[planet_index];
    image = (AstromapBodyImage *)mem_alloc(sizeof(AstromapBodyImage), "astromap", "..\\astro\\astromap.cpp", 0x124);
    image->bitmap = (short *)mem_alloc(2 * sizeof(short) + BODY_PICTURE * BODY_PICTURE, "astromap", "..\\astro\\astromap.cpp", 0x125);
    short *planet_dimensions = image->bitmap;
    *planet_dimensions++ = BODY_PICTURE;
    *planet_dimensions = BODY_PICTURE;
    int planet_distance = planet->pos.z * SECONDS_PER_DEGREE + planet->pos.y * SECONDS_PER_MINUTE + planet->pos.x;
    planet_distance *= MAP_UNITS_PER_SECOND;
    int planet_angle = crt_rand() % 360;
    if (((planet_angle == 0 || planet_angle == 90) || planet_angle == 180) || planet_angle == 270) {
      planet_angle++;
    }
    image->position.z = 0;
    if (planet_angle < 90) {
      image->position.x = (long)(planet_distance * cos(planet_angle * 3.1415962 / 180.0));
      image->position.y = (long)(planet_distance * sin(planet_angle * 3.1415962 / 180.0));
    }
    else if (planet_angle < 180) {
      image->position.x = (long)(planet_distance * -cos(planet_angle * 3.1415962 / 180.0));
      image->position.y = (long)(planet_distance * sin(planet_angle * 3.1415962 / 180.0));
    }
    else if (planet_angle < 270) {
      image->position.x = (long)(planet_distance * -cos(planet_angle * 3.1415962 / 180.0));
      image->position.y = (long)(planet_distance * -sin(planet_angle * 3.1415962 / 180.0));
    }
    else {
      image->position.x = (long)(planet_distance * cos(planet_angle * 3.1415962 / 180.0));
      image->position.y = (long)(planet_distance * -sin(planet_angle * 3.1415962 / 180.0));
    }
    image->radius = astromap_body_radii[planet->planet_class];
    int planet_radius_variation = crt_rand() % (2 * (PER_MILLE - SMALLEST_BODY));
    planet_radius_variation += SMALLEST_BODY;
    image->radius = image->radius * planet_radius_variation / PER_MILLE;
    g_globe_gen_params.set_kind(planet->planet_class);
    g_globe_gen_params.set_system((short)PICTURE_SYSTEM(planet->seed));
    g_globe_gen_params.set_picture((short)PICTURE_NUMBER(planet->seed));
    g_globe_gen_params.stale = 1;
    g_globe_gen_params.outdated = 1;
    g_globe_gen_params.generate(1);
    g_globe_gen_params.render(COLOR_BACKDROP);
    memcpy(image->bitmap, g_globe_gen_params.image_pixels(), 2 * sizeof(short) + BODY_PICTURE * BODY_PICTURE);
    screen_draw_image(0, 0, image->bitmap);
    screen_mark_dirty(0, 0, BODY_PICTURE, BODY_PICTURE);
    screen_update_frame();
    images = lists_push_front(images, image);
    planet_position = image->position;
    for (moon_index = 0; moon_index < planet->moon_count; moon_index++) {
      moon = &planet->moons[moon_index];
      image = (AstromapBodyImage *)mem_alloc(sizeof(AstromapBodyImage), "astromap", "..\\astro\\astromap.cpp", 0x17f);
      image->bitmap = (short *)mem_alloc(2 * sizeof(short) + BODY_PICTURE * BODY_PICTURE, "astromap", "..\\astro\\astromap.cpp", 0x180);
      short *moon_dimensions;

      moon_dimensions = image->bitmap;
      *moon_dimensions++ = BODY_PICTURE;
      *moon_dimensions = BODY_PICTURE;
      int moon_distance = (moon->pos.z - planet->pos.z) * SECONDS_PER_DEGREE +
                            (moon->pos.y - planet->pos.y) * SECONDS_PER_MINUTE +
                            moon->pos.x - planet->pos.x;
      moon_distance *= MAP_UNITS_PER_SECOND;
      int moon_angle = crt_rand() % 360;
      if (((moon_angle == 0 || moon_angle == 90) || moon_angle == 180) || moon_angle == 270) {
        moon_angle++;
      }
      image->position.z = 0;
      if (moon_angle < 90) {
        image->position.x = (long)(moon_distance * cos(moon_angle * 3.1415962 / 180.0));
        image->position.y = (long)(moon_distance * sin(moon_angle * 3.1415962 / 180.0));
      }
      else if (moon_angle < 180) {
        image->position.x = (long)(moon_distance * -cos(moon_angle * 3.1415962 / 180.0));
        image->position.y = (long)(moon_distance * sin(moon_angle * 3.1415962 / 180.0));
      }
      else if (moon_angle < 270) {
        image->position.x = (long)(moon_distance * -cos(moon_angle * 3.1415962 / 180.0));
        image->position.y = (long)(moon_distance * -sin(moon_angle * 3.1415962 / 180.0));
      }
      else {
        image->position.x = (long)(moon_distance * cos(moon_angle * 3.1415962 / 180.0));
        image->position.y = (long)(moon_distance * -sin(moon_angle * 3.1415962 / 180.0));
      }
      image->position.x += planet_position.x;
      image->position.y += planet_position.y;
      image->radius = astromap_body_radii[moon->planet_class];
      int moon_radius_variation = crt_rand() % (2 * (PER_MILLE - SMALLEST_BODY));
      moon_radius_variation += SMALLEST_BODY;
      image->radius = image->radius * moon_radius_variation / PER_MILLE;
      g_globe_gen_params.set_kind(moon->planet_class);
      g_globe_gen_params.set_system((short)PICTURE_SYSTEM(moon->seed));
      g_globe_gen_params.set_picture((short)PICTURE_NUMBER(moon->seed));
      g_globe_gen_params.stale = 1;
      g_globe_gen_params.outdated = 1;
      g_globe_gen_params.generate(1);
      g_globe_gen_params.render(COLOR_BACKDROP);
      memcpy(image->bitmap, g_globe_gen_params.image_pixels(), 2 * sizeof(short) + BODY_PICTURE * BODY_PICTURE);
      screen_draw_image(0, 0, image->bitmap);
      screen_mark_dirty(0, 0, BODY_PICTURE, BODY_PICTURE);
      screen_update_frame();
      images = lists_push_front(images, image);
    }
  }
  g_globe_gen_params.free_buffer();
  universe_free_planets(system);
  return images;
}

/** @brief Copy constructor: the same code as the assignment.
 *  @note DOS VA 0x51b4d. */
AstroCoordPair::AstroCoordPair(const AstroCoordPair &source)
{
  space = source.space;
  sector = source.sector;
}

/** @brief Sets both corners from two (x, y, z) triples.
 *  @note DOS VA 0x51bd7. */
void AstroCoordPair::set_corners(unsigned short *first, unsigned short *second)
{
  space.set(first[0], first[1], first[2]);
  sector.set(second[0], second[1], second[2]);
}

/** @brief Sets the first corner; the second becomes (0, 0, 0).
 *  @note DOS VA 0x51c4f. */
void AstroCoordPair::set_first_corner(unsigned short *first)
{
  space.set(first[0], first[1], first[2]);
  sector.set(0, 0, 0);
}

/** @brief Copies both corners.
 *  @note DOS VA 0x51caa. */
AstroCoordPair &AstroCoordPair::operator=(const AstroCoordPair &source)
{
  space = source.space;
  sector = source.sector;
  return *this;
}

/** @brief Copies the first corner and clears the second.
 *  @note DOS VA 0x51cde. */
AstroCoordPair &AstroCoordPair::assign_first_corner(SpaceCorner *corner)
{
  space = *corner;
  sector.set(0, 0, 0);
  return *this;
}

/** @brief Copies the second corner and clears the first.
 *  @note DOS VA 0x51d1b. */
AstroCoordPair &AstroCoordPair::assign_second_corner(SectorCorner *corner)
{
  sector = *corner;
  space.set(0, 0, 0);
  return *this;
}

/** @brief Returns 1 when both corners of two pairs are the same.
 *  @note DOS VA 0x51d58. */
int AstroCoordPair::equals(AstroCoordPair *other)
{
  return space.equals(&other->space) != 0 && sector.equals(&other->sector) != 0;
}

/** @brief Does nothing (an empty inline function).
 *  @note DOS VA 0x51db4, 17 bytes. */
void astromap_nop(void)

{
  return;
}

/** @brief Reads both corners from a file's data and returns the address after them.
 *  @note DOS VA 0x51dc5. */
short *AstroCoordPair::read(short *source)
{
  short *in = source;

  space.x = *in++;
  space.y = *in++;
  space.z = *in++;
  sector.z = *in++;
  sector.y = *in++;
  sector.x = *in++;
  return in;
}

/** @brief Returns 1 when two (x,y,z) corners are the same.
 *  @note DOS VA 0x51e7a, 94 bytes. */
int SpaceCorner::equals(SpaceCorner *other)
{
  int equal;

  if (x == other->x && y == other->y && z == other->z) {
    equal = 1;
  }
  else {
    equal = 0;
  }
  return equal;
}

/** @brief Returns 1 when two (x,y,z) corners are the same (second copy of the inline function).
 *  @note DOS VA 0x51f06, 94 bytes. */
int SectorCorner::equals(SectorCorner *other)
{
  int equal;

  if (z == other->z && y == other->y && x == other->x) {
    equal = 1;
  }
  else {
    equal = 0;
  }
  return equal;
}

/** @brief Makes an AstroCourse without a name or a destination: the default constructor of the class, with the calls of the empty constructors of
 *  its two points written out.  Nothing calls it.
 *  @note DOS VA 0x521aa, 147 bytes. */
AstroCourse *astro_course_init_default(AstroCourse *self)
{
  self->name = 0;
  self = (AstroCourse *)((char *)aststruc_space_point_init(&self->from) - offsetof(AstroCourse, from));
  self = (AstroCourse *)((char *)aststruc_sector_point_init(&self->to) - offsetof(AstroCourse, to));
  self->unused_id = -1;
  self->sector = -1;
  self->kind = -1;
  self->flag = 0;
  self->unused_default_flag = 0;
  self->system = -1;
  self->planet = -1;
  self->encounter = 0;
  return self;
}

/* ---- the globals that this module owns ---- */
int astromap_star_radii[7] = {2376000, 1944000, 1512000, 1080000, 777600, 561600, 216000};
int astromap_body_radii[16] = {72000, 32400, 21600, 18200, 9600, 16600, 8400, 3200, 2560, 5400, 6000, 4400, 14400, 16400, 220000,
    156000};
