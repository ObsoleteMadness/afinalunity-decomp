/** @file trigger.h
 *  @brief The trigger records of TRIGGER.DAT and of the dynamic triggers (newobj/trigger.cpp).
 *
 *  A trigger fires its target object's action (static triggers, from TRIGGER.DAT) or runs a handler stored after the
 *  record (dynamic triggers, created at run time with `payload` bytes after the record).  trigger_tick runs the test
 *  of each enabled trigger through the table at DOS 0x168420, indexed by Trigger::kind.
 *  docs/engine/vm-functions.md describes the four kinds. */
#ifndef TREK_TRIGGER_H
#define TREK_TRIGGER_H

#include "platform.h"
#include <stdio.h>

/** Trigger::kind values; the record is TRIGGER_SIZE_* bytes, plus `payload` bytes for a dynamic trigger. */
enum TriggerKind {
    TRIGGER_NORMAL = 0,      /**< 0x18 bytes; always passes */
    TRIGGER_TIMER = 1,       /**< 0x20 bytes; passes every timer.period seconds (0x123 clock units each) */
    TRIGGER_PROXIMITY = 2,   /**< 0x28 bytes; passes when an object enters or leaves a sphere */
    TRIGGER_NEVER = 3        /**< 0x1c bytes; never passes */
};

/** Bytes of a record of each kind, without the payload. */
enum { TRIGGER_NORMAL_BYTES = 0x18, TRIGGER_TIMER_BYTES = 0x20, TRIGGER_PROXIMITY_BYTES = 0x28, TRIGGER_NEVER_BYTES = 0x1c };

/** Triggers of the story (trigger.dat) that the code itself reads or turns on; the names are those of the data [data]. */
enum StoryTrigger {
    TRIGGER_FORCE_GARIDIANS = 2, TRIGGER_STARBASE = 8, TRIGGER_STANDARD_ORBIT = 10, TRIGGER_GARIDIAN_SECTOR = 0x15,
    TRIGGER_LAB_CORE_DUMP = 0x45, TRIGGER_LAB_COWARDICE = 0x47,
    TRIGGER_ENCOUNTERS = 0xd0      /**< the first of sixteen */
};

#pragma pack(1)
/** One trigger.  The layout is the file layout of TRIGGER.DAT and of the saved dynamic triggers [asm]. */
struct Trigger {
    int id;                      /**< +0x00 */
    byte payload;                /**< +0x04 bytes of handler data after the record; 0 = a static trigger */
    byte changed;                /**< +0x05 set when a TRIGGER result changed `enabled`; only those are saved */
    byte on_mission;             /**< +0x06 tested only by trigger_tick calls with the same value */
    byte _pad07;
    int kind;                    /**< +0x08 TriggerKind */
    int target;                  /**< +0x0c the object whose action a static trigger performs */
    byte enabled;                /**< +0x10 */
    byte chance;                 /**< +0x11 TRIGGER_NEVER: capped at 100; 0xff = off [asm] 0xa6803 */
    short x;                     /**< +0x12 TRIGGER_PROXIMITY: the sphere's centre, when `to` is -1 */
    union {
        /** TRIGGER_TIMER */
        struct {
            int period;          /**< +0x14 seconds */
            dword last;          /**< +0x18 the clock when it last fired; 0 = not started */
            dword next;          /**< +0x1c the clock when it fires next */
        } timer;
        /** TRIGGER_PROXIMITY */
        struct {
            short y, z;          /**< +0x14 */
            short radius;        /**< +0x18 */
            short _pad1a;
            int from;            /**< +0x1c the object that moves */
            int to;              /**< +0x20 the object at the centre; -1 = the point (x, y, z) */
            byte inside;         /**< +0x24 passes outside the radius (0) or inside it (1) */
            byte _pad25[3];
        } proximity;
        /** TRIGGER_NEVER */
        struct {
            dword deadline;      /**< +0x14 */
            dword last;          /**< +0x18 */
        } never;
    };
};
/** The data after a dynamic trigger's record: what happens when it fires (univrtns_call_handler). */
struct TriggerHandler;
typedef void (*TriggerHandlerFunction)(TriggerHandler *handler);
struct TriggerHandler {
    byte untouched_at_start[0x1f + sizeof(void *)];   /**< +0x00 */
    byte is_known;                 /**< +0x23 the body was known when the course was set */
    byte has_effect;               /**< +0x24 the body does something to the ship */
    byte untouched_after_has_effect[7];   /**< +0x25 */
    TriggerHandlerFunction run;    /**< +0x2c or 0 */
};
#pragma pack()

Trigger *trigger_find_by_id(int id);                   /**< DOS 0xa6885 */
void trigger_tick(signed char on_mission);             /**< DOS 0xa64e4 */
void trigger_load_dat();                               /**< DOS 0xa6972 */
void trigger_save(FILE *file);                         /**< DOS 0xa6a29 */
void trigger_load_saved(FILE *file);                   /**< DOS 0xa6acf */
Trigger *trigger_create_dynamic(int kind, int payload);   /**< DOS 0xa73a7 */
void trigger_remove_dynamic(Trigger *trigger);         /**< DOS 0xa74bd */
void trigger_remove_all_dynamic();                     /**< DOS 0xa750b */
void trigger_free_all();                               /**< DOS 0xa7573 */
void trigger_resume_after_pause(char paused);          /**< DOS 0xa7611 */
void trigger_restart_timers();                         /**< DOS 0xa76c9 */

#include "types.h"

/* functions of trigger */
bool trigger_test_never(Trigger *trigger);
bool trigger_test_normal(Trigger *trigger);
char trigger_test_proximity(Trigger *trigger);
bool trigger_test_timer(Trigger *trigger);
void trigger_write_dynamic(Trigger *trigger, int op, FILE *file);
void trigger_write_static(Trigger *trigger, int op, FILE *file);
#endif
