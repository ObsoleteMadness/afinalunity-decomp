/** @file diff.cpp
 *  @brief Object change lookup and save records. */

#include "platform.h"
#include "lists.h"
#include "diff.h"
#include "loader.h"
#include "object.h"
#include "sprite.h"
#include "trace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(PLATFORM_DOS)
undefined4 config_error_exit_code(void);
void sttng_fatal_error(undefined4 code, char *message, undefined4 unused);
#define diff_fatal(message) sttng_fatal_error(0, (message), config_error_exit_code())
#elif defined(PLATFORM_MAC)
void mac_fatal_error(int code, char *message);  /* 0x176f50 */
#define diff_fatal(message) mac_fatal_error(1, (message))

dword diff_game_clock()
{
    return g_mac_clock_base + (compat_mac_19734c() - g_mac_tick_base) * 5;
}
#else
void sttng_fatal_error(undefined4 code, char *message, undefined4 unused);
#define diff_fatal(message) sttng_fatal_error(0, (message), 0)
#endif

void *sprite_alloc(unsigned size, const char *tag, const char *file, int line);   /**< DOS 0x276ec */
void  mem_free(void *p, const char *file, int line);   /**< DOS 0x27714 */
extern void *g_diff_allocations; /* DOS 0x2115dc, Mac 0x100032b8 */

extern "C" void *mem_alloc(unsigned bytes, const char *tag, const char *file, int line);

#if defined(PLATFORM_MAC)
void mac_fatal_error(int code, char *message);
#else
undefined4 config_error_exit_code();
void sttng_fatal_error(undefined4 code, char *message, undefined4 unused);
#endif

struct DiffPool {
    int capacity;
    int used;
    byte *data;
};

struct DiffPoolNode {
    DiffPool *pool;
    DiffPoolNode *previous;
    DiffPoolNode *next;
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

/** Fixed offsets of the fields used by the result-counter save code. */
struct ResultCounterFields {
    byte reserved_00[8];
    sbyte order;
    byte reserved_09[0xcc - 9];
    short count;
    sbyte flag;
    byte has_counter;
};

struct ResultEntryNode {
    ResultCounterFields **entry;
    ResultEntryNode *previous;
    ResultEntryNode *next;
};

enum { MIN_SAVED_OBJECT_ID = 0x10 };                      /* ids below 0x10 are never saved (crew/special) */

/** The saved phaser fields start at +0x10 and store times relative to the game clock. */
struct PhaserDiff : DiffHeader {
    word unused_04;
    byte max_health, health, initial_stun_health, stun_health, stunned, unused_0b, gtp_max_setting;
    byte reserved_19[3];
    dword remaining_20, remaining_1c;
};

typedef char check_sizeof_PhaserDiff[sizeof(PhaserDiff) == 0x24 ? 1 : -1];

/** Creation records contain the initial flags, state and positions. */
struct CreatedDiff : DiffHeader {
    ObjectFlags flags;
    char state;
    byte reserved_05;
    short layer, animation, sprite_id;
    int x, y, z, universe_x, universe_y, universe_z;
};

/** Core records extend creation records with the rest of the persistent fields. */
struct CoreDiff : CreatedDiff {
    int unused_28, unused_2c;
    byte screen, exit_cursor, exit_flags, reserved_3f;
    int voice_id, voice_group;
    short voice_subgroup, width, height;
    char name[20], talk[100];
    byte unused_c0, unused_c1;
    dword region;
    char unused_c8;
    byte walk_type, reserved_ce[2];
    dword transition;
    short skills;
    short timer;
    byte reserved_d8[4];
    short unused_f0;
    byte reserved_de[2];
    dword remaining_time;
};

typedef char check_sizeof_CreatedDiff[sizeof(CreatedDiff) == 0x34 ? 1 : -1];
typedef char check_sizeof_CoreDiff[sizeof(CoreDiff) == 0xe4 ? 1 : -1];

struct StartupDiff : Diff {
    int screen;
    int target;
    byte action;
    byte reserved_1d[3];
    int actor;
    int other;
    int argument_14;
    int argument_18;
    short argument_1c;
    short argument_1e;
    byte argument_20;
    byte argument_21;
    byte argument_22;
    byte reserved_37;
};

typedef char check_sizeof_StartupDiff[sizeof(StartupDiff) == 0x38 ? 1 : -1];

struct SavedListNode {
    void *data;
    SavedListNode *previous;
    SavedListNode *next;
};

struct SavedListMember {
    int list_kind;
    dword object_id;
};

struct QueuedAction {
    byte kind;
    byte reserved_01[3];
    Object *object;
    dword parameters[4];
};

struct ActionQueueNode {
    QueuedAction *action;
    ActionQueueNode *previous;
    ActionQueueNode *next;
};

struct SavedQueuedAction {
    byte kind;
    byte reserved_01[3];
    int object_id;
    dword parameters[4];
};

typedef char check_sizeof_SavedQueuedAction[sizeof(SavedQueuedAction) == 0x18 ? 1 : -1];
typedef char check_sizeof_QueuedAction[sizeof(QueuedAction) == 0x18 ? 1 : -1];

extern ActionQueueNode *g_delayed_actions;   /* DOS 0x2115c8, Mac TOC reference 0x100009b8 */
extern ActionQueueNode *g_action_queue; /* DOS 0x2115c4, Mac TOC reference 0x10001480 */
enum { SAVE_WALK_QUEUE = 0x40404040, SAVE_ACTION_QUEUE = 0x04040404 };

void mem_free(void *item, const char *file, int line);
void trigger_tick(signed char on_mission);   /* DOS 0xa64e4 */

extern "C" void *mem_alloc(unsigned bytes, const char *tag, const char *file, int line);

void object_save_all_diffs();
void object_write_diff(FILE *file);
void trigger_save(FILE *file);

void awayteam_inventory_remove(int id);

void object_queue_op(Object *object, int operation);
void screen_free_sprites(void *list);
void object_unload_all();
void object_read_diff_chunks(FILE *file);
void load_screen(int screen, char reload);              /**< DOS 0xa139a */
void awayteam_inventory_add(int id);
void screen_place_away_team(void *team, char keep, char place, int position);   /**< DOS 0xa1c49 */
void away_ui_build();
void awayteam_current_person_set(int person);
void *loader_load_phaser_map(int world);               /**< DOS 0xa0a45 */
Object *object_load(int id);                           /**< DOS 0xa7a3b */
int awayteam_sprite_has_path(void *sprite);
void sprite_place(void *sprite, int x, int y, dword region);
void sprite_set_animation(void *sprite, int animation);
void sprite_step(void *sprite);
void sprite_hide(void *sprite);
int awaycurs_depth_scale_at(char mode, int x, int y, dword *region, int *scale);
void sprite_set_scale(void *sprite, int scale);
void sprite_update_all(void *table, int mode);
void trigger_load_saved(FILE *file);
void talk_dispatch_line(int world, Object *speaker, void *context, char *line,
                 undefined4 object, undefined4 entry, undefined4 response);
extern dword g_away_person;    /* DOS 0x20fda4, Mac TOC reference 0x10000b14 */
extern byte g_sprite_list[];     /* DOS 0x20fa10, Mac TOC reference 0x100005e4 */

#if defined(PLATFORM_MAC)
extern byte g_sprite_window[];      /* Mac TOC reference 0x10000308 */
/** The sprite's state flags (bit 4: the animation has reached its first ready frame). */
#define SPRITE_FLAGS(sprite) (*(dword *)((char *)(sprite) + 0x38))
#else
void adminmnu_set_layer(void *sprite, int depth);
void newwins_sprite_show(void *sprite);
void bridge_sprite_set_object(void *sprite, Object *object);       /**< DOS 0x62b9c: links the sprite to its object (Mac: sprite +0xa4) */
int sprite_get_flags(void *sprite);                          /**< DOS 0x142c8: the sprite's state flags */
#define SPRITE_FLAGS(sprite) sprite_get_flags(sprite)
#endif

/* Defined later in this file, in the original link order. */
CounterDiff *object_find_counter(Diff *diff, int order, int slot);
void diff_apply_screen(Object *object);
void diff_write_list_member(FILE *file, SavedListNode *node, int list_kind);
void diff_write_chain(const Object *object, CoreDiff *record);
void diff_write_lists(FILE *file);
void diff_fix_list_pointers(FILE *file);

/** @brief Reserves bytes in the current diff pool, adding a pool when needed.
 *  @note [asm] DOS 0xabd08, Mac 0x15fd30. Both keep a 12-byte header,
 *  reserve four bytes of headroom and bump the cursor by the requested size.  The tag is not used.
 *  The pool is allocated with the source name diff.cpp: this is the module's first function [asm]. */
void *object_diff_alloc(int bytes, const char *)
{
    DiffPool *pool;
    int offset;

    if (g_diff_allocations == 0 ||
        ((DiffPoolNode *)g_diff_allocations)->pool->used + bytes + 4 >= ((DiffPoolNode *)g_diff_allocations)->pool->capacity) {
        pool = (DiffPool *)sprite_alloc(DIFF_POOL_CAPACITY + sizeof(DiffPool), "diffpool", "..\\newobj\\diff.cpp", 0x7e);
        if (pool == 0) {
            trace("%s\n", "Cannot allocated diff pool");
            trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\newobj\\diff.cpp", 0x7f);
            sttng_fatal_error(0, "Cannot allocated diff pool", config_error_exit_code());
        }
        pool->capacity = DIFF_POOL_CAPACITY;
        pool->used = 0;
        pool->data = (byte *)(pool + 1);
        g_diff_allocations = lists_push_front(g_diff_allocations, pool);
    } else {
        pool = ((DiffPoolNode *)g_diff_allocations)->pool;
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
            if (*(int *)((char *)this->phaser + 0x24) != 0)
                diff_record_phaser();
        }
        this->dirty = 0;
    }
}

/** @brief Writes the saved clock and the chain's persistent diff records.
 *  @note [dec/asm] DOS 0xabf14, Mac 0x15ff78. The PPC jump table
 *  at 0x10018304 confirms that all five serialized kinds and sizes
 *  agree. Both skip all other kinds and terminate with 0xffffffff. */
void object_write_diff(FILE *file)
{
    Diff *diff;
    int size;
    dword kind = 0x01010101;

    fwrite(&kind, sizeof(kind), 1, file);
#if defined(PLATFORM_DOS)
    fwrite(&g_game_clock, sizeof(g_game_clock), 1, file);
#else
    dword clock = diff_game_clock();
    fwrite(&clock, sizeof(clock), 1, file);
#endif
    if (g_diff_chain == 0) {
        kind = 0xffffffff;
        fwrite(&kind, sizeof(kind), 1, file);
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
                fwrite(&kind, sizeof(kind), 1, file);
                fwrite(diff, size, 1, file);
            }
        }
        kind = 0xffffffff;
        fwrite(&kind, sizeof(kind), 1, file);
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
    fread(&chunk, 4, 1, file);
    if (chunk != 0x1010101) {
        trace("Incorrect chunk identifier.\n");
        return;
    }
    fread(&g_game_clock, 4, 1, file);
    if (g_diff_chain) {
        object_free_diffs();
    }
    for (;;) {
        read = fread(&kind, 4, 1, file);
        if (read == 0) {
            return;
        }
        if (kind == 0xffffffff) {
            return;
        }
        switch (kind) {
        case DIFF_CORE:
            core = (CoreDiff *)object_diff_alloc(DIFF_CORE_BYTES, "diff_obj");
            read = fread(core, DIFF_CORE_BYTES, 1, file);
            if (read == 0) {
                return;
            }
            diff = (Diff *)core;
            break;
        case DIFF_CREATED:
            created = (CreatedDiff *)object_diff_alloc(DIFF_CREATED_BYTES, "diff_core");
            read = fread(created, DIFF_CREATED_BYTES, 1, file);
            if (read == 0) {
                return;
            }
            diff = (Diff *)created;
            break;
        case DIFF_PHASER:
            phaser = (PhaserDiff *)object_diff_alloc(DIFF_PHASER_BYTES, "diff_phas");
            read = fread(phaser, DIFF_PHASER_BYTES, 1, file);
            if (read == 0) {
                return;
            }
            diff = (Diff *)phaser;
            break;
        case DIFF_SCREEN:
            screen = (ScreenDiff *)object_diff_alloc(DIFF_SCREEN_BYTES, "diff_scrn");
            read = fread(screen, DIFF_SCREEN_BYTES, 1, file);
            if (read == 0) {
                return;
            }
            diff = (Diff *)screen;
            break;
        case DIFF_STARTUP:
            startup = (StartupDiff *)object_diff_alloc(DIFF_STARTUP_BYTES, "diff_start");
            read = fread(startup, DIFF_STARTUP_BYTES, 1, file);
            if (read == 0) {
                return;
            }
            diff = (Diff *)startup;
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
    ResultCounterFields **entry;
    ResultEntryNode *node;
    ResultEntryNode *head;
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
    for (slot = 0; slot < 4; slot++) {
        head = (ResultEntryNode *)this->entries[slot];
        if (head != 0) {
            for (node = head; node != 0; node = node->next) {
                entry = node->entry;
                if (*entry != 0 && (*entry)->has_counter) {
                    counter = object_find_counter(diff, (*entry)->order, slot);
                    trace("Result counter for object %lx, order %d -- saved.\n", this->id, (*entry)->order);
                    if (counter == 0) {
                        counter = (CounterDiff *)object_diff_alloc(sizeof(CounterDiff), "Counter");
                        counter->next = (CounterDiff *)diff->counters;
                        diff->counters = counter;
                    }
                    counter->count = (*entry)->count;
                    counter->flag = (*entry)->flag;
                    counter->order = (*entry)->order;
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
    ResultCounterFields **entry;
    ResultEntryNode *node;
    int slot;

    diff = diff_find(this->id, DIFF_COUNTERS);
    if (diff != 0) {
        for (slot = 0; slot < 4; slot++) {
            if (this->entries[slot] != 0) {
                for (node = (ResultEntryNode *)this->entries[slot]; node != 0; node = node->next) {
                    entry = node->entry;
                    if (*entry != 0) {
                        counter = object_find_counter(diff, (*entry)->order, slot);
                        if (counter != 0) {
                            trace("Result counter for object %lx, order %d -- applied.\n",
                                  this->id, (*entry)->order);
                            (*entry)->count = (short)counter->count;
                            (*entry)->flag = (sbyte)counter->flag;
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
            trace("%s\n", "Not enough memory for differentials\n");
            trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\newobj\\diff.cpp", 0x222);
            diff_fatal("Not enough memory for differentials\n");
        }
        object_diff_chain_add((Diff *)diff);
    }
    diff->kind = DIFF_CREATED;
    diff->id = this->id;
    diff->flags.packed = this->flags.packed;
    diff->state = this->state;
    diff->layer = this->layer;
    diff->animation = this->anim;
    diff->sprite_id = this->spriteId;
    diff->x = this->x;
    diff->y = this->y;
    diff->z = this->z;
    diff->universe_x = this->universeX;
    diff->universe_y = this->universeY;
    diff->universe_z = this->universeZ;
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
            trace("%s\n", "Not enough memory for differentials\n");
            trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\newobj\\diff.cpp", 0x25c);
            diff_fatal("Not enough memory for differentials\n");
        }
        object_diff_chain_add((Diff *)diff);
    }
    diff->kind = DIFF_CORE;
    diff->id = this->id;
    diff->flags.packed = this->flags.packed;
    diff->state = this->state;
    diff->layer = this->layer;
    diff->animation = this->anim;
    diff->sprite_id = this->spriteId;
    diff->x = this->x;
    diff->y = this->y;
    diff->z = this->z;
    diff->universe_x = this->universeX;
    diff->universe_y = this->universeY;
    diff->universe_z = this->universeZ;
    diff->unused_28 = this->unused_28;
    diff->unused_2c = this->unused_2c;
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
    diff->unused_c0 = this->unused_c0;
    diff->unused_c1 = this->unused_c1;
    diff->region = this->region;
    diff->unused_c8 = this->unused_c8;
    diff->walk_type = this->walkType;
    diff->transition = this->transition;
    diff->skills = this->skills;
    diff->timer = this->timer;
    diff->unused_f0 = this->unused_f0;
    diff->remaining_time = this->timer - diff_game_clock();
}

/** @brief Applies a full core diff to a loaded object.
 *  @note [dec/asm] DOS 0xacb8c, Mac 0x160b30. Both restore the same
 *  fields, copy 20 name bytes and 100 talk bytes, and rebase the timer
 *  twice before applying the phaser diff.
 *  @note [asm] Watcom 10.0a uses a direct byte load for the field at +0xcc. */
void Object::diff_apply_core()
{
    CoreDiff *diff = (CoreDiff *)diff_find(this->id, DIFF_CORE);

    if (this != 0 && diff != 0) {
        this->timerDeadline = diff->remaining_time + diff_game_clock();
        this->screen = diff->screen;
        this->exitCursor = diff->exit_cursor;
        this->exitFlags = diff->exit_flags;
        this->width = diff->width;
        this->height = diff->height;
        this->x = diff->x;
        this->y = diff->y;
        this->z = diff->z;
        this->universeX = diff->universe_x;
        this->universeY = diff->universe_y;
        this->universeZ = diff->universe_z;
        this->layer = diff->layer;
        this->anim = diff->animation;
        this->spriteId = diff->sprite_id;
        this->region = diff->region;
        this->flags.packed = diff->flags.packed;
        this->state = diff->state;
        this->unused_c8 = diff->unused_c8;
        this->walkType = diff->walk_type;
        memcpy(this->name, diff->name, sizeof(this->name));
        this->transition = diff->transition;
        this->skills = diff->skills;
        this->timer = diff->timer;
        this->timerDeadline = diff->remaining_time + diff_game_clock();
        memcpy(this->talk, diff->talk, sizeof(this->talk));
        this->unused_28 = diff->unused_28;
        this->unused_2c = diff->unused_2c;
        this->voiceId = diff->voice_id;
        this->voiceGroup = diff->voice_group;
        this->voiceSubgroup = diff->voice_subgroup;
        this->unused_c0 = diff->unused_c0;
        this->unused_c1 = diff->unused_c1;
        this->unused_f0 = diff->unused_f0;
        diff_apply_screen(this);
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
        this->universeX = diff->universe_x;
        this->universeY = diff->universe_y;
        this->universeZ = diff->universe_z;
        this->timer = diff->timer;
        this->timerDeadline = diff->remaining_time + diff_game_clock();
        diff_apply_screen(this);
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
                trace("%s\n", "Not enough memory for phaser differentials\n");
                trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\newobj\\diff.cpp", 0x316);
                diff_fatal("Not enough memory for phaser differentials\n");
            }
            object_diff_chain_add((Diff *)diff);
        }
        diff->kind = DIFF_PHASER;
        diff->id = this->id;
        diff->unused_04 = this->phaser->unused_04;
        diff->max_health = this->phaser->max_health;
        diff->health = this->phaser->health;
        diff->initial_stun_health = this->phaser->initial_stun_health;
        diff->stun_health = this->phaser->stun_health;
        diff->stunned = this->phaser->stunned;
        diff->unused_0b = this->phaser->unused_0b;
        diff->gtp_max_setting = this->phaser->gtp_max_setting;
        diff->remaining_20 = this->phaser->deadline_20 - diff_game_clock();
        diff->remaining_1c = this->phaser->deadline_1c - diff_game_clock();
        this->phaser->dirty = 0;
    }
}

/** @brief Restores an object's saved phaser reactions and rebases their timers.
 *  @note [dec] DOS 0xad042, Mac 0x160f94. Both copy the same reaction
 *  fields and add the current engine time independently to both timers.
 *  Mac derives engine time from the Toolbox clock. */
void diff_apply_screen(Object *object)
{
    PhaserDiff *diff;

    if (object != 0 && object->phaser != 0) {
        diff = (PhaserDiff *)diff_find(object->id, DIFF_PHASER);
        if (diff == 0)
            return;
        object->phaser->unused_04 = diff->unused_04;
        object->phaser->max_health = diff->max_health;
        object->phaser->health = diff->health;
        object->phaser->initial_stun_health = diff->initial_stun_health;
        object->phaser->stun_health = diff->stun_health;
        object->phaser->stunned = diff->stunned;
        object->phaser->unused_0b = diff->unused_0b;
        object->phaser->gtp_max_setting = diff->gtp_max_setting;
        object->phaser->deadline_20 = diff->remaining_20 + diff_game_clock();
        object->phaser->deadline_1c = diff->remaining_1c + diff_game_clock();
        object->phaser->dirty = 0;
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
        return 0xffffffff;
    if (cursor == 0) {
        if (exhausted) {
            exhausted = 0;
            return 0xffffffff;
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
    return 0xffffffff;
}

/** @brief Records an object's new screen, or removes a diff when it returns.
 *  @note [dec] DOS 0xad301, Mac 0x161294. Both retain the original
 *  screen and only drop the diff on return for object IDs above 0xf.
 *  Mac omits the DOS debug messages.
 *  @note [asm] The DOS original initializes extra stack slots and
 *  special-cases -1 before sign-extending the screen byte. */
void diff_record_screen_move(Object *object, int screen)
{
    ScreenDiff *diff = 0;
    ScreenDiff *unused_1 = 0;
    ScreenDiff *unused_2 = 0;

    diff = (ScreenDiff *)diff_find(object->id, DIFF_SCREEN);
    if (diff == 0) {
        diff = (ScreenDiff *)object_diff_alloc(sizeof(ScreenDiff), "DiffScrn");
        if (object->screen == -1) {
            diff->original_screen = -1;
        } else {
            diff->original_screen = object->screen;
        }
        diff->screen = screen;
        diff->world = g_vmstate->world;
        diff->id = object->id;
        diff->kind = DIFF_SCREEN;
        object_diff_chain_add(diff);
    } else {
        if (diff->original_screen == screen && diff->world == g_vmstate->world && (int)diff->id >= 0x10) {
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
    WorldScreenNode *node;
    ScreenStartup *defaults;

    diff = (StartupDiff *)diff_find(startup->screen, DIFF_STARTUP);
    if (diff == 0) {
        diff = (StartupDiff *)object_diff_alloc(sizeof(StartupDiff), "DiffSS");
        if (diff == 0) {
            trace("%s\n", "No memory for diff");
            trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\newobj\\diff.cpp", 0x3f9);
            diff_fatal("No memory for diff");
        }
        diff->id = startup->screen;
        diff->kind = DIFF_STARTUP;
        defaults = 0;
        for (node = g_world_screens; node != 0; node = node->next) {
            entry = node->data;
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
            diff->argument_14 = defaults->argument_14;
            diff->argument_18 = defaults->argument_18;
            diff->argument_1c = defaults->argument_1c;
            diff->argument_1e = defaults->argument_1e;
            diff->argument_20 = defaults->argument_20;
            diff->argument_21 = defaults->argument_21;
            diff->argument_22 = defaults->argument_22;
        } else {
            diff->argument_1c = -1;
            diff->argument_1e = -1;
            diff->argument_20 = 0;
            diff->argument_21 = 0;
            diff->argument_22 = 0;
        }
        object_diff_chain_add(diff);
    }
    diff->world = g_vmstate->world;
    diff->screen = startup->screen;
    diff->target = startup->target;
    diff->action = startup->action;
    diff->actor = startup->actor;
    diff->other = startup->other;
    diff->argument_14 = startup->argument_14;
    diff->argument_18 = startup->argument_18;
    if (startup->argument_1c != -1)
        diff->argument_1c = startup->argument_1c;
    if (startup->argument_1e != -1)
        diff->argument_1e = startup->argument_1e;
    if ((signed char)startup->argument_20 != -1)
        diff->argument_20 = startup->argument_20;
    if ((signed char)startup->argument_21 != -1)
        diff->argument_21 = startup->argument_21;
    if ((signed char)startup->argument_22 != -1)
        diff->argument_22 = startup->argument_22;
}

/** @brief Restores any startup changes for the screen being entered.
 *  @note [dec] DOS 0xad6d4, Mac 0x161608. Both copy the same fields and
 *  narrow the saved screen ID from 32 bits to 16 bits. */
void diff_apply_startup(ScreenStartup *startup)
{
    StartupDiff *diff = (StartupDiff *)diff_find(startup->screen, DIFF_STARTUP);

    if (diff != 0) {
        startup->screen = (short)diff->screen;
        startup->target = diff->target;
        startup->action = diff->action;
        startup->actor = diff->actor;
        startup->other = diff->other;
        startup->argument_14 = diff->argument_14;
        startup->argument_18 = diff->argument_18;
        startup->argument_1c = diff->argument_1c;
        startup->argument_1e = diff->argument_1e;
        startup->argument_20 = diff->argument_20;
        startup->argument_21 = diff->argument_21;
        startup->argument_22 = diff->argument_22;
    }
}

/** @brief Tests whether an object has a creation or core-state diff.
 *  @note [dec] DOS 0xad79a, Mac 0x1616b0. Both test creation first and
 *  only look for a core-state diff when there is no creation diff. */
byte diff_object_has_any(int object_id)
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
    return (byte)(dword)diff_find(screen, DIFF_STARTUP);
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
            if (diff->kind == (dword)kind && diff->id == (dword)object_id)
                return diff;
            break;
        case DIFF_SCREEN:
        case DIFF_STARTUP:
            if (diff->kind == (dword)kind && diff->id == (dword)object_id) {
                if (diff->world == g_vmstate->world)
                    return diff;
            }
            break;
        }
    }
    return 0;
}

/** @brief Writes the object and world state for save-game block 6.
 *  @note [dec] DOS 0xad94e, Mac 0x161858. The block order, markers,
 *  native record layouts and write lengths agree in both builds.
 *  The crew record buffer starts zeroed so reserved bytes have a
 *  deterministic value where the original leaves them unspecified. */
void diff_save(FILE *file)
{
    char *line;
    CoreDiff record;
    SavedListNode *node;
    dword tag;
    int value;

    object_save_all_diffs();
    object_write_diff(file);
    tag = 0x10101010;
    fwrite(&tag, sizeof(tag), 1, file);
    fwrite(&g_vmstate->flag0, 1, 1, file);
    fwrite(&g_vmstate->phaserSetting, 4, 1, file);
    fwrite(&g_vmstate->selectedId, 4, 1, file);
    fwrite(&g_vmstate->teamLeadId, 4, 1, file);
    fwrite(&g_vmstate->screen, 4, 1, file);
    fwrite(&g_vmstate->world, 4, 1, file);
    fwrite(&g_vmstate->nextEntrance, 4, 1, file);
    fwrite(&g_vmstate->entrance, 4, 1, file);
    fwrite(&g_vmstate->beamScreen, 4, 1, file);
    fwrite(&g_vmstate->beamWorld, 4, 1, file);
    fwrite(&g_vmstate->beamEntrance, 4, 1, file);
    diff_write_lists(file);

    tag = 0x02020202;
    fwrite(&tag, sizeof(tag), 1, file);
    for (node = (SavedListNode *)g_vmstate->awayTeam; node != 0; node = node->next) {
        diff_write_chain((Object *)node->data, &record);
        fwrite(&record, sizeof(record), 1, file);
    }
    record.id = 0xffffffff;
    fwrite(&record, sizeof(record), 1, file);
    for (node = (SavedListNode *)g_vmstate->stunnedCrew; node != 0; node = node->next) {
        diff_write_chain((Object *)node->data, &record);
        fwrite(&record, sizeof(record), 1, file);
    }
    record.id = 0xffffffff;
    fwrite(&record, sizeof(record), 1, file);
    for (node = (SavedListNode *)g_vmstate->lists[L_ORIGINAL_TEAM]; node != 0; node = node->next) {
        diff_write_chain((Object *)node->data, &record);
        fwrite(&record, sizeof(record), 1, file);
    }
    record.id = 0xffffffff;
    fwrite(&record, sizeof(record), 1, file);

    tag = 0x20202020;
    fwrite(&tag, sizeof(tag), 1, file);
    diff_write_list_member(file, (SavedListNode *)g_vmstate->crewAboard, 0);
    diff_write_list_member(file, (SavedListNode *)g_vmstate->lists[L_INVENTORY], 3);
    diff_write_list_member(file, (SavedListNode *)g_vmstate->lists[L_SHIP_INVENTORY], 4);
    diff_write_list_member(file, (SavedListNode *)g_vmstate->lists[L_ACTION_SQUARES], 5);
    diff_write_list_member(file, (SavedListNode *)g_vmstate->lists[L_STUNNED], 6);
    diff_write_list_member(file, (SavedListNode *)g_vmstate->lists[L_ON_SCREEN], 7);
    diff_write_list_member(file, (SavedListNode *)g_vmstate->lists[L_SHIP_VOICED], 8);
    diff_write_list_member(file, (SavedListNode *)g_vmstate->lists[L_UNUSED_98], 9);
    diff_write_list_member(file, (SavedListNode *)g_vmstate->lists[L_SPRITES], 10);
    diff_write_list_member(file, (SavedListNode *)g_vmstate->lists[L_SCALED], 0x0b);
    diff_write_list_member(file, (SavedListNode *)g_vmstate->lists[L_TIMED], 0x0d);
    diff_write_list_member(file, (SavedListNode *)g_vmstate->lists[L_UNUSED_AC], 0x0e);
    diff_write_list_member(file, (SavedListNode *)g_vmstate->beamQueue, 0x0f);
    diff_write_list_member(file, (SavedListNode *)g_vmstate->unused_b4, 0x10);
    diff_write_list_member(file, 0, 0x11);
    fwrite(&g_vmstate->unused_60, 1, 1, file);
    fwrite(&g_vmstate->unused_64, 4, 1, file);
    fwrite(g_vmstate->unused_68, sizeof(g_vmstate->unused_68), 1, file);
    fwrite(&g_vmstate->unused_b8, 1, 1, file);
    if (g_vmstate->unused_bc != 0)
        value = g_vmstate->unused_bc->id;
    else
        value = -1;
    fwrite(&value, sizeof(value), 1, file);
    fwrite(&g_vmstate->unused_c4, 4, 1, file);
    fwrite(&g_vmstate->unused_c0, 4, 1, file);
    fwrite(g_vmstate->unused_c8, sizeof(g_vmstate->unused_c8), 1, file);
    fwrite(&g_vmstate->hintLevel, 4, 1, file);
    trigger_save(file);
    for (node = (SavedListNode *)g_vmstate->textLog; node != 0; node = node->next) {
        line = (char *)node->data;
        value = strlen(line) + 1;
        fwrite(&value, sizeof(value), 1, file);
        fwrite(line, value, 1, file);
    }
    value = -1;
    fwrite(&value, sizeof(value), 1, file);
}

/** @brief Writes the object IDs in a save list, with a leading marker for kind 0x11.
 *  @note [dec] DOS 0xadf3d, Mac 0x161e78. Both write the same two words per
 *  record. The Mac trace call at 0x196ee0 is a stub. */
void diff_write_list_member(FILE *file, SavedListNode *node, int list_kind)
{
    SavedListMember record;

    if (list_kind == 0x11) {
        record.list_kind = list_kind;
        record.object_id = 0xffffffff;
        fwrite(&record, sizeof(record), 1, file);
    }
    if (node != 0) {
        for (; node != 0; node = node->next) {
            record.list_kind = list_kind;
            record.object_id = ((Object *)node->data)->id;
            trace("Writing list member %lx\n", record.object_id);
            fwrite(&record, sizeof(record), 1, file);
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
    SavedListNode *node;

    lists_free(g_vmstate->crewAboard, 0);
    g_vmstate->crewAboard = 0;
    lists_free(g_vmstate->awayTeam, 0);
    g_vmstate->awayTeam = 0;
    lists_free(g_vmstate->stunnedCrew, 0);
    g_vmstate->stunnedCrew = 0;
    for (node = (SavedListNode *)g_vmstate->lists[L_INVENTORY]; node != 0; node = node->next) {
        awayteam_inventory_remove(((Object *)node->data)->id);
        ((Object *)node->data)->unload();
    }
    lists_free(g_vmstate->lists[L_INVENTORY], 0);
    g_vmstate->lists[L_INVENTORY] = 0;
    lists_free(g_vmstate->lists[L_SHIP_INVENTORY], 0);
    g_vmstate->lists[L_SHIP_INVENTORY] = 0;
    while (g_vmstate->lists[L_STUNNED] != 0) {
        Object *object = (Object *)((SavedListNode *)g_vmstate->lists[L_STUNNED])->data;
        g_vmstate->lists[L_STUNNED] = lists_remove(g_vmstate->lists[L_STUNNED], object);
        object->unload();
    }
    lists_free(g_vmstate->lists[L_ON_SCREEN], 0);
    g_vmstate->lists[L_ON_SCREEN] = 0;
    lists_free(g_vmstate->lists[L_SHIP_VOICED], 0);
    g_vmstate->lists[L_SHIP_VOICED] = 0;
    lists_free(g_vmstate->lists[L_UNUSED_98], 0);
    g_vmstate->lists[L_UNUSED_98] = 0;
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
    lists_free(g_vmstate->unused_b4, 0);
    g_vmstate->unused_b4 = 0;
}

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
    SavedListNode *node;
    dword selected;
    unsigned n;
    dword value;
    char *line;

    object = 0;
    for (node = (SavedListNode *)g_vmstate->awayTeam; node != 0; node = node->next) {
        object = (Object *)node->data;
        if (object->sprite != 0 && object->spriteKind == 1) {
            if (awayteam_sprite_has_path(object->sprite)) {
                object_queue_op(object, 2);
            }
        }
    }
    screen_free_sprites(g_vmstate->awayTeam);
    screen_free_sprites(g_vmstate->stunnedCrew);
    diff_unload_before_load();
    object_unload_all();
    object_read_diff_chunks(file);
    fread(&n, 4, 1, file);
    if (n != 0x10101010) {
        trace("Didn't find correct chunk id.\n");
        return;
    }
    fread(&g_vmstate->flag0, 1, 1, file);
    fread(&g_vmstate->phaserSetting, 4, 1, file);
    fread(&selected, 4, 1, file);
    g_vmstate->selectedId = 0xffffffff;
    g_vmstate->selected = 0;
    fread(&g_vmstate->teamLeadId, 4, 1, file);
    fread(&g_vmstate->screen, 4, 1, file);
    fread(&g_vmstate->world, 4, 1, file);
    fread(&g_vmstate->nextEntrance, 4, 1, file);
    fread(&g_vmstate->entrance, 4, 1, file);
    fread(&g_vmstate->beamScreen, 4, 1, file);
    fread(&g_vmstate->beamWorld, 4, 1, file);
    fread(&g_vmstate->beamEntrance, 4, 1, file);
    if (g_vmstate->phaser_map != 0) {
        mem_free(g_vmstate->phaser_map, "..\\newobj\\diff.cpp", 0x5e9);
    }
    g_vmstate->phaser_map = loader_load_phaser_map(0);
    if (g_vmstate->teamLeadId != 0xffffffff && g_vmstate->world < 10) {
        g_vmstate->teamLead = object_find(g_vmstate->teamLeadId);
    } else {
        g_vmstate->teamLead = 0;
    }
    load_screen(g_vmstate->screen, 1);
    diff_fix_list_pointers(file);
    g_vmstate->selectedId = selected;
    if (selected != 0xffffffff && g_vmstate->world < 10) {
        g_vmstate->selected = object_find(selected);
    } else {
        g_vmstate->selected = 0;
    }
    if (g_vmstate->selected != 0) {
        g_vmstate->awayTeam = lists_append(g_vmstate->awayTeam, g_vmstate->selected);
    }
    g_away_person = selected;
    fread(&n, 4, 1, file);
    if (n != 0x02020202) {
        trace("Didn't find correct chunk id.\n");
        return;
    }
    do {
        n = fread(&record, sizeof(record), 1, file);
        if (record.id != 0xffffffff) {
            object = object_find(record.id);
            if (object != 0) {
                if (!lists_find_node(g_vmstate->awayTeam, object)) {
                    g_vmstate->awayTeam = lists_append(g_vmstate->awayTeam, object);
                }
                object->diff_read_lists(&record);
                diff_apply_screen(object);
            }
        }
    } while (record.id != 0xffffffff && n == 1);
    do {
        n = fread(&record, sizeof(record), 1, file);
        if (record.id != 0xffffffff) {
            object = object_find(record.id);
            if (object != 0) {
                if (!lists_find_node(g_vmstate->stunnedCrew, object)) {
                    g_vmstate->stunnedCrew = lists_append(g_vmstate->stunnedCrew, object);
                }
                object->diff_read_lists(&record);
                diff_apply_screen(object);
            }
        }
    } while (record.id != 0xffffffff && n == 1);
    do {
        n = fread(&record, sizeof(record), 1, file);
        if (record.id != 0xffffffff) {
            object = object_find(record.id);
            if (object != 0) {
                if (!lists_find_node(g_vmstate->lists[L_ORIGINAL_TEAM], object)) {
                    g_vmstate->lists[L_ORIGINAL_TEAM] = lists_append(g_vmstate->lists[L_ORIGINAL_TEAM], object);
                }
                object->diff_read_lists(&record);
                diff_apply_screen(object);
            }
        }
    } while (record.id != 0xffffffff && n == 1);
    fread(&n, 4, 1, file);
    if (n != 0x20202020) {
        trace("Didn't find correct chunk id.\n");
        return;
    }
    do {
        n = fread(&member, sizeof(member), 1, file);
        if (member.object_id != 0xffffffff) {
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
                case 0:
                    if (!lists_find_node(g_vmstate->crewAboard, object)) {
                        g_vmstate->crewAboard = lists_append(g_vmstate->crewAboard, object);
                    }
                    object->screen = -1;
                    break;
                case 3:
                    if (!lists_find_node(g_vmstate->lists[L_INVENTORY], object)) {
                        g_vmstate->lists[L_INVENTORY] = lists_append(g_vmstate->lists[L_INVENTORY], object);
                        object->flags.packed |= 0x40;
                        if (object->id != 0x7002) {
                            awayteam_inventory_add(object->id);
                        }
                        object->x = -1;
                        object->y = -1;
                    }
                    break;
                case 4:
                    if (!lists_find_node(g_vmstate->lists[L_SHIP_INVENTORY], object)) {
                        g_vmstate->lists[L_SHIP_INVENTORY] = lists_append(g_vmstate->lists[L_SHIP_INVENTORY], object);
                    }
                    break;
                case 5:
                    if (!lists_find_node(g_vmstate->lists[L_ACTION_SQUARES], object)) {
                        g_vmstate->lists[L_ACTION_SQUARES] = lists_append(g_vmstate->lists[L_ACTION_SQUARES], object);
                    }
                    break;
                case 6:
                    if (!lists_find_node(g_vmstate->lists[L_STUNNED], object)) {
                        g_vmstate->lists[L_STUNNED] = lists_append(g_vmstate->lists[L_STUNNED], object);
                    }
                    break;
                case 7:
                    if (!lists_find_node(g_vmstate->lists[L_ON_SCREEN], object)) {
                        g_vmstate->lists[L_ON_SCREEN] = lists_append(g_vmstate->lists[L_ON_SCREEN], object);
                    }
                    break;
                case 8:
                    if (!lists_find_node(g_vmstate->lists[L_SHIP_VOICED], object)) {
                        g_vmstate->lists[L_SHIP_VOICED] = lists_append(g_vmstate->lists[L_SHIP_VOICED], object);
                    }
                    break;
                case 9:
                    if (!lists_find_node(g_vmstate->lists[L_UNUSED_98], object)) {
                        g_vmstate->lists[L_UNUSED_98] = lists_append(g_vmstate->lists[L_UNUSED_98], object);
                    }
                    break;
                case 10:
                    if (!lists_find_node(g_vmstate->lists[L_SPRITES], object)) {
                        g_vmstate->lists[L_SPRITES] = lists_append(g_vmstate->lists[L_SPRITES], object);
                    }
                    break;
                case 11:
                    if (!lists_find_node(g_vmstate->lists[L_SCALED], object)) {
                        g_vmstate->lists[L_SCALED] = lists_append(g_vmstate->lists[L_SCALED], object);
                    }
                    break;
                case 13:
                    if (!lists_find_node(g_vmstate->lists[L_TIMED], object)) {
                        g_vmstate->lists[L_TIMED] = lists_append(g_vmstate->lists[L_TIMED], object);
                    }
                    break;
                case 14:
                    if (!lists_find_node(g_vmstate->lists[L_UNUSED_AC], object)) {
                        g_vmstate->lists[L_UNUSED_AC] = lists_append(g_vmstate->lists[L_UNUSED_AC], object);
                    }
                    break;
                case 15:
                    if (!lists_find_node(g_vmstate->beamQueue, object)) {
                        g_vmstate->beamQueue = lists_append(g_vmstate->beamQueue, object);
                    }
                    break;
                case 16:
                    if (!lists_find_node(g_vmstate->unused_b4, object)) {
                        g_vmstate->unused_b4 = lists_append(g_vmstate->unused_b4, object);
                    }
                    break;
                case 17:
                    break;
                default:
                    trace("Unknown object type %d\n", member.list_kind);
                    break;
                }
            }
        }
    } while (member.list_kind != 0x11 && n == 1);
    fread(&g_vmstate->unused_60, 1, 1, file);
    fread(&g_vmstate->unused_64, 4, 1, file);
    fread(g_vmstate->unused_68, 0xc, 1, file);
    fread(&g_vmstate->unused_b8, 1, 1, file);
    fread(&value, 4, 1, file);
    if (value != 0xffffffff) {
        g_vmstate->unused_bc = object_find(value);
    } else {
        g_vmstate->unused_bc = 0;
    }
    fread(&g_vmstate->unused_c4, 4, 1, file);
    fread(&g_vmstate->unused_c0, 4, 1, file);
    fread(g_vmstate->unused_c8, 8, 1, file);
    fread(&g_vmstate->hintLevel, 4, 1, file);
    if (g_vmstate->awayTeam != 0) {
        byte placement = g_vmstate->startup.argument_20 ? (char)1 : (char)0;

        screen_place_away_team(g_vmstate->awayTeam, placement, 0, 0);
        screen_place_away_team(g_vmstate->lists[L_STUNNED], placement, 0, 0);
        screen_place_away_team(g_vmstate->lists[L_ORIGINAL_TEAM], placement, 0, 0);
        away_ui_build();
        awayteam_current_person_set(1);
    }
    node = (SavedListNode *)g_vmstate->stunnedCrew;
    while (node != 0) {
        object = (Object *)node->data;
        if (object != 0) {
            int step;

            if (diff_object_has_any(object->id)) {
                object->apply_diffs();
            }
            if (object->sprite == 0) {
                if (object->spriteId != -1) {
                    object->sprite = new ("..\\newobj\\diff.cpp", 0x6e9) Sprite(sprite_file_name(g_sprite_list, object->spriteId, 0), 1);
                    object->spriteKind = 1;
#if defined(PLATFORM_MAC)
                    *(Object **)((char *)object->sprite + 0xa4) = object;
#else
                    bridge_sprite_set_object(object->sprite, object);
#endif
                    if (object->screen != g_vmstate->screen) {
                        sprite_place(object->sprite, object->x, object->y, object->region);
                        if (object->anim >= 0) {
                            sprite_set_animation(object->sprite, object->anim);
                            step = 0;
                            while (!(SPRITE_FLAGS(object->sprite) & 4) && step++ < 20) {
                                sprite_step(object->sprite);
                            }
                        }
                        sprite_hide(object->sprite);
                    }
                }
            }
            if (g_vmstate->screen == diff_find_screen(object->id)) {
                if (object->x != -1 && object->y != -1) {
                    int scale;

                    sprite_place(object->sprite, object->x, object->y, object->region);
                    awaycurs_depth_scale_at(2, object->x, object->y, &object->region, &scale);
                    sprite_set_scale(object->sprite, scale);
                }
#if defined(PLATFORM_MAC)
                *(int *)((char *)object->sprite + 0x10) = -object->y;
                *(dword *)(g_sprite_window + 0x14) |= 0x4000;
#else
                adminmnu_set_layer(object->sprite, -object->y);
#endif
                if (object->anim >= 0) {
#if defined(PLATFORM_MAC)
                    *(dword *)((char *)object->sprite + 0x38) |= 1;
                    *(dword *)((char *)object->sprite + 0x14) = (*(dword *)((char *)object->sprite + 0x14) & 0xfffffddf) | 0x1c;
#else
                    newwins_sprite_show(object->sprite);
#endif
                    sprite_set_animation(object->sprite, object->anim);
                    step = 0;
                    while (!(SPRITE_FLAGS(object->sprite) & 4) && step++ < 20) {
                        sprite_step(object->sprite);
                    }
                    sprite_update_all(g_sprite_list, 1);
                } else {
                    sprite_hide(object->sprite);
                }
            }
            node = node->next;
        }
    }
    trigger_load_saved(file);
    for (;;) {
        fread(&value, 4, 1, file);
        if (value == 0xffffffff) {
            break;
        }
        line = (char *)mem_alloc(value, "txtdraw", "..\\newobj\\diff.cpp", 0x71c);
        fread(line, value, 1, file);
        talk_dispatch_line(g_vmstate->world, 0, 0, line, 0xffffffff, 0xffffffff, 0xffffffff);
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
void diff_write_chain(const Object *object, CoreDiff *record)
{
    Diff *old = 0;

    old = diff_find(object->id, DIFF_CORE);
    if (old == 0)
        old = diff_find(object->id, DIFF_CREATED);
    if (old != 0) {
        object_diff_chain_remove(old);
        record->value = 0;
    }
    record->kind = DIFF_CORE;
    record->id = object->id;
    record->flags.packed = object->flags.packed;
    record->state = object->state;
    record->layer = object->layer;
    record->animation = object->anim;
    record->sprite_id = object->spriteId;
    record->x = object->x;
    record->y = object->y;
    record->z = object->z;
    record->universe_x = object->universeX;
    record->universe_y = object->universeY;
    record->universe_z = object->universeZ;
    record->unused_28 = object->unused_28;
    record->unused_2c = object->unused_2c;
    record->screen = object->screen;
    record->exit_cursor = object->exitCursor;
    record->exit_flags = object->exitFlags;
    record->voice_id = object->voiceId;
    record->voice_group = object->voiceGroup;
    record->voice_subgroup = object->voiceSubgroup;
    record->width = object->width;
    record->height = object->height;
    strcpy(record->name, object->name);
    strcpy(record->talk, object->talk);
    record->unused_c0 = object->unused_c0;
    record->unused_c1 = object->unused_c1;
    record->region = object->region;
    record->unused_c8 = object->unused_c8;
    record->walk_type = object->walkType;
    record->transition = object->transition;
    record->skills = object->skills;
    record->timer = object->timer;
    record->unused_f0 = object->unused_f0;
    record->remaining_time = object->timer - diff_game_clock();
}

/** @brief Restores a crew-list object from the core record in a save.
 *  @note [dec] DOS 0xaf53a, Mac 0x16330c. Both restore the same fields
 *  as the regular core-diff path, but the record comes from the caller
 *  and phaser state is restored separately.
 *  @note [asm] Watcom 10.0a uses a direct byte load at record offset +0xcc. */
void Object::diff_read_lists(const CoreDiff *diff)
{
    this->timerDeadline = diff->remaining_time + diff_game_clock();
    this->screen = diff->screen;
    this->exitCursor = diff->exit_cursor;
    this->exitFlags = diff->exit_flags;
    this->width = diff->width;
    this->height = diff->height;
    this->x = diff->x;
    this->y = diff->y;
    this->z = diff->z;
    this->universeX = diff->universe_x;
    this->universeY = diff->universe_y;
    this->universeZ = diff->universe_z;
    this->layer = diff->layer;
    this->anim = diff->animation;
    this->spriteId = diff->sprite_id;
    this->region = diff->region;
    this->flags.packed = diff->flags.packed;
    this->state = diff->state;
    this->unused_c8 = diff->unused_c8;
    this->walkType = diff->walk_type;
    memcpy(this->name, diff->name, sizeof(this->name));
    this->transition = diff->transition;
    this->skills = diff->skills;
    this->timer = diff->timer;
    this->timerDeadline = diff->remaining_time + diff_game_clock();
    memcpy(this->talk, diff->talk, sizeof(this->talk));
    this->unused_28 = diff->unused_28;
    this->unused_2c = diff->unused_2c;
    this->voiceId = diff->voice_id;
    this->voiceGroup = diff->voice_group;
    this->voiceSubgroup = diff->voice_subgroup;
    this->unused_c0 = diff->unused_c0;
    this->unused_c1 = diff->unused_c1;
    this->unused_f0 = diff->unused_f0;
}

/** @brief Saves the walk and action queues with object IDs in place of pointers.
 *  @note [dec] DOS 0xaf75b, Mac 0x1634b8. Both write a tag and count,
 *  followed by 24 bytes per item. The three unused bytes are written
 *  as zero here. Both original readers ignore them. */
void diff_write_lists(FILE *file)
{
    SavedQueuedAction record;
    int count;
    ActionQueueNode *node;
    QueuedAction *action;
    dword tag;

    tag = SAVE_WALK_QUEUE;
    fwrite(&tag, sizeof(tag), 1, file);
    count = 0;
    for (node = g_delayed_actions; node != 0; node = node->next, count++)
        ;
    fwrite(&count, sizeof(count), 1, file);
    if (count != 0) {
        for (node = g_delayed_actions; node != 0; node = node->next) {
            action = node->action;
            record.object_id = action->object != 0 ? action->object->id : -1;
            record.kind = action->kind;
            record.parameters[0] = action->parameters[0];
            record.parameters[1] = action->parameters[1];
            record.parameters[2] = action->parameters[2];
            record.parameters[3] = action->parameters[3];
            fwrite(&record, sizeof(record), 1, file);
        }
    }
    tag = SAVE_ACTION_QUEUE;
    fwrite(&tag, sizeof(tag), 1, file);
    count = 0;
    for (node = g_action_queue; node != 0; node = node->next, count++)
        ;
    fwrite(&count, sizeof(count), 1, file);
    if (count != 0) {
        for (node = g_action_queue; node != 0; node = node->next) {
            action = node->action;
            record.object_id = action->object != 0 ? action->object->id : -1;
            record.kind = action->kind;
            record.parameters[0] = action->parameters[0];
            record.parameters[1] = action->parameters[1];
            record.parameters[2] = action->parameters[2];
            record.parameters[3] = action->parameters[3];
            fwrite(&record, sizeof(record), 1, file);
        }
    }
}

/** @brief Rebuilds the walk and action queues, resolving saved IDs to live objects.
 *  @note [dec/asm] DOS 0xaf938, Mac 0x1636d0. Both clear the old queues
 *  first and prepend each restored item. In the walk queue, -1
 *  bypasses lookup. The action queue always calls object_find.
 *  @note [asm] Watcom 10.0a changes the branch layout around lookup
 *  and chooses different registers for the restored fields. */
void diff_fix_list_pointers(FILE *file)
{
    SavedQueuedAction record;
    int count, index;
    QueuedAction *action;
    dword tag;

    lists_free(g_delayed_actions, (ListRelease)mem_free);
    g_delayed_actions = 0;
    lists_free(g_action_queue, (ListRelease)mem_free);
    g_action_queue = 0;

    fread(&tag, sizeof(tag), 1, file);
    if (tag != SAVE_WALK_QUEUE) {
        trace("%s\n", "Chunk type <walk queue> not found.");
        trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\newobj\\diff.cpp", 0x817);
        diff_fatal("Chunk type <walk queue> not found.");
    }
    fread(&count, sizeof(count), 1, file);
    if (count != 0) {
        for (index = 0; index < count; index++) {
            action = (QueuedAction *)mem_alloc(sizeof(QueuedAction), "CTX", "..\\newobj\\diff.cpp", 0x81f);
            fread(&record, sizeof(record), 1, file);
            action->object = record.object_id != -1 ? object_find(record.object_id) : 0;
            action->kind = record.kind;
            action->parameters[0] = record.parameters[0];
            action->parameters[1] = record.parameters[1];
            action->parameters[2] = record.parameters[2];
            action->parameters[3] = record.parameters[3];
            g_delayed_actions = (ActionQueueNode *)lists_push_front(g_delayed_actions, action);
        }
    }

    fread(&tag, sizeof(tag), 1, file);
    if (tag != SAVE_ACTION_QUEUE) {
        trace("%s\n", "Chunk type <walk queue> not found.");
        trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\newobj\\diff.cpp", 0x831);
        diff_fatal("Chunk type <walk queue> not found.");
    }
    fread(&count, sizeof(count), 1, file);
    if (count != 0) {
        for (index = 0; index < count; index++) {
            action = (QueuedAction *)mem_alloc(sizeof(QueuedAction), "CTX", "..\\newobj\\diff.cpp", 0x839);
            fread(&record, sizeof(record), 1, file);
            action->object = object_find(record.object_id);
            action->kind = record.kind;
            action->parameters[0] = record.parameters[0];
            action->parameters[1] = record.parameters[1];
            action->parameters[2] = record.parameters[2];
            action->parameters[3] = record.parameters[3];
            g_action_queue = (ActionQueueNode *)lists_push_front(g_action_queue, action);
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
    scaled += 0x80;
    scaled >>= 8;
    return scaled;
}
