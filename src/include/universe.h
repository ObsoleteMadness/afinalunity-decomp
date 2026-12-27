/** @file universe.h
 *  @brief Functions of astro/universe.cpp. */
#ifndef TREK_UNIVERSE_H
#define TREK_UNIVERSE_H
#include "types.h"
#include "vesa_vbe.h"

struct AstroBody;
struct AstroMoon;
struct AstroPlanet;
struct AstroPoint;
struct AstroSector;
struct AstroStation;
struct AstroSystem;
struct TriggerHandler;

void universe_binary_star(AstroSystem *system,short *sister_class,ushort *sister_magnitude);
int universe_class_budget(AstroSystem *sys, AstroPlanet *planet, int class_a, int class_b);
int universe_class_cost(int planet_class);
long universe_combine_coords(AstroPoint pos);
int universe_count_inhabited(AstroSystem *system);
void universe_describe_moon(AstroMoon *moon,short margin,short width,short lines);
void universe_describe_phenomenon(AstroBody *body,short margin,short width,short lines);
void universe_describe_planet(AstroSector *sector,AstroSystem *system,AstroPlanet *body,int unused_b,short margin,short width,short lines);
void universe_describe_station(AstroStation *station,short margin,short width,short lines,AstroSystem *system);
void universe_free_planets(AstroSystem *system);
void universe_free_text(void *place);
void universe_gen_planets(AstroSystem *sys, int sector);
bool universe_has_flagged_planet(AstroSystem *sys);
void universe_hazard_damage(uint hazard_kind);
void universe_encounter_black_hole(TriggerHandler *hazard);
byte universe_hazard_has_effect(TriggerHandler *hazard);
byte universe_hazard_is_known(TriggerHandler *hazard);
void universe_encounter_subspace_vortex(TriggerHandler *hazard);
void universe_load(AstroSector **out);
void universe_mark_sector(int sector);
void universe_mark_system(int id);
int universe_moon_class(AstroSystem *sys, AstroPoint pos, int planet_class);
char *universe_moon_name(AstroMoon *moon);
void universe_moon_orbit(AstroPoint pos, short planet, short scale, short moon, AstroPoint *out);
void universe_nplanets(AstroSystem *sys);
void universe_orbit_position(AstroPoint *out, short scale, short orbit);
int universe_planet_class(AstroSystem *sys, AstroPlanet *planet);
void universe_planet_init(AstroSystem *sys, AstroPlanet *planet);
char *universe_planet_name(AstroPlanet *planet);
void universe_encounter_ion_storm(TriggerHandler *storm);
void universe_encounter_quasaroid(TriggerHandler *quasaroid);
int universe_sector_index(int x, int y, int z);
short universe_sector_allegiance(short sector);
int universe_sector_of(struct AstroPoint position);
int universe_set_inhabited(AstroPlanet *planet, int roll, int unused);
char *universe_star_class_str(int star_class);
short universe_star_value(short star_class, unsigned long seed);
void universe_start_system(AstroSystem *system);
char *universe_system_name(AstroSystem *system);
void universe_system_text(AstroSystem *system,int sector,short margin,short width,short lines);
bool universe_system_uninhabited(AstroSystem *system);
void universe_unpack_sector(int packed,uint *low,uint *middle,uint *high);
char *univrtns_station_type_text(unsigned char type);

#endif
