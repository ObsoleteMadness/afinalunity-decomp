/** @file mono.h  The windows of the monochrome debug monitor (lib/win.cpp).  The allocator tags call these classes winWINDOW
 *  (MonoWindow), winSCREEN (MonoScreen), winPOOL (MonoPool), FIELD (MonoField) and MENU (MonoMenu). */
#ifndef TREK_MONO_H
#define TREK_MONO_H
#include "lists.h"
struct MonoRect;
struct MonoField;
struct MonoMenu;
struct MonoTemplate;
struct ListNode;
/** The monochrome adapter's text page: 25 rows of 80 characters, each with its attribute. */
#if defined(PLATFORM_DOS)
#define MONO_PAGE ((intptr)0xb0000)
#else
extern unsigned char g_mono_page[];     /* the platform shows it (platform/sdl/mono_window.cpp) */
#define MONO_PAGE ((intptr)g_mono_page)
#endif
/** The part of its title a minimized window shows. */
#define MONO_ICON_CHARS 16

/** The window system: the open windows, front window last, and the memory pools for field values. */
struct MonoScreen { ListNode *windows; ListNode *pools; };
/** A memory pool of the window system. */
struct MonoPool { unsigned left; char *next; char *start; };
/* The monochrome text page: 80 x 25 cells of a character and an attribute. */
#define MONO_COLUMNS 0x50
#define MONO_ROWS 0x19
#define MONO_LAST_COLUMN (MONO_COLUMNS - 1)
#define MONO_LAST_ROW (MONO_ROWS - 1)
#define MONO_ROW_BYTES (MONO_COLUMNS * 2)
#define MONO_PAGE_BYTES (MONO_ROWS * MONO_ROW_BYTES)
#define MONO_PAGE_END (MONO_PAGE + MONO_PAGE_BYTES)
#define MONO_INVERSE 0x70               /**< attribute: dark on light */
#define MONO_POINTER_CELL 0x78          /**< the cell under the mouse; on inverse text the second */
#define MONO_POINTER_CELL_B 0x79
#define MONO_CRTC_INDEX 0x3b4           /**< ports of the card's display controller */
#define MONO_CRTC_DATA 0x3b5
/** MonoWindow::kind. */
enum MonoWindowKind { MONO_FIELDS = 0, MONO_DIALOG = 1, MONO_TEXT = 2 /* what mono_print writes */ };

/** A window on the 80 x 25 text screen of the monochrome debug monitor (0x58 bytes). */
struct MonoWindow {
  int left;                       /**< +0x00 */
  int top;
  int width;
  int height;
  int icon_x;                     /**< +0x10 position of the title when minimized */
  int icon_y;
  int icon_width;
  int scroll_x;                   /**< +0x1c first column and line shown */
  int scroll_y;
  int percent_x;                  /**< +0x24 scroll position, 0-100 */
  int percent_y;
  int thumb_x;                    /**< +0x2c position of the scroll bars' thumbs */
  int thumb_y;
  int active;                     /**< +0x34 it is the front window */
  int untouched_after_active;   /**< +0x38 */
  char minimized;                 /**< +0x3c */
  char changed;                   /**< +0x3d a value was edited */
  signed char kind;               /**< +0x3e MonoWindowKind */
  char title[0x15];               /**< +0x3f */
  ListNode *fields;               /**< +0x54 */
  void release();   /**< DOS 0x2cb56: Frees a window and its fields and takes it off the screen. */
  void draw();   /**< DOS 0x2cbdf: Draws a debug window: brings an inactive one to the front, otherwise redraws it as a... */
  void to_front();   /**< DOS 0x2cc33: Brings a window to the front. */
  void minimize();   /**< DOS 0x2cce5: Minimizes a debug window, sends it to the back and redraws the screen. */
  void restore();   /**< DOS 0x2cd0e: Restores a minimized debug window; one that is not minimized grows to the full screen. */
  void draw_framed(int active);   /**< DOS 0x2cd5d: Draws a window: its frame, title and contents, or its icon when it is minimized. */
  void visible_rect(MonoRect *rect);   /**< DOS 0x2d289: The part of a window that is on the screen. */
  void to_back();   /**< DOS 0x2d5c5: Puts a window behind all others. */
  void store_values();   /**< DOS 0x2d61c: Converts the text of a window's fields and stores the values in the variables they show. */
  void read_values();   /**< DOS 0x2d752: Reads the data of every field of a window again and formats it as text. */
  void resize();   /**< DOS 0x2d9ab: Changes a window's size while the mouse button is down on its lower right corner. */
  void drag();   /**< DOS 0x2daab: Moves a window while the mouse button is down on its title. */
  void draw_dialog(int active);   /**< DOS 0x2e292: Draws a dialog window: a double frame and its fields. */
  void draw_field(MonoField *field,int active);   /**< DOS 0x2e583: Draws one field of a window, cut off at the window's edges. */
  void draw_fields(int active);   /**< DOS 0x2e7cf: Draws all fields of a window, cut off at the window's edges. */
  void highlight_field(MonoField *field);   /**< DOS 0x2eaac: Highlights a field while the mouse button is down on it. */
  void edit_field(MonoField *field);   /**< DOS 0x2eafb: Asks for a new value of a field (double click). */
  void draw_text_window(int active);   /**< DOS 0x2eb41: Copies the text of mono_print into its window. */
  MonoField *field_at_pointer();   /**< DOS 0x2ecbb: The field of a window under the mouse, or 0. */
  void drag_scroll_bar(int bar);   /**< DOS 0x2f64c: Follows the mouse on a scroll bar while its button is down. */
  int update_scroll();   /**< DOS 0x2f836: Computes the scroll position of a window from its scroll percentages and the size of... */
  void draw_scroll_bars();   /**< DOS 0x2fa69: Draws the scroll bars that a window needs. */
  void close_window();   /**< DOS 0x2cac9: Closes a window, after asking whether to keep changed values. */
};
/** One flag of a flag field; entry 0 holds the number of entries in `mask`. */
struct MonoFlag { int mask; char name[0x14]; };
/** A label with a value in a window, or a button (0x54 bytes). */
enum MonoFieldType {
  MONO_CHAR = 0, MONO_BOOL = 1, MONO_SHORT = 2, MONO_INT = 3, MONO_INT_B = 4, MONO_FLOAT = 5, MONO_DOUBLE = 6, MONO_POINTER = 7,
  MONO_STRING = 8, MONO_INT_C = 9, MONO_FLAGS = 0xa, MONO_INT_D = 0xb
};
struct MonoField {
  int x;                          /**< +0x00 */
  int y;
  int width;
  char *value;                    /**< +0x0c the value as text */
  int value_size;
  char label[0x1c];               /**< +0x14 */
  int label_width;                /**< +0x30 */
  int type;                       /**< +0x34 MonoFieldType */
  signed char *data;              /**< +0x38 the variable that it shows */
  MonoFlag *flags;                /**< +0x3c names of the flags */
  char read_only;                 /**< +0x40 */
  char _pad41[3];
  int button;                     /**< +0x44 1 OK, 2 CANCEL */
  char format[0xc];               /**< +0x48 printf format of the value */
  void bind_value(int type,void *data);   /**< DOS 0x2ec73: Sets the variable that a field shows, and its type. */
  void unbind_value();   /**< DOS 0x2ec96: Clears a dialog field's two pointers at +0x34 and +0x38. */
  void read_key();   /**< DOS 0x2ec53: Reads one keystroke via C runtime getch() and writes the byte to the widget's target... */
};
/** One entry of a table that describes a structure; entry 0 holds the title and, in `type`, the number of entries. */
struct MonoTemplate { char *label; int type; int count; char *format; MonoFlag *flags; char read_only; char _pad15[3]; };
/** An entry of the debug menu, or a menu of its menu bar (0x20 bytes). */
struct MonoMenu { char label[0x14]; int width; void *action; ListNode *entries; };
typedef void (*MonoAction)(MonoMenu *entry);
struct MonoRect { int left; int top; int width; int height; };
/** The code page 437 characters that a window is drawn with. */
struct MonoFrameChars {
  signed char top_left, bottom_left, top_right, bottom_right;
  signed char tee_right, tee_left, horizontal, vertical;
  signed char zoom_box, icon_box, close_box, size_box;
  signed char arrow_up, arrow_down, arrow_right, arrow_left;
  signed char thumb, track;
};
#endif
