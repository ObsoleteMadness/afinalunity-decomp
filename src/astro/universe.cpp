/** @file universe.cpp */


#include "exit_codes.h"
#include "codes.h"
#include "astro_codes.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "astro.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "config.h"
#include "crt.h"
#include "damage.h"
#include "diff.h"
#include "resmgr.h"
#include "sttng.h"
#include "universe.h"
#include "univrtns.h"
#include "util.h"
#include "string_casts.h"
#include "trigger.h"
#define SEED_BITS 10
#define MOONS_TO_GIVE 10                 /**< most moons in one system */
#define PLANET_BUDGET 34                 /**< room for the planets of one system: each costs by its class */
#define COST_GIANT 6
#define COST_NORMAL 4
#define COST_SMALL 2
#define FIRST_TEMPERATE_ZONE 1
#define LAST_TEMPERATE_ZONE 3
#define SECTOR_UNITS 20                  /**< galaxy units along one side of a sector */
#define FIRST_MOON_KNOWN_BIT 5          /**< BodyState: from this bit on, one for each planet whose moons are known */
#define SEED_DIVISOR 0x1f2              /**< a coordinate in seconds * 1024 / 498 is a seed */
#define DAMAGE_VOICES 14                /**< the voice lines of g_damage_voice_files */

/* A place in a system is written as degrees, minutes and seconds. */
#define SECONDS_A_DEGREE 0xe10
#define SECONDS_A_MINUTE 0x3c
#define WIDEST_MOON_SPACING 0x3f        /**< seconds between two moons */
#define LAST_PLANET 0xe                 /**< number of the outermost planet a system can have [inf] */
/** True in `percent` of 100 cases (a roll from 0 to 99). */
#define PERCENT_CHANCE(percent) (diff_random(99) >= 100 - (percent))
/* AstroSystem::star_class: ten times the letter's place in O B A F G K M, plus the digit. */
#define STAR_CLASS_F 30
#define STAR_CLASS_G 40
#define STAR_CLASS_K 50
#define STAR_CLASS_M 60
#define SCAN_RATING 35                  /**< the sensors have to work this well to add places to the map */
#define OUTPOST_LOST_TO_ALIENS 0xf4a      /**< the body state number of the outpost that aliens destroyed; the others fell to the Romulans */
#define STORY_SYSTEM_POSITION 88045105  /**< x * 1000000 + y * 1000 + z: the system whose planet the story makes inhabited */
extern char *g_text_moon_name_prefix;  /**< DOS 0x103168 */
extern char *g_text_moon_name_middle;  /**< DOS 0x10316c */
extern char *g_text_moon_name_suffix;  /**< DOS 0x103170 */
extern char *g_text_gravity_radiation_subspace;  /**< DOS 0x103180 */
extern char *g_text_distortion_danger_avoid;  /**< DOS 0x103184 */
extern char *g_text_reduced_sensor_range_hull_ero;  /**< DOS 0x103188 */
extern char *g_text_danger_use_caution_possibl;  /**< DOS 0x10318c */
extern char *g_text_damage_in_high_gradient_areas;  /**< DOS 0x103190 */
extern char *g_text_subspace_distortion_danger;  /**< DOS 0x103194 */
extern char *g_text_drive_with_care;  /**< DOS 0x103198 */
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
extern char *g_text_status_fully_operational;  /**< DOS 0x103278 */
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
extern char *g_text_outpost_destroyed_by_aliens;  /**< DOS 0x1032a8 */
extern char *g_voice_quasaroid;  /**< DOS 0x159e50 */
extern char *g_voice_subspace_vortex;  /**< DOS 0x159e54 */
extern char *g_voice_ion_storm;  /**< DOS 0x159e58 */
extern char *g_voice_black_hole;  /**< DOS 0x159e5c */
extern char *g_text_gas_supergiant_planet_within_its[];  /**< DOS 0x159e68 */
extern char *g_damage_voice_files[DAMAGE_VOICES];  /**< DOS 0x160600: by ship system, 0 for none */
extern short g_damage_chances[2][14];  /**< DOS 0x160638 */

/** Per-body ushort flag table (index = body id at +2); bit 0 = route encounter already visited. [inf] (DOS 0x210758) */
extern ushort *g_body_states;  /**< DOS 0x210758 */
/** The body states, signed in this module. */
#define g_body_flags ((short *)g_body_states)


extern short g_universe_phrase;         /**< DOS 0x21084c: the phrase the last description used */
extern signed char g_gen_orbit;          /**< DOS 0x21084e: next orbit slot while a system's planets are made */
extern signed char g_moon_budget;        /**< DOS 0x21084f: moons left to hand out in the system (10) */

/** 3000-byte text buffer for the system/body description text. [asm] (DOS 0x210698) */
extern char *g_universe_text_buf;  /**< DOS 0x210698 */

/** The number of planets of the system that is being generated. [asm] (DOS 0x210850) */
extern byte g_system_planet_count;  /**< DOS 0x210850 */

/** Shared buffer returned by the universe_*_class_str helpers ("star", "planet", "moon", "Outpost", spectral class). [asm] (DOS 0x210870) */
extern char g_universe_number_text[];  /**< DOS 0x210870 */

int universe_roll_rarity(void);

extern signed char g_planet_budget;   /**< DOS 0x1604f8: planet-class budget left while a system is made */

extern TriggerHandlerFunction g_body_encounters[ASTRO_KIND_SUBSPACE_VORTEX - ASTRO_KIND_ION_STORM + 1];   /**< DOS 0x16055c: what happens when the ship meets a body, by kind from ASTRO_KIND_ION_STORM on */

#if !defined(PLATFORM_DOS)
/** Gives the records of astro.db the computer's layout, in the same order, and frees the file. */
static AstroSector *universe_unpack(char *file, int size)
{
  AstroSector *sectors = (AstroSector *)mem_alloc(LAYOUT_SPACE(size), "ZIPLOAD", "..\\astro\\universe.cpp", __LINE__);
  const char *from = (const char *)RECORDS_COPY(sectors, file, AstroSector, SECTOR_COUNT);
  AstroSystem *system = (AstroSystem *)&sectors[SECTOR_COUNT];
  AstroBody *body;
  AstroStation *station;
  int counts[2];
  int i;

  for (i = 0; i < SECTOR_COUNT; i++) {
    from = (const char *)RECORDS_COPY(system, from, AstroSystem, sectors[i].system_count);
    system += sectors[i].system_count;
  }
  body = (AstroBody *)system;
  for (i = 0; i < SECTOR_COUNT; i++) {
    from = (const char *)RECORDS_COPY(body, from, AstroBody, sectors[i].body_count);
    body += sectors[i].body_count;
  }
  RECORDS_COPY(counts, from, int, 2);
  memcpy(body, counts, sizeof(counts));
  from += sizeof(counts);
  station = (AstroStation *)((char *)body + sizeof(counts));
  from = (const char *)layout_load(station, from, ASTRO_THING_FIELDS "i", counts[0]);          /* in open space */
  station += counts[0];
  from = (const char *)layout_load(station, from, ASTRO_THING_FIELDS "h b2", counts[1]);       /* in a system */
  station += counts[1];
  memcpy(station, from, file + size - from);
  resmgr_free(file);
  return sectors;
}
#endif

/** Load astro.db and turn it into the universe tables: 512 sectors (0x24 bytes), then every sector's systems
 *  (0x44) and open-space bodies (0x28), then two counted runs of stations (open-space ones, one per sector,
 *  and ones in systems, which flag their system), then the strings.  Each string offset becomes a pointer
 *  (-1 meaning none becomes 0).
 *  @note DOS VA 0x5b678 [asm]; astro_init calls it with &g_sectors. */
void universe_load(AstroSector **out)
{
  int i;
  int j;
  int size;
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
  AstroStation *strings;

  *out = (AstroSector *)resmgr_load("astro.db", &size);
#if !defined(PLATFORM_DOS)
  *out = universe_unpack((char *)*out, size);
#endif
  sectors = *out;
  sys = (AstroSystem *)&sectors[SECTOR_COUNT];
  sec = sectors;
  for (i = 0; i < SECTOR_COUNT; i++) {
    sec->systems = sys;
    sys += sec->system_count;
    sec++;
  }
  sec = sectors;
  body = (AstroBody *)sys;
  for (i = 0; i < SECTOR_COUNT; i++) {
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
    sys->flags |= SYSTEM_HAS_STATION;
    if (st2->kind == ASTRO_KIND_STARBASE)
      sys->flags |= SYSTEM_HAS_STARBASE;
    sys->station_planet = st2->at.in_system.planet;
    sys->station_kind = st2->kind;
    sys->station = st2;
    st2++;
  }
  strings = st2;
  sec = sectors;
  for (i = 0; i < SECTOR_COUNT; i++) {
    sys = sec->systems;
    for (j = 0; j < sec->system_count; j++) {
      sys->name += (intptr)strings;
      if (sys->given_name != (char *)-1)
        sys->given_name += (intptr)strings;
      else
        sys->given_name = 0;
      if (sys->story_planet_name != (char *)-1)
        sys->story_planet_name += (intptr)strings;
      else
        sys->story_planet_name = 0;
      if (sys->story_text != (char *)-1)
        sys->story_text += (intptr)strings;
      else
        sys->story_text = 0;
      sys++;
    }
    body = sec->bodies;
    for (j = 0; j < sec->body_count; j++) {
      body->name += (intptr)strings;
#if defined(FIX_1995_BUGS)                 /* the original reads whatever is beside the table for the kinds without an encounter */
      if (body->kind < ASTRO_KIND_ION_STORM || body->kind > ASTRO_KIND_SUBSPACE_VORTEX)
        body->encounter = 0;
      else
#endif
      body->encounter = (g_body_encounters - ASTRO_KIND_ION_STORM)[body->kind];
      body++;
    }
    if (sec->description != (char *)-1)
      sec->description += (intptr)strings;
    else
      sec->description = 0;
    sec++;
  }
  st = first;
  for (i = 0; i < space_stations; i++) {
    st->name += (intptr)strings;
    st++;
  }
  st2 = st;
  for (i = 0; i < system_stations; i++) {
    st2->name += (intptr)strings;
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
  srand(sys->seed);
  if (sys->bits.white_dwarf) {
    if (PERCENT_CHANCE(10))
      sys->planet_count = 1;
    else
      sys->planet_count = 0;
  } else if (PERCENT_CHANCE(90)) {
    sys->planet_count = diff_random(sys->bits.binary ? 5 : 9) + 1;
  } else {
    sys->planet_count = 0;
  }
  if (sys->planet_count == 0) {
    if (sys->bits.inhabited || sys->bits.has_station)
      sys->planet_count = 1;
  }
}

/** Per-body ushort flag table (index = body id at +2); bit 0 = route encounter already visited. [inf] (DOS 0x210758) */
/** Per-body ushort flag table (index = body id at +2); bit 0 = route encounter already visited. [inf] (DOS 0x210758) */
extern ushort *g_body_states;  /**< DOS 0x210758: (as astro.cpp) */

/** Make a system's planets the first time it is looked at: seeded by the system's seed (+8), the class
 *  budget is reset to 0x22, the count chosen (universe_nplanets), each planet made (universe_planet_init),
 *  one maybe given bit 1, and in a system flagged 0x10 the inhabited planets set (the one named by its
 *  story_planet_name "n?name" if it has one, else at random with at least one).  Body-state bits 5.. mark planets,
 *  and story_planet_name names its planet.  Three rolls at the start are made only to step the generator.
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

  srand(sys->seed);
  g_planet_budget = PLANET_BUDGET;
  roll3 = sector + diff_random(999);
  roll1 = diff_random(1);
  roll2 = diff_random(9) + 1;
  if (sys->planets == 0) {
    universe_nplanets(sys);
    if (sys->planet_count != 0) {
      universe_start_system(sys);
      made = (AstroPlanet *)util_alloc_zeroed_array(size_t(sys->planet_count * sizeof(AstroPlanet)), "..\\astro\\universe.cpp", 0x157);
      sys->planets = made;
      for (i = 0; i < sys->planet_count; ++i) {
        made->index = i;
        universe_planet_init(sys, made++);
      }
      if (PERCENT_CHANCE(30)) {
        if (sys->planet_count == 1)
          which = 0;
        else
          which = diff_random(sys->planet_count - 2);
        sys->planets[which].bits.before_belt = 1;
      }
      if (sys->bits.inhabited) {
        int n = 0;
        short state = g_body_flags[sys->id];
        p = sys->planets;
        state = (short)(state & BODY_EXPLORED) ? (short)1 : (short)0;
        if (sys->story_planet_name == 0) {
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
          int k = (signed char)sys->story_planet_name[0] - '0';
          n = 1;
          p = &sys->planets[k];
          universe_set_inhabited(p, 0, -1);
        }
      }
      p = sys->planets;
      for (i = 0; i < sys->planet_count; i++) {
        if (g_body_flags[sys->id] & (1 << (i + FIRST_MOON_KNOWN_BIT)))
          p->id |= MOON_KNOWN;
        p++;
      }
      if (sys->story_planet_name && ((bool)(g_body_states[sys->id] & BODY_STORY_TOLD) ? 1 : 0)) {
        int k = (signed char)sys->story_planet_name[0] - '0';
        if (k < 0 || k >= sys->planet_count)
          sttng_fatal_error(EXIT_INTERNAL_ERROR, "Internal Error\n", config_error_exit_code());
        sys->planets[k].name = util_strdup(sys->story_planet_name + 2);
      }
    }
    p = sys->planets;
    for (i = 0; i < sys->planet_count; i++)
      p->seed = rand();
  }
}

/** @brief Frees a system's generated planets, their moons and all their names.
 *  @note Mac TrekGame.ppc: 0x119d90.
 *  @note DOS VA 0x5be53, 224 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 95% identical). Constants that differ (DOS vs Mac, usually __LINE__ of the allocator/error call): 0x1fc vs 0x1ba, 0x201 vs 0x1bf.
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
        util_free(planet->moons);
      }
      mem_free(planet->name, "..\\astro\\universe.cpp", 0x1bf);
      planet++;
    }
    util_free(system->planets);
    system->planets = 0;
  }
}

/** Free a place's description lines (+0x18; planets, moons and stations alike) if it has them.
 *  @note DOS VA 0x5bf33 [asm]. */
void universe_free_text(void *place)
{
  AstroStation *p = (AstroStation *)place;

  if (p->text) {
    univrtns_free_lines(p->text);
    p->text = 0;
  }
}

/** @brief Returns 1 when the system's inhabited flag is clear and its value at +0x24 is below 60. [inf]
 *  @note DOS VA 0x5bf6d, 61 bytes. */
bool universe_system_uninhabited(AstroSystem *system)

{
  if (system->bits.white_dwarf) {
    return 0;
  }
  if (system->star_class >= STAR_M) {
    return 0;
  }
  return 1;
}

/** @brief Builds the description text of a nebula, anomaly or other deep-space object once. */
void universe_describe_phenomenon(AstroBody *body,short margin,short width,short lines)

{
  int kind;

  if (body->text == 0) {
    kind = body->kind;
    g_universe_phrase = lines;
    srand(body->seed);
    memset(g_universe_text_buf,0,UNIVERSE_TEXT_BYTES);
    strcpy(g_universe_text_buf,body->name);
    if (kind == 'C') {
      strcat(g_universe_text_buf,g_text_moon_name_prefix);
      if (PERCENT_CHANCE(85)) {
        strcat(g_universe_text_buf,"L ");
      }
      else {
        strcat(g_universe_text_buf,"I ");
      }
      strcat(g_universe_text_buf,g_text_moon_name_middle);
      strcat(g_universe_text_buf,g_text_moon_name_suffix);
    }
    else if (kind == 'D') {
      strcat(g_universe_text_buf,g_text_gravity_radiation_subspace);
      strcat(g_universe_text_buf,g_text_distortion_danger_avoid);
    }
    else if (kind == 'A') {
      strcat(g_universe_text_buf,g_text_reduced_sensor_range_hull_ero);
      strcat(g_universe_text_buf,g_text_danger_use_caution_possibl);
      strcat(g_universe_text_buf,g_text_damage_in_high_gradient_areas);
    }
    else if (kind == 'E') {
      strcat(g_universe_text_buf,g_text_subspace_distortion_danger);
      strcat(g_universe_text_buf,g_text_drive_with_care);
      strcat(g_universe_text_buf,g_text_stress_possible_coil_failure);
    }
    else if (kind == 'B') {
      strcat(g_universe_text_buf,g_text_extreme_radiation_subspace);
      strcat(g_universe_text_buf,g_text_nebula_danger_avoid);
    }
    strcat(g_universe_text_buf,g_text_known_zone_of_influence);
    univrtns_append_number(body->influence,g_universe_text_buf);
    if (body->influence == 1) {
      strcat(g_universe_text_buf,g_text_light_year);
    }
    else {
      strcat(g_universe_text_buf,g_text_light_years);
    }
    body->text = univrtns_wrap_text(g_universe_text_buf,margin,width);
  }
  return;
}

void universe_system_text(AstroSystem *system,int sector,short margin,short width,short lines)

{
  if (system->text == 0) {
    g_universe_phrase = lines;
    memset(g_universe_text_buf,0,UNIVERSE_TEXT_BYTES);
    srand(system->seed);
    strcpy(g_universe_text_buf,g_text_this_is_a_class);
    strcat(g_universe_text_buf,universe_star_class_str(system->star_class));
    if (system->bits.white_dwarf) {
      strcat(g_universe_text_buf,g_text_white_dwarf);
    }
    else {
      strcat(g_universe_text_buf,g_text_star);
    }
    strcat(g_universe_text_buf,g_text_with_an_absolute_magnitude_of);
    strcat(g_universe_text_buf,univrtns_format_fixed(system->magnitude));
    strcat(g_universe_text_buf,".  ");
    if (system->bits.binary) {
      short sister_class;
      short sister_magnitude;
      universe_binary_star(system,&sister_class,(ushort *)&sister_magnitude);
      strcat(g_universe_text_buf,g_text_it_belongs_to_a_binary_star_syst);
      strcat(g_universe_text_buf,universe_star_class_str(sister_class));
      strcat(g_universe_text_buf,g_text_sister_star);
      strcat(g_universe_text_buf,g_text_of_absolute_magnitude);
      strcat(g_universe_text_buf,univrtns_format_fixed(sister_magnitude));
      strcat(g_universe_text_buf,". ");
    }
    if ((((bool)(g_body_flags[system->id] & BODY_SCANNED) ? 1 : 0) == 0) && (((bool)(g_body_flags[system->id] & BODY_EXPLORED) ? 1 : 0) == 0)) {
      strcat(g_universe_text_buf,g_text_this_star_is_currently_unscanned);
    }
    else if (((bool)(g_body_flags[system->id] & BODY_EXPLORED) ? 1 : 0) != 0) {
      universe_gen_planets(system,sector);
      srand(system->seed);
      if (system->planet_count == 0) {
        strcat(g_universe_text_buf,g_text_it_possesses_no_planets);
      }
      else if (system->planet_count == 1) {
        strcat(g_universe_text_buf,g_text_it_possesses_1_planet);
      }
      else {
        strcat(g_universe_text_buf,g_text_it_possesses);
        univrtns_append_number((short)system->planet_count,g_universe_text_buf);
        strcat(g_universe_text_buf,g_text_planets);
      }
      if (system->planet_count != 0) {
        int inhabited = universe_count_inhabited(system);
        if (system->planet_count == 1) {
          if (inhabited == 0) {
            strcat(g_universe_text_buf,g_text_which_is_known_to_be_uninhabited);
          }
          else {
            strcat(g_universe_text_buf,g_text_which_is_known_to_be_inhabited);
          }
        }
        else {
          if (inhabited == 0) {
            if (system->planet_count != 2) {
              strcat(g_universe_text_buf,g_text_none);
            }
            else {
              strcat(g_universe_text_buf,g_text_neither);
            }
          }
          else if (inhabited == system->planet_count) {
            if (inhabited == 2) {
              strcat(g_universe_text_buf,g_text_both);
            }
            else {
              strcat(g_universe_text_buf,g_text_all);
            }
          }
          else {
            univrtns_append_number((short)inhabited,g_universe_text_buf);
            strcat(g_universe_text_buf," ");
          }
          if ((inhabited == 1) || (inhabited == 0)) {
            strcat(g_universe_text_buf,g_text_of_which_is_known_to_be_inhabite);
          }
          else {
            strcat(g_universe_text_buf,g_text_of_which_are_known_to_be_inhabit);
          }
        }
      }
      if (system->bits.has_station) {
        AstroStation *station = system->station;
        strcat(g_universe_text_buf,station->name);
        strcat(g_universe_text_buf,g_text_orbits_this_system);
      }
      if (universe_has_flagged_planet(system)) {
        strcat(g_universe_text_buf,g_text_this_star_system_has_an_asteroid);
      }
      universe_free_planets(system);
    }
    system->text = univrtns_wrap_text(g_universe_text_buf,margin,width);
  }
  return;
}

/** @brief Builds a system's description text once. */
void universe_describe_planet(AstroSector *sector,AstroSystem *system,AstroPlanet *body,int unused_b,short margin,short width,short lines)
{
  int number;

  if (body->text == 0) if (((bool)(g_body_flags[system->id] & BODY_EXPLORED)) ? 1 : 0) {
    if (system->story_text != 0 && *system->story_text != 'm' && (((bool)(g_body_flags[system->id] & BODY_STORY_TOLD)) ? 1 : 0)) {
      number = (signed char)*system->story_text - '0';
      if (number < 0 || number >= system->planet_count) {
        sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
      }
      if (number == body->index) {
        memset(g_universe_text_buf,0,UNIVERSE_TEXT_BYTES);
        strcpy(g_universe_text_buf,system->story_text + 2);
        body->text = univrtns_wrap_text(g_universe_text_buf,margin,width);
        return;
      }
    }
    g_universe_phrase = lines;
    srand(body->seed);
    memset(g_universe_text_buf,0,UNIVERSE_TEXT_BYTES);
    strcpy(g_universe_text_buf,g_text_gas_supergiant_planet_within_its[body->planet_class]);
    body->text = univrtns_wrap_text(g_universe_text_buf,margin,width);
  }
}

/** @brief Builds a moon's description text ("This is a class X moon") once. */
void universe_describe_moon(AstroMoon *moon,short margin,short width,short lines)

{
  if (moon->text == 0) {
    g_universe_phrase = lines;
    srand(moon->seed);
    memset(g_universe_text_buf,0,UNIVERSE_TEXT_BYTES);
    strcpy(g_universe_text_buf,g_text_moon_is_a_class);
    strcat(g_universe_text_buf,univrtns_class_letter(moon->planet_class));
    strcat(g_universe_text_buf,g_text_moon);
    moon->text = univrtns_wrap_text(g_universe_text_buf,margin,width);
  }
  return;
}

/** @brief Builds a station's description text once: its type and its state. */
void universe_describe_station(AstroStation *station,short margin,short width,short lines,AstroSystem *system)
{
  if (station->text == 0) {
    g_universe_phrase = lines;
    srand(station->seed);
    memset(g_universe_text_buf,0,UNIVERSE_TEXT_BYTES);
    if (system != 0 && system->story_text != 0 && *system->story_text == 'm' &&
        (((bool)(g_body_flags[system->id] & BODY_STORY_TOLD)) ? 1 : 0)) {
      strcpy(g_universe_text_buf,system->story_text + 2);
      station->text = (char **)univrtns_wrap_text(g_universe_text_buf,margin,width);
      return;
    }
    strcpy(g_universe_text_buf,g_text_this_is_a_federation);
    strcat(g_universe_text_buf,univrtns_station_type_text(station->kind));
    strcat(g_universe_text_buf,".  ");
    if (!(((bool)(*(g_body_flags + station->id) & BODY_STORY_TOLD)) ? 1 : 0)) {
      if (station->kind == ASTRO_KIND_STARBASE || station->kind == ASTRO_KIND_OUTPOST || station->kind == ASTRO_KIND_DEEP_SPACE_STATION) {
        strcat(g_universe_text_buf,g_text_status_fully_operational);
      }
      else {
        strcat(g_universe_text_buf,g_text_current_status_of_this_unit_is);
        ushort status = diff_random(4);
        switch (status) {
        case STATION_OPERATIONAL:
          strcat(g_universe_text_buf,g_text_fully_operational);
          break;
        case STATION_AWAITS_RESUPPLY:
          strcat(g_universe_text_buf,g_text_operational_awaiting_resupply);
          break;
        case STATION_PARTLY_OPERATIONAL:
          strcat(g_universe_text_buf,g_text_partially_operational);
          break;
        case STATION_NOT_OPERATIONAL:
          strcat(g_universe_text_buf,g_text_non_operational);
          break;
        case STATION_CONTACT_LOST:
          strcat(g_universe_text_buf,g_text_unknown_contact_lost);
          strcat(g_universe_text_buf,g_text_stardate_46254_5);
          break;
        default:
          break;
        }
      }
    }
    else if (station->kind == ASTRO_KIND_OUTPOST) {
      if (station->id == OUTPOST_LOST_TO_ALIENS) {
        strcat(g_universe_text_buf,g_text_outpost_destroyed_by_aliens);
      }
      else {
        strcat(g_universe_text_buf,g_text_outpost_destroyed_by_romulan_fle);
      }
    }
    else if (station->kind == ASTRO_KIND_COMM_RELAY) {
      strcat(g_universe_text_buf,g_text_relay_destroyed_by_romulan_fleet);
    }
    station->text = (char **)univrtns_wrap_text(g_universe_text_buf,margin,width);
  }
}

extern short tbl_binary_star_mag[];
void universe_binary_star(AstroSystem *system,short *sister_class,ushort *sister_magnitude)

{
  if (system->bits.binary) {
    srand(system->seed);
    if (PERCENT_CHANCE(65)) {
      *sister_class = diff_random(9) + STAR_CLASS_M;
    }
    else if (PERCENT_CHANCE(15)) {
      *sister_class = diff_random(9) + STAR_CLASS_K;
    }
    else if (PERCENT_CHANCE(8)) {
      *sister_class = diff_random(9) + STAR_CLASS_G;
    }
    else if (PERCENT_CHANCE(2)) {
      *sister_class = diff_random(9) + STAR_CLASS_F;
    }
    else {
      *sister_class = diff_random(0x1d);
    }
    *sister_magnitude = tbl_binary_star_mag[*sister_class];
  }
  return;
}

/** @brief Returns the moon's own name, or its catalogue name when it has none.
 *  @note DOS VA 0x5cd5a, 57 bytes. */
char *universe_moon_name(AstroMoon *moon)

{
  char *name;
  
  if (moon->given_name != 0) {
    name = moon->given_name;
  }
  else {
    name = moon->name;
  }
  return name;
}

/** @brief Returns the planet's own name, or its catalogue name when it has none.
 *  @note DOS VA 0x5cd93, 57 bytes. */
char *universe_planet_name(AstroPlanet *planet)

{
  char *name;
  
  if (planet->given_name != 0) {
    name = planet->given_name;
  }
  else {
    name = planet->name;
  }
  return name;
}

/** @brief Returns the system's own name, or its catalogue name when it has none.
 *  @note DOS VA 0x5cdcc, 57 bytes. */
char *universe_system_name(AstroSystem *system)

{
  char *name;
  
  if (system->given_name != 0) {
    name = system->given_name;
  }
  else {
    name = system->name;
  }
  return name;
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
    found = p->packed & 1;
    p++;
    i++;
  }
  return found != 0;
}

/** @brief Counts the inhabited planets of a system; the system at (88,45,41) counts as inhabited once it has been visited.
 *  @note Mac TrekGame.ppc: 0x11ad0c.
 *  @note DOS VA 0x5ce7a, 219 bytes. */
int universe_count_inhabited(AstroSystem *system)
{
  int count;
  AstroPlanet *planet;
  int i;

  if (system->planets == 0) {
    return 0;
  }
  count = 0;
  planet = system->planets;
  for (i = 0; i < system->planet_count; i++) {
    if ((bool)(planet->flags & PLANET_INHABITED)) {
      count++;
    }
    planet++;
  }
  if (count == 0) {
    int position = system->pos.x * 1000000 + system->pos.y * 1000 + system->pos.z;
    if (position == STORY_SYSTEM_POSITION && ((bool)(g_body_flags[system->id] & BODY_STORY_TOLD) ? 1 : 0)) {
      count = 1;
    }
  }
  return count;
}

extern char g_planet_numerals[][5];      /**< DOS 0x1604fc: "I" .. "X", a planet's number in its name */
extern char g_moon_letters[][2];         /**< DOS 0x160530: "a" .. "e", a moon's letter */

/** Make one planet of a system: picture seed, orbit slot and position, class (universe_planet_class), maybe a
 *  ring (never in a system with a station), its name (the system's name and a Roman numeral) and up to four
 *  moons drawn from the system's moon budget, each with an orbit, a picture seed, a name ("Ia", "II-b" style:
 *  a space unless the name ends in a numeral letter) and a class (universe_moon_class).
 *  @note DOS VA 0x5cf55 [asm]; universe_gen_planets calls it for each planet. */
void universe_planet_init(AstroSystem *sys, AstroPlanet *planet)
{
  planet->seed = diff_random(0xffff);
  planet->orbit = g_gen_orbit;
  universe_orbit_position(&planet->pos, sys->orbit_scale, planet->orbit);
  planet->planet_class = universe_planet_class(sys, planet);
  int ring = sys->bits.has_station ? 0 : PERCENT_CHANCE(40);
  if (ring)
    planet->bits.ringed = 1;
  g_gen_orbit++;
  char name[128];
  if (sys->given_name)
    strcpy(name, sys->given_name);
  else if (sys->name)
    strcpy(name, sys->name);
  else
    strcpy(name, "");
  strcat(name, " ");
  strcat(name, g_planet_numerals[planet->index]);
  planet->name = util_strdup(name);
  if (g_moon_budget <= 0 || PERCENT_CHANCE(40)) {
    planet->moon_count = 0;
    planet->moons = 0;
  } else {
    planet->moon_count = 1;
    if (PERCENT_CHANCE(36)) {
      planet->moon_count++;
      if (PERCENT_CHANCE(22)) {
        planet->moon_count++;
        if (PERCENT_CHANCE(13))
          planet->moon_count++;
      }
    }
    if (g_moon_budget < planet->moon_count)
      planet->moon_count = g_moon_budget;
    g_moon_budget -= planet->moon_count;
    planet->moons = (AstroMoon *)util_alloc_zeroed_array(size_t(planet->moon_count * sizeof(AstroMoon)), "..\\astro\\universe.cpp", 0x42d);
    for (int i = 0; i < planet->moon_count; i++) {
      AstroPoint pos = planet->pos;
      universe_moon_orbit(pos, (short)planet->index, sys->orbit_scale, i, &planet->moons[i].pos);
      planet->moons[i].seed = rand();
      strcpy(name, planet->name);
      char last = planet->name[strlen(planet->name) - 1];
      if (!(last == 'X' || last == 'V' || last == 'I'))
        strcat(name, " ");
      strcat(name, g_moon_letters[i]);
      planet->moons[i].name = util_strdup(name);
      planet->moons[i].planet_class = universe_moon_class(sys, planet->moons[i].pos, planet->planet_class);
    }
  }
  planet->bits.before_belt = 0;
}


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
    if (zone >= FIRST_TEMPERATE_ZONE && zone <= LAST_TEMPERATE_ZONE) {
      if (PERCENT_CHANCE(55)) {
        if (sys->star_class <= STAR_A + 5 || !sys->bits.inhabited) {
          return universe_class_budget(sys, planet, CLASS_C, CLASS_K);
        }
        else {
          return universe_class_budget(sys, planet, CLASS_M, CLASS_K);
        }
      }
      if (PERCENT_CHANCE(10)) {
        r = diff_random(2);
        if (r == 0) {
          return universe_class_budget(sys, planet, CLASS_C, CLASS_K);
        }
        else if (r == 1) {
          return universe_class_budget(sys, planet, CLASS_K, CLASS_I);
        }
        else {
          return universe_class_budget(sys, planet, CLASS_I, CLASS_I);
        }
      }
      if (PERCENT_CHANCE(7)) {
        if (sys->star_class <= STAR_A + 5 || !sys->bits.inhabited) {
          return universe_class_budget(sys, planet, CLASS_C, CLASS_K);
        }
        else {
          return universe_class_budget(sys, planet, CLASS_N, CLASS_K);
        }
      }
      r = diff_random(2);
      if (r == 0) {
        return universe_class_budget(sys, planet, CLASS_D, CLASS_K);
      }
      else if (r == 1) {
        return universe_class_budget(sys, planet, CLASS_E, CLASS_K);
      }
      else {
        return universe_class_budget(sys, planet, CLASS_F, CLASS_K);
      }
    }
    else if (zone < 1) {
      if (PERCENT_CHANCE(53)) {
        return universe_class_budget(sys, planet, CLASS_J, CLASS_I);
      }
      if (PERCENT_CHANCE(35)) {
        return universe_class_budget(sys, planet, CLASS_G, CLASS_J);
      }
      return universe_class_budget(sys, planet, CLASS_I, CLASS_I);
    }
    else {
      if (PERCENT_CHANCE(50)) {
        return universe_class_budget(sys, planet, CLASS_B, CLASS_L);
      }
      if (PERCENT_CHANCE(20)) {
        return universe_class_budget(sys, planet, CLASS_A, CLASS_L);
      }
      if (PERCENT_CHANCE(10)) {
        return universe_class_budget(sys, planet, CLASS_I, CLASS_I);
      }
      if (PERCENT_CHANCE(5)) {
        return universe_class_budget(sys, planet, CLASS_L, CLASS_I);
      }
      if (PERCENT_CHANCE(3)) {
        return universe_class_budget(sys, planet, CLASS_T, CLASS_B);
      }
      r = diff_random(2);
      if (r == 0) {
        return universe_class_budget(sys, planet, CLASS_H, CLASS_L);
      }
      else if (r == 2) {
        return universe_class_budget(sys, planet, CLASS_I, CLASS_I);
      }
      else {
        return universe_class_budget(sys, planet, CLASS_S, CLASS_A);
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
    sttng_fatal_error(EXIT_INTERNAL_ERROR, "Internal Error\n", config_error_exit_code());
  cost_a = universe_class_cost(class_a);
  cost_b = universe_class_cost(class_b);
  made = planet->index;
  left = sys->planet_count - made;
  half = g_planet_budget / 2;
  if (half < left)
    sttng_fatal_error(EXIT_INTERNAL_ERROR, "Internal Error\n", config_error_exit_code());
  if (made == 0) {
    g_planet_budget -= cost_a;
    return class_a;
  }
  if (left == 1)
    limit = g_planet_budget;
  else if (left == 2)
    limit = g_planet_budget >> 1;
  else
    limit = (g_planet_budget - COST_GIANT) / (left - 1);
  if (limit < 2)
    sttng_fatal_error(EXIT_INTERNAL_ERROR, "Internal Error\n", config_error_exit_code());
  if (cost_a <= limit) {
    g_planet_budget -= cost_a;
    return class_a;
  }
  if (cost_b <= limit) {
    g_planet_budget -= cost_b;
    return class_b;
  }
  g_planet_budget -= 2;
  return CLASS_I;
}

/** The budget a planet class costs while a system's planets are made: giant classes 14/15 cost 6, small
 *  classes 8..11 cost 2, the rest 4.
 *  @note DOS VA 0x5d8e4 [asm]. */
int universe_class_cost(int planet_class)
{
  int cost;

  if (planet_class == CLASS_S || planet_class == CLASS_T)
    cost = COST_GIANT;
  else if (planet_class == CLASS_A || planet_class == CLASS_B)
    cost = COST_NORMAL;
  else if (planet_class == CLASS_I || planet_class == CLASS_J || planet_class == CLASS_K || planet_class == CLASS_L)
    cost = COST_SMALL;
  else
    cost = COST_NORMAL;
  return cost;
}

/** @brief Starts the generation of a system's bodies: orbit 0, ten moons to give away, and the number of planets.
 *  @note Mac TrekGame.ppc: 0x11b7d4.
 *  @note DOS VA 0x5d956, 42 bytes. */
void universe_start_system(AstroSystem *system)

{
  g_gen_orbit = 0;
  g_moon_budget = MOONS_TO_GIVE;
  g_system_planet_count = system->planet_count;
  return;
}

/** A position as one seed: (z * 3600 + y * 60 + x) * 1024 / 498.  Seeds planet and moon zones.
 *  @note DOS VA 0x5d980 [asm]. */
long universe_combine_coords(AstroPoint pos)
{
  long v;

  v = pos.z * SECONDS_A_DEGREE;
  v += pos.y * SECONDS_A_MINUTE;
  v += pos.x;
  v <<= SEED_BITS;
  v /= SEED_DIVISOR;
  return v;
}

/** A rarity roll 0..3: 3 with about 1.6%, 2 with 78%, 1 with 3.4%, else 0.
 *  @note DOS VA 0x5d9ca [asm]. */
int universe_roll_rarity(void)
{
  if (PERCENT_CHANCE(80)) {
    if (PERCENT_CHANCE(2))
      return 3;
    return 2;
  }
  if (PERCENT_CHANCE(18))
    return 1;
  return 0;
}

/** @brief Rolls a random yes or no; the odds depend on the kind (0: 40%, 1: 60%, others 5% or 20%).
 *  @note DOS VA 0x5da4a, 210 bytes. */
char universe_random_chance(int kind, short rare)
{
  if (kind == 0) {
    char c;
    if (PERCENT_CHANCE(40)) c = 1; else c = 0;
    return c;
  }
  if (kind == 1) {
    char c;
    if (PERCENT_CHANCE(60)) c = 1; else c = 0;
    return c;
  }
  if (rare != (short)0) {
    char c;
    if (PERCENT_CHANCE(5)) c = 1; else c = 0;
    return c;
  } else {
    char c;
    if (PERCENT_CHANCE(20)) c = 1; else c = 0;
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
  out->z = (short)(v / SECONDS_A_DEGREE);
  v -= out->z * SECONDS_A_DEGREE;
  out->y = (short)(v / SECONDS_A_MINUTE);
  v -= out->y * SECONDS_A_MINUTE;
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

  if (planet == LAST_PLANET) {
    spacing = WIDEST_MOON_SPACING;
  } else {
    AstroPoint next;
    universe_orbit_position(&next, scale, planet + 1);
    unsigned long a = next.x + (next.z * SECONDS_A_DEGREE + next.y * SECONDS_A_MINUTE);
    unsigned long b = pos.x + (pos.z * SECONDS_A_DEGREE + pos.y * SECONDS_A_MINUTE);
    spacing = a - b;
    spacing -= spacing / 10;
    spacing >>= 2;
  }
  if (spacing > WIDEST_MOON_SPACING || spacing == 0)
    spacing = WIDEST_MOON_SPACING;
  unsigned long half = spacing >> 1;
  off = diff_random(half);
  off += half;
  unsigned long d = pos.x + (pos.z * SECONDS_A_DEGREE + pos.y * SECONDS_A_MINUTE);
  d += moon * spacing;
  d += off;
  out->z = (short)(d / SECONDS_A_DEGREE);
  d -= out->z * SECONDS_A_DEGREE;
  out->y = (short)(d / SECONDS_A_MINUTE);
  d -= out->y * SECONDS_A_MINUTE;
  out->x = (short)d;
}

/** Decide whether a planet is inhabited (sets its 0x10 bit; then a 5% chance for its first moon too).  With
 *  roll 0 it simply is; else the chance depends on its class (M and N always, T 50%, A and H 20%, C, E, F, G and K 10%,
 *  others 5%).  The random generator is reseeded afterwards from a roll taken first, so the result does not
 *  disturb the rest of the system.  Returns whether it was made inhabited (or the moon roll when it has moons).
 *  @note DOS VA 0x5dcce [asm]; universe_gen_planets calls it. */
int universe_set_inhabited(AstroPlanet *planet, int roll, int unused)
{
  int inhabited;
  int save;

  inhabited = 0;
  save = diff_random(0xffff);
  if (roll == 0) {
    planet->bits.inhabited = 1;
    inhabited = 1;
  }
  else {
    if (planet->planet_class == CLASS_M || planet->planet_class == CLASS_N) {
      inhabited = 1;
    }
    else if (planet->planet_class == CLASS_T) {
      inhabited = PERCENT_CHANCE(50);
    }
    else if (planet->planet_class == CLASS_A || planet->planet_class == CLASS_H) {
      inhabited = PERCENT_CHANCE(20);
    }
    else if (planet->planet_class == CLASS_C || planet->planet_class == CLASS_E || planet->planet_class == CLASS_F || planet->planet_class == CLASS_G || planet->planet_class == CLASS_K) {
      inhabited = PERCENT_CHANCE(10);
    }
    else {
      inhabited = PERCENT_CHANCE(5);
    }
    if (inhabited) {
      planet->bits.inhabited = 1;
      if (planet->moon_count != 0) {
        inhabited = PERCENT_CHANCE(5);
        if (inhabited) {
          planet->moons->moon_flags |= PLANET_INHABITED;
        }
      }
    }
  }
  srand(save);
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
  if (zone >= FIRST_TEMPERATE_ZONE && zone <= LAST_TEMPERATE_ZONE) {
    if (planet_class == CLASS_M || planet_class == CLASS_N || planet_class == CLASS_F || planet_class == CLASS_E || planet_class == CLASS_D ||
        planet_class == CLASS_C) {
      r = diff_random(1);
      if (r == 0)
        return CLASS_K;
      else
        return CLASS_I;
    }
    return CLASS_I;
  }
  if (zone < 1) {
    if (planet_class == CLASS_G) {
      if (PERCENT_CHANCE(53))
        return CLASS_J;
    }
    return CLASS_I;
  }
  if (planet_class == CLASS_S || planet_class == CLASS_T || planet_class == CLASS_A) {
    if (PERCENT_CHANCE(50))
      return CLASS_B;
  }
  if (planet_class == CLASS_B) {
    if (PERCENT_CHANCE(10))
      return CLASS_I;
    r = diff_random(1);
    if (r == 0)
      return CLASS_L;
    else
      return CLASS_H;
  }
  return CLASS_I;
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
  if (level >= SCAN_RATING) {
    first = g_sector_body_base[sector];
    count = g_sector_body_base[sector + 1] - g_sector_body_base[sector];
    state = &g_body_states[first];
    for (i = 0; i < count; i++)
      *state++ |= BODY_KNOWN;
  }
}

/** Mark a system's body state 0xc (visited/known) once the 0x23 threshold of damage_shield_rating(0) is reached.
 *  @note DOS VA 0x5e10b [asm]; astro calls it for the system the ship left. */
void universe_mark_system(int id)
{
  int level = damage_shield_rating(0);

  if (id != -1 && level >= SCAN_RATING)
    g_body_states[id] |= BODY_VISITED;
}

/** @brief The ship meets an ion storm: plays the warning (voice line fe0900bf).  Called through g_body_encounters.
 *  @note Mac TrekGame.ppc: 0x11cbf8.
 *  @note DOS VA 0x5e178, 33 bytes. */
void universe_encounter_ion_storm(TriggerHandler *storm)

{
  voice_play(g_voice_ion_storm,1);
  return;
}

/** @brief The ship meets a quasaroid: plays the warning (voice line fe0900bd).  Called through g_body_encounters.
 *  @note Mac TrekGame.ppc: 0x11cc28.
 *  @note DOS VA 0x5e199, 33 bytes. */
void universe_encounter_quasaroid(TriggerHandler *quasaroid)

{
  voice_play(g_voice_quasaroid,1);
  return;
}

/** @brief The ship meets a black hole: plays the warning and damages the ship when it was not known before. */
void universe_encounter_black_hole(TriggerHandler *hazard)

{
  
  voice_play(g_voice_black_hole,1);
  if ((!(universe_hazard_is_known(hazard))) && (!!(universe_hazard_has_effect(hazard)))) {
    universe_hazard_damage(ASTRO_KIND_BLACK_HOLE);
  }
  return;
}

/** @brief The ship meets a subspace vortex: plays the warning and damages the ship when it was not known before. */
void universe_encounter_subspace_vortex(TriggerHandler *hazard)

{
  
  voice_play(g_voice_subspace_vortex,1);
  if ((!(universe_hazard_is_known(hazard))) && (!!(universe_hazard_has_effect(hazard)))) {
    universe_hazard_damage(ASTRO_KIND_SUBSPACE_VORTEX);
  }
  return;
}

/** @brief Damages ship systems at random with the hazard's odds per system, and plays the voice line of each damaged one.
 *  @note DOS VA 0x5e254, 295 bytes. */
void universe_hazard_damage(uint hazard_kind)
{
  int system;
  int after;
  int kind;
  char text[512];
  bool unused;

  text[0] = 0;
  switch (hazard_kind) {
    case ASTRO_KIND_BLACK_HOLE:
      kind = 0;
      break;
    case ASTRO_KIND_SUBSPACE_VORTEX:
      kind = 1;
      break;
    default:
      break;
  }
  unused = 1;
  for (system = 1; system < DAMAGE_VOICES; system++) {
    int chance = g_damage_chances[kind][system];
    if (diff_random(99) < chance) {
      int before = damage_get_system_average(0,system);
      damage_modify_system(0,system,DAMAGE_ADD);
      after = damage_get_system_average(0,system);
      if (g_damage_voice_files[system] != 0) {
        voice_play(g_damage_voice_files[system],1);
      }
    }
  }
}

/** @brief Whether the body does something to the ship (+0x24 of the course to it).
 *  @note DOS VA 0x5e55c, 31 bytes. */
byte universe_hazard_has_effect(TriggerHandler *hazard)

{
  return hazard->has_effect;
}

/** @brief Whether the body was known when the course to it was set (+0x23): the ship is careful then, and is not damaged.
 *  @note DOS VA 0x5e57c, 31 bytes. */
byte universe_hazard_is_known(TriggerHandler *hazard)

{
  return hazard->is_known;
}

extern short g_next_sector_allegiance;                 /**< DOS 0x21086c: next entry of g_sector_allegiance, used for sector -1 */
extern unsigned short g_sector_allegiance[];     /**< DOS 0x16068c: the Allegiance of each sector */

/** The Allegiance of a sector; for sector -1 the next entry of the table in turn.
 *  @note DOS VA 0x5e59c [asm]; the bridge calls it. */
short universe_sector_allegiance(short sector)
{
  short allegiance;

  if (sector == -1) {
    allegiance = g_sector_allegiance[g_next_sector_allegiance];
    if (g_next_sector_allegiance + 1 >= SECTOR_COUNT)
      g_next_sector_allegiance = 0;
    else
      g_next_sector_allegiance++;
  } else {
    allegiance = g_sector_allegiance[sector];
  }
  return allegiance;
}

/** The sector index of a galaxy position (cells of 20 units).
 *  @note DOS VA 0x5e609 [asm]. */
int universe_sector_of(AstroPoint position)
{
  int index;
  int cx;
  int cy;
  int cz;

  cx = position.x / 0x14;
  cy = position.y / 0x14;
  cz = position.z / SECTOR_UNITS;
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
  if (index < 0 || index >= SECTOR_COUNT)
    sttng_fatal_error(EXIT_INTERNAL_ERROR, "Internal Error\n", config_error_exit_code());
  return index;
}

/** The low five bits of a byte.
 *  @note DOS VA 0x5e6ce [asm]. */
unsigned short universe_low_five_bits(unsigned char value)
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
  v <<= SEED_BITS;
  v /= SEED_DIVISOR;
  return v;
}

/** A planet's zone relative to its star: the planet's position seed scaled down by an amount growing with the
 *  star's heat (star class 0..69, hotter is lower).  universe_planet_class treats 1..3 as temperate.
 *  @note DOS VA 0x5e73d [asm]. */
short universe_star_value(short star_class, unsigned long seed)
{
  unsigned long zone;

  if (star_class <= STAR_O + 5)
    zone = seed >> 12;
  else if (star_class <= STAR_B + 5)
    zone = seed / 0xa00;
  else if (star_class <= STAR_A + 5)
    zone = seed / 0x600;
  else if (star_class <= STAR_F + 5)
    zone = seed / 0x300;
  else if (star_class <= STAR_G + 5)
    zone = seed >> 9;
  else if (star_class <= STAR_K + 5)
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

  v = deg * SECONDS_A_DEGREE;
  v += min * SECONDS_A_MINUTE;
  v += sec;
  return v;
}

/** Split a value into degrees, minutes and seconds (the inverse of universe_dms_value).
 *  @note DOS VA 0x5e838 [asm]. */
void universe_value_dms(unsigned long v, unsigned short *deg, unsigned short *min, unsigned short *sec)
{
  unsigned long r;

  *deg = v / SECONDS_A_DEGREE;
  r = v - *deg * SECONDS_A_DEGREE;
  *min = r / SECONDS_A_MINUTE;
  r -= *min * SECONDS_A_MINUTE;
  *sec = r;
}

/** @brief Returns the text for a type of space station.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
char *univrtns_station_type_text(unsigned char type)

{
  if (type == ' ') {
    strcpy(g_universe_number_text,"star");
  }
  else if (type == '!') {
    strcpy(g_universe_number_text,"planet");
  }
  else if (type == '\"') {
    strcpy(g_universe_number_text,"moon");
  }
  else if (type == '@') {
    strcpy(g_universe_number_text,"Antimatter Cloud");
  }
  else if (type == 'A') {
    strcpy(g_universe_number_text,"Ion Storm");
  }
  else if (type == 'B') {
    strcpy(g_universe_number_text,"Quasaroid");
  }
  else if (type == 'C') {
    strcpy(g_universe_number_text,"Rogue Planet");
  }
  else if (type == 'D') {
    strcpy(g_universe_number_text,"Blackhole");
  }
  else if (type == 'E') {
    strcpy(g_universe_number_text,"Subspace Vortex");
  }
  else if (type == 'F') {
    strcpy(g_universe_number_text,"unknown hazard");
  }
  else if (type == ASTRO_KIND_DEEP_SPACE_STATION) {
    strcpy(g_universe_number_text,"Deepspace Station");
  }
  else if (type == ASTRO_KIND_COMM_RELAY) {
    strcpy(g_universe_number_text,"subspace communications relay");
  }
  else if (type == ASTRO_KIND_BUOY) {
    strcpy(g_universe_number_text,"navigational & scanning buoy");
  }
  else if (type == ASTRO_KIND_STARBASE) {
    strcpy(g_universe_number_text,"Starbase");
  }
  else if (type == ASTRO_KIND_OUTPOST) {
    strcpy(g_universe_number_text,"Outpost");
  }
  return g_universe_number_text;
}

char *universe_star_class_str(int star_class)

{
  short letter;
  short digit;

  letter = (short)star_class / STAR_SUBCLASSES;
  if (letter == STAR_O / STAR_SUBCLASSES) {
    strcpy(g_universe_number_text,"O");
  }
  else if (letter == STAR_B / STAR_SUBCLASSES) {
    strcpy(g_universe_number_text,"B");
  }
  else if (letter == STAR_A / STAR_SUBCLASSES) {
    strcpy(g_universe_number_text,"A");
  }
  else if (letter == STAR_F / STAR_SUBCLASSES) {
    strcpy(g_universe_number_text,"F");
  }
  else if (letter == STAR_G / STAR_SUBCLASSES) {
    strcpy(g_universe_number_text,"G");
  }
  else if (letter == STAR_K / STAR_SUBCLASSES) {
    strcpy(g_universe_number_text,"K");
  }
  else {
    strcpy(g_universe_number_text,"M");
  }
  digit = star_class - letter * STAR_SUBCLASSES;
  univrtns_append_number(digit,g_universe_number_text);
  strcat(g_universe_number_text,"");
  return g_universe_number_text;
}

/* ---- the globals that this module owns ---- */
/** The magnitude of the smaller star of a pair in tenths, by its class. (DOS 0x160574) */
short tbl_binary_star_mag[70] = {
    -70, -67, -64, -61, -58, -55, -53, -50, -47, -44, -40, -33, -27, -20, -13, -10, 0, 3, 7, 10, 11, 14, 17, 20, 21, 22, 23, 25, 27, 29, 30, 31, 32,
    33, 35, 37, 39, 40, 41, 43, 44, 46, 48, 50, 52, 53, 54, 55, 57, 59, 60, 62, 65, 67, 70, 74, 77, 80, 84, 87, 90, 96, 100, 106, 110, 117, 120, 140,
    160, 180};
char *g_text_moon_name_prefix = "";
char *g_text_moon_name_middle = "";
char *g_text_moon_name_suffix = "";
char *g_text_gravity_radiation_subspace = ": Gravity, Radiation, & Subspace ";
char *g_text_distortion_danger_avoid = "Distortion danger -- avoid!  ";
char *g_text_reduced_sensor_range_hull_ero = ": Reduced sensor range, Hull Erosion ";
char *g_text_danger_use_caution_possibl = "danger -- use caution -- possible systems ";
char *g_text_damage_in_high_gradient_areas = "damage in high-gradient areas.  ";
char *g_text_subspace_distortion_danger = ": Subspace Distortion danger -- use warp ";
char *g_text_drive_with_care = "drive with care -- strong warp drive ";
char *g_text_stress_possible_coil_failure = "stress, possible coil failure.  ";
char *g_text_extreme_radiation_subspace = ": Extreme Radiation & Subspace ";
char *g_text_nebula_danger_avoid = "Distortion danger -- avoid !  ";
char *g_text_known_zone_of_influence = "Known zone of influence: ";
char *g_text_light_year = " light-year";
char *g_text_light_years = " light-years";
char *g_text_this_is_a_class = "This is a class ";
char *g_text_white_dwarf = " white dwarf ";
char *g_text_star = " star ";
char *g_text_with_an_absolute_magnitude_of = "with an absolute magnitude of ";
char *g_text_it_belongs_to_a_binary_star_syst = "It belongs to a binary star system, with a class ";
char *g_text_sister_star = " sister star ";
char *g_text_of_absolute_magnitude = "of absolute magnitude ";
char *g_text_this_star_is_currently_unscanned = "This star is currently unscanned.  ";
char *g_text_it_possesses_no_planets = "It possesses no planets.  ";
char *g_text_it_possesses_1_planet = "It possesses 1 planet, ";
char *g_text_planets = " planets, ";
char *g_text_which_is_known_to_be_uninhabited = "which is known to be uninhabited.  ";
char *g_text_which_is_known_to_be_inhabited = "which is known to be inhabited.  ";
char *g_text_none = "none ";
char *g_text_both = "both ";
char *g_text_all = "all ";
char *g_text_of_which_is_known_to_be_inhabite = "of which is known to be inhabited.  ";
char *g_text_of_which_are_known_to_be_inhabit = "of which are known to be inhabited.  ";
char *g_text_orbits_this_system = " orbits this system.  ";
char *g_text_this_star_system_has_an_asteroid = "This star system has an asteroid belt.  ";
char *g_text_moon_is_a_class = "This is a class ";
char *g_text_moon = " moon.  ";
char *g_text_this_is_a_federation = "This is a Federation ";
char *g_text_status_fully_operational = "Current status of this unit is: Fully Operational.  ";
char *g_text_current_status_of_this_unit_is = "Current status of this unit is: ";
char *g_text_fully_operational = "Fully Operational.  ";
char *g_text_operational_awaiting_resupply = "Operational -- Awaiting Resupply.  ";
char *g_text_partially_operational = "Partially Operational.  ";
char *g_text_non_operational = "Non-operational.  ";
char *g_text_unknown_contact_lost = "Unknown -- contact lost.  ";
char *g_text_stardate_46254_5 = "stardate 46254.5.  ";
char *g_text_it_possesses = "It possesses ";
char *g_text_neither = "neither ";
char *g_text_relay_destroyed_by_romulan_fleet = "Relay destroyed by Romulan fleet.";
char *g_text_outpost_destroyed_by_romulan_fle = "Outpost destroyed by Romulan fleet.";
char *g_text_outpost_destroyed_by_aliens = "Federation Outpost destroyed by alien invasion force.";
char *g_voice_quasaroid = "fe0900bd.vac";
char *g_voice_subspace_vortex = "fe0900be.vac";
char *g_voice_ion_storm = "fe0900bf.vac";
char *g_voice_black_hole = "fe0900c0.vac";
char *g_text_gas_supergiant_planet_within_its[16] = {"Gas supergiant planet within its star's cold zone. Thick atmosphere of hydrogen and hydrogen compounds. High core temperature. No known lifeforms.",
    "Gas giant planet within its star's cold zone. Thick atmosphere of hydrogen and hydrogen compounds. No known lifeforms.",
    "Within its star's habitable zone. Dense carbon dioxide atmosphere. Very hot surface, water only found in vapor form. No known lifeforms.",
    "Within its star's habitable zone. Newly formed, surface still molten. Atmosphere contains many hydrogen compounds, plus reactive gases and rock vapors. No known lifeforms.",
    "Within its star's habitable zone. Newly formed, surface thin. Atmosphere contains many hydrogen compounds. No known lifeforms.",
    "Within its star's habitable zone. Young world, surface still crystallizing. Atmosphere contains small amounts of toxic gases. No known lifeforms.",
    "Within its star's hot zone. Surface very hot. Atmosphere contains heavy gases and metal vapors. No known lifeforms.",
    "Small planet within its star's cold zone. Newly formed, surface still molten. Atmosphere contains many hydrogen compounds, plus reactive gases and rock vapors. No known lifeforms.",
    "Very small planet. Low gravity, surface heavily cratered. No appreciable atmosphere. No known lifeforms.",
    "Within its star's hot zone. Surface very hot. Atmosphere tenuous, with few chemically active gases. No known lifeforms.",
    "Small planet within its star's habitable zone. Tenuous atmosphere. Some water present on the surface. No known lifeforms.",
    "Small planet within its star's cold zone. Atmosphere permanently frozen. No known lifeforms.",
    "Within its star's habitable zone. Liquid surface water. Atmosphere contains significant amounts of oxygen. No known lifeforms.",
    "Within its star's habitable zone. Liquid water covers 98% of surface. Atmosphere contains significant amounts of oxygen. No known lifeforms.",
    "Gas ultragiant within its star's cold zone. High core temperature causes it to radiate visible light. Thick atmosphere of hydrogen and hydrogen compounds. No known lifeforms.",
    "Gas supergiant within its star's cold zone. High core temperature. Some liquid water is present on surface. Thick atmosphere of hydrogen and hydrogen compounds. No known lifeforms."};
signed char g_planet_budget = 34;
char g_planet_numerals[10][5] = {"I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X"};
char g_moon_letters[5][2] = {"a", "b", "c", "d", "e"};
unsigned short g_orbit_distances[17] = {4, 7, 10, 16, 28, 52, 100, 196, 388, 772, 1540, 3076, 6148, 12292, 24548};
TriggerHandlerFunction g_body_encounters[ASTRO_KIND_SUBSPACE_VORTEX - ASTRO_KIND_ION_STORM + 1] = {(TriggerHandlerFunction)universe_encounter_ion_storm,
    (TriggerHandlerFunction)universe_encounter_quasaroid, 0, (TriggerHandlerFunction)universe_encounter_black_hole,
    (TriggerHandlerFunction)universe_encounter_subspace_vortex};
char *g_damage_voice_files[DAMAGE_VOICES] = {0, 0, "fe040227.vac", "fe060200.vac", "fe040222.vac", "fe060205.vac", 0, "fe040229.vac",
    "fe04022a.vac", "fe04022b.vac", "fe04022c.vac", "fe04022d.vac", 0, "fe060203.vac"};
short g_damage_chances[2][14] = {{-1, 20, 20, 5, 10, 10, 0, 10, 20, 5, 10, 0, 60, -1}, {40, 40, 50, 95, 20, 0, 0, 0, 0, 10}};
/** Whose space each sector is (Allegiance: 0 Federation, 1 Romulan, 2 Neutral Zone, 3 Z'Tarnis Nebula, 4 nobody's), as on the bridge, where a
 *  change of it gives the announcement and the crew's remark.  The same numbers as AstroSector::allegiance in astro.db [data].
 *  The index is x + y * 8 + z * 64 (universe_sector_index): a block for each z, a line for each y, x across. */
unsigned short g_sector_allegiance[SECTOR_COUNT] = {
    /* z = 0 */
    3, 3, 3, 3, 4, 4, 4, 4,   /* y = 0 */
    3, 3, 3, 3, 3, 4, 4, 4,   /* y = 1 */
    0, 0, 0, 3, 3, 3, 3, 3,   /* y = 2 */
    0, 0, 0, 0, 0, 3, 3, 3,   /* y = 3 */
    0, 0, 0, 0, 2, 2, 1, 1,   /* y = 4 */
    0, 0, 0, 2, 2, 1, 1, 1,   /* y = 5 */
    0, 0, 2, 2, 1, 1, 1, 1,   /* y = 6 */
    0, 0, 2, 1, 1, 1, 1, 1,   /* y = 7 */
    /* z = 1 */
    3, 3, 3, 3, 4, 4, 4, 4,   /* y = 0 */
    3, 3, 3, 3, 3, 4, 4, 4,   /* y = 1 */
    0, 3, 3, 3, 3, 3, 3, 3,   /* y = 2 */
    0, 0, 0, 0, 0, 3, 3, 3,   /* y = 3 */
    0, 0, 0, 0, 4, 4, 3, 3,   /* y = 4 */
    0, 0, 2, 2, 2, 4, 4, 1,   /* y = 5 */
    0, 0, 2, 2, 1, 1, 1, 1,   /* y = 6 */
    0, 0, 2, 1, 1, 1, 1, 1,   /* y = 7 */
    /* z = 2 */
    3, 3, 3, 3, 4, 4, 4, 4,   /* y = 0 */
    0, 3, 3, 3, 3, 4, 4, 4,   /* y = 1 */
    0, 0, 3, 3, 3, 3, 3, 3,   /* y = 2 */
    0, 0, 0, 0, 0, 3, 3, 3,   /* y = 3 */
    0, 0, 0, 0, 0, 0, 3, 3,   /* y = 4 */
    0, 0, 0, 2, 2, 2, 1, 1,   /* y = 5 */
    0, 0, 2, 1, 1, 1, 1, 1,   /* y = 6 */
    0, 0, 2, 1, 1, 1, 1, 1,   /* y = 7 */
    /* z = 3 */
    3, 3, 3, 3, 4, 4, 4, 4,   /* y = 0 */
    3, 3, 3, 3, 4, 3, 3, 3,   /* y = 1 */
    3, 3, 3, 3, 3, 3, 3, 3,   /* y = 2 */
    0, 0, 0, 0, 0, 0, 0, 3,   /* y = 3 */
    0, 0, 0, 0, 0, 0, 2, 3,   /* y = 4 */
    0, 0, 0, 2, 2, 2, 2, 1,   /* y = 5 */
    0, 0, 2, 2, 1, 1, 1, 1,   /* y = 6 */
    0, 0, 2, 1, 1, 1, 1, 1,   /* y = 7 */
    /* z = 4 */
    3, 3, 3, 3, 3, 4, 3, 3,   /* y = 0 */
    3, 3, 3, 3, 3, 3, 3, 3,   /* y = 1 */
    3, 3, 3, 3, 3, 3, 3, 3,   /* y = 2 */
    0, 0, 0, 0, 0, 0, 0, 3,   /* y = 3 */
    0, 0, 0, 0, 0, 0, 0, 3,   /* y = 4 */
    0, 0, 0, 2, 2, 2, 2, 1,   /* y = 5 */
    0, 0, 2, 2, 1, 1, 1, 1,   /* y = 6 */
    0, 0, 2, 1, 1, 1, 1, 1,   /* y = 7 */
    /* z = 5 */
    3, 3, 3, 3, 4, 4, 4, 4,   /* y = 0 */
    3, 3, 3, 3, 3, 3, 3, 3,   /* y = 1 */
    0, 4, 4, 3, 0, 0, 3, 3,   /* y = 2 */
    0, 0, 0, 0, 0, 0, 3, 3,   /* y = 3 */
    0, 0, 2, 2, 2, 2, 2, 3,   /* y = 4 */
    0, 0, 2, 1, 1, 1, 1, 1,   /* y = 5 */
    0, 0, 2, 1, 1, 1, 1, 1,   /* y = 6 */
    0, 0, 2, 1, 1, 1, 1, 1,   /* y = 7 */
    /* z = 6 */
    0, 0, 4, 4, 4, 4, 4, 4,   /* y = 0 */
    0, 0, 3, 3, 4, 4, 4, 4,   /* y = 1 */
    0, 4, 4, 3, 3, 3, 3, 3,   /* y = 2 */
    0, 0, 0, 0, 3, 3, 3, 3,   /* y = 3 */
    0, 0, 2, 2, 2, 2, 1, 1,   /* y = 4 */
    0, 2, 1, 1, 1, 1, 1, 1,   /* y = 5 */
    0, 2, 1, 1, 1, 1, 1, 1,   /* y = 6 */
    0, 2, 1, 1, 1, 1, 1, 1,   /* y = 7 */
    /* z = 7 */
    4, 4, 4, 4, 4, 4, 4, 4,   /* y = 0 */
    4, 4, 4, 4, 4, 4, 4, 4,   /* y = 1 */
    4, 4, 4, 3, 3, 3, 3, 3,   /* y = 2 */
    4, 4, 3, 3, 3, 3, 3, 3,   /* y = 3 */
    4, 4, 1, 1, 1, 1, 1, 1,   /* y = 4 */
    4, 4, 1, 1, 1, 1, 1, 1,   /* y = 5 */
    4, 4, 1, 1, 1, 1, 1, 1,   /* y = 6 */
    4, 4, 1, 1, 1, 1, 1, 1    /* y = 7 */
};
short g_universe_phrase;
signed char g_gen_orbit;
signed char g_moon_budget;
byte g_system_planet_count;
short g_next_sector_allegiance;
char g_universe_number_text[104];
