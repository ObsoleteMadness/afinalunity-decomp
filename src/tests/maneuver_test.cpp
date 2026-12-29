/** @file maneuver_test.cpp
 *  @brief Runs the tactics of every ship for a while, and every maneuver of the Enterprise. */
#include "../platform/sdl/sdl_platform.h"
#include "test_platform.h"
#include "maneuver_test.h"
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

extern char g_sound_enabled;
extern int g_viewscr_trigger_arg;
extern ListNode *g_geoload_sprites;

extern char g_tactic_unlocked;
extern char g_tactic_locked;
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

const int STEPS = 4000, CLOCK_STEP = 40, CLOCK_START = 1000;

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

/** What stands for the flight, which has a test of its own. */
void fly(CombatShip &ship, CombatShip &target, int step) {
    Vec3f &place = ship.motion.position;
    if (ship.has_waypoint) {
        toward(place.x, ship.waypoint.x);
        toward(place.y, ship.waypoint.y);
        toward(place.z, ship.waypoint.z);
    } else {
        place.x += ship.motion.desired_speed;
    }
    target.motion.position.x += 37;
    target.motion.angles.yaw = step * 13 & 0x3fff;
    target.motion.desired_speed = (float)(step % 900);
    if (step % 97 == 0) ship.flags ^= SHIP_ATTACKED;
    if (step % 50 == 0) ship.cloak_level = ship.cloak_step = 0;
    if (step % 211 == 0) target.cloak_level ^= CLOAK_FULL;
}

void look(Digest &digest, const CombatShip &ship) {
    const SCRIPT &script = *ship.tactics;
    unsigned waiting = 0, returns = 0;
    for (ListNode *node = script.queues[script.queue]; node; node = node->next) waiting = waiting * 31 + (int)((char *)node->data - script.image);
    for (ListNode *node = script.returns; node; node = node->next) returns = returns * 31 + (int)((char *)node->data - script.image);
    for (int value : {(int)(script.current - script.image), script.running != 0 ? 1 : 0, (int)waiting, (int)returns, (int)ship.has_waypoint, ship.cloak_step, (int)ship.autopilot})
        digest.number(value);
    exact(digest, ship.motion.desired_speed);
    exact(digest, ship.motion.steering.axis.yaw);
    exact(digest, ship.motion.steering.axis.pitch);
    exact(digest, ship.motion.steering.axis.roll);
    exact(digest, ship.waypoint);
}

void run(Digest &digest, int screen, const char *name) {
    const bool is_player = SDL_strcasecmp(name, "enterprs.bin") == 0;
    std::vector<TacticMenu *> maneuvers;
    g_viewscr_trigger_arg = screen;
    g_game_clock = CLOCK_START;
    g_tactic_unlocked = g_tactic_locked = 0;
    space_combat_open();
    CombatShip &player = *g_combat_state->player, &other = *g_combat_state->ships[1];
    CombatShip &ship = is_player ? player : other, &target = is_player ? other : player;
    player.target = &other;
    if (!is_player) {
        if (ship.tactics) tactics_detach(&ship);
        char file[16];
        strcpy(file, name);
        tactics_attach(&ship, file);
    }
    ship.flags &= ~(SHIP_HAS_PHASERS | SHIP_HAS_TORPEDOES);
    ship.flags |= SHIP_HAS_CLOAK;
    target.flags = (target.flags | SHIP_HAS_CLOAK) & ~SHIP_FRIENDLY;
    if (is_player) ship.flags |= SHIP_BLOWN_UP;          /* it cannot leave */
    target.cloak_level = 0;
    for (int step = 1; step <= STEPS * (is_player ? 3 : 1); step++) {
        g_game_clock = CLOCK_START + step * CLOCK_STEP;
        crt_srand(step);
        fly(ship, target, step);
        if (is_player && step == 2) {
            std::vector<MenuHeading *> rows;
            for (ListNode *node = g_menu_list; node; node = node->next) rows.push_back((MenuHeading *)node->data);
            for (MenuHeading *row : rows) menu_heading_open(row);
            for (ListNode *node = g_menu_list; node; node = node->next) {
                MenuHeading *row = (MenuHeading *)node->data;
                digest.number(row->kind == MENU_ROW_HEADING);
                digest.text(row->item->label);
                if (row->kind == MENU_ROW_BUTTON) maneuvers.push_back(row->item);
            }
        }
        if (is_player && step % 400 == 0) {
            ship.tactics->reset_script();
            ship.tactics->do_user_branch((int *)maneuvers[step / 400 % maneuvers.size()]);
        }
        if (is_player && step == 7000) ship.tactics->delegate_control();
        ship.tactics->run_script();
        look(digest, ship);
    }
    for (unsigned i = 0; i < ship.systems->unit_count; i++) {
        digest.number(ship.systems->units[i].power_setting);
        digest.number(ship.systems->units[i].damage);
    }
    space_combat_close();
}
}  // namespace

void maneuver_test(void) {
    static const char *const SCRIPTS[] = {
        "enterprs.bin", "brodnack.bin", "bx.bin", "chodak.bin", "ferengi.bin", "garidian.bin", "klingon.bin", "klingon2.bin",
        "nowarp.bin", "pentara.bin", "pentara2.bin", "probe.bin", "romulan.bin", "romulan2.bin", "shuttle.bin", "tybak.bin"};
    g_sound_enabled = 0;
    g_difficulty = DIFFICULTY_NORMAL;
    const int screen = choose_screen();
    for (const char *script : SCRIPTS) {
        Digest digest;
        digest.number(screen);
        run(digest, screen, script);
        report((std::string("maneuver_") + std::string(script).substr(0, strlen(script) - 4)).c_str(), digest);
    }
}
