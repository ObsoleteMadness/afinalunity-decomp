#ifndef TREK_NEWWINS_H
#define TREK_NEWWINS_H

#include "sprite.h"
#include "win_handler.h"

/** A rectangle of a window or sprite: inclusive screen coordinates. */
struct WindowRect {
    short left, top, right, bottom;
};

/** Bits of NewwinsWindow::flags. */
#define WIN_ENTERED 1              /**< the mouse is inside */
#define WIN_REDRAW 4               /**< draw the window at the next pass */
#define WIN_SAVES_BACKGROUND 0x100 /**< what is under the window is kept in NewwinsWindow::saved */
#define WIN_MODAL 0x800            /**< no event but WIN_DRAW and WIN_IDLE goes to the windows after this one */
#define WIN_DISABLED 0x1000        /**< a button that cannot be clicked */

/** What was on the screen under a window. */
struct WindowBackingStore {
    int capacity;                  /**< bytes allocated */
    short left, top, width, height;
    byte pixels[4];
};

/** What a window's event callback gets as its third argument. */
struct WinInput {
    long key;                      /**< +0x00 the key of a key event; 1 while a conversation pumps the events [inf] */
    long reserved_04[2];
    long x;                        /**< +0x0c the mouse */
    long y;                        /**< +0x10 */
    long reserved_14[7];
};

/** A window managed by lib/newwins.cpp (0x38 bytes). */
class NewwinsWindow {
public:
    /** DOS 0x1ae45 (newwins_window_init): a child of parent covering (left, top) .. (right, bottom). */
    NewwinsWindow(void *parent,int left,int top,int right,int bottom,int flags);         /**< DOS 0x1ae45 */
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
};
typedef char check_sizeof_NewwinsWindow[sizeof(NewwinsWindow) == 0x38 ? 1 : -1];

/** Sprite number (dialog.mrg) and size of one border tile. */
struct WindowBorderTile {
    signed char sprite, width, height;
};

/** The border of a framed window: four corners, then the four edges that are repeated between them. */
struct WindowBorderTheme {
    WindowBorderTile upper_left, upper_right, lower_left, lower_right;
    WindowBorderTile top, bottom, left, right;
};

/** A window with a border that can be dragged (newwins_frame_init, 0x84 bytes).  The game clock stops while one is open. */
class FramedWindow : public NewwinsWindow {
public:
    FramedWindow(void *parent,int x,int y,WindowBorderTheme *theme);
    ~FramedWindow();
    int drag_handler, drop_handler;   /**< +0x38 the main window's handlers while the frame is dragged */
    int drag_x, drag_y;            /**< +0x40 where the mouse took hold of the border, -1 when never dragged */
    int drag_dx, drag_dy;          /**< +0x48 how far the outline is */
    WindowBorderTheme *theme;      /**< +0x50 */
    long reserved_54;
    int font;                      /**< +0x58 */
    int margin;                    /**< +0x5c about the width of a letter */
    int line_height;               /**< +0x60 */
    int top_margin, bottom_margin; /**< +0x64 */
    int left_margin, right_margin; /**< +0x6c */
    int line_gap;                  /**< +0x74 */
    WindowRect overhang;           /**< +0x78 how far the parts outside the frame (a portrait) stick out, for dragging */
    long opened;                   /**< +0x80 the game clock when it was opened, put back when it closes */
};

/** A framed text spoken by someone (newwins_talk_open, 0x158 bytes). */
class TalkWindow : public FramedWindow {
public:
    TalkWindow();
    ~TalkWindow();
    int speaker;                   /**< +0x84 an object id, -1 for none */
    int close_time;                /**< +0x88 */
    Sprite portrait;               /**< +0x8c */
    void *voice;                   /**< +0x144 the voice sample, 0 when silent */
    char **lines;                  /**< +0x148 the wrapped text, ended by 0 */
    NewwinsWindow *click_window;   /**< +0x14c covers the screen: a click anywhere closes the box */
    int talk_animation, rest_animation;   /**< +0x150 of the speaker's own sprite, -1 for none */
};

/** A question without a portrait (newwins_question_open, 0x88 bytes). */
class QuestionFrame : public FramedWindow {
public:
    QuestionFrame();
    ~QuestionFrame();
    char **lines;                  /**< +0x84 the wrapped text */
};

class NewwinsButton;

/** A framed list of paragraphs to choose from, with scroll buttons (newwins_create_scrolling_text, 0xa4 bytes). */
class ScrollTextWindow : public FramedWindow {
public:
    ScrollTextWindow();
    ~ScrollTextWindow();
    int count;                     /**< +0x84 */
    char ***paragraphs;            /**< +0x88 the wrapped lines of each, ended by 0 */
    int first_paragraph, first_line;   /**< +0x8c the line at the top */
    int hover;                     /**< +0x94 the paragraph under the mouse, -1 for none */
    NewwinsWindow *text_window;    /**< +0x98 */
    NewwinsButton *up_button, *down_button;   /**< +0x9c */
};

/** A row of a popup menu and what choosing it returns. */
struct PopupMenuRow {
    char *label;
    unsigned int command;
};

/** A popup menu (newwins_build_popup_menu, 0x90 bytes). */
class PopupMenuWindow : public FramedWindow {
public:
    PopupMenuWindow();
    ~PopupMenuWindow();
    int row_count;                 /**< +0x84 */
    PopupMenuRow *rows;            /**< +0x88 */
    NewwinsWindow *backdrop;       /**< +0x8c covers the screen: a click outside closes the menu */
};

/** A newwins image button (lib/newwins.cpp, 0x4c bytes): three images and a click callback. */
class NewwinsButton {
public:
    /** DOS 0x1c959 (newwins_button_init). */
    NewwinsButton(void *parent,int left,int top,int right,int bottom,long up,long down,long off,void *callback);   /**< DOS 0x1c959 */
    ~NewwinsButton();                                   /**< DOS 0x1cad6 newwins_button_destroy */
    void operator delete(void *p) { util_free(p); }
    void *operator new(size_t size,const char *file,int line) { return util_alloc_zeroed(size,file,line); }
    byte reserved_00[0x14];
    unsigned short flags;          /**< +0x14 4 redraw, 0x1000 disabled [inf] (WindowHead::flags) */
    byte reserved_16[0x22];
    void *up, *down, *off;         /**< +0x38 images: normal, pressed, disabled */
    int pressed;                   /**< +0x44 */
    int cursor_depth;              /**< +0x48 the cursor stack when it was made */
};

typedef char check_sizeof_FramedWindow[sizeof(FramedWindow) == 0x84 ? 1 : -1];
typedef char check_sizeof_TalkWindow[sizeof(TalkWindow) == 0x158 ? 1 : -1];
typedef char check_sizeof_ScrollTextWindow[sizeof(ScrollTextWindow) == 0xa4 ? 1 : -1];
typedef char check_sizeof_PopupMenuWindow[sizeof(PopupMenuWindow) == 0x90 ? 1 : -1];

#endif
