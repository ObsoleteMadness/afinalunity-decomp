/** @file astromap.cpp
 *  @brief astro\astromap.cpp: map positions of the star chart (a sector coordinate pair, a clear/copyable position record) and the
 *  description record built from the star-chart data.
 *
 *  DOS STTNG.OVL 0x50b28-0x522b0.  Layouts recovered from the field accesses; the 0xffff fill means "no position".  Game logic is
 *  the same on DOS and Mac; nothing here is platform code.  Compiled with Watcom 10.0a `-3s -od -d2 -s` and compared by
 *  tools/src/verify_trek.py. */

#include "platform.h"
#include "types.h"

/** Scratch planet/moon globe generator record (first byte set to 1 before fractal_generate_planet; address passed to the fractal_* and astro_50a* setters). [inf] Was Ghidra DAT_0021035c (DOS 0x21035c). */
#define g_globe_gen_params (DAT_0021035c)

/** Second byte of the globe generator record, set to 1 before fractal_generate_planet. [inf] Was Ghidra DAT_0021035d (DOS 0x21035d). */
#define g_globe_gen_ready (DAT_0021035d)

extern "C" {
int    aststruc_zero_a0(void);
int    aststruc_zero_a1(void);
int    aststruc_zero_a2(void);
int    aststruc_zero_b0(void);
int    aststruc_zero_b1(void);
int    aststruc_zero_b2(void);
}
char *util_strdup(...);
void *astromap_dup_string(...);

/** A two-short coordinate.  [dec] */
struct Coord2 { short x, y; };

/** @brief Fills a Coord2. [dec] 0x50b28 */
Coord2 *astromap_coord2_init(Coord2 *self, int x, int y)
{
  self->x = (short)x;
  self->y = (short)y;
  return self;
}

/** A three-short coordinate, one of the two kinds of a position record (the first, at +0).  [dec] */
struct Coord3 { short x, y, z; };

/** @brief Fills a Coord3 (first kind).  [dec] 0x51e4c */
void astromap_coord3a_init(Coord3 *self, int x, int y, int z)
{
  self->x = (short)x;
  self->y = (short)y;
  self->z = (short)z;
}

/** @brief Fills a Coord3 (second kind, at +6 of a position record).  [dec] 0x51ed8
 *  The compiler emits it separately from the first kind, so it is a distinct class in the original. */
void astromap_coord3b_init(Coord3 *self, int x, int y, int z)
{
  self->x = (short)x;
  self->y = (short)y;
  self->z = (short)z;
}

/** A star-chart position record, 0x1c bytes: two Coord3 (+0, +6), a dword at +0xc, and five counters.  [dec] */
struct AstroPos {
  short a[6];       /**< +0x00: two Coord3 */
  long  extra;      /**< +0x0c */
  short f10, f12;   /**< +0x10, +0x12 */
  short pad14;
  short f16, f18, f1a;
};

void astromap_pos_clear(AstroPos *self);

/** @brief Clears a position record and returns it (the constructor).  [dec] 0x51f64 */
AstroPos *astromap_pos_construct(AstroPos *self)
{
  astromap_pos_clear(self);
  return self;
}

/** @brief Copy of a position record.  [dec] 0x51f8c */
AstroPos *astromap_pos_copy(AstroPos *self, AstroPos *src)
{
  self->f10 = src->f10;
  self->f12 = src->f12;
  self->f16 = src->f16;
  self->f18 = src->f18;
  self->f1a = src->f1a;
  self->a[0] = src->a[0];
  self->a[1] = src->a[1];
  self->a[2] = src->a[2];
  self->a[3] = src->a[3];
  self->a[4] = src->a[4];
  self->a[5] = src->a[5];
  self->extra = src->extra;
  return self;
}

/** @brief Resets a position record: counters 0, positions 0xffff ("none").  [dec] 0x5204c */
void astromap_pos_clear(AstroPos *self)
{
  self->f10 = 0;
  self->f12 = 0;
  self->f16 = 0;
  self->f18 = 0;
  self->f1a = 0;
  self->a[0] = (short)0xffff;
  self->a[1] = (short)0xffff;
  self->a[2] = (short)0xffff;
  self->a[3] = (short)0xffff;
  self->a[4] = (short)0xffff;
  self->a[5] = (short)0xffff;
  self->extra = 0xffffffff;
}

/** @brief Clear for a record that starts 2 bytes into the structure (position fields from +2).  [dec] 0x520c9 */
void astromap_pos_clear_at2(char *p)
{
  *(short *)(p + 0x10) = 0;
  *(short *)(p + 0x12) = 0;
  *(short *)(p + 0x16) = 0;
  *(short *)(p + 0x18) = 0;
  *(short *)(p + 0x1a) = 0;
  *(short *)(p + 2) = (short)0xffff;
  *(short *)(p + 4) = (short)0xffff;
  *(short *)(p + 6) = (short)0xffff;
  *(short *)(p + 8) = (short)0xffff;
  *(short *)(p + 10) = (short)0xffff;
  *(long *)(p + 0xc) = 0xffffffff;
}

/** @brief As astromap_pos_clear_at2 without the first position short.  [dec] 0x5213e */
void astromap_pos_clear_at4(char *p)
{
  *(short *)(p + 0x10) = 0;
  *(short *)(p + 0x12) = 0;
  *(short *)(p + 0x16) = 0;
  *(short *)(p + 0x18) = 0;
  *(short *)(p + 0x1a) = 0;
  *(short *)(p + 4) = (short)0xffff;
  *(short *)(p + 6) = (short)0xffff;
  *(short *)(p + 8) = (short)0xffff;
  *(short *)(p + 10) = (short)0xffff;
  *(long *)(p + 0xc) = 0xffffffff;
}

/** @brief Position record from the default triples (aststruc zero stubs).  [dec] 0x51ad4 */
AstroPos *astromap_pos_from_defaults(AstroPos *self)
{
  astromap_coord3a_init((Coord3 *)self, aststruc_zero_a2() & 0xffff, aststruc_zero_a1() & 0xffff, aststruc_zero_a0() & 0xffff);
  astromap_coord3b_init((Coord3 *)((char *)self + 6), aststruc_zero_b2() & 0xffff, aststruc_zero_b1() & 0xffff, aststruc_zero_b0() & 0xffff);
  return self;
}

/** @brief Position record from six components.  [dec] 0x51b81
 *  @note NEAR: the original zero-extends each 16-bit argument with `xor eax,eax; mov ax,[..]`, Watcom 10.0a emits `movzx` for the same
 *  source (compiler-version noise, 74 against 86 bytes). */
void astromap_pos_set(AstroPos *self, unsigned a, unsigned b, unsigned c, unsigned d, unsigned e, unsigned f)
{
  astromap_coord3a_init((Coord3 *)self, (unsigned short)a, (unsigned short)b, (unsigned short)c);
  astromap_coord3b_init((Coord3 *)((char *)self + 6), (unsigned short)d, (unsigned short)e, (unsigned short)f);
}

/** @brief Builds a star-chart description record (0x30 bytes) from sixteen parameters.  [dec] 0x5223d
 *  The first parameter is copied with the string-duplicating allocator (0x27a08) unless it is null; the rest are stored into the
 *  fields in the order below. */
struct Int3 { int a, b, c; };
struct AstroDesc {
  char *name;      /**< +0x00 duplicated string */
  Int3  t1;        /**< +0x04 */
  Int3  t2;        /**< +0x10 */
  int   f1c;       /**< +0x1c */
  short f20;       /**< +0x20 */
  char  f22, f23;  /**< +0x22, +0x23 */
  char  f24;       /**< +0x24 */
  char  pad25;
  short f26, f28;  /**< +0x26, +0x28 */
  short pad2a;
  int   f2c;       /**< +0x2c */
};

extern "C" char *astromap_strdup(...);   /* 0x27a08 */

AstroDesc *astromap_desc_init(AstroDesc *self, int name, int p3, int p4, int p5, int p6, int p7, int p8, int p9, int p10, int p11,
                              int p12, int p13, int p14, int p15, int p16)
{
  if (name != 0) self->name = astromap_strdup(name); else self->name = 0;
  self->t1 = *(Int3 *)&p3;
  self->t2 = *(Int3 *)&p6;
  self->f2c = p9;
  self->f1c = p10;
  self->f20 = (short)p11;
  self->f22 = (char)p12;
  self->f26 = (short)p13;
  self->f28 = (short)p14;
  self->f23 = (char)p15;
  self->f24 = (char)p16;
  return self;
}

#define NOPROTO_astromap_51db4

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "astro.h"
void astromap_51db4(void);

int crt_rand(...);

extern unsigned char g_game_palette[768];   /**< DOS 0x20f6e8: the screen palette, RGB triples */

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
    p = g_game_palette;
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
    map[i + first] = (unsigned char)best;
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

Menu *astromap_build_system_images(AstroSystem *system);
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x50d03, 498 bytes. */
undefined4 astromap_50d03(int param_1,int param_2,int param_3)

{
  int iStack_34;
  int iStack_30;
  int iStack_2c;
  int iStack_28;
  size_t sStack_24;
  void *pvStack_20;
  int iStack_1c;
  int iStack_18;
  undefined1 uStack_14;

  if ((param_1 < 0) || (0x9f < param_1)) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  if ((param_2 < 0) || (0x9f < param_2)) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  if ((param_3 < 0) || (0x9f < param_3)) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  iStack_18 = param_1 / 0x14 + (param_2 / 0x14) * 8 + (param_3 / 0x14) * 0x40;
  iStack_2c = resmgr_21699("astromap.db",&sStack_24);
  resmgr_2170f(iStack_2c,iStack_18 << 2,0);
  resmgr_216d2(iStack_2c,&iStack_34,4);
  resmgr_216d2(iStack_2c,&iStack_30,4);
  sStack_24 = iStack_30 - iStack_34;
  pvStack_20 = _ncalloc(sStack_24,"astromap","..\\astro\\astromap.cpp",0xad);
  resmgr_2170f(iStack_2c,iStack_34,0);
  resmgr_216d2(iStack_2c,pvStack_20,sStack_24);
  resmgr_2173a(iStack_2c);
  uStack_14 = 0;
  iStack_1c = (int)pvStack_20 + 0x24;
  for (iStack_28 = 0;  true ; iStack_28++) {
    if (iStack_28 >= *(int * )((char * )pvStack_20 + 4)) {
      sprite_free(pvStack_20,"..\\astro\\astromap.cpp",0xbe);
      return 0;
    }
    if ((*(int * )(iStack_1c + 0xc) == param_1) && (*(int * )(iStack_1c + 0x10) == param_2)) {
      if (*(int * )(iStack_1c + 0x14) == param_3) {
        break;
      }
    }
    iStack_1c = iStack_1c + 0x44;
  }
  return (undefined4)astromap_build_system_images((AstroSystem *)iStack_1c);
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x50ef5, 95 bytes. */
void astromap_50ef5(Menu *param_1)

{
  Menu *pMStack_18;
  
  for (pMStack_18 = param_1; pMStack_18 != (Menu *)0x0;
      pMStack_18 = *(Menu **)((int)&pMStack_18->field5_0x6 + 2)) {
    sprite_free(*(undefined4 *)(*(int *)pMStack_18 + 0x10),"..\\astro\\astromap.cpp",0xcb);
  }
  Menu::lists_free(param_1,sprite_free);
  return;
}

extern double _DAT_000f6069;
extern double _DAT_000f6071;
extern double _DAT_000f6079;
extern double _DAT_000f6081;
extern double _DAT_000f6089;
extern double _DAT_000f6091;
extern double _DAT_000f6099;
extern double _DAT_000f60a1;
extern double _DAT_000f60e7;
extern double _DAT_000f60ef;
extern double _DAT_000f60f7;
extern double _DAT_000f60ff;
extern double _DAT_000f6107;
extern double _DAT_000f610f;
extern double _DAT_000f6117;
extern double _DAT_000f611f;
/** A rendered star, planet, or moon and its position on the system map. */
struct AstromapBodyImage {
  AstroPoint position;
  int radius;
  short *bitmap;
};

extern int astromap_star_radii[];  /**< DOS 0x15a18c */
extern int astromap_body_radii[];  /**< DOS 0x15a1a8 */


struct MrgArchive;

/** Orbital parameters shared by a planet and the moons drawn around it. */
struct AstromapOrbitState {
  int moon_radius_variation;
  int moon_angle;
  int moon_distance;
  short *moon_dimensions;
  AstroPoint planet_position;
  int planet_radius_variation;
};
/** Resources and scratch values used while building the system's image list. */
struct AstromapBuildState {
  int planet_angle;
  int planet_distance;
  short *planet_dimensions;
  int archive_release_result;
  int planet_index;
  Menu *return_slot;  // Reserved by the DOS stack layout.
  int sector_index;
  Menu *images;
  AstromapBodyImage *image;
  AstroPlanet *planet;
  AstroMoon *moon;
  int moon_index;
  short *star_dimensions;
  int star_radius_variation;
  MrgArchive *stars_archive;
  MrgArchive *archive_test;
  MrgArchive *archive_storage;
  int *star_picture;
  // The palette and archive are released before this storage holds a trigonometric result.
  union {
    struct { MrgArchive *archive_to_close; Menu *palette; };
    double direction;
  };
};
/** @brief Builds the image list for a star and its planets and moons.
 *  @note DOS VA 0x50f54, 2893 bytes. */
Menu *astromap_build_system_images(AstroSystem *system)
{
  void *lists_push_front(void *head, void *data);
  void *util_alloc_zeroed(size_t bytes, undefined4 file, undefined4 line);
  MrgArchive *resmgr_21aa9(MrgArchive *archive, int resource_name);
  MrgArchive *resmgr_free_entry_data(MrgArchive *archive, undefined4 flags);
  undefined4 resmgr_2160c(undefined4 name, SCRIPT *size);
  int resmgr_entry_ptr(int resource, undefined4 entry);
  void resmgr_free(Menu *buffer);
  void universe_gen_planets(int system_address, undefined4 sector_index);

  AstromapBuildState state;
  state.images = 0;
  state.image = (AstromapBodyImage *)_ncalloc(sizeof(AstromapBodyImage), "astromap", "..\\astro\\astromap.cpp", 0xe2);
  state.image->position.z = 0;
  state.image->position.y = state.image->position.z;
  state.image->position.x = state.image->position.y;
  state.image->bitmap = (short *)_ncalloc(0x2714, "astromap", "..\\astro\\astromap.cpp", 0xe4);
  state.star_dimensions = state.image->bitmap;
  *state.star_dimensions++ = 100;
  *state.star_dimensions = 100;
  state.image->radius = astromap_star_radii[(*(int *)((char *)system + 0x22) >> 16) / 10];
  state.star_radius_variation = (int)crt_rand() % 0x140;
  state.star_radius_variation += 0x348;
  state.image->radius = state.image->radius * state.star_radius_variation / 1000;

  state.archive_storage = (MrgArchive *)util_alloc_zeroed(0x10, (undefined4)"..\\astro\\astromap.cpp", 0xf4);
  state.archive_test = state.archive_storage;
  if (state.archive_test != 0) {
    state.stars_archive = resmgr_21aa9(state.archive_storage, (int)"bstars.mrg");
  }
  else {
    state.stars_archive = state.archive_test;
  }
  if ((*(int *)((char *)system + 0x22) >> 16) / 10 < 0 ||
      (*(int *)((char *)system + 0x22) >> 16) / 10 > 6) {
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  }
  state.star_picture = (int *)resmgr_entry_ptr((int)state.stars_archive, (short)((*(int *)((char *)system + 0x22) >> 16) / 10));
  memcpy(state.image->bitmap, state.star_picture, 0x2714);

  state.archive_to_close = state.stars_archive;
  if (state.archive_to_close != 0) {
    state.archive_release_result = Menu::util_free((Menu *)resmgr_free_entry_data(state.archive_to_close, 0));
  }
  else {
    state.archive_release_result = 0;
  }
  screen_draw_image(0, 0, state.image->bitmap);
  awayteam_update_span_bounds(0, 0, 0x78, 0x78);
  sprite_2769f();
  state.palette = (Menu *)resmgr_2160c((undefined4)"STANDARD.PAL", (SCRIPT *)fvfaudio_16894());
  astromap_remap_image(state.image->bitmap, (signed char *)state.palette, 0x80, 0x80);
  resmgr_free(state.palette);
  screen_draw_image(0, 0, state.image->bitmap);
  awayteam_update_span_bounds(0, 0, 0x78, 0x78);
  sprite_2769f();
  state.images = (Menu *)lists_push_front(state.images, state.image);

  state.sector_index = system->pos.y * 8 + system->pos.x + system->pos.z * 0x40;
  system->name = 0;
  *(int *)((char *)system + 0x34) = 0;
  universe_gen_planets((int)system, state.sector_index);
  fractal_alloc_surface(&g_globe_gen_params);
  for (state.planet_index = 0; state.planet_index < system->planet_count; state.planet_index++) {
    state.planet = &system->planets[state.planet_index];
    state.image = (AstromapBodyImage *)_ncalloc(sizeof(AstromapBodyImage), "astromap", "..\\astro\\astromap.cpp", 0x124);
    state.image->bitmap = (short *)_ncalloc(0x3844, "astromap", "..\\astro\\astromap.cpp", 0x125);
    state.planet_dimensions = state.image->bitmap;
    *state.planet_dimensions++ = 0x78;
    *state.planet_dimensions = 0x78;
    state.planet_distance = state.planet->pos.z * 3600 + state.planet->pos.y * 60 + state.planet->pos.x;
    state.planet_distance *= 300;
    state.planet_angle = (int)crt_rand() % 360;
    if (((state.planet_angle == 0 || state.planet_angle == 90) || state.planet_angle == 180) || state.planet_angle == 270) {
      state.planet_angle++;
    }
    state.image->position.z = 0;
    if (state.planet_angle < 90) {
      state.direction = cos((double)state.planet_angle * _DAT_000f6069 / _DAT_000f6071);
      state.image->position.x = (long)(state.planet_distance * state.direction);
      state.direction = sin((double)state.planet_angle * _DAT_000f6069 / _DAT_000f6071);
      state.image->position.y = (long)(state.planet_distance * state.direction);
    }
    else if (state.planet_angle < 180) {
      state.direction = -cos((double)state.planet_angle * _DAT_000f6079 / _DAT_000f6081);
      state.image->position.x = (long)(state.planet_distance * state.direction);
      state.direction = sin((double)state.planet_angle * _DAT_000f6079 / _DAT_000f6081);
      state.image->position.y = (long)(state.planet_distance * state.direction);
    }
    else if (state.planet_angle < 270) {
      state.direction = -cos((double)state.planet_angle * _DAT_000f6089 / _DAT_000f6091);
      state.image->position.x = (long)(state.planet_distance * state.direction);
      state.direction = -sin((double)state.planet_angle * _DAT_000f6089 / _DAT_000f6091);
      state.image->position.y = (long)(state.planet_distance * state.direction);
    }
    else {
      state.direction = cos((double)state.planet_angle * _DAT_000f6099 / _DAT_000f60a1);
      state.image->position.x = (long)(state.planet_distance * state.direction);
      state.direction = -sin((double)state.planet_angle * _DAT_000f6099 / _DAT_000f60a1);
      state.image->position.y = (long)(state.planet_distance * state.direction);
    }
    state.image->radius = astromap_body_radii[(*(int *)((char *)state.planet + 0x21) >> 24)];
    AstromapOrbitState orbits;
    orbits.planet_radius_variation = (int)crt_rand() % 500;
    orbits.planet_radius_variation += 750;
    state.image->radius = state.image->radius * orbits.planet_radius_variation / 1000;
    astro_50ab4(&g_globe_gen_params, *(int *)((char *)state.planet + 0x21) >> 24);
    astro_50a98(&g_globe_gen_params, (short)((state.planet->picture & 0xf00) >> 8));
    astro_50a7c(&g_globe_gen_params, (short)(((unsigned short)state.planet->picture) & 0xff));
    g_globe_gen_params = 1;
    g_globe_gen_ready = 1;
    fractal_generate_planet((int)&g_globe_gen_params, 1);
    fractal_render_globe((int)&g_globe_gen_params, 0xd);
    memcpy(state.image->bitmap, (void *)fractal_5affe(&g_globe_gen_params), 0x3844);
    screen_draw_image(0, 0, state.image->bitmap);
    awayteam_update_span_bounds(0, 0, 0x78, 0x78);
    sprite_2769f();
    state.images = (Menu *)lists_push_front(state.images, state.image);
    orbits.planet_position = state.image->position;

    for (state.moon_index = 0; state.moon_index < state.planet->moon_count; state.moon_index++) {
      state.moon = &state.planet->moons[state.moon_index];
      state.image = (AstromapBodyImage *)_ncalloc(sizeof(AstromapBodyImage), "astromap", "..\\astro\\astromap.cpp", 0x17f);
      state.image->bitmap = (short *)_ncalloc(0x3844, "astromap", "..\\astro\\astromap.cpp", 0x180);
      orbits.moon_dimensions = state.image->bitmap;
      *orbits.moon_dimensions++ = 0x78;
      *orbits.moon_dimensions = 0x78;
      orbits.moon_distance = (state.moon->pos.z - state.planet->pos.z) * 3600 +
                            (state.moon->pos.y - state.planet->pos.y) * 60 +
                            state.moon->pos.x - state.planet->pos.x;
      orbits.moon_distance *= 300;
      orbits.moon_angle = (int)crt_rand() % 360;
      if (((orbits.moon_angle == 0 || orbits.moon_angle == 90) || orbits.moon_angle == 180) || orbits.moon_angle == 270) {
        orbits.moon_angle++;
      }
      state.image->position.z = 0;
      if (orbits.moon_angle < 90) {
        state.direction = cos((double)orbits.moon_angle * _DAT_000f60e7 / _DAT_000f60ef);
      state.image->position.x = (long)(orbits.moon_distance * state.direction);
        state.direction = sin((double)orbits.moon_angle * _DAT_000f60e7 / _DAT_000f60ef);
      state.image->position.y = (long)(orbits.moon_distance * state.direction);
      }
      else if (orbits.moon_angle < 180) {
        state.direction = -cos((double)orbits.moon_angle * _DAT_000f60f7 / _DAT_000f60ff);
      state.image->position.x = (long)(orbits.moon_distance * state.direction);
        state.direction = sin((double)orbits.moon_angle * _DAT_000f60f7 / _DAT_000f60ff);
      state.image->position.y = (long)(orbits.moon_distance * state.direction);
      }
      else if (orbits.moon_angle < 270) {
        state.direction = -cos((double)orbits.moon_angle * _DAT_000f6107 / _DAT_000f610f);
      state.image->position.x = (long)(orbits.moon_distance * state.direction);
        state.direction = -sin((double)orbits.moon_angle * _DAT_000f6107 / _DAT_000f610f);
      state.image->position.y = (long)(orbits.moon_distance * state.direction);
      }
      else {
        state.direction = cos((double)orbits.moon_angle * _DAT_000f6117 / _DAT_000f611f);
      state.image->position.x = (long)(orbits.moon_distance * state.direction);
        state.direction = -sin((double)orbits.moon_angle * _DAT_000f6117 / _DAT_000f611f);
      state.image->position.y = (long)(orbits.moon_distance * state.direction);
      }
      state.image->position.x += orbits.planet_position.x;
      state.image->position.y += orbits.planet_position.y;
      state.image->radius = astromap_body_radii[(*(int *)((char *)state.moon + 0x1f) >> 24)];
      orbits.moon_radius_variation = (int)crt_rand() % 500;
      orbits.moon_radius_variation += 750;
      state.image->radius = state.image->radius * orbits.moon_radius_variation / 1000;
      astro_50ab4(&g_globe_gen_params, *(int *)((char *)state.moon + 0x1f) >> 24);
      astro_50a98(&g_globe_gen_params, (short)((state.moon->picture & 0xf00) >> 8));
      astro_50a7c(&g_globe_gen_params, (short)(((unsigned short)state.moon->picture) & 0xff));
      g_globe_gen_params = 1;
      g_globe_gen_ready = 1;
      fractal_generate_planet((int)&g_globe_gen_params, 1);
      fractal_render_globe((int)&g_globe_gen_params, 0xd);
      memcpy(state.image->bitmap, (void *)fractal_5affe(&g_globe_gen_params), 0x3844);
      screen_draw_image(0, 0, state.image->bitmap);
      awayteam_update_span_bounds(0, 0, 0x78, 0x78);
      sprite_2769f();
      state.images = (Menu *)lists_push_front(state.images, state.image);
    }
  }
  fractal_5afc1(&g_globe_gen_params);
  universe_free_planets(system);
  return state.images;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x51b4d, 52 bytes. */
#pragma pack(1)
struct AstroPt6 { int a; short b; };
struct AstroPt12 { AstroPt6 p; AstroPt6 q; };
#pragma pack()
AstroPt12 *astromap_51b4d(AstroPt12 *dst, AstroPt12 *src)
{
  dst->p = src->p;
  dst->q = src->q;
  return dst;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x51bd7, 120 bytes. */
void astromap_51bd7(int param_1,ushort *param_2,ushort *param_3)

{
  astromap_51e4c(param_1,(uint)*param_2,(uint)param_2[1],(uint)param_2[2]);
  astromap_51ed8((undefined2 *)(param_1 + 6),(uint)*param_3,(uint)param_3[1],(uint)param_3[2]);
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x51c4f, 91 bytes. */
void astromap_51c4f(int param_1,ushort *param_2)

{
  astromap_51e4c(param_1,(uint)*param_2,(uint)param_2[1],(uint)param_2[2]);
  astromap_51ed8((undefined2 *)(param_1 + 6),0,0,0);
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x51caa, 52 bytes. */
AstroPt12 *astromap_51caa(AstroPt12 *dst, AstroPt12 *src)
{
  dst->p = src->p;
  dst->q = src->q;
  return dst;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x51cde, 61 bytes. */
undefined4 * astromap_51cde(undefined4 *param_1,undefined4 *param_2)

{
  *param_1 = *param_2;
  *(undefined2 *)(param_1 + 1) = *(undefined2 *)(param_2 + 1);
  astromap_51ed8((undefined2 *)((int)param_1 + 6),0,0,0);
  return param_1;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x51d1b, 61 bytes. */
int astromap_51d1b(int param_1,undefined4 *param_2)

{
  *(undefined4 *)(param_1 + 6) = *param_2;
  *(undefined2 *)(param_1 + 10) = *(undefined2 *)(param_2 + 1);
  astromap_51e4c(param_1,0,0,0);
  return param_1;
}

int astromap_51e7a(...);
int astromap_51f06(...);
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x51d58, 92 bytes. */
undefined4 astromap_51d58(int param_1,int param_2)

{
  if (!((astromap_51e7a(param_1,param_2) == 0)) && !((astromap_51f06(param_1 + 6,param_2 + 6) == 0))) {
    return 1;
  }
  else {
    return 0;
  }
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x51db4, 17 bytes. */
void astromap_51db4(void)

{
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x51dc5, 135 bytes. */
undefined2 * astromap_51dc5(undefined2 *param_1,undefined2 *param_2)

{
  *param_1 = *param_2;
  param_1[1] = param_2[1];
  param_1[2] = param_2[2];
  param_1[3] = param_2[3];
  param_1[4] = param_2[4];
  param_1[5] = param_2[5];
  return param_2 + 6;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x51e7a, 94 bytes. */
undefined4 astromap_51e7a(short *param_1,short *param_2)

{
  undefined4 uStack_14;
  
  if (((*param_1 == *param_2) && (param_1[1] == param_2[1])) && (param_1[2] == param_2[2])) {
    uStack_14 = 1;
  }
  else {
    uStack_14 = 0;
  }
  return uStack_14;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x51f06, 94 bytes. */
undefined4 astromap_51f06(short *param_1,short *param_2)

{
  undefined4 uStack_14;
  
  if (((*param_1 == *param_2) && (param_1[1] == param_2[1])) && (param_1[2] == param_2[2])) {
    uStack_14 = 1;
  }
  else {
    uStack_14 = 0;
  }
  return uStack_14;
}

int aststruc_identity_a(...);
int aststruc_identity_b(...);
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x521aa, 147 bytes. */
int astromap_521aa(int *self)
{
  *self = 0;
  self = (int *)(aststruc_identity_a(self + 1) - 4);
  self = (int *)(aststruc_identity_b((int)self + 0x10) - 0x10);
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
