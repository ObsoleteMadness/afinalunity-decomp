/** @file battle_test.cpp
 *  @brief Sets up every battle of the game, with its ships, places, strengths and cloaks. */
#include "../platform/sdl/sdl_platform.h"
#include "test_platform.h"
#include "battle_test.h"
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

extern char g_sound_enabled;
extern int g_viewscr_trigger_arg;
extern ListNode *g_geoload_sprites;

namespace {
/** The bits of a number: every version must round alike. */
void exact(Digest &digest, float value) {
    int bits;
    if (value == 0) value = 0;   /* no negative zero */
    memcpy(&bits, &value, sizeof bits);
    digest.number(bits);
}
void exact(Digest &digest, const Vec3f &v) { exact(digest, v.x); exact(digest, v.y); exact(digest, v.z); }

void look(Digest &digest, const CombatShip &ship) {
    const int values[] = {ship.ship_class, ship.slot, (int)ship.flags, ship.strength, ship.max_strength, ship.cloak_level, ship.alert_level,
                          ship.motion.angles.yaw, ship.object ? (int)ship.object->id : -1, ship.target ? ship.target->slot : -1,
                          ship.countdown_tick ? ship.countdown_tick - g_game_clock : 0, ship.tactics != 0};
    for (int value : values) digest.number(value);
    exact(digest, ship.radius);
    exact(digest, ship.dimensions);
    exact(digest, ship.motion.position);
    exact(digest, ship.motion.default_speed);
    for (const MajorOrd *script : ship.scripts) digest.number(script != 0);
    if (ship.slot == 0) return;
    for (unsigned i = 0; i < ship.systems->unit_count; i++) {
        const EngineeringUnit &unit = ship.systems->units[i];
        for (int value : {unit.power, unit.power_setting, unit.max_power, unit.requested_power}) digest.number(value);
    }
}

/** Not all of them are battles that can begin.  The story does not go on here: what the marker for the arrival does is left out. */
bool prepare(const WorldScreen &screen) {
    bool found = false;
    for (int i = 0; i < screen.count; i++) {
        Object *object = object_find(screen.objects[i]);
        if (!object) continue;
        if (SDL_strcasecmp(object->name, "enter") == 0) object->entries[ENT_USE] = 0;
        if ((object->flags.packed & OBJ_ACTIVE) && SDL_strcasecmp(object->name, "enterprise") == 0) found = true;
    }
    return found;
}

void set_up(const char *name, int difficulty) {
    Digest digest;
    std::vector<int> screens;
    ListNode *list = screen_load_world_tables(WORLD_COMBAT);
    for (ListNode *node = list; node != 0; node = node->next) {
        const WorldScreen *screen = (WorldScreen *)node->data;
        if (prepare(*screen)) screens.push_back(screen->screen);
    }
    lists_free(list, (ListRelease)mem_free);
    std::sort(screens.begin(), screens.end());
    g_difficulty = difficulty;
    for (int screen : screens) {
        g_viewscr_trigger_arg = screen;
        space_combat_open();
        digest.number(screen);
        digest.number(g_combat_state->ship_count);
        digest.number(g_combat_state->exit_marker ? (int)g_combat_state->exit_marker->id : -1);
        digest.number(g_combat_state->warp_marker ? (int)g_combat_state->warp_marker->id : -1);
        digest.number(g_combat_state->enter_marker ? (int)g_combat_state->enter_marker->id : -1);
        for (int i = 0; i < (int)g_combat_state->ship_count; i++) look(digest, *g_combat_state->ships[i]);
        space_combat_close();
    }
    report(name, digest);
}
}  // namespace

void battle_test(void) {
    g_sound_enabled = 0;
    set_up("battle_easy", DIFFICULTY_EASY);
    set_up("battle_normal", DIFFICULTY_NORMAL);
    set_up("battle_hard", DIFFICULTY_HARD);
}
