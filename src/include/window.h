/** @file window.h  The base of everything lib/newwins.cpp draws: windows, buttons and sprites. */
#ifndef TREK_WINDOW_H
#define TREK_WINDOW_H

#include <stddef.h>
#include "types.h"
#include "win_handler.h"

void *util_alloc_zeroed(size_t size,const char *file,int line);
void util_free(void *ptr);

/** A rectangle of a window or sprite: inclusive screen coordinates. */
struct WindowRect {
    short left, top, right, bottom;
};

/** Bits of NewwinsWindow::flags. */
#define WIN_ENTERED            1      /**< the mouse is inside */
#define WIN_UNCOVERED          2      /**< a change of another window touched this one: draw it, that window marks the screen area */
#define WIN_REDRAW             4      /**< draw the window at the next pass and mark its area */
#define WIN_RESTORE            8      /**< first put back what was saved from under the window */
#define WIN_CAPTURE            0x10   /**< save again what is under the window, before it is drawn */
#define WIN_FREE_SAVED         0x20   /**< the saved background is freed once it is put back */
#define WIN_SAVES_BACKGROUND   0x100  /**< what is under the window is kept in NewwinsWindow::saved */
#define WIN_HIDDEN             0x200  /**< not drawn, and it marks nothing */
#define WIN_MASKED             0x400  /**< drawn through a mask (MASK in a sprite script): such windows do not mark each other or those over them */
#define WIN_MODAL              0x800  /**< no event but WIN_DRAW and WIN_IDLE goes to the windows after this one */
#define WIN_DISABLED           0x1000 /**< a button that cannot be clicked */
#define WIN_OPAQUE             0x2000 /**< covers everything under it: windows wholly behind it are not drawn */
#define WIN_SORT               0x4000 /**< of the main window: the layers changed, sort the list */
/** The window moved or changed its size: restore, save and draw again. */
#define WIN_MOVED (WIN_REDRAW | WIN_RESTORE | WIN_CAPTURE)
/** The bits that a paint pass uses up. */
#define WIN_PASS_BITS (WIN_UNCOVERED | WIN_REDRAW | WIN_RESTORE | WIN_CAPTURE | WIN_FREE_SAVED)

/** What was on the screen under a window. */
struct WindowBackingStore {
    int capacity;                  /**< bytes allocated */
    short left, top, width, height;
    byte pixels[4];
};

/** A window managed by lib/newwins.cpp (0x38 bytes). */
class NewwinsWindow {
public:
    /** DOS 0x1ae45 (newwins_window_init): a child of parent covering (left, top) .. (right, bottom). */
    NewwinsWindow(NewwinsWindow *parent, int left, int top, int right, int bottom, int saves_background);         /**< DOS 0x1ae45 */
    ~NewwinsWindow();                                   /**< DOS 0x1af91 newwins_window_destroy */
    void *operator new(size_t size,const char *file,int line) { return util_alloc_zeroed(size,file,line); }
    void operator delete(void *p) { util_free(p); }
    NewwinsWindow *parent;         /**< +0x00 */
    NewwinsWindow *previous;       /**< +0x04 the sibling before this window */
    NewwinsWindow *next;           /**< +0x08 and after it */
    NewwinsWindow *child;          /**< +0x0c the first child */
    int layer;                     /**< +0x10 the drawing order: the lowest first */
    unsigned long flags;           /**< +0x14 WIN_* bits */
    WindowRect inner;              /**< +0x18 relative to the parent */
    WindowRect rect;               /**< +0x20 on the screen */
    int handler_count;             /**< +0x28 */
    unsigned long events;          /**< +0x2c a bit (1 << event) for each event there is a handler for */
    WinHandler *handlers;          /**< +0x30 */
    WindowBackingStore *saved;     /**< +0x34 */
    void set_layer(int layer);   /**< DOS 0x124b8: Sets a window's or sprite's drawing layer (+0x10) and asks for the window list to be... */
    int add_item(WinHandler *item);   /**< DOS 0x1c63a:  */
    NewwinsWindow *get_child();   /**< DOS 0x20d98: The first child of a window. */
    int get_layer();   /**< DOS 0x20d78: The layer of a window or sprite. */
    NewwinsWindow *get_next();   /**< DOS 0x20db8: The sibling after a window. */
    void mark_overlapped(unsigned flags, WindowRect *rect, int all);   /**< DOS 0x1b2e2: Marks the windows that a change of one window uncovers, and those over them in turn. */
    void restore_background(short *area);   /**< DOS 0x1b6a1: Restores a window's saved background rectangle, updates screen bounds, and optionally... */
    NewwinsWindow *get_parent();   /**< DOS 0x20dd8: The parent of a window. */
    void remove_item(int id);   /**< DOS 0x1c6fc: Removes an event handler from a window. */
};
typedef char check_sizeof_NewwinsWindow[DOS_SIZE(NewwinsWindow, 0x38) ? 1 : -1];

#endif
