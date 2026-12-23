/** @file diff.h
 *  @brief Change records shared by the object database and save code. */
#ifndef TREK_DIFF_H
#define TREK_DIFF_H

#include "types.h"
struct ListNode;

enum DiffKind {
    DIFF_CREATED = 1, DIFF_CORE = 2, DIFF_PHASER = 4,
    DIFF_SCREEN = 8, DIFF_STARTUP = 0x10, DIFF_COUNTERS = 0x20
};

enum DiffRecordSize {
    DIFF_CREATED_BYTES = 0x34, DIFF_CORE_BYTES = 0xe4,
    DIFF_PHASER_BYTES = 0x24, DIFF_SCREEN_BYTES = 0x1c,
    DIFF_STARTUP_BYTES = 0x38
};

struct Diff;

/** Prefix present in every diff record. */
struct DiffHeader {
    dword id;
    dword kind;
    dword value;
    Diff *next;
};
#define DIFF_HEADER_FIELDS "i3 p "      /* in a file (file_layout.h) */

/** Basic diff record. The last word depends on the kind. */
struct Diff : DiffHeader {
    union {
        void *counters;  /**< Counter records for DIFF_COUNTERS. */
        int world;       /**< World ID for DIFF_SCREEN and DIFF_STARTUP. */
    };
};

/** The screen diff extends the common record by two words. */
struct ScreenDiff : Diff {
    int screen;
    int original_screen;
};

extern Diff *g_diff_chain;

/** In-memory startup parameters beginning at the screen ID. */
struct ScreenStartup {
    short screen;
    byte _pad02[2];
    int target;
    signed char action;          /**< +0x08 index into the startup action table (DOS 0x1683d0) */
    byte _pad09[3];
    int actor;
    int other;
    int x;
    int y;
    short advice_id;
    short advice_timer;
    byte no_walking;            /**< nonzero: the team cannot walk on this screen (no WALK verb) [asm] 0x38e38 */
    signed char can_call_ship;     /**< signed [asm] 0x3b13f */
    signed char events_hidden;
    byte _pad23;
};

/** One screen of the loaded world (allocator tag `slist`), built by screen_load_world_tables (DOS 0xa0da4) from
 *  w_<world>scrn.bst, w_<world>strt.bst and w<world><screen>obj.bst. */
struct WorldScreen {
    int screen;
    int count;                   /**< +0x04 entries of objects */
    ScreenStartup startup;       /**< +0x08 */
    int objects[1];              /**< +0x2c the ids of the screen's objects (count of them) */
};

extern ListNode *g_world_screens;  /* DOS 0x21154c, Mac TOC reference 0x1000149c. */

void diff_record_startup(ScreenStartup *startup);
void diff_apply_startup(ScreenStartup *startup);

#if !defined(PLATFORM_MAC)
extern "C" int g_game_clock;
#define diff_game_clock() g_game_clock
#else
dword diff_game_clock();
#if defined(PLATFORM_MAC)
/* Clock base and TickCount anchor at TOC references 0x10000374 and 0x10000370. */
extern dword g_mac_clock_base, g_mac_tick_base;
dword compat_mac_ticks(void);
#endif
#endif

Diff *diff_find(int object_id, int kind);
void *object_diff_alloc(int bytes, const char *tag);
void object_diff_chain_add(Diff *diff);
void object_diff_chain_remove(Diff *diff);
bool object_has_counter_diff(int id);
void object_free_diffs();

#include <stdio.h>

/* functions of diff */
struct CounterDiff;
class Object;
dword diff_add_object_to_screen(int screen, int world);
int diff_find_screen(int object_id);
byte diff_find_startup(int screen);
void diff_fix_list_pointers(FILE *file);
void diff_load(FILE *file);
bool diff_object_has_any(int object_id);
unsigned short diff_random(unsigned short range);
void diff_remove_screen(int object_id);
int diff_run_triggers(void);
void diff_save(FILE *file);
int diff_screen_move_direction(int object_id, int screen);
void diff_unload_before_load(void);
void diff_write_list_member(FILE *file, ListNode *node, int list_kind);
void diff_write_lists(FILE *file);
CounterDiff *object_find_counter(Diff *diff, int order, int slot);
void object_read_diff_chunks(FILE *file);
void object_write_diff(FILE *file);
dword saveio_objects(FILE *file, int mode);
#endif
