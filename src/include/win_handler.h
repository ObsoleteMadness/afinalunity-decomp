#ifndef TREK_WIN_HANDLER_H
#define TREK_WIN_HANDLER_H

#include "types.h"

/** A newwins window event handler (0x14 bytes), added to a window by newwins_add_item: the event, an argument passed to the
 *  callback, and the callback. */
struct WinHandler {
    unsigned char event;           /**< +0x00 3 click, 8 button, 10 idle tick */
    byte unknown_01[0xb];
    long arg;                      /**< +0x0c */
    void *callback;                /**< +0x10 */
};

#endif
