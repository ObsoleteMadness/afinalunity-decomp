/** @file flight_test.cpp
 *  @brief The angles and rotations of the 3D library, and ships that steer by hand, by pilot and towards each other. */
#include "../platform/sdl/sdl_platform.h"
#include "test_platform.h"
#include "flight_test.h"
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
#include "flight.h"
#include "flight_controls.h"
#include "lib3d_api.h"
#include "math3d.h"
#include "texture.h"
#include "weapons.h"

int crt_rand(void);                 /* the generator that the game uses */
void crt_srand(unsigned seed);
extern SHIPUNIT *g_player_systems;
extern EngEnv *g_engineering_env;
extern SpcEnv *g_space_env;
extern int g_frame_ticks;
extern char g_sound_enabled;

extern float g_frame_seconds;

namespace {
enum { VECTORS = 3000, PICTURES = 6000, SEED = 11 };

/** The bits of a number: every version must round alike. */
void exact(Digest &digest, float value) {
    int bits;
    if (value == 0) value = 0;   /* no negative zero */
    memcpy(&bits, &value, sizeof bits);
    digest.number(bits);
}
void exact(Digest &digest, const Vec3f &v) { exact(digest, v.x); exact(digest, v.y); exact(digest, v.z); }
float part(int range) { return (crt_rand() - 0x4000) / 16384.0f * range; }
Vec3f place(int range) {
    Vec3f v;
    v.x = part(range);
    v.y = part(range);
    v.z = part(range);
    return v;
}

void maths(void) {
    Digest digest;
    crt_srand(SEED);
    for (int angle = -8; angle < FULL_TURN + 8; angle++) {
        float s, c;
        sin_cos(&s, &c, angle);
        exact(digest, s);
        exact(digest, c);
    }
    for (int i = 0; i < VECTORS; i++) {
        Vec3f a = place(20000), b = place(20000), out;
        float m[12], n[12], product[12];
        Angles angles;
        const int yaw = crt_rand(), pitch = crt_rand(), roll = crt_rand();
        digest.number(angle_atan2(a.x, a.y));
        exact(digest, vec_distance(&a, &b));
        exact(digest, vec_length(&a));
        vec_from_angles(&out, a.x, yaw, pitch);
        exact(digest, out);
        euler_to_matrix(yaw, pitch, roll, m);
        vec_mul_matrix(&out, &a, m);
        exact(digest, out);
        euler_to_matrix_zxy(yaw, pitch, roll, n);
        vec_mul_matrix(&out, &a, n);
        exact(digest, out);
        mat_mul(product, m, n);
        vec_mul_matrix(&out, &b, product);
        exact(digest, out);
        weapons_matrix_to_angles((unsigned *)&angles.yaw, (unsigned *)&angles.pitch, (unsigned *)&angles.roll, m);
        digest.number(angles.yaw);
        digest.number(angles.pitch);
        digest.number(angles.roll);
        texture_angles_to_point(&angles, a, b);
        digest.number(angles.yaw);
        digest.number(angles.pitch);
    }
    report("flight_maths", digest);
}

void start(CombatShip &ship, int ship_class, int slot, float radius, float speed) {
    memset(&ship, 0, sizeof ship);
    ship.ship_class = ship_class;
    ship.slot = slot;
    ship.radius = radius;
    ship.model = &ship.placed_model;
    ship.motion.max_speed = speed;
    ship.motion.default_speed = speed;
    ship.motion.position = place(4000);
    ship.motion.last_update_tick = g_game_clock;
    ship.systems = gl_ship_create(&ship);
}

void look(Digest &digest, CombatShip &ship) {
    exact(digest, ship.motion.position);
    exact(digest, ship.motion.velocity);
    exact(digest, ship.motion.speed);
    exact(digest, ship.motion.desired_speed);
    exact(digest, ship.motion.max_speed);
    digest.number(ship.motion.angles.yaw);
    digest.number(ship.motion.angles.pitch);
    digest.number(ship.motion.angles.roll);
    exact(digest, ship.motion.steering.throttle);
}

void fly(void) {
    static CombatShip ours, theirs;
    Digest digest;

    crt_srand(SEED);
    gl_reset_all_damage();
    start(ours, SHIP_ENTERPRISE, 0, 2400, 997);
    start(theirs, SHIP_ROMULAN, 1, 390, 910);
    ours.target = &theirs;
    theirs.target = &ours;
    for (int i = 0; i < PICTURES; i++) {
        ShipSteering &wheel = ours.motion.steering;
        TurnRates &turn = theirs.motion.steering.axis;
        g_game_clock += 5 + i % 9 * 6;
        if (i % 50 == 0) {
            wheel.axis.yaw = part(100);
            wheel.axis.pitch = part(100);
            wheel.axis.roll = part(100);
            wheel.throttle = i % 400 == 0 ? 100 : part(100);
            wheel.decay_mode = i % 150 == 0 ? THROTTLE_DECAY_SLOW : 0;
        }
        if (i % 700 == 0) {
            for (int unit = 0; unit < 35; unit++) ours.systems->units[unit].power = crt_rand() % (ours.systems->units[unit].max_power + 1);
            for (int unit = 0; unit < 20; unit++) theirs.systems->units[unit].power = crt_rand() % (theirs.systems->units[unit].max_power + 1);
            flight_update_max_speed(&ours);
            flight_update_max_speed(&theirs);
            theirs.motion.desired_speed = part(1000);
        }
        texture_update_ship_motion(&ours, 0);
        texture_turn_towards(&theirs, &ours.motion.position, &turn);
        flight_smooth_controls(theirs.steering_samples, &turn.yaw, &turn.pitch, &turn.roll, &theirs.motion.steering.throttle);
        texture_update_ship_motion(&theirs, 1);
        look(digest, ours);
        look(digest, theirs);
        digest.number(texture_ship_side_of_point(&ours, &theirs.motion.position));
        digest.number(texture_ship_side_of_point(&theirs, &ours.motion.position));
        digest.number(texture_hit_chance(&ours));
        digest.number(texture_hit_chance(&theirs));
        digest.number(flight_ships_too_close(&ours, &theirs));
        digest.number(ours.systems->units[ENT_MAIN_IMPULSE].drain_rate);
        digest.number(theirs.systems->units[SHIP_IMPULSE].drain_rate);
        if (vec_distance(&ours.motion.position, &theirs.motion.position) > 15000) theirs.motion.position = ours.motion.position;
    }
    ours.systems->ship = 0;
    report("flight_ships", digest);
}
}  // namespace

void flight_test(void) {
    g_sound_enabled = 0;
    maths();
    fly();
}
