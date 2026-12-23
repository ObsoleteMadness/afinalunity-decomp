#ifndef TREK_GAME_WINDOW_H
#define TREK_GAME_WINDOW_H

#include "platform.h"

/** A plain window over an object, as the room code sees it; window.h lays it out as NewwinsWindow. */
class GameWindow {
public:
    ~GameWindow();                                       /**< DOS 0x1af91 */
    void operator delete(void *p) { util_free(p); }
    GameWindow(void *parent, int left, int top, int right, int bottom, int unknown);   /**< DOS 0x1ae45 */
    void *operator new(unsigned size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
    byte reserved_00[0x14];
    byte flags;                                          /**< +0x14 bit 8: redraw [inf] */
    byte flags_15;                                       /**< +0x15 bit 2: set for an object that is neither visible (0x20) nor 0x80 [inf] */
    byte reserved_16[0x22];
};

#endif
