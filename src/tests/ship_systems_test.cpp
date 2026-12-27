/** @file ship_systems_test.cpp
 *  @brief Lets the engineering systems of the Enterprise and of an enemy work and be hit, always with the same clock and random numbers. */
#include "../platform/sdl/sdl_platform.h"
#include "test_platform.h"
#include "ship_systems_test.h"
#include "minmax.h"
#include "codes.h"
#include "geoload.h"
#include "clock.h"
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
#include "ai.h"
#include "audio.h"
#include "camera.h"
#include "crt.h"
#include "damage.h"
#include "diff.h"
#include "fx.h"
#include "scanner.h"
#include "shiploop.h"
#include "trace.h"
#include "units.h"
#include "util.h"
#include "string_casts.h"
#include "cues.h"
#include "space_env.h"
#include "engineering_env.h"
#include "gl.h"

int crt_rand(void);                 /* the generator that the game uses */
void crt_srand(unsigned seed);
extern SHIPUNIT *g_player_systems;
extern EngEnv *g_engineering_env;
extern SpcEnv *g_space_env;
extern int g_frame_ticks;
extern char g_sound_enabled;

namespace {
enum { PICTURES = 4000, SEED = 5, SHIELDS_OF_ENTERPRISE = 8, SHIELDS_OF_OTHERS = 6 };

void look(Digest &digest, SHIPUNIT *systems, CombatShip &ship) {
    for (unsigned i = 0; i < systems->unit_count; i++) {
        const EngineeringUnit &unit = systems->units[i];
        const int values[] = {unit.power, unit.power_setting, unit.max_power, unit.requested_power, unit.power_limit,
                              unit.damage, unit.damage_shown, unit.stability, unit.weight};
        for (int value : values) digest.number(value);
    }
    const ShipPower &power = systems->power;
    const ShipReport &report = systems->report;
    const int values[] = {power.reserve, power.torpedoes, power.used, power.surplus, power.reactors[0].delta, power.reactors[1].delta,
                          power.reactors[0].override_level, power.reactors[1].override_level, report.damage, report.damage_capacity,
                          report.power, report.maximum_power, ship.strength, (int)ship.flags, ship.explode_tick, crt_rand()};
    for (int value : values) digest.number(value);
}

void fight(const char *name, int ship_class, bool delegated) {
    static CombatShip ship;
    Digest digest;

    memset(&ship, 0, sizeof ship);
    ship.ship_class = ship_class;
    ship.slot = 1;
    ship.flags = SHIP_BLOWN_UP;    /* so that nothing is loaded for its explosion */
    ship.exploding = 1;
    if (ship_class == SHIP_ENTERPRISE) gl_reset_all_damage();
    SHIPUNIT *systems = gl_ship_create(&ship);
    systems->build_zone_lists();
    g_engineering_env->delegate_on = delegated;
    systems->units[14].drain_rate = 20;
    const int shields = ship_class == SHIP_ENTERPRISE ? SHIELDS_OF_ENTERPRISE : SHIELDS_OF_OTHERS;
    crt_srand(SEED);
    for (int i = 0; i < PICTURES; i++) {
        g_frame_ticks = 3 + i % 7 * 8;
        g_game_clock += g_frame_ticks;
        systems->update_power();
        if (i % 40 == 39) systems->apply_beam_hit(i / 40 % shields, i * 37 % 900);
        if (i % 170 == 169) systems->apply_torpedo_hit(i / 170 % shields, 0);
        if (i % 25 == 24) digest.number(systems->fire_phaser_banks(i % 100 / 100.0f, i * 3, i % 50 == 49));
        if (i % 1000 == 999)
            for (unsigned unit = 0; unit < systems->unit_count; unit++) systems->units[unit].damage = 0;
        if (i % 10 == 0) look(digest, systems, ship);
        if (i % 100 == 0) {
            digest.number(ship_total_power_percent(systems));
            digest.number(systems->strongest_shield());
            digest.number(systems->weakest_shield());
            if (ship_class == SHIP_ENTERPRISE) {
                digest.number(ship_sensors_percent(systems));
                digest.number(damage_propulsion_rating(systems));
                digest.number(damage_sensor_rating(systems));
                digest.number(damage_best_computer_core(systems));
            }
        }
    }
    systems->ship = 0;
    report(name, digest);
}
}  // namespace

void ship_systems_test(void) {
    g_sound_enabled = 0;
    g_space_env->delegate_on = 0;
    g_ui_mode = SCREEN_TACTICAL;
    fight("systems_captain", SHIP_ENTERPRISE, false);
    fight("systems_crew", SHIP_ENTERPRISE, true);
    fight("systems_enemy", SHIP_ROMULAN, true);
}
