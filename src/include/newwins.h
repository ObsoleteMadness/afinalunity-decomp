#ifndef TREK_NEWWINS_H
#define TREK_NEWWINS_H

#include "window.h"
#include "sprite.h"
#include "win_handler.h"

/** What newwins_run_window_events does: ONCE runs one turn, LOOP runs until a callback returns a result.  The rest of the name is the mode
 *  the sprites are updated in (sprite_update_all): 1 unless named; RESTING is mode 0, in which walking people stand still. */
enum WindowRun {
    RUN_ONCE = 0, RUN_LOOP_RESTING = 1, RUN_LOOP = 2,
    RUN_PLACE_WINDOWS = 3,         /**< only moves the windows to their parents and updates the sprites */
    RUN_ONCE_SPRITES_3 = 4, RUN_ONCE_NO_UPDATE = 5, RUN_LOOP_RESTING_B = 6, RUN_ONCE_SPRITES_4 = 7, RUN_ONCE_RESTING = 8, RUN_ONCE_SPRITES_6 = 9
};

struct AudioSample;
/** A point of the screen. */
struct Point16 { short x, y; };
RECORD_FIELDS(Point16, "h2")

/** What a window's event callback gets as its third argument: a MouseState, or for a key event a KeyState. */
struct WinInput {
    long key;                      /**< +0x00 the key of a key event; 1 while a conversation pumps the events [inf] */
    long untouched_after_key;   /**< +0x04 */
    long last_press_time;          /**< +0x08 as in MouseState, which is copied over this */
    long x;                        /**< +0x0c the mouse */
    long y;                        /**< +0x10 */
    long untouched_after_y[2];   /**< +0x14 */
    long buttons;                  /**< +0x1c not 0 while a button is down */
    long left_presses, left_releases;     /**< +0x20 */
    long right_presses, right_releases;   /**< +0x28 */
};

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
    FramedWindow(NewwinsWindow *parent, int left, int top, void *style);
    ~FramedWindow();
    int drag_handler, drop_handler;   /**< +0x38 the main window's handlers while the frame is dragged */
    int drag_x, drag_y;            /**< +0x40 where the mouse took hold of the border, -1 when never dragged */
    int drag_dx, drag_dy;          /**< +0x48 how far the outline is */
    WindowBorderTheme *theme;      /**< +0x50 */
    long untouched_after_theme;   /**< +0x54 */
    int font;                      /**< +0x58 */
    int margin;                    /**< +0x5c about the width of a letter */
    int line_height;               /**< +0x60 */
    int top_margin, bottom_margin; /**< +0x64 */
    int left_margin, right_margin; /**< +0x6c */
    int line_gap;                  /**< +0x74 */
    WindowRect overhang;           /**< +0x78 how far the parts outside the frame (a portrait) stick out, for dragging */
    long opened;                   /**< +0x80 the game clock when it was opened, put back when it closes */
    void build_frame(int *width, int *height, WindowBorderTheme *theme);   /**< DOS 0x1d5cb: Gives a framed window its border: rounds its size up to whole border tiles and adds... */
    int get_drag_x();   /**< DOS 0x20d58: Where the mouse took hold of a frame, -1 when it was never dragged. */
};

/** A framed text spoken by someone (newwins_talk_open, 0x158 bytes). */
class TalkWindow : public FramedWindow {
public:
    TalkWindow(int x, int y, char *text, int speaker, char *voice, int talk_animation, int rest_animation);   /**< DOS 0x1e3d0 */
    ~TalkWindow();                 /**< DOS 0x1ebda */
    int speaker;                   /**< +0x84 an object id, -1 for none */
    int close_time;                /**< +0x88 */
    Sprite portrait;               /**< +0x8c */
    AudioSample *voice;                   /**< +0x144 the voice sample, 0 when silent */
    char **lines;                  /**< +0x148 the wrapped text, ended by 0 */
    NewwinsWindow *click_window;   /**< +0x14c covers the screen: a click anywhere closes the box */
    int talk_animation, rest_animation;   /**< +0x150 of the speaker's own sprite, -1 for none */
    void stop_talking();   /**< DOS 0x1e0f6: Ends the speech of a talk box: frees the voice and puts the portrait and the speaker's... */
};

/** A question with the portrait of who asks it and up to three answers (0x14c bytes). */
class QuestionWindow : public FramedWindow {
public:
    QuestionWindow(int x, int y, char *text, char **answers, int speaker, char *voice);   /**< DOS 0x1ffb2 */
    ~QuestionWindow();             /**< DOS 0x20655 */
    int speaker;                   /**< +0x84 */
    int close_time;                /**< +0x88 */
    Sprite portrait;               /**< +0x8c */
    AudioSample *voice;              /**< +0x144 always 0 */
    char **lines;                  /**< +0x148 the wrapped text */
};

/** A question without a portrait (newwins_question_open, 0x88 bytes). */
class QuestionFrame : public FramedWindow {
public:
    QuestionFrame(int x, int y, char *text, char **answers);   /**< DOS 0x206df */
    ~QuestionFrame();              /**< DOS 0x20c2d */
    char **lines;                  /**< +0x84 the wrapped text */
};

class NewwinsButton;

/** A framed list of paragraphs to choose from, with scroll buttons (newwins_create_scrolling_text, 0xa4 bytes). */
class ScrollTextWindow : public FramedWindow {
public:
    ScrollTextWindow(int left, int top, char **paragraphs, int count);   /**< DOS 0x1f472 */
    ~ScrollTextWindow();           /**< DOS 0x1fd66 */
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
    PopupMenuWindow(int left, int top, PopupMenuRow *rows, int row_count);   /**< DOS 0x1da38 */
    ~PopupMenuWindow();            /**< DOS 0x1dece */
    int row_count;                 /**< +0x84 */
    PopupMenuRow *rows;            /**< +0x88 */
    NewwinsWindow *backdrop;       /**< +0x8c covers the screen: a click outside closes the menu */
};

/** A newwins image button (lib/newwins.cpp, 0x4c bytes): three images and a click callback. */
class NewwinsButton : public NewwinsWindow {
public:
    /** DOS 0x1c959 (newwins_button_init). */
    NewwinsButton(NewwinsWindow *parent, int left, int top, int right, int bottom, void *normal_image, void *pressed_image, void *disabled_image, void *on_click);   /**< DOS 0x1c959 */
    ~NewwinsButton();                                   /**< DOS 0x1cad6 newwins_button_destroy */
    void operator delete(void *p) { util_free(p); }
    void *operator new(size_t size,const char *file,int line) { return util_alloc_zeroed(size,file,line); }
    void *up, *down, *off;         /**< +0x38 images: normal, pressed, disabled */
    int pressed;                   /**< +0x44 */
    int cursor_depth;              /**< +0x48 the cursor stack when it was made */
    void swap_images(void **up, void **down, void **off);   /**< DOS 0x1ca5d: Exchanges the images of a button for others; 0 leaves one as it is. */
};

typedef char check_sizeof_NewwinsButton[DOS_SIZE(NewwinsButton, 0x4c) ? 1 : -1];
typedef char check_sizeof_FramedWindow[DOS_SIZE(FramedWindow, 0x84) ? 1 : -1];
typedef char check_sizeof_TalkWindow[DOS_SIZE(TalkWindow, 0x158) ? 1 : -1];
typedef char check_sizeof_ScrollTextWindow[DOS_SIZE(ScrollTextWindow, 0xa4) ? 1 : -1];
typedef char check_sizeof_PopupMenuWindow[DOS_SIZE(PopupMenuWindow, 0x90) ? 1 : -1];

/** Lets a button be pressed again, or greys it out, and has it drawn anew. */
#define ENABLE_BUTTON(button) \
  (button)->flags &= ~WIN_DISABLED; \
  (button)->flags |= WIN_REDRAW
#define DISABLE_BUTTON(button) (button)->flags |= WIN_REDRAW | WIN_DISABLED

#include "types.h"

/* functions of newwins */
class NewwinsWindow;
struct PopupMenu;
class Sprite;
struct WinHandler;
struct WindowBackingStore;
struct WindowRect;
int newwins_button_draw(NewwinsButton *button,WinHandler *item,intptr pressed);
int newwins_button_hover(NewwinsButton *button,WinHandler *item,WinInput *event);
int newwins_button_press(NewwinsButton *button,WinHandler *item,WinInput *event);
int newwins_compare_order(NewwinsWindow **first,NewwinsWindow **second);
int newwins_dialog_event(NewwinsWindow *window,WinHandler *item,WinInput *event);
void newwins_discard_backgrounds(NewwinsWindow *unused);
int newwins_draw_answer(NewwinsWindow *window, WinHandler *handler);
int newwins_draw_lines(NewwinsWindow *window, WinHandler *handler);
int newwins_draw_portrait(NewwinsWindow *window, WinHandler *handler);
int newwins_frame_drag(NewwinsWindow *window,WinHandler *item,WinInput *event);
int newwins_frame_drop(NewwinsWindow *, WinHandler *handler, WinInput *input);
int newwins_frame_grab(NewwinsWindow *, WinHandler *handler, WinInput *input);
void newwins_free_images(void);
char *newwins_icon_file(int id);
void newwins_icon_map(void);
int newwins_key_is_escape(NewwinsWindow *window,WinHandler *item,WinInput *event);
int newwins_popup_draw_row(NewwinsWindow *window, WinHandler *handler);
void newwins_refresh_and_paint(int *result);
void newwins_register_directory(char *directory_path, int directory_code);
void newwins_register_resource(char *name);
void newwins_restore_saved(const WindowBackingStore *backing, const WindowRect *rect);
int newwins_return_arg(NewwinsWindow *window,WinHandler *item,WinInput *event);
int newwins_run_window_events(NewwinsWindow *context, int mode);
int newwins_scroll_clear(NewwinsWindow *window);
int newwins_scroll_down(NewwinsButton *button);
int newwins_scroll_draw(NewwinsWindow *window, WinHandler *, WinInput *hover);
int newwins_scroll_enter(NewwinsWindow *window,WinHandler *handler);
int newwins_scroll_key(NewwinsWindow *window,WinHandler *item,WinInput *event);
int newwins_scroll_leave(NewwinsWindow *window,WinHandler *handler);
void newwins_scroll_set_area(int left,int top,int right,int bottom, int buttons_x,int buttons_y);
int newwins_scroll_up(NewwinsButton *button);
void newwins_set_resource_path(char *path);
typedef int WindowCompare(NewwinsWindow **first, NewwinsWindow **second);
void newwins_sort(NewwinsWindow **table, unsigned count, int size, WindowCompare *compare);
void newwins_talk_set_position(int x, int y, Sprite *hidden_sprite);
void newwins_talk_set_stand_in(Sprite *sprite, int speaker);
int newwins_talk_tick(TalkWindow *window);
PopupMenuWindow *newwins_build_popup_menu(PopupMenu *menu, int left, int top, PopupMenuRow *rows, int row_count);
#endif
