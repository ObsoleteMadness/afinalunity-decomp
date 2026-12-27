/** @file walk_test.cpp
 *  @brief Plans walks in every room, round people who stand in the way, and lets a member of the crew walk some of them. */
#include "../platform/sdl/sdl_platform.h"
#include "test_platform.h"
#include "walk_test.h"
#include "classes.h"
#include "globals.h"
#include "lists.h"
#include "screen.h"
#include "object.h"
#include "sprite.h"
#include "sprite_table.h"
#include "regions.h"
#include "resmgr.h"
#include "awaycurs.h"

extern int g_game_clock;
extern SpriteTable g_sprite_table;
extern Sprite *g_sprite_head;

namespace {
enum { FIRST_WORLD = 2, LAST_WORLD = 7, PATHS = 40, WALK_EVERY = 8, LONGEST_PATH = 64, STANDING = 2, TICKS = 10, LONGEST_WALK = 1000 };

unsigned random_state;
int random_below(int limit) {
    random_state = random_state * 1103515245u + 12345u;
    return (int)((random_state >> 16) % (unsigned)limit);
}

Object *crew_member(int id) {
    Object *object = object_find(id);
    if (object->sprite == 0) object->sprite = new ("walk_test", 0) Sprite(g_sprite_table.file_name(object->spriteId, 0), 0);
    object->sprite->object = object;
    object->sprite->step_script();
    return object;
}

void put(Object *object, int x, int y) {
    int scale;
    object->sprite->free_path();
    object->region = -1;
    if (awaycurs_depth_scale_at(REGION_NEAREST, x, y, (dword *)&object->region, &scale)) object->sprite->set_scale(scale);
    object->x = (short)x;
    object->y = (short)y;
    object->sprite->place_at(x, y, 0);
}

void walk(Object *walker, int x, int y, Digest *digest) {
    Point16 to;
    to.x = (short)x;
    to.y = (short)y;
    digest->number(walker->walk_to(&to, 0));
    for (int i = 0; i < LONGEST_WALK && walker->sprite->has_path(); i++) {
        for (Sprite *sprite = g_sprite_head; sprite != 0; sprite = sprite->next_sprite) sprite->flags &= ~WIN_REDRAW;
        g_game_clock += TICKS;
        g_sprite_table.update_all(1);
        digest->number(walker->x);
        digest->number(walker->y);
        digest->number(walker->sprite->get_scale());
        digest->number(walker->sprite->get_width());
        digest->number(walker->sprite->get_animation());
        digest->number(walker->sprite->get_layer());
    }
    digest->number(walker->sprite->has_path());         /* who is too small to be seen never arrives */
    digest->number(walker->sprite->region);
}
}  // namespace

void walk_test(void) {
    Object *walker = crew_member(1), *standing[STANDING] = {crew_member(2), crew_member(3)};
    SpriteWaypoint path[LONGEST_PATH];

    g_vmstate->awayTeam = lists_append(g_vmstate->awayTeam, walker);
    for (Object *object : standing) g_vmstate->awayTeam = lists_append(g_vmstate->awayTeam, object);
    for (int world = FIRST_WORLD; world <= LAST_WORLD; world++) {
        Digest plans, walks;
        random_state = (unsigned)world;
        CHECK(load_world(world, 0));
        for (int room = 0; room < g_vmstate->screens->count; room++) {
            if (!resmgr_exists(g_vmstate->screens->screens[room].entrances->picture_file)) continue;       /* a room that was left out */
            g_vmstate->screen = g_vmstate->screens->screens[room].screen;
            regions_load_screen(world, g_vmstate->screen);
            int nowhere_x = 0, nowhere_y = 0;
            if (g_vmstate->screenData == 0 || awaycurs_nearest_region_edge(&nowhere_x, &nowhere_y) == 0) continue;    /* nobody walks here */
            for (int i = 0; i < PATHS; i++) {
                int x = 1 + random_below(639), y = 200 + random_below(200), to_x = random_below(640), to_y = 150 + random_below(250), count;
                for (Object *object : standing) {
                    int at_x = 1 + random_below(639), at_y = 200 + random_below(200);
                    put(object, at_x, at_y);
                    object->width = (short)(20 + random_below(60));
                }
                put(walker, x, y);
                memset(path, 0, sizeof(path));
                awaycurs_plan_path(x, y, to_x, to_y, &count, path, walker);
                plans.number(count);
                for (int step = 0; step < count; step++) {
                    plans.number(path[step].x);
                    plans.number(path[step].y);
                    plans.number(path[step].region);
                    if (step > 0) plans.number(path[step].direction);
                }
                if (i % WALK_EVERY == 0) walk(walker, to_x, to_y, &walks);
            }
        }
        report("paths_" + std::to_string(world), plans);
        report("walks_" + std::to_string(world), walks);
    }
}
