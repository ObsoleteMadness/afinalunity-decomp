/** @file mono.h  The windows of the monochrome debug monitor (lib/win.cpp).  The allocator tags call these classes winWINDOW
 *  (MonoWindow), winSCREEN (MonoScreen), winPOOL (MonoPool), FIELD (MonoField) and MENU (MonoMenu). */
#ifndef TREK_MONO_H
#define TREK_MONO_H
#include "lists.h"
/** The window system: the open windows, front window last, and the memory pools for field values. */
struct MonoScreen { ListNode *windows; ListNode *pools; };
/** A memory pool of the window system. */
struct MonoPool { unsigned left; char *next; char *start; };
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
  int reserved_38;
  char minimized;                 /**< +0x3c */
  char changed;                   /**< +0x3d a value was edited */
  signed char kind;               /**< +0x3e 0 fields, 1 dialog, 2 the text of mono_print */
  char title[0x15];               /**< +0x3f */
  ListNode *fields;               /**< +0x54 */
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
  char reserved_41[3];
  int button;                     /**< +0x44 1 OK, 2 CANCEL */
  char format[0xc];               /**< +0x48 printf format of the value */
};
/** One entry of a table that describes a structure; entry 0 holds the title and, in `type`, the number of entries. */
struct MonoTemplate { char *label; int type; int count; char *format; MonoFlag *flags; char read_only; char reserved_15[3]; };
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
