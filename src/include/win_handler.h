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

/** What an event handler returns.  0 or more ends the event loop with that number: a Screen, an answer or a button. */
enum EventResult {
    EVENT_PASS_ON = -1,            /**< not dealt with, or others may see it too: the next handler or window gets the event */
    EVENT_DONE = -2,               /**< dealt with: nothing else gets it.  While drawing: the window has marked its area itself */
    EVENT_CLOSE = -3,              /**< ends the event loop without an answer */
    EVENT_REPEAT_PRESS = -4,       /**< the press is given again while the button is held down (scroll buttons) */
    EVENT_DROP_PRESSES = -5        /**< done, and the other clicks that wait are thrown away */
};

/** A newwins window event handler (0x14 bytes), added to a window by newwins_add_item: the event, an argument passed to the
 *  callback, and the callback. */
struct WinHandler {
    WinEventType event;            /**< +0x00 */
    byte _pad01[3];
    long id;                       /**< +0x04 number given by newwins_add_item, for newwins_remove_item */
    long untouched_after_id;   /**< +0x08 */
    intptr arg;                    /**< +0x0c */
    void *callback;                /**< +0x10 */
};

/** Fills in the WinHandler @p item and adds it to @p window: @p function(argument) runs at every @p what.  The value is the number
 *  newwins_remove_item takes. */
#define ADD_HANDLER(window, item, what, argument, function) \
    ((item).event = (what), (item).arg = (intptr)(argument), (item).callback = (void *)(function), (window)->add_item(&(item)))

#endif
