/** @file captain_test.cpp
 *  @brief Lets the ships' captains decide what to do in a battle that goes well and badly. */
#include "../platform/sdl/sdl_platform.h"
#include "test_platform.h"
#include "captain_test.h"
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
#include "screen.h"
#include "object_codes.h"
#include "object.h"
#include "space.h"
#include "tactics.h"
#include "menu.h"
#include "anim.h"

extern char g_sound_enabled;
extern int g_viewscr_trigger_arg;
extern ListNode *g_geoload_sprites;

extern char g_tactic_unlocked;
extern char g_tactic_locked;
extern char g_fight_state_held;
extern int g_torpedo_spread;
extern ListNode *g_menu_list;

namespace {
/** The bits of a number: every version must round alike. */
void exact(Digest &digest, float value) {
    int bits;
    if (value == 0) value = 0;   /* no negative zero */
    memcpy(&bits, &value, sizeof bits);
    digest.number(bits);
}
void exact(Digest &digest, const Vec3f &v) { exact(digest, v.x); exact(digest, v.y); exact(digest, v.z); }

const int STEPS = 6000, CLOCK_STEP = 47, CLOCK_START = 1000;

/** A battle with two ships besides the Enterprise. */
int choose_screen() {
    std::vector<int> screens;
    ListNode *list = screen_load_world_tables(WORLD_COMBAT);
    for (ListNode *node = list; node != 0; node = node->next) {
        const WorldScreen *screen = (WorldScreen *)node->data;
        bool found = false;
        for (int i = 0; i < screen->count; i++) {
            Object *object = object_find(screen->objects[i]);
            if (!object) continue;
            if (SDL_strcasecmp(object->name, "enter") == 0) object->entries[ENT_USE] = 0;
            if ((object->flags.packed & OBJ_ACTIVE) && SDL_strcasecmp(object->name, "enterprise") == 0) found = true;
        }
        if (found) screens.push_back(screen->screen);
    }
    lists_free(list, (ListRelease)mem_free);
    std::sort(screens.begin(), screens.end());
    for (int screen : screens) {
        g_viewscr_trigger_arg = screen;
        space_combat_open();
        const int ships = g_combat_state->ship_count;
        space_combat_close();
        if (ships > 2) return screen;
    }
    return -1;
}

void toward(float &place, float goal) { place += (goal - place) * 0.25f; }

/** What stands for the flight and the fight, which have tests of their own. */
void change(CombatShip &ship, int index, int step) {
    Vec3f &place = ship.motion.position;
    if (ship.has_waypoint && step % 1500 < 1100) {
        toward(place.x, ship.waypoint.x);
        toward(place.y, ship.waypoint.y);
        toward(place.z, ship.waypoint.z);
    } else {
        place.x += ship.motion.desired_speed * (float)(index + 1);
        place.z -= (float)(index * 11);
    }
    ship.motion.angles.yaw = (step * 3 + index * 0x1000) & 0x3fff;
    ship.motion.angles.pitch = (step / 40 * index) & 0x3fff;
    if (step % 60 == 0) ship.strength = util_random_below(100);
    if (step % 700 == 0) {
        ship.flags &= ~(SHIP_DISABLED | SHIP_FRIENDLY);
        ship.explode_tick = 0;
        if (util_random_below(3) == 0) ship.flags |= SHIP_DISABLED;
        if (index != 0 && util_random_below(4) == 0) ship.flags |= SHIP_FRIENDLY;
        if (util_random_below(4) == 0) ship.explode_tick = g_game_clock + SECONDS(12);
        if (index != 0) ship.cloak_level = util_random_below(4) == 0 ? CLOAK_FULL : 0;
    }
    if (step % 50 == 0) ship.cloak_step = 0;
    if (step % 1900 == 0) ship.destroyed = index != 0 && util_random_below(2) == 0;
}

void look(Digest &digest, const CombatShip &ship) {
    for (int value : {ship.target ? ship.target->slot : -1, (int)ship.has_waypoint, ship.advice_tick, ship.assessment_tick, ship.tactics_resume_tick,
                      ship.tactics_tick, ship.tactics ? (int)(ship.tactics->current - ship.tactics->image) : -1})
        digest.number(value);
    exact(digest, ship.motion.desired_speed);
    exact(digest, ship.motion.steering.axis.yaw);
    exact(digest, ship.motion.steering.axis.pitch);
    exact(digest, ship.motion.steering.axis.roll);
    exact(digest, ship.waypoint);
}

void run(int screen, const char *name, int difficulty) {
    Digest digest;
    g_difficulty = difficulty;
    g_viewscr_trigger_arg = screen;
    g_game_clock = CLOCK_START;
    g_tactic_unlocked = g_tactic_locked = 0;
    g_fight_on = 0;
    g_fight_state_held = 0;
    g_torpedo_spread = 0;
    space_combat_open();
    crt_srand(difficulty + 5);
    CombatShip &player = *g_combat_state->player;
    player.systems->units[ENT_PORT_WARP].power = 0;      /* she cannot leave */
    for (int i = 0; i < (int)g_combat_state->ship_count; i++) {
        CombatShip &ship = *g_combat_state->ships[i];
        ship.flags &= ~(SHIP_HAS_PHASERS | SHIP_HAS_TORPEDOES);
        ship.flags |= SHIP_HAS_CLOAK | SHIP_ATTACKING;
        ship.cloak_level = 0;
    }
    for (int step = 1; step <= STEPS; step++) {
        g_game_clock = CLOCK_START + step * CLOCK_STEP;
        for (int i = 0; i < (int)g_combat_state->ship_count; i++) {
            CombatShip &ship = *g_combat_state->ships[i];
            change(ship, i, step);
            if (step % 333 == 0) {
                if (step % 666 == 0) ship.target = 0;
                anim_select_target(&ship);
            }
            ai_update_combat_tactics(&ship);
            look(digest, ship);
        }
        digest.number(g_fight_on);
        digest.number(g_torpedo_spread);
        digest.number(g_combat_state->target ? g_combat_state->target->slot : -1);
    }
    space_combat_close();
    report(name, digest);
}
}  // namespace

void captain_test(void) {
    g_sound_enabled = 0;
    const int screen = choose_screen();
    run(screen, "captains_easy", DIFFICULTY_EASY);
    run(screen, "captains_normal", DIFFICULTY_NORMAL);
    run(screen, "captains_hard", DIFFICULTY_HARD);
}
