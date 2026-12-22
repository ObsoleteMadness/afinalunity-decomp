#ifndef TREK_NEWWINS_H
#define TREK_NEWWINS_H

#include "sprite.h"
#include "win_handler.h"

/** A window managed by lib/newwins.cpp (0x38 bytes). */
class NewwinsWindow {
public:
    /** DOS 0x1ae45 (newwins_1ae45): a child of parent covering (left, top) .. (right, bottom). */
    NewwinsWindow(void *parent,int left,int top,int right,int bottom,int flags);         /**< DOS 0x1ae45 */
    ~NewwinsWindow();                                   /**< DOS 0x1af91 newwins_1af91 */
    void *operator new(size_t size,const char *file,int line) { return util_alloc_zeroed(size,file,line); }
    void operator delete(void *p) { util_free(p); }
    byte data[0x38];
};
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
