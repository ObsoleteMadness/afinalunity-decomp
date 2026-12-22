#ifndef TREK_WIN_HANDLER_H
#define TREK_WIN_HANDLER_H

#include "types.h"

/** Window events.  An enum of small values: Watcom stores and compares it as one byte. */
enum WinEventType {
    WIN_DRAG = 1,                  /**< the mouse moved with the left button down */
    WIN_MOVE = 2,                  /**< the mouse moved */
    WIN_PRESS = 3, WIN_RELEASE = 4,
    WIN_KEY = 5,
    WIN_ENTER = 6, WIN_LEAVE = 7,
    WIN_DRAW = 8,
    WIN_IDLE = 9,
    WIN_POLL = 10,                 /**< every turn of the event loop */
    WIN_RIGHT_PRESS = 11, WIN_RIGHT_RELEASE = 12
};

/** A newwins window event handler (0x14 bytes), added to a window by newwins_add_item: the event, an argument passed to the
 *  callback, and the callback. */
struct WinHandler {
    WinEventType event;            /**< +0x00 */
    byte reserved_01[3];
    long id;                       /**< +0x04 number given by newwins_add_item, for newwins_remove_item */
    long reserved_08;
    long arg;                      /**< +0x0c */
    void *callback;                /**< +0x10 */
};

#endif
