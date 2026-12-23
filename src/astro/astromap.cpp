/** @file astromap.cpp
 *  @brief astro\astromap.cpp: map positions of the star chart (a sector coordinate pair, a clear/copyable position record) and the
 *  description record built from the star-chart data.
 *
 *  DOS STTNG.OVL 0x50b28-0x522b0.  Layouts recovered from the field accesses; the 0xffff fill means "no position".  Game logic is
 *  the same on DOS and Mac; nothing here is platform code.  Compiled with Watcom 10.0a `-3s -od -d2 -s` and compared by
 *  tools/src/verify_trek.py. */

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#define NOPROTO_astromap_sector_corner_init
#define NOPROTO_astromap_place_corner_init
#include "protos_loose.h"
#include "draft_compat.h"
#include "resmgr.h"
#include "astro.h"
#include "globe.h"
#include "screen_point.h"
#include "astro_course.h"



extern "C" {
int    aststruc_first_default_x(void);
int    aststruc_first_default_y(void);
int    aststruc_first_default_z(void);
int    aststruc_second_default_x(void);
int    aststruc_second_default_y(void);
int    aststruc_second_default_z(void);
}

/** @brief A point at (px, py).
 *  @note DOS VA 0x50b28. */
ScreenPoint::ScreenPoint(short px, short py)
{
  x = px;
  y = py;
}

/** @brief Fills a Coord3 (first kind).  [dec] 0x51e4c */
void astromap_sector_corner_init(Coord3 *self, unsigned short x, unsigned short y, unsigned short z)
{
  self->x = x;
  self->y = y;
  self->z = z;
}

/** @brief Fills a Coord3 (second kind, at +6 of a position record).  [dec] 0x51ed8
 *  The compiler emits it separately from the first kind, so it is a distinct class in the original. */
void astromap_place_corner_init(Coord3 *self, unsigned short x, unsigned short y, unsigned short z)
{
  self->x = x;
  self->y = y;
  self->z = z;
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
  astromap_sector_corner_init((Coord3 *)a, aststruc_first_default_z(), aststruc_first_default_y(), aststruc_first_default_x());
  astromap_place_corner_init((Coord3 *)b, aststruc_second_default_z(), aststruc_second_default_y(), aststruc_second_default_x());
}

/** @brief Sets both corners.
 *  @note DOS VA 0x51b81. */
void AstroCoordPair::set(short a0, short a1, short a2, short b0, short b1, short b2)
{
  astromap_sector_corner_init((Coord3 *)a, a0, a1, a2);
  astromap_place_corner_init((Coord3 *)b, b0, b1, b2);
}

/** @brief A destination with its own copy of the name (0 for none).
 *  @note DOS VA 0x5223d. */
AstroCourse::AstroCourse(char *name, AstroPoint from, AstroPoint to, long type_value, long unused_1c, short sector, signed char kind,
                         short system, short planet, signed char flag, signed char unused_24)
{
  if (name != 0) this->name = util_strdup(name); else this->name = 0;
  this->from = from;
  this->to = to;
  this->type_value = type_value;
  this->unused_1c = unused_1c;
  this->sector = sector;
  this->kind = kind;
  this->system = system;
  this->planet = planet;
  this->flag = flag;
  this->unused_24 = unused_24;
}



/** Scratch planet/moon globe generator record (first byte set to 1 before fractal_generate_planet; address passed to the fractal_* and astro_50a* setters). [inf] (DOS 0x21035c) */
extern PlanetGlobe g_globe_gen_params;  /**< DOS 0x21035c */
/** Second byte of the globe generator record, set to 1 before fractal_generate_planet. [inf] (DOS 0x21035d) */
extern byte g_globe_gen_ready;  /**< DOS 0x21035d */
void astromap_nop(void);

int crt_rand(void);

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
    best_distance = 16000;
    best = 0;
    p = &g_palette[0].r;
    b = palette[i * 3 + 2];
    g = palette[i * 3 + 1];
    r = palette[i * 3];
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
    map[i + first] = best;
  }
  q = image;
  width = *q++;
  height = *q++;
  p = (unsigned char *)q;
  pixels = width * height;
  map[0xd] = 0xd;
  for (i = 0; i < pixels; i++)
    *p++ = map[*p];
}

ListNode *astromap_build_system_images(AstroSystem *system);
/** @brief Reads the sector that holds a cell from astromap.db and builds the images of the system at that cell; 0 when there is none.
 *  @note DOS VA 0x50d03, 498 bytes. */
int astromap_find_system_images(int x,int y,int z)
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

  if (x < 0 || x >= 0xa0) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  if (y < 0 || y >= 0xa0) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  if (z < 0 || z >= 0xa0) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  cell = x / 20 + y / 20 * 8 + z / 20 * 64;
  file = resmgr_stream_open("astromap.db",&size);
  resmgr_stream_seek(file,cell << 2,0);
  resmgr_stream_read(file,&first,4);
  resmgr_stream_read(file,&next,4);
  size = next - first;
  sector = (AstroSector *)mem_alloc(size,"astromap","..\\astro\\astromap.cpp",0xad);
  resmgr_stream_seek(file,first,0);
  resmgr_stream_read(file,sector,size);
  resmgr_stream_close(file);
  unused = 0;
  system = (AstroSystem *)(sector + 1);
  for (i = 0; i < sector->system_count; i++) {
    if (system->pos.x == x && system->pos.y == y && system->pos.z == z) {
      return (int)astromap_build_system_images(system);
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
  int resmgr_load(const char *name, int *size);
  void resmgr_free(ListNode *buffer);
  void universe_gen_planets(int system_address, int sector_index);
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
  image->bitmap = (short *)mem_alloc(2 * sizeof(short) + 100 * 100, "astromap", "..\\astro\\astromap.cpp", 0xe4);
  AstroPoint planet_position;

  short *star_dimensions = image->bitmap;
  *star_dimensions++ = 100;
  *star_dimensions = 100;
  image->radius = astromap_star_radii[system->star_class / 10];
  int star_radius_variation = crt_rand() % 0x140;
  star_radius_variation += 0x348;
  image->radius = image->radius * star_radius_variation / 1000;
  MrgFile *stars_archive = new ("..\\astro\\astromap.cpp", 0xf4) MrgFile("bstars.mrg");
  if (system->star_class / 10 < 0 ||
      system->star_class / 10 > 6) {
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  }
  int *star_picture = (int *)stars_archive->entry(system->star_class / 10);
  memcpy(image->bitmap, star_picture, 2 * sizeof(short) + 100 * 100);
  delete stars_archive;
  screen_draw_image(0, 0, image->bitmap);
  screen_mark_dirty(0, 0, 0x78, 0x78);
  screen_update_frame();
  ListNode *palette = (ListNode *)resmgr_load("STANDARD.PAL", resource_size_unused());
  astromap_remap_image(image->bitmap, (signed char *)palette, 0x80, 0x80);
  resmgr_free(palette);
  screen_draw_image(0, 0, image->bitmap);
  screen_mark_dirty(0, 0, 0x78, 0x78);
  screen_update_frame();
  images = lists_push_front(images, image);
  sector_index = system->pos.y * 8 + system->pos.x + system->pos.z * 0x40;
  system->name = 0;
  system->string_34 = 0;
  universe_gen_planets(system, sector_index);
  fractal_alloc_surface(&g_globe_gen_params);
  for (planet_index = 0; planet_index < system->planet_count; planet_index++) {
    planet = &system->planets[planet_index];
    image = (AstromapBodyImage *)mem_alloc(sizeof(AstromapBodyImage), "astromap", "..\\astro\\astromap.cpp", 0x124);
    image->bitmap = (short *)mem_alloc(2 * sizeof(short) + 120 * 120, "astromap", "..\\astro\\astromap.cpp", 0x125);
    short *planet_dimensions = image->bitmap;
    *planet_dimensions++ = 0x78;
    *planet_dimensions = 0x78;
    int planet_distance = planet->pos.z * 3600 + planet->pos.y * 60 + planet->pos.x;
    planet_distance *= 300;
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
    image->radius = astromap_body_radii[planet->size];
    int planet_radius_variation = crt_rand() % 500;
    planet_radius_variation += 750;
    image->radius = image->radius * planet_radius_variation / 1000;
    astro_set_globe_kind(&g_globe_gen_params, planet->size);
    astro_set_globe_system(&g_globe_gen_params, (short)((planet->picture & 0xf00) >> 8));
    astro_set_globe_picture(&g_globe_gen_params, (short)(planet->picture & 0xff));
    g_globe_gen_params.stale = 1;
    g_globe_gen_ready = 1;
    fractal_generate_planet(&g_globe_gen_params, 1);
    fractal_render_globe(&g_globe_gen_params, 0xd);
    memcpy(image->bitmap, fractal_image_pixels(&g_globe_gen_params), 2 * sizeof(short) + 120 * 120);
    screen_draw_image(0, 0, image->bitmap);
    screen_mark_dirty(0, 0, 0x78, 0x78);
    screen_update_frame();
    images = lists_push_front(images, image);
    planet_position = image->position;
    for (moon_index = 0; moon_index < planet->moon_count; moon_index++) {
      moon = &planet->moons[moon_index];
      image = (AstromapBodyImage *)mem_alloc(sizeof(AstromapBodyImage), "astromap", "..\\astro\\astromap.cpp", 0x17f);
      image->bitmap = (short *)mem_alloc(2 * sizeof(short) + 120 * 120, "astromap", "..\\astro\\astromap.cpp", 0x180);
      short *moon_dimensions;

      moon_dimensions = image->bitmap;
      *moon_dimensions++ = 0x78;
      *moon_dimensions = 0x78;
      int moon_distance = (moon->pos.z - planet->pos.z) * 3600 +
                            (moon->pos.y - planet->pos.y) * 60 +
                            moon->pos.x - planet->pos.x;
      moon_distance *= 300;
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
      image->radius = astromap_body_radii[moon->size];
      int moon_radius_variation = crt_rand() % 500;
      moon_radius_variation += 750;
      image->radius = image->radius * moon_radius_variation / 1000;
      astro_set_globe_kind(&g_globe_gen_params, moon->size);
      astro_set_globe_system(&g_globe_gen_params, (short)((moon->picture & 0xf00) >> 8));
      astro_set_globe_picture(&g_globe_gen_params, (short)(moon->picture & 0xff));
      g_globe_gen_params.stale = 1;
      g_globe_gen_ready = 1;
      fractal_generate_planet(&g_globe_gen_params, 1);
      fractal_render_globe(&g_globe_gen_params, 0xd);
      memcpy(image->bitmap, fractal_image_pixels(&g_globe_gen_params), 2 * sizeof(short) + 120 * 120);
      screen_draw_image(0, 0, image->bitmap);
      screen_mark_dirty(0, 0, 0x78, 0x78);
      screen_update_frame();
      images = lists_push_front(images, image);
    }
  }
  fractal_free_buffer(&g_globe_gen_params);
  universe_free_planets(system);
  return images;
}

/** A corner copied as a whole. */
#pragma pack(1)
struct AstroCorner { int xy; short z; };
#pragma pack()

/** @brief Copy constructor: the same code as the assignment.
 *  @note DOS VA 0x51b4d. */
AstroCoordPair *astro_coord_pair_copy(AstroCoordPair *pair, AstroCoordPair *source)
{
  *(AstroCorner *)pair->a = *(AstroCorner *)source->a;
  *(AstroCorner *)pair->b = *(AstroCorner *)source->b;
  return pair;
}

/** @brief Sets both corners from two (x, y, z) triples.
 *  @note DOS VA 0x51bd7. */
void AstroCoordPair::set_corners(unsigned short *first, unsigned short *second)
{
  astromap_sector_corner_init((Coord3 *)a, first[0], first[1], first[2]);
  astromap_place_corner_init((Coord3 *)b, second[0], second[1], second[2]);
}

/** @brief Sets the first corner; the second becomes (0, 0, 0).
 *  @note DOS VA 0x51c4f. */
void AstroCoordPair::set_first_corner(unsigned short *first)
{
  astromap_sector_corner_init((Coord3 *)a, first[0], first[1], first[2]);
  astromap_place_corner_init((Coord3 *)b, 0, 0, 0);
}

/** @brief Copies both corners.
 *  @note DOS VA 0x51caa. */
AstroCoordPair &AstroCoordPair::operator=(const AstroCoordPair &source)
{
  *(AstroCorner *)a = *(AstroCorner *)source.a;
  *(AstroCorner *)b = *(AstroCorner *)source.b;
  return *this;
}

/** @brief Copies the first corner and clears the second.
 *  @note DOS VA 0x51cde. */
AstroCoordPair &AstroCoordPair::assign_first_corner(Coord3 *corner)
{
  *(Coord3 *)a = *corner;
  astromap_place_corner_init((Coord3 *)b, 0, 0, 0);
  return *this;
}

/** @brief Copies the second corner and clears the first.
 *  @note DOS VA 0x51d1b. */
AstroCoordPair &AstroCoordPair::assign_second_corner(Coord3 *corner)
{
  *(Coord3 *)b = *corner;
  astromap_sector_corner_init((Coord3 *)a, 0, 0, 0);
  return *this;
}

int astromap_sector_corner_equal(short *a,short *b);
int astromap_place_corner_equal(short *a,short *b);
/** @brief Returns 1 when both corners of two pairs are the same.
 *  @note DOS VA 0x51d58. */
int AstroCoordPair::equals(AstroCoordPair *other)
{
  return astromap_sector_corner_equal((short *)a, (short *)other->a) != 0 && astromap_place_corner_equal((short *)b, (short *)other->b) != 0;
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

  a[0] = *in++;
  a[1] = *in++;
  a[2] = *in++;
  b[0] = *in++;
  b[1] = *in++;
  b[2] = *in++;
  return in;
}

/** @brief Returns 1 when two (x,y,z) corners are the same.
 *  @note DOS VA 0x51e7a, 94 bytes. */
int astromap_sector_corner_equal(short *a,short *b)

{
  int equal;
  
  if (((*a == *b) && (a[1] == b[1])) && (a[2] == b[2])) {
    equal = 1;
  }
  else {
    equal = 0;
  }
  return equal;
}

/** @brief Returns 1 when two (x,y,z) corners are the same (second copy of the inline function).
 *  @note DOS VA 0x51f06, 94 bytes. */
int astromap_place_corner_equal(short *a,short *b)

{
  int equal;
  
  if (((*a == *b) && (a[1] == b[1])) && (a[2] == b[2])) {
    equal = 1;
  }
  else {
    equal = 0;
  }
  return equal;
}

int *aststruc_return_first_pointer(int *ptr);
int *aststruc_return_second_pointer(int *ptr);
/** @brief Constructor of the ship record: no owner, all ids -1.
 *  @note DOS VA 0x521aa, 147 bytes. */
int astromap_ship_record_init(int *self)
{
  *self = 0;
  self = aststruc_return_first_pointer(self + 1) - 1;
  self = aststruc_return_second_pointer(self + 4) - 4;
  self[7] = -1;
  *(unsigned short *)((char *)self + 0x20) = 0xffff;
  *((unsigned char *)self + 0x22) = 0xff;
  *((unsigned char *)self + 0x23) = 0;
  *((unsigned char *)self + 0x24) = 0;
  *(unsigned short *)((char *)self + 0x26) = 0xffff;
  *(unsigned short *)((char *)self + 0x28) = 0xffff;
  self[11] = 0;
  return (int)self;
}
