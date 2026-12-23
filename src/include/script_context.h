/** @file script_context.h
 *  @brief What a script of an object is run with: the action, the object, and who does it to it. */
#ifndef SCRIPT_CONTEXT_H
#define SCRIPT_CONTEXT_H

#include "types.h"
class Object;

/** What a script entry runs for: the action and the objects involved (allocator tag `CTX`). [asm] 0xa27a7 prints
 *  these fields when a result type is out of range. */
struct CTX {
    byte action;                 /**< +0x00 */
    byte _pad01[3];
    Object *my;                  /**< +0x04 the object whose script runs */
    int other;                   /**< +0x08 */
    int who;                     /**< +0x0c the object acting (a crew member: < 0x10) */
    int x, y;                    /**< +0x10 */
};

/** Fills in the context of a script that the battle starts for an object: no other object, nobody acting on it. */
#define BATTLE_EVENT(event, object) \
  event.action = ACTION_TALK_BATTLE; \
  event.my = object; \
  event.other = -1; \
  event.who = 0; \
  event.x = -1; \
  event.y = -1

typedef char check_sizeof_CTX[DOS_SIZE(CTX, 0x18) ? 1 : -1];

#endif
