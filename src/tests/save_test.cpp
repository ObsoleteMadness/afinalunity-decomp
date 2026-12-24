/** @file save_test.cpp
 *  @brief Saved games: the file must be the same on every computer, and what one computer saved another must load and save again unchanged. */
#include "../platform/sdl/sdl_platform.h"
#include "test_platform.h"
#include "save_test.h"
#include "classes.h"
#include "globals.h"
#include "adminmnu.h"
#include "screen.h"
#include "object.h"
#include "converse.h"
#include "converse_data.h"
#include "resmgr.h"
#include "regions.h"
#include "trigger.h"
#include "util.h"

extern char *g_save_names[];

namespace {
enum { SLOTS = 9, NAME_BYTES = 31, CONVERSATIONS = 256 };

std::vector<unsigned char> contents(const std::string &path) {
    size_t size;
    std::vector<unsigned char> bytes;
    if (void *data = SDL_LoadFile(path.c_str(), &size)) {
        bytes.assign((unsigned char *)data, (unsigned char *)data + size);
        SDL_free(data);
    }
    return bytes;
}
void report_file(const std::string &name, const std::string &path) {
    Digest digest;
    std::vector<unsigned char> bytes = contents(path);
    if (CHECK(!bytes.empty())) digest.bytes(bytes.data(), bytes.size());
    digest.number(bytes.size());
    report(name, digest);
}
/** Saves in slot @p slot and gives the file's name. */
std::string save(const std::string &work, int slot) {
    write_savegame(slot);
    return work + "/savegame." + std::to_string(slot + 1);
}
/** The menu's names of the slots. */
void name_slots(void) {
    static char names[SLOTS][NAME_BYTES];
    for (int i = 0; i < SLOTS; i++) {
        g_save_names[i] = names[i];
        snprintf(g_save_names[i], NAME_BYTES, "Test game %d", i + 1);
    }
}
}  // namespace


/** Enables the first response of a conversation, if there is a conversation of that number. */
static bool change_conversation(int world, int id) {
    char name[32];
    snprintf(name, sizeof name, "w%03xc%03d.bst", world, id);
    if (!resmgr_exists(name)) return false;
    Conversation conversation = Conversation();
    conversation.world = (signed char)world;
    conversation.id = (signed char)id;
    conversation.first_situation = -1;
    converse_load_situation(&conversation, 1);
    for (int i = 0; i < conversation.situation_count; i++)
        if (const Response *response = conversation.situations[i].responses) {
            converse_apply_change_act(world, id, i, response->id, 2);
            return true;
        }
    return false;
}

/** Plays some of the story by hand: worlds visited, objects moved and changed, doors opened, a conversation, triggers. */
static void change_the_world(void) {
    static const struct { int world, screen; /* the index of a screen */ } VISITS[] = {{2, 0}, {3, 0}, {4, 1}, {5, 0}, {7, 0}, {2, 0}};
    int number = 0;
    for (const auto &visit : VISITS) {
        if (!CHECK(load_world(visit.world, 0))) continue;
        for (ListNode *node = g_world_screens; node; node = node->next) {
            const WorldScreen *screen = (const WorldScreen *)node->data;
            for (int i = 0; i < screen->count; i++, number++) {
                Object *object = object_find(screen->objects[i]);
                if (!object || number % 3) continue;
                object->x += number;
                object->state = (signed char)(number % 4);
                object->flags.packed ^= OBJ_CARRIED;
                snprintf(object->talk, sizeof object->talk, "test line %d", number);
                object->timer = (short)(number * 7);
                object->universe.x = number * 65537;
                object->dirty |= OBJ_DIRTY_CORE | OBJ_DIRTY_COUNTERS;
                object->record_diffs();
            }
        }
        const WorldEntrances *entrances = g_vmstate->screens;
        g_vmstate->screen = entrances->screens[visit.screen].screen;
        g_vmstate->entrance = 0;
        regions_load_screen(visit.world, g_vmstate->screen);
        if (g_vmstate->screenData)
            for (int i = 0; i < g_vmstate->screenData->count; i += 2) regions_enable(g_vmstate->screenData->regions[i].id);
        for (int id = 0, changed = 0; id < CONVERSATIONS && changed < 4; id++) changed += change_conversation(visit.world, id);
    }
    if (Trigger *trigger = trigger_find_by_id(TRIGGER_STARBASE)) {
        trigger->enabled ^= 1;
        trigger->changed = 1;
    }
}

void save_test(const std::string &work) {
    name_slots();
    report_file("save_new_game", save(work, 0));
    report_file("save_index", work + "/savegame.idx");
    change_the_world();
    std::string changed = save(work, 1);
    report_file("save_changed_game", changed);

    /* what was saved must come back */
    CHECK(load_savegame(1) != -1);
    std::string again = save(work, 2);
    report_file("save_loaded_game", again);
    std::string last = again;
    for (int slot = 3; slot < 5; slot++) {                /* each load may turn round the order of objects in a list: compare after two */
        CHECK(load_savegame(slot - 1) != -1);
        last = save(work, slot);
        CHECK(contents(last).size() == contents(again).size());
    }
    CHECK(contents(last) == contents(again));
}

bool resave_test(const std::string &work) {
    std::string files[3];
    name_slots();
    for (int i = 0; i < 3; i++) {                  /* two loads bring lists that a load turns round back into order */
        if (!CHECK(load_savegame(i + 1) != -1)) return false;
        files[i] = save(work, i + 2);
    }
    CHECK(contents(files[0]) == contents(files[2]));
    report_file("resaved_game", files[0]);
    return true;
}
