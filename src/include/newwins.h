#ifndef TREK_NEWWINS_H
#define TREK_NEWWINS_H

#include "sprite.h"
#include "win_handler.h"

/** A rectangle of a window or sprite: inclusive screen coordinates. */
struct WindowRect {
    short left, top, right, bottom;
};

/** Bits of NewwinsWindow::flags. */
#define WIN_REDRAW 4               /**< draw the window at the next pass */
#define WIN_DISABLED 0x1000        /**< a button that cannot be clicked */

/** What a window's event callback gets as its third argument. */
struct WinInput {
    long key;                      /**< +0x00 the key of a key event; 1 while a conversation pumps the events [inf] */
    long unknown_04[2];
    long x;                        /**< +0x0c the mouse */
    long y;                        /**< +0x10 */
    long unknown_14[7];
};

/** A window managed by lib/newwins.cpp (0x38 bytes). */
class NewwinsWindow {
public:
    /** DOS 0x1ae45 (newwins_1ae45): a child of parent covering (left, top) .. (right, bottom). */
    NewwinsWindow(void *parent,int left,int top,int right,int bottom,int flags);         /**< DOS 0x1ae45 */
    ~NewwinsWindow();                                   /**< DOS 0x1af91 newwins_1af91 */
    void *operator new(size_t size,const char *file,int line) { return util_alloc_zeroed(size,file,line); }
    void operator delete(void *p) { util_free(p); }
    byte unknown_00[0x14];
    unsigned long flags;           /**< +0x14 WIN_* bits */
    WindowRect inner;              /**< +0x18 relative to the parent [inf] */
    WindowRect rect;               /**< +0x20 on the screen */
    byte unknown_28[0x10];
};
typedef char check_sizeof_NewwinsWindow[sizeof(NewwinsWindow) == 0x38 ? 1 : -1];

/** A newwins image button (lib/newwins.cpp, 0x4c bytes): three images and a click callback. */
class NewwinsButton {
public:
    /** DOS 0x1c959 (newwins_1c959). */
    NewwinsButton(void *parent,int left,int top,int right,int bottom,long up,long down,long off,void *callback);   /**< DOS 0x1c959 */
    ~NewwinsButton();                                   /**< DOS 0x1cad6 newwins_1cad6 */
    void operator delete(void *p) { util_free(p); }
    void *operator new(size_t size,const char *file,int line) { return util_alloc_zeroed(size,file,line); }
    byte unknown_00[0x14];
    unsigned short flags;          /**< +0x14 4 redraw, 0x1000 disabled [inf] (WindowHead::flags) */
    byte unknown_16[0x36];
};

#endif
