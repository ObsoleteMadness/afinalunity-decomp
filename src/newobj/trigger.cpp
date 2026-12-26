/** @file trigger.cpp
 *  @brief Tests the triggers each tick, and loads, saves and frees them.
 *
 *  Original source file `..\newobj\trigger.cpp`, built without optimisation; its code runs from DOS 0xa64e4 to 0xa7723 and
 *  its strings from 0xffec8 ("TRIGGER.DAT") to 0x1004e8.  The static triggers come from TRIGGER.DAT and stay in that
 *  resource; dynamic triggers are allocated one by one ("DynTrggr").  A save holds the (id, enabled) state of each static
 *  trigger a TRIGGER result changed, then a copy of every dynamic trigger.  The records are declared in trigger.h. */
#include "fatal.h"
#include "platform.h"
#include "lists.h"
#include "object.h"
#include "trigger.h"
#include "trace.h"
#include "codes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "diff.h"
#include "resmgr.h"
#include "sttng.h"
#include "univrtns.h"
#include "util.h"


/** Logs a fatal error and stops the game, as each of trigger.cpp's checks does. */
#define trigger_fatal(message, line) FATAL_ERROR(message, "..\\newobj\\trigger.cpp", line)

/** Logs an error in a save and gives up reading it. */
#define trigger_error(message, line) \
    trace("ERROR: %s\nFILE: %s\nLINE: %d\n", message, "..\\newobj\\trigger.cpp", line)

#define TRIGGER_BUFFER_SIZE 0x1c20   /**< both save buffers */
#define TRIGGER_STATES_MAX 900       /**< STATE_BUFFER_SIZE / sizeof(TriggerState) */

/** The saved state of a static trigger. */
struct TriggerState {
    int id;
    int enabled;
};
RECORD_FIELDS(TriggerState, "i2")

typedef char (*TriggerTest)(Trigger *trigger);

#if defined(FIX_1995_BUGS)
#include "astro_course.h"
#endif
#if !defined(PLATFORM_DOS)

/** The fields of a trigger's record in a file (file_layout.h). */
static const char *trigger_fields(int kind)
{
    switch (kind) {
    case TRIGGER_NORMAL:    return "i b4 i2 b2 h i";
    case TRIGGER_TIMER:     return "i b4 i2 b2 h i3";
    case TRIGGER_PROXIMITY: return "i b4 i2 b2 h h4 i2 b4";
    case TRIGGER_NEVER:     return "i b4 i2 b2 h i2";
    }
    return 0;
}

/** What a course with its name (the only data that a dynamic trigger has) takes more in memory than in a file. */
#define PAYLOAD_GROWTH ((int)sizeof(AstroCourse) - layout_file_bytes(ASTRO_COURSE_FIELDS))

/** Puts a dynamic trigger in the image of a saved game.  @return the bytes it takes */
static int trigger_pack(char *image, const Trigger *trigger)
{
    const char *fields = trigger_fields(trigger->kind);
    int record = layout_memory_bytes(fields);
    const AstroCourse *course = (const AstroCourse *)((const char *)trigger + record);
    int name = trigger->payload - (int)sizeof(AstroCourse);
    char *to = (char *)layout_store(image, trigger, fields, 1);

    ((Trigger *)image)->payload = trigger->payload - PAYLOAD_GROWTH;
    to = (char *)layout_store(to, course, ASTRO_COURSE_FIELDS, 1);
    memcpy(to, course + 1, name);
    return to + name - image;
}

/** Makes a dynamic trigger from the image of a saved game.  @return the image after it */
static char *trigger_unpack(char *image, Trigger **out)
{
    int payload = ((Trigger *)image)->payload;
    int kind = FILE_32(((Trigger *)image)->kind);
    const char *fields = trigger_fields(kind);
    int record = layout_memory_bytes(fields);
    int name = payload - layout_file_bytes(ASTRO_COURSE_FIELDS);
    Trigger *trigger = (Trigger *)mem_alloc(record + payload + PAYLOAD_GROWTH, "trigger", "..\\newobj\\trigger.cpp", __LINE__);
    AstroCourse *course = (AstroCourse *)((char *)trigger + record);
    const char *from = (const char *)layout_load(trigger, image, fields, 1);

    trigger->payload = payload + PAYLOAD_GROWTH;
    trigger->changed = 0;
    from = (const char *)layout_load(course, from, ASTRO_COURSE_FIELDS, 1);
    memcpy(course + 1, from, name);
    course->restore((char *)(course + 1));
    *out = trigger;
    return (char *)from + name;
}
#endif

extern ListNode *g_triggers;             /**< DOS 0x2115a4 every trigger, static and dynamic */
extern char *g_trigger_data;             /**< DOS 0x2115a8 TRIGGER.DAT */
extern TriggerState *g_trigger_states;   /**< DOS 0x211588 trigger_write_static's buffer */
extern int g_trigger_state_count;        /**< DOS 0x21158c */
extern char *g_trigger_buffer;           /**< DOS 0x211590 trigger_write_dynamic's buffer */
extern char *g_trigger_buffer_end;       /**< DOS 0x211594 its end of data */
extern char g_triggers_paused;           /**< DOS 0x211598 */
extern dword g_pause_time;               /**< DOS 0x21159c the clock when the triggers were paused */
extern TriggerTest g_trigger_tests[];    /**< DOS 0x168420 the test of each TriggerKind */
#include "astro.h"
/* A trigger in the file: the common part, then what its kind needs. */
#define TRIGGER_NORMAL_BYTES 0x18
#define TRIGGER_TIMER_BYTES 0x20
#define TRIGGER_PROXIMITY_BYTES 0x28
#define TRIGGER_NEVER_BYTES 0x1c
extern AstroStat *g_ast_stat;                 /**< DOS 0x210764 ast_stat.dat; byte +0x0c [inf] the ship is at the location */
extern "C" int g_game_clock;               /**< DOS 0x159554 0x123 units = 1 second */

/** @brief Tests the enabled triggers of this mode and fires the first that passes.
 *  A static trigger performs its target object's action; a dynamic one runs its handler and is freed.
 *  @note [asm] DOS 0xa64e4. Only one static trigger fires per tick; dynamic ones go on to the next trigger. */
void trigger_tick(signed char on_mission)
{
    int size;
    Object *object;
    Trigger *trigger;
    ListNode *node;

    if (g_triggers) {
        trigger_resume_after_pause(on_mission);
        node = g_triggers;
        while (node) {
            trigger = (Trigger *)node->data;
            if (trigger->enabled && trigger->on_mission == on_mission) {
                if (g_trigger_tests[trigger->kind](trigger)) {
                    if (trigger->payload == 0) {
                        object = object_find(trigger->target);
                        if (object) {
                            object_perform_action(object, ENT_USE, 0, -1, -1, -1);
                        }
                    } else {
                        size = 0;
                        switch (trigger->kind) {
                        case TRIGGER_NORMAL:
                            size = TRIGGER_NORMAL_BYTES;
                            break;
                        case TRIGGER_TIMER:
                            size = TRIGGER_TIMER_BYTES;
                            break;
                        case TRIGGER_PROXIMITY:
                            size = TRIGGER_PROXIMITY_BYTES;
                            break;
                        case TRIGGER_NEVER:
                            size = TRIGGER_NEVER_BYTES;
                            break;
                        }
                        node = node->next;
                        univrtns_call_handler((TriggerHandler *)((char *)trigger + size));
                        trigger_remove_dynamic(trigger);
                        continue;
                    }
                    break;
                }
            }
            node = node->next;
        }
    }
}

/** @brief TRIGGER_PROXIMITY test: has `from` entered (or left) the sphere?
 *  A radius of 0 around an object means "at its location" (astro_at_location).
 *  @note [asm] DOS 0xa663c. */
char trigger_test_proximity(Trigger *trigger)
{
    char at_location;
    Object *other;
    int dx;
    int dy;
    int dz;
    Object *object;
    int dist;
    int radius2;

    other = 0;
    object = object_find(trigger->proximity.from);
    if (object == 0) {
        return 0;
    }
    if (trigger->proximity.to != -1) {
        other = object_find(trigger->proximity.to);
    }
    if (other == 0) {
        dx = object->universe.x - trigger->x;
        dy = object->universe.y - trigger->proximity.y;
        dz = object->universe.z - trigger->proximity.z;
    } else {
        dx = object->universe.x - other->universe.x;
        dy = object->universe.y - other->universe.y;
        dz = object->universe.z - other->universe.z;
    }
    dist = dx * dx + dy * dy + dz * dz;
    radius2 = trigger->proximity.radius * trigger->proximity.radius;
    if (other) {
        at_location = astro_at_location(other->universe.x, other->universe.y, other->universe.z);
    }
    if (dist <= radius2 && trigger->proximity.inside) {
        if (radius2 == 0 && g_ast_stat->moving) {
            return 0;
        } else if (other && radius2 == 0) {
            return at_location;
        } else {
            return 1;
        }
    } else if ((dist > radius2 || (other && !at_location && radius2 == 0)) && !trigger->proximity.inside) {
        if (other) {
            return (!at_location || radius2 != 0) ? (char)1 : (char)0;
        } else {
            return 1;
        }
    } else {
        return 0;
    }
}

/** @brief TRIGGER_NEVER test: arms a deadline the first time, but never passes.
 *  @note [asm] DOS 0xa6803. The test of `chance` against -1 is never true (an unsigned byte); the deadline is
 *  compared with the clock and the result thrown away. */
bool trigger_test_never(Trigger *trigger)
{
    if (trigger->chance == -1) {
        return 0;
    }
    if (trigger->never.last == 0 && trigger->never.deadline == 0) {
        if (trigger->chance > 100) {
            trigger->chance = 100;
        }
        trigger->never.deadline = g_game_clock + SECONDS(15);
    } else if (trigger->never.deadline != 0) {
        if (g_game_clock >= trigger->never.deadline) {
        }
    }
    return 0;
}

/** @brief Finds a trigger by id; 0 if there is none.
 *  @note [asm] DOS 0xa6885. */
Trigger *trigger_find_by_id(int id)
{
    ListNode *node;
    Trigger *trigger;

    for (node = g_triggers; node; node = node->next) {
        trigger = (Trigger *)node->data;
        if (trigger->id == id) {
            return trigger;
        }
    }
    return 0;
}

/** @brief TRIGGER_NORMAL test: always passes.
 *  @note [asm] DOS 0xa68d7. */
bool trigger_test_normal(Trigger *trigger)
{
    return 1;
}

/** @brief TRIGGER_TIMER test: passes every `period` seconds, counted from the first test.
 *  @note [asm] DOS 0xa68f1. */
bool trigger_test_timer(Trigger *trigger)
{
    dword now = g_game_clock;

    if (trigger->timer.last == 0) {
        trigger->timer.last = now;
        trigger->timer.next = now + SECONDS(trigger->timer.period);
        return 0;
    } else if (now >= trigger->timer.next) {
        trigger->timer.last = now;
        trigger->timer.next = trigger->timer.last + SECONDS(trigger->timer.period);
        return 1;
    } else {
        return 0;
    }
}

/** @brief Loads TRIGGER.DAT and puts each of its records in the trigger list.
 *  @note [asm] DOS 0xa6972. */
void trigger_load_dat()
{
    Trigger *trigger;
    int length;
    int offset;

    offset = 0;
    g_trigger_data = (char *)resmgr_load("TRIGGER.DAT", &length);
    do {
        trigger = (Trigger *)(g_trigger_data + offset);
#if !defined(PLATFORM_DOS)
        layout_load(trigger, trigger, trigger_fields(FILE_32(trigger->kind)), 1);
#endif
        trigger->payload = 0;
        trigger->changed = 0;
        switch (trigger->kind) {
        case TRIGGER_NORMAL:
            offset += TRIGGER_NORMAL_BYTES;
            break;
        case TRIGGER_TIMER:
            offset += TRIGGER_TIMER_BYTES;
            break;
        case TRIGGER_PROXIMITY:
            offset += TRIGGER_PROXIMITY_BYTES;
            break;
        case TRIGGER_NEVER:
            offset += TRIGGER_NEVER_BYTES;
            break;
        }
        g_triggers = lists_append(g_triggers, trigger);
    } while (offset < length);
}


/** @brief Saves the changed static triggers' states and the dynamic triggers.
 *  @note [asm] DOS 0xa6a29. */
void trigger_save(FILE *file)
{
    Trigger *trigger;
    ListNode *node;

    trigger_write_static(0, 0, 0);
    trigger_write_dynamic(0, 0, 0);
    for (node = g_triggers; node; node = node->next) {
        trigger = (Trigger *)node->data;
        if (trigger->payload) {
            trigger_write_dynamic(trigger, 1, 0);
        } else if (trigger->changed) {
            trigger_write_static(trigger, 1, 0);
        }
    }
    trigger_write_static(0, 2, file);
    trigger_write_dynamic(0, 2, file);
}

/** Marks between the parts of the saved triggers. */
#define TRIGGER_STATES_CHUNK 0x30303030
#define TRIGGERS_CHUNK 0x3030303
#define TAIL_CHUNK 0x6060606

/** Reads a mark and gives up when it is another one. */
#define EXPECT_CHUNK(id, message, line) \
    record_read(&chunk, sizeof(chunk), 1, file); \
    if (chunk != id) { \
        trigger_error(message, line); \
        return; \
    }

/** @brief Reloads TRIGGER.DAT and applies a save's trigger states and dynamic triggers.
 *  @note [asm] DOS 0xa6acf. */
void trigger_load_saved(FILE *file)
{
    TriggerState state;
    Trigger *trigger;
    void *copy;
    unsigned count;
    unsigned i;
    char *buffer;
    char *end;
    char *cursor;
    dword chunk;
    unsigned size;

    trigger_free_all();
    trigger_load_dat();
    EXPECT_CHUNK(TRIGGER_STATES_CHUNK, "Expected trigger chunk id\n", 0x1b0);
    record_read(&count, sizeof(count), 1, file);
    if (count != 0) {
        trace("Reading %d saved triggers\n", count);
        for (i = 0; i < count; i++) {
            record_read(&state, sizeof(state), 1, file);
            trigger = trigger_find_by_id(state.id);
            if (trigger != 0) {
                trigger->enabled = state.enabled;
                trigger->changed = 1;
            } else {
                trace("Couldn't find trigger id %d\n", state.id);
            }
            trace("\xfe");
        }
        trace("\n Read %d triggers.\n", count);
    }
    EXPECT_CHUNK(TAIL_CHUNK, "Tail chunk of trigger states not found.\n", 0x1ce);
    EXPECT_CHUNK(TRIGGERS_CHUNK, "Expected trigger chunk id\n", 0x1d6);
    record_read(&chunk, sizeof(chunk), 1, file);
    if (chunk == 0) {
        EXPECT_CHUNK(TAIL_CHUNK, "Expected immediate tail chunk.\n", 0x1e2);
        trace("Save game data loaded without error.\n");
        return;
    }
    trace("Reading %d bytes.\n", chunk);
    buffer = (char *)mem_alloc(chunk, "tmp", "..\\newobj\\trigger.cpp", 0x1ec);
    record_read(buffer, chunk, 1, file);
    cursor = buffer;
    end = buffer + chunk;
    do {
#if !defined(PLATFORM_DOS)
        cursor = trigger_unpack(cursor, &trigger);
        copy = trigger;
#else
        trigger = (Trigger *)cursor;
        trigger->changed = 0;
        switch (trigger->kind) {
        case TRIGGER_NORMAL:
            size = trigger->payload + TRIGGER_NORMAL_BYTES;
            copy = mem_alloc(size, "trigger", "..\\newobj\\trigger.cpp", 0x1fb);
            memcpy(copy, trigger, size);
            break;
        case TRIGGER_TIMER:
            size = trigger->payload + TRIGGER_TIMER_BYTES;
            copy = mem_alloc(size, "trigger", "..\\newobj\\trigger.cpp", 0x201);
            memcpy(copy, trigger, size);
            break;
        case TRIGGER_PROXIMITY:
            size = trigger->payload + TRIGGER_PROXIMITY_BYTES;
            copy = mem_alloc(size, "trigger", "..\\newobj\\trigger.cpp", 0x207);
            memcpy(copy, trigger, size);
            break;
        case TRIGGER_NEVER:
            size = trigger->payload + TRIGGER_NEVER_BYTES;
            copy = mem_alloc(size, "trigger", "..\\newobj\\trigger.cpp", 0x20d);
            memcpy(copy, trigger, size);
            break;
        default:
            trace("Unknown trigger type %d\n", trigger->kind);
            break;
        }
        cursor = (char *)trigger + size;
#if defined(FIX_1995_BUGS)
        if (trigger->payload > (int)sizeof(AstroCourse)) {      /* the original keeps the addresses of the game that was saved */
            AstroCourse *course = (AstroCourse *)((char *)copy + size - trigger->payload);
            course->restore((char *)(course + 1));
        }
#endif
#endif
        trace("Read dynamic trigger\n");
        g_triggers = lists_append(g_triggers, copy);
    } while (cursor < end);
    EXPECT_CHUNK(TAIL_CHUNK, "Tail chunk of trigger data not found.\n", 0x221);
    mem_free(buffer, "..\\newobj\\trigger.cpp", 0x225);
    trace("Save game data loaded without error.\n");
}

/** @brief Saves the static triggers' states: op 0 starts, op 1 adds `trigger`, op 2 writes them to `file` and frees the buffer.
 *  @note [asm] DOS 0xa6f43. */
void trigger_write_static(Trigger *trigger, int op, FILE *file)
{
    dword marker;

    if (op == 0) {
        g_trigger_states = (TriggerState *)mem_alloc(TRIGGER_BUFFER_SIZE, "trigger", "..\\newobj\\trigger.cpp", 0x235);
        if (g_trigger_states == 0) {
            trigger_fatal("Memory exhausted.", 0x236);
        }
        g_trigger_state_count = 0;
    } else if (op == 1) {
        g_trigger_states[g_trigger_state_count].id = trigger->id;
        g_trigger_states[g_trigger_state_count].enabled = trigger->enabled;
        g_trigger_state_count++;
        if (g_trigger_state_count >= TRIGGER_STATES_MAX) {
            trigger_fatal("STATE_BUFFER_SIZE too small", 0x241);
        }
    } else if (op == 2) {
        marker = TRIGGER_STATES_CHUNK;
        record_write(&marker, sizeof(marker), 1, file);
        record_write(&g_trigger_state_count, sizeof(g_trigger_state_count), 1, file);
        if (g_trigger_state_count > 0) {
            record_write(g_trigger_states, sizeof(TriggerState), g_trigger_state_count, file);
        }
        marker = TAIL_CHUNK;
        record_write(&marker, sizeof(marker), 1, file);
        mem_free(g_trigger_states, "..\\newobj\\trigger.cpp", 0x252);
        g_trigger_states = 0;
        g_trigger_state_count = 0;
    }
}

/** @brief Saves the dynamic triggers: op 0 starts, op 1 adds a copy of `trigger`, op 2 writes them to `file` and frees the buffer.
 *  @note [asm] DOS 0xa711a. */
void trigger_write_dynamic(Trigger *trigger, int op, FILE *file)
{
    int size;
    dword marker;

    if (op == 0) {
        g_trigger_buffer = (char *)mem_alloc(TRIGGER_BUFFER_SIZE, "trigger", "..\\newobj\\trigger.cpp", 0x264);
        if (g_trigger_buffer == 0) {
            trigger_fatal("Memory exhausted.", 0x265);
        }
        g_trigger_buffer_end = g_trigger_buffer;
    } else if (op == 1) {
        switch (trigger->kind) {
        case TRIGGER_NORMAL:
            size = trigger->payload + TRIGGER_NORMAL_BYTES;
            break;
        case TRIGGER_TIMER:
            size = trigger->payload + TRIGGER_TIMER_BYTES;
            break;
        case TRIGGER_PROXIMITY:
            size = trigger->payload + TRIGGER_PROXIMITY_BYTES;
            break;
        case TRIGGER_NEVER:
            size = trigger->payload + TRIGGER_NEVER_BYTES;
            break;
        default:
            trace("Unknown trigger type %d\n", trigger->kind);
            size = 0;
            break;
        }
        if (size != 0) {
#if defined(PLATFORM_DOS)
            memcpy(g_trigger_buffer_end, trigger, size);
#else
            size = trigger_pack(g_trigger_buffer_end, trigger);
#endif
            g_trigger_buffer_end = g_trigger_buffer_end + size;
            if (g_trigger_buffer_end >= g_trigger_buffer + TRIGGER_BUFFER_SIZE) {
                trigger_fatal("DATA_BUFFER_SIZE too small", 0x288);
            }
        }
    } else if (op == 2) {
        marker = TRIGGERS_CHUNK;
        record_write(&marker, sizeof(marker), 1, file);
        marker = g_trigger_buffer_end - g_trigger_buffer;
        record_write(&marker, sizeof(marker), 1, file);
        trace("Writing %d bytes.\n", marker);
        if (marker > 0) {
            record_write(g_trigger_buffer, marker, 1, file);
        }
        marker = TAIL_CHUNK;
        record_write(&marker, sizeof(marker), 1, file);
        mem_free(g_trigger_buffer, "..\\newobj\\trigger.cpp", 0x29e);
        g_trigger_buffer = 0;
        g_trigger_buffer_end = 0;
    }
}

/** @brief Allocates a dynamic trigger of `kind` with `payload` bytes of handler data and adds it to the list.
 *  @note [asm] DOS 0xa73a7. */
Trigger *trigger_create_dynamic(int kind, int payload)
{
    Trigger *trigger;

    trigger = 0;
    switch (kind) {
    case TRIGGER_NORMAL:
        trigger = (Trigger *)mem_alloc(payload + offsetof(Trigger, timer) + sizeof(int), "DynTrggr", "..\\newobj\\trigger.cpp", 0x2ad);
        break;
    case TRIGGER_TIMER:
        trigger = (Trigger *)mem_alloc(payload + offsetof(Trigger, timer) + sizeof(trigger->timer), "DynTrggr", "..\\newobj\\trigger.cpp", 0x2b1);
        break;
    case TRIGGER_PROXIMITY:
        trigger = (Trigger *)mem_alloc(payload + sizeof(Trigger), "DynTrggr", "..\\newobj\\trigger.cpp", 0x2b5);
        break;
    case TRIGGER_NEVER:
        trigger = (Trigger *)mem_alloc(payload + offsetof(Trigger, timer) + sizeof(trigger->never), "DynTrggr", "..\\newobj\\trigger.cpp", 0x2b9);
        break;
    }
    if (trigger) {
        trigger->payload = payload;
        g_triggers = lists_append(g_triggers, trigger);
    }
    return trigger;
}

/** @brief Takes a dynamic trigger out of the list and frees it; static triggers stay.
 *  @note [asm] DOS 0xa74bd. */
void trigger_remove_dynamic(Trigger *trigger)
{
    if (trigger->payload != 0) {
        g_triggers = lists_remove(g_triggers, trigger);
        mem_free(trigger, "..\\newobj\\trigger.cpp", 0x2d0);
    }
}

/** @brief Takes every dynamic trigger out of the list (without freeing it).
 *  @note [asm] DOS 0xa750b. */
void trigger_remove_all_dynamic()
{
    Trigger *trigger;
    ListNode *node;

    if (g_triggers) {
        node = g_triggers;
        while (node) {
            trigger = (Trigger *)node->data;
            if (trigger->payload) {
                node = node->next;
                g_triggers = lists_remove(g_triggers, trigger);
            } else {
                node = node->next;
            }
        }
    }
}

/** @brief Frees the dynamic triggers, TRIGGER.DAT and the list.
 *  @note [asm] DOS 0xa7573. */
void trigger_free_all()
{
    Trigger *trigger;
    ListNode *node;

    if (g_triggers) {
        for (node = g_triggers; node; node = node->next) {
            trigger = (Trigger *)node->data;
            if (trigger->payload) {
                mem_free(trigger, "..\\newobj\\trigger.cpp", 0x2fb);
            }
        }
        if (g_trigger_data) {
            resmgr_free(g_trigger_data);
            g_trigger_data = 0;
        }
        lists_free(g_triggers, 0);
        g_triggers = 0;
    }
}

/** @brief Records when the triggers pause and, when they resume, moves each running timer's next firing on by the pause.
 *  @note [asm] DOS 0xa7611. Only timers with on_mission 0 are moved. */
void trigger_resume_after_pause(char paused)
{
    Trigger *timer;
    Trigger *trigger;
    ListNode *node;
    int elapsed;

    if (paused != g_triggers_paused) {
        if (paused) {
            g_pause_time = g_game_clock;
        } else {
            elapsed = g_game_clock - g_pause_time;
            if (g_triggers == 0) {
                return;
            }
            node = g_triggers;
            while (node) {
                trigger = (Trigger *)node->data;
                if (trigger->enabled && trigger->on_mission == 0 && trigger->kind == TRIGGER_TIMER) {
                    timer = trigger;
                    if (timer->timer.next != 0) {
                        timer->timer.next += elapsed;
                    }
                }
                node = node->next;
            }
        }
        g_triggers_paused = paused;
    }
}

/** @brief Restarts every enabled timer (GENERAL 4): each counts its period again from its next test.
 *  @note [asm] DOS 0xa76c9. */
void trigger_restart_timers()
{
    ListNode *node;
    Trigger *trigger;

    if (g_triggers) {
        node = g_triggers;
        while (node) {
            trigger = (Trigger *)node->data;
            if (trigger->enabled && trigger->kind == TRIGGER_TIMER) {
                trigger->timer.last = 0;
            }
            node = node->next;
        }
    }
}

/* ---- the globals that this module owns ---- */
TriggerTest g_trigger_tests[4] = {(TriggerTest)trigger_test_normal, (TriggerTest)trigger_test_timer,
    (TriggerTest)trigger_test_proximity, (TriggerTest)trigger_test_never};
TriggerState *g_trigger_states;
int g_trigger_state_count;
char *g_trigger_buffer;
char *g_trigger_buffer_end;
char g_triggers_paused;
dword g_pause_time;
ListNode *g_triggers;
char *g_trigger_data;
