/** @file diff.cpp
 *  @brief Object change lookup and save records. */

#include "fatal.h"
#include "fatal.h"
#include "codes.h"
#include "regions.h"
#include "platform.h"
#include "lists.h"
#include "diff.h"
#include "loader.h"
#include "object.h"
#include "results.h"
#include "sprite.h"
#include "trace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "object_codes.h"
#include "awaycurs.h"
#include "awayteam.h"
#include "config.h"
#include "screen.h"
#include "sttng.h"
#include "talk.h"
#include "trigger.h"
#include "util.h"
#define ENTRY_LISTS 4                   /**< entry lists of an object: USE, GET, LOOK, TIMER */

#if defined(PLATFORM_DOS)
#define diff_fatal(message) sttng_fatal_error(EXIT_MESSAGE, (message), config_error_exit_code())
#elif defined(PLATFORM_MAC)
void mac_fatal_error(int code, char *message);  /* 0x176f50 */
#define diff_fatal(message) mac_fatal_error(1, (message))

dword diff_game_clock()
{
    return g_mac_clock_base + (compat_mac_ticks() - g_mac_tick_base) * MAC_TICK_UNITS;
}
#else
#define diff_fatal(message) sttng_fatal_error(EXIT_MESSAGE, (message), 0)
#endif

extern ListNode *g_diff_allocations; /* DOS 0x2115dc, Mac 0x100032b8 */

#if defined(PLATFORM_MAC)
void mac_fatal_error(int code, char *message);
#else
#endif

struct DiffPool {
    int capacity;
    int used;
    byte *data;
};

enum { DIFF_POOL_CAPACITY = 0x5000 };

struct CoreDiff;
struct CreatedDiff;
struct PhaserDiff;
struct StartupDiff;

/** Counter record of a result counter diff (kind 0x20), also 5 words. */
struct CounterDiff {
    CounterDiff *next;    /**< +0x00 */
    int slot;             /**< +0x04: which entry list (0..3: use, get, look, timer) */
    int order;            /**< +0x08: the result's order number */
    int count;            /**< +0x0c: remaining DO WHEN / DO UNTIL count */
    int flag;             /**< +0x10 */
};


enum { MIN_SAVED_OBJECT_ID = 0x10 };                      /* ids below 0x10 are never saved (crew/special) */

/** The saved phaser fields start at +0x10 and store times relative to the game clock. */
struct PhaserDiff : DiffHeader {
    word unused_value;
    byte max_health, health, initial_stun_health, stun_health, stunned, damage_max_setting, gtp_max_setting;
    byte _pad19[3];
    dword recovery_time_offset, heal_time_offset;
};

RECORD_FIELDS(PhaserDiff, DIFF_HEADER_FIELDS "h b10 i2")
typedef char check_sizeof_PhaserDiff[DOS_SIZE(PhaserDiff, 0x24) ? 1 : -1];

/** Creation records contain the initial flags, state and positions. */
struct CreatedDiff : DiffHeader {
    ObjectFlags flags;
    char state;
    byte _pad05;
    short layer, animation, sprite_id;
    int x, y, z, universe_x, universe_y, universe_z;
};

/** Core records extend creation records with the rest of the persistent fields. */
struct CoreDiff : CreatedDiff {
    int unused_value_a, unused_value_b;
    byte screen, exit_cursor, exit_flags, untouched_after_exit_flags;   /**< +0x3f */
    int voice_id, voice_group;
    short voice_subgroup, width, height;
    char name[20], talk[100];
    byte unused_exit_byte_a, unused_exit_byte_b;
    dword region;
    char unused_byte;
    byte walk_type, untouched_after_walk_type[2];   /**< +0xce */
    dword transition;
    short skills;
    short timer;
    byte untouched_after_timer[4];   /**< +0xd8 */
    short unused_short;
    byte _padde[2];
    dword remaining_time;
};

#define CREATED_DIFF_FIELDS DIFF_HEADER_FIELDS "i b2 h3 i6 "
RECORD_FIELDS(CreatedDiff, CREATED_DIFF_FIELDS)
RECORD_FIELDS(CoreDiff, CREATED_DIFF_FIELDS "i2 b4 i2 h3 b120 b2 i b4 i h2 b4 h b2 i")
typedef char check_sizeof_CreatedDiff[DOS_SIZE(CreatedDiff, 0x34) ? 1 : -1];
typedef char check_sizeof_CoreDiff[DOS_SIZE(CoreDiff, 0xe4) ? 1 : -1];

struct StartupDiff : Diff {
    int screen;
    int target;
    byte action;
    byte _pad1d[3];
    int actor;
    int other;
    int x;
    int y;
    short advice_id;
    short advice_timer;
    byte no_walking;
    byte can_call_ship;
    byte events_hidden;
    byte _pad37;
};

RECORD_FIELDS(StartupDiff, DIFF_HEADER_FIELDS "p i2 b4 i4 h2 b4")
RECORD_FIELDS(ScreenDiff, DIFF_HEADER_FIELDS "p i2")
typedef char check_sizeof_StartupDiff[DOS_SIZE(StartupDiff, 0x38) ? 1 : -1];

struct SavedListMember {
    int list_kind;
    dword object_id;
};
RECORD_FIELDS(SavedListMember, "i2")


struct SavedDelayedAction {
    byte kind;
    byte _pad01[3];
    int object_id;
    dword parameters[4];
};
RECORD_FIELDS(SavedDelayedAction, "b4 i5")

typedef char check_sizeof_SavedQueuedAction[sizeof(SavedDelayedAction) == 0x18 ? 1 : -1];
typedef char check_sizeof_QueuedAction[DOS_SIZE(DelayedAction, 0x18) ? 1 : -1];

extern ListNode *g_delayed_actions;   /* DOS 0x2115c8, Mac TOC reference 0x100009b8 */
extern ListNode *g_action_queue; /* DOS 0x2115c4, Mac TOC reference 0x10001480 */
enum { SAVE_WALK_QUEUE = 0x40404040, SAVE_ACTION_QUEUE = 0x04040404 };


class Sprite;
extern int g_away_person;    /* DOS 0x20fda4, Mac TOC reference 0x10000b14 */
#include "sprite_table.h"
#define MAC_TICK_UNITS 5                 /**< 291 clock units a second / 60 Mac ticks */
#define MOST_SCRIPT_STEPS 20             /**< to bring a new sprite to the end of its animation */
#define HALF_OF_256 0x80                 /**< rounds before the shift by 8 */

#if defined(PLATFORM_MAC)
extern byte g_sprite_window[];      /* Mac TOC reference 0x10000308 */
/** The sprite's state flags (bit 4: the animation has reached its first ready frame). */
#define SPRITE_FLAGS(sprite) ((sprite)->state)
#else
class NewwinsWindow;
#define SPRITE_FLAGS(sprite) (sprite)->get_flags()
#endif

/* Defined later in this file, in the original link order. */

/** @brief Reserves bytes in the current diff pool, adding a pool when needed.
 *  @note [asm] DOS 0xabd08, Mac 0x15fd30. Both keep a 12-byte header,
 *  reserve four bytes of headroom and bump the cursor by the requested size.  The tag is not used.
 *  The pool is allocated with the source name diff.cpp: this is the module's first function [asm]. */
void *object_diff_alloc(int bytes, const char *)
{
    DiffPool *pool;
    int offset;

    if (g_diff_allocations == 0 ||
        ((DiffPool *)g_diff_allocations->data)->used + bytes + (int)sizeof(int) >= ((DiffPool *)g_diff_allocations->data)->capacity) {
        pool = (DiffPool *)mem_alloc(DIFF_POOL_CAPACITY + sizeof(DiffPool), "diffpool", "..\\newobj\\diff.cpp", 0x7e);
        if (pool == 0) {
            FATAL_ERROR("Cannot allocated diff pool", "..\\newobj\\diff.cpp", 0x7f);
        }
        pool->capacity = DIFF_POOL_CAPACITY;
        pool->used = 0;
        pool->data = (byte *)(pool + 1);
        g_diff_allocations = lists_push_front(g_diff_allocations, pool);
    } else {
        pool = (DiffPool *)g_diff_allocations->data;
    }
    offset = pool->used;
    pool->used += bytes;
    return pool->data + offset;
}

/** @brief Applies the saved state for this object and clears its dirty flags.
 *  @note [dec] DOS 0xabe0c, Mac 0x15fe48. Both check the creation kind
 *  first and otherwise look for a full core diff. */
void Object::apply_diffs()
{
    if (diff_find(this->id, DIFF_CREATED) != 0) {
        this->diff_apply_phaser();
    } else {
        if (diff_find(this->id, DIFF_CORE) != 0)
            this->diff_apply_core();
    }
    this->dirty = 0;
}

/** @brief Records every change of an object that has to survive a save: core state, result counters and phaser.
 *  @details Objects with an id below 0x10 are never recorded.  Clears the object's dirty bits when done.
 *  @note DOS VA 0xabe6a (170 bytes), Mac 0x15feb4: identical; Mac's `diff_16179c` is DOS `diff_find`. */
void Object::record_diffs()
{
    if (this->id >= MIN_SAVED_OBJECT_ID) {
        if (this->dirty & OBJ_DIRTY_CORE) {
            diff_update_core();              /* marked as changed: update the existing diff */
        } else if (diff_find(this->id, DIFF_CORE) != 0) {
            diff_update_core();              /* has one already */
        } else {
            diff_record_core();              /* first time: create the core diff */
        }
        if (this->dirty & OBJ_DIRTY_COUNTERS)
            save_counters();
        if (this->phaser != 0) {
            if (this->phaser->dirty != 0)
                diff_record_phaser();
        }
        this->dirty = 0;
    }
}

#if !defined(PLATFORM_DOS)
/** The fields of a change record, by its kind (file_layout.h). */
static const char *diff_fields(const Diff *diff)
{
    switch (diff->kind) {
    case DIFF_CORE:    return record_fields((const CoreDiff *)diff);
    case DIFF_CREATED: return record_fields((const CreatedDiff *)diff);
    case DIFF_PHASER:  return record_fields((const PhaserDiff *)diff);
    case DIFF_SCREEN:  return record_fields((const ScreenDiff *)diff);
    case DIFF_STARTUP: return record_fields((const StartupDiff *)diff);
    }
    return 0;
}
#endif

/** @brief Writes the saved clock and the chain's persistent diff records.
 *  @note [dec/asm] DOS 0xabf14, Mac 0x15ff78. The PPC jump table
 *  at 0x10018304 confirms that all five serialized kinds and sizes
 *  agree. Both skip all other kinds and terminate with 0xffffffff. */
void object_write_diff(FILE *file)
{
    Diff *diff;
    int size;
    dword kind = SAVE_MARK_CHANGES;

    record_write(&kind, sizeof(kind), 1, file);
#if !defined(PLATFORM_MAC)
    record_write(&g_game_clock, sizeof(g_game_clock), 1, file);
#else
    dword clock = diff_game_clock();
    record_write(&clock, sizeof(clock), 1, file);
#endif
    if (g_diff_chain == 0) {
        kind = -1;
        record_write(&kind, sizeof(kind), 1, file);
    } else {
        for (diff = g_diff_chain; diff != 0; diff = diff->next) {
            size = 0;
            switch (diff->kind) {
            case DIFF_CORE:    size = DIFF_CORE_BYTES; break;
            case DIFF_CREATED: size = DIFF_CREATED_BYTES; break;
            case DIFF_PHASER:  size = DIFF_PHASER_BYTES; break;
            case DIFF_SCREEN:  size = DIFF_SCREEN_BYTES; break;
            case DIFF_STARTUP: size = DIFF_STARTUP_BYTES; break;
            }
            if (size != 0) {
                trace("Diff file updated for obj %lx.\n", diff->id);
                kind = diff->kind;
                record_write(&kind, sizeof(kind), 1, file);
                record_write_as(diff, size, 1, file, diff_fields(diff));
            }
        }
        kind = -1;
        record_write(&kind, sizeof(kind), 1, file);
    }
}

/** @brief Reads the clock and rebuilds the diff chain in its saved order; stops at the end marker 0xffffffff.
 *  @note [asm] DOS 0xac08c, Mac 0x16011c. Each record is allocated in the diff pool and read in place.  A short read or an unknown
 *  kind ends the chain early (an unknown kind links the previous record again). */
void object_read_diff_chunks(FILE *file)
{
    CoreDiff *core;
    CreatedDiff *created;
    PhaserDiff *phaser;
    ScreenDiff *screen;
    StartupDiff *startup;
    Diff *diff;
    Diff *last;
    dword kind;
    int read;
    dword chunk;

    diff = 0;
    last = 0;
    record_read(&chunk, sizeof(chunk), 1, file);
    if (chunk != SAVE_MARK_CHANGES) {
        trace("Incorrect chunk identifier.\n");
        return;
    }
    record_read(&g_game_clock, sizeof(g_game_clock), 1, file);
    if (g_diff_chain) {
        object_free_diffs();
    }
    for (;;) {
        read = record_read(&kind, sizeof(kind), 1, file);
        if (read == 0) {
            return;
        }
        if (kind == -1) {
            return;
        }
        switch (kind) {
        case DIFF_CORE:
            core = (CoreDiff *)object_diff_alloc(LAYOUT_SPACE(DIFF_CORE_BYTES), "diff_obj");
            read = record_read(core, sizeof(*core), 1, file);
            if (read == 0) {
                return;
            }
            diff = (Diff *)core;
            break;
        case DIFF_CREATED:
            created = (CreatedDiff *)object_diff_alloc(LAYOUT_SPACE(DIFF_CREATED_BYTES), "diff_core");
            read = record_read(created, sizeof(*created), 1, file);
            if (read == 0) {
                return;
            }
            diff = (Diff *)created;
            break;
        case DIFF_PHASER:
            phaser = (PhaserDiff *)object_diff_alloc(LAYOUT_SPACE(DIFF_PHASER_BYTES), "diff_phas");
            read = record_read(phaser, sizeof(*phaser), 1, file);
            if (read == 0) {
                return;
            }
            diff = (Diff *)phaser;
            break;
        case DIFF_SCREEN:
            screen = (ScreenDiff *)object_diff_alloc(LAYOUT_SPACE(DIFF_SCREEN_BYTES), "diff_scrn");
            read = record_read(screen, sizeof(*screen), 1, file);
            if (read == 0) {
                return;
            }
            diff = screen;
            break;
        case DIFF_STARTUP:
            startup = (StartupDiff *)object_diff_alloc(LAYOUT_SPACE(DIFF_STARTUP_BYTES), "diff_start");
            read = record_read(startup, sizeof(*startup), 1, file);
            if (read == 0) {
                return;
            }
            diff = startup;
            break;
        }
        if (last) {
            last->next = diff;
        } else {
            g_diff_chain = diff;
        }
        last = diff;
        diff->next = 0;
    }
}

/** @brief Saves the DO WHEN / DO UNTIL counters of an object's four entry lists as a counter diff (kind 0x20).
 *  @details For each list (use, get, look, timer) and each entry whose result has a counter, writes (slot, order, count, flag) into a
 *  CounterDiff, reusing the one already recorded for that (slot, order).  The return value (the last slot) is never used.
 *  @note DOS VA 0xac2ed (421 bytes), Mac 0x16039c.  Same loops and fields.  DOS traces "Saving result counter diff for object %lx" and
 *  "Result counter for object %lx, order %d -- saved."; Mac traces nothing.
 *  @note [asm] DOS 0xac2ed. The signed byte and short fields load as `mov r,[p+off-3]; sar r,24` and `sar r,16`. */
void Object::save_counters()
{
    CounterDiff *counter;
    Cond **entry;
    ListNode *node;
    ListNode *head;
    int slot;
    Diff *diff;

    trace("Saving result counter diff for object %lx\n", this->id);
    diff = diff_find(this->id, DIFF_COUNTERS);
    if (diff == 0) {
        diff = (Diff *)object_diff_alloc(sizeof(Diff), "Diff");
        diff->id = this->id;
        diff->kind = DIFF_COUNTERS;
        diff->counters = 0;
        object_diff_chain_add(diff);
    }
    for (slot = 0; slot < ENTRY_LISTS; slot++) {
        head = this->entries[slot];
        if (head != 0) {
            for (node = head; node != 0; node = node->next) {
                entry = (Cond **)node->data;
                if (*entry != 0 && (*entry)->counter_used) {
                    counter = object_find_counter(diff, (*entry)->counter2, slot);
                    trace("Result counter for object %lx, order %d -- saved.\n", this->id, (*entry)->counter2);
                    if (counter == 0) {
                        counter = (CounterDiff *)object_diff_alloc(sizeof(CounterDiff), "Counter");
                        counter->next = (CounterDiff *)diff->counters;
                        diff->counters = counter;
                    }
                    counter->count = (*entry)->counter;
                    counter->flag = (*entry)->counter_mode;
                    counter->order = (*entry)->counter2;
                    counter->slot = slot;
                }
            }
        }
    }
}

/** @brief Applies saved DO WHEN and DO UNTIL counts to the object's results.
 *  @note [dec] DOS 0xac492, Mac 0x16050c. Both match by result order and
 *  entry-list slot and restore the same two fields. Watcom 10.0a loads
 *  the order byte directly while the original extracts it from a word. */
void Object::restore_counters()
{
    Diff *diff;
    CounterDiff *counter;
    Cond **entry;
    ListNode *node;
    int slot;

    diff = diff_find(this->id, DIFF_COUNTERS);
    if (diff != 0) {
        for (slot = 0; slot < ENTRY_LISTS; slot++) {
            if (this->entries[slot] != 0) {
                for (node = this->entries[slot]; node != 0; node = node->next) {
                    entry = (Cond **)node->data;
                    if (*entry != 0) {
                        counter = object_find_counter(diff, (*entry)->counter2, slot);
                        if (counter != 0) {
                            trace("Result counter for object %lx, order %d -- applied.\n",
                                  this->id, (*entry)->counter2);
                            (*entry)->counter = counter->count;
                            (*entry)->counter_mode = (sbyte)counter->flag;
                        }
                    }
                }
            }
        }
    }
}

/** @brief Tests whether this object has a result-counter diff.
 *  @note [dec/asm] DOS 0xac599, Mac 0x1605fc. Both return a boolean
 *  from the pointer comparison. */
bool object_has_counter_diff(int id)
{
    if (diff_find(id, DIFF_COUNTERS) != 0)
        return 1;
    return 0;
}

/** @brief Finds the first counter for a result order and entry-list slot.
 *  @note [dec/asm] DOS 0xac5cb, Mac 0x16063c. Both compare order and
 *  then slot as they traverse the counter list. */
CounterDiff *object_find_counter(Diff *diff, int order, int slot)
{
    CounterDiff *counter = (CounterDiff *)diff->counters;
    for (; counter != 0; counter = counter->next) {
        if (counter->order == order && counter->slot == slot)
            return counter;
    }
    return 0;
}

/** @brief Frees the diff allocation list and clears the change chain.
 *  @note [dec] DOS 0xac623, Mac 0x160680. Both perform cleanup when
 *  the chain is nonempty and clear the two globals in the same order. */
void object_free_diffs()
{
    if (g_diff_chain != 0) {
        lists_free(g_diff_allocations, (ListRelease)mem_free);
        g_diff_allocations = 0;
        g_diff_chain = 0;
    }
}

/** @brief Appends a diff to the end of the diff chain.
 *  @details Creates the chain when it is empty.  Traces "Diff list created." / "Diff added.".
 *  @note DOS VA 0xac665 (128 bytes), Mac TrekGame.ppc 0x1606c8.  DOS and Mac differ only in the trace call and the chain's global address. */
void object_diff_chain_add(Diff *d)
{
    Diff *cur;
    Diff *last;
    if (g_diff_chain == 0) {
        trace("Diff list created.\n");
        g_diff_chain = d;
        d->next = 0;
    } else {
        for (cur = g_diff_chain; cur != 0; cur = cur->next)
            last = cur;
        last->next = d;
        d->next = 0;
        trace("Diff added.\n");
    }
}

/** @brief Removes a diff from the chain without freeing it.
 *  @details Traces "Couldn't find diff in chain." when the diff is not in the chain.
 *  @note DOS VA 0xac6e5 (142 bytes), Mac 0x160758.  Same logic; the Mac decompile keeps the previous node in a register-allocated temporary. */
void object_diff_chain_remove(Diff *d)
{
    Diff *cur;
    Diff *prev = 0;
    if (g_diff_chain != 0) {
        if (d == g_diff_chain) {
            g_diff_chain = d->next;
            d->next = 0;
        } else {
            for (cur = g_diff_chain; cur != 0; cur = cur->next) {
                if (cur == d) {
                    prev->next = cur->next;
                    return;
                }
                prev = cur;
            }
            trace("Couldn't find diff in chain.\n");
        }
    }
}

/** Copies the fields of a CreatedDiff, which a CoreDiff starts with, from the object. */
#define SAVE_CREATED_FIELDS() \
  diff->id = this->id; \
  diff->flags.packed = this->flags.packed; \
  diff->state = this->state; \
  diff->layer = this->layer; \
  diff->animation = this->anim; \
  diff->sprite_id = this->spriteId; \
  diff->x = this->x; \
  diff->y = this->y; \
  diff->z = this->z; \
  diff->universe_x = this->universe.x; \
  diff->universe_y = this->universe.y; \
  diff->universe_z = this->universe.z

/** @brief Records an object's initial persistent state.
 *  @note [dec] DOS 0xac773, Mac 0x1607f8. Both reuse an existing
 *  creation diff and store the same fields. Their fatal-error interfaces differ. */
void Object::diff_record_core()
{
    CreatedDiff *diff = 0;

    diff = (CreatedDiff *)diff_find(this->id, DIFF_CREATED);
    if (diff == 0) {
        diff = (CreatedDiff *)object_diff_alloc(sizeof(CreatedDiff), "Diff");
        if (diff == 0) {
            FATAL_ERROR("Not enough memory for differentials\n", "..\\newobj\\diff.cpp", 0x222);
        }
        object_diff_chain_add((Diff *)diff);
    }
    diff->kind = DIFF_CREATED;
    SAVE_CREATED_FIELDS();
}

/** @brief Replaces a creation record with the object's full saved state.
 *  @note [dec/asm] DOS 0xac8ab, Mac 0x160904. Both remove any creation
 *  diff, copy the full state into a core diff and subtract engine time
 *  from the signed timer. Mac uses its Toolbox clock and fatal-error entry point.
 *  @note [asm] Watcom 10.0a uses a sign-extending timer load; the DOS
 *  original loads the timer and skills together, then shifts. */
void Object::diff_update_core()
{
    CoreDiff *diff = 0;
    Diff *created = 0;

    created = diff_find(this->id, DIFF_CREATED);
    if (created != 0) {
        object_diff_chain_remove(created);
        created->value = 0;
    }
    diff = (CoreDiff *)diff_find(this->id, DIFF_CORE);
    if (diff == 0) {
        diff = (CoreDiff *)object_diff_alloc(sizeof(CoreDiff), "Diff");
        if (diff == 0) {
            FATAL_ERROR("Not enough memory for differentials\n", "..\\newobj\\diff.cpp", 0x25c);
        }
        object_diff_chain_add((Diff *)diff);
    }
    diff->kind = DIFF_CORE;
    SAVE_CREATED_FIELDS();
    diff->unused_value_a = this->unused_value_a;
    diff->unused_value_b = this->unused_value_b;
    diff->screen = this->screen;
    diff->exit_cursor = this->exitCursor;
    diff->exit_flags = this->exitFlags;
    diff->voice_id = this->voiceId;
    diff->voice_group = this->voiceGroup;
    diff->voice_subgroup = this->voiceSubgroup;
    diff->width = this->width;
    diff->height = this->height;
    strcpy(diff->name, this->name);
    memcpy(diff->talk, this->talk, sizeof(diff->talk));
    diff->unused_exit_byte_a = this->unused_exit_byte_a;
    diff->unused_exit_byte_b = this->unused_exit_byte_b;
    diff->region = this->region;
    diff->unused_byte = this->unused_byte;
    diff->walk_type = this->walkType;
    diff->transition = this->transition;
    diff->skills = this->skills;
    diff->timer = this->timer;
    diff->unused_short = this->unused_short;
    diff->remaining_time = this->timer - diff_game_clock();
}

/** Copies the core record of a save into the object. */
#define RESTORE_CORE() \
  this->timerDeadline = diff->remaining_time + diff_game_clock(); \
  this->screen = diff->screen; \
  this->exitCursor = diff->exit_cursor; \
  this->exitFlags = diff->exit_flags; \
  this->width = diff->width; \
  this->height = diff->height; \
  this->x = diff->x; \
  this->y = diff->y; \
  this->z = diff->z; \
  this->universe.x = diff->universe_x; \
  this->universe.y = diff->universe_y; \
  this->universe.z = diff->universe_z; \
  this->layer = diff->layer; \
  this->anim = diff->animation; \
  this->spriteId = diff->sprite_id; \
  this->region = diff->region; \
  this->flags.packed = diff->flags.packed; \
  this->state = diff->state; \
  this->unused_byte = diff->unused_byte; \
  this->walkType = diff->walk_type; \
  memcpy(this->name, diff->name, sizeof(this->name)); \
  this->transition = diff->transition; \
  this->skills = diff->skills; \
  this->timer = diff->timer; \
  this->timerDeadline = diff->remaining_time + diff_game_clock(); \
  memcpy(this->talk, diff->talk, sizeof(this->talk)); \
  this->unused_value_a = diff->unused_value_a; \
  this->unused_value_b = diff->unused_value_b; \
  this->voiceId = diff->voice_id; \
  this->voiceGroup = diff->voice_group; \
  this->voiceSubgroup = diff->voice_subgroup; \
  this->unused_exit_byte_a = diff->unused_exit_byte_a; \
  this->unused_exit_byte_b = diff->unused_exit_byte_b; \
  this->unused_short = diff->unused_short

/** @brief Applies a full core diff to a loaded object.
 *  @note [dec/asm] DOS 0xacb8c, Mac 0x160b30. Both restore the same
 *  fields, copy 20 name bytes and 100 talk bytes, and rebase the timer
 *  twice before applying the phaser diff.
 *  @note [asm] Watcom 10.0a uses a direct byte load for the field at +0xcc. */
void Object::diff_apply_core()
{
    CoreDiff *diff = (CoreDiff *)diff_find(this->id, DIFF_CORE);

    if (this != 0 && diff != 0) {
        RESTORE_CORE();
        this->diff_apply_screen();
    }
}

/** @brief Restores an object's core fields, followed by its saved phaser reactions.
 *  @note [dec] DOS 0xacdde, Mac 0x160d08. The flags and adjacent short
 *  occupy the same byte offsets in each build's native byte order. Both
 *  restore the remaining timer against the current game clock. */
void Object::diff_apply_phaser()
{
    CoreDiff *diff = (CoreDiff *)diff_find(this->id, DIFF_CORE);

    if (this != 0 && diff != 0) {
        this->flags.packed = diff->flags.packed;
        this->state = diff->state;
        this->layer = diff->layer;
        this->anim = diff->animation;
        this->spriteId = diff->sprite_id;
        this->x = diff->x;
        this->y = diff->y;
        this->z = diff->z;
        this->universe.x = diff->universe_x;
        this->universe.y = diff->universe_y;
        this->universe.z = diff->universe_z;
        this->timer = diff->timer;
        this->timerDeadline = diff->remaining_time + diff_game_clock();
        this->diff_apply_screen();
    }
}

/** @brief Records phaser reactions, storing timers as offsets from engine time.
 *  @note [dec] DOS 0xaced6, Mac 0x160df8. Both append a new record only
 *  when lookup fails, then write the same fields and clear the dirty flag.
 *  Their clock sources and fatal-error interfaces differ. */
void Object::diff_record_phaser()
{
    PhaserDiff *diff;

    if (this != 0 && this->phaser != 0) {
        diff = (PhaserDiff *)diff_find(this->id, DIFF_PHASER);
        if (diff == 0) {
            diff = (PhaserDiff *)object_diff_alloc(sizeof(PhaserDiff), "Diff Phaser");
            if (diff == 0) {
                FATAL_ERROR("Not enough memory for phaser differentials\n", "..\\newobj\\diff.cpp", 0x316);
            }
            object_diff_chain_add((Diff *)diff);
        }
        diff->kind = DIFF_PHASER;
        diff->id = this->id;
        diff->unused_value = this->phaser->unused_value;
        diff->max_health = this->phaser->max_health;
        diff->health = this->phaser->health;
        diff->initial_stun_health = this->phaser->initial_stun_health;
        diff->stun_health = this->phaser->stun_health;
        diff->stunned = this->phaser->stunned;
        diff->damage_max_setting = this->phaser->damage_max_setting;
        diff->gtp_max_setting = this->phaser->gtp_max_setting;
        diff->recovery_time_offset = this->phaser->last_recovery_time - diff_game_clock();
        diff->heal_time_offset = this->phaser->last_heal_time - diff_game_clock();
        this->phaser->dirty = 0;
    }
}

/** @brief Restores an object's saved phaser reactions and rebases their timers.
 *  @note [dec] DOS 0xad042, Mac 0x160f94. Both copy the same reaction
 *  fields and add the current engine time independently to both timers.
 *  Mac derives engine time from the Toolbox clock. */
void Object::diff_apply_screen()
{
    PhaserDiff *diff;

    if (this != 0 && this->phaser != 0) {
        diff = (PhaserDiff *)diff_find(this->id, DIFF_PHASER);
        if (diff == 0)
            return;
        this->phaser->unused_value = diff->unused_value;
        this->phaser->max_health = diff->max_health;
        this->phaser->health = diff->health;
        this->phaser->initial_stun_health = diff->initial_stun_health;
        this->phaser->stun_health = diff->stun_health;
        this->phaser->stunned = diff->stunned;
        this->phaser->damage_max_setting = diff->damage_max_setting;
        this->phaser->gtp_max_setting = diff->gtp_max_setting;
        this->phaser->last_recovery_time = diff->recovery_time_offset + diff_game_clock();
        this->phaser->last_heal_time = diff->heal_time_offset + diff_game_clock();
        this->phaser->dirty = 0;
    }
}

/** @brief Tells how an object's recorded screen move relates to a screen.
 *  @return -1 if the object was moved away from @p screen, 1 if it was moved to it, otherwise 0
 *  (also when no change chain exists).
 *  @note [asm] DOS 0xad13a (110 bytes). No caller in STTNG.OVL: dead code kept for the module layout. */
int diff_screen_move_direction(int object_id, int screen)
{
    ScreenDiff *diff;

    if (g_diff_chain == 0)
        return 0;
    diff = (ScreenDiff *)diff_find(object_id, DIFF_SCREEN);
    if (diff != 0) {
        if (diff->original_screen == screen)
            return -1;
        if (diff->screen == screen)
            return 1;
    }
    return 0;
}

/** @brief Removes the object's screen diff from the change chain.
 *  @note [dec] DOS 0xad1a8, Mac 0x1610c8. Both check the chain before
 *  looking up the screen diff. The global address differs by build. */
void diff_remove_screen(int object_id)
{
    Diff *diff;

    if (g_diff_chain != 0) {
        diff = diff_find(object_id, DIFF_SCREEN);
        if (diff != 0)
            object_diff_chain_remove(diff);
    }
}

/** @brief Returns the next object moved to the given screen and world.
 *  @note [dec] DOS 0xad1e7, Mac 0x16111c. Both keep a traversal cursor,
 *  reset it on a screen change, and return -1 when traversal ends.
 *  Mac implements the static initializers explicitly.
 *  @note [asm] Watcom 10.0a loads the end flag with movzx before testing
 *  it. The DOS original compares the flag in memory. */
dword diff_add_object_to_screen(int screen, int world)
{
    static Diff *cursor = 0;
    static int last_screen = -1;
    static byte exhausted = 0;
    Diff *diff = 0;
    ScreenDiff *entry;

    if (screen != last_screen)
        cursor = 0;
    last_screen = screen;
    if (g_diff_chain == 0)
        return -1;
    if (cursor == 0) {
        if (exhausted) {
            exhausted = 0;
            return -1;
        }
        cursor = g_diff_chain;
    }
    for (diff = cursor; diff != 0; diff = diff->next) {
        entry = (ScreenDiff *)diff;
        if (diff->kind == DIFF_SCREEN && entry->screen == screen && entry->world == world) {
            cursor = diff->next;
            if (cursor == 0)
                exhausted = 1;
            trace("Adding object %lx to screen %d\n", entry->id, screen);
            return entry->id;
        }
    }
    cursor = 0;
    exhausted = 0;
    return -1;
}

/** @brief Records an object's new screen, or removes a diff when it returns.
 *  @note [dec] DOS 0xad301, Mac 0x161294. Both retain the original
 *  screen and only drop the diff on return for object IDs above 0xf.
 *  Mac omits the DOS debug messages.
 *  @note [asm] The DOS original initializes extra stack slots and
 *  special-cases -1 before sign-extending the screen byte. */
void Object::diff_record_screen_move(int screen)
{
    ScreenDiff *diff = 0;
    ScreenDiff *unused_1 = 0;
    ScreenDiff *unused_2 = 0;

    diff = (ScreenDiff *)diff_find(this->id, DIFF_SCREEN);
    if (diff == 0) {
        diff = (ScreenDiff *)object_diff_alloc(sizeof(ScreenDiff), "DiffScrn");
        if (this->screen == -1) {
            diff->original_screen = -1;
        } else {
            diff->original_screen = this->screen;
        }
        diff->screen = screen;
        diff->world = g_vmstate->world;
        diff->id = this->id;
        diff->kind = DIFF_SCREEN;
        object_diff_chain_add(diff);
    } else {
        if (diff->original_screen == screen && diff->world == g_vmstate->world && (int)diff->id >= CREW_ID_LIMIT) {
            object_diff_chain_remove(diff);
            trace("Removing object %lx from screen %d\n", diff->id, screen);
            return;
        }
        diff->screen = screen;
        diff->world = g_vmstate->world;
    }
    trace("Saving object %lx to screen %d\n", diff->id, screen);
}

/** @brief Records startup changes, retaining defaults for fields set to -1.
 *  @note [dec] DOS 0xad435, Mac 0x1613dc. Both seed a new diff
 *  from the world screen table before applying the caller's overrides.
 *  Their fatal-error interfaces differ.
 *  @note [asm] Watcom uses different stack slots and narrow loads to
 *  check the -1 sentinels. The DOS original shifts wider loads. */
void diff_record_startup(ScreenStartup *startup)
{
    WorldScreen *entry;
    StartupDiff *diff;
    ListNode *node;
    ScreenStartup *defaults;

    diff = (StartupDiff *)diff_find(startup->screen, DIFF_STARTUP);
    if (diff == 0) {
        diff = (StartupDiff *)object_diff_alloc(sizeof(StartupDiff), "DiffSS");
        if (diff == 0) {
            FATAL_ERROR("No memory for diff", "..\\newobj\\diff.cpp", 0x3f9);
        }
        diff->id = startup->screen;
        diff->kind = DIFF_STARTUP;
        defaults = 0;
        for (node = g_world_screens; node != 0; node = node->next) {
            entry = (WorldScreen *)node->data;
            if (startup->screen == entry->screen) {
                defaults = &entry->startup;
                break;
            }
        }
        if (defaults != 0) {
            diff->screen = defaults->screen;
            diff->target = defaults->target;
            diff->action = defaults->action;
            diff->actor = defaults->actor;
            diff->other = defaults->other;
            diff->x = defaults->x;
            diff->y = defaults->y;
            diff->advice_id = defaults->advice_id;
            diff->advice_timer = defaults->advice_timer;
            diff->no_walking = defaults->no_walking;
            diff->can_call_ship = defaults->can_call_ship;
            diff->events_hidden = defaults->events_hidden;
        } else {
            diff->advice_id = -1;
            diff->advice_timer = -1;
            diff->no_walking = 0;
            diff->can_call_ship = 0;
            diff->events_hidden = 0;
        }
        object_diff_chain_add(diff);
    }
    diff->world = g_vmstate->world;
    diff->screen = startup->screen;
    diff->target = startup->target;
    diff->action = startup->action;
    diff->actor = startup->actor;
    diff->other = startup->other;
    diff->x = startup->x;
    diff->y = startup->y;
    if (startup->advice_id != -1)
        diff->advice_id = startup->advice_id;
    if (startup->advice_timer != -1)
        diff->advice_timer = startup->advice_timer;
    if ((signed char)startup->no_walking != -1)
        diff->no_walking = startup->no_walking;
    if (startup->can_call_ship != -1)
        diff->can_call_ship = startup->can_call_ship;
    if (startup->events_hidden != -1)
        diff->events_hidden = startup->events_hidden;
}

/** @brief Restores any startup changes for the screen being entered.
 *  @note [dec] DOS 0xad6d4, Mac 0x161608. Both copy the same fields and
 *  narrow the saved screen ID from 32 bits to 16 bits. */
void diff_apply_startup(ScreenStartup *startup)
{
    StartupDiff *diff = (StartupDiff *)diff_find(startup->screen, DIFF_STARTUP);

    if (diff != 0) {
        startup->screen = diff->screen;
        startup->target = diff->target;
        startup->action = diff->action;
        startup->actor = diff->actor;
        startup->other = diff->other;
        startup->x = diff->x;
        startup->y = diff->y;
        startup->advice_id = diff->advice_id;
        startup->advice_timer = diff->advice_timer;
        startup->no_walking = diff->no_walking;
        startup->can_call_ship = diff->can_call_ship;
        startup->events_hidden = diff->events_hidden;
    }
}

/** @brief Tests whether an object has a creation or core-state diff.
 *  @note [dec] DOS 0xad79a, Mac 0x1616b0. Both test creation first and
 *  only look for a core-state diff when there is no creation diff. */
bool diff_object_has_any(int object_id)
{
    if (diff_find(object_id, DIFF_CREATED) != 0)
        return 1;
    if (diff_find(object_id, DIFF_CORE) != 0)
        return 1;
    return 0;
}

/** @brief Returns the object's saved screen in this world, or -1.
 *  @note [dec] DOS 0xad7e4, Mac 0x161714. Both read the screen at +0x14. */
int diff_find_screen(int object_id)
{
    Diff *diff = diff_find(object_id, DIFF_SCREEN);
    if (diff != 0)
        return ((ScreenDiff *)diff)->screen;
    return -1;
}

/** @brief Looks up a screen's startup diff in the current world.
 *  @note [asm] DOS 0xad823 returns the low address byte in AL, which
 *  its callers test directly. Mac 0x161760 returns a canonical non-null
 *  test. Preserve the observable DOS result for addresses ending in 00. */
byte diff_find_startup(int screen)
{
#if defined(PLATFORM_DOS)
    return (dword)diff_find(screen, DIFF_STARTUP);
#else
    return diff_find(screen, DIFF_STARTUP) != 0;
#endif
}

/** @brief Finds the first diff matching the ID and kind.
 *  @note [asm] DOS 0xad84a, Mac 0x16179c. The Mac jump table at 0x100185b4
 *  selects the same kinds as the DOS branches. Both require the current
 *  world to match for screen and startup records. */
Diff *diff_find(int object_id, int kind)
{
    Diff *diff = 0;

    if (g_diff_chain == 0)
        return 0;
    for (diff = g_diff_chain; diff != 0; diff = diff->next) {
        switch (diff->kind) {
        case DIFF_CREATED:
        case DIFF_CORE:
        case DIFF_PHASER:
        case DIFF_COUNTERS:
            if (diff->kind == kind && diff->id == object_id)
                return diff;
            break;
        case DIFF_SCREEN:
        case DIFF_STARTUP:
            if (diff->kind == kind && diff->id == object_id) {
                if (diff->world == g_vmstate->world)
                    return diff;
            }
            break;
        }
    }
    return 0;
}

/** Saves the people of a list, each with what changed of him, and an end mark. */
#define SAVE_PEOPLE(list) \
  for (node = (list); node != 0; node = node->next) { \
      ((Object *)(WorldScreen *)node->data)->diff_write_chain(&record); \
      record_write(&record, sizeof(record), 1, file); \
  } \
  record.id = -1; \
  record_write(&record, sizeof(record), 1, file)

/** @brief Writes the object and world state for save-game block 6.
 *  @note [dec] DOS 0xad94e, Mac 0x161858. The block order, markers,
 *  native record layouts and write lengths agree in both builds.
 *  The crew record buffer starts zeroed so reserved bytes have a
 *  deterministic value where the original leaves them unspecified. */
void diff_save(FILE *file)
{
    char *line;
    CoreDiff record;
    ListNode *node;
    dword tag;
    int value;

    object_save_all_diffs();
    object_write_diff(file);
    tag = SAVE_MARK_WORLD;
    record_write(&tag, sizeof(tag), 1, file);
    record_write(&g_vmstate->flag0, 1, 1, file);
    record_write(&g_vmstate->phaserSetting, sizeof(g_vmstate->phaserSetting), 1, file);
    record_write(&g_vmstate->selectedId, sizeof(g_vmstate->selectedId), 1, file);
    record_write(&g_vmstate->teamLeadId, sizeof(g_vmstate->teamLeadId), 1, file);
    record_write(&g_vmstate->screen, sizeof(g_vmstate->screen), 1, file);
    record_write(&g_vmstate->world, sizeof(g_vmstate->world), 1, file);
    record_write(&g_vmstate->nextEntrance, sizeof(g_vmstate->nextEntrance), 1, file);
    record_write(&g_vmstate->entrance, sizeof(g_vmstate->entrance), 1, file);
    record_write(&g_vmstate->beamScreen, sizeof(g_vmstate->beamScreen), 1, file);
    record_write(&g_vmstate->beamWorld, sizeof(g_vmstate->beamWorld), 1, file);
    record_write(&g_vmstate->beamEntrance, sizeof(g_vmstate->beamEntrance), 1, file);
    diff_write_lists(file);

    tag = SAVE_MARK_CREW;
    record_write(&tag, sizeof(tag), 1, file);
    SAVE_PEOPLE(g_vmstate->awayTeam);
    SAVE_PEOPLE(g_vmstate->stunnedCrew);
    SAVE_PEOPLE(g_vmstate->lists[L_ORIGINAL_TEAM]);

    tag = SAVE_MARK_LISTS;
    record_write(&tag, sizeof(tag), 1, file);
    diff_write_list_member(file, g_vmstate->crewAboard, SAVED_CREW_ABOARD);
    diff_write_list_member(file, g_vmstate->lists[L_INVENTORY], SAVED_INVENTORY);
    diff_write_list_member(file, g_vmstate->lists[L_SHIP_INVENTORY], SAVED_SHIP_INVENTORY);
    diff_write_list_member(file, g_vmstate->lists[L_ACTION_SQUARES], SAVED_ACTION_SQUARES);
    diff_write_list_member(file, g_vmstate->lists[L_STUNNED], SAVED_STUNNED);
    diff_write_list_member(file, g_vmstate->lists[L_ON_SCREEN], SAVED_ON_SCREEN);
    diff_write_list_member(file, g_vmstate->lists[L_SHIP_VOICED], SAVED_SHIP_VOICED);
    diff_write_list_member(file, g_vmstate->lists[L_NEVER_FILLED], SAVED_NEVER_FILLED);
    diff_write_list_member(file, g_vmstate->lists[L_SPRITES], SAVED_SPRITES);
    diff_write_list_member(file, g_vmstate->lists[L_SCALED], SAVED_SCALED);
    diff_write_list_member(file, g_vmstate->lists[L_TIMED], SAVED_TIMED);
    diff_write_list_member(file, g_vmstate->lists[L_UNUSED_AC], SAVED_UNUSED_AC);
    diff_write_list_member(file, g_vmstate->beamQueue, SAVED_BEAM_QUEUE);
    diff_write_list_member(file, g_vmstate->unused_list, SAVED_UNUSED_LIST);
    diff_write_list_member(file, 0, SAVED_LISTS_END);
    record_write(&g_vmstate->unused_kind, 1, 1, file);
    record_write(&g_vmstate->unused_id, sizeof(g_vmstate->unused_id), 1, file);
    record_write(g_vmstate->unused_ids, sizeof(g_vmstate->unused_ids), 1, file);
    record_write(&g_vmstate->unused_action.kind, 1, 1, file);
    if (g_vmstate->unused_action.object != 0)
        value = g_vmstate->unused_action.object->id;
    else
        value = -1;
    record_write(&value, sizeof(value), 1, file);
    record_write(&g_vmstate->unused_action.parameters[1], sizeof(g_vmstate->unused_action.parameters[1]), 1, file);
    record_write(&g_vmstate->unused_action.parameters[0], sizeof(g_vmstate->unused_action.parameters[0]), 1, file);
    record_write(&g_vmstate->unused_action.parameters[2], 2 * sizeof(dword), 1, file);
    record_write(&g_vmstate->hintLevel, sizeof(g_vmstate->hintLevel), 1, file);
    trigger_save(file);
    for (node = g_vmstate->textLog; node != 0; node = node->next) {
        line = (char *)(WorldScreen *)node->data;
        value = strlen(line) + 1;
        record_write(&value, sizeof(value), 1, file);
        record_write(line, value, 1, file);
    }
    value = -1;
    record_write(&value, sizeof(value), 1, file);
}

/** @brief Writes the object IDs in a save list, with a leading marker for kind 0x11.
 *  @note [dec] DOS 0xadf3d, Mac 0x161e78. Both write the same two words per
 *  record. The Mac trace call at 0x196ee0 is a stub. */
void diff_write_list_member(FILE *file, ListNode *node, int list_kind)
{
    SavedListMember record;

    if (list_kind == SAVED_LISTS_END) {
        record.list_kind = list_kind;
        record.object_id = -1;
        record_write(&record, sizeof(record), 1, file);
    }
    if (node != 0) {
        for (; node != 0; node = node->next) {
            record.list_kind = list_kind;
            record.object_id = ((Object *)(WorldScreen *)node->data)->id;
            trace("Writing list member %lx\n", record.object_id);
            record_write(&record, sizeof(record), 1, file);
        }
    }
    return;
}

/** @brief Clears the live object lists before loading a save.
 *  @note [dec] DOS 0xadfc6, Mac 0x161f40. Both discard the same lists,
 *  unload carried objects after notifying the away team and unlink
 *  stunned objects before unloading them. */
void diff_unload_before_load()
{
    ListNode *node;

    lists_free(g_vmstate->crewAboard, 0);
    g_vmstate->crewAboard = 0;
    lists_free(g_vmstate->awayTeam, 0);
    g_vmstate->awayTeam = 0;
    lists_free(g_vmstate->stunnedCrew, 0);
    g_vmstate->stunnedCrew = 0;
    for (node = g_vmstate->lists[L_INVENTORY]; node != 0; node = node->next) {
        awayteam_inventory_remove(((Object *)(WorldScreen *)node->data)->id);
        ((Object *)(WorldScreen *)node->data)->unload();
    }
    lists_free(g_vmstate->lists[L_INVENTORY], 0);
    g_vmstate->lists[L_INVENTORY] = 0;
    lists_free(g_vmstate->lists[L_SHIP_INVENTORY], 0);
    g_vmstate->lists[L_SHIP_INVENTORY] = 0;
    while (g_vmstate->lists[L_STUNNED] != 0) {
        Object *object = (Object *)g_vmstate->lists[L_STUNNED]->data;
        g_vmstate->lists[L_STUNNED] = lists_remove(g_vmstate->lists[L_STUNNED], object);
        object->unload();
    }
    lists_free(g_vmstate->lists[L_ON_SCREEN], 0);
    g_vmstate->lists[L_ON_SCREEN] = 0;
    lists_free(g_vmstate->lists[L_SHIP_VOICED], 0);
    g_vmstate->lists[L_SHIP_VOICED] = 0;
    lists_free(g_vmstate->lists[L_NEVER_FILLED], 0);
    g_vmstate->lists[L_NEVER_FILLED] = 0;
    lists_free(g_vmstate->lists[L_ACTION_SQUARES], 0);
    g_vmstate->lists[L_ACTION_SQUARES] = 0;
    lists_free(g_vmstate->lists[L_SPRITES], 0);
    g_vmstate->lists[L_SPRITES] = 0;
    lists_free(g_vmstate->lists[L_SCALED], 0);
    g_vmstate->lists[L_SCALED] = 0;
    lists_free(g_vmstate->lists[L_ORIGINAL_TEAM], 0);
    g_vmstate->lists[L_ORIGINAL_TEAM] = 0;
    lists_free(g_vmstate->lists[L_TIMED], 0);
    g_vmstate->lists[L_TIMED] = 0;
    lists_free(g_vmstate->lists[L_UNUSED_AC], 0);
    g_vmstate->lists[L_UNUSED_AC] = 0;
    lists_free(g_vmstate->beamQueue, 0);
    g_vmstate->beamQueue = 0;
    lists_free(g_vmstate->unused_list, 0);
    g_vmstate->unused_list = 0;
}

/** Loads what SAVE_PEOPLE wrote. */
#define LOAD_PEOPLE(list) \
  do { \
      n = record_read(&record, sizeof(record), 1, file); \
      if (record.id != -1) { \
          object = object_find(record.id); \
          if (object != 0) { \
              if (!lists_find_node((list), object)) { \
                  (list) = lists_append((list), object); \
              } \
              object->diff_read_lists(&record); \
              object->diff_apply_screen(); \
          } \
      } \
  } while (record.id != -1 && n == 1)

/** @brief Restores save-game block 6 (the world state) and rebuilds the away-team presentation: frees the screen's sprites and
 *  objects, reads the object diffs, the world state block, the crew lists and object lists, reloads the saved screen, re-creates
 *  the sprites of stunned crew members, then restores the triggers and the talk log.
 *  @note [asm] DOS 0xae294, Mac 0x1621f4.  Byte-identical rewrite against the DOS disassembly: the original checks only the
 *  chunk tags; reads are not checked.  A stunned-crew list node whose data is 0 is never advanced past (the original loops).
 *  The Mac build writes the sprite fields inline where DOS calls the sprite functions (the `#if` spans). */
void diff_load(FILE *file)
{
    int world;
    SavedListMember member;
    CoreDiff record;
    Object *object;
    ListNode *node;
    dword selected;
    unsigned n;
    dword value;
    char *line;

    object = 0;
    for (node = g_vmstate->awayTeam; node != 0; node = node->next) {
        object = (Object *)node->data;
        if (object->sprite != 0 && object->spriteKind == GAME_SPRITE) {
            if (object->sprite->has_path()) {
                object->queue_op(QUEUE_FLUSH);
            }
        }
    }
    screen_free_sprites(g_vmstate->awayTeam);
    screen_free_sprites(g_vmstate->stunnedCrew);
    diff_unload_before_load();
    object_unload_all();
    object_read_diff_chunks(file);
    record_read(&n, sizeof(n), 1, file);
    if (n != SAVE_MARK_WORLD) {
        trace("Didn't find correct chunk id.\n");
        return;
    }
    record_read(&g_vmstate->flag0, 1, 1, file);
    record_read(&g_vmstate->phaserSetting, sizeof(g_vmstate->phaserSetting), 1, file);
    record_read(&selected, sizeof(selected), 1, file);
    g_vmstate->selectedId = -1;
    g_vmstate->selected = 0;
    record_read(&g_vmstate->teamLeadId, sizeof(g_vmstate->teamLeadId), 1, file);
    record_read(&g_vmstate->screen, sizeof(g_vmstate->screen), 1, file);
    record_read(&g_vmstate->world, sizeof(g_vmstate->world), 1, file);
    record_read(&g_vmstate->nextEntrance, sizeof(g_vmstate->nextEntrance), 1, file);
    record_read(&g_vmstate->entrance, sizeof(g_vmstate->entrance), 1, file);
    record_read(&g_vmstate->beamScreen, sizeof(g_vmstate->beamScreen), 1, file);
    record_read(&g_vmstate->beamWorld, sizeof(g_vmstate->beamWorld), 1, file);
    record_read(&g_vmstate->beamEntrance, sizeof(g_vmstate->beamEntrance), 1, file);
    if (g_vmstate->phaser_map != 0) {
        mem_free(g_vmstate->phaser_map, "..\\newobj\\diff.cpp", 0x5e9);
    }
    g_vmstate->phaser_map = loader_load_phaser_map(0);
    if (g_vmstate->teamLeadId != -1 && g_vmstate->world < LAST_AWAY_WORLD + 1) {
        g_vmstate->teamLead = object_find(g_vmstate->teamLeadId);
    } else {
        g_vmstate->teamLead = 0;
    }
    load_screen(g_vmstate->screen, 1);
    diff_fix_list_pointers(file);
    g_vmstate->selectedId = selected;
    if (selected != -1 && g_vmstate->world < LAST_AWAY_WORLD + 1) {
        g_vmstate->selected = object_find(selected);
    } else {
        g_vmstate->selected = 0;
    }
    if (g_vmstate->selected != 0) {
        g_vmstate->awayTeam = lists_append(g_vmstate->awayTeam, g_vmstate->selected);
    }
    g_away_person = selected;
    record_read(&n, sizeof(n), 1, file);
    if (n != SAVE_MARK_CREW) {
        trace("Didn't find correct chunk id.\n");
        return;
    }
    LOAD_PEOPLE(g_vmstate->awayTeam);
    LOAD_PEOPLE(g_vmstate->stunnedCrew);
    LOAD_PEOPLE(g_vmstate->lists[L_ORIGINAL_TEAM]);
    record_read(&n, sizeof(n), 1, file);
    if (n != SAVE_MARK_LISTS) {
        trace("Didn't find correct chunk id.\n");
        return;
    }
    do {
        n = record_read(&member, sizeof(member), 1, file);
        if (member.object_id != -1) {
            if (member.list_kind == 0) {
                world = g_vmstate->world;
                g_vmstate->world = -1;
            }
            object = object_load(member.object_id);
            if (member.list_kind == 0) {
                g_vmstate->world = world;
            }
            if (object != 0) {
                switch (member.list_kind) {
                case SAVED_CREW_ABOARD:
                    if (!lists_find_node(g_vmstate->crewAboard, object)) {
                        g_vmstate->crewAboard = lists_append(g_vmstate->crewAboard, object);
                    }
                    object->screen = -1;
                    break;
                case SAVED_INVENTORY:
                    if (!lists_find_node(g_vmstate->lists[L_INVENTORY], object)) {
                        g_vmstate->lists[L_INVENTORY] = lists_append(g_vmstate->lists[L_INVENTORY], object);
                        object->flags.packed |= OBJ_CARRIED;
                        if (object->id != OBJECT_COMMUNICATOR) {
                            awayteam_inventory_add(object->id);
                        }
                        object->x = -1;
                        object->y = -1;
                    }
                    break;
                case SAVED_SHIP_INVENTORY:
                    if (!lists_find_node(g_vmstate->lists[L_SHIP_INVENTORY], object)) {
                        g_vmstate->lists[L_SHIP_INVENTORY] = lists_append(g_vmstate->lists[L_SHIP_INVENTORY], object);
                    }
                    break;
                case SAVED_ACTION_SQUARES:
                    if (!lists_find_node(g_vmstate->lists[L_ACTION_SQUARES], object)) {
                        g_vmstate->lists[L_ACTION_SQUARES] = lists_append(g_vmstate->lists[L_ACTION_SQUARES], object);
                    }
                    break;
                case SAVED_STUNNED:
                    if (!lists_find_node(g_vmstate->lists[L_STUNNED], object)) {
                        g_vmstate->lists[L_STUNNED] = lists_append(g_vmstate->lists[L_STUNNED], object);
                    }
                    break;
                case SAVED_ON_SCREEN:
                    if (!lists_find_node(g_vmstate->lists[L_ON_SCREEN], object)) {
                        g_vmstate->lists[L_ON_SCREEN] = lists_append(g_vmstate->lists[L_ON_SCREEN], object);
                    }
                    break;
                case SAVED_SHIP_VOICED:
                    if (!lists_find_node(g_vmstate->lists[L_SHIP_VOICED], object)) {
                        g_vmstate->lists[L_SHIP_VOICED] = lists_append(g_vmstate->lists[L_SHIP_VOICED], object);
                    }
                    break;
                case SAVED_NEVER_FILLED:
                    if (!lists_find_node(g_vmstate->lists[L_NEVER_FILLED], object)) {
                        g_vmstate->lists[L_NEVER_FILLED] = lists_append(g_vmstate->lists[L_NEVER_FILLED], object);
                    }
                    break;
                case SAVED_SPRITES:
                    if (!lists_find_node(g_vmstate->lists[L_SPRITES], object)) {
                        g_vmstate->lists[L_SPRITES] = lists_append(g_vmstate->lists[L_SPRITES], object);
                    }
                    break;
                case SAVED_SCALED:
                    if (!lists_find_node(g_vmstate->lists[L_SCALED], object)) {
                        g_vmstate->lists[L_SCALED] = lists_append(g_vmstate->lists[L_SCALED], object);
                    }
                    break;
                case SAVED_TIMED:
                    if (!lists_find_node(g_vmstate->lists[L_TIMED], object)) {
                        g_vmstate->lists[L_TIMED] = lists_append(g_vmstate->lists[L_TIMED], object);
                    }
                    break;
                case SAVED_UNUSED_AC:
                    if (!lists_find_node(g_vmstate->lists[L_UNUSED_AC], object)) {
                        g_vmstate->lists[L_UNUSED_AC] = lists_append(g_vmstate->lists[L_UNUSED_AC], object);
                    }
                    break;
                case SAVED_BEAM_QUEUE:
                    if (!lists_find_node(g_vmstate->beamQueue, object)) {
                        g_vmstate->beamQueue = lists_append(g_vmstate->beamQueue, object);
                    }
                    break;
                case SAVED_UNUSED_LIST:
                    if (!lists_find_node(g_vmstate->unused_list, object)) {
                        g_vmstate->unused_list = lists_append(g_vmstate->unused_list, object);
                    }
                    break;
                case SAVED_LISTS_END:
                    break;
                default:
                    trace("Unknown object type %d\n", member.list_kind);
                    break;
                }
            }
        }
    } while (member.list_kind != SAVED_LISTS_END && n == 1);
    record_read(&g_vmstate->unused_kind, 1, 1, file);
    record_read(&g_vmstate->unused_id, sizeof(g_vmstate->unused_id), 1, file);
    record_read(g_vmstate->unused_ids, sizeof(g_vmstate->unused_ids), 1, file);
    record_read(&g_vmstate->unused_action.kind, 1, 1, file);
    record_read(&value, sizeof(value), 1, file);
    if (value != -1) {
        g_vmstate->unused_action.object = object_find(value);
    } else {
        g_vmstate->unused_action.object = 0;
    }
    record_read(&g_vmstate->unused_action.parameters[1], sizeof(g_vmstate->unused_action.parameters[1]), 1, file);
    record_read(&g_vmstate->unused_action.parameters[0], sizeof(g_vmstate->unused_action.parameters[0]), 1, file);
    record_read(&g_vmstate->unused_action.parameters[2], 2 * sizeof(dword), 1, file);
    record_read(&g_vmstate->hintLevel, sizeof(g_vmstate->hintLevel), 1, file);
    if (g_vmstate->awayTeam != 0) {
        byte placement = g_vmstate->startup.no_walking ? (char)1 : (char)0;

        screen_place_away_team(g_vmstate->awayTeam, placement, 0, 0);
        screen_place_away_team(g_vmstate->lists[L_STUNNED], placement, 0, 0);
        screen_place_away_team(g_vmstate->lists[L_ORIGINAL_TEAM], placement, 0, 0);
        away_ui_build();
        awayteam_current_person_set(1);
    }
    node = g_vmstate->stunnedCrew;
    while (node != 0) {
        object = (Object *)node->data;
        if (object != 0) {
            int step;

            if (diff_object_has_any(object->id)) {
                object->apply_diffs();
            }
            if (object->sprite == 0) {
                if (object->spriteId != -1) {
                    object->sprite = new ("..\\newobj\\diff.cpp", 0x6e9) Sprite(g_sprite_table.file_name(object->spriteId, 0), 1);
                    object->spriteKind = GAME_SPRITE;
#if defined(PLATFORM_MAC)
                    *(object->sprite + 0xa4) = object;
#else
                    object->sprite->set_object(object);
#endif
                    if (object->screen != g_vmstate->screen) {
                        object->sprite->place_at(object->x, object->y, object->region);
                        if (object->anim >= 0) {
                            object->sprite->set_animation(object->anim);
                            step = 0;
                            while (!(SPRITE_FLAGS(object->sprite) & SPRITE_STOPPED) && step++ < MOST_SCRIPT_STEPS) {
                                object->sprite->step_script();
                            }
                        }
                        object->sprite->hide_sprite();
                    }
                }
            }
            if (g_vmstate->screen == diff_find_screen(object->id)) {
                if (object->x != -1 && object->y != -1) {
                    int scale;

                    object->sprite->place_at(object->x, object->y, object->region);
                    awaycurs_depth_scale_at(REGION_NEAREST, object->x, object->y, &object->region, &scale);
                    object->sprite->set_scale(scale);
                }
#if defined(PLATFORM_MAC)
                *(object->sprite + 0x10) = -object->y;
                *(g_sprite_window + 0x14) |= 0x4000;
#else
                object->sprite->set_layer(-object->y);
#endif
                if (object->anim >= 0) {
#if defined(PLATFORM_MAC)
                    *(object->sprite + 0x38) |= 1;
                    *(object->sprite + 0x14) = (*(object->sprite + 0x14) & 0xfffffddf) | 0x1c;
#else
                    object->sprite->show_sprite();
#endif
                    object->sprite->set_animation(object->anim);
                    step = 0;
                    while (!(SPRITE_FLAGS(object->sprite) & SPRITE_STOPPED) && step++ < MOST_SCRIPT_STEPS) {
                        object->sprite->step_script();
                    }
                    g_sprite_table.update_all(1);
                } else {
                    object->sprite->hide_sprite();
                }
            }
            node = node->next;
        }
    }
    trigger_load_saved(file);
    for (;;) {
        record_read(&value, sizeof(value), 1, file);
        if (value == -1) {
            break;
        }
        line = (char *)mem_alloc(value, "txtdraw", "..\\newobj\\diff.cpp", 0x71c);
        record_read(line, value, 1, file);
        talk_dispatch_line(g_vmstate->world, 0, 0, line, -1, -1, -1);
        g_vmstate->textLog = lists_append(g_vmstate->textLog, line);
    }
}

/** @brief Saves or loads the object state block.
 *  @note [dec] DOS 0xaf290, Mac 0x1630ec. Both use mode zero to write,
 *  every other mode to read, and return 1. */
dword saveio_objects(FILE *file, int mode)
{
    if (mode != 0)
        diff_load(file);
    else
        diff_save(file);
    return 1;
}

/** @brief Builds the core record to save for a member of a crew list.
 *  @note [dec] DOS 0xaf2cd, Mac 0x16313c. Both remove the earlier core
 *  or creation record, then copy the live object's fields. Both copy
 *  the name and talk text as NUL-terminated strings in this path.
 *  @note [asm] Watcom 10.0a uses a sign-extending load for the timer. */
void Object::diff_write_chain(CoreDiff *record)
{
    Diff *old = 0;

    old = diff_find(this->id, DIFF_CORE);
    if (old == 0)
        old = diff_find(this->id, DIFF_CREATED);
    if (old != 0) {
        object_diff_chain_remove(old);
        record->value = 0;
    }
    record->kind = DIFF_CORE;
    record->id = this->id;
    record->flags.packed = this->flags.packed;
    record->state = this->state;
    record->layer = this->layer;
    record->animation = this->anim;
    record->sprite_id = this->spriteId;
    record->x = this->x;
    record->y = this->y;
    record->z = this->z;
    record->universe_x = this->universe.x;
    record->universe_y = this->universe.y;
    record->universe_z = this->universe.z;
    record->unused_value_a = this->unused_value_a;
    record->unused_value_b = this->unused_value_b;
    record->screen = this->screen;
    record->exit_cursor = this->exitCursor;
    record->exit_flags = this->exitFlags;
    record->voice_id = this->voiceId;
    record->voice_group = this->voiceGroup;
    record->voice_subgroup = this->voiceSubgroup;
    record->width = this->width;
    record->height = this->height;
    strcpy(record->name, this->name);
    strcpy(record->talk, this->talk);
    record->unused_exit_byte_a = this->unused_exit_byte_a;
    record->unused_exit_byte_b = this->unused_exit_byte_b;
    record->region = this->region;
    record->unused_byte = this->unused_byte;
    record->walk_type = this->walkType;
    record->transition = this->transition;
    record->skills = this->skills;
    record->timer = this->timer;
    record->unused_short = this->unused_short;
    record->remaining_time = this->timer - diff_game_clock();
}

/** @brief Restores a crew-list object from the core record in a save.
 *  @note [dec] DOS 0xaf53a, Mac 0x16330c. Both restore the same fields
 *  as the regular core-diff path, but the record comes from the caller
 *  and phaser state is restored separately.
 *  @note [asm] Watcom 10.0a uses a direct byte load at record offset +0xcc. */
void Object::diff_read_lists(const CoreDiff *diff)
{
    RESTORE_CORE();
}

/** Saves a queue of actions: how many, then each with its object as an id. */
#define SAVE_QUEUE(queue) \
  count = 0; \
  for (node = (queue); node != 0; node = node->next, count++) \
      ; \
  record_write(&count, sizeof(count), 1, file); \
  if (count != 0) { \
      for (node = (queue); node != 0; node = node->next) { \
          action = (DelayedAction *)node->data; \
          record.object_id = action->object != 0 ? action->object->id : -1; \
          record.kind = action->kind; \
          record.parameters[0] = action->parameters[0]; \
          record.parameters[1] = action->parameters[1]; \
          record.parameters[2] = action->parameters[2]; \
          record.parameters[3] = action->parameters[3]; \
          record_write(&record, sizeof(record), 1, file); \
      } \
  }

/** @brief Saves the walk and action queues with object IDs in place of pointers.
 *  @note [dec] DOS 0xaf75b, Mac 0x1634b8. Both write a tag and count,
 *  followed by 24 bytes per item. The three unused bytes are written
 *  as zero here. Both original readers ignore them. */
void diff_write_lists(FILE *file)
{
    SavedDelayedAction record;
    int count;
    ListNode *node;
    DelayedAction *action;
    dword tag;

    tag = SAVE_WALK_QUEUE;
    record_write(&tag, sizeof(tag), 1, file);
    SAVE_QUEUE(g_delayed_actions);
    tag = SAVE_ACTION_QUEUE;
    record_write(&tag, sizeof(tag), 1, file);
    SAVE_QUEUE(g_action_queue);
}

/** @brief Rebuilds the walk and action queues, resolving saved IDs to live objects.
 *  @note [dec/asm] DOS 0xaf938, Mac 0x1636d0. Both clear the old queues
 *  first and prepend each restored item. In the walk queue, -1
 *  bypasses lookup. The action queue always calls object_find.
 *  @note [asm] Watcom 10.0a changes the branch layout around lookup
 *  and chooses different registers for the restored fields. */
void diff_fix_list_pointers(FILE *file)
{
    SavedDelayedAction record;
    int count, index;
    DelayedAction *action;
    dword tag;

    lists_free(g_delayed_actions, (ListRelease)mem_free);
    g_delayed_actions = 0;
    lists_free(g_action_queue, (ListRelease)mem_free);
    g_action_queue = 0;

    record_read(&tag, sizeof(tag), 1, file);
    if (tag != SAVE_WALK_QUEUE) {
        FATAL_ERROR("Chunk type <walk queue> not found.", "..\\newobj\\diff.cpp", 0x817);
    }
    record_read(&count, sizeof(count), 1, file);
    if (count != 0) {
        for (index = 0; index < count; index++) {
            action = (DelayedAction *)mem_alloc(sizeof(DelayedAction), "CTX", "..\\newobj\\diff.cpp", 0x81f);
            record_read(&record, sizeof(record), 1, file);
            action->object = record.object_id != -1 ? object_find(record.object_id) : 0;
            action->kind = record.kind;
            action->parameters[0] = record.parameters[0];
            action->parameters[1] = record.parameters[1];
            action->parameters[2] = record.parameters[2];
            action->parameters[3] = record.parameters[3];
            g_delayed_actions = lists_push_front(g_delayed_actions, action);
        }
    }

    record_read(&tag, sizeof(tag), 1, file);
    if (tag != SAVE_ACTION_QUEUE) {
        FATAL_ERROR("Chunk type <walk queue> not found.", "..\\newobj\\diff.cpp", 0x831);
    }
    record_read(&count, sizeof(count), 1, file);
    if (count != 0) {
        for (index = 0; index < count; index++) {
            action = (DelayedAction *)mem_alloc(sizeof(DelayedAction), "CTX", "..\\newobj\\diff.cpp", 0x839);
            record_read(&record, sizeof(record), 1, file);
            action->object = object_find(record.object_id);
            action->kind = record.kind;
            action->parameters[0] = record.parameters[0];
            action->parameters[1] = record.parameters[1];
            action->parameters[2] = record.parameters[2];
            action->parameters[3] = record.parameters[3];
            g_action_queue = lists_push_front(g_action_queue, action);
        }
    }
}

/** @brief Runs one trigger pass and reports failure.
 *  @note [asm] DOS 0xafbf4 (40 bytes). No caller in STTNG.OVL: dead code kept for the module layout.
 *  It follows 12 bytes of data in the code segment (dwords 1, 2, -1) whose owner is unknown. */
int diff_run_triggers()
{
    trigger_tick(0);
    return -1;
}

/** @brief Scales a random byte by the low 16 bits of the range, rounding to nearest.
 *  @note [dec] DOS 0xafc1c, Mac 0x16ac40. Both multiply and add 0x80
 *  before dividing by 0x100. Mac passes the 16-bit range directly.
 *  @note [asm] Watcom 10.0a uses movzx for the range load. The DOS
 *  original clears EAX and loads AX. */
unsigned short diff_random(unsigned short range)
{
    unsigned scaled;

    scaled = rand();
    scaled &= 0xff;
    scaled *= range;
    scaled += HALF_OF_256;
    scaled >>= 8;
    return scaled;
}

/* ---- the globals that this module owns ---- */
Diff *g_diff_chain;
ListNode *g_diff_allocations;
