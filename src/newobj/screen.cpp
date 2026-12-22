/** @file screen.cpp
 *  @brief Loads a world's screen tables and a screen's objects, and places the away team on a screen.
 *
 *  Original source file `..\newobj\screen.cpp`, built without optimisation; its code runs from DOS 0xa0c14 to 0xa26c7 and its
 *  strings from 0xfedf8 (after loader.cpp's pool) to 0xff3b0.  A world is the list of WorldScreen records (diff.h) that
 *  screen_load_world_tables builds; world 0 (the crew and the ship's inventory) is loaded once and kept.
 *  docs/engine/script-vm.md describes the screen startup action. */
#include "platform.h"
#include "diff.h"
#include "lists.h"
#include "object.h"
#include "results.h"
#include "sprite.h"
#include "trace.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

undefined4 config_error_exit_code();
void sttng_fatal_error(undefined4 code, char *message, undefined4 unused);
void mem_free(void *data);
void *sprite_alloc(unsigned size, const char *tag, const char *file, int line);   /**< DOS 0x276ec */
void *resmgr_load(char *name, int *length);                                        /**< DOS 0x2160c loads a resource file */
void resmgr_free(void *data);                                                       /**< DOS 0x21655 */
void *loader_load_phaser_map(int world);                                            /**< DOS 0xa0a45 */

extern int g_loaded_world;       /**< DOS 0x1683cc the world whose tables are loaded; -1 = none */
extern int g_loaded_screen;      /**< DOS 0x1683c4 the screen last loaded; -1 = none */

/** Always 1.  load_screen's test for running a screen's startup action has a constant-true term after the
 *  `previous` test (probably a debug switch of the original): without it this compiler lays the jumps out differently
 *  (DOS 0xa1856..0xa1875 [asm]). */
#define SCREEN_STARTUP_ACTIONS 1

/** Logs a fatal error and stops the game, as each of screen.cpp's checks does. */
#define screen_fatal(message, line)                                                 \
    trace("%s\n", message);                                                         \
    trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\newobj\\screen.cpp", line); \
    sttng_fatal_error(0, message, config_error_exit_code())

extern WorldScreenNode *g_world0_screens;  /**< DOS 0x211550 world 0's screen list (crew and ship's inventory), loaded once */
extern WorldScreen *g_screen_objects;   /**< DOS 0x211544 the current screen's entry of the world list */
extern int g_startup_actions[];          /**< DOS 0x1683d0 the CTX::action of each startup action */
extern byte g_main_window[];             /**< DOS 0x18aa44 */
extern undefined4 DAT_00105340;           /**< DOS 0x105340, framebuffer width */
extern undefined4 DAT_00105344;           /**< DOS 0x105344, framebuffer height */
extern int g_screen_width;               /**< DOS 0x105340 */
extern int g_screen_height;              /**< DOS 0x105344 */

void object_queue_op(Object *object, int operation);       /**< DOS 0xaa4bf */
void object_queue_delayed(CTX *ctx, int unknown);          /**< DOS 0xaa8fa */
void object_unload(Object *object);                        /**< DOS 0xa8ae4 */
Object *object_find_loaded(int id);                        /**< DOS 0xa9023 */
void sounds_enable_ambient(char unknown);
void sounds_set_master_volume(int volume);
void newwins_discard_backgrounds(void *window);
void regions_cannot_load_screen(int world, int screen);    /**< DOS 0x3fbb7 */
void screen_mark_dirty(int left, int top, int right, int bottom);
void awaycurs_set_hint_timer(int advice, int timer);        /**< DOS 0x3ccc4 */
char diff_find_startup(int screen);                        /**< DOS 0xad823 */
int diff_find_screen(int object_id);                       /**< DOS 0xad7e4 the screen a diff moved the object to; -1 = none */
int diff_add_object_to_screen(int screen, int world);      /**< DOS 0xad1e7 the next object a diff moved to the screen; -1 = none */
Object *object_load(int id);                               /**< DOS 0xa7a3b */
void result_move_object(Object *object, int stand);        /**< DOS 0xa52f8 */
void awaycurs_depth_scale_at(char mode, int x, int y, dword *region, short *out);
void newwins_sprite_show(void *sprite);
void sprite_set_scale(void *sprite, int region);
void sprite_place(void *sprite, int x, int y, int region);
void sprite_hide(void *sprite);
void adminmnu_set_layer(void *sprite, int depth);
void sprite_free_path(void *sprite);
void sprite_set_animation(void *sprite, int anim);
int sprite_get_animation(void *sprite);
void bridge_sprite_set_object(void *sprite, Object *object);
void awaycurs_entrance_position(int screen, int entrance, int slot, int *x, int *y);   /**< DOS 0x3f7b5 */
void object_record_diffs(Object *object);                  /**< DOS 0xabe6a */
unsigned object_perform_action(Object *object, char action, int who, int other, int x, int y);   /**< DOS 0xa92ee */
extern signed char g_step_directions[3];                   /**< DOS 0x1683c8 -1, 0, 1 [inf] */

/** A window sprite (newwins.cpp); only its destructor is needed here. */
class GameWindow {
public:
    ~GameWindow();                                       /**< DOS 0x1af91 */
    void operator delete(void *p) { util_free(p); }
};

/** 1 when `bit` is clear in `value`, as a 0/1 value the original keeps in a temporary. */
#define IS_CLEAR(value, bit) ((((value) & (bit)) == 0) ? 1 : 0)

void load_screen(int screen, char reload);
WorldScreenNode *screen_load_world_tables(int world);
WorldScreen *screen_build_object_list(int screen, WorldScreenNode *screens);
void screen_place_away_team(void *team, char keep, char place, int position);
void screen_unload_objects(WorldScreen *entry, int screen);

#pragma pack(1)
/** One screen's startup record in w_<world>strt.bst (0x2d bytes, indexed by screen id). */
struct StartupRecord {
    short advice_id;             /**< +0x00 */
    short advice_timer;          /**< +0x02 */
    byte argument_20;            /**< +0x04 */
    byte argument_21;            /**< +0x05 */
    short screen;                /**< +0x06 */
    int target;                  /**< +0x08 */
    byte action;                 /**< +0x0c */
    int actor;                   /**< +0x0d */
    int other;                   /**< +0x11 */
    short x;                     /**< +0x15 */
    short y;                     /**< +0x17 */
    byte argument_22;            /**< +0x19 */
    byte reserved_1a[0x13];
};
#pragma pack()

/** An entry of the entrance table sl<world>.scr: the table starts with a short count; each offset is made a pointer. */
struct ScreenEntrance {
    short unknown_00, unknown_02;
    int offset;                  /**< +0x04 from the table's start */
};

/** @brief Makes `world` the loaded world: frees the previous world's entrance and advice tables and loads its screen list.
 *  World 0 only loads the crew screen and leaves the VM in world 0x5f (the ship).
 *  @return 0 when the world has no screen list.
 *  @note [asm] DOS 0xa0c14. */
char load_world(int world, char reload)
{
    if (g_vmstate->screens != 0) {
        resmgr_free(g_vmstate->screens);
        g_vmstate->screens = 0;
    }
    if (g_vmstate->advice != 0) {
        resmgr_free(g_vmstate->advice);
        g_vmstate->advice = 0;
    }
    if (world == 0) {
        g_vmstate->world = 0;
        load_screen(0, 0);
        g_vmstate->world = 0x5f;
        return 1;
    }
    if (g_vmstate->world != world || g_world_screens == 0 || reload) {
        if (g_world_screens != 0) {
            lists_free(g_world_screens, (ListRelease)mem_free);
        }
        g_world_screens = screen_load_world_tables(world);
        if (g_world_screens == 0) {
            screen_fatal("No world manifest found for this world", 0x95);
            g_vmstate->world = -1;
            return 0;
        }
        g_vmstate->world = world;
        g_loaded_world = world;
        if (g_vmstate->phaser_map == 0) {
            g_vmstate->phaser_map = loader_load_phaser_map(world);
        }
    }
    return 1;
}

/** @brief Builds the screen list of a world: for each screen of w_<world>scrn.bst, the ids of its objects
 *  (w<world><screen>obj.bst) and its startup record (w_<world>strt.bst).  Worlds 1-9 also load their entrance table
 *  (sl<world>.scr) and advice texts (w<world>a000.dat) into the VM state.
 *  @note [asm] DOS 0xa0da4. Records whose id is -1 are skipped. */
WorldScreenNode *screen_load_world_tables(int world)
{
    char filename[256];
    int length;
    char *screens;
    char *screen;
    char *screens_end;
    char *objects;
    char *object;
    char *objects_end;
    char *startups;
    int i;
    int *offset;
    void *list;
    short *table;

    list = 0;
    if (world < 10 && world != 0) {
        sprintf(filename, "sl%03d.scr", world);
        if ((g_vmstate->screens = (short *)resmgr_load(filename, &length)) == 0) {
            screen_fatal("Can't open screen entrance file", 0xd0);
        }
        table = g_vmstate->screens;
        for (i = 0; i < *table; ++i) {
            offset = &((ScreenEntrance *)(table + 1))[i].offset;
            ((ScreenEntrance *)(table + 1))[i].offset = (int)table + *offset;
        }
        sprintf(filename, "w%03da000.dat", world);
        if ((g_vmstate->advice = resmgr_load(filename, &g_vmstate->adviceLength)) == 0) {
            screen_fatal("Can't open advice file", 0xdc);
        }
    }
    sprintf(filename, "w_%02xstrt.bst", world);
    startups = (char *)resmgr_load(filename, &length);
    if (startups == 0) {
        screen_fatal("Can't open screen startup file", 0xe3);
    }
    sprintf(filename, "w_%02xscrn.bst", world);
    screens = (char *)resmgr_load(filename, &length);
    if (screens != 0) {
        screen = screens;
        screens_end = screen + length;
        while (screen < screens_end) {
            int *id;

            id = (int *)(screen + 2);
            if (*id != -1) {
                sprintf(filename, "w%02x%02xobj.bst", world, *id);
                objects = (char *)resmgr_load(filename, &length);
                if (objects != 0) {
                    int count;
                    int *object_id;
                    WorldScreen *entry;

                    object = objects;
                    objects_end = objects + length;
                    count = 0;
                    while (object < objects_end) {
                        object_id = (int *)(object + 2);
                        if (*object_id != -1) {
                            count++;
                            object += 0x128;
                        }
                    }
                    entry = (WorldScreen *)sprite_alloc(count * 4 + 0x30, "slist", "..\\newobj\\screen.cpp", 0x109);
                    if (entry == 0) {
                        screen_fatal("Can't allocate memory", 0x10c);
                    }
                    entry->screen = *id;
                    entry->count = count;
                    entry->startup.screen = ((StartupRecord *)startups)[*id].screen;
                    entry->startup.target = ((StartupRecord *)startups)[*id].target;
                    entry->startup.action = ((StartupRecord *)startups)[*id].action;
                    entry->startup.actor = ((StartupRecord *)startups)[*id].actor;
                    entry->startup.other = ((StartupRecord *)startups)[*id].other;
                    entry->startup.argument_14 = ((StartupRecord *)startups)[*id].x;
                    entry->startup.argument_18 = ((StartupRecord *)startups)[*id].y;
                    entry->startup.argument_1c = ((StartupRecord *)startups)[*id].advice_id;
                    entry->startup.argument_1e = ((StartupRecord *)startups)[*id].advice_timer;
                    entry->startup.argument_20 = ((StartupRecord *)startups)[*id].argument_20;
                    entry->startup.argument_21 = ((StartupRecord *)startups)[*id].argument_21;
                    entry->startup.argument_22 = ((StartupRecord *)startups)[*id].argument_22;
                    count = 0;
                    object = objects;
                    while (object < objects_end) {
                        object_id = (int *)(object + 2);
                        if (*object_id != -1) {
                            entry->objects[count++] = *object_id;
                            object += 0x128;
                        }
                    }
                    list = lists_append(list, entry);
                    resmgr_free(objects);
                } else {
                    screen_fatal("Can't open scr/obj index", 0x132);
                }
                screen += 0x1b;
            }
        }
        resmgr_free(screens);
    } else {
        screen_fatal("can't open screen file", 0x13a);
    }
    resmgr_free(startups);
    return (WorldScreenNode *)list;
}

/** @brief Enters `screen` of the current world: unloads the previous screen's objects, loads the world if it changed, loads
 *  the screen's objects, places the stunned crew, the original team and the away team, applies the screen's startup
 *  (its diff, then the action it queues) and its advice.  World 0 and the ship (0x5f) unload everything instead.
 *  @note [asm] DOS 0xa139a.  The away team is placed at the entrance unless it came back to a screen whose startup says
 *  to keep positions (StartupRecord::argument_20); the startup action is skipped on a reload. */
void load_screen(int screen, char reload)
{
    CTX ctx;
    int position;
    int stunned;
    int entrance;
    WorldScreen *entry;
    ListNode *node;
    ScreenStartup *previous;
    ScreenStartup *current;
    Object *object;
    int changed_world;
    char place;

    changed_world = 0;
    if (g_screen_objects != 0) {
        screen_unload_objects(g_screen_objects, g_loaded_screen);
        g_screen_objects = 0;
    }
    object_queue_op(0, 3);
    lists_free(g_vmstate->textLog, (ListRelease)mem_free);
    g_vmstate->textLog = 0;
    if (g_vmstate->world == 0 || g_vmstate->world == 0x5f) {
        while (g_vmstate->lists[L_STUNNED] != 0) {
            object = (Object *)((ListNode *)g_vmstate->lists[L_STUNNED])->data;
            g_vmstate->lists[L_STUNNED] = lists_remove(g_vmstate->lists[L_STUNNED], object);
            object_unload(object);
        }
        g_vmstate->lists[L_STUNNED] = 0;
        if (g_vmstate->screens != 0) {
            resmgr_free(g_vmstate->screens);
            g_vmstate->screens = 0;
        }
        if (g_vmstate->advice != 0) {
            resmgr_free(g_vmstate->advice);
            g_vmstate->advice = 0;
        }
        if (g_vmstate->screenData != 0) {
            resmgr_free(g_vmstate->screenData);
            g_vmstate->screenData = 0;
        }
        g_vmstate->world = 0x5f;
        g_loaded_world = -1;
        g_loaded_screen = -1;
    } else {
        if (g_loaded_world != g_vmstate->world || g_loaded_world == -1 || reload) {
            if (load_world(g_vmstate->world, reload)) {
                g_loaded_world = g_vmstate->world;
            }
            g_vmstate->screen = -1;
            changed_world = 1;
        }
        g_vmstate->flag0 = 0;
        sounds_enable_ambient(0);
        sounds_set_master_volume(0x7fff);
        newwins_discard_backgrounds(g_main_window);
        current = 0;
        previous = 0;
        for (node = (ListNode *)g_world_screens; node != 0; node = node->next) {
            entry = (WorldScreen *)node->data;
            if (entry->screen == screen) {
                current = &entry->startup;
                if (previous != 0) {
                    break;
                }
            }
            if (g_loaded_screen != -1) {
                if (entry->screen == g_loaded_screen) {
                    previous = &entry->startup;
                    if (current != 0) {
                        break;
                    }
                }
            }
        }
        g_vmstate->screen = screen;
        g_loaded_screen = screen;
        entrance = g_vmstate->f_28;
        if (current != 0 && current->argument_20) {
            entrance = 0;
        }
        if (entrance == -1 && ((previous != 0 && previous->argument_20) || reload)) {
            entrance = 0;
        }
        if (entrance != -1) {
            regions_cannot_load_screen(g_vmstate->world, g_vmstate->screen);
        }
        screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
        if (g_world_screens != 0) {
            g_screen_objects = screen_build_object_list(screen, g_world_screens);
        }
        if (g_screen_objects != 0) {
            place = (previous == 0 || !previous->argument_20 || g_vmstate->f_28 != -1) && !current->argument_20;
            stunned = 0;
            for (node = (ListNode *)g_vmstate->lists[L_STUNNED]; node != 0; node = node->next) {
                stunned++;
            }
            screen_place_away_team(g_vmstate->lists[L_STUNNED], current->argument_20, place, 0);
            screen_place_away_team(g_vmstate->lists[L_ORIGINAL_TEAM], current->argument_20, 0, 0);
            if (!reload) {
                position = lists_index_of(g_vmstate->awayTeam, g_vmstate->selected);
                if (position < 0) {
                    position = 0;
                }
                position += stunned;
                screen_place_away_team(g_vmstate->awayTeam, current->argument_20, place, position);
            }
            if (diff_find_startup(screen)) {
                diff_apply_startup(&g_screen_objects->startup);
            }
            memcpy(&g_vmstate->startup, &g_screen_objects->startup, sizeof(ScreenStartup));
            if (g_screen_objects->startup.target != -1 && g_screen_objects->startup.screen != -1 && !reload) {
                if ((!previous || !previous->argument_20) && SCREEN_STARTUP_ACTIONS) {
                    ctx.my = object_find(g_screen_objects->startup.target);
                    if (ctx.my == 0) {
                        trace("Object error!  Couldn't find %d\n", g_screen_objects->startup.target);
                    }
                    ctx.action = g_startup_actions[g_screen_objects->startup.action];
                    ctx.other = g_screen_objects->startup.other;
                    ctx.who = g_screen_objects->startup.actor;
                    ctx.x = g_screen_objects->startup.argument_14;
                    ctx.y = g_screen_objects->startup.argument_18;
                    trace("START_UP on (%d) start: obj %x, action %d, other obj %x\n", screen, ctx.my->id, ctx.action, ctx.other);
                    if (ctx.my != 0) {
                        object_queue_delayed(&ctx, 1);
                    }
                }
            }
            if (g_screen_objects->startup.argument_1c != -1) {
                awaycurs_set_hint_timer(g_screen_objects->startup.argument_1c, g_screen_objects->startup.argument_1e);
            }
        }
    }
}

/** @brief Loads the objects of `screen` from the world list `screens`: each listed object whose saved screen (diff) is
 *  this one or unset, then the objects that diffs moved here.  Stunned crew left on this screen get their sprites back,
 *  and those that have recovered get up; the stunned away-team members move to this screen.
 *  @return the screen's entry, or 0 when the list has no such screen.
 *  @note [asm] DOS 0xa1953. */
WorldScreen *screen_build_object_list(int screen, WorldScreenNode *screens)
{
    ListNode *node;
    int where;
    int i;
    int found;
    Object *object;
    WorldScreen *entry;

    found = 0;
    for (node = (ListNode *)screens; node != 0; node = node->next) {
        entry = (WorldScreen *)node->data;
        if (entry->screen == screen) {
            found = 1;
            for (i = 0; i < entry->count; i++) {
                where = diff_find_screen(entry->objects[i]);
                if (where != -1) {
                    if (where == screen) {
                        object = object_load(entry->objects[i]);
                        object->screen = screen;
                    }
                } else {
                    object = object_load(entry->objects[i]);
                    object->screen = screen;
                }
            }
            while ((where = diff_add_object_to_screen(screen, g_vmstate->world)) != -1) {
                object = object_load(where);
                object->screen = screen;
            }
            break;
        }
    }
    if (g_vmstate->stunnedCrew != 0) {
        node = (ListNode *)g_vmstate->stunnedCrew;
        while (node != 0) {
            object = (Object *)node->data;
            if (diff_find_screen(object->id) == g_vmstate->screen) {
                if (object->sprite != 0 && object->spriteKind == 1) {
                    int region;

                    newwins_sprite_show(object->sprite);
                    awaycurs_depth_scale_at(2, object->x, object->y, &object->region, (short *)&region);
                    sprite_set_scale(object->sprite, region);
                    if (object->x != -1 && object->y != -1) {
                        sprite_place(object->sprite, object->x, object->y, object->region);
                    }
                    adminmnu_set_layer(object->sprite, -object->y);
                }
                if (object->phaser != 0 && object->phaser->field_07 > object->phaser->field_09) {
                    node = node->next;
                    result_move_object(object, 1);
                    continue;
                }
            } else if (object->sprite != 0 && object->spriteKind == 1) {
                sprite_hide(object->sprite);
            }
            node = node->next;
        }
    }
    if (g_vmstate->lists[L_STUNNED] != 0) {
        for (node = (ListNode *)g_vmstate->lists[L_STUNNED]; node != 0; node = node->next) {
            object = (Object *)node->data;
            object->screen = screen;
        }
    }
    if (found == 0) {
        trace("Invalid screen id (%d)\n", screen);
        return 0;
    }
    return entry;
}

/** @brief Places the members of `team` on the current screen.  A member that is not active (and is not kept where it is)
 *  only moves to the screen.  The others get a sprite if they have none; when `place` is set (the team came in by an
 *  entrance) they stand at the entrance's slots from `position` on, and through an entrance with bit 0x80 they also walk a
 *  short random step in.  Stunned members lie down (animation 0x4e).
 *  @param keep the screen's startup keeps the members where they are (StartupRecord::argument_20)
 *  @note [asm] DOS 0xa1c49.  The original team (L_ORIGINAL_TEAM) keeps its screen; its members on other screens are
 *  hidden. */
void screen_place_away_team(void *team, char keep, char place, int position)
{
    Object *member;
    void *first;
    void *list;
    int slot;

    slot = 4 - position;
    if (team != 0) {
        list = team;
        first = team;
        for (; team != 0; team = ((ListNode *)team)->next) {
            member = (Object *)((ListNode *)team)->data;
            if (keep || IS_CLEAR(member->flags.packed, 0x20)) {
                if (list != g_vmstate->lists[L_ORIGINAL_TEAM]) {
                    member->screen = g_vmstate->screen;
                }
                if (member->sprite != 0) {
                    sprite_free_path(member->sprite);
                    sprite_hide(member->sprite);
                }
                continue;
            }
            int place_here = place;

            if (member->sprite != 0) {
                if ((signed char)member->screen == g_vmstate->screen) {
                    newwins_sprite_show(member->sprite);
                    if (list != g_vmstate->lists[L_STUNNED]) {
                        place_here = 0;
                    }
                } else if (member->id < 0x10) {
                    if (list != g_vmstate->awayTeam) {
                        sprite_hide(member->sprite);
                        continue;
                    }
                } else {
                    sprite_hide(member->sprite);
                    continue;
                }
            }
            if (place_here) {
                int x;
                int y;

                awaycurs_entrance_position(g_vmstate->screen, g_vmstate->f_28 & 0xf, slot % 4, &x, &y);
                member->x = x;
                member->y = y;
                if (member->id > 0x10) {
                    member->dirty |= OBJ_DIRTY_CORE;
                    object_record_diffs(member);
                }
            }
            if (member->sprite == 0) {
                if (member->spriteId != -1) {
                    int region;

                    member->sprite = new ("..\\newobj\\screen.cpp", 0x2e7) Sprite(sprite_file_name(g_game_sprites, member->spriteId, 0), 1);
                    if (member->x != -1 && member->y != -1) {
                        sprite_place(member->sprite, member->x, member->y, member->region);
                    }
                    if (!IS_CLEAR(member->flags.packed, 0x40)) {
                        awaycurs_depth_scale_at(2, member->x, member->y, &member->region, (short *)&region);
                    }
                    sprite_set_scale(member->sprite, region);
                }
            }
            if (member->sprite != 0 && IS_CLEAR(member->flags.packed, 0x40)) {
                int region;

                sprite_free_path(member->sprite);
                awaycurs_depth_scale_at(2, member->x, member->y, &member->region, (short *)&region);
                sprite_set_scale(member->sprite, region);
                if (member->x != -1 && member->y != -1) {
                    sprite_place(member->sprite, member->x, member->y, member->region);
                    if (member->phaser != 0 && member->phaser->field_07 > member->phaser->field_09) {
                        sprite_set_animation(member->sprite, 0x4e);
                    } else if (sprite_get_animation(member->sprite) < 0xc || sprite_get_animation(member->sprite) > 0x46) {
                        sprite_set_animation(member->sprite, 0x4e);
                    } else if (member->anim >= 0) {
                        sprite_set_animation(member->sprite, member->anim);
                    } else {
                        sprite_hide(member->sprite);
                    }
                    if (place_here && (g_vmstate->f_28 & 0x80)) {
                        int step;
                        int x;
                        int y;

                        step = (region * 0x1e + 0x80) >> 8;
                        x = member->x + step * g_step_directions[(rand() >> 4) % 3];
                        y = member->y + step * g_step_directions[(rand() >> 4) % 3];
                        if (x < 0) {
                            x = 0;
                        }
                        if (x >= g_screen_width) {
                            x = g_screen_width - 1;
                        }
                        if (y < 0) {
                            y = 0;
                        }
                        if (y >= 399) {
                            y = 399;
                        }
                        object_perform_action(0, 4, member->id, -1, x, y);
                    }
                } else {
                    sprite_set_animation(member->sprite, 0x4e);
                }
                adminmnu_set_layer(member->sprite, -member->y);
                bridge_sprite_set_object(member->sprite, member);
                member->spriteKind = 1;
                newwins_sprite_show(member->sprite);
                slot++;
            }
            if (member->sprite != 0 && IS_CLEAR(member->flags.packed, 0x20)) {
                sprite_hide(member->sprite);
            }
            if (list == g_vmstate->lists[L_ORIGINAL_TEAM]) {
                if ((signed char)member->screen != g_vmstate->screen) {
                    sprite_hide(member->sprite);
                }
            } else {
                member->screen = g_vmstate->screen;
            }
        }
    }
}

/** @brief Frees the sprites of the objects of `list` and marks them as on no screen (0xff).
 *  @note [asm] DOS 0xa2272.  A game sprite (Object::spriteKind 1) is a Sprite, a window sprite (0) a GameWindow. */
void screen_free_sprites(void *list)
{
    Object *object;
    void *first;

    first = list;
    for (; list != 0; list = ((ListNode *)list)->next) {
        object = (Object *)((ListNode *)list)->data;
        if (object->sprite != 0) {
            if (object->spriteKind == 1) {
                delete (Sprite *)object->sprite;
            } else if (object->spriteKind == 0) {
                delete (GameWindow *)object->sprite;
            }
            object->sprite = 0;
        }
        object->spriteKind = -1;
        object->screen = 0xff;
    }
}

/** @brief Unloads the objects of the screen being left: the screen's own objects, then those that diffs moved to it
 *  (crew members on it only hide their sprites).  Also drops the action squares.
 *  @note [asm] DOS 0xa2360 (formerly screen_load_expected_objects).  The world of the moved objects is taken from the
 *  last of the screen's own objects found; it stays 0 when none was. */
void screen_unload_objects(WorldScreen *entry, int screen)
{
    unsigned i;
    Object *object;
    int id;
    int world;

    object = 0;
    world = 0;
    if (g_vmstate->lists[L_ACTION_SQUARES] != 0) {
        lists_free(g_vmstate->lists[L_ACTION_SQUARES], 0);
        g_vmstate->lists[L_ACTION_SQUARES] = 0;
    }
    for (i = 0; i < entry->count; i++) {
        object = object_find_loaded(entry->objects[i]);
        if (object != 0) {
            world = object->id >> 16;
            object_unload(object);
        } else {
            trace("Couldn't find expected object %lx\n", entry->objects[i]);
        }
    }
    while ((id = diff_add_object_to_screen(screen, world)) != -1) {
        object = object_find_loaded(id);
        if (id < 0x10) {
            if (object->sprite != 0 && object->spriteKind == 1) {
                sprite_hide(object->sprite);
            }
        } else if (object != 0) {
            object_unload(object);
        }
    }
}

/** @brief Loads world 0 once: the crew aboard (every crew object but 9) and the ship's inventory (screen 0x70).
 *  @note [asm] DOS 0xa248e. */
void screen_load_crew_and_inventory(void)
{
    unsigned i;
    WorldScreen *entry;
    Object *object;
    ListNode *node;

    if (g_world0_screens == 0) {
        g_world0_screens = screen_load_world_tables(0);
        if (g_world0_screens == 0) {
            screen_fatal("Couldn't load crew or inventory (world 0).", 0x3c8);
        }
        if (g_vmstate->phaser_map == 0) {
            g_vmstate->phaser_map = loader_load_phaser_map(0);
        }
        entry = screen_build_object_list(0, g_world0_screens);
        if (entry == 0) {
            screen_fatal("Couldn't load crew data.", 0x3d2);
        }
        for (i = 0; i < entry->count; i++) {
            if (entry->objects[i] != 9) {
                object = object_find(entry->objects[i]);
                if (object != 0) {
                    g_vmstate->crewAboard = lists_append(g_vmstate->crewAboard, object);
                }
            }
        }
        for (node = (ListNode *)g_vmstate->crewAboard; node != 0; node = node->next) {
            ((Object *)node->data)->flags.packed |= 0x20;
        }
        entry = screen_build_object_list(0x70, g_world0_screens);
        if (entry == 0) {
            screen_fatal("Couldn't load inventory data.", 0x3ec);
        }
        for (i = 0; i < entry->count; i++) {
            object = object_find(entry->objects[i]);
            if (object != 0) {
                g_vmstate->lists[L_SHIP_INVENTORY] = lists_append(g_vmstate->lists[L_SHIP_INVENTORY], object);
            }
        }
    }
}
