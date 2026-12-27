/** @file planets_test.cpp
 *  @brief The planets and moons that are made for every star, the descriptions of all places, and the travel times. */
#include "../platform/sdl/sdl_platform.h"
#include "test_platform.h"
#include "planets_test.h"
#include "draw_text.h"
#include "screen.h"
#include "astro.h"
#include "astro_codes.h"
#include "universe.h"
#include "univrtns.h"
#include "warp.h"

extern ushort *g_body_states;
extern char *g_universe_text_buf;

namespace {
enum { PLACES = 5000, WIDTH = 200 };
const ushort MARKS[] = {0, BODY_KNOWN | BODY_SCANNED, BODY_KNOWN | BODY_VISITED, BODY_KNOWN | BODY_VISITED | BODY_STORY_TOLD};

void digest_text(Digest &digest, void *place) {
    digest.text(((AstroThing *)place)->text ? g_universe_text_buf : 0);
    universe_free_text(place);
}

void digest_planets(Digest &digest, const AstroSystem &system) {
    digest.number(system.planet_count);
    for (int i = 0; i < system.planet_count; i++) {
        const AstroPlanet &planet = system.planets[i];
        digest.text(planet.name);
        digest.fields(&planet.seed, "i4");
        digest.number(planet.planet_class);
        digest.number(planet.bits.before_belt);
        digest.number(planet.bits.ringed);
        digest.number(planet.bits.inhabited);
        digest.number(planet.moon_count);
        for (int j = 0; j < planet.moon_count; j++) {
            const AstroMoon &moon = planet.moons[j];
            digest.text(moon.name);
            digest.fields(&moon.seed, "i4");
            digest.number(moon.planet_class);
            digest.number(moon.moon_flags & PLANET_INHABITED ? 1 : 0);
        }
    }
}

void describe(Digest &digest, AstroSector &sector, int number) {
    for (int i = 0; i < sector.system_count; i++) {
        AstroSystem &system = sector.systems[i];
        universe_system_text(&system, number, 0, WIDTH, 0);
        digest_text(digest, &system);
        universe_gen_planets(&system, number);
        for (int j = 0; j < system.planet_count; j++) {
            AstroPlanet &planet = system.planets[j];
            universe_describe_planet(&sector, &system, &planet, 0, 0, WIDTH, 0);
            digest_text(digest, &planet);
            for (int k = 0; k < planet.moon_count; k++) {
                universe_describe_moon(&planet.moons[k], 0, WIDTH, 0);
                digest_text(digest, &planet.moons[k]);
            }
        }
        universe_free_planets(&system);
        if (system.station) {
            universe_describe_station(system.station, 0, WIDTH, 0, &system);
            digest_text(digest, system.station);
        }
    }
    for (int i = 0; i < sector.body_count; i++) {
        universe_describe_phenomenon(&sector.bodies[i], 0, WIDTH, 0);
        digest_text(digest, &sector.bodies[i]);
    }
    for (int i = 0; i < sector.station_count; i++) {
        universe_describe_station(&sector.stations[i], 0, WIDTH, 0, 0);
        digest_text(digest, &sector.stations[i]);
    }
}

void travel_times(void) {
    Digest digest;
    WarpFuelState state;
    for (int speed = 0; speed <= MAX_WARP; speed += speed < FULL_IMPULSE ? 1 : speed == FULL_IMPULSE ? WARP(1) - FULL_IMPULSE : 10)
        for (double distance = 1; distance < 2e10; distance *= 1.7) {
            long parts[6];
            astro_estimate_travel_time(&state, speed, distance, &parts[0], &parts[1], &parts[2], &parts[3], &parts[4], &parts[5]);
            for (long part : parts) digest.number(part);
        }
    report("travel_times", digest);
}
}  // namespace

void planets_test(void) {
    static ushort states[PLACES];
    static char text[UNIVERSE_TEXT_BYTES];
    AstroSector *sectors;
    ushort *old_states = g_body_states;
    char *old_text = g_universe_text_buf;
    Digest planets, descriptions;

    screen_select_font(0);
    g_body_states = states;
    g_universe_text_buf = text;
    universe_load(&sectors);
    for (ushort marks : MARKS) {
        for (ushort &state : states) state = marks;
        for (int i = 0; i < SECTOR_COUNT; i++) {
            for (int j = 0; j < sectors[i].system_count; j++) {
                universe_gen_planets(&sectors[i].systems[j], i);
                digest_planets(planets, sectors[i].systems[j]);
                universe_free_planets(&sectors[i].systems[j]);
            }
            describe(descriptions, sectors[i], i);
        }
    }
    report("planets", planets);
    report("place_descriptions", descriptions);
    g_body_states = old_states;
    g_universe_text_buf = old_text;
    travel_times();
}
