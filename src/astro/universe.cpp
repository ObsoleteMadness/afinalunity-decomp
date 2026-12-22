/** @file universe.cpp */

#define NOPROTO_universe_play_voice_fe0900bf
#define NOPROTO_universe_play_voice_fe0900bd
#define NOPROTO_universe_describe_phenomenon
#define NOPROTO_universe_describe_moon
#define NOPROTO_universe_describe_station
#define NOPROTO_universe_roll_rarity

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "astro.h"
#include "protos_loose.h"
#include "draft_compat.h"
extern void *g_text_moon_name_prefix;  /**< DOS 0x103168 */
extern void *g_text_moon_name_middle;  /**< DOS 0x10316c */
extern undefined1 *g_text_moon_name_suffix;  /**< DOS 0x103170 */
extern char *g_text_gravity_radiation_subspace;  /**< DOS 0x103180 */
extern char *g_text_distortion_danger_avoid;  /**< DOS 0x103184 */
extern char *g_text_reduced_sensor_range_hull_ero;  /**< DOS 0x103188 */
extern char *g_text_danger_use_caution_possibl;  /**< DOS 0x10318c */
extern char *g_text_damage_in_high_gradient_areas;  /**< DOS 0x103190 */
extern char *g_text_subspace_distortion_danger_u;  /**< DOS 0x103194 */
extern char *g_text_drive_with_care_strong_warp_d;  /**< DOS 0x103198 */
extern char *g_text_stress_possible_coil_failure;  /**< DOS 0x10319c */
extern char *g_text_extreme_radiation_subspace;  /**< DOS 0x1031a8 */
extern char *g_text_nebula_danger_avoid;  /**< DOS 0x1031ac */
extern char *g_text_known_zone_of_influence;  /**< DOS 0x1031b4 */
extern char *g_text_light_year;  /**< DOS 0x1031b8 */
extern char *g_text_light_years;  /**< DOS 0x1031bc */
extern char *g_text_this_is_a_class;  /**< DOS 0x1031c0 */
extern char *g_text_white_dwarf;  /**< DOS 0x1031c4 */
extern char *g_text_star;  /**< DOS 0x1031c8 */
extern char *g_text_with_an_absolute_magnitude_of;  /**< DOS 0x1031cc */
extern char *g_text_it_belongs_to_a_binary_star_syst;  /**< DOS 0x1031d0 */
extern char *g_text_sister_star;  /**< DOS 0x1031d4 */
extern char *g_text_of_absolute_magnitude;  /**< DOS 0x1031d8 */
extern char *g_text_this_star_is_currently_unscanned;  /**< DOS 0x1031dc */
extern char *g_text_it_possesses_no_planets;  /**< DOS 0x1031e0 */
extern char *g_text_it_possesses_1_planet;  /**< DOS 0x1031e4 */
extern char *g_text_planets;  /**< DOS 0x1031e8 */
extern char *g_text_which_is_known_to_be_uninhabited;  /**< DOS 0x1031ec */
extern char *g_text_which_is_known_to_be_inhabited;  /**< DOS 0x1031f0 */
extern char *g_text_none;  /**< DOS 0x1031f4 */
extern char *g_text_both;  /**< DOS 0x1031f8 */
extern char *g_text_all;  /**< DOS 0x1031fc */
extern char *g_text_of_which_is_known_to_be_inhabite;  /**< DOS 0x103200 */
extern char *g_text_of_which_are_known_to_be_inhabit;  /**< DOS 0x103204 */
extern char *g_text_orbits_this_system;  /**< DOS 0x103208 */
extern char *g_text_this_star_system_has_an_asteroid;  /**< DOS 0x10320c */
extern char *g_text_moon_is_a_class;  /**< DOS 0x10326c */
extern char *g_text_moon;  /**< DOS 0x103270 */
extern char *g_text_this_is_a_federation;  /**< DOS 0x103274 */
extern char *g_text_current_status_of_this_unit_is_f;  /**< DOS 0x103278 */
extern char *g_text_current_status_of_this_unit_is;  /**< DOS 0x10327c */
extern char *g_text_fully_operational;  /**< DOS 0x103280 */
extern char *g_text_operational_awaiting_resupply;  /**< DOS 0x103284 */
extern char *g_text_partially_operational;  /**< DOS 0x103288 */
extern char *g_text_non_operational;  /**< DOS 0x10328c */
extern char *g_text_unknown_contact_lost;  /**< DOS 0x103290 */
extern char *g_text_stardate_46254_5;  /**< DOS 0x103294 */
extern char *g_text_it_possesses;  /**< DOS 0x103298 */
extern char *g_text_neither;  /**< DOS 0x10329c */
extern char *g_text_relay_destroyed_by_romulan_fleet;  /**< DOS 0x1032a0 */
extern char *g_text_outpost_destroyed_by_romulan_fle;  /**< DOS 0x1032a4 */
extern char *g_text_federation_outpost_destroyed_by_a;  /**< DOS 0x1032a8 */
extern char *g_voice_fe0900bd;  /**< DOS 0x159e50 */
extern char *g_voice_hazard_second_warning;  /**< DOS 0x159e54 */
extern char *g_voice_fe0900bf;  /**< DOS 0x159e58 */
extern char *g_voice_hazard_first_warning;  /**< DOS 0x159e5c */
extern char *g_text_gas_supergiant_planet_within_its;  /**< DOS 0x159e68 */
extern int g_damage_voice_files[14];  /**< DOS 0x160600 */
extern short g_damage_chances[2][14];  /**< DOS 0x160638 */

/** Per-body ushort flag table (index = body id at +2); bit 0 = route encounter already visited. [inf] (DOS 0x210758) */
extern undefined4 g_body_visited_flags;  /**< DOS 0x210758 */

/** Spectral class letter string "O" (class index 0). [inf] (DOS 0xf67ca) */
extern undefined1 g_star_class_o;  /**< DOS 0xf67ca */

/** "B" (class index 1). [inf] (DOS 0xf67cc) */
extern undefined1 g_star_class_b;  /**< DOS 0xf67cc */

/** "A" (class index 2). [inf] (DOS 0xf67ce) */
extern undefined1 g_star_class_a;  /**< DOS 0xf67ce */

/** "F" (class index 3). [inf] (DOS 0xf67d0) */
extern undefined1 g_star_class_f;  /**< DOS 0xf67d0 */

/** "G" (class index 4). [inf] (DOS 0xf67d2) */
extern undefined1 g_star_class_g;  /**< DOS 0xf67d2 */

/** "K" (class index 5). [inf] (DOS 0xf67d4) */
extern undefined1 g_star_class_k;  /**< DOS 0xf67d4 */

/** "M" (class index 6). [inf] (DOS 0xf67d6) */
extern undefined1 g_star_class_m;  /**< DOS 0xf67d6 */

/** String appended after the subclass digit (class text suffix). [inf] (DOS 0xf67d8) */
extern undefined1 g_star_class_suffix;  /**< DOS 0xf67d8 */

/** String appended after a count in universe_system_text. [inf] (DOS 0xf6608) */
extern undefined1 g_count_suffix;  /**< DOS 0xf6608 */

/** Scratch word storing the numeric argument of the status text being built (param written as a short). [inf] (DOS 0x21084c) */
extern undefined4 g_universe_text_arg;  /**< DOS 0x21084c */

/** 3000-byte text buffer for the system/body description text. [asm] (DOS 0x210698) */
extern undefined4 g_universe_text_buf;  /**< DOS 0x210698 */

/** Scratch byte copied from the body record (+0x2c) by universe_set_text_defaults. [inf] (DOS 0x210850) */
extern undefined1 g_universe_text_byte;  /**< DOS 0x210850 */

/** Shared buffer returned by the universe_*_class_str helpers ("star", "planet", "moon", "Outpost", spectral class). [asm] (DOS 0x210870) */
extern undefined1 g_universe_number_text;  /**< DOS 0x210870 */
void universe_play_voice_fe0900bf(void);
void universe_play_voice_fe0900bd(void);

int crt_rand(...);
int crt_srand(...);
void universe_describe_phenomenon(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4);
void universe_describe_moon(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4);
void universe_describe_station(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,int param_5);
int universe_roll_rarity(void);

extern signed char g_planet_budget;   /**< DOS 0x1604f8: planet-class budget left while a system is made */

extern long g_body_type_values[];   /**< DOS 0x160458: per body type byte, the value kept in AstroBody::unknown_24 */

/** Load astro.db and turn it into the universe tables: 512 sectors (0x24 bytes), then every sector's systems
 *  (0x44) and open-space bodies (0x28), then two counted runs of stations (open-space ones, one per sector,
 *  and ones in systems, which flag their system), then the strings.  Each string offset becomes a pointer
 *  (-1 meaning none becomes 0).
 *  @note DOS VA 0x5b678 [asm]; astro_init calls it with &g_sectors. */
void universe_load(AstroSector **out)
{
  int i;
  int j;
  long size;
  long space_stations;
  long system_stations;
  AstroSector *sectors;
  AstroSystem *sys;
  AstroSector *sec;
  AstroBody *body;
  long *p;
  AstroStation *st;
  AstroStation *first;
  AstroStation *st2;
  char *strings;

  *out = (AstroSector *)resmgr_load("astro.db", &size);
  sectors = *out;
  sys = (AstroSystem *)&sectors[0x200];
  sec = sectors;
  for (i = 0; i < 0x200; i++) {
    sec->systems = sys;
    sys += sec->system_count;
    sec++;
  }
  sec = sectors;
  body = (AstroBody *)sys;
  for (i = 0; i < 0x200; i++) {
    sec->bodies = body;
    body += sec->body_count;
    sec++;
  }
  p = (long *)body;
  space_stations = *p++;
  system_stations = *p++;
  st = (AstroStation *)p;
  first = st;
  for (i = 0; i < space_stations; i++) {
    sec = &sectors[st->at.sector];
    sec->stations = st;
    sec->station_count = 1;
    st++;
  }
  st2 = st;
  for (i = 0; i < system_stations; i++) {
    sec = &sectors[st2->at.in_system.sector];
    sys = &sec->systems[st2->at.in_system.system];
    sys->flags |= 4;
    if (st2->kind == 0x83)
      sys->flags |= 8;
    sys->station_planet = st2->at.in_system.planet;
    sys->station_kind = st2->kind;
    sys->station = st2;
    st2++;
  }
  strings = (char *)st2;
  sec = sectors;
  for (i = 0; i < 0x200; i++) {
    sys = sec->systems;
    for (j = 0; j < sec->system_count; j++) {
      sys->name += (long)strings;
      if (sys->class_name != (char *)-1)
        sys->class_name += (long)strings;
      else
        sys->class_name = 0;
      if (sys->string_34 != (char *)-1)
        sys->string_34 += (long)strings;
      else
        sys->string_34 = 0;
      if (sys->string_38 != (char *)-1)
        sys->string_38 += (long)strings;
      else
        sys->string_38 = 0;
      sys++;
    }
    body = sec->bodies;
    for (j = 0; j < sec->body_count; j++) {
      body->name += (long)strings;
      body->unknown_24 = g_body_type_values[(unsigned char)body->type];
      body++;
    }
    if (sec->description != (char *)-1)
      sec->description += (long)strings;
    else
      sec->description = 0;
    sec++;
  }
  st = first;
  for (i = 0; i < space_stations; i++) {
    st->name += (long)strings;
    st++;
  }
  st2 = st;
  for (i = 0; i < system_stations; i++) {
    st2->name += (long)strings;
    st2++;
  }
}

/** @brief Splits a packed sector number into its three 3-bit coordinates.
 *  @note Mac TrekGame.ppc: 0x11992c.
 *  @note DOS VA 0x5b9c7, 58 bytes. */
void universe_unpack_sector(int packed,uint *low,uint *middle,uint *high)
{
  *low = packed & 7;
  packed >>= 3;
  *middle = packed & 7;
  packed >>= 3;
  *high = packed & 7;
}

/** Roll how many planets a system has (seeded by the system's seed): a system with bit 1 has one 10% of the
 *  time, else none; others have none 10% of the time, else 1..6 (bit 2) or 1..10.  A system flagged 0x10 or
 *  with a station always has at least one.
 *  @note DOS VA 0x5ba01 [asm]; universe_gen_planets calls it. */
void universe_nplanets(AstroSystem *sys)
{
  crt_srand(sys->seed);
  if (sys->bits.bit_01) {
    if (diff_random(99) >= 0x5a)
      sys->planet_count = 1;
    else
      sys->planet_count = 0;
  } else if (diff_random(99) >= 10) {
    sys->planet_count = diff_random(sys->bits.bit_02 ? 5 : 9) + 1;
  } else {
    sys->planet_count = 0;
  }
  if (sys->planet_count == 0) {
    if (sys->bits.bit_10 || sys->bits.has_station)
      sys->planet_count = 1;
  }
}

/** Per-body ushort flag table (index = body id at +2); bit 0 = route encounter already visited. [inf] (DOS 0x210758) */
extern short *g_body_state_words;  /**< DOS 0x210758: the body-state words (signed here) */
/** Per-body ushort flag table (index = body id at +2); bit 0 = route encounter already visited. [inf] (DOS 0x210758) */
extern unsigned short *g_body_states;  /**< DOS 0x210758: (as astro.cpp) */

/** Make a system's planets the first time it is looked at: seeded by the system's seed (+8), the class
 *  budget is reset to 0x22, the count chosen (universe_nplanets), each planet made (universe_planet_init),
 *  one maybe given bit 1, and in a system flagged 0x10 the inhabited planets set (the one named by its
 *  string_34 "n?name" if it has one, else at random with at least one).  Body-state bits 5.. mark planets,
 *  and string_34 names its planet.  Three rolls at the start are made only to step the generator.
 *  @note DOS VA 0x5bada [asm]. */
void universe_gen_planets(AstroSystem *sys, int sector)
{
  int which;
  AstroPlanet *made;
  int i;
  AstroPlanet *p;
  unsigned short roll2;
  unsigned short roll3;
  unsigned short roll1;

  crt_srand(sys->seed);
  g_planet_budget = 0x22;
  roll3 = sector + diff_random(999);
  roll1 = diff_random(1);
  roll2 = diff_random(9) + 1;
  if (sys->planets == 0) {
    universe_nplanets(sys);
    if (sys->planet_count != 0) {
      universe_set_text_defaults(sys);
      made = (AstroPlanet *)util_alloc_zeroed_b(sys->planet_count * 0x34, "..\\astro\\universe.cpp", 0x157);
      sys->planets = made;
      for (i = 0; i < sys->planet_count; ++i) {
        made->index = i;
        universe_planet_init(sys, made++);
      }
      if (diff_random(99) >= 0x46) {
        if (sys->planet_count == 1)
          which = 0;
        else
          which = diff_random(sys->planet_count - 2);
        sys->planets[which].bits.bit_01 = 1;
      }
      if (sys->bits.bit_10) {
        int n = 0;
        short state = g_body_state_words[sys->id];
        p = sys->planets;
        state = ((short)(state & 8) ? (short)1 : (short)0);
        if (sys->string_34 == 0) {
          int j;
          for (j = 0; j < sys->planet_count; j++) {
            n += universe_set_inhabited(p, 1, state);
            p++;
          }
          if (n == 0) {
            j = diff_random(sys->planet_count - 1);
            universe_set_inhabited(&sys->planets[j], 0, state);
          }
        } else {
          int k = (signed char)sys->string_34[0] - '0';
          n = 1;
          p = &sys->planets[k];
          universe_set_inhabited(p, 0, -1);
        }
      }
      p = sys->planets;
      for (i = 0; i < sys->planet_count; i++) {
        if (g_body_state_words[sys->id] & (1 << (i + 5)))
          *(char *)&p->id |= 2;
        p++;
      }
      if (sys->string_34 && ((bool)(g_body_states[sys->id] & 0x10) ? 1 : 0)) {
        int k = (signed char)sys->string_34[0] - '0';
        if (k < 0 || k >= sys->planet_count)
          sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
        sys->planets[k].name = util_strdup(sys->string_34 + 2);
      }
    }
    p = sys->planets;
    for (i = 0; i < sys->planet_count; i++)
      p->picture = crt_rand();
  }
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x119d90.
 *  @note DOS VA 0x5be53, 224 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 95% identical). Mac call -> DOS call: movie_189e58 -> util_free. Constants that differ (DOS vs Mac, usually __LINE__ of the allocator/error call): 0x1fc vs 0x1ba, 0x201 vs 0x1bf.
 */
void universe_free_planets(AstroSystem *system)
{
  int planet_index;
  int moon_index;
  AstroMoon *moon;
  AstroPlanet *planet;

  if (system->planet_count != 0) {
    planet = system->planets;
    for (planet_index = 0; planet_index < system->planet_count; planet_index++) {
      if (planet->moon_count != 0) {
        moon = planet->moons;
        for (moon_index = 0; moon_index < planet->moon_count; moon_index++) {
          mem_free(moon->name, "..\\astro\\universe.cpp", 0x1ba);
          moon++;
        }
        util_free((Menu *)planet->moons);
      }
      mem_free(planet->name, "..\\astro\\universe.cpp", 0x1bf);
      planet++;
    }
    util_free((Menu *)system->planets);
    system->planets = 0;
  }
}

/** Free a place's description lines (+0x18; planets, moons and stations alike) if it has them.
 *  @note DOS VA 0x5bf33 [asm]. */
void universe_free_text(void *place)
{
  AstroStation *p = (AstroStation *)place;

  if (p->text) {
    univrtns_free_lines((Doab *)p->text);
    p->text = 0;
  }
}

/** @brief Returns 1 when the system's inhabited flag is clear and its value at +0x24 is below 60. [inf]
 *  @note DOS VA 0x5bf6d, 61 bytes. */
undefined1 universe_system_uninhabited(int param_1)

{
  if ((*(unsigned *)(param_1 + 0x20) & 1) != 0) {
    return 0;
  }
  if (*(int *)(param_1 + 0x22) >> 0x10 >= 0x3c) {
    return 0;
  }
  return 1;
}

/** @brief Builds the description text of a nebula, anomaly or other deep-space object once. */
void universe_describe_phenomenon(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int local_14;

  if (*(int *)(param_1 + 0x18) == 0) {
    local_14 = *(unsigned char *)(param_1 + 6);
    (*(undefined2 *)((char *)&g_universe_text_arg + 0)) = (undefined2)param_4;
    crt_srand(*(undefined4 *)(param_1 + 8));
    memset(g_universe_text_buf,0,3000);
    strcpy(g_universe_text_buf,*(char **)(param_1 + 0x1c));
    if (local_14 == 'C') {
      strcat(g_universe_text_buf,g_text_moon_name_prefix);
      if ((diff_random(99) & 0xffff) >= 0xf) {
        strcat(g_universe_text_buf,"L ");
      }
      else {
        strcat(g_universe_text_buf,"I ");
      }
      strcat(g_universe_text_buf,g_text_moon_name_middle);
      strcat(g_universe_text_buf,g_text_moon_name_suffix);
    }
    else if (local_14 == 'D') {
      strcat(g_universe_text_buf,g_text_gravity_radiation_subspace);
      strcat(g_universe_text_buf,g_text_distortion_danger_avoid);
    }
    else if (local_14 == 'A') {
      strcat(g_universe_text_buf,g_text_reduced_sensor_range_hull_ero);
      strcat(g_universe_text_buf,g_text_danger_use_caution_possibl);
      strcat(g_universe_text_buf,g_text_damage_in_high_gradient_areas);
    }
    else if (local_14 == 'E') {
      strcat(g_universe_text_buf,g_text_subspace_distortion_danger_u);
      strcat(g_universe_text_buf,g_text_drive_with_care_strong_warp_d);
      strcat(g_universe_text_buf,g_text_stress_possible_coil_failure);
    }
    else if (local_14 == 'B') {
      strcat(g_universe_text_buf,g_text_extreme_radiation_subspace);
      strcat(g_universe_text_buf,g_text_nebula_danger_avoid);
    }
    strcat(g_universe_text_buf,g_text_known_zone_of_influence);
    univrtns_append_number(*(int *)(param_1 + 0x1e) >> 0x10,g_universe_text_buf);
    if (*(int *)(param_1 + 0x1e) >> 0x10 == 1) {
      strcat(g_universe_text_buf,g_text_light_year);
    }
    else {
      strcat(g_universe_text_buf,g_text_light_years);
    }
    *(int *)(param_1 + 0x18) = univrtns_cvt_string((char *)(g_universe_text_buf),(int)(short)param_2,(short)param_3);
  }
  return;
}

void universe_system_text (int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
               undefined4 param_5)

{
  if (*(int *)(param_1 + 0x18) == 0) {
    (*(undefined2 *)((char *)&g_universe_text_arg + 0)) = (undefined2)param_5;
    memset(g_universe_text_buf,0,3000);
    crt_srand(*(undefined4 *)(param_1 + 8));
    strcpy(g_universe_text_buf,g_text_this_is_a_class);
    strcat(g_universe_text_buf,universe_star_class_str(*(int *)(param_1 + 0x22) >> 0x10));
    if ((*(unsigned *)(param_1 + 0x20) & 1) != 0) {
      strcat(g_universe_text_buf,g_text_white_dwarf);
    }
    else {
      strcat(g_universe_text_buf,g_text_star);
    }
    strcat(g_universe_text_buf,g_text_with_an_absolute_magnitude_of);
    strcat(g_universe_text_buf,univrtns_format_fixed(*(int *)(param_1 + 0x24) >> 0x10));
    strcat(g_universe_text_buf,".  ");
    if ((*(unsigned *)(param_1 + 0x20) & 2) != 0) {
      short sister_class;
      short sister_magnitude;
      universe_binary_star(param_1,&sister_class,&sister_magnitude);
      strcat(g_universe_text_buf,g_text_it_belongs_to_a_binary_star_syst);
      strcat(g_universe_text_buf,universe_star_class_str(sister_class));
      strcat(g_universe_text_buf,g_text_sister_star);
      strcat(g_universe_text_buf,g_text_of_absolute_magnitude);
      strcat(g_universe_text_buf,univrtns_format_fixed(sister_magnitude));
      strcat(g_universe_text_buf,". ");
    }
    if ((((bool)((*(short **)&g_body_visited_flags)[*(int *)(param_1 + 2) >> 0x10] & 4) ? 1 : 0) == 0) && (((bool)((*(short **)&g_body_visited_flags)[*(int *)(param_1 + 2) >> 0x10] & 8) ? 1 : 0) == 0)) {
      strcat(g_universe_text_buf,g_text_this_star_is_currently_unscanned);
    }
    else if (((bool)((*(short **)&g_body_visited_flags)[*(int *)(param_1 + 2) >> 0x10] & 8) ? 1 : 0) != 0) {
      universe_gen_planets(param_1,param_2);
      crt_srand(*(undefined4 *)(param_1 + 8));
      if (*(int *)(param_1 + 0x2c) == 0) {
        strcat(g_universe_text_buf,g_text_it_possesses_no_planets);
      }
      else if (*(int *)(param_1 + 0x2c) == 1) {
        strcat(g_universe_text_buf,g_text_it_possesses_1_planet);
      }
      else {
        strcat(g_universe_text_buf,g_text_it_possesses);
        univrtns_append_number(*(int *)(param_1 + 0x2a) >> 0x10,g_universe_text_buf);
        strcat(g_universe_text_buf,g_text_planets);
      }
      if (*(int *)(param_1 + 0x2c) != 0) {
        int inhabited = universe_count_inhabited(param_1);
        if (*(int *)(param_1 + 0x2c) == 1) {
          if (inhabited == 0) {
            strcat(g_universe_text_buf,g_text_which_is_known_to_be_uninhabited);
          }
          else {
            strcat(g_universe_text_buf,g_text_which_is_known_to_be_inhabited);
          }
        }
        else {
          if (inhabited == 0) {
            if (*(int *)(param_1 + 0x2c) != 2) {
              strcat(g_universe_text_buf,g_text_none);
            }
            else {
              strcat(g_universe_text_buf,g_text_neither);
            }
          }
          else if (inhabited == *(int *)(param_1 + 0x2c)) {
            if (inhabited == 2) {
              strcat(g_universe_text_buf,g_text_both);
            }
            else {
              strcat(g_universe_text_buf,g_text_all);
            }
          }
          else {
            univrtns_append_number((int)(short)inhabited,g_universe_text_buf);
            strcat(g_universe_text_buf,&g_count_suffix);
          }
          if ((inhabited == 1) || (inhabited == 0)) {
            strcat(g_universe_text_buf,g_text_of_which_is_known_to_be_inhabite);
          }
          else {
            strcat(g_universe_text_buf,g_text_of_which_are_known_to_be_inhabit);
          }
        }
      }
      if ((*(unsigned *)(param_1 + 0x20) & 4) != 0) {
        int station = *(int *)(param_1 + 0x40);
        strcat(g_universe_text_buf,*(char **)(station + 0x1c));
        strcat(g_universe_text_buf,g_text_orbits_this_system);
      }
      if ((signed char)universe_has_flagged_planet(param_1)) {
        strcat(g_universe_text_buf,g_text_this_star_system_has_an_asteroid);
      }
      universe_free_planets((AstroSystem *)param_1);
    }
    *(int *)(param_1 + 0x18) = univrtns_cvt_string((char *)(g_universe_text_buf),(int)(short)param_3,(short)param_4);
  }
  return;
}

/** @brief Builds a planet's description text once. */
void universe_describe_planet(undefined4 param_1,int planet,int *body,undefined4 param_4,short width,short font,int text_arg)
{
  int number;

  if (body[6] == 0) if ((((bool)((*(short **)&g_body_visited_flags)[*(int *)(planet + 2) >> 0x10] & 8)) ? 1 : 0)) {
    if (*(int *)(planet + 0x38) != 0 && **(char **)(planet + 0x38) != 'm' && (((bool)((*(short **)&g_body_visited_flags)[*(int *)(planet + 2) >> 0x10] & 0x10)) ? 1 : 0)) {
      number = **(signed char **)(planet + 0x38) - '0';
      if (number < 0 || number >= *(int *)(planet + 0x2c)) {
        sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
      }
      if (number == *body) {
        memset(g_universe_text_buf,0,3000);
        strcpy(g_universe_text_buf,(char *)(*(int *)(planet + 0x38) + 2));
        body[6] = univrtns_cvt_string((char *)g_universe_text_buf,width,font);
        return;
      }
    }
    *(short *)&g_universe_text_arg = text_arg;
    crt_srand(body[2]);
    memset(g_universe_text_buf,0,3000);
    strcpy(g_universe_text_buf,(&g_text_gas_supergiant_planet_within_its)[*(int *)((char *)body + 0x21) >> 0x18]);
    body[6] = univrtns_cvt_string((char *)g_universe_text_buf,width,font);
  }
}

/** @brief Builds a moon's description text ("This is a class X moon") once. */
void universe_describe_moon(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  if (*(int *)(param_1 + 0x18) == 0) {
    (*(undefined2 *)((char *)&g_universe_text_arg + 0)) = (undefined2)param_4;
    crt_srand(*(undefined4 *)(param_1 + 8));
    memset(g_universe_text_buf,0,3000);
    strcpy(g_universe_text_buf,g_text_moon_is_a_class);
    strcat(g_universe_text_buf,(char *)univrtns_class_letter(*(int *)(param_1 + 0x1f) >> 0x18));
    strcat(g_universe_text_buf,g_text_moon);
    *(int *)(param_1 + 0x18) = univrtns_cvt_string((char *)(g_universe_text_buf),(int)(short)param_2,(short)param_3);
  }
  return;
}

/** @brief Builds a station's description text once: its type and its state. */
void universe_describe_station(int station,short width,short font,int text_arg,int planet)
{
  if (*(int *)(station + 0x18) == 0) {
    *(short *)&g_universe_text_arg = text_arg;
    crt_srand(*(undefined4 *)(station + 8));
    memset(g_universe_text_buf,0,3000);
    if (planet != 0 && *(int *)(planet + 0x38) != 0 && **(char **)(planet + 0x38) == 'm' &&
        (((bool)((*(short **)&g_body_visited_flags)[*(int *)(planet + 2) >> 0x10] & 0x10)) ? 1 : 0)) {
      strcpy(g_universe_text_buf,(char *)(*(int *)(planet + 0x38) + 2));
      *(int *)(station + 0x18) = univrtns_cvt_string((char *)g_universe_text_buf,width,font);
      return;
    }
    strcpy(g_universe_text_buf,g_text_this_is_a_federation);
    strcat(g_universe_text_buf,(char *)univrtns_station_type_text(*(byte *)(station + 6)));
    strcat(g_universe_text_buf,".  ");
    if (!((((bool)(*(*(short **)&g_body_visited_flags + (*(int *)(station + 2) >> 0x10)) & 0x10)) ? 1 : 0))) {
      if (*(byte *)(station + 6) == 0x83 || *(byte *)(station + 6) == 0x84 || *(byte *)(station + 6) == 0x80) {
        strcat(g_universe_text_buf,g_text_current_status_of_this_unit_is_f);
      }
      else {
        strcat(g_universe_text_buf,g_text_current_status_of_this_unit_is);
        ushort status = diff_random(4);
        switch (status) {
        case 0:
          strcat(g_universe_text_buf,g_text_fully_operational);
          break;
        case 1:
          strcat(g_universe_text_buf,g_text_operational_awaiting_resupply);
          break;
        case 2:
          strcat(g_universe_text_buf,g_text_partially_operational);
          break;
        case 3:
          strcat(g_universe_text_buf,g_text_non_operational);
          break;
        case 4:
          strcat(g_universe_text_buf,g_text_unknown_contact_lost);
          strcat(g_universe_text_buf,g_text_stardate_46254_5);
          break;
        default:
          break;
        }
      }
    }
    else if (*(byte *)(station + 6) == 0x84) {
      if (*(int *)(station + 2) >> 0x10 == 0xf4a) {
        strcat(g_universe_text_buf,g_text_federation_outpost_destroyed_by_a);
      }
      else {
        strcat(g_universe_text_buf,g_text_outpost_destroyed_by_romulan_fle);
      }
    }
    else if (*(byte *)(station + 6) == 0x81) {
      strcat(g_universe_text_buf,g_text_relay_destroyed_by_romulan_fleet);
    }
    *(int *)(station + 0x18) = univrtns_cvt_string((char *)g_universe_text_buf,width,font);
  }
}

extern undefined1 tbl_binary_star_mag;
void universe_binary_star(int param_1,short *param_2,undefined2 *param_3)

{
  if ((*(unsigned *)(param_1 + 0x20) & 2) != 0) {
    crt_srand(*(undefined4 *)(param_1 + 8));
    if ((diff_random(99) & 0xffff) >= 0x23) {
      *param_2 = (short)diff_random(9) + 0x3c;
    }
    else if ((diff_random(99) & 0xffff) >= 0x55) {
      *param_2 = (short)diff_random(9) + 0x32;
    }
    else if ((diff_random(99) & 0xffff) >= 0x5c) {
      *param_2 = (short)diff_random(9) + 0x28;
    }
    else if ((diff_random(99) & 0xffff) >= 0x62) {
      *param_2 = (short)diff_random(9) + 0x1e;
    }
    else {
      *param_2 = (short)diff_random(0x1d);
    }
    *param_3 = *(undefined2 *)(&tbl_binary_star_mag + *param_2 * 2);
  }
  return;
}

/** @brief Returns the moon's own name, or its catalogue name when it has none.
 *  @note DOS VA 0x5cd5a, 57 bytes. */
undefined4 universe_moon_name(int param_1)

{
  undefined4 local_14;
  
  if (*(int *)(param_1 + 0x24) != 0) {
    local_14 = *(undefined4 *)(param_1 + 0x24);
  }
  else {
    local_14 = *(undefined4 *)(param_1 + 0x1c);
  }
  return local_14;
}

/** @brief Returns the planet's own name, or its catalogue name when it has none.
 *  @note DOS VA 0x5cd93, 57 bytes. */
undefined4 universe_planet_name(int param_1)

{
  undefined4 local_14;
  
  if (*(int *)(param_1 + 0x2c) != 0) {
    local_14 = *(undefined4 *)(param_1 + 0x2c);
  }
  else {
    local_14 = *(undefined4 *)(param_1 + 0x1c);
  }
  return local_14;
}

/** @brief Returns the system's own name, or its catalogue name when it has none.
 *  @note DOS VA 0x5cdcc, 57 bytes. */
undefined4 universe_system_name(int param_1)

{
  undefined4 local_14;
  
  if (*(int *)(param_1 + 0x30) != 0) {
    local_14 = *(undefined4 *)(param_1 + 0x30);
  }
  else {
    local_14 = *(undefined4 *)(param_1 + 0x1c);
  }
  return local_14;
}

/** Whether any of a system's planets has bit 1 of its flags.
 *  @note DOS VA 0x5ce05 [asm]. */
bool universe_has_flagged_planet(AstroSystem *sys)
{
  AstroPlanet *p;
  int found;
  int i;

  p = sys->planets;
  found = 0;
  i = 0;
  while (found == 0 && i < sys->planet_count) {
    found = (short)(*(short *)&p->flags & 1);
    p++;
    i++;
  }
  return found != 0;
}

/** @brief Counts the inhabited planets of a system; the system at (88,45,41) counts as inhabited once it has been visited.
 *  @note Mac TrekGame.ppc: 0x11ad0c.
 *  @note DOS VA 0x5ce7a, 219 bytes. */
int universe_count_inhabited(int param_1)
{
  int count;
  AstroPlanet *planet;
  int i;

  if (*(int *)(param_1 + 0x3c) == 0) {
    return 0;
  }
  count = 0;
  planet = *(AstroPlanet **)(param_1 + 0x3c);
  for (i = 0; i < *(int *)(param_1 + 0x2c); i++) {
    if ((bool)(*((byte *)planet + 0x20) & 0x10)) {
      count++;
    }
    planet++;
  }
  if (count == 0) {
    int position = *(int *)(param_1 + 0xc) * 1000000 + *(int *)(param_1 + 0x10) * 1000 + *(int *)(param_1 + 0x14);
    if (position == 0x53f7631 && ((bool)((*(short **)&g_body_visited_flags)[*(int *)(param_1 + 2) >> 0x10] & 0x10) ? 1 : 0)) {
      count = 1;
    }
  }
  return count;
}

extern signed char g_gen_orbit;          /**< DOS 0x21084e: next orbit slot while a system's planets are made */
extern signed char g_moon_budget;        /**< DOS 0x21084f: moons left to hand out in the system (10) */
extern char g_planet_numerals[][5];      /**< DOS 0x1604fc: "I" .. "X", a planet's number in its name */
extern char g_moon_letters[][2];         /**< DOS 0x160530: "a" .. "e", a moon's letter */

/** Make one planet of a system: picture seed, orbit slot and position, class (universe_planet_class), maybe a
 *  ring (never in a system with a station), its name (the system's name and a Roman numeral) and up to four
 *  moons drawn from the system's moon budget, each with an orbit, a picture seed, a name ("Ia", "II-b" style:
 *  a space unless the name ends in a numeral letter) and a class (universe_moon_class).
 *  @note DOS VA 0x5cf55 [asm]; universe_gen_planets calls it for each planet. */
void universe_planet_init(AstroSystem *sys, AstroPlanet *planet)
{
  planet->picture = diff_random(0xffff);
  planet->orbit = g_gen_orbit;
  universe_orbit_position(&planet->pos, sys->unknown_28, planet->orbit);
  planet->size = universe_planet_class(sys, planet);
  int ring = sys->bits.has_station ? 0 : diff_random(99) >= 0x3c;
  if (ring)
    planet->bits.bit_02 = 1;
  g_gen_orbit++;
  char name[128];
  if (sys->class_name)
    strcpy(name, sys->class_name);
  else if (sys->name)
    strcpy(name, sys->name);
  else
    strcpy(name, "");
  strcat(name, " ");
  strcat(name, g_planet_numerals[planet->index]);
  planet->name = util_strdup(name);
  if (g_moon_budget <= 0 || diff_random(99) >= 0x3c) {
    planet->moon_count = 0;
    planet->moons = 0;
  } else {
    planet->moon_count = 1;
    if (diff_random(99) >= 0x40) {
      planet->moon_count++;
      if (diff_random(99) >= 0x4e) {
        planet->moon_count++;
        if (diff_random(99) >= 0x57)
          planet->moon_count++;
      }
    }
    if (g_moon_budget < planet->moon_count)
      planet->moon_count = g_moon_budget;
    g_moon_budget -= planet->moon_count;
    planet->moons = (AstroMoon *)util_alloc_zeroed_b(planet->moon_count * 0x28, "..\\astro\\universe.cpp", 0x42d);
    for (int i = 0; i < planet->moon_count; i++) {
      AstroPoint pos = planet->pos;
      universe_moon_orbit(pos, (short)planet->index, sys->unknown_28, (short)i, &planet->moons[i].pos);
      planet->moons[i].picture = crt_rand();
      strcpy(name, planet->name);
      char last = planet->name[strlen(planet->name) - 1];
      if (!(last == 'X' || last == 'V' || last == 'I'))
        strcat(name, " ");
      strcat(name, g_moon_letters[i]);
      planet->moons[i].name = util_strdup(name);
      planet->moons[i].size = universe_moon_class(sys, planet->moons[i].pos, planet->size);
    }
  }
  planet->bits.bit_01 = 0;
}

/** Choose a planet's class.  The star's zone value at the planet's position (universe_star_value: 1..3 the
 *  temperate band, below 1 hot, above 3 cold) and a run of percentage rolls pick a class and a budget,
 *  which universe_class_budget turns into the class actually given.  Big hot stars (star class above 25)
 *  in systems flagged 0x10 get classes 12/13 where others would get 2.
 *  @note DOS VA 0x5d355 [asm]; universe_planet_init calls it. */
int universe_class_budget(AstroSystem *sys, AstroPlanet *planet, int class_a, int class_b);

int universe_planet_class(AstroSystem *sys, AstroPlanet *planet)
{
  long seed;
  int zone;
  int r;
  AstroPoint pos;

  pos = planet->pos;
  seed = universe_combine_coords(pos);
  {
    zone = universe_star_value(sys->star_class, seed);
    if (zone >= 1 && zone <= 3) {
      if (diff_random(99) >= 0x2d) {
        if (sys->star_class <= 0x19 || !sys->bits.bit_10) {
          return universe_class_budget(sys, planet, 2, 10);
        }
        else {
          return universe_class_budget(sys, planet, 0xc, 10);
        }
      }
      if (diff_random(99) >= 0x5a) {
        r = diff_random(2);
        if (r == 0) {
          return universe_class_budget(sys, planet, 2, 10);
        }
        else if (r == 1) {
          return universe_class_budget(sys, planet, 10, 8);
        }
        else {
          return universe_class_budget(sys, planet, 8, 8);
        }
      }
      if (diff_random(99) >= 0x5d) {
        if (sys->star_class <= 0x19 || !sys->bits.bit_10) {
          return universe_class_budget(sys, planet, 2, 10);
        }
        else {
          return universe_class_budget(sys, planet, 0xd, 10);
        }
      }
      r = diff_random(2);
      if (r == 0) {
        return universe_class_budget(sys, planet, 3, 10);
      }
      else if (r == 1) {
        return universe_class_budget(sys, planet, 4, 10);
      }
      else {
        return universe_class_budget(sys, planet, 5, 10);
      }
    }
    else if (zone < 1) {
      if (diff_random(99) >= 0x2f) {
        return universe_class_budget(sys, planet, 9, 8);
      }
      if (diff_random(99) >= 0x41) {
        return universe_class_budget(sys, planet, 6, 9);
      }
      return universe_class_budget(sys, planet, 8, 8);
    }
    else {
      if (diff_random(99) >= 0x32) {
        return universe_class_budget(sys, planet, 1, 0xb);
      }
      if (diff_random(99) >= 0x50) {
        return universe_class_budget(sys, planet, 0, 0xb);
      }
      if (diff_random(99) >= 0x5a) {
        return universe_class_budget(sys, planet, 8, 8);
      }
      if (diff_random(99) >= 0x5f) {
        return universe_class_budget(sys, planet, 0xb, 8);
      }
      if (diff_random(99) >= 0x61) {
        return universe_class_budget(sys, planet, 0xf, 1);
      }
      r = diff_random(2);
      if (r == 0) {
        return universe_class_budget(sys, planet, 7, 0xb);
      }
      else if (r == 2) {
        return universe_class_budget(sys, planet, 8, 8);
      }
      else {
        return universe_class_budget(sys, planet, 0xe, 0);
      }
    }
  }
}

/** Settle a planet's class against the system's remaining planet budget (g_planet_budget, 0x22 per system):
 *  the first planet always gets class_a; later ones get class_a, else class_b, if its cost fits the share
 *  left for each remaining planet, else class 8 (cost 2).  The cost is taken from the budget.
 *  @note DOS VA 0x5d78f [asm]. */
int universe_class_budget(AstroSystem *sys, AstroPlanet *planet, int class_a, int class_b)
{
  int cost_a;
  int cost_b;
  int left;
  int made;
  int half;
  int limit;

  if (g_planet_budget <= 0)
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  cost_a = universe_class_cost(class_a);
  cost_b = universe_class_cost(class_b);
  made = planet->index;
  left = sys->planet_count - made;
  half = g_planet_budget / 2;
  if (half < left)
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  if (made == 0) {
    g_planet_budget -= cost_a;
    return class_a;
  }
  if (left == 1)
    limit = g_planet_budget;
  else if (left == 2)
    limit = g_planet_budget >> 1;
  else
    limit = (g_planet_budget - 6) / (left - 1);
  if (limit < 2)
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  if (cost_a <= limit) {
    g_planet_budget -= cost_a;
    return class_a;
  }
  if (cost_b <= limit) {
    g_planet_budget -= cost_b;
    return class_b;
  }
  g_planet_budget -= 2;
  return 8;
}

/** The budget a planet class costs while a system's planets are made: giant classes 14/15 cost 6, small
 *  classes 8..11 cost 2, the rest 4.
 *  @note DOS VA 0x5d8e4 [asm]. */
int universe_class_cost(int planet_class)
{
  int cost;

  if (planet_class == 0xe || planet_class == 0xf)
    cost = 6;
  else if (planet_class == 0 || planet_class == 1)
    cost = 4;
  else if (planet_class == 8 || planet_class == 9 || planet_class == 10 || planet_class == 11)
    cost = 2;
  else
    cost = 4;
  return cost;
}

/** @brief Sets the description parameters to their defaults and copies the system's class byte.
 *  @note Mac TrekGame.ppc: 0x11b7d4.
 *  @note DOS VA 0x5d956, 42 bytes. */
void universe_set_text_defaults(int param_1)

{
  (*(undefined1 *)((char *)&g_universe_text_arg + 2)) = 0;
  (*(undefined1 *)((char *)&g_universe_text_arg + 3)) = 10;
  g_universe_text_byte = *(undefined1 *)(param_1 + 0x2c);
  return;
}

/** A position as one seed: (z * 3600 + y * 60 + x) * 1024 / 498.  Seeds planet and moon zones.
 *  @note DOS VA 0x5d980 [asm]. */
long universe_combine_coords(AstroPoint pos)
{
  long v;

  v = pos.z * 0xe10;
  v += pos.y * 0x3c;
  v += pos.x;
  v <<= 10;
  v /= 0x1f2;
  return v;
}

/** A rarity roll 0..3: 3 with about 1.6%, 2 with 78%, 1 with 3.4%, else 0.
 *  @note DOS VA 0x5d9ca [asm]. */
int universe_roll_rarity(void)
{
  if (diff_random(99) >= 0x14) {
    if (diff_random(99) >= 0x62)
      return 3;
    return 2;
  }
  if (diff_random(99) >= 0x52)
    return 1;
  return 0;
}

/** @brief Rolls a random yes or no; the odds depend on the kind (0: 40%, 1: 60%, others 5% or 20%).
 *  @note DOS VA 0x5da4a, 210 bytes. */
char universe_random_chance(int param_1, short param_2)
{
  if (param_1 == 0) {
    char c;
    if ((int)(diff_random(99) & 0xffff) >= 0x3c) c = 1; else c = 0;
    return c;
  }
  if (param_1 == 1) {
    char c;
    if ((int)(diff_random(99) & 0xffff) >= 0x28) c = 1; else c = 0;
    return c;
  }
  if (param_2 != (short)0) {
    char c;
    if ((int)(diff_random(99) & 0xffff) >= 0x5f) c = 1; else c = 0;
    return c;
  } else {
    char c;
    if ((int)(diff_random(99) & 0xffff) >= 0x50) c = 1; else c = 0;
    return c;
  }
}

extern unsigned short g_orbit_distances[];   /**< DOS 0x16053a: orbit distance per orbit slot (tenths, scaled by the system) */

/** The position of orbit slot orbit in a system: g_orbit_distances[orbit] * scale / 10, split into
 *  (x, y, z) = (value % 60, value / 60 % 60, value / 3600).
 *  @note DOS VA 0x5db1c [asm]. */
void universe_orbit_position(AstroPoint *out, short scale, short orbit)
{
  int v;

  v = g_orbit_distances[orbit] * scale;
  v /= 10;
  out->z = (short)(v / 0xe10);
  v -= out->z * 0xe10;
  out->y = (short)(v / 0x3c);
  v -= out->y * 0x3c;
  out->x = (short)v;
}

/** Place a moon of a planet: positions are kept as (x, y, z) = (seconds, minutes, degrees)-style parts of one
 *  orbit value (z * 3600 + y * 60 + x).  The moons share the gap to the next planet's orbit (a planet of
 *  index 14, the last, gets a fixed gap of 63), each moon a share further out plus a random part of half a share.
 *  @note DOS VA 0x5dbac [asm]; universe_planet_init calls it. */
void universe_moon_orbit(AstroPoint pos, short planet, short scale, short moon, AstroPoint *out)
{
  short off;
  unsigned long spacing;

  if (planet == 0xe) {
    spacing = 0x3f;
  } else {
    AstroPoint next;
    universe_orbit_position(&next, scale, (short)(planet + 1));
    unsigned long a = next.x + (next.z * 0xe10 + next.y * 0x3c);
    unsigned long b = pos.x + (pos.z * 0xe10 + pos.y * 0x3c);
    spacing = a - b;
    spacing -= spacing / 10;
    spacing >>= 2;
  }
  if (spacing > 0x3f || spacing == 0)
    spacing = 0x3f;
  unsigned long half = spacing >> 1;
  off = diff_random(half);
  off += half;
  unsigned long d = pos.x + (pos.z * 0xe10 + pos.y * 0x3c);
  d += moon * spacing;
  d += off;
  out->z = (short)(d / 0xe10);
  d -= out->z * 0xe10;
  out->y = (short)(d / 0x3c);
  d -= out->y * 0x3c;
  out->x = (short)d;
}

/** Decide whether a planet is inhabited (sets its 0x10 bit; then a 5% chance for its first moon too).  With
 *  roll 0 it simply is; else the chance depends on its class (12/13 always, 15 50%, 0/7 20%, 2/4/5/6/10 10%,
 *  others 5%).  The random generator is reseeded afterwards from a roll taken first, so the result does not
 *  disturb the rest of the system.  Returns whether it was made inhabited (or the moon roll when it has moons).
 *  @note DOS VA 0x5dcce [asm]; universe_gen_planets calls it. */
int universe_set_inhabited(AstroPlanet *planet, int roll, int unused)
{
  int inhabited;
  int save;

  if (0) return 0;
  inhabited = 0;
  save = (ushort)diff_random(0xffff);
  if (roll == 0) {
    planet->bits.inhabited = 1;
    inhabited = 1;
  }
  else {
    if (planet->size == 0xc || planet->size == 0xd) {
      inhabited = 1;
    }
    else if (planet->size == 0xf) {
      inhabited = (ushort)diff_random(99) >= 0x32 ? 1 : 0;
    }
    else if (planet->size == 0 || planet->size == 7) {
      inhabited = (ushort)diff_random(99) >= 0x50 ? 1 : 0;
    }
    else if (planet->size == 2 || planet->size == 4 || planet->size == 5 || planet->size == 6 || planet->size == 10) {
      inhabited = (ushort)diff_random(99) >= 0x5a ? 1 : 0;
    }
    else {
      inhabited = (ushort)diff_random(99) >= 0x5f ? 1 : 0;
    }
    if (inhabited) {
      planet->bits.inhabited = 1;
      if (planet->moon_count != 0) {
        inhabited = (ushort)diff_random(99) >= 0x5f ? 1 : 0;
        if (inhabited) {
          planet->moons->moon_flags |= 0x10;
        }
      }
    }
  }
  crt_srand(save);
  return inhabited;
}

/** Choose a moon's class from its zone (universe_star_value at its position) and its planet's class:
 *  temperate moons of classes 2..5, 12, 13 are half the time class 10; hot moons of class-6 planets
 *  sometimes 9; cold moons of giants (14, 15, 0) half the time 1, of class 1 sometimes 11 or 7; else 8.
 *  @note DOS VA 0x5dee1 [asm]; universe_planet_init calls it. */
int universe_moon_class(AstroSystem *sys, AstroPoint pos, int planet_class)
{
  long seed;
  int zone;
  int r;

  seed = universe_combine_coords(pos);
  zone = universe_star_value(sys->star_class, seed);
  if (zone >= 1 && zone <= 3) {
    if (planet_class == 0xc || planet_class == 0xd || planet_class == 5 || planet_class == 4 || planet_class == 3 ||
        planet_class == 2) {
      r = diff_random(1);
      if (r == 0)
        return 10;
      else
        return 8;
    }
    return 8;
  }
  if (zone < 1) {
    if (planet_class == 6) {
      if (diff_random(99) >= 0x2f)
        return 9;
    }
    return 8;
  }
  if (planet_class == 0xe || planet_class == 0xf || planet_class == 0) {
    if (diff_random(99) >= 0x32)
      return 1;
  }
  if (planet_class == 1) {
    if (diff_random(99) >= 0x5a)
      return 8;
    r = diff_random(1);
    if (r == 0)
      return 0xb;
    else
      return 7;
  }
  return 8;
}

/** First body-state index of each sector (513 entries). [asm] (DOS 0x21075c) */
extern short *g_sector_body_base;  /**< DOS 0x21075c: first body-state index of each sector (513 entries) */

/** Mark every body of a sector known (body-state bit 1) once the 0x23 threshold of damage_shield_rating(0) is reached.
 *  @note DOS VA 0x5e078 [asm]; astro and the bridge call it for the current sector. */
void universe_mark_sector(int sector)
{
  int level;
  int first;
  int count;
  unsigned short *state;
  int i;

  level = damage_shield_rating(0);
  if (level >= 0x23) {
    first = g_sector_body_base[sector];
    count = g_sector_body_base[sector + 1] - g_sector_body_base[sector];
    state = &g_body_states[first];
    for (i = 0; i < count; i++)
      *state++ |= 1;
  }
}

/** Mark a system's body state 0xc (visited/known) once the 0x23 threshold of damage_shield_rating(0) is reached.
 *  @note DOS VA 0x5e10b [asm]; astro calls it for the system the ship left. */
void universe_mark_system(int id)
{
  int level = damage_shield_rating(0);

  if (id != -1 && level >= 0x23)
    g_body_states[id] |= 0xc;
}

/** @brief Plays the voice line fe0900bf.
 *  @note Mac TrekGame.ppc: 0x11cbf8.
 *  @note DOS VA 0x5e178, 33 bytes. */
void universe_play_voice_fe0900bf(void)

{
  voice_play(g_voice_fe0900bf,1);
  return;
}

/** @brief Plays the voice line fe0900bd.
 *  @note Mac TrekGame.ppc: 0x11cc28.
 *  @note DOS VA 0x5e199, 33 bytes. */
void universe_play_voice_fe0900bd(void)

{
  voice_play(g_voice_fe0900bd,1);
  return;
}

/** @brief Plays the first hazard's voice line and damages the ship when the hazard is active and not yet done. */
void universe_hazard_first(undefined4 param_1)

{
  
  voice_play(g_voice_hazard_first_warning,1);
  if ((!(universe_hazard_is_done(param_1))) && (!!(universe_hazard_is_active(param_1)))) {
    universe_hazard_damage(0x44);
  }
  return;
}

/** @brief Plays the second hazard's voice line and damages the ship when the hazard is active and not yet done. */
void universe_hazard_second(undefined4 param_1)

{
  
  voice_play(g_voice_hazard_second_warning,1);
  if ((!(universe_hazard_is_done(param_1))) && (!!(universe_hazard_is_active(param_1)))) {
    universe_hazard_damage(0x45);
  }
  return;
}

/** @brief Damages ship systems at random with the hazard's odds per system, and plays the voice line of each damaged one.
 *  @note DOS VA 0x5e254, 295 bytes. */
void universe_hazard_damage(uint param_1)
{
  int system;
  int after;
  int kind;
  char text[512];
  bool unused;

  text[0] = 0;
  switch (param_1) {
    case 0x44:
      kind = 0;
      break;
    case 0x45:
      kind = 1;
      break;
    default:
      break;
  }
  unused = 1;
  for (system = 1; system < 14; system++) {
    int chance = g_damage_chances[kind][system];
    if ((ushort)diff_random(99) < chance) {
      int before = damage_get_system_average(0,system);
      damage_modify_system(0,system,3);
      after = damage_get_system_average(0,system);
      if (g_damage_voice_files[system] != 0) {
        voice_play(g_damage_voice_files[system],1);
      }
    }
  }
}

/** @brief Returns the hazard's active byte (+0x24). [inf]
 *  @note DOS VA 0x5e55c, 31 bytes. */
undefined1 universe_hazard_is_active(int param_1)

{
  return *(undefined1 *)(param_1 + 0x24);
}

/** @brief Returns the hazard's done byte (+0x23). [inf]
 *  @note DOS VA 0x5e57c, 31 bytes. */
undefined1 universe_hazard_is_done(int param_1)

{
  return *(undefined1 *)(param_1 + 0x23);
}

extern short g_music_index;                 /**< DOS 0x21086c: next sector music entry used for sector -1 */
extern unsigned short g_sector_music[];     /**< DOS 0x16068c: music per sector (512) */

/** The music of a sector; for sector -1 the next entry of the table in turn.
 *  @note DOS VA 0x5e59c [asm]; the bridge calls it. */
short universe_sector_music(short sector)
{
  short music;

  if (sector == -1) {
    music = g_sector_music[g_music_index];
    if (g_music_index + 1 >= 0x200)
      g_music_index = 0;
    else
      g_music_index++;
  } else {
    music = g_sector_music[sector];
  }
  return music;
}

/** The sector index of a galaxy position (cells of 20 units).
 *  @note DOS VA 0x5e609 [asm]. */
int universe_sector_of(int x, int y, int z)
{
  int index;
  int cx;
  int cy;
  int cz;

  cx = x / 0x14;
  cy = y / 0x14;
  cz = z / 0x14;
  index = universe_sector_index(cx, cy, cz);
  return index;
}

/** The sector index of space cell (x, y, z): x + y * 8 + z * 64, which must be 0..511.
 *  @note DOS VA 0x5e675 [asm]. */
int universe_sector_index(int x, int y, int z)
{
  int index;

  index = x;
  index += y << 3;
  index += z << 6;
  if (index < 0 || index >= 0x200)
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  return index;
}

/** The low five bits of a byte.
 *  @note DOS VA 0x5e6ce [asm]. */
unsigned short universe_low5(unsigned char value)
{
  return value & 0x1f;
}

unsigned long universe_dms_value(unsigned short deg, unsigned short min, unsigned short sec);
/** Three unsigned shorts (degrees, minutes, seconds) passed by value. */
struct UniverseDms {
  unsigned short deg;
  unsigned short min;
  unsigned short sec;
};

/** The seed of a degrees/minutes/seconds triple: universe_dms_value * 1024 / 498 (unsigned).
 *  @note DOS VA 0x5e6ee [asm]. */
unsigned long universe_dms_seed(UniverseDms dms)
{
  unsigned long v;

  v = universe_dms_value(dms.deg, dms.min, dms.sec);
  v <<= 10;
  v /= 0x1f2;
  return v;
}

/** A planet's zone relative to its star: the planet's position seed scaled down by an amount growing with the
 *  star's heat (star class 0..69, hotter is lower).  universe_planet_class treats 1..3 as temperate.
 *  @note DOS VA 0x5e73d [asm]. */
short universe_star_value(short star_class, unsigned long seed)
{
  unsigned long zone;

  if (star_class <= 5)
    zone = seed >> 12;
  else if (star_class <= 0xf)
    zone = seed / 0xa00;
  else if (star_class <= 0x19)
    zone = seed / 0x600;
  else if (star_class <= 0x23)
    zone = seed / 0x300;
  else if (star_class <= 0x2d)
    zone = seed >> 9;
  else if (star_class <= 0x37)
    zone = seed / 0x180;
  else
    zone = seed >> 7;
  return zone;
}

/** Degrees, minutes, seconds -> one value: deg * 3600 + min * 60 + sec.
 *  @note DOS VA 0x5e7f8 [asm]. */
unsigned long universe_dms_value(unsigned short deg, unsigned short min, unsigned short sec)
{
  unsigned long v;

  v = deg * 0xe10;
  v += min * 0x3c;
  v += sec;
  return v;
}

/** Split a value into degrees, minutes and seconds (the inverse of universe_dms_value).
 *  @note DOS VA 0x5e838 [asm]. */
void universe_value_dms(unsigned long v, unsigned short *deg, unsigned short *min, unsigned short *sec)
{
  unsigned long r;

  *deg = v / 0xe10;
  r = v - *deg * 0xe10;
  *min = r / 0x3c;
  r -= *min * 0x3c;
  *sec = r;
}

/** @brief Returns the text for a type of space station. */
undefined * univrtns_station_type_text(unsigned char param_1)

{
  if ((unsigned char)param_1 == ' ') {
    strcpy(&g_universe_number_text,"star");
  }
  else if ((unsigned char)param_1 == '!') {
    strcpy(&g_universe_number_text,"planet");
  }
  else if ((unsigned char)param_1 == '\"') {
    strcpy(&g_universe_number_text,"moon");
  }
  else if ((unsigned char)param_1 == '@') {
    strcpy(&g_universe_number_text,"Antimatter Cloud");
  }
  else if ((unsigned char)param_1 == 'A') {
    strcpy(&g_universe_number_text,"Ion Storm");
  }
  else if ((unsigned char)param_1 == 'B') {
    strcpy(&g_universe_number_text,"Quasaroid");
  }
  else if ((unsigned char)param_1 == 'C') {
    strcpy(&g_universe_number_text,"Rogue Planet");
  }
  else if ((unsigned char)param_1 == 'D') {
    strcpy(&g_universe_number_text,"Blackhole");
  }
  else if ((unsigned char)param_1 == 'E') {
    strcpy(&g_universe_number_text,"Subspace Vortex");
  }
  else if ((unsigned char)param_1 == 'F') {
    strcpy(&g_universe_number_text,"unknown hazard");
  }
  else if (param_1 == 0x80) {
    strcpy(&g_universe_number_text,"Deepspace Station");
  }
  else if (param_1 == 0x81) {
    strcpy(&g_universe_number_text,"subspace communications relay");
  }
  else if (param_1 == 0x82) {
    strcpy(&g_universe_number_text,"navigational & scanning buoy");
  }
  else if (param_1 == 0x83) {
    strcpy(&g_universe_number_text,"Starbase");
  }
  else if (param_1 == 0x84) {
    strcpy(&g_universe_number_text,"Outpost");
  }
  return &g_universe_number_text;
}

undefined * universe_star_class_str(undefined4 param_1)

{
  short local_18;
  short local_14;

  local_18 = (short)param_1 / 10;
  if (local_18 == 0) {
    strcpy(&g_universe_number_text,&g_star_class_o);
  }
  else if (local_18 == 1) {
    strcpy(&g_universe_number_text,&g_star_class_b);
  }
  else if (local_18 == 2) {
    strcpy(&g_universe_number_text,&g_star_class_a);
  }
  else if (local_18 == 3) {
    strcpy(&g_universe_number_text,&g_star_class_f);
  }
  else if (local_18 == 4) {
    strcpy(&g_universe_number_text,&g_star_class_g);
  }
  else if (local_18 == 5) {
    strcpy(&g_universe_number_text,&g_star_class_k);
  }
  else {
    strcpy(&g_universe_number_text,&g_star_class_m);
  }
  local_14 = (int)param_1 - local_18 * 10;
  univrtns_append_number((int)local_14,&g_universe_number_text);
  strcat(&g_universe_number_text,&g_star_class_suffix);
  return &g_universe_number_text;
}
