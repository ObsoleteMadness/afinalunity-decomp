/** @file stars.cpp
 *  @brief space\stars.cpp: the star field of the space-combat view, and two small helpers of the space code.
 *
 *  DOS STTNG.OVL 0x85057-0x853ab.  The star field is 0x5dc (1500) stars of three dwords each (a brightness class below 12 and two
 *  coordinates in 0..0x76f minus the camera offset), kept in one 18,000-byte block.  Compiled with Watcom 10.0a `-3s -od -d2 -s`,
 *  compared by tools/src/verify_trek.py.  Logic identical on DOS and Mac, no platform code. */

#include <stdio.h>
#include "codes.h"
#include "platform.h"
#include "types.h"
#include <string.h>
#include "trace.h"
#include "classes.h"

extern Combat    *g_combat_state;   /**< DOS 0x211380 */
extern "C" {
char *itoa(int value, char *buf, int radix);          /* 0xb70af */
void  srand(unsigned seed);                           /* 0xb1b79 */
}
FILE *crt_fopen(const char *name, const char *mode);   /* fopen */
unsigned crt_fwrite(void *ptr, unsigned size, unsigned count, FILE *f);   /* fwrite */
int   crt_fclose(FILE *f);                           /* fclose */
void mono_message(char *message);
void stars_randomize(void);
void  sound_cue_play(int cue, unsigned char flag);
void  anim_tactical_ai_disable(void);
/** One star: brightness class and a position relative to the camera offset.  [dec] */
struct Star { unsigned cls; float x, y; };
#define STAR_COUNT 1500
void  weapons_camera_rotate(int *rot);
void  weapons_draw_starfield(Star *stars);
void *util_alloc_zeroed_array(int size, const char *file, int line);
void util_free(void *ptr);
unsigned util_random_below(unsigned n);
int config_error_exit_code(void);
void  sttng_fatal_error(int code, char *message, int unused);


extern SHIPUNIT *g_player_systems;     /**< 0x1896a8: the Enterprise's engineering systems */
extern Camera    *g_camera;         /**< 0x211344 */
extern char       g_ship_explosion_active;       /**< 0x167f90 */
extern char       g_space_resume_requested;     /**< 0x210d54 */
extern int        g_stars_disabled; /**< 0x210e48 */
extern unsigned  *g_stars;          /**< 0x210e4c: the star block */
extern Camera     g_camera_saved;   /**< 0x210e1c: camera at the last star update */
extern float      g_star_field_half_x;  /**< 0x167748 */
extern float      g_star_field_half_y;  /**< 0x16774c */

/** @brief Writes `level<N>.dat`, the first dword of every engineering unit (a debug dump).  [dec] 0x85057 */
void stars_save_level_file(int level)
{
  FILE *f;
  char name[16];
  int i;
  SHIPUNIT *units;
  char digits[4];

  itoa(level, digits, 10);
  strcpy(name, "level");
  strcat(name, digits);
  strcat(name, ".dat");
  f = crt_fopen(name, "wb");
  if (f == 0) {
    mono_message("Couldn't create file.");
  } else {
    units = g_player_systems;
    for (i = 0; i < (int)units->unit_count; i++) {
      crt_fwrite(&units->units[i].power_setting, sizeof(units->units[i].power_setting), 1, f);
    }
    crt_fclose(f);
  }
  return;
}

/** @brief Plays the sound cue for the combat target's ship class, then clears the busy flag.  [dec] 0x8512e
 *  Classes 0, 1, 3, 5, 7 and 9 have a cue; the others are silent. */
void stars_class_cue(void)
{
  switch (g_combat_state->target->ship_class) {
  case SHIP_GARIDIAN:
    sound_cue_play(0x75, 0);
    break;
  case SHIP_ROMULAN:
    sound_cue_play(0x72, 0);
    break;
  case SHIP_CHODAK:
    if (g_ship_explosion_active != '\0') {
      sound_cue_play(0x76, 0);
    }
    break;
  case SHIP_FERENGI:
    sound_cue_play(0x73, 0);
    break;
  case SHIP_KLINGON:
  case SHIP_MOTHER:
    sound_cue_play(0x74, 0);
    break;
  }
  g_space_resume_requested = 0;
  anim_tactical_ai_disable();
  return;
}

/** @brief Allocates and fills the star field; fatal if there is no memory.  [dec] 0x85210 */
void stars_enough_memory_star(void)
{
  g_stars = (unsigned *)util_alloc_zeroed_array(STAR_COUNT * sizeof(Star), "..\\space\\stars.cpp", 0x8c);
  srand(0x4bc);
  if (g_stars == 0) {
    trace("%s\n", "Not enough memory for star field.\n");
    trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\stars.cpp", 0x91);
    sttng_fatal_error(0, "Not enough memory for star field.\n", config_error_exit_code());
  }
  stars_randomize();
  return;
}

/** @brief Frees the star field.  [dec] 0x8529c */
void stars_free(void)
{
  util_free(g_stars);
  return;
}


/** @brief Fills the star field with random stars.  [dec] 0x852bb */
void stars_randomize(void)
{
  unsigned i;
  Star *s;
  int rangeX;
  int rangeY;

  s = (Star *)g_stars;
  rangeX = 0x770;
  rangeY = 0x770;
  for (i = 0; i < STAR_COUNT; i++, s++) {
    s->cls = util_random_below(0xc);
    s->x = (int)util_random_below(rangeX) - g_star_field_half_x;
    s->y = (int)util_random_below(rangeY) - g_star_field_half_y;
  }
}

/** @brief Re-seeds the star positions when the camera has moved (copy of the camera kept for the next call).  [dec] 0x85356 */
void stars_update(void)
{
  if (g_stars_disabled == 0) {
    if (g_camera != 0) {
      weapons_camera_rotate((int *)&g_camera_saved);
      weapons_draw_starfield((Star *)g_stars);
      memcpy(&g_camera_saved, g_camera, sizeof(Camera));
    }
  }
  return;
}
