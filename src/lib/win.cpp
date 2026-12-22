/** @file win.cpp */

#define NOPROTO_mono_debug_shutdown
#define NOPROTO_mono_draw_background
#define NOPROTO_mono_window_cycle
#define NOPROTO_win_read_key_into_field
#define NOPROTO_mono_menu_free
#define NOPROTO_dbgmenu_file_quit_startrek
#define NOPROTO_dbgmenu_file_view_file
#define NOPROTO_dbgmenu_windows_update_changes
#define NOPROTO_debug_save_alert_level
#define NOPROTO_debug_load_object
#define NOPROTO_debug_load_screen
#define NOPROTO_win_306f0
#define NOPROTO_dbgmenu_combat_target_table
#define NOPROTO_dbgmenu_combat_target_stun
#define NOPROTO_dbgmenu_combat_target_kill
#define NOPROTO_dbgmenu_combat_enterprise_table
#define NOPROTO_dbgmenu_combat_enterprise_stun
#define NOPROTO_mono_debug_init
#define NOPROTO_mono_redraw_all
#define NOPROTO_mono_menu_modal_loop
#define NOPROTO_mono_window_at_pointer
#define NOPROTO_mono_menubar_draw
#define NOPROTO_mono_poll_ui
#define NOPROTO_mono_dialog_wait
#define NOPROTO_mono_text_entry
#define NOPROTO_dbgmenu_file_save_to_file
#define NOPROTO_dbgmenu_windows_refresh_data
#define NOPROTO_dbgmenu_tools_memory_find_name
#define NOPROTO_dbgmenu_tools_memory_find_min
#define NOPROTO_dbgmenu_tools_memory_find_max
#define NOPROTO_debug_load_world
#define NOPROTO_mono_debug_enabled
#define NOPROTO_mono_debug_show
#define NOPROTO_dbgmenu_objects_display_object_name

#define NOPROTO_mono_pool_free
#define NOPROTO_load_world
#define NOPROTO_mono_window_alloc
#define NOPROTO_mono_window_free
#define NOPROTO_mono_window_draw_framed
#define NOPROTO_mono_window_from_template
#define NOPROTO_mono_window_read_values
#define NOPROTO_mono_window_resize
#define NOPROTO_mono_window_drag
#define NOPROTO_mono_confirm
#define NOPROTO_mono_message
#define NOPROTO_mono_prompt
#define NOPROTO_mono_dialog_draw
#define NOPROTO_mono_field_alloc
#define NOPROTO_mono_field_draw
#define NOPROTO_mono_fields_draw
#define NOPROTO_mono_field_at_pointer
#define NOPROTO_mono_menu_add
#define NOPROTO_mono_dropdown
#define NOPROTO_mono_menu_draw
#define NOPROTO_mono_draw_text
#define NOPROTO_mono_draw_char
#define NOPROTO_mono_draw_line
#define NOPROTO_mono_window_scroll_drag
#define NOPROTO_mono_window_update_scroll
#define NOPROTO_mono_window_draw_scrollbars
#define NOPROTO_mono_show_frame_rate
#define NOPROTO_mono_show_status
#define NOPROTO_mono_window_draw
#define NOPROTO_mono_window_to_front
#define NOPROTO_mono_window_minimize
#define NOPROTO_mono_window_restore
#define NOPROTO_mono_window_visible_rect
#define NOPROTO_mono_window_to_back
#define NOPROTO_mono_window_store_values
#define NOPROTO_mono_window_close
#define NOPROTO_mono_field_free
#define NOPROTO_mono_field_highlight
#define NOPROTO_mono_field_edit
#define NOPROTO_mono_text_window_draw
#define NOPROTO_mono_field_bind
#define NOPROTO_mono_field_unbind
#define NOPROTO_mono_menu_remove
#define NOPROTO_mono_menubar_click
#define NOPROTO_mono_create_window
#include "platform.h"
#include "types.h"
#include "mouse_poll.h"
#include <ctype.h>
#include <string.h>
#include <dos.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"

/** Flag: the mono-monitor debug menu is active. [asm] Was Ghidra DAT_0020fc6c (DOS 0x20fc6c). */
#define g_mono_menu_in (DAT_0020fc6c)

/** Non-zero when the monochrome debug monitor output is enabled. [asm] Was Ghidra DAT_001896ac (DOS 0x1896ac). */
#define g_mono_enabled (DAT_001896ac)

/** Head of the mono-monitor debug menu list (walked by mono_menu_add/mono_menubar_click/mono_debug_shutdown). [dec] Was Ghidra DAT_0020fc64 (DOS 0x20fc64). */
#define g_mono_menu_list (DAT_0020fc64)


/** An entry of a list from lib/lists.cpp. */
struct MonoNode { void *data; MonoNode *previous; MonoNode *next; };
/** The window system: the open windows, front window last, and the memory pools for field values. */
struct MonoScreen { MonoNode *windows; MonoNode *pools; };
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
  int unknown_38;
  char minimized;                 /**< +0x3c */
  char changed;                   /**< +0x3d a value was edited */
  signed char kind;               /**< +0x3e 0 fields, 1 dialog, 2 the text of mono_print */
  char title[0x15];               /**< +0x3f */
  MonoNode *fields;               /**< +0x54 */
};
/** One flag of a flag field; entry 0 holds the number of entries in `mask`. */
struct MonoFlag { int mask; char name[0x14]; };
/** A label with a value in a window, or a button (0x54 bytes). */
struct MonoField {
  int x;                          /**< +0x00 */
  int y;
  int width;
  char *value;                    /**< +0x0c the value as text */
  int value_size;
  char label[0x1c];               /**< +0x14 */
  int label_width;                /**< +0x30 */
  int type;                       /**< +0x34 0 char, 1 bool, 2 short, 3-5 int, 6 double, 7 pointer, 8 string, 0xa flags */
  signed char *data;              /**< +0x38 the variable that it shows */
  MonoFlag *flags;                /**< +0x3c names of the flags */
  char read_only;                 /**< +0x40 */
  char unknown_41[3];
  int button;                     /**< +0x44 1 OK, 2 CANCEL */
  char format[0xc];               /**< +0x48 printf format of the value */
};
/** One entry of a table that describes a structure; entry 0 holds the title and, in `type`, the number of entries. */
struct MonoTemplate { char *label; int type; int count; char *format; MonoFlag *flags; char read_only; char unknown_15[3]; };
/** An entry of the debug menu, or a menu of its menu bar (0x20 bytes). */
struct MonoMenu { char label[0x14]; int width; void *action; MonoNode *entries; };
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

extern MonoTemplate DAT_001034bc[];
extern MonoTemplate DAT_00103504[];
extern char *DAT_0020fc50;
char *mono_pool_alloc(unsigned size);
void load_world(int world,char keep);
MonoWindow *mono_window_at_pointer(void);
extern MonoFrameChars DAT_00103374;
extern MonoFrameChars DAT_00103388;
/** Frame characters of dialogs and of other windows. [data] DOS 0x103374, 0x103388. */
#define g_double_frame DAT_00103374
#define g_single_frame DAT_00103388
/** The window that shows the text of mono_print. [asm] DOS 0x20fc5c. */
#define g_print_window (*(MonoWindow **)&g_mono_print_window)
#define g_mono_screen (*(MonoScreen **)&g_WinSCREEN_20fc58)
/** The menus of the menu bar. [asm] DOS 0x20fc64. */
#define g_mono_menus (*(MonoNode **)&DAT_0020fc64)
/** The debug monitor's mouse. [asm] DOS 0x10336c. */
#define g_mono_mouse (*(MousePollState **)&PTR_DAT_0010336c)
/** Where the next minimized window goes. [asm] DOS 0x20fca0, 0x20fca4. */
#define g_mono_icon_x (*(int *)&DAT_0020fca0)
#define g_mono_icon_y (*(int *)&DAT_0020fca4)
/** Attribute of the text that is drawn: 7 normal, 0x70 inverse, 0x87 blinking. [asm] DOS 0x103370. */
#define g_mono_attr (*(char *)&DAT_00103370)
/** Size in ints of each field type. [asm] DOS 0x10339c. */
#define g_type_sizes ((int *)&DAT_0010339c)
/** Line buffers of mono_field_draw and mono_fields_draw. [asm] DOS 0x20fb90, 0x20fbe0. */
#define g_field_text ((char *)&DAT_0020fb90)
#define g_line_text ((char *)&DAT_0020fbe0)
/** Text cell under the mouse. [asm] DOS 0x20fc30, 0x20fc34. */
#define g_mono_mouse_column (*(int *)&DAT_0020fc30)
#define g_mono_mouse_row (*(int *)&DAT_0020fc34)
/** Address of that cell's attribute now and before. [asm] DOS 0x20fc38, 0x20fc3c. */
#define g_mono_mouse_cell (*(signed char **)&DAT_0020fc38)
#define g_mono_last_cell (*(signed char **)&DAT_0020fc3c)
/** The attribute that shows the mouse, and the one it replaced. [asm] DOS 0x20fc40, 0x20fc41. */
#define g_mono_shown_attr (*(signed char *)&DAT_0020fc40)
#define g_mono_cell_attr (*(signed char *)&DAT_0020fc41)
/** Text of the frame counter, and the cell it is written to. [asm] DOS 0x20fc44, 0x20fc4c. */
#define g_mono_counter_text ((char *)&DAT_0020fc44)
#define g_mono_counter_cell (*(char **)&DAT_0020fc4c)
/** Write position of mono_show_status. [asm] DOS 0x20fc50. */
#define g_mono_status_cell DAT_0020fc50
/** Tables that describe a window and a field. [asm] DOS 0x1034bc, 0x103504. */
#define g_window_template DAT_001034bc
#define g_field_template DAT_00103504

int runtime_b0b03(...);
int runtime_b0d1e(...);
int runtime_b0f7e(...);
int runtime_b1794(...);
int runtime_b55b8(...);
extern "C" int getch(void); /**< DOS 0xb6fd1 (clib3s.lib): DOS int 21h/AH=08h read char without echo */
void mono_debug_shutdown(void);
void mono_draw_background(void);
void mono_window_cycle(void);
void win_read_key_into_field(int widget);
void mono_menu_free(int param_1);
void dbgmenu_file_quit_startrek(void);
void dbgmenu_file_view_file(void);
void dbgmenu_windows_update_changes(void);
void debug_save_alert_level(void);
void debug_load_object(void);
void debug_load_screen(void);
void win_306f0(void);
void dbgmenu_combat_target_table(void);
void dbgmenu_combat_target_stun(void);
void dbgmenu_combat_target_kill(void);
void dbgmenu_combat_enterprise_table(void);
void dbgmenu_combat_enterprise_stun(void);

int runtime_b1af5(...);
int runtime_b5935(...);
double runtime_b6fa1(...);
int runtime_b6fec(...);
int runtime_b6ff1(...);
int runtime_b6ffb(...);
void mono_debug_init(void);
void mono_redraw_all(void);
undefined1 mono_menu_modal_loop(void);
void dbgmenu_windows_refresh_data(void);

void mono_pool_free(MonoPool *pool);
MonoWindow *mono_window_alloc(int left,int top,int width,int height,char *title);
void mono_window_free(MonoWindow *window);
void mono_window_draw_framed(MonoWindow *window,int active);
MonoWindow *mono_window_from_template(MonoTemplate *entries,char *data);
void mono_window_read_values(MonoWindow *window);
void mono_window_resize(MonoWindow *window);
void mono_window_drag(MonoWindow *window);
void mono_confirm(char *message,char *answer);
void mono_message(char *message);
int mono_prompt(char *message,char *initial,char *result,int length);
void mono_dialog_draw(MonoWindow *window,int active);
MonoField *mono_field_alloc(int x,int y,int width,char *label);
void mono_field_draw(MonoWindow *window,MonoField *field,int active);
void mono_fields_draw(MonoWindow *window,int active);
MonoField *mono_field_at_pointer(MonoWindow *window);
MonoMenu *mono_menu_add(char *label,void *action,MonoMenu *parent);
void mono_menubar_draw(void);
void mono_dropdown(MonoMenu *menu,int x);
void mono_menu_draw(MonoMenu *menu,int x,int *width,int *height);
void mono_draw_text(int x,int y,char *text);
void mono_draw_char(int x,int y,int character);
void mono_draw_line(int x,int y,signed char character,int count);
void mono_window_scroll_drag(MonoWindow *window,int bar);
int mono_window_update_scroll(MonoWindow *window);
void mono_window_draw_scrollbars(MonoWindow *window);
void mono_poll_ui(void);
int mono_dialog_wait(void);
int mono_text_entry(int x,int y,char *initial,char *result,int length);
void dbgmenu_file_save_to_file(void);
void dbgmenu_tools_memory_find_name(void);
void dbgmenu_tools_memory_find_min(void);
void dbgmenu_tools_memory_find_max(void);
void debug_load_world(void);
char mono_debug_enabled(void);
void mono_debug_show(void);
void dbgmenu_objects_display_object_name(void);
void mono_show_frame_rate(int ticks);
void mono_show_status(char *text);
void mono_window_draw(MonoWindow *window);
void mono_window_to_front(MonoWindow *window);
void mono_window_minimize(MonoWindow *window);
void mono_window_restore(MonoWindow *window);
void mono_window_visible_rect(MonoWindow *window,MonoRect *rect);
void mono_window_to_back(MonoWindow *window);
void mono_window_store_values(MonoWindow *window);
void mono_window_close(MonoWindow *window);
void mono_field_free(void *field);
void mono_field_highlight(MonoWindow *window,MonoField *field);
void mono_field_edit(MonoWindow *window,MonoField *field);
void mono_text_window_draw(MonoWindow *window,int active);
void mono_field_bind(MonoField *field,int type,void *data);
void mono_menu_remove(MonoMenu *menu,MonoMenu *parent);
void mono_menubar_click(int column);
MonoWindow *mono_create_window(int x, int y, int width, int height, char *title);

extern undefined4 _g_mono_frame_grab_item;

/** @brief Sets up the debug screen when a monochrome adapter is present: a memory pool, the window of mono_print and the menus.
 *  @note [asm] DOS VA 0x2b9e4, 1333 bytes. */
void mono_debug_init(void)
{
  MonoPool *pool;
  MonoMenu *menu;

  if (mono_debug_enabled() != (char)0) {
    g_mono_screen = (MonoScreen *)_ncalloc(8,"winSCREEN","..\\lib\\win.cpp",0x214);
    g_mono_screen->windows = 0;
    g_mono_screen->pools = 0;
    pool = (MonoPool *)_ncalloc(0xc,"winDATA","..\\lib\\win.cpp",0x219);
    pool->start = (char *)_ncalloc(0x400,"winPOOL","..\\lib\\win.cpp",0x21b);
    memset(pool->start,0,0x400);
    pool->left = 0x400;
    pool->next = pool->start;
    g_mono_screen->pools = (MonoNode *)lists_push_front(g_mono_screen->pools,pool);
    g_print_window = mono_create_window(3,2,0x4c,0x15,"MonoPrint()");
    g_print_window->kind = 2;
    g_print_window->percent_y = 0x5a;
    g_print_window->percent_x = 0;
    g_mono_stdio_buf = (int)_ncalloc(4000,"Stdio","..\\lib\\win.cpp",0x22b);
    menu = mono_menu_add("File",0,0);
    mono_menu_add("Save to file",(void *)dbgmenu_file_save_to_file,menu);
    mono_menu_add("View file",(void *)dbgmenu_file_view_file,menu);
    mono_menu_add("-",0,menu);
    mono_menu_add("Quit Startrek",(void *)dbgmenu_file_quit_startrek,menu);
    menu = mono_menu_add("Windows",0,0);
    mono_menu_add("Update changes",(void *)dbgmenu_windows_update_changes,menu);
    mono_menu_add("Refresh data",(void *)dbgmenu_windows_refresh_data,menu);
    menu = mono_menu_add("Tools",0,0);
    _g_mono_frame_grab_item = (undefined4)(mono_menu_add("Start frame grabs",(void *)dbgmenu_tools_start_frame_grabs,menu));
    mono_menu_add("-",0,menu);
    mono_menu_add("Memory Dump",(void *)dbgmenu_tools_memory_dump,menu);
    mono_menu_add("Memory Sanity Check",(void *)dbgmenu_tools_memory_sanity_check,menu);
    mono_menu_add("Memory Usage",(void *)dbgmenu_tools_memory_usage,menu);
    mono_menu_add("Memory Avail",(void *)dbgmenu_tools_memory_avail,menu);
    mono_menu_add("-",0,menu);
    mono_menu_add("Memory find name...",(void *)dbgmenu_tools_memory_find_name,menu);
    mono_menu_add("Memory find min...",(void *)dbgmenu_tools_memory_find_min,menu);
    mono_menu_add("Memory find max...",(void *)dbgmenu_tools_memory_find_max,menu);
    mono_menu_add("-",0,menu);
    menu = mono_menu_add("Objects",0,0);
    mono_menu_add("Display Object",(void *)dbgmenu_objects_display_object,menu);
    mono_menu_add("Display Object Name",(void *)dbgmenu_objects_display_object_name,menu);
    mono_menu_add("-",0,menu);
    mono_menu_add("Load World",(void *)debug_load_world,menu);
    mono_menu_add("Load Screen",(void *)debug_load_screen,menu);
    mono_menu_add("Load Object",(void *)debug_load_object,menu);
    mono_menu_add("-",0,menu);
    mono_menu_add("Save alert level",(void *)debug_save_alert_level,menu);
    menu = mono_menu_add("Combat",0,0);
    mono_menu_add("Target Table",(void *)dbgmenu_combat_target_table,menu);
    mono_menu_add("Target Kill",(void *)dbgmenu_combat_target_kill,menu);
    mono_menu_add("Target Stun",(void *)dbgmenu_combat_target_stun,menu);
    mono_menu_add("-",0,menu);
    mono_menu_add("Enterprise Table",(void *)dbgmenu_combat_enterprise_table,menu);
    mono_menu_add("Enterprise Kill",(void *)dbgmenu_combat_enterprise_kill,menu);
    mono_menu_add("Enterprise Stun",(void *)dbgmenu_combat_enterprise_stun,menu);
    mono_menu_add("-",0,menu);
    mono_menu_add("Exit Result",(void *)dbgmenu_combat_exit_result,menu);
    mono_menu_add("Enter Result",(void *)dbgmenu_combat_enter_result,menu);
    mono_menu_add("-",0,menu);
    mono_menu_add("Toggle debug",(void *)dbgmenu_combat_toggle_debug,menu);
    mono_menu_add("-",0,menu);
    mono_menu_add("Break-out",(void *)dbgmenu_break_out,menu);
    mono_redraw_all();
  }
}

/** @brief Frees the window system and clears the monochrome screen.
 *  @note [asm] DOS VA 0x2bf19. */
void mono_debug_shutdown(void)
{
  MonoNode *node;

  if (g_mono_screen != 0) {
    for (node = g_mono_screen->pools; node != 0; node = node->next) {
      mono_pool_free((MonoPool *)node->data);
    }
    lists_free(g_mono_screen->pools,0);
    g_mono_screen->pools = 0;
    for (node = g_mono_screen->windows; node != 0; node = node->next) {
      mono_window_free((MonoWindow *)node->data);
    }
    lists_free(g_mono_screen->windows,0);
    for (node = g_mono_menus; node != 0; node = node->next) {
      mono_menu_remove((MonoMenu *)node->data,0);
    }
    g_mono_screen->windows = 0;
    g_print_window = 0;
    g_mono_stdio_buf = 0;
    sprite_free(g_mono_screen,"..\\lib\\win.cpp",0x290);
    memset((void *)0xb0000,0,4000);
  }
}

/** @brief Frees one memory pool of the window system.
 *  @note [asm] DOS VA 0x2c033, 94 bytes. */
void mono_pool_free(MonoPool *pool)
{
  sprite_free(pool->start,"..\\lib\\win.cpp",0x298);
  pool->start = 0;
  pool->left = 0;
  pool->next = 0;
  sprite_free(pool,"..\\lib\\win.cpp",0x29e);
}

/** @brief Takes memory for a field value from the newest pool, or from a new pool when it is too small.
 *  @note [asm] DOS VA 0x2c091, 212 bytes. */
char *mono_pool_alloc(unsigned size)
{
  MonoPool *added;
  MonoPool *pool;
  char *result;

  pool = (MonoPool *)g_mono_screen->pools->data;
  if (pool->left < size) {
    added = (MonoPool *)_ncalloc(0xc,"winDATA","..\\lib\\win.cpp",0x2ad);
    added->start = (char *)_ncalloc(0x400,"winPOOL","..\\lib\\win.cpp",0x2af);
    added->left = 0x400;
    added->next = added->start;
    g_mono_screen->pools = (MonoNode *)lists_push_front(g_mono_screen->pools,added);
    pool = (MonoPool *)g_mono_screen->pools->data;
  }
  result = pool->next;
  pool->next += size;
  pool->left = pool->left - size;
  return result;
}

/** @brief Draws the whole debug screen: background, all windows from back to front, menu bar.
 *  @note [asm] DOS VA 0x2c165. */
void mono_redraw_all(void)
{
  MonoNode *node;
  MonoWindow *window;

  window = 0;
  if (g_mono_screen != 0) {
    mono_draw_background();
    g_mono_icon_x = 1;
    g_mono_icon_y = 0x18;
    for (node = g_mono_screen->windows; node != 0; node = node->next) {
      window = (MonoWindow *)node->data;
      if (window->kind == 1) {
        mono_dialog_draw(window,0);
      }
      else {
        mono_window_draw_framed(window,0);
      }
      window->active = 0;
    }
    if (window != 0) {
      if (window->minimized == (char)0) {
        window->active = 1;
        if (window->kind == 1) {
          mono_dialog_draw(window,1);
        }
        else {
          mono_window_draw_framed(window,1);
        }
      }
    }
    mono_menubar_draw();
  }
}

void mono_draw_background(void)

{
  int local_14;
  
  for (local_14 = 0; local_14 < 4000; local_14 = local_14 + 2) {
    *(undefined1 *)(local_14 + 0xb0001) = 7;
    *(undefined1 *)(local_14 + 0xb0000) = 0xb1;
  }
  for (local_14 = 0; local_14 < 0xa0; local_14 = local_14 + 2) {
    *(undefined1 *)(local_14 + 0xb0001) = 7;
    *(undefined1 *)(local_14 + 0xb0000) = 0xdb;
  }
  g_mono_attr = 0x70;
  mono_draw_text(0x47,0,"[RETURN]");
  return;
}

/** Click positions and active windows while the monochrome menu owns input. */
struct MonoMenuFrame {
  int collapse_or_scroll_end;
  MonoNode *node;
  MonoWindow *window;
  MonoWindow *clicked_window;
  MonoField *field;
  int key;
  int column;
  int row;
  int hit;
  int close_button;
  int scroll_down;
  int expand_control;
  int resize_handle;
  int row_slider;
  int column_slider;
  int scroll_up;
  int exit_code;
  int scroll_left;
  int scroll_right;
};

extern MousePollState *mono_pointer; /* DOS 0x10336c */

/** Routes monochrome mouse and keyboard input until the menu is dismissed.
 *  @note DOS VA 0x2c2ce, 1529 bytes.
 */
undefined1 mono_menu_modal_loop(void)
{
  MonoMenuFrame frame;

  frame.window = 0;
  frame.clicked_window = 0;
  frame.field = 0;
  frame.exit_code = 0;
  if (!g_WinSCREEN_20fc58) {
    return 0;
  }
  for (frame.node = g_mono_screen->windows; frame.node != 0;
       frame.node = frame.node->next) {
    frame.window = (MonoWindow *)frame.node->data;
  }
  if (!frame.window) {
    return 0;
  }
  g_mono_menu_in = 1;
  mono_mouse_reset(mono_pointer);
  mouse_wait_release(mono_pointer);
  mouse_hide();
  do {
    mono_poll_ui();
    frame.column = (int)mono_pointer->x / 8;
    frame.row = (int)mono_pointer->y / 19;
    frame.hit = frame.row | (frame.column << 16);
    if (mono_pointer->active) {
      frame.clicked_window = (MonoWindow *)mono_window_at_pointer();
      if (frame.clicked_window != 0) {
        if (frame.window != frame.clicked_window) {
          mono_window_to_front(frame.clicked_window);
          frame.window = frame.clicked_window;
          if (frame.window->minimized) {
            mono_window_restore(frame.window);
          }
          do {
            mono_poll_ui();
          } while (mono_pointer->buttons != 0);
        }
        else if (frame.window->minimized) {
          frame.collapse_or_scroll_end = (frame.window->icon_x << 16) | frame.window->icon_y;
          frame.expand_control = ((frame.window->icon_x + frame.window->icon_width) << 16) | frame.window->icon_y;
          if (frame.hit >= frame.collapse_or_scroll_end && frame.hit <= frame.expand_control) {
            mono_window_restore(frame.window);
            do {
              mono_poll_ui();
            } while (mono_pointer->buttons != 0);
          }
        }
        else {
          frame.close_button = ((frame.window->left + 2) << 16) | frame.window->top;
          frame.collapse_or_scroll_end = ((frame.window->left + frame.window->width - 2) << 16) | frame.window->top;
          frame.expand_control = ((frame.window->left + frame.window->width - 3) << 16) | frame.window->top;
          frame.resize_handle = ((frame.window->left + frame.window->width - 1) << 16) |
                                (frame.window->top + frame.window->height);
          // The DOS modal loop also calculates both current slider positions.
          frame.row_slider = ((frame.window->left + frame.window->width) << 16) | (frame.window->top + frame.window->thumb_y + 2);
          frame.column_slider = ((frame.window->left + frame.window->thumb_x + 2) << 16) |
                                (frame.window->top + frame.window->height);
          frame.scroll_up = ((frame.window->left + frame.window->width) << 16) | (frame.window->top + 1);
          frame.scroll_down = ((frame.window->left + frame.window->width) << 16) |
                              (frame.window->top + frame.window->height - 1);
          frame.scroll_right = ((frame.window->left + frame.window->width - 2) << 16) |
                               (frame.window->top + frame.window->height);
          frame.scroll_left = ((frame.window->left + 1) << 16) |
                              (frame.window->top + frame.window->height);
          if (frame.window->left + frame.window->width == frame.column &&
              frame.window->active != 0 &&
              (frame.window->kind) != 1) {
            if (frame.window->top + 3 < frame.row && frame.row < frame.window->top + frame.window->height - 2) {
              mono_window_scroll_drag(frame.window,2);
            }
          }
          if (frame.window->top + frame.window->height == frame.row &&
              frame.window->active != 0 &&
              (frame.window->kind) != 1) {
            if (frame.window->left + 3 < frame.column && frame.column < frame.window->left + frame.window->width - 3) {
              mono_window_scroll_drag(frame.window,1);
            }
          }
          if (frame.hit == frame.scroll_up) {
            --frame.window->percent_y;
            if (frame.window->percent_y < 0) {
              frame.window->percent_y = 0;
            }
            mono_window_update_scroll(frame.window);
            mono_window_draw(frame.window);
          }
          if (frame.hit == frame.scroll_down) {
            ++frame.window->percent_y;
            if (frame.window->percent_y > 100) {
              frame.window->percent_y = 100;
            }
            mono_window_update_scroll(frame.window);
            mono_window_draw(frame.window);
          }
          if (frame.hit == frame.scroll_left) {
            --frame.window->percent_x;
            if (frame.window->percent_x < 0) {
              frame.window->percent_x = 0;
            }
            mono_window_update_scroll(frame.window);
            mono_window_draw(frame.window);
          }
          if (frame.hit == frame.scroll_right) {
            ++frame.window->percent_x;
            if (frame.window->percent_x > 100) {
              frame.window->percent_x = 100;
            }
            mono_window_update_scroll(frame.window);
            mono_window_draw(frame.window);
          }
          if (frame.hit == frame.close_button && (frame.window->kind) == 0) {
            mono_window_close(frame.window);
          }
          if (frame.hit == frame.collapse_or_scroll_end) {
            mono_window_restore(frame.window);
          }
          if (frame.hit == frame.expand_control) {
            mono_window_minimize(frame.window);
          }
          if (frame.hit == frame.resize_handle || frame.resize_handle + 0x10000 == frame.hit) {
            mono_window_resize(frame.window);
          }
          if (frame.hit > frame.close_button && frame.hit < frame.collapse_or_scroll_end &&
              frame.row == frame.window->top) {
            mono_window_drag(frame.window);
          }
          frame.field = mono_field_at_pointer(frame.window);
          if (frame.field != 0) {
            if (mono_pointer->double_click) {
              mono_field_highlight(frame.window,frame.field);
              mono_field_edit(frame.window,frame.field);
            }
            else {
              mono_field_highlight(frame.window,frame.field);
            }
          }
        }
      }
      else {
        if (frame.row == 0) {
          mono_menubar_click(frame.column);
        }
        if (frame.column > 0x48 && frame.row == 0) {
          frame.exit_code = 1;
        }
      }
    }
    frame.key = key_read();
    if (frame.key != 0 && frame.exit_code == 0) {
      if (g_mono_print_window != 0) {
        if (*(int *)(g_mono_print_window + 0x34) != 0) {
          frame.key = 0x100;
          frame.exit_code = frame.key;
        }
      }
      else {
        frame.exit_code = 0;
      }
    }
  } while (frame.exit_code == 0);
  mouse_show();
  g_mono_menu_in = 0;
  // The original caller receives only the low byte of the modal result.
  return (undefined1)frame.exit_code;
}
/** @brief Creates a window on the monochrome debug screen and redraws it.
 *  @note [asm] DOS VA 0x2c8c7, 110 bytes. */
MonoWindow *mono_create_window(int x, int y, int width, int height, char *title)
{
  MonoWindow *window;

  if (g_mono_screen == 0)
    return 0;

  window = mono_window_alloc(x, y, width, height, title);
  g_mono_screen->windows = (MonoNode *)lists_append(g_mono_screen->windows, window);
  mono_redraw_all();
  return window;
}

/** @brief Allocates a window; its position and size are limited to the 80 x 25 text screen.
 *  @note [asm] DOS VA 0x2c935, 404 bytes. */
MonoWindow *mono_window_alloc(int left,int top,int width,int height,char *title)
{
  MonoWindow *window;

  window = (MonoWindow *)_ncalloc(0x58,"winWINDOW","..\\lib\\win.cpp",0x413);
  if (window == 0) {
    return 0;
  }
  if (left > 0x4f) {
    left = 0x4f;
  }
  if (left < 0) {
    left = 0;
  }
  if (top > 0x18) {
    top = 0x18;
  }
  if (top < 0) {
    top = 0;
  }
  if (0x4f - left < width) {
    width = 0x4f - left;
  }
  if (0x18 - top < height) {
    height = 0x18 - top;
  }
  if (width < 0xc) {
    width = 0xc;
  }
  if (height < 3) {
    height = 3;
  }
  window->left = left;
  window->top = top;
  window->width = width;
  window->height = height;
  window->percent_x = 0;
  window->percent_y = 0;
  window->icon_x = 0;
  window->icon_y = 0;
  window->icon_width = 0;
  window->scroll_x = 0;
  window->scroll_y = 0;
  window->thumb_x = 0;
  window->thumb_y = 0;
  window->changed = 0;
  window->minimized = 0;
  window->kind = 0;
  window->fields = 0;
  if (title == 0) {
    memset(window->title,0,0x12);
  }
  else {
    strcpy(window->title,title);
  }
  return window;
}

/** @brief Closes a window, after asking whether to keep changed values.
 *  @note [asm] DOS VA 0x2cac9, 141 bytes. */
void mono_window_close(MonoWindow *window)
{
  char answer[4];

  answer[0] = 0;
  if (window->changed != (char)0) {
    mono_confirm("Save changes before exiting?",answer);
    if (answer[0] != (char)0) {
      mono_window_store_values(window);
    }
  }
  mono_window_free(window);
  if (window == g_print_window) {
    g_print_window = 0;
    sprite_free(g_mono_stdio_buf,"..\\lib\\win.cpp",0x460);
    g_mono_stdio_buf = 0;
  }
  mono_redraw_all();
}

/** @brief Frees a window and its fields and takes it off the screen.
 *  @note [asm] DOS VA 0x2cb56, 137 bytes. */
void mono_window_free(MonoWindow *window)
{
  MonoNode *node;

  for (node = window->fields; node != 0; node = node->next) {
    mono_field_free(node->data);
  }
  lists_free(window->fields,0);
  window->fields = 0;
  g_mono_screen->windows = (MonoNode *)lists_remove(g_mono_screen->windows,window);
  sprite_free(window,"..\\lib\\win.cpp",0x476);
}

/** @brief (not yet identified)
 *  @relates MonoWindow
 *  @note DOS VA 0x2cbdf, 84 bytes. */
void mono_window_draw(MonoWindow *self)

{
  if (self->active == 0) {
    mono_window_to_front(self);
  }
  else if (self->kind == 1) {
    mono_dialog_draw(self,1);
  }
  else {
    mono_window_draw_framed(self,1);
  }
  return;
}

/** @brief Brings a window to the front.
 *  @note [asm] DOS VA 0x2cc33, 87 bytes. */
void mono_window_to_front(MonoWindow *window)
{
  if (g_mono_screen->windows != 0) {
    g_mono_screen->windows = (MonoNode *)lists_remove(g_mono_screen->windows,window);
    g_mono_screen->windows = (MonoNode *)lists_append(g_mono_screen->windows,window);
    mono_redraw_all();
  }
}

/** @brief Brings the window at the back to the front.
 *  @note [asm] DOS VA 0x2cc8a, 91 bytes. */
void mono_window_cycle(void)
{
  MonoWindow *window;

  window = (MonoWindow *)g_mono_screen->windows->data;
  g_mono_screen->windows = (MonoNode *)lists_remove(g_mono_screen->windows,window);
  g_mono_screen->windows = (MonoNode *)lists_append(g_mono_screen->windows,window);
  mono_redraw_all();
}

/** @brief (not yet identified)
 *  @relates MonoWindow
 *  @note DOS VA 0x2cce5, 41 bytes. */
void mono_window_minimize(MonoWindow *self)

{
  self->minimized = 1;
  mono_window_to_back(self);
  mono_redraw_all();
  return;
}

/** @brief (not yet identified)
 *  @relates MonoWindow
 *  @note DOS VA 0x2cd0e, 79 bytes. */
void mono_window_restore(MonoWindow *self)

{
  if (!!(self->minimized)) {
    self->minimized = 0;
  }
  else {
    self->left = 0;
    self->top = 1;
    self->width = 0x4f;
    self->height = 0x17;
  }
  mono_redraw_all();
  return;
}

/** @brief Draws a window: its frame, title and contents, or its icon when it is minimized.
 *  @param active nonzero for the front window (bright frame)
 *  @note [asm] DOS VA 0x2cd5d, 1061 bytes. */
void mono_window_draw_framed(MonoWindow *window,int active)
{
  MonoRect rect;
  char icon[20];
  int half;
  int i;

  if (g_mono_screen == 0) {
    return;
  }
  if (window->minimized != (char)0) {
    icon[0] = '[';
    memcpy(&icon[1],window->title,0x10);
    icon[17] = 0;
    strcat(icon,"]");
    g_mono_attr = 0x70;
    mono_draw_text(g_mono_icon_x,g_mono_icon_y,icon);
    window->icon_x = g_mono_icon_x;
    window->icon_y = g_mono_icon_y;
    window->icon_width = strlen(icon);
    g_mono_icon_x += strlen(icon) + 2;
    if (g_mono_icon_x > 0x3c) {
      --g_mono_icon_y;
      g_mono_icon_x = 1;
    }
    return;
  }
  mono_window_visible_rect(window,&rect);
  if (active != 0) {
    g_mono_attr = 0x70;
  }
  else {
    g_mono_attr = 7;
  }
  mono_draw_line(rect.left,rect.top,g_single_frame.horizontal,rect.width);
  for (i = 1; i < rect.height; i++) {
    mono_draw_line(rect.left + 1,rect.top + i,0x20,rect.width - 1);
    mono_draw_char(rect.left,rect.top + i,g_single_frame.vertical);
    mono_draw_char(rect.left + rect.width,rect.top + i,g_single_frame.vertical);
  }
  mono_draw_line(rect.left,rect.top + rect.height,g_single_frame.horizontal,rect.width);
  mono_draw_char(rect.left,rect.top,g_single_frame.top_left);
  mono_draw_char(rect.left + rect.width,rect.top,g_single_frame.top_right);
  mono_draw_char(rect.left,rect.top + rect.height,g_single_frame.bottom_left);
  mono_draw_char(rect.left + rect.width,rect.top + rect.height,g_single_frame.bottom_right);
  if (window->kind == 0) {
    mono_draw_char(rect.left + 1,rect.top,g_single_frame.tee_left);
    mono_draw_char(rect.left + 2,rect.top,g_single_frame.close_box);
    mono_draw_char(rect.left + 3,rect.top,g_single_frame.tee_right);
  }
  mono_draw_char(rect.left + rect.width - 4,rect.top,g_single_frame.tee_left);
  mono_draw_char(rect.left + rect.width - 2,rect.top,g_single_frame.zoom_box);
  mono_draw_char(rect.left + rect.width - 3,rect.top,g_single_frame.icon_box);
  mono_draw_char(rect.left + rect.width - 1,rect.top,g_single_frame.tee_right);
  mono_draw_char(rect.left + rect.width - 1,rect.top + rect.height,g_single_frame.size_box);
  half = strlen(window->title) / 2;
  if (half + 0xc < rect.width && half != 0) {
    i = rect.width / 2 - 1;
    mono_draw_char(rect.left - half + i,rect.top,g_single_frame.tee_left);
    if ((strlen(window->title) & 1) != 0) {
      mono_draw_char(rect.left + half + i + 2,rect.top,g_single_frame.tee_right);
    }
    else {
      mono_draw_char(rect.left + half + i + 1,rect.top,g_single_frame.tee_right);
    }
    mono_draw_text(rect.left - half + 1 + i,rect.top,window->title);
  }
  if (window->kind == 0) {
    mono_fields_draw(window,active);
  }
  else if (window->kind == 2) {
    mono_text_window_draw(window,active);
  }
}

/** @brief The front-most window under the mouse (a minimized one by its title), or 0.
 *  @note [asm] DOS VA 0x2d182. */
MonoWindow *mono_window_at_pointer(void)
{
  MonoNode *node;
  MonoWindow *window;
  MonoWindow *found;
  int column;
  int row;

  window = 0;
  found = 0;
  column = (int)g_mono_mouse->x / 8;
  row = (int)g_mono_mouse->y / 0x13;
  for (node = g_mono_screen->windows; node != 0; node = node->next) {
    window = (MonoWindow *)node->data;
    if (window->minimized == (char)0) {
      if (column >= window->left && window->left + window->width >= column && row >= window->top && window->top + window->height >= row)
        found = window;
    }
    else if (column >= window->icon_x && window->icon_x + window->icon_width >= column && row == window->icon_y)
      found = window;
  }
  return found;
}

/** @brief The part of a window that is on the screen.
 *  @note [asm] DOS VA 0x2d289, 177 bytes. */
void mono_window_visible_rect(MonoWindow *window,MonoRect *rect)
{
  if (window->left < 0) {
    rect->left = 0;
  }
  else {
    rect->left = window->left;
  }
  if (window->top < 0) {
    rect->top = 0;
  }
  else {
    rect->top = window->top;
  }
  if (window->width + window->left > 0x50) {
    rect->width = 0x50 - window->left;
  }
  else {
    rect->width = window->width;
  }
  if (window->height + window->top > 0x19) {
    rect->height = 0x19 - window->top;
  }
  else {
    rect->height = window->height;
  }
}

/** @brief Creates a window from a table that describes a structure, with one field for each entry.
 *  @param entries the first entry gives the title and the number of entries; the others describe the data in order
 *  @param data the structure to show
 *  @return the window, or 0
 *  @note [asm] DOS VA 0x2d33a, 651 bytes. */
MonoWindow *mono_window_from_template(MonoTemplate *entries,char *data)
{
  int i;
  int count;
  MonoWindow *window;
  MonoField *field;
  int offset;
  int x;
  int y;

  offset = 0;
  if (g_mono_screen == 0) {
    return 0;
  }
  if (entries == 0 || data == 0) {
    mono_print("Can't create window template!\n");
    return 0;
  }
  x = 2;
  y = 2;
  window = mono_window_alloc(5,5,0x14,0xa,entries->label);
  if (window == 0) {
    return 0;
  }
  count = entries->type;
  for (i = 1; i < count; i++) {
    if (entries[i].type == 0xa) {
      field = mono_field_alloc(x,y++,0x41,entries[i].label);
    }
    else {
      field = mono_field_alloc(x,y++,g_type_sizes[entries[i].type] * entries[i].count * 4,entries[i].label);
    }
    window->fields = (MonoNode *)lists_append(window->fields,field);
    if (entries[i].type == 0 && entries[i].count > 1) {
      mono_field_bind(field,8,(char *)(offset + (int)data));
    }
    else if (entries[i].type == 8) {
      mono_field_bind(field,entries[i].type,*(char **)((char *)(offset + (int)data)));
    }
    else if (entries[i].type == 0xa && entries[i].flags != 0) {
      mono_field_bind(field,entries[i].type,(char *)(offset + (int)data));
      field->flags = entries[i].flags;
    }
    else {
      mono_field_bind(field,entries[i].type,(char *)(offset + (int)data));
    }
    strcpy(field->format,entries[i].format);
    field->read_only = entries[i].read_only;
    offset += g_type_sizes[entries[i].type] * entries[i].count;
  }
  mono_window_read_values(window);
  g_mono_screen->windows = (MonoNode *)lists_append(g_mono_screen->windows,window);
  mono_redraw_all();
  return window;
}

/** @brief Puts a window behind all others.
 *  @note [asm] DOS VA 0x2d5c5, 87 bytes. */
void mono_window_to_back(MonoWindow *window)
{
  if (g_mono_screen->windows != 0) {
    g_mono_screen->windows = (MonoNode *)lists_remove(g_mono_screen->windows,window);
    g_mono_screen->windows = (MonoNode *)lists_push_front(g_mono_screen->windows,window);
    mono_redraw_all();
  }
}

/** @brief Converts the text of a window's fields and stores the values in the variables they show.
 *  @note [asm] DOS VA 0x2d61c, 308 bytes. */
void mono_window_store_values(MonoWindow *window)
{
  MonoField *field;
  MonoNode *node;

  if (g_mono_screen == 0)
    return;
  for (node = window->fields; node != 0; node = node->next) {
    field = (MonoField *)node->data;
    if (field->data == 0)
      continue;
    switch ((unsigned)field->type) {
    case 7:
      runtime_b5935(field->value, "%x", field->data);
      break;
    case 3:
    case 4:
      *(int *)field->data = runtime_b55b8(field->value);
      break;
    case 0:
      *field->data = runtime_b55b8(field->value);
      break;
    case 5:
      *(float *)field->data = (float)runtime_b6fa1(field->value);
      break;
    case 8:
      strcpy((char *)field->data, field->value);
      break;
    }
  }
}

/** @brief Reads the data of every field of a window again and formats it as text.
 *  @note [asm] DOS VA 0x2d752, 601 bytes. */
void mono_window_read_values(MonoWindow *window)
{
  MonoField *field;
  MonoFlag *flags;
  MonoNode *node;
  int i;

  if (window->fields == 0) {
    return;
  }
  if (g_mono_screen == 0) {
    return;
  }
  for (node = window->fields; node != 0; node = node->next) {
    field = (MonoField *)node->data;
    if (field->data == 0) {
      return;
    }
    switch ((unsigned)field->type) {
      case 1:
        if (*field->data != (signed char)0) {
          strcpy(field->value,"TRUE");
        }
        else {
          strcpy(field->value,"FALSE");
        }
        break;
      case 7:
        if (field->data != 0) {
          runtime_b0b03(field->value,field->format,*(int *)field->data);
        }
        else {
          strcpy(field->value,"NULL");
        }
        break;
      case 8:
        if (field->data != 0) {
          runtime_b0b03(field->value,"%s",field->data);
        }
        break;
      case 0xa:
        if (field->data != 0 && field->flags != 0) {
          flags = field->flags;
          *field->value = 0;
          for (i = 1; i < (unsigned)flags->mask; i++) {
            if ((flags[i].mask & *field->data) != 0) {
              strcat(field->value,flags[i].name);
            }
          }
        }
        break;
      case 2:
        runtime_b0b03(field->value,field->format,*(short *)field->data);
        break;
      case 3:
      case 4:
      case 5:
      case 9:
      case 0xb:
        runtime_b0b03(field->value,field->format,*(int *)field->data);
        break;
      case 6:
        runtime_b0b03(field->value,field->format,*(double *)field->data);
        break;
      case 0:
        runtime_b0b03(field->value,field->format,*field->data);
        break;
      default:
        break;
    }
  }
}

/** @brief Changes a window's size while the mouse button is down on its lower right corner.
 *  @note [asm] DOS VA 0x2d9ab, 256 bytes. */
void mono_window_resize(MonoWindow *window)
{
  int column;
  int row;
  int old_width;
  int old_height;

  old_width = 0;
  old_height = 0;
  mono_poll_ui();
  while (g_mono_mouse->buttons != 0) {
    column = (int)g_mono_mouse->x / 8;
    if (column > 0x50) {
      column = 0x50;
    }
    row = (int)g_mono_mouse->y / 0x13;
    if (row > 0x18) {
      row = 0x18;
    }
    window->width = column - window->left;
    window->height = row - window->top;
    if (window->width < 8) {
      window->width = 8;
    }
    if (window->height < 2) {
      window->height = 2;
    }
    if (window->width != old_width || window->height != old_height) {
      mono_redraw_all();
    }
    old_width = window->width;
    old_height = window->height;
    mono_poll_ui();
  }
}

/** @brief Moves a window while the mouse button is down on its title.
 *  @note [asm] DOS VA 0x2daab, 321 bytes. */
void mono_window_drag(MonoWindow *window)
{
  int column;
  int row;
  int old_left;
  int old_top;
  int grip;

  old_left = 0;
  old_top = 0;
  grip = 0;
  mono_poll_ui();
  grip = (int)g_mono_mouse->x / 8 - window->left;
  while (g_mono_mouse->buttons != 0) {
    column = (int)g_mono_mouse->x / 8;
    row = (int)g_mono_mouse->y / 0x13;
    window->left = column - grip;
    window->top = row;
    if (window->left < 0) {
      window->left = 0;
    }
    if (window->top < 1) {
      window->top = 1;
    }
    if (window->left + window->width > 0x4f) {
      window->left = 0x4f - window->width;
    }
    if (window->top + window->height > 0x18) {
      window->top = 0x18 - window->height;
    }
    if (window->left != old_left || window->top != old_top) {
      mono_redraw_all();
    }
    old_left = window->left;
    old_top = window->top;
    mono_poll_ui();
  }
}

/** @brief Shows a message with OK and CANCEL buttons and waits for the answer.
 *  @param answer receives 1 for OK, 0 for CANCEL; may be 0
 *  @note [asm] DOS VA 0x2dbec, 573 bytes. */
void mono_confirm(char *message,char *answer)
{
  MonoField *field;
  char line[32];
  MonoWindow *window;
  int lines;
  int length;
  int x;

  if (g_mono_screen == 0) {
    return;
  }
  window = mono_window_alloc(0x14,5,0x28,strlen(message) / 0x1e + 6,"xxx");
  window->kind = 1;
  lines = 0;
  do {
    memset(line,0,0x1e);
    if (strlen(message) > 0x1e) {
      length = 0x1e;
      while (message[length--] != ' ' && length >= 0) {
      }
      length++;
      memcpy(line,message,length);
      line[length] = 0;
      message += length;
    }
    else {
      strcpy(line,message);
      message += strlen(message);
    }
    x = 0x14 - strlen(line) / 2;
    field = mono_field_alloc(x,lines++ + 2,strlen(line),0);
    strcpy(field->value,line);
    window->fields = (MonoNode *)lists_append(window->fields,field);
  } while (strlen(message) >= 1);
  field = mono_field_alloc(5,lines + 4,0,"[ OK ]");
  field->button = 1;
  window->fields = (MonoNode *)lists_append(window->fields,field);
  field = mono_field_alloc(0x1c,lines + 4,0,"[CANCEL]");
  field->button = 2;
  window->fields = (MonoNode *)lists_append(window->fields,field);
  g_mono_screen->windows = (MonoNode *)lists_append(g_mono_screen->windows,window);
  mono_redraw_all();
  do {
    mono_poll_ui();
  } while (g_mono_mouse->buttons != 0);
  if (answer != 0) {
    *answer = mono_dialog_wait();
  }
  else {
    mono_dialog_wait();
  }
  mono_window_close(window);
}

/** @brief Shows a message with an OK button and waits until it is closed.
 *  @note [asm] DOS VA 0x2de29, 489 bytes. */
void mono_message(char *message)
{
  MonoField *field;
  char line[32];
  MonoWindow *window;
  int lines;
  int length;
  int x;

  if (g_mono_screen == 0) {
    return;
  }
  window = mono_window_alloc(0x14,5,0x28,strlen(message) / 0x1e + 6,"xxx");
  window->kind = 1;
  lines = 0;
  do {
    memset(line,0,0x1e);
    if (strlen(message) > 0x1e) {
      length = 0x1e;
      while (message[length--] != ' ' && length >= 0) {
      }
      length++;
      memcpy(line,message,length);
      line[length] = 0;
      message += length;
    }
    else {
      strcpy(line,message);
      message += strlen(message);
    }
    x = 0x14 - strlen(line) / 2;
    field = mono_field_alloc(x,lines++ + 2,strlen(line),0);
    strcpy(field->value,line);
    window->fields = (MonoNode *)lists_append(window->fields,field);
  } while (strlen(message) >= 1);
  field = mono_field_alloc(0x11,lines + 4,0,"[ OK ]");
  field->button = 1;
  window->fields = (MonoNode *)lists_append(window->fields,field);
  g_mono_screen->windows = (MonoNode *)lists_append(g_mono_screen->windows,window);
  mono_redraw_all();
  do {
    mono_poll_ui();
  } while (g_mono_mouse->buttons != 0);
  mono_dialog_wait();
  mono_window_close(window);
}

/** @brief Asks for a line of text.
 *  @param initial text to start with, or 0
 *  @param result receives the text
 *  @param length its longest length
 *  @return 1 when it was entered, 0 when it was cancelled
 *  @note [asm] DOS VA 0x2e012, 640 bytes. */
int mono_prompt(char *message,char *initial,char *result,int length)
{
  MonoWindow *window;
  char line[32];
  int x;
  int lines;
  int end;
  MonoField *field;
  int entered;

  if (g_mono_screen == 0) {
    return 0;
  }
  window = mono_window_alloc(0x14,5,0x28,strlen(message) / 0x1e + 8,"xxx");
  window->kind = 1;
  lines = 0;
  do {
    memset(line,0,0x1e);
    if (strlen(message) > 0x1e) {
      end = 0x1e;
      while (message[end--] != ' ' && end >= 0) {
      }
      end++;
      memcpy(line,message,end);
      line[end] = 0;
      message += end;
    }
    else {
      strcpy(line,message);
      message += strlen(message);
    }
    x = 0x14 - strlen(line) / 2;
    field = mono_field_alloc(x,lines++ + 2,strlen(line),0);
    strcpy(field->value,line);
    window->fields = (MonoNode *)lists_append(window->fields,field);
  } while (strlen(message) >= 1);
  field = mono_field_alloc(5,lines + 6,0,"[ OK ]");
  field->button = 1;
  window->fields = (MonoNode *)lists_append(window->fields,field);
  field = mono_field_alloc(0x1c,lines + 6,0,"[CANCEL]");
  field->button = 2;
  window->fields = (MonoNode *)lists_append(window->fields,field);
  g_mono_screen->windows = (MonoNode *)lists_append(g_mono_screen->windows,window);
  mono_redraw_all();
  g_mono_attr = 7;
  x = 0x14 - length / 2;
  do {
    mono_poll_ui();
  } while (g_mono_mouse->buttons != 0);
  entered = mono_text_entry(window->left + x,window->top + lines + 4,initial,result,length);
  mono_window_close(window);
  return entered;
}

/** @brief Draws a dialog window: a double frame and its fields.
 *  @note [asm] DOS VA 0x2e292, 361 bytes. */
void mono_dialog_draw(MonoWindow *window,int active)
{
  int i;
  MonoRect rect;

  mono_window_visible_rect(window,&rect);
  if (active != 0) {
    g_mono_attr = 0x70;
  }
  else {
    g_mono_attr = 7;
  }
  mono_draw_line(rect.left,rect.top,g_double_frame.horizontal,rect.width);
  for (i = 1; i < rect.height; i++) {
    mono_draw_line(rect.left + 1,rect.top + i,0x20,rect.width - 1);
    mono_draw_char(rect.left,rect.top + i,g_double_frame.vertical);
    mono_draw_char(rect.left + rect.width,rect.top + i,g_double_frame.vertical);
  }
  mono_draw_line(rect.left,rect.top + rect.height,g_double_frame.horizontal,rect.width);
  mono_draw_char(rect.left,rect.top,g_double_frame.top_left);
  mono_draw_char(rect.left + rect.width,rect.top,g_double_frame.top_right);
  mono_draw_char(rect.left,rect.top + rect.height,g_double_frame.bottom_left);
  mono_draw_char(rect.left + rect.width,rect.top + rect.height,g_double_frame.bottom_right);
  mono_fields_draw(window,active);
}

/** @brief Allocates a field with room for its value.
 *  @param width characters of the value (at least 10 are reserved)
 *  @param label text in front of the value, at most 17 characters; may be 0
 *  @note [asm] DOS VA 0x2e3fb, 352 bytes. */
MonoField *mono_field_alloc(int x,int y,int width,char *label)
{
  MonoField *field;

  field = (MonoField *)_ncalloc(0x54,"FIELD","..\\lib\\win.cpp",0x7c5);
  if (field == 0) {
    return 0;
  }
  field->x = x;
  field->y = y;
  field->width = width;
  field->button = 0;
  field->value = (char *)mono_pool_alloc(field->width > 0xa ? field->width + 1 : 0xa);
  field->value_size = field->width > 0xa ? field->width + 1 : 0xa;
  memset(field->value,0,field->width + 1);
  if (label != 0) {
    if (strlen(label) > 0x11) {
      mono_print("Label (%s) too large!\n",label);
      field->label_width = 0;
    }
    else {
      strcpy(field->label,label);
      field->label_width = strlen(label) + 1;
    }
  }
  else {
    field->label[0] = 0;
    field->label_width = 0;
  }
  field->type = 0;
  field->data = 0;
  return field;
}

/** @brief Frees a field.
 *  @note [asm] DOS VA 0x2e55b, 40 bytes. */
void mono_field_free(void *field)
{
  sprite_free(field,"..\\lib\\win.cpp",0x7f5);
}

/** @brief Draws one field of a window, cut off at the window's edges.
 *  @param active nonzero: also draw the scroll bars (not for dialogs)
 *  @note [asm] DOS VA 0x2e583, 588 bytes. */
void mono_field_draw(MonoWindow *window,MonoField *field,int active)
{
  int x;
  int y;
  int value_x;
  int value_y;
  int length;

  memset(g_field_text,0,0x4f);
  if (active != 0 && window->kind != 1) {
    mono_window_draw_scrollbars(window);
  }
  if (field->x - window->scroll_x < window->width) {
    if (field->y - window->scroll_y < window->height) {
      x = window->left + field->x - window->scroll_x;
      y = window->top + field->y - window->scroll_y;
      if (y < window->top) {
        return;
      }
      value_x = x + field->label_width;
      value_y = y;
      if (x + field->label_width > window->left + window->width) {
        strcat(g_field_text,field->label);
        length = window->left + window->width - x;
        if (length < 1) {
          return;
        }
        g_field_text[length] = 0;
      }
      else {
        strcpy(g_field_text,field->label);
      }
      if (window->left + 1 > x) {
        if (window->left - x < strlen(g_field_text)) {
          mono_draw_text(window->left + 1,y,&g_field_text[window->left - x]);
        }
      }
      else {
        mono_draw_text(x,y,g_field_text);
      }
      length = strlen(field->value);
      mono_draw_char(strlen(g_field_text) + x,y,0x20);
      if (value_x + length > window->left + window->width) {
        strcpy(g_field_text,field->value);
        length = window->left + window->width - value_x;
        if (length < 1) {
          return;
        }
        g_field_text[length] = 0;
      }
      else {
        strcpy(g_field_text,field->value);
      }
      if (field->value == 0 || length == 0) {
        return;
      }
      mono_draw_text(value_x,value_y,g_field_text);
    }
  }
}

/** @brief Draws all fields of a window, cut off at the window's edges.
 *  @param active nonzero: also draw the scroll bars (not for dialogs)
 *  @note [asm] DOS VA 0x2e7cf, 733 bytes. */
void mono_fields_draw(MonoWindow *window,int active)
{
  MonoField *field;
  MonoNode *node;
  int x;
  int y;
  int value_x;
  int value_y;
  int unused;
  int length;

  unused = 0;
  memset(g_line_text,0,0x4f);
  if (active != 0 && window->kind != 1) {
    mono_window_draw_scrollbars(window);
  }
  if (window->fields == 0) {
    return;
  }
  for (node = window->fields; node != 0; node = node->next) {
    field = (MonoField *)node->data;
    x = window->left + field->x - window->scroll_x;
    y = window->top + field->y - window->scroll_y;
    if (field->x - window->scroll_x < window->width) {
      if (field->y - window->scroll_y < window->height) {
        if (y > window->top) {
          value_x = x + field->label_width;
          value_y = y;
          if (x + field->label_width > window->left + window->width) {
            strcpy(g_line_text,field->label);
            length = window->left + window->width - x;
            if (length < 1) {
              goto next;
            }
            g_line_text[length] = 0;
          }
          else {
            strcpy(g_line_text,field->label);
          }
          if (window->left + 1 > x) {
            if (window->left - x < strlen(g_line_text)) {
              mono_draw_text(window->left + 1,y,&g_line_text[window->left - x]);
            }
          }
          else {
            mono_draw_text(x,y,g_line_text);
          }
          length = strlen(field->value);
          mono_draw_char(strlen(g_line_text) + x,y,0x20);
          if (value_x + length > window->left + window->width) {
            strcpy(g_line_text,field->value);
            length = window->left + window->width - value_x;
            if (length < 1) {
              goto next;
            }
            g_line_text[length] = 0;
          }
          else {
            strcpy(g_line_text,field->value);
          }
          if (field->value == 0 || length == 0) {
            goto next;
          }
          if (window->left + 1 > value_x) {
            if (window->left - value_x < strlen(g_line_text)) {
              mono_draw_text(window->left + 1,value_y,&g_line_text[window->left - value_x]);
            }
          }
          else {
            mono_draw_text(value_x,value_y,g_line_text);
          }
        }
      }
    }
  next:
    if (field == 0) {              /* the original tests this without using the result */
    }
  }
}

/** @brief Highlights a field while the mouse button is down on it.
 *  @note [asm] DOS VA 0x2eaac, 79 bytes. */
void mono_field_highlight(MonoWindow *window,MonoField *field)
{
  g_mono_attr = 0x70;
  mono_fields_draw(window,1);
  g_mono_attr = 7;
  mono_field_draw(window,field,1);
  do {
    mono_poll_ui();
  } while (g_mono_mouse->buttons != 0);
}

/** @brief Asks for a new value of a field (double click).
 *  @note [asm] DOS VA 0x2eafb, 70 bytes. */
void mono_field_edit(MonoWindow *window,MonoField *field)
{
  if (field->read_only == (char)0) {
    if (mono_prompt(field->label,field->value,field->value,field->value_size) != 0) {
      window->changed = 1;
    }
  }
}

/** @brief Copies the text of mono_print into its window.
 *  @note [asm] DOS VA 0x2eb41, 274 bytes. */
void mono_text_window_draw(MonoWindow *window,int active)
{
  MonoRect rect;
  int column;
  int row;
  char *cell;
  char *source;

  if (active != 0 && window->kind != 1) {
    mono_window_draw_scrollbars(window);
  }
  mono_window_visible_rect(window,&rect);
  for (row = 1; row < rect.height; row++) {
    for (column = 1; column < rect.width; column++) {
      cell = (char * )((rect.left * 2 + 0xb0000) + rect.top * 0xa0 + column * 2 + row * 0xa0);
      source = (char *)(g_mono_stdio_buf + window->scroll_x * 2 + window->scroll_y * 0xa0 + column * 2 + row * 0xa0);
      if ((int)cell < 0xb0000 || 0xb0fa0 < (int)cell) {
        mono_print("Illegal memory write averted.\n");
      }
      else {
        *cell = *source;
        cell[1] = g_mono_attr;
      }
    }
  }
}

/** @brief Reads one keystroke via C runtime getch() and writes the byte to the widget's target buffer pointer (+0x0c).
 *  @param widget  pointer to the debug window input field struct; target char* is stored at offset +0x0c.
 *  @note [asm] DOS VA 0x2ec53, 32 bytes. */
void win_read_key_into_field(int widget)

{
  **(char **)(widget + 0xc) = (char)getch();
  return;
}

/** @brief Sets the variable that a field shows, and its type.
 *  @note [asm] DOS VA 0x2ec73, 35 bytes. */
void mono_field_bind(MonoField *field,int type,void *data)
{
  field->type = type;
  field->data = (signed char *)data;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x2ec96, 37 bytes. */
void mono_field_unbind(int param_1)

{
  *(undefined4 *)(param_1 + 0x34) = 0;
  *(undefined4 *)(param_1 + 0x38) = 0;
  return;
}

/** @brief The field of a window under the mouse, or 0.
 *  @note [asm] DOS VA 0x2ecbb, 334 bytes. */
MonoField *mono_field_at_pointer(MonoWindow *window)
{
  MonoNode *node;
  MonoField *field;
  MonoRect rect;
  int left;
  int top;
  int right;
  int column;
  int row;

  for (node = window->fields; node != 0; node = node->next) {
    field = (MonoField *)node->data;
    left = window->left + field->x - window->scroll_x;
    top = window->top + field->y - window->scroll_y;
    right = left + field->label_width;
    if (field->value != 0) {
      right += strlen(field->value);
    }
    if (left < window->left) {
      right -= window->left - left;
      left = window->left;
    }
    if (window->left + window->width < right) {
      right = window->left + window->width;
    }
    column = (int)g_mono_mouse->x / 8;
    row = (int)g_mono_mouse->y / 0x13;
    mono_window_visible_rect(window,&rect);
    if (rect.left + rect.width == column) {
      return 0;
    }
    if (row == top) {
      if (column < left || column > right) {
        continue;
      }
      return field;
    }
  }
  return 0;
}

/** @brief Adds an entry to a menu, or a menu to the menu bar.
 *  @param label at most 27 characters; "-" is a separator line
 *  @param action called when the entry is chosen, or 0
 *  @param parent the menu, or 0 for the menu bar
 *  @note [asm] DOS VA 0x2ee09, 348 bytes. */
MonoMenu *mono_menu_add(char *label,void *action,MonoMenu *parent)
{
  MonoMenu *menu;

  if (g_mono_screen == 0) {
    return 0;
  }
  menu = (MonoMenu *)_ncalloc(0x20,"MENU","..\\lib\\win.cpp",0x95c);
  if (menu == 0) {
    mono_print("%s\n","Could not allocate menu item.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\win.cpp",0x95f);
    sttng_fatal_error(0,"Could not allocate menu item.",config_error_exit_code());
  }
  if (strlen(label) > 0x1b) {
    mono_print("%s\n","Menu label too long!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\win.cpp",0x962);
    sttng_fatal_error(0,"Menu label too long!",config_error_exit_code());
  }
  strcpy(menu->label,label);
  menu->action = action;
  menu->entries = 0;
  menu->width = strlen(label);
  if (parent != 0) {
    parent->entries = (MonoNode *)lists_append(parent->entries,menu);
  }
  else {
    g_mono_menus = (MonoNode *)lists_append(g_mono_menus,menu);
  }
  return menu;
}

/** @brief Removes a menu entry from its parent, or a whole menu (parent 0) from the menu bar.
 *  @note [asm] DOS VA 0x2ef65, 126 bytes. */
void mono_menu_remove(MonoMenu *menu,MonoMenu *parent)
{
  if (parent != 0) {
    parent->entries = (MonoNode *)lists_remove(parent->entries,menu);
  }
  else {
    if (lists_find_node(g_mono_menus,menu) != 0) {
      lists_free(menu->entries,mono_menu_free);
      menu->entries = 0;
      g_mono_menus = (MonoNode *)lists_remove(g_mono_menus,menu);
    }
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x2efe3, 89 bytes. */
void mono_menu_free(int param_1)

{
  *(undefined4 *)(param_1 + 0x18) = 0;
  if (*(int *)(param_1 + 0x1c) != 0) {
    lists_free(*(Menu **)(param_1 + 0x1c),mono_menu_free);
  }
  *(undefined4 *)(param_1 + 0x1c) = 0;
  sprite_free(param_1,"..\\lib\\win.cpp",0x98e);
  return;
}

/** @brief Draws the menu bar.
 *  @note [asm] DOS VA 0x2f03c, 122 bytes. */
void mono_menubar_draw(void)
{
  MonoMenu *menu;
  MonoNode *node;
  int x;

  x = 1;
  if (g_mono_menus == 0 || g_mono_screen == 0) {
    return;
  }
  g_mono_attr = 0x70;
  for (node = g_mono_menus; node != 0; node = node->next) {
    menu = (MonoMenu *)node->data;
    mono_draw_text(x,0,menu->label);
    x += menu->width + 3;
    if (x >= 0x3d) {
      break;
    }
  }
}

/** @brief Handles a click on the menu bar: runs or opens the menu at a column.
 *  @note [asm] DOS VA 0x2f0b6. */
void mono_menubar_click(int column)
{
  MonoMenu *menu;
  MonoMenu *chosen;
  MonoNode *node;
  int x;

  chosen = 0;
  x = 1;
  for (node = g_mono_menus; node != 0; node = node->next) {
    menu = (MonoMenu *)node->data;
    if (column >= x && x + menu->width >= column) {
      chosen = menu;
      g_mono_attr = 7;
      mono_draw_text(x,0,chosen->label);
      break;
    }
    x += menu->width + 3;
  }
  if (chosen != 0) {
    if (chosen->action != 0)
      ((MonoAction)chosen->action)(chosen);
    if (chosen->entries != 0)
      mono_dropdown(chosen,x);
  }
  do {
    mono_poll_ui();
  } while (g_mono_mouse->buttons != 0);
  mono_redraw_all();
}

/** @brief Opens a menu and follows the mouse until an entry is chosen or the mouse is clicked outside it.
 *  @note [asm] DOS VA 0x2f18b, 301 bytes. */
void mono_dropdown(MonoMenu *menu,int x)
{
  int column;
  int row;
  int width;
  int height;
  int index;
  int done;
  MonoMenu *entry;
  MonoNode *node;

  done = 0;
  mono_menu_draw(menu,x,&width,&height);
  do {
    mono_poll_ui();
  } while (g_mono_mouse->buttons != 0);
  do {
    mono_poll_ui();
    if (g_mono_mouse->active != (unsigned char)0) {
      column = (int)g_mono_mouse->x / 8;
      row = (int)g_mono_mouse->y / 0x13;
      if (column < x || x + width < column || row < 2 || height + 2 < row) {
        break;
      }
      index = row - 2;
      node = (MonoNode *)lists_nth(menu->entries,index);
      if (node == 0) {
        break;
      }
      g_mono_attr = 7;
      entry = (MonoMenu *)node->data;
      if (entry->label[0] != '-') {
        mono_draw_text(x + 1,row,entry->label);
        if (entry->action != 0) {
          ((MonoAction)entry->action)(entry);
        }
        done = 1;
      }
    }
  } while (done == 0);
}

/** @brief Draws an open menu.
 *  @param width receives the width of its frame
 *  @param height receives the number of lines plus 1
 *  @note [asm] DOS VA 0x2f2b8, 570 bytes. */
void mono_menu_draw(MonoMenu *menu,int x,int *width,int *height)
{
  MonoMenu *entry;
  MonoNode *node;
  int i;
  int widest;
  int lines;

  widest = 0;
  lines = 1;
  for (node = menu->entries; node != 0; node = node->next) {
    entry = (MonoMenu *)node->data;
    widest = widest > entry->width ? widest : entry->width;
    lines++;
  }
  widest += 2;
  *width = widest;
  *height = lines;
  g_mono_attr = 0x70;
  mono_draw_line(x,1,g_single_frame.horizontal,widest);
  mono_draw_char(x,1,g_single_frame.top_left);
  mono_draw_char(x + widest,1,g_single_frame.top_right);
  for (i = 2; i <= lines; i++) {
    mono_draw_line(x,i,0x20,widest);
    mono_draw_char(x,i,g_single_frame.vertical);
    mono_draw_char(x + widest,i,g_single_frame.vertical);
  }
  mono_draw_line(x,lines + 1,g_single_frame.horizontal,widest);
  mono_draw_char(x,lines + 1,g_single_frame.bottom_left);
  mono_draw_char(x + widest,lines + 1,g_single_frame.bottom_right);
  lines = 2;
  for (node = menu->entries; node != 0; node = node->next) {
    entry = (MonoMenu *)node->data;
    if (entry->label[0] == '-') {
      mono_draw_line(x,lines,g_single_frame.horizontal,widest);
      mono_draw_char(x,lines,g_single_frame.tee_right);
      mono_draw_char(x + widest,lines,g_single_frame.tee_left);
    }
    else {
      mono_draw_text(x + 1,lines,entry->label);
    }
    lines++;
  }
}

/** @brief Writes a text on the monochrome screen with the current attribute.
 *  @note [asm] DOS VA 0x2f4f2, 126 bytes. The original never ends when the text runs past the screen. */
void mono_draw_text(int x,int y,char *text)
{
  int i;
  char *cell;

  i = 0;
  cell = (char *)(y * 0xa0 + 0xb0000 + x * 2);
  while (*text != (char)0 && i < 0x50) {
    if ((int)cell > 0xb0fa0) {
      mono_print("Illegal memory write averted.\n");
    }
    else {
      *cell = *text++;
      cell[1] = g_mono_attr;
      cell += 2;
      i++;
    }
  }
}

/** @brief Writes one character on the monochrome screen with the current attribute.
 *  @note [asm] DOS VA 0x2f570, 95 bytes. */
void mono_draw_char(int x,int y,int character)
{
  char *cell;

  cell = (char * )(x * 2 + y * 0xa0 + 0xb0000);
  if ((int)cell < 0xb0000 || (int)cell > 0xb0fa0) {
    mono_print("Illegal memory write averted.\n");
  }
  else {
    *cell = character;
    cell[1] = g_mono_attr;
  }
}

/** @brief Repeats one character along a line of the monochrome screen.
 *  @note [asm] DOS VA 0x2f5cf, 125 bytes. */
void mono_draw_line(int x,int y,signed char character,int count)
{
  char *cell;
  int i;

  for (i = 0; i < count; i++) {
    cell = (char * )((i + x) * 2 + y * 0xa0 + 0xb0000);
    if ((int)cell < 0xb0000 || (int)cell > 0xb0fa0) {
      mono_print("Illegal memory write averted.\n");
    }
    else {
      *cell = character;
      cell[1] = g_mono_attr;
    }
  }
}

/** @brief Follows the mouse on a scroll bar while its button is down.
 *  @param bar 1 the horizontal bar, 2 the vertical one
 *  @note [asm] DOS VA 0x2f64c, 490 bytes. */
void mono_window_scroll_drag(MonoWindow *window,int bar)
{
  int column;
  int row;
  int old_x;
  int old_y;
  int left;
  int right;
  int top;
  int bottom;
  int width;
  int height;

  old_x = 0;
  old_y = 0;
  left = 0;
  right = 0;
  top = 0;
  bottom = 0;
  if (bar == 1) {
    left = window->left + 2;
    right = window->left + window->width - 2;
    width = right - left;
  }
  else {
    top = window->top + 2;
    bottom = window->top + window->height - 2;
    height = bottom - top;
  }
  mono_poll_ui();
  while (g_mono_mouse->buttons != 0) {
    old_x = window->percent_x;
    old_y = window->percent_y;
    column = (int)g_mono_mouse->x / 8;
    if (column > 0x50) {
      column = 0x50;
    }
    row = (int)g_mono_mouse->y / 0x13;
    if (row > 0x18) {
      row = 0x18;
    }
    if (bar == 1) {
      if (column < left) {
        window->percent_x = 0;
      }
      else if (column > right) {
        window->percent_x = 0x64;
      }
      else {
        window->percent_x = (column - left) * 100.0 / (right - left);
      }
    }
    else {
      if (row < top) {
        window->percent_y = 0;
      }
      else if (row > bottom) {
        window->percent_y = 0x64;
      }
      else {
        window->percent_y = (row - top) * 100.0 / (bottom - top);
      }
    }
    if (old_x != window->percent_x || old_y != window->percent_y) {
      mono_window_draw_scrollbars(window);
    }
    mono_poll_ui();
  }
  mono_window_draw(window);
}

/** @brief Computes the scroll position of a window from its scroll percentages and the size of its contents.
 *  @return bit 0: it needs a horizontal scroll bar, bit 1: a vertical one
 *  @note [asm] DOS VA 0x2f836, 563 bytes. The width test compares with the left edge, like the original. */
int mono_window_update_scroll(MonoWindow *window)
{
  MonoNode *node;
  MonoField *field;
  int bars;
  int widest;
  int lines;
  int width;
  int track_x;
  int track_y;

  bars = 0;
  widest = 0;
  lines = 0;
  width = 0;
  track_x = 0;
  track_y = 0;
  if (window->kind == 2) {
    widest = 0x50;
    lines = 0x19;
  }
  else {
    for (node = window->fields; node != 0; node = node->next) {
      field = (MonoField *)node->data;
      width = strlen(field->value) + field->label_width + 2;
      widest = widest > width ? widest : width;
      lines++;
    }
    if (widest > 0x50) {
      widest = 0x50;
    }
  }
  if (lines < window->height && widest < window->width) {
    window->scroll_x = 0;
    window->scroll_y = 0;
    window->thumb_x = 0;
    window->thumb_y = 0;
    window->percent_x = 0;
    window->percent_y = 0;
    return 0;
  }
  if (lines > window->height) {
    bars |= 2;
    track_y = window->height - 4;
    window->scroll_y = (lines - window->height) * (window->percent_y / 100.0);
    window->thumb_y = window->percent_y / 100.0 * track_y;
  }
  else {
    window->scroll_y = 0;
    window->thumb_y = 0;
    window->percent_y = 0;
  }
  if (widest > window->left) {
    bars |= 1;
    track_x = window->width - 5;
    window->scroll_x = (widest - window->width) * (window->percent_x / 100.0);
    window->thumb_x = window->percent_x / 100.0 * track_x;
  }
  else {
    window->scroll_x = 0;
    window->thumb_x = 0;
    window->percent_x = 0;
  }
  return bars;
}

/** @brief Draws the scroll bars that a window needs.
 *  @note [asm] DOS VA 0x2fa69, 428 bytes. */
void mono_window_draw_scrollbars(MonoWindow *window)
{
  MonoRect rect;
  int unused_14;
  int unused_10;
  int bars;
  int i;
  char attribute;

  unused_14 = 0;
  unused_10 = 0;
  mono_window_visible_rect(window,&rect);
  bars = mono_window_update_scroll(window);
  attribute = g_mono_attr;
  g_mono_attr = 0x70;
  if ((bars & 2) != 0) {
    for (i = 1; i < rect.height; i++) {
      mono_draw_char(rect.left + rect.width,rect.top + i,g_single_frame.track);
    }
    mono_draw_char(rect.left + rect.width,rect.top + 1,g_single_frame.arrow_up);
    mono_draw_char(rect.left + rect.width,rect.top + rect.height - 1,g_single_frame.arrow_down);
    mono_draw_char(rect.left + rect.width,rect.top + window->thumb_y + 2,g_single_frame.thumb);
  }
  if ((bars & 1) != 0) {
    for (i = 1; rect.width - 1 > i; i++) {
      mono_draw_char(rect.left + i,rect.top + rect.height,g_single_frame.track);
    }
    mono_draw_char(rect.left + 1,rect.top + rect.height,g_single_frame.arrow_left);
    mono_draw_char(rect.left + rect.width - 2,rect.top + rect.height,g_single_frame.arrow_right);
    mono_draw_char(rect.left + window->thumb_x + 2,rect.top + rect.height,g_single_frame.thumb);
  }
  g_mono_attr = attribute;
}

#define DAT_0020fc38 (*(int **)&DAT_0020fc38)
#define DAT_0020fc3c (*(char **)&DAT_0020fc3c)
/** @brief Polls the mouse and shows it on the monochrome screen by changing the attribute of its cell.
 *  @note [asm] DOS VA 0x2fc15, 329 bytes. */
void mono_poll_ui(void)
{
  mouse_poll(g_mono_mouse);
  g_mono_mouse_column = (int)g_mono_mouse->x / 8;
  g_mono_mouse_row = (int)g_mono_mouse->y / 19.9;
  g_mono_mouse_cell = (signed char *)(g_mono_mouse_column * 2 + 0xb0000 + g_mono_mouse_row * 0xa0 + 1);
  if (g_mono_mouse_cell != g_mono_last_cell) {
    if (g_mono_last_cell != 0) {
      if (*g_mono_last_cell == 0x79 || *g_mono_last_cell == 0x78) {
        *g_mono_last_cell = g_mono_cell_attr;
      }
    }
    g_mono_cell_attr = *g_mono_mouse_cell;
    if (*g_mono_mouse_cell == 0x78 || *g_mono_mouse_cell == 0x70) {
      *g_mono_mouse_cell = 0x79;
    }
    else {
      *g_mono_mouse_cell = 0x78;
    }
    g_mono_shown_attr = *g_mono_mouse_cell;
    g_mono_last_cell = g_mono_mouse_cell;
  }
  else if (*g_mono_last_cell != g_mono_shown_attr) {
    g_mono_cell_attr = *g_mono_last_cell;
    if (g_mono_shown_attr == 0x78) {
      *g_mono_last_cell = 0x79;
    }
    else {
      *g_mono_last_cell = 0x78;
    }
    g_mono_shown_attr = *g_mono_last_cell;
  }
}
#undef DAT_0020fc38
#undef DAT_0020fc3c

/** @brief Waits for the answer to the front dialog: a click on a button, Return or Escape.
 *  @return 1 for OK, 0 for CANCEL
 *  @note [asm] DOS VA 0x2fd5e, 296 bytes. */
int mono_dialog_wait(void)
{
  MonoNode *node;
  MonoField *field;
  MonoWindow *window;
  int key;

  key = 0;
  while (1) {
    mono_poll_ui();
    if (g_mono_mouse->active != (unsigned char)0) {
      window = 0;
      for (node = g_mono_screen->windows; node != 0; node = node->next) {
        window = (MonoWindow *)node->data;
      }
      if (window == 0) {
        return 0;
      }
      field = mono_field_at_pointer(window);
      if (field != 0) {
        if (field->button == 1) {
          g_mono_attr = 7;
          mono_field_draw(window,field,0);
          delay(0x32);
          return 1;
        }
        if (field->button == 2) {
          g_mono_attr = 7;
          mono_field_draw(window,field,0);
          delay(0x32);
          return 0;
        }
      }
    }
    key = key_read();
    if (key != 0) {
      if (key == 0xd || key == 0x1b) {
        if (key == 0xd) {
          return 1;
        }
        return 0;
      }
    }
  }
}

/** @brief Edits a line of text on the monochrome screen until Return, Escape or a click on a button.
 *  @param initial text to start with, or 0
 *  @param result receives the text
 *  @param length its longest length
 *  @return 1 when it was entered, 0 when it was cancelled
 *  @note [asm] DOS VA 0x2fe86, 715 bytes. */
int mono_text_entry(int x,int y,char *initial,char *result,int length)
{
  char text[80];
  int count;
  int old_character;
  int done;
  int key;
  int control;
  int accepted;
  int cursor_shown;
  signed char *cell;
  MonoWindow *window;
  MonoField *field;
  MonoNode *node;

  count = 0;
  cursor_shown = 0;
  old_character = 0;
  done = 0;
  key = 0;
  control = 0;
  accepted = 0;
  memset(text,'.',length - 1);
  text[length - 1] = 0;
  g_mono_attr = 7;
  mono_draw_text(x,y,text);
  if (initial != 0) {
    strcpy(text,initial);
    count = strlen(initial);
    mono_draw_text(x,y,text);
  }
  g_mono_attr = 0x87;
  do {
    mono_poll_ui();
    cell = (signed char *)((x + count) * 2 + 0xb0000 + y * 0xa0);
    old_character = *cell;
    *cell = 0xfe;
    cell[1] = g_mono_attr;
    cursor_shown = 1;
    control = key = 0;
    key = key_read();
    if (key != 0) {
      if (key < 0x20 || key > 0x7e) {
        control = key;
        key = 0;
      }
      if (control == 0xd || control == 0x1b) {
        if (control == 0xd) {
          accepted = 1;
        }
        else {
          accepted = 0;
        }
        done = 1;
      }
      else {
        if (key != 0 && count <= length) {
          *cell = key;
          cell[1] = 7;
          text[count] = key;
          text[count + 1] = 0;
          count++;
        }
        if (control == 8) {
          if (count != 0) {
            *cell = '.';
            cell[1] = 7;
            text[count] = 0;
            count--;
          }
        }
      }
    }
    if (g_mono_mouse->active != (unsigned char)0) {
      window = 0;
      for (node = g_mono_screen->windows; node != 0; node = node->next) {
        window = (MonoWindow *)node->data;
      }
      if (window == 0) {
        done = 1;
        accepted = 0;
      }
      else {
        field = mono_field_at_pointer(window);
        if (field != 0) {
          if (field->button == 1) {
            g_mono_attr = 7;
            mono_field_draw(window,field,0);
            delay(0x32);
            done = 1;
            accepted = 1;
          }
          if (field->button == 2) {
            g_mono_attr = 7;
            mono_field_draw(window,field,0);
            delay(0x32);
            done = 1;
            accepted = 0;
          }
        }
      }
    }
  } while (done == 0);
  if (accepted != 0) {
    strcpy(result,text);
    return 1;
  }
  return 0;
}

void dbgmenu_file_quit_startrek(void)

{
  char local_14 [4];
  
  g_mono_modal_flag = 1;
  mono_confirm("Are you sure you want to exit?",local_14);
  if (!!(local_14[0])) {
    mono_message("Oh go ahead, you haven\'t listened so far!");
    sttng_fatal_error(0,"Bye! - Exit through mono_windows()",config_error_exit_code());
  }
  return;
}

void dbgmenu_file_view_file(void)

{
  char local_68 [80];
  int local_18;
  signed char local_14;
  
  if (g_mono_print_window != 0) {
    local_14 = (signed char)mono_prompt("File name to read","SAVE0001.TXT","SAVE0001.TXT",0xc);
    if (!!(local_14)) {
      local_18 = runtime_b0d1e("SAVE0001.TXT","rt");
      if (local_18 == 0) {
        mono_message("Could not open file!");
      }
      else {
        do {
          if (runtime_b1794(local_68,0x50,local_18) != 0) {
            mono_print("%s",local_68);
          }
        } while ((*(unsigned *)(local_18 + 0xc) & 0x10) == 0);
        runtime_b0f7e(local_18);
      }
    }
  }
  return;
}

/** @brief Debug menu, File / Save to file: writes the front window as text.
 *  @note [asm] DOS VA 0x30256, 466 bytes. */
void dbgmenu_file_save_to_file(void)
{
  int file;
  MonoField *field;
  char *cell;
  int column;
  int row;
  MonoNode *node;
  MonoWindow *window;
  char ok;

  ok = mono_prompt("File name to save to","SAVE0001.TXT","SAVE0001.TXT",0xc);
  if (ok != (char)0) {
    for (node = g_mono_screen->windows; node != 0; node = node->next) {
      window = (MonoWindow *)node->data;
    }
    if (window->active != 0) {
      file = runtime_b0d1e("SAVE0001.TXT","w+t");
      if (file == 0) {
        mono_message("Could not open file!");
        return;
      }
      runtime_b1af5(file,"\xda\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xbf\n");
      runtime_b1af5(file,"\xb3 SAVED WINDOW [%12s]              \xb3\n",window->title);
      runtime_b1af5(file,"\xc0\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xd9\xb1\n");
      runtime_b1af5(file,"  \xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\n\n");
      if (window->kind == 0) {
        for (node = window->fields; node != 0; node = node->next) {
          field = (MonoField *)node->data;
          runtime_b1af5(file,"%s %s\n",field->label,field->value);
        }
      }
      else if (window->kind == 2) {
        for (row = 0; row < 0x19; row++) {
          for (column = 0; column < 0x50; column++) {
            cell = (char *)(g_mono_stdio_buf + (column * 2 + row * 0xa0));
            runtime_b1af5(file,"%c",*(signed char *)cell);
          }
          runtime_b1af5(file,"\n");
        }
      }
      runtime_b0f7e(file);
    }
  }
}

/** @brief Debug menu, Windows / Update changes: stores the front window's values after a question. */
void dbgmenu_windows_update_changes(void)
{
  MonoNode *node;
  MonoWindow *window;
  char answer[4];

  mono_confirm("Make changes permanent?",answer);
  if (answer[0] != (char)0) {
    for (node = g_mono_screen->windows; node != 0; node = node->next) {
      window = (MonoWindow *)node->data;
    }
    if (window->active != 0) {
      mono_window_store_values(window);
    }
  }
}

/** @brief Debug menu, Windows / Refresh data: reads the front window's values again. */
void dbgmenu_windows_refresh_data(void)
{
  MonoNode *node;
  MonoWindow *window;

  for (node = g_mono_screen->windows; node != 0; node = node->next) {
    window = (MonoWindow *)node->data;
  }
  if (window != 0) {
    if (window->active != 0) {
      mono_window_read_values(window);
      mono_window_draw_framed(window,1);
    }
  }
}

/** @brief Debug menu, Tools / Memory find name: lists the memory blocks with a tag.
 *  @note [asm] DOS VA 0x304ee, 57 bytes. */
void dbgmenu_tools_memory_find_name(void)
{
  char name[24];

  if (mono_prompt("Allocation name to find?",0,name,0x17) != 0) {
    util_278a4(name);
  }
}

/** @brief Debug menu, Tools / Memory find min: lists the memory blocks below a size.
 *  @note [asm] DOS VA 0x30527, 66 bytes. */
void dbgmenu_tools_memory_find_min(void)
{
  char size[24];

  if (mono_prompt("Allocation sizes less than...",0,size,0x17) != 0) {
    util_278a4(runtime_b55b8(size));
  }
}

/** @brief Debug menu, Tools / Memory find max: lists the memory blocks above a size.
 *  @note [asm] DOS VA 0x30569, 66 bytes. */
void dbgmenu_tools_memory_find_max(void)
{
  char size[24];

  if (mono_prompt("Allocation sizes greater than...",0,size,0x17) != 0) {
    util_278a4(runtime_b55b8(size));
  }
}

void debug_save_alert_level(void)

{
  char local_1c [8];
  int local_14;
  
  if (mono_prompt("Which level?",0,local_1c,7) != 0) {
    local_14 = runtime_b55b8(local_1c);
    if ((local_14 < 0) || (4 < local_14)) {
      mono_message("Only levels 0-4 are supported");
    }
    else {
      stars_save_level_file(local_14);
    }
  }
  return;
}

extern char * PTR_s_OBJECT_STRUCT_00103b4c;
void debug_load_object(void)

{
  char local_2c [24];
  int *local_14;
  
  if (mono_prompt("Object file?",0,local_2c,0x17) != 0) {
    local_14 = object_load(runtime_b55b8(local_2c));
  }
  mono_window_from_template((MonoTemplate *)&PTR_s_OBJECT_STRUCT_00103b4c,(char *)local_14);
  return;
}

/** @brief Debug menu, Objects / Load World.
 *  @note [asm] DOS VA 0x30666, 69 bytes. */
void debug_load_world(void)
{
  char number[24];

  if (mono_prompt("Which world?",0,number,0x17) != 0) {
    load_world(runtime_b55b8(number),0);
  }
}

void debug_load_screen(void)

{
  char local_28 [24];
  
  if (mono_prompt("Which screen?",0,local_28,0x17) != 0) {
    load_screen(runtime_b55b8(local_28),0);
  }
  return;
}

/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x306f0, 17 bytes. */
void win_306f0(void)

{
  return;
}

/** @brief Finds out whether a monochrome display adapter is present (its cursor register keeps a value).
 *  @note [asm] DOS VA 0x30701, 128 bytes. */
char mono_debug_enabled(void)
{
  int old;

  if (g_mono_enabled == 0) {
    return 0;
  }
  runtime_b6ff1(0x3b4,0xf);
  old = runtime_b6ffb(0x3b5);
  runtime_b6ff1(0x3b5,0x2a);
  if (runtime_b6ffb(0x3b5) == 0x2a) {
    return 1;
  }
  runtime_b6ff1(0x3b5,old);
  return 0;
}

/** @brief Shows the structures of the window system itself, then runs the debug menu.
 *  @note [asm] DOS VA 0x30781, 66 bytes. */
void mono_debug_show(void)
{
  MonoWindow *window;

  window = mono_window_from_template(g_window_template,(char *)g_mono_screen->windows);
  mono_window_from_template(g_field_template,(char *)window);
  mono_menu_modal_loop();
}

/** @brief Debug menu, Objects / Display Object Name.
 *  @note [asm] DOS VA 0x307c3, 131 bytes. */
void dbgmenu_objects_display_object_name(void)
{
  char number[64];
  int id;
  void *object;

  if (g_mono_screen != 0) {
    if (mono_prompt("Which object ?",0,number,0x18) == 0) {
      return;
    }
  }
  else {
    return;
  }
  runtime_b5935(number,"%x",&id);
  object = (void *)object_find(id);
  if (object != 0) {
    mono_print("[OBJECT %lx -- %s ] \n");
  }
  else {
    mono_message("Couldn't find the object");
  }
}

/** @brief Shows a frame rate in the corner of the monochrome screen.
 *  @param ticks clock units that one frame took
 *  @note [asm] DOS VA 0x30846, 237 bytes. */
void mono_show_frame_rate(int ticks)
{
  if (g_mono_enabled == 0) {
    return;
  }
  if (ticks < 0 || ticks > 0x123) {
    return;
  }
  if (ticks != 0) {
    ticks = 0x123 / ticks;
  }
  runtime_b0b03(g_mono_counter_text,"%4d",ticks);
  g_mono_counter_cell = (char *)0xb0000;
  *g_mono_counter_cell = g_mono_counter_text[0];
  g_mono_counter_cell = (char *)0xb0002;
  *g_mono_counter_cell = g_mono_counter_text[1];
  g_mono_counter_cell = (char *)0xb0004;
  *g_mono_counter_cell = g_mono_counter_text[2];
  g_mono_counter_cell = (char *)0xb0006;
  *g_mono_counter_cell = g_mono_counter_text[3];
  g_mono_counter_cell = (char *)0xb0008;
  *g_mono_counter_cell = g_mono_counter_text[4];
  g_mono_counter_cell = (char *)0xb000a;
  *g_mono_counter_cell = g_mono_counter_text[5];
}

extern char * _DAT_0020fc50;
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x30933, 107 bytes. */
/** @brief Writes up to 40 characters at the start of the monochrome screen.
 *  @note [asm] DOS VA 0x30933, 107 bytes. */
void mono_show_status(char *text)
{
  int i;

  i = 0;
  if (g_mono_enabled != 0) {
    while (i < 0x28 && *text != (char)0) {
      g_mono_status_cell = (char *)(i * 2 + 0xb0000);
      *g_mono_status_cell++ = *text;
      *g_mono_status_cell = 7;
      text++;
      i++;
    }
  }
}

void dbgmenu_combat_target_table(void)

{
  char local_1c [8];
  int local_14;
  
  if (g_Combat_211380 == (Combat *)0x0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0x4 == 0) {
    mono_message("ERROR: No selected target.");
  }
  else if (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0x24) != 0) {
    mono_message("ERROR: Target is already dead.");
  }
  else {
    if (mono_prompt("Which result order (1-12)?",0,local_1c,4) != 0) {
      local_14 = runtime_b55b8(local_1c);
      if ((local_14 < 1) || (0xc < local_14)) {
        mono_message("ERROR: Order must be between 1 & 12");
      }
      else {
        ai_770b2(*(undefined4 *)&g_Combat_211380->field_0x4,local_14);
      }
    }
  }
  return;
}

void dbgmenu_combat_target_stun(void)

{
  char local_64 [60];
  char local_28 [4];
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 local_14;
  
  if (g_Combat_211380 == (Combat *)0x0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0x4 == 0) {
    mono_message("ERROR: No selected target.");
  }
  else if (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0x24) != 0) {
    mono_message("ERROR: Target is already dead.");
  }
  else {
    if (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc) == 0) {
      mono_message("ERROR: Target has no object pointer.");
    }
    else if (*(int *)(*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc) + 0x44) == 0) {
      mono_message("ERROR: Seems that Steve Tsai has not updated PHASER.MAP!");
      runtime_b0b03(local_64,"NOTE: Object id %d\n", **(undefined4 **)(*(int *)&g_Combat_211380->field_0x4 + 0xcc));
      mono_message(local_64);
    }
    else {
      local_28[0] = 6;
      local_24 = *(undefined4 *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc);
      local_20 = 0xffffffff;
      local_1c = 0;
      local_18 = 0xffffffff;
      local_14 = 0xffffffff;
      ai_7703a(local_28);
    }
  }
  return;
}

void dbgmenu_combat_target_kill(void)

{
  char local_64 [60];
  char local_28 [4];
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 local_14;
  
  if (g_Combat_211380 == (Combat *)0x0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0x4 == 0) {
    mono_message("ERROR: No selected target.");
  }
  else if (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0x24) != 0) {
    mono_message("ERROR: Target is already dead.");
  }
  else {
    if (*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc) == 0) {
      mono_message("ERROR: Target has no object pointer.");
    }
    else if (*(int *)(*(int *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc) + 0x44) == 0) {
      mono_message("ERROR: Seems that Steve Tsai has not updated PHASER.MAP!");
      runtime_b0b03(local_64,"NOTE: Object id %d\n", **(undefined4 **)(*(int *)&g_Combat_211380->field_0x4 + 0xcc));
      mono_message(local_64);
    }
    else {
      local_28[0] = 6;
      local_24 = *(undefined4 *)(*(int *)&g_Combat_211380->field_0x4 + 0xcc);
      local_20 = 0xffffffff;
      local_1c = 0;
      local_18 = 0xffffffff;
      local_14 = 0xffffffff;
      ai_76fb9(local_28);
    }
  }
  return;
}

void dbgmenu_combat_enterprise_table(void)

{
  char local_1c [8];
  int local_14;
  
  if (g_Combat_211380 == (Combat *)0x0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0xc == 0) {
    mono_message("ERROR: No enterprise.");
  }
  else if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x24) != 0) {
    mono_message("ERROR: Enterprise is already dead.");
  }
  else {
    if (mono_prompt("Which result order (1-12)?",0,local_1c,4) != 0) {
      local_14 = runtime_b55b8(local_1c);
      if ((local_14 < 1) || (0xc < local_14)) {
        mono_message("ERROR: Order must be between 1 & 12");
      }
      else {
        ai_770b2(*(undefined4 *)&g_Combat_211380->field_0xc,runtime_b55b8(local_1c));
      }
    }
  }
  return;
}

void dbgmenu_combat_enterprise_stun(void)

{
  char local_64 [60];
  char local_28 [4];
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 local_14;
  
  if (g_Combat_211380 == (Combat *)0x0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else if (*(int *)&g_Combat_211380->field_0xc == 0) {
    mono_message("ERROR: No selected enterprise.");
  }
  else if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0x24) != 0) {
    mono_message("ERROR: enterprise is already dead.");
  }
  else {
    if (*(int *)(*(int *)&g_Combat_211380->field_0xc + 0xcc) == 0) {
      mono_message("ERROR: enterprise has no object pointer.");
    }
    else if (*(int *)(*(int *)(*(int *)&g_Combat_211380->field_0xc + 0xcc) + 0x44) == 0) {
      mono_message("ERROR: Seems that Steve Tsai has not updated PHASER.MAP!");
      runtime_b0b03(local_64,"NOTE: Object id %d\n", **(undefined4 **)(*(int *)&g_Combat_211380->field_0x4 + 0xcc));
      mono_message(local_64);
    }
    else {
      local_28[0] = 6;
      local_24 = *(undefined4 *)(*(int *)&g_Combat_211380->field_0xc + 0xcc);
      local_20 = 0xffffffff;
      local_1c = 0;
      local_18 = 0xffffffff;
      local_14 = 0xffffffff;
      ai_7703a(local_28);
    }
  }
  return;
}
