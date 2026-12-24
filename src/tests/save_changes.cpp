/** @file save_changes.cpp
 *  @brief The changes that the tests of the saved games make (save_changes.h).  Watcom 10 compiles this too. */
#include <stdio.h>
#include <string.h>
#include "platform.h"
#include "types.h"
#include "classes.h"
#include "globals.h"
#include "lists.h"
#include "screen.h"
#include "object.h"
#include "converse.h"
#include "converse_data.h"
#include "resmgr.h"
#include "regions.h"
#include "trigger.h"
#include "util.h"
#include "save_changes.h"

extern char *g_save_names[];

enum { SLOTS = 9, NAME_BYTES = 31, CONVERSATIONS = 256, CHANGED_CONVERSATIONS = 4, VISIT_COUNT = 6 };

void save_name_slots(void)
{
    static char names[SLOTS][NAME_BYTES];
    int i;

    for (i = 0; i < SLOTS; i++) {
        g_save_names[i] = names[i];
        sprintf(g_save_names[i], "Test game %d", i + 1);
    }
}

/** Enables the first response of a conversation.  @return 0 if there is no conversation of that number, or none with a response */
static int change_conversation(int world, int id)
{
    char name[32];
    Conversation conversation;
    const Response *response;
    int i;

    sprintf(name, "w%03xc%03d.bst", world, id);
    if (!resmgr_exists(name)) return 0;
    memset(&conversation, 0, sizeof(conversation));
    conversation.world = (signed char)world;
    conversation.id = (signed char)id;
    conversation.first_situation = -1;
    converse_load_situation(&conversation, 1);
    for (i = 0; i < conversation.situation_count; i++) {
        response = conversation.situations[i].responses;
        if (response != 0) {
            converse_apply_change_act(world, id, i, response->id, 2);
            return 1;
        }
    }
    return 0;
}

int save_change_the_world(void)
{
    static const int visits[VISIT_COUNT][2] = {{2, 0}, {3, 0}, {4, 1}, {5, 0}, {7, 0}, {2, 0}};     /* world, index of a screen */
    int number = 0, all_loaded = 1;
    int visit, world, i, id, changed;
    ListNode *node;
    const WorldScreen *screen;
    Object *object;
    Trigger *trigger;

    for (visit = 0; visit < VISIT_COUNT; visit++) {
        world = visits[visit][0];
        if (!load_world(world, 0)) {
            all_loaded = 0;
            continue;
        }
        for (node = g_world_screens; node != 0; node = node->next) {
            screen = (const WorldScreen *)node->data;
            for (i = 0; i < screen->count; i++, number++) {
                object = object_find(screen->objects[i]);
                if (object == 0 || number % 3 != 0) continue;
                object->x += number;
                object->state = (signed char)(number % 4);
                object->flags.packed ^= OBJ_CARRIED;
                sprintf(object->talk, "test line %d", number);
                object->timer = (short)(number * 7);
                object->universe.x = number * 65537;
                object->dirty |= OBJ_DIRTY_CORE | OBJ_DIRTY_COUNTERS;
                object->record_diffs();
            }
        }
        g_vmstate->screen = g_vmstate->screens->screens[visits[visit][1]].screen;
        g_vmstate->entrance = 0;
        regions_load_screen(world, g_vmstate->screen);
        if (g_vmstate->screenData != 0)
            for (i = 0; i < g_vmstate->screenData->count; i += 2) regions_enable(g_vmstate->screenData->regions[i].id);
        changed = 0;
        for (id = 0; id < CONVERSATIONS && changed < CHANGED_CONVERSATIONS; id++) changed += change_conversation(world, id);
    }
    trigger = trigger_find_by_id(TRIGGER_STARBASE);
    if (trigger != 0) {
        trigger->enabled ^= 1;
        trigger->changed = 1;
    }
    return all_loaded;
}
