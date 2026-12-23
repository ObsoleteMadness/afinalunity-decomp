/** @file result_status.h
 *  @brief The status bits of an action: what a condition, a result list and object_perform_action give back. */
#ifndef TREK_RESULT_STATUS_H
#define TREK_RESULT_STATUS_H

/** Return bits of a result. */
enum { RESULT_STOP_HERE = 0x800, RESULT_RAN = 0x8000 };

/** The other bits an action gives back: why nothing happened.  lib3d_stock_fail_line picks the excuse that is spoken by them. */
#define FAIL_OTHER_OBJECT 2            /**< used with the wrong object */
#define FAIL_TOO_FAR 4                 /**< out of reach, or no way there */
#define FAIL_SKILL 8
#define FAIL_NO_OBJECT 0x10            /**< the object or the person was not found */
#define FAIL_OTHER_POSITION 0x20       /**< the other object is somewhere else */
#define FAIL_POSITION 0x40             /**< a checked object is somewhere else */
#define FAIL_WRONG_PERSON 0x80         /**< not this person, or not in the away team */
#define FAIL_INVENTORY 0x100           /**< carried or not, against the condition */
#define FAIL_NOT_ACTIVE 0x200
#define FAIL_SCREEN 0x400
#define FAIL_STATE 0x1000
#define RESULT_OTHER_MATCHED 0x2000    /**< not a failure: the condition asked for just this other object */
#define FAIL_NOTHING_TO_SAY 0x4000
#define FAIL_COUNTER_WAITING 0x10000   /**< "do when" its counter has run down */
#define FAIL_COUNTER_USED_UP 0x20000   /**< "do until" its counter has run down */
#define FAIL_STUNNED 0x40000
#define FAIL_PHASER 0x80000            /**< nothing to fire at, or the shooter cannot */
#define FAIL_TRICORDER 0x100000        /**< the tricorder finds nothing */
/** The bits that mean a condition has failed. */
#define RESULT_FAILED(status) ((status) & ~(RESULT_RAN | RESULT_OTHER_MATCHED))

#endif
