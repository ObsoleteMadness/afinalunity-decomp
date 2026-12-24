/** @file win.cpp */

#include "exit_codes.h"
#include "minmax.h"
#include "keys.h"
#include "platform.h"
#include "types.h"
#include "mouse_state.h"
#include <ctype.h>
#include <string.h>
#include <stdio.h>
#if defined(PLATFORM_DOS)
#include <dos.h>
#endif
#include <math.h>
#include "classes.h"
#include "draft_compat.h"
#include "mono_needs.h"
extern MonoTemplate g_text_object_struct[];  /**< DOS 0x103b4c */

/** Flag: the mono-monitor debug menu is active. [asm] (DOS 0x20fc6c) */
extern int g_mono_menu_in;  /**< DOS 0x20fc6c */

/** Non-zero when the monochrome debug monitor output is enabled. [asm] (DOS 0x1896ac) */
extern int g_mono_enabled;  /**< DOS 0x1896ac */



#include "mono.h"
#define PRINT_WINDOW 3, 2, 76, 21        /**< mono_print's window: column, row, width, height */
#define MENU_PLACE 5, 5, 20, 10
#define NUMBER_LENGTH 23                 /**< most characters an answer may have */
#define LEVEL_LENGTH 7
#define FLAG_LENGTH 4
#define FILE_NAME_LENGTH 12
#define MESSAGE_ROWS 6                   /**< rows of a message window besides its text, */
#define PROMPT_ROWS 8                    /**< with a line to type on */
#define BUTTON_GAP 4                     /**< rows from the text to the buttons */
#define PROMPT_BUTTON_GAP 6
#define MOST_HINT_LEVEL 4
#define MONO_NORMAL 7                    /**< attributes: light on dark, */
#define MONO_BLINKING 0x87               /**< and blinking */
#define CHAR_SHADED 0xb1                 /**< characters of code page 437 */
#define CHAR_SOLID 0xdb
#define CHAR_SMALL_SQUARE 0xfe
#define NO_KEY 0x100
#define TITLE_BYTES 18
#define CRTC_CURSOR_LOW 0xf              /**< a register that keeps what is written, if there is a card */
#define CRTC_TEST_VALUE 0x2a
#define RESULT_ORDERS 12
#define FIELD_LABEL_LENGTH 17
#define MENU_LABEL_LENGTH 27
#define MESSAGE_PLACE 20, 5, 40          /**< a message window: column, row, width */
#define LEFT_BUTTON 5                    /**< columns of its buttons */
#define MIDDLE_BUTTON 17
#define RIGHT_BUTTON 28
#define CLOSE_CORNER 72                  /**< a click right of this in the top row leaves the debug windows */
#define LEAST_WINDOW_WIDTH 12
#define MOUSE_UNITS_PER_ROW 19           /**< the mouse's 480 lines on 25 rows of text, */
#define MOUSE_UNITS_PER_COLUMN 8         /**< and its 640 columns on 80 */
#define MONO_ACCEPT 1                  /**< MonoField::button of a button that closes the window with its values */
#define MONO_CANCEL 2
/** Draws a pressed button of a text window as released, after a moment. */
#define RELEASE_FIELD() \
  g_mono_attr = MONO_NORMAL; \
  window->draw_field(field,0); \
  delay(0x32)


/** Adds the next line of a message to the window's fields, centred and broken at a space; message moves on. */
#define ADD_MESSAGE_LINE(message, end) \
  memset(line,0,MESSAGE_WIDTH); \
  if (strlen(message) > MESSAGE_WIDTH) { \
    end = MESSAGE_WIDTH; \
    while (message[end--] != ' ' && end >= 0) { \
    } \
    end++; \
    memcpy(line,message,end); \
    line[end] = 0; \
    message += end; \
  } \
  else { \
    strcpy(line,message); \
    message += strlen(message); \
  } \
  x = 0x14 - strlen(line) / 2; \
  field = mono_field_alloc(x,lines++ + 2,strlen(line),0); \
  strcpy(field->value,line); \
  window->fields = lists_append(window->fields,field);
/** Adds a button to the window: n is the answer that it gives. */
#define ADD_MONO_BUTTON(x, y, label, n) \
  field = mono_field_alloc(x,y,0,label); \
  field->button = n; \
  window->fields = lists_append(window->fields,field);
/** Reports why the combat debug commands have no target; the else branch that follows runs when there is one. */
#define UNLESS_LIVE_TARGET() \
  if (g_combat_state == 0x0) { \
    mono_message("ERROR: Space combat not initialized yet."); \
  } \
  else if (g_combat_state->target == 0) { \
    mono_message("ERROR: No selected target."); \
  } \
  else if (g_combat_state->target->destroyed != 0) { \
    mono_message("ERROR: Target is already dead."); \
  }
char *mono_pool_alloc(unsigned size);
bool load_world(int world, char reload);
MonoWindow *mono_window_at_pointer(void);
/** Frame characters of dialogs and of other windows. [data] DOS 0x103374, 0x103388. */
extern MonoFrameChars g_double_frame;  /**< DOS 0x103374 */
extern MonoFrameChars g_single_frame;  /**< DOS 0x103388 */
/** The menus of the menu bar. [asm] DOS 0x20fc64. */
extern ListNode *g_mono_menus;  /**< DOS 0x20fc64 */
/** The debug monitor's mouse. [asm] DOS 0x10336c. */
extern char g_mono_load_name[16], g_mono_save_name[16];  /**< DOS 0x10334c, 0x10335c: the text file of the debug windows */
extern MouseState *g_mono_mouse;  /**< DOS 0x10336c */
/** Where the next minimized window goes. [asm] DOS 0x20fca0, 0x20fca4. */
extern int g_mono_icon_x;  /**< DOS 0x20fca0 */
extern int g_mono_icon_y;  /**< DOS 0x20fca4 */
/** Attribute of the text that is drawn: 7 normal, 0x70 inverse, 0x87 blinking. [asm] DOS 0x103370. */
extern char g_mono_attr;  /**< DOS 0x103370 */
/** Size in ints of each field type. [asm] DOS 0x10339c. */
extern int g_type_sizes[];  /**< DOS 0x10339c */
/** Line buffers of mono_field_draw and mono_fields_draw. [asm] DOS 0x20fb90, 0x20fbe0. */
extern char g_field_text[80];  /**< DOS 0x20fb90 */
extern char g_line_text[80];  /**< DOS 0x20fbe0 */
/** Text cell under the mouse. [asm] DOS 0x20fc30, 0x20fc34. */
extern int g_mono_mouse_column;  /**< DOS 0x20fc30 */
extern int g_mono_mouse_row;  /**< DOS 0x20fc34 */
/** Address of that cell's attribute now and before. [asm] DOS 0x20fc38, 0x20fc3c. */
extern signed char *g_mono_mouse_cell;  /**< DOS 0x20fc38 */
extern signed char *g_mono_last_cell;  /**< DOS 0x20fc3c */
/** The attribute that shows the mouse, and the one it replaced. [asm] DOS 0x20fc40, 0x20fc41. */
extern signed char g_mono_shown_attr;  /**< DOS 0x20fc40 */
extern signed char g_mono_cell_attr;  /**< DOS 0x20fc41 */
/** Text of the frame counter, and the cell it is written to. [asm] DOS 0x20fc44, 0x20fc4c. */
extern char g_mono_counter_text[];  /**< DOS 0x20fc44 */
extern char *g_mono_counter_cell;  /**< DOS 0x20fc4c */
/** Write position of mono_show_status. [asm] DOS 0x20fc50. */
extern char *g_mono_status_cell;  /**< DOS 0x20fc50 */
/** Tables that describe a window and a field. [asm] DOS 0x1034bc, 0x103504. */
extern MonoTemplate g_window_template[];  /**< DOS 0x1034bc */
extern MonoTemplate g_field_template[];  /**< DOS 0x103504 */

extern "C" int crt_sprintf(char *text, const char *format, ...);
/** Size of a block of the debug windows' own memory pool. */
#define MONO_POOL_BYTES 0x400
/** Characters in a line of a message box. */
#define MESSAGE_WIDTH 30

extern "C" FILE *crt_fopen(const char *path, const char *mode);
extern "C" int crt_fclose(FILE *file);
extern "C" char *crt_fgets(char *line, int size, FILE *file);
extern "C" int crt_atoi(const char *text);
extern "C" int getch(void); /**< DOS 0xb6fd1 (clib3s.lib): DOS int 21h/AH=08h read char without echo */
void mono_debug_shutdown(void);
void mono_draw_background(void);
void mono_window_cycle(void);
void mono_menu_free(MonoMenu *menu);
void dbgmenu_file_quit_startrek(void);
void dbgmenu_file_view_file(void);
void dbgmenu_windows_update_changes(void);
void debug_save_alert_level(void);
void debug_load_object(void);
void debug_load_screen(void);
void win_nop(void);
void dbgmenu_combat_target_table(void);
void dbgmenu_combat_target_stun(void);
void dbgmenu_combat_target_kill(void);
void dbgmenu_combat_enterprise_table(void);
void dbgmenu_combat_enterprise_stun(void);

extern "C" int crt_fprintf(FILE *file, const char *format, ...);
extern "C" int crt_sscanf(const char *text, const char *format, ...);
extern "C" double crt_atof(const char *text);
extern "C" int crt_outp(int port, int value);
extern "C" int crt_inp(int port);
void mono_debug_init(void);
void mono_redraw_all(void);
byte mono_menu_modal_loop(void);
void dbgmenu_windows_refresh_data(void);

void mono_pool_free(MonoPool *pool);
MonoWindow *mono_window_alloc(int left,int top,int width,int height,char *title);
MonoWindow *mono_window_from_template(MonoTemplate *entries,char *data);
void mono_confirm(char *message,char *answer);
void mono_message(char *message);
int mono_prompt(char *message,char *initial,char *result,int length);
MonoField *mono_field_alloc(int x,int y,int width,char *label);
MonoMenu *mono_menu_add(char *label,void *action,MonoMenu *parent);
void mono_menubar_draw(void);
void mono_dropdown(MonoMenu *menu,int x);
void mono_menu_draw(MonoMenu *menu,int x,int *width,int *height);
void mono_draw_text(int x,int y,char *text);
void mono_draw_char(int x,int y,int character);
void mono_draw_line(int x,int y,signed char character,int count);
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
void mono_field_free(void *field);
void mono_menu_remove(MonoMenu *menu,MonoMenu *parent);
void mono_menubar_click(int column);
MonoWindow *mono_create_window(int x, int y, int width, int height, char *title);

extern intptr g_mono_frame_grab_item;

/** @brief Sets up the debug screen when a monochrome adapter is present: a memory pool, the window of mono_print and the menus.
 *  @note [asm] DOS VA 0x2b9e4, 1333 bytes. */
void mono_debug_init(void)
{
  MonoPool *pool;
  MonoMenu *menu;

  if (mono_debug_enabled() != (char)0) {
    g_mono_screen = (MonoScreen *)mem_alloc(sizeof(MonoScreen),"winSCREEN","..\\lib\\win.cpp",0x214);
    g_mono_screen->windows = 0;
    g_mono_screen->pools = 0;
    pool = (MonoPool *)mem_alloc(sizeof(MonoPool),"winDATA","..\\lib\\win.cpp",0x219);
    pool->start = (char *)mem_alloc(MONO_POOL_BYTES,"winPOOL","..\\lib\\win.cpp",0x21b);
    memset(pool->start,0,MONO_POOL_BYTES);
    pool->left = MONO_POOL_BYTES;
    pool->next = pool->start;
    g_mono_screen->pools = lists_push_front(g_mono_screen->pools,pool);
    g_mono_print_window = mono_create_window(PRINT_WINDOW,"MonoPrint()");
    g_mono_print_window->kind = MONO_TEXT;
    g_mono_print_window->percent_y = 0x5a;
    g_mono_print_window->percent_x = 0;
    g_mono_stdio_buf = (char *)mem_alloc(MONO_PAGE_BYTES,"Stdio","..\\lib\\win.cpp",0x22b);
    menu = mono_menu_add("File",0,0);
    mono_menu_add("Save to file",(void *)dbgmenu_file_save_to_file,menu);
    mono_menu_add("View file",(void *)dbgmenu_file_view_file,menu);
    mono_menu_add("-",0,menu);
    mono_menu_add("Quit Startrek",(void *)dbgmenu_file_quit_startrek,menu);
    menu = mono_menu_add("Windows",0,0);
    mono_menu_add("Update changes",(void *)dbgmenu_windows_update_changes,menu);
    mono_menu_add("Refresh data",(void *)dbgmenu_windows_refresh_data,menu);
    menu = mono_menu_add("Tools",0,0);
    g_mono_frame_grab_item = (intptr)(mono_menu_add("Start frame grabs",(void *)dbgmenu_tools_start_frame_grabs,menu));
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
  ListNode *node;

  if (g_mono_screen != 0) {
    for (node = g_mono_screen->pools; node != 0; node = node->next) {
      mono_pool_free((MonoPool *)node->data);
    }
    lists_free(g_mono_screen->pools,0);
    g_mono_screen->pools = 0;
    for (node = g_mono_screen->windows; node != 0; node = node->next) {
      ((MonoWindow *)node->data)->release();
    }
    lists_free(g_mono_screen->windows,0);
    for (node = g_mono_menus; node != 0; node = node->next) {
      mono_menu_remove((MonoMenu *)node->data,0);
    }
    g_mono_screen->windows = 0;
    g_mono_print_window = 0;
    g_mono_stdio_buf = 0;
    mem_free(g_mono_screen,"..\\lib\\win.cpp",0x290);
    memset(MONO_PAGE,0,MONO_PAGE_BYTES);
  }
}

/** @brief Frees one memory pool of the window system.
 *  @note [asm] DOS VA 0x2c033, 94 bytes. */
void mono_pool_free(MonoPool *pool)
{
  mem_free(pool->start,"..\\lib\\win.cpp",0x298);
  pool->start = 0;
  pool->left = 0;
  pool->next = 0;
  mem_free(pool,"..\\lib\\win.cpp",0x29e);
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
    added = (MonoPool *)mem_alloc(sizeof(MonoPool),"winDATA","..\\lib\\win.cpp",0x2ad);
    added->start = (char *)mem_alloc(MONO_POOL_BYTES,"winPOOL","..\\lib\\win.cpp",0x2af);
    added->left = 0x400;
    added->next = added->start;
    g_mono_screen->pools = lists_push_front(g_mono_screen->pools,added);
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
  ListNode *node;
  MonoWindow *window;

  window = 0;
  if (g_mono_screen != 0) {
    mono_draw_background();
    g_mono_icon_x = 1;
    g_mono_icon_y = 0x18;
    for (node = g_mono_screen->windows; node != 0; node = node->next) {
      window = (MonoWindow *)node->data;
      if (window->kind == MONO_DIALOG) {
        window->draw_dialog(0);
      }
      else {
        window->draw_framed(0);
      }
      window->active = 0;
    }
    if (window != 0) {
      if (window->minimized == (char)0) {
        window->active = 1;
        if (window->kind == MONO_DIALOG) {
          window->draw_dialog(1);
        }
        else {
          window->draw_framed(1);
        }
      }
    }
    mono_menubar_draw();
  }
}

/** A cell of the monochrome text page at 0xb0000: `offset` is its number times two. */
#define MONO_CHARACTER(offset) (*(byte *)((offset) + MONO_PAGE))
#define MONO_ATTRIBUTE(offset) (*(byte *)((offset) + MONO_PAGE + 1))

/** @brief Fills the debug screen with its background pattern and draws the menu bar's row.
 *  @note Characters 0xb1 (shaded) and 0xdb (solid) of code page 437. */
void mono_draw_background(void)

{
  int offset;
  
  for (offset = 0; offset < MONO_PAGE_BYTES; offset = offset + 2) {
    MONO_ATTRIBUTE(offset) = MONO_NORMAL;
    MONO_CHARACTER(offset) = CHAR_SHADED;
  }
  for (offset = 0; offset < MONO_ROW_BYTES; offset = offset + 2) {
    MONO_ATTRIBUTE(offset) = MONO_NORMAL;
    MONO_CHARACTER(offset) = CHAR_SOLID;
  }
  g_mono_attr = MONO_INVERSE;
  mono_draw_text(0x47,0,"[RETURN]");
  return;
}

/** Click positions and active windows while the monochrome menu owns input. */
struct MonoMenuFrame {
  int collapse_or_scroll_end;
  ListNode *node;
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


/** Routes monochrome mouse and keyboard input until the menu is dismissed.
 *  @note DOS VA 0x2c2ce, 1529 bytes.
 */
byte mono_menu_modal_loop(void)
{
  MonoMenuFrame frame;

  frame.window = 0;
  frame.clicked_window = 0;
  frame.field = 0;
  frame.exit_code = 0;
  if (!g_mono_screen) {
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
  mono_mouse_reset(g_mono_mouse);
  mouse_wait_release(g_mono_mouse);
  mouse_hide();
  do {
    mono_poll_ui();
    frame.column = g_mono_mouse->x / MOUSE_UNITS_PER_COLUMN;
    frame.row = g_mono_mouse->y / MOUSE_UNITS_PER_ROW;
    frame.hit = frame.row | (frame.column << 16);
    if (g_mono_mouse->active) {
      frame.clicked_window = mono_window_at_pointer();
      if (frame.clicked_window != 0) {
        if (frame.window != frame.clicked_window) {
          frame.clicked_window->to_front();
          frame.window = frame.clicked_window;
          if (frame.window->minimized) {
            frame.window->restore();
          }
          do {
            mono_poll_ui();
          } while (g_mono_mouse->buttons != 0);
        }
        else if (frame.window->minimized) {
          frame.collapse_or_scroll_end = (frame.window->icon_x << 16) | frame.window->icon_y;
          frame.expand_control = ((frame.window->icon_x + frame.window->icon_width) << 16) | frame.window->icon_y;
          if (frame.hit >= frame.collapse_or_scroll_end && frame.hit <= frame.expand_control) {
            frame.window->restore();
            do {
              mono_poll_ui();
            } while (g_mono_mouse->buttons != 0);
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
              frame.window->kind != MONO_DIALOG) {
            if (frame.window->top + 3 < frame.row && frame.row < frame.window->top + frame.window->height - 2) {
              frame.window->drag_scroll_bar(2);
            }
          }
          if (frame.window->top + frame.window->height == frame.row &&
              frame.window->active != 0 &&
              frame.window->kind != MONO_DIALOG) {
            if (frame.window->left + 3 < frame.column && frame.column < frame.window->left + frame.window->width - 3) {
              frame.window->drag_scroll_bar(1);
            }
          }
          if (frame.hit == frame.scroll_up) {
            --frame.window->percent_y;
            if (frame.window->percent_y < 0) {
              frame.window->percent_y = 0;
            }
            frame.window->update_scroll();
            frame.window->draw();
          }
          if (frame.hit == frame.scroll_down) {
            ++frame.window->percent_y;
            if (frame.window->percent_y > 100) {
              frame.window->percent_y = 100;
            }
            frame.window->update_scroll();
            frame.window->draw();
          }
          if (frame.hit == frame.scroll_left) {
            --frame.window->percent_x;
            if (frame.window->percent_x < 0) {
              frame.window->percent_x = 0;
            }
            frame.window->update_scroll();
            frame.window->draw();
          }
          if (frame.hit == frame.scroll_right) {
            ++frame.window->percent_x;
            if (frame.window->percent_x > 100) {
              frame.window->percent_x = 100;
            }
            frame.window->update_scroll();
            frame.window->draw();
          }
          if (frame.hit == frame.close_button && frame.window->kind == MONO_FIELDS) {
            frame.window->close_window();
          }
          if (frame.hit == frame.collapse_or_scroll_end) {
            frame.window->restore();
          }
          if (frame.hit == frame.expand_control) {
            frame.window->minimize();
          }
          if (frame.hit == frame.resize_handle || frame.resize_handle + 0x10000 == frame.hit) {
            frame.window->resize();
          }
          if (frame.hit > frame.close_button && frame.hit < frame.collapse_or_scroll_end &&
              frame.row == frame.window->top) {
            frame.window->drag();
          }
          frame.field = frame.window->field_at_pointer();
          if (frame.field != 0) {
            if (g_mono_mouse->double_click) {
              frame.window->highlight_field(frame.field);
              frame.window->edit_field(frame.field);
            }
            else {
              frame.window->highlight_field(frame.field);
            }
          }
        }
      }
      else {
        if (frame.row == 0) {
          mono_menubar_click(frame.column);
        }
        if (frame.column > CLOSE_CORNER && frame.row == 0) {
          frame.exit_code = 1;
        }
      }
    }
    frame.key = key_read();
    if (frame.key != 0 && frame.exit_code == 0) {
      if (g_mono_print_window != 0) {
        if (g_mono_print_window->active != 0) {
          frame.key = NO_KEY;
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
  return frame.exit_code;
}
/** @brief Creates a window on the monochrome debug screen and redraws it.
 *  @note [asm] DOS VA 0x2c8c7, 110 bytes. */
MonoWindow *mono_create_window(int x, int y, int width, int height, char *title)
{
  MonoWindow *window;

  if (g_mono_screen == 0)
    return 0;

  window = mono_window_alloc(x, y, width, height, title);
  g_mono_screen->windows = lists_append(g_mono_screen->windows, window);
  mono_redraw_all();
  return window;
}

/** @brief Allocates a window; its position and size are limited to the 80 x 25 text screen.
 *  @note [asm] DOS VA 0x2c935, 404 bytes. */
MonoWindow *mono_window_alloc(int left,int top,int width,int height,char *title)
{
  MonoWindow *window;

  window = (MonoWindow *)mem_alloc(sizeof(MonoWindow),"winWINDOW","..\\lib\\win.cpp",0x413);
  if (window == 0) {
    return 0;
  }
  if (left > MONO_LAST_COLUMN) {
    left = MONO_LAST_COLUMN;
  }
  if (left < 0) {
    left = 0;
  }
  if (top > MONO_LAST_ROW) {
    top = MONO_LAST_ROW;
  }
  if (top < 0) {
    top = 0;
  }
  if (MONO_LAST_COLUMN - left < width) {
    width = MONO_LAST_COLUMN - left;
  }
  if (MONO_LAST_ROW - top < height) {
    height = MONO_LAST_ROW - top;
  }
  if (width < LEAST_WINDOW_WIDTH) {
    width = LEAST_WINDOW_WIDTH;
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
  window->kind = MONO_FIELDS;
  window->fields = 0;
  if (title == 0) {
    memset(window->title,0,TITLE_BYTES);   /* 18 of its 21 bytes [asm] */
  }
  else {
    strcpy(window->title,title);
  }
  return window;
}

/** @brief Closes a window, after asking whether to keep changed values.
 *  @note [asm] DOS VA 0x2cac9, 141 bytes. */
void MonoWindow::close_window()
{
  char answer[4];

  answer[0] = 0;
  if (this->changed != (char)0) {
    mono_confirm("Save changes before exiting?",answer);
    if (answer[0] != (char)0) {
      this->store_values();
    }
  }
  this->release();
  if (this == g_mono_print_window) {
    g_mono_print_window = 0;
    mem_free(g_mono_stdio_buf,"..\\lib\\win.cpp",0x460);
    g_mono_stdio_buf = 0;
  }
  mono_redraw_all();
}

/** @brief Frees a window and its fields and takes it off the screen.
 *  @note [asm] DOS VA 0x2cb56, 137 bytes. */
void MonoWindow::release()
{
  ListNode *node;

  for (node = this->fields; node != 0; node = node->next) {
    mono_field_free(node->data);
  }
  lists_free(this->fields,0);
  this->fields = 0;
  g_mono_screen->windows = lists_remove(g_mono_screen->windows,this);
  mem_free(this,"..\\lib\\win.cpp",0x476);
}

/** @brief Draws a debug window: brings an inactive one to the front, otherwise redraws it as a dialog or a framed text window.
 *  @relates MonoWindow
 *  @note DOS VA 0x2cbdf, 84 bytes. */
void MonoWindow::draw()

{
  if (this->active == 0) {
    this->to_front();
  }
  else if (this->kind == MONO_DIALOG) {
    this->draw_dialog(1);
  }
  else {
    this->draw_framed(1);
  }
  return;
}

/** @brief Brings a window to the front.
 *  @note [asm] DOS VA 0x2cc33, 87 bytes. */
void MonoWindow::to_front()
{
  if (g_mono_screen->windows != 0) {
    g_mono_screen->windows = lists_remove(g_mono_screen->windows,this);
    g_mono_screen->windows = lists_append(g_mono_screen->windows,this);
    mono_redraw_all();
  }
}

/** @brief Brings the window at the back to the front.
 *  @note [asm] DOS VA 0x2cc8a, 91 bytes. */
void mono_window_cycle(void)
{
  MonoWindow *window;

  window = (MonoWindow *)g_mono_screen->windows->data;
  g_mono_screen->windows = lists_remove(g_mono_screen->windows,window);
  g_mono_screen->windows = lists_append(g_mono_screen->windows,window);
  mono_redraw_all();
}

/** @brief Minimizes a debug window, sends it to the back and redraws the screen.
 *  @relates MonoWindow
 *  @note DOS VA 0x2cce5, 41 bytes. */
void MonoWindow::minimize()

{
  this->minimized = 1;
  this->to_back();
  mono_redraw_all();
  return;
}

/** @brief Restores a minimized debug window; one that is not minimized grows to the full screen.
 *  @relates MonoWindow
 *  @note DOS VA 0x2cd0e, 79 bytes. */
void MonoWindow::restore()

{
  if (!!this->minimized) {
    this->minimized = 0;
  }
  else {
    this->left = 0;
    this->top = 1;
    this->width = MONO_LAST_COLUMN;
    this->height = MONO_ROWS - 2;
  }
  mono_redraw_all();
  return;
}

/** @brief Draws a window: its frame, title and contents, or its icon when it is minimized.
 *  @param active nonzero for the front window (bright frame)
 *  @note [asm] DOS VA 0x2cd5d, 1061 bytes. */
void MonoWindow::draw_framed(int active)
{
  MonoRect rect;
  char icon[20];
  int half;
  int i;

  if (g_mono_screen == 0) {
    return;
  }
  if (this->minimized != (char)0) {
    icon[0] = '[';
    memcpy(&icon[1],this->title,MONO_ICON_CHARS);
    icon[MONO_ICON_CHARS + 1] = 0;
    strcat(icon,"]");
    g_mono_attr = MONO_INVERSE;
    mono_draw_text(g_mono_icon_x,g_mono_icon_y,icon);
    this->icon_x = g_mono_icon_x;
    this->icon_y = g_mono_icon_y;
    this->icon_width = strlen(icon);
    g_mono_icon_x += strlen(icon) + 2;
    if (g_mono_icon_x > 0x3c) {
      --g_mono_icon_y;
      g_mono_icon_x = 1;
    }
    return;
  }
  this->visible_rect(&rect);
  if (active != 0) {
    g_mono_attr = MONO_INVERSE;
  }
  else {
    g_mono_attr = MONO_NORMAL;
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
  if (this->kind == MONO_FIELDS) {
    mono_draw_char(rect.left + 1,rect.top,g_single_frame.tee_left);
    mono_draw_char(rect.left + 2,rect.top,g_single_frame.close_box);
    mono_draw_char(rect.left + 3,rect.top,g_single_frame.tee_right);
  }
  mono_draw_char(rect.left + rect.width - 4,rect.top,g_single_frame.tee_left);
  mono_draw_char(rect.left + rect.width - 2,rect.top,g_single_frame.zoom_box);
  mono_draw_char(rect.left + rect.width - 3,rect.top,g_single_frame.icon_box);
  mono_draw_char(rect.left + rect.width - 1,rect.top,g_single_frame.tee_right);
  mono_draw_char(rect.left + rect.width - 1,rect.top + rect.height,g_single_frame.size_box);
  half = strlen(this->title) / 2;
  if (half + 0xc < rect.width && half != 0) {
    i = rect.width / 2 - 1;
    mono_draw_char(rect.left - half + i,rect.top,g_single_frame.tee_left);
    if ((strlen(this->title) & 1) != 0) {
      mono_draw_char(rect.left + half + i + 2,rect.top,g_single_frame.tee_right);
    }
    else {
      mono_draw_char(rect.left + half + i + 1,rect.top,g_single_frame.tee_right);
    }
    mono_draw_text(rect.left - half + 1 + i,rect.top,this->title);
  }
  if (this->kind == MONO_FIELDS) {
    this->draw_fields(active);
  }
  else if (this->kind == MONO_TEXT) {
    this->draw_text_window(active);
  }
}

/** @brief The front-most window under the mouse (a minimized one by its title), or 0.
 *  @note [asm] DOS VA 0x2d182. */
MonoWindow *mono_window_at_pointer(void)
{
  ListNode *node;
  MonoWindow *window;
  MonoWindow *found;
  int column;
  int row;

  window = 0;
  found = 0;
  column = g_mono_mouse->x / MOUSE_UNITS_PER_COLUMN;
  row = g_mono_mouse->y / MOUSE_UNITS_PER_ROW;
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
void MonoWindow::visible_rect(MonoRect *rect)
{
  if (this->left < 0) {
    rect->left = 0;
  }
  else {
    rect->left = this->left;
  }
  if (this->top < 0) {
    rect->top = 0;
  }
  else {
    rect->top = this->top;
  }
  if (this->width + this->left > MONO_COLUMNS) {
    rect->width = MONO_COLUMNS - this->left;
  }
  else {
    rect->width = this->width;
  }
  if (this->height + this->top > MONO_ROWS) {
    rect->height = MONO_ROWS - this->top;
  }
  else {
    rect->height = this->height;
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
  window = mono_window_alloc(MENU_PLACE,entries->label);
  if (window == 0) {
    return 0;
  }
  count = entries->type;
  for (i = 1; i < count; i++) {
    if (entries[i].type == MONO_FLAGS) {
      field = mono_field_alloc(x,y++,0x41,entries[i].label);
    }
    else {
      field = mono_field_alloc(x,y++,g_type_sizes[entries[i].type] * entries[i].count * 4,entries[i].label);
    }
    window->fields = lists_append(window->fields,field);
    if (entries[i].type == 0 && entries[i].count > 1) {
      field->bind_value(MONO_STRING,(char *)(offset + (intptr)data));
    }
    else if (entries[i].type == MONO_STRING) {
      field->bind_value(entries[i].type,*(char **)(offset + (intptr)data));
    }
    else if (entries[i].type == MONO_FLAGS && entries[i].flags != 0) {
      field->bind_value(entries[i].type,(char *)(offset + (intptr)data));
      field->flags = entries[i].flags;
    }
    else {
      field->bind_value(entries[i].type,(char *)(offset + (intptr)data));
    }
    strcpy(field->format,entries[i].format);
    field->read_only = entries[i].read_only;
    offset += g_type_sizes[entries[i].type] * entries[i].count;
  }
  window->read_values();
  g_mono_screen->windows = lists_append(g_mono_screen->windows,window);
  mono_redraw_all();
  return window;
}

/** @brief Puts a window behind all others.
 *  @note [asm] DOS VA 0x2d5c5, 87 bytes. */
void MonoWindow::to_back()
{
  if (g_mono_screen->windows != 0) {
    g_mono_screen->windows = lists_remove(g_mono_screen->windows,this);
    g_mono_screen->windows = lists_push_front(g_mono_screen->windows,this);
    mono_redraw_all();
  }
}

/** @brief Converts the text of a window's fields and stores the values in the variables they show.
 *  @note [asm] DOS VA 0x2d61c, 308 bytes. */
void MonoWindow::store_values()
{
  MonoField *field;
  ListNode *node;

  if (g_mono_screen == 0)
    return;
  for (node = this->fields; node != 0; node = node->next) {
    field = (MonoField *)node->data;
    if (field->data == 0)
      continue;
    switch (field->type) {
    case MONO_POINTER:
#if defined(PLATFORM_DOS)
      crt_sscanf(field->value, "%x", field->data);
#else
      crt_sscanf(field->value, "%p", field->data);
#endif
      break;
    case MONO_INT:
    case MONO_INT_B:
#if defined(PLATFORM_DOS)               /* the original reads hexadecimal fields as decimal: an object loses its id */
      *(int *)field->data = crt_atoi(field->value);
#else
      crt_sscanf(field->value, strchr(field->format, 'd') != 0 ? "%d" : "%x", field->data);
#endif
      break;
    case MONO_CHAR:
      *field->data = crt_atoi(field->value);
      break;
    case MONO_FLOAT:
      *(float *)field->data = crt_atof(field->value);
      break;
    case MONO_STRING:
      strcpy(field->data, field->value);
      break;
    }
  }
}

/** @brief Reads the data of every field of a window again and formats it as text.
 *  @note [asm] DOS VA 0x2d752, 601 bytes. */
void MonoWindow::read_values()
{
  MonoField *field;
  MonoFlag *flags;
  ListNode *node;
  int i;

  if (this->fields == 0) {
    return;
  }
  if (g_mono_screen == 0) {
    return;
  }
  for (node = this->fields; node != 0; node = node->next) {
    field = (MonoField *)node->data;
    if (field->data == 0) {
      return;
    }
    switch ((unsigned)field->type) {
      case MONO_BOOL:
        if (*field->data != (signed char)0) {
          strcpy(field->value,"TRUE");
        }
        else {
          strcpy(field->value,"FALSE");
        }
        break;
      case MONO_POINTER:
        if (field->data != 0) {
          crt_sprintf(field->value,field->format,*(char **)field->data);
        }
        else {
          strcpy(field->value,"NULL");
        }
        break;
      case MONO_STRING:
        if (field->data != 0) {
          crt_sprintf(field->value,"%s",field->data);
        }
        break;
      case MONO_FLAGS:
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
      case MONO_SHORT:
        crt_sprintf(field->value,field->format,*(short *)field->data);
        break;
      case MONO_INT:
      case MONO_INT_B:
#if defined(PLATFORM_DOS)                  /* the original hands a float over as an int */
      case MONO_FLOAT:
#endif
      case MONO_INT_C:
      case MONO_INT_D:
        crt_sprintf(field->value,field->format,*(int *)field->data);
        break;
#if !defined(PLATFORM_DOS)
      case MONO_FLOAT:
        crt_sprintf(field->value,field->format,*(float *)field->data);
        break;
#endif
      case MONO_DOUBLE:
        crt_sprintf(field->value,field->format,*(double *)field->data);
        break;
      case MONO_CHAR:
        crt_sprintf(field->value,field->format,*field->data);
        break;
      default:
        break;
    }
  }
}

/** @brief Changes a window's size while the mouse button is down on its lower right corner.
 *  @note [asm] DOS VA 0x2d9ab, 256 bytes. */
void MonoWindow::resize()
{
  int column;
  int row;
  int old_width;
  int old_height;

  old_width = 0;
  old_height = 0;
  mono_poll_ui();
  while (g_mono_mouse->buttons != 0) {
    column = g_mono_mouse->x / MOUSE_UNITS_PER_COLUMN;
    if (column > MONO_COLUMNS) {
      column = MONO_COLUMNS;
    }
    row = g_mono_mouse->y / MOUSE_UNITS_PER_ROW;
    if (row > MONO_LAST_ROW) {
      row = MONO_LAST_ROW;
    }
    this->width = column - this->left;
    this->height = row - this->top;
    if (this->width < 8) {
      this->width = 8;
    }
    if (this->height < 2) {
      this->height = 2;
    }
    if (this->width != old_width || this->height != old_height) {
      mono_redraw_all();
    }
    old_width = this->width;
    old_height = this->height;
    mono_poll_ui();
  }
}

/** @brief Moves a window while the mouse button is down on its title.
 *  @note [asm] DOS VA 0x2daab, 321 bytes. */
void MonoWindow::drag()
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
  grip = g_mono_mouse->x / 8 - this->left;
  while (g_mono_mouse->buttons != 0) {
    column = g_mono_mouse->x / MOUSE_UNITS_PER_COLUMN;
    row = g_mono_mouse->y / MOUSE_UNITS_PER_ROW;
    this->left = column - grip;
    this->top = row;
    if (this->left < 0) {
      this->left = 0;
    }
    if (this->top < 1) {
      this->top = 1;
    }
    if (this->left + this->width > MONO_LAST_COLUMN) {
      this->left = 0x4f - this->width;
    }
    if (this->top + this->height > MONO_LAST_ROW) {
      this->top = 0x18 - this->height;
    }
    if (this->left != old_left || this->top != old_top) {
      mono_redraw_all();
    }
    old_left = this->left;
    old_top = this->top;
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
  window = mono_window_alloc(MESSAGE_PLACE,strlen(message) / MESSAGE_WIDTH + MESSAGE_ROWS,"xxx");
  window->kind = MONO_DIALOG;
  lines = 0;
  do {
    ADD_MESSAGE_LINE(message, length);
  } while (strlen(message) >= 1);
  ADD_MONO_BUTTON(LEFT_BUTTON,lines + BUTTON_GAP,"[ OK ]",1);
  ADD_MONO_BUTTON(RIGHT_BUTTON,lines + BUTTON_GAP,"[CANCEL]",2);
  g_mono_screen->windows = lists_append(g_mono_screen->windows,window);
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
  window->close_window();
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
  window = mono_window_alloc(MESSAGE_PLACE,strlen(message) / MESSAGE_WIDTH + MESSAGE_ROWS,"xxx");
  window->kind = MONO_DIALOG;
  lines = 0;
  do {
    ADD_MESSAGE_LINE(message, length);
  } while (strlen(message) >= 1);
  ADD_MONO_BUTTON(MIDDLE_BUTTON,lines + BUTTON_GAP,"[ OK ]",1);
  g_mono_screen->windows = lists_append(g_mono_screen->windows,window);
  mono_redraw_all();
  do {
    mono_poll_ui();
  } while (g_mono_mouse->buttons != 0);
  mono_dialog_wait();
  window->close_window();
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
  window = mono_window_alloc(MESSAGE_PLACE,strlen(message) / MESSAGE_WIDTH + PROMPT_ROWS,"xxx");
  window->kind = MONO_DIALOG;
  lines = 0;
  do {
    ADD_MESSAGE_LINE(message, end);
  } while (strlen(message) >= 1);
  ADD_MONO_BUTTON(LEFT_BUTTON,lines + PROMPT_BUTTON_GAP,"[ OK ]",1);
  ADD_MONO_BUTTON(RIGHT_BUTTON,lines + PROMPT_BUTTON_GAP,"[CANCEL]",2);
  g_mono_screen->windows = lists_append(g_mono_screen->windows,window);
  mono_redraw_all();
  g_mono_attr = MONO_NORMAL;
  x = 0x14 - length / 2;
  do {
    mono_poll_ui();
  } while (g_mono_mouse->buttons != 0);
  entered = mono_text_entry(window->left + x,window->top + lines + 4,initial,result,length);
  window->close_window();
  return entered;
}

/** @brief Draws a dialog window: a double frame and its fields.
 *  @note [asm] DOS VA 0x2e292, 361 bytes. */
void MonoWindow::draw_dialog(int active)
{
  int i;
  MonoRect rect;

  this->visible_rect(&rect);
  if (active != 0) {
    g_mono_attr = MONO_INVERSE;
  }
  else {
    g_mono_attr = MONO_NORMAL;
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
  this->draw_fields(active);
}

/** @brief Allocates a field with room for its value.
 *  @param width characters of the value (at least 10 are reserved)
 *  @param label text in front of the value, at most 17 characters; may be 0
 *  @note [asm] DOS VA 0x2e3fb, 352 bytes. */
MonoField *mono_field_alloc(int x,int y,int width,char *label)
{
  MonoField *field;

  field = (MonoField *)mem_alloc(sizeof(MonoField),"FIELD","..\\lib\\win.cpp",0x7c5);
  if (field == 0) {
    return 0;
  }
  field->x = x;
  field->y = y;
  field->width = width;
  field->button = 0;
  field->value = mono_pool_alloc(field->width > 0xa ? field->width + 1 : 0xa);
  field->value_size = field->width > 0xa ? field->width + 1 : 0xa;
  memset(field->value,0,field->width + 1);
  if (label != 0) {
    if (strlen(label) > FIELD_LABEL_LENGTH) {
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
  mem_free(field,"..\\lib\\win.cpp",0x7f5);
}

/** @brief Draws one field of a window, cut off at the window's edges.
 *  @param active nonzero: also draw the scroll bars (not for dialogs)
 *  @note [asm] DOS VA 0x2e583, 588 bytes. */
void MonoWindow::draw_field(MonoField *field,int active)
{
  int x;
  int y;
  int value_x;
  int value_y;
  int length;

  memset(g_field_text,0,sizeof(g_field_text) - 1);
  if (active != 0 && this->kind != MONO_DIALOG) {
    this->draw_scroll_bars();
  }
  if (field->x - this->scroll_x < this->width) {
    if (field->y - this->scroll_y < this->height) {
      x = this->left + field->x - this->scroll_x;
      y = this->top + field->y - this->scroll_y;
      if (y < this->top) {
        return;
      }
      value_x = x + field->label_width;
      value_y = y;
      if (x + field->label_width > this->left + this->width) {
        strcat(g_field_text,field->label);
        length = this->left + this->width - x;
        if (length < 1) {
          return;
        }
        g_field_text[length] = 0;
      }
      else {
        strcpy(g_field_text,field->label);
      }
      if (this->left + 1 > x) {
        if (this->left - x < strlen(g_field_text)) {
          mono_draw_text(this->left + 1,y,&g_field_text[this->left - x]);
        }
      }
      else {
        mono_draw_text(x,y,g_field_text);
      }
      length = strlen(field->value);
      mono_draw_char(strlen(g_field_text) + x,y,0x20);
      if (value_x + length > this->left + this->width) {
        strcpy(g_field_text,field->value);
        length = this->left + this->width - value_x;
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
void MonoWindow::draw_fields(int active)
{
  MonoField *field;
  ListNode *node;
  int x;
  int y;
  int value_x;
  int value_y;
  int unused;
  int length;

  unused = 0;
  memset(g_line_text,0,sizeof(g_line_text) - 1);
  if (active != 0 && this->kind != MONO_DIALOG) {
    this->draw_scroll_bars();
  }
  if (this->fields == 0) {
    return;
  }
  for (node = this->fields; node != 0; node = node->next) {
    field = (MonoField *)node->data;
    x = this->left + field->x - this->scroll_x;
    y = this->top + field->y - this->scroll_y;
    if (field->x - this->scroll_x < this->width) {
      if (field->y - this->scroll_y < this->height) {
        if (y > this->top) {
          value_x = x + field->label_width;
          value_y = y;
          if (x + field->label_width > this->left + this->width) {
            strcpy(g_line_text,field->label);
            length = this->left + this->width - x;
            if (length < 1) {
              goto next;
            }
            g_line_text[length] = 0;
          }
          else {
            strcpy(g_line_text,field->label);
          }
          if (this->left + 1 > x) {
            if (this->left - x < strlen(g_line_text)) {
              mono_draw_text(this->left + 1,y,&g_line_text[this->left - x]);
            }
          }
          else {
            mono_draw_text(x,y,g_line_text);
          }
          length = strlen(field->value);
          mono_draw_char(strlen(g_line_text) + x,y,0x20);
          if (value_x + length > this->left + this->width) {
            strcpy(g_line_text,field->value);
            length = this->left + this->width - value_x;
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
          if (this->left + 1 > value_x) {
            if (this->left - value_x < strlen(g_line_text)) {
              mono_draw_text(this->left + 1,value_y,&g_line_text[this->left - value_x]);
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
void MonoWindow::highlight_field(MonoField *field)
{
  g_mono_attr = MONO_INVERSE;
  this->draw_fields(1);
  g_mono_attr = MONO_NORMAL;
  this->draw_field(field,1);
  do {
    mono_poll_ui();
  } while (g_mono_mouse->buttons != 0);
}

/** @brief Asks for a new value of a field (double click).
 *  @note [asm] DOS VA 0x2eafb, 70 bytes. */
void MonoWindow::edit_field(MonoField *field)
{
  if (field->read_only == (char)0) {
    if (mono_prompt(field->label,field->value,field->value,field->value_size) != 0) {
      this->changed = 1;
    }
  }
}

/** @brief Copies the text of mono_print into its window.
 *  @note [asm] DOS VA 0x2eb41, 274 bytes. */
void MonoWindow::draw_text_window(int active)
{
  MonoRect rect;
  int column;
  int row;
  char *cell;
  char *source;

  if (active != 0 && this->kind != MONO_DIALOG) {
    this->draw_scroll_bars();
  }
  this->visible_rect(&rect);
  for (row = 1; row < rect.height; row++) {
    for (column = 1; column < rect.width; column++) {
      cell = (char * )((rect.left * 2 + MONO_PAGE) + rect.top * MONO_ROW_BYTES + column * 2 + row * MONO_ROW_BYTES);
      source = g_mono_stdio_buf + this->scroll_x * 2 + this->scroll_y * MONO_ROW_BYTES + column * 2 + row * MONO_ROW_BYTES;
      if ((intptr)cell < MONO_PAGE || MONO_PAGE_END < (intptr)cell) {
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
void MonoField::read_key()

{
  *this->value = getch();
  return;
}

/** @brief Sets the variable that a field shows, and its type.
 *  @note [asm] DOS VA 0x2ec73, 35 bytes. */
void MonoField::bind_value(int type,void *data)
{
  this->type = type;
  this->data = (signed char *)data;
}

/** @brief Clears a dialog field's two pointers at +0x34 and +0x38.
 *  @note DOS VA 0x2ec96, 37 bytes. */
void MonoField::unbind_value()

{
  this->type = 0;
  this->data = 0;
  return;
}

/** @brief The field of a window under the mouse, or 0.
 *  @note [asm] DOS VA 0x2ecbb, 334 bytes. */
MonoField *MonoWindow::field_at_pointer()
{
  ListNode *node;
  MonoField *field;
  MonoRect rect;
  int left;
  int top;
  int right;
  int column;
  int row;

  for (node = this->fields; node != 0; node = node->next) {
    field = (MonoField *)node->data;
    left = this->left + field->x - this->scroll_x;
    top = this->top + field->y - this->scroll_y;
    right = left + field->label_width;
    if (field->value != 0) {
      right += strlen(field->value);
    }
    if (left < this->left) {
      right -= this->left - left;
      left = this->left;
    }
    if (this->left + this->width < right) {
      right = this->left + this->width;
    }
    column = g_mono_mouse->x / MOUSE_UNITS_PER_COLUMN;
    row = g_mono_mouse->y / MOUSE_UNITS_PER_ROW;
    this->visible_rect(&rect);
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
  menu = (MonoMenu *)mem_alloc(sizeof(MonoMenu),"MENU","..\\lib\\win.cpp",0x95c);
  if (menu == 0) {
    mono_print("%s\n","Could not allocate menu item.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\win.cpp",0x95f);
    sttng_fatal_error(EXIT_MESSAGE,"Could not allocate menu item.",config_error_exit_code());
  }
  if (strlen(label) > MENU_LABEL_LENGTH) {
    mono_print("%s\n","Menu label too long!");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\win.cpp",0x962);
    sttng_fatal_error(EXIT_MESSAGE,"Menu label too long!",config_error_exit_code());
  }
  strcpy(menu->label,label);
  menu->action = action;
  menu->entries = 0;
  menu->width = strlen(label);
  if (parent != 0) {
    parent->entries = lists_append(parent->entries,menu);
  }
  else {
    g_mono_menus = lists_append(g_mono_menus,menu);
  }
  return menu;
}

/** @brief Removes a menu entry from its parent, or a whole menu (parent 0) from the menu bar.
 *  @note [asm] DOS VA 0x2ef65, 126 bytes. */
void mono_menu_remove(MonoMenu *menu,MonoMenu *parent)
{
  if (parent != 0) {
    parent->entries = lists_remove(parent->entries,menu);
  }
  else {
    if (lists_find_node(g_mono_menus,menu) != 0) {
      lists_free(menu->entries, (ListRelease)mono_menu_free);
      menu->entries = 0;
      g_mono_menus = lists_remove(g_mono_menus,menu);
    }
  }
}

/** @brief Frees a debug menu and, recursively, its submenus.
 *  @note DOS VA 0x2efe3, 89 bytes. */
void mono_menu_free(MonoMenu *menu)

{
  menu->action = 0;
  if (menu->entries != 0) {
    lists_free(menu->entries, (ListRelease)mono_menu_free);
  }
  menu->entries = 0;
  mem_free(menu,"..\\lib\\win.cpp",0x98e);
  return;
}

/** @brief Draws the menu bar.
 *  @note [asm] DOS VA 0x2f03c, 122 bytes. */
void mono_menubar_draw(void)
{
  MonoMenu *menu;
  ListNode *node;
  int x;

  x = 1;
  if (g_mono_menus == 0 || g_mono_screen == 0) {
    return;
  }
  g_mono_attr = MONO_INVERSE;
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
  ListNode *node;
  int x;

  chosen = 0;
  x = 1;
  for (node = g_mono_menus; node != 0; node = node->next) {
    menu = (MonoMenu *)node->data;
    if (column >= x && x + menu->width >= column) {
      chosen = menu;
      g_mono_attr = MONO_NORMAL;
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
  ListNode *node;

  done = 0;
  mono_menu_draw(menu,x,&width,&height);
  do {
    mono_poll_ui();
  } while (g_mono_mouse->buttons != 0);
  do {
    mono_poll_ui();
    if (g_mono_mouse->active != '\0') {
      column = g_mono_mouse->x / MOUSE_UNITS_PER_COLUMN;
      row = g_mono_mouse->y / MOUSE_UNITS_PER_ROW;
      if (column < x || x + width < column || row < 2 || height + 2 < row) {
        break;
      }
      index = row - 2;
      node = lists_nth(menu->entries,index);
      if (node == 0) {
        break;
      }
      g_mono_attr = MONO_NORMAL;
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
  ListNode *node;
  int i;
  int widest;
  int lines;

  widest = 0;
  lines = 1;
  for (node = menu->entries; node != 0; node = node->next) {
    entry = (MonoMenu *)node->data;
    widest = MAX(widest, entry->width);
    lines++;
  }
  widest += 2;
  *width = widest;
  *height = lines;
  g_mono_attr = MONO_INVERSE;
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
  cell = (char *)(y * MONO_ROW_BYTES + MONO_PAGE + x * 2);
  while (*text != (char)0 && i < MONO_COLUMNS) {
    if ((intptr)cell > MONO_PAGE_END) {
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

  cell = (char * )(x * 2 + y * MONO_ROW_BYTES + MONO_PAGE);
  if ((intptr)cell < MONO_PAGE || (intptr)cell > MONO_PAGE_END) {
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
    cell = (char * )((i + x) * 2 + y * MONO_ROW_BYTES + MONO_PAGE);
    if ((intptr)cell < MONO_PAGE || (intptr)cell > MONO_PAGE_END) {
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
void MonoWindow::drag_scroll_bar(int bar)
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
    left = this->left + 2;
    right = this->left + this->width - 2;
    width = right - left;
  }
  else {
    top = this->top + 2;
    bottom = this->top + this->height - 2;
    height = bottom - top;
  }
  mono_poll_ui();
  while (g_mono_mouse->buttons != 0) {
    old_x = this->percent_x;
    old_y = this->percent_y;
    column = g_mono_mouse->x / MOUSE_UNITS_PER_COLUMN;
    if (column > MONO_COLUMNS) {
      column = MONO_COLUMNS;
    }
    row = g_mono_mouse->y / MOUSE_UNITS_PER_ROW;
    if (row > MONO_LAST_ROW) {
      row = MONO_LAST_ROW;
    }
    if (bar == 1) {
      if (column < left) {
        this->percent_x = 0;
      }
      else if (column > right) {
        this->percent_x = 0x64;
      }
      else {
        this->percent_x = (column - left) * 100.0 / (right - left);
      }
    }
    else {
      if (row < top) {
        this->percent_y = 0;
      }
      else if (row > bottom) {
        this->percent_y = 0x64;
      }
      else {
        this->percent_y = (row - top) * 100.0 / (bottom - top);
      }
    }
    if (old_x != this->percent_x || old_y != this->percent_y) {
      this->draw_scroll_bars();
    }
    mono_poll_ui();
  }
  this->draw();
}

/** @brief Computes the scroll position of a window from its scroll percentages and the size of its contents.
 *  @return bit 0: it needs a horizontal scroll bar, bit 1: a vertical one
 *  @note [asm] DOS VA 0x2f836, 563 bytes. The width test compares with the left edge, like the original. */
int MonoWindow::update_scroll()
{
  ListNode *node;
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
  if (this->kind == MONO_TEXT) {
    widest = MONO_COLUMNS;
    lines = MONO_ROWS;
  }
  else {
    for (node = this->fields; node != 0; node = node->next) {
      field = (MonoField *)node->data;
      width = strlen(field->value) + field->label_width + 2;
      widest = MAX(widest, width);
      lines++;
    }
    if (widest > MONO_COLUMNS) {
      widest = MONO_COLUMNS;
    }
  }
  if (lines < this->height && widest < this->width) {
    this->scroll_x = 0;
    this->scroll_y = 0;
    this->thumb_x = 0;
    this->thumb_y = 0;
    this->percent_x = 0;
    this->percent_y = 0;
    return 0;
  }
  if (lines > this->height) {
    bars |= 2;
    track_y = this->height - 4;
    this->scroll_y = (lines - this->height) * (this->percent_y / 100.0);
    this->thumb_y = this->percent_y / 100.0 * track_y;
  }
  else {
    this->scroll_y = 0;
    this->thumb_y = 0;
    this->percent_y = 0;
  }
  if (widest > this->left) {
    bars |= 1;
    track_x = this->width - 5;
    this->scroll_x = (widest - this->width) * (this->percent_x / 100.0);
    this->thumb_x = this->percent_x / 100.0 * track_x;
  }
  else {
    this->scroll_x = 0;
    this->thumb_x = 0;
    this->percent_x = 0;
  }
  return bars;
}

/** @brief Draws the scroll bars that a window needs.
 *  @note [asm] DOS VA 0x2fa69, 428 bytes. */
void MonoWindow::draw_scroll_bars()
{
  MonoRect rect;
  int unused_a;
  int unused_b;
  int bars;
  int i;
  char attribute;

  unused_a = 0;
  unused_b = 0;
  this->visible_rect(&rect);
  bars = this->update_scroll();
  attribute = g_mono_attr;
  g_mono_attr = MONO_INVERSE;
  if ((bars & 2) != 0) {
    for (i = 1; i < rect.height; i++) {
      mono_draw_char(rect.left + rect.width,rect.top + i,g_single_frame.track);
    }
    mono_draw_char(rect.left + rect.width,rect.top + 1,g_single_frame.arrow_up);
    mono_draw_char(rect.left + rect.width,rect.top + rect.height - 1,g_single_frame.arrow_down);
    mono_draw_char(rect.left + rect.width,rect.top + this->thumb_y + 2,g_single_frame.thumb);
  }
  if ((bars & 1) != 0) {
    for (i = 1; rect.width - 1 > i; i++) {
      mono_draw_char(rect.left + i,rect.top + rect.height,g_single_frame.track);
    }
    mono_draw_char(rect.left + 1,rect.top + rect.height,g_single_frame.arrow_left);
    mono_draw_char(rect.left + rect.width - 2,rect.top + rect.height,g_single_frame.arrow_right);
    mono_draw_char(rect.left + this->thumb_x + 2,rect.top + rect.height,g_single_frame.thumb);
  }
  g_mono_attr = attribute;
}

/** @brief Polls the mouse and shows it on the monochrome screen by changing the attribute of its cell.
 *  @note [asm] DOS VA 0x2fc15, 329 bytes. */
void mono_poll_ui(void)
{
  mouse_poll(g_mono_mouse);
  g_mono_mouse_column = g_mono_mouse->x / MOUSE_UNITS_PER_COLUMN;
  g_mono_mouse_row = g_mono_mouse->y / 19.9;
  g_mono_mouse_cell = (signed char *)(g_mono_mouse_column * 2 + MONO_PAGE + g_mono_mouse_row * MONO_ROW_BYTES + 1);
  if (g_mono_mouse_cell != g_mono_last_cell) {
    if (g_mono_last_cell != 0) {
      if (*g_mono_last_cell == MONO_POINTER_CELL_B || *g_mono_last_cell == MONO_POINTER_CELL) {
        *g_mono_last_cell = g_mono_cell_attr;
      }
    }
    g_mono_cell_attr = *g_mono_mouse_cell;
    if (*g_mono_mouse_cell == MONO_POINTER_CELL || *g_mono_mouse_cell == MONO_INVERSE) {
      *g_mono_mouse_cell = MONO_POINTER_CELL_B;
    }
    else {
      *g_mono_mouse_cell = MONO_POINTER_CELL;
    }
    g_mono_shown_attr = *g_mono_mouse_cell;
    g_mono_last_cell = g_mono_mouse_cell;
  }
  else if (*g_mono_last_cell != g_mono_shown_attr) {
    g_mono_cell_attr = *g_mono_last_cell;
    if (g_mono_shown_attr == MONO_POINTER_CELL) {
      *g_mono_last_cell = MONO_POINTER_CELL_B;
    }
    else {
      *g_mono_last_cell = MONO_POINTER_CELL;
    }
    g_mono_shown_attr = *g_mono_last_cell;
  }
}

/** @brief Waits for the answer to the front dialog: a click on a button, Return or Escape.
 *  @return 1 for OK, 0 for CANCEL
 *  @note [asm] DOS VA 0x2fd5e, 296 bytes. */
int mono_dialog_wait(void)
{
  ListNode *node;
  MonoField *field;
  MonoWindow *window;
  int key;

  key = 0;
  while (1) {
    mono_poll_ui();
    if (g_mono_mouse->active != '\0') {
      window = 0;
      for (node = g_mono_screen->windows; node != 0; node = node->next) {
        window = (MonoWindow *)node->data;
      }
      if (window == 0) {
        return 0;
      }
      field = window->field_at_pointer();
      if (field != 0) {
        if (field->button == MONO_ACCEPT) {
          RELEASE_FIELD();
          return 1;
        }
        if (field->button == MONO_CANCEL) {
          RELEASE_FIELD();
          return 0;
        }
      }
    }
    key = key_read();
    if (key != 0) {
      if (key == CHAR_ENTER || key == CHAR_ESC) {
        if (key == CHAR_ENTER) {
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
  ListNode *node;

  count = 0;
  cursor_shown = 0;
  old_character = 0;
  done = 0;
  key = 0;
  control = 0;
  accepted = 0;
  memset(text,'.',length - 1);
  text[length - 1] = 0;
  g_mono_attr = MONO_NORMAL;
  mono_draw_text(x,y,text);
  if (initial != 0) {
    strcpy(text,initial);
    count = strlen(initial);
    mono_draw_text(x,y,text);
  }
  g_mono_attr = MONO_BLINKING;
  do {
    mono_poll_ui();
    cell = (signed char *)((x + count) * 2 + MONO_PAGE + y * MONO_ROW_BYTES);
    old_character = *cell;
    *cell = CHAR_SMALL_SQUARE;
    cell[1] = g_mono_attr;
    cursor_shown = 1;
    control = key = 0;
    key = key_read();
    if (key != 0) {
      if (key < ' ' || key > '~') {
        control = key;
        key = 0;
      }
      if (control == CHAR_ENTER || control == CHAR_ESC) {
        if (control == CHAR_ENTER) {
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
          cell[1] = MONO_NORMAL;
          text[count] = key;
          text[count + 1] = 0;
          count++;
        }
        if (control == CHAR_BACKSPACE) {
          if (count != 0) {
            *cell = '.';
            cell[1] = MONO_NORMAL;
            text[count] = 0;
            count--;
          }
        }
      }
    }
    if (g_mono_mouse->active != '\0') {
      window = 0;
      for (node = g_mono_screen->windows; node != 0; node = node->next) {
        window = (MonoWindow *)node->data;
      }
      if (window == 0) {
        done = 1;
        accepted = 0;
      }
      else {
        field = window->field_at_pointer();
        if (field != 0) {
          if (field->button == MONO_ACCEPT) {
            RELEASE_FIELD();
            done = 1;
            accepted = 1;
          }
          if (field->button == MONO_CANCEL) {
            RELEASE_FIELD();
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
  char answer [4];
  
  g_mono_modal_flag = 1;
  mono_confirm("Are you sure you want to exit?",answer);
  if (!!answer[0]) {
    mono_message("Oh go ahead, you haven\'t listened so far!");
    sttng_fatal_error(EXIT_MESSAGE,"Bye! - Exit through mono_windows()",config_error_exit_code());
  }
  return;
}

void dbgmenu_file_view_file(void)

{
  char line [80];
  FILE *file;
  signed char accepted;
  
  if (g_mono_print_window != 0) {
    accepted = mono_prompt("File name to read",g_mono_load_name,g_mono_load_name,FILE_NAME_LENGTH);
    if (!!accepted) {
      file = crt_fopen(g_mono_load_name,"rt");
      if (file == 0) {
        mono_message("Could not open file!");
      }
      else {
        do {
          if (crt_fgets(line,MONO_COLUMNS,file) != 0) {
            mono_print("%s",line);
          }
        } while (feof(file) == 0);
        crt_fclose(file);
      }
    }
  }
  return;
}

/** @brief Debug menu, File / Save to file: writes the front window as text.
 *  @note [asm] DOS VA 0x30256, 466 bytes. */
void dbgmenu_file_save_to_file(void)
{
  FILE *file;
  MonoField *field;
  signed char *cell;
  int column;
  int row;
  ListNode *node;
  MonoWindow *window;
  char ok;

  ok = mono_prompt("File name to save to",g_mono_save_name,g_mono_save_name,FILE_NAME_LENGTH);
  if (ok != (char)0) {
    for (node = g_mono_screen->windows; node != 0; node = node->next) {
      window = (MonoWindow *)node->data;
    }
    if (window->active != 0) {
      file = crt_fopen(g_mono_save_name,"w+t");
      if (file == 0) {
        mono_message("Could not open file!");
        return;
      }
      crt_fprintf(file,"\xda\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xbf\n");
      crt_fprintf(file,"\xb3 SAVED WINDOW [%12s]              \xb3\n",window->title);
      crt_fprintf(file,"\xc0\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xd9\xb1\n");
      crt_fprintf(file,"  \xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\xb1\n\n");
      if (window->kind == MONO_FIELDS) {
        for (node = window->fields; node != 0; node = node->next) {
          field = (MonoField *)node->data;
          crt_fprintf(file,"%s %s\n",field->label,field->value);
        }
      }
      else if (window->kind == MONO_TEXT) {
        for (row = 0; row < MONO_ROWS; row++) {
          for (column = 0; column < MONO_COLUMNS; column++) {
            cell = (signed char *)(g_mono_stdio_buf + (column * 2 + row * MONO_ROW_BYTES));
            crt_fprintf(file,"%c",*cell);
          }
          crt_fprintf(file,"\n");
        }
      }
      crt_fclose(file);
    }
  }
}

/** @brief Debug menu, Windows / Update changes: stores the front window's values after a question. */
void dbgmenu_windows_update_changes(void)
{
  ListNode *node;
  MonoWindow *window;
  char answer[4];

  mono_confirm("Make changes permanent?",answer);
  if (answer[0] != (char)0) {
    for (node = g_mono_screen->windows; node != 0; node = node->next) {
      window = (MonoWindow *)node->data;
    }
    if (window->active != 0) {
      window->store_values();
    }
  }
}

/** @brief Debug menu, Windows / Refresh data: reads the front window's values again. */
void dbgmenu_windows_refresh_data(void)
{
  ListNode *node;
  MonoWindow *window;

  for (node = g_mono_screen->windows; node != 0; node = node->next) {
    window = (MonoWindow *)node->data;
  }
  if (window != 0) {
    if (window->active != 0) {
      window->read_values();
      window->draw_framed(1);
    }
  }
}

/** @brief Debug menu, Tools / Memory find name: lists the memory blocks with a tag.
 *  @note [asm] DOS VA 0x304ee, 57 bytes. */
void dbgmenu_tools_memory_find_name(void)
{
  char name[24];

  if (mono_prompt("Allocation name to find?",0,name,NUMBER_LENGTH) != 0) {
    util_heap_check_stub(name);
  }
}

/** @brief Debug menu, Tools / Memory find min: lists the memory blocks below a size.
 *  @note [asm] DOS VA 0x30527, 66 bytes. */
void dbgmenu_tools_memory_find_min(void)
{
  char size[24];

  if (mono_prompt("Allocation sizes less than...",0,size,NUMBER_LENGTH) != 0) {
    util_heap_check_stub(crt_atoi(size));
  }
}

/** @brief Debug menu, Tools / Memory find max: lists the memory blocks above a size.
 *  @note [asm] DOS VA 0x30569, 66 bytes. */
void dbgmenu_tools_memory_find_max(void)
{
  char size[24];

  if (mono_prompt("Allocation sizes greater than...",0,size,NUMBER_LENGTH) != 0) {
    util_heap_check_stub(crt_atoi(size));
  }
}

void debug_save_alert_level(void)

{
  char text [8];
  int level;
  
  if (mono_prompt("Which level?",0,text,LEVEL_LENGTH) != 0) {
    level = crt_atoi(text);
    if ((level < 0) || (MOST_HINT_LEVEL < level)) {
      mono_message("Only levels 0-4 are supported");
    }
    else {
      stars_save_level_file(level);
    }
  }
  return;
}

void debug_load_object(void)

{
  char text [24];
  Object *object;
  
  if (mono_prompt("Object file?",0,text,NUMBER_LENGTH) != 0) {
    object = object_load(crt_atoi(text));
  }
  mono_window_from_template(g_text_object_struct,(char *)object);
  return;
}

/** @brief Debug menu, Objects / Load World.
 *  @note [asm] DOS VA 0x30666, 69 bytes. */
void debug_load_world(void)
{
  char number[24];

  if (mono_prompt("Which world?",0,number,NUMBER_LENGTH) != 0) {
    load_world(crt_atoi(number),0);
  }
}

void debug_load_screen(void)

{
  char text [24];
  
  if (mono_prompt("Which screen?",0,text,NUMBER_LENGTH) != 0) {
    load_screen(crt_atoi(text),0);
  }
  return;
}

/** @brief Does nothing (an empty inline function).
 *  @note DOS VA 0x306f0, 17 bytes. */
void win_nop(void)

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
  crt_outp(MONO_CRTC_INDEX,CRTC_CURSOR_LOW);
  old = crt_inp(MONO_CRTC_DATA);
  crt_outp(MONO_CRTC_DATA,CRTC_TEST_VALUE);
  if (crt_inp(MONO_CRTC_DATA) == CRTC_TEST_VALUE) {
    return 1;
  }
  crt_outp(MONO_CRTC_DATA,old);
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
  Object *object;

  if (g_mono_screen != 0) {
    if (mono_prompt("Which object ?",0,number,NUMBER_LENGTH + 1) == 0) {
      return;
    }
  }
  else {
    return;
  }
  crt_sscanf(number,"%x",&id);
  object = object_find(id);
  if (object != 0) {
#if defined(PLATFORM_DOS)
    mono_print("[OBJECT %lx -- %s ] \n");     /* the original forgets what to print */
#else
    mono_print("[OBJECT %lx -- %s ] \n",object->id,object->name != 0 ? object->name : "");
#endif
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
  if (ticks < 0 || ticks > SECONDS(1)) {
    return;
  }
  if (ticks != 0) {
    ticks = SECONDS(1) / ticks;
  }
  crt_sprintf(g_mono_counter_text,"%4d",ticks);
  g_mono_counter_cell = (char *)MONO_PAGE;
  *g_mono_counter_cell = g_mono_counter_text[0];
  g_mono_counter_cell = (char *)(MONO_PAGE + 1 * 2);
  *g_mono_counter_cell = g_mono_counter_text[1];
  g_mono_counter_cell = (char *)(MONO_PAGE + 2 * 2);
  *g_mono_counter_cell = g_mono_counter_text[2];
  g_mono_counter_cell = (char *)(MONO_PAGE + 3 * 2);
  *g_mono_counter_cell = g_mono_counter_text[3];
  g_mono_counter_cell = (char *)(MONO_PAGE + 4 * 2);
  *g_mono_counter_cell = g_mono_counter_text[4];
  g_mono_counter_cell = (char *)(MONO_PAGE + 5 * 2);
  *g_mono_counter_cell = g_mono_counter_text[5];
}

/** @brief Writes up to 40 characters at the start of the monochrome screen.
 *  @note [asm] DOS VA 0x30933, 107 bytes. */
void mono_show_status(char *text)
{
  int i;

  i = 0;
  if (g_mono_enabled != 0) {
    while (i < MONO_COLUMNS / 2 && *text != (char)0) {
      g_mono_status_cell = (char *)(i * 2 + MONO_PAGE);
      *g_mono_status_cell++ = *text;
      *g_mono_status_cell = MONO_NORMAL;
      text++;
      i++;
    }
  }
}

void dbgmenu_combat_target_table(void)

{
  char text [8];
  int order;
  
  UNLESS_LIVE_TARGET()
  else {
    if (mono_prompt("Which result order (1-12)?",0,text,FLAG_LENGTH) != 0) {
      order = crt_atoi(text);
      if ((order < 1) || (RESULT_ORDERS < order)) {
        mono_message("ERROR: Order must be between 1 & 12");
      }
      else {
        ai_run_battle_script(g_combat_state->target,order);
      }
    }
  }
  return;
}

/** Reports that the target has no phaser reactions (PHASER.MAP). */
#define PHASER_MAP_MISSING(text) \
  mono_message("ERROR: Seems that Steve Tsai has not updated PHASER.MAP!"); \
  crt_sprintf(text,"NOTE: Object id %d\n", g_combat_state->target->object->id); \
  mono_message(text)

void dbgmenu_combat_target_stun(void)

{
  char text [60];
  CTX event;
  
  UNLESS_LIVE_TARGET()
  else {
    if (g_combat_state->target->object == 0) {
      mono_message("ERROR: Target has no object pointer.");
    }
    else if (g_combat_state->target->object->phaser == 0) {
      PHASER_MAP_MISSING(text);
    }
    else {
      BATTLE_EVENT(event, g_combat_state->target->object);
      ai_run_damaged_script(&event);
    }
  }
  return;
}

void dbgmenu_combat_target_kill(void)

{
  char text [60];
  CTX event;
  
  UNLESS_LIVE_TARGET()
  else {
    if (g_combat_state->target->object == 0) {
      mono_message("ERROR: Target has no object pointer.");
    }
    else if (g_combat_state->target->object->phaser == 0) {
      PHASER_MAP_MISSING(text);
    }
    else {
      BATTLE_EVENT(event, g_combat_state->target->object);
      ai_run_destroyed_script(&event);
    }
  }
  return;
}

void dbgmenu_combat_enterprise_table(void)

{
  char text [8];
  int order;
  
  if (g_combat_state == 0x0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else if (g_combat_state->player == 0) {
    mono_message("ERROR: No enterprise.");
  }
  else if (g_combat_state->player->destroyed != 0) {
    mono_message("ERROR: Enterprise is already dead.");
  }
  else {
    if (mono_prompt("Which result order (1-12)?",0,text,FLAG_LENGTH) != 0) {
      order = crt_atoi(text);
      if ((order < 1) || (RESULT_ORDERS < order)) {
        mono_message("ERROR: Order must be between 1 & 12");
      }
      else {
        ai_run_battle_script(g_combat_state->player,crt_atoi(text));
      }
    }
  }
  return;
}

void dbgmenu_combat_enterprise_stun(void)

{
  char text [60];
  CTX event;
  
  if (g_combat_state == 0x0) {
    mono_message("ERROR: Space combat not initialized yet.");
  }
  else if (g_combat_state->player == 0) {
    mono_message("ERROR: No selected enterprise.");
  }
  else if (g_combat_state->player->destroyed != 0) {
    mono_message("ERROR: enterprise is already dead.");
  }
  else {
    if (g_combat_state->player->object == 0) {
      mono_message("ERROR: enterprise has no object pointer.");
    }
    else if (g_combat_state->player->object->phaser == 0) {
      PHASER_MAP_MISSING(text);
    }
    else {
      BATTLE_EVENT(event, g_combat_state->player->object);
      ai_run_damaged_script(&event);
    }
  }
  return;
}

/* ---- the globals that this module owns ---- */
intptr g_mono_frame_grab_item;
char g_mono_load_name[16] = "SAVE0001.TXT";     /**< 0x10334c */
char g_mono_save_name[16] = "SAVE0001.TXT";     /**< 0x10335c */
static MouseState mono_mouse;
MouseState *g_mono_mouse = &mono_mouse;
char g_mono_attr = 7;
MonoFrameChars g_double_frame = {-55, -56, -69, -68, -52, -71, -51, -70, 30, 31, -2, -2, 24, 25, 26, 27, -37, -80};
MonoFrameChars g_single_frame = {-38, -64, -65, -39, -61, -76, -60, -77, 30, 31, -2, -2, 24, 25, 26, 27, -37, -80};
int g_type_sizes[12] = {1, 1, 2, 4, 4, 4, 8, sizeof(void *), sizeof(char *), 4, 1, 4};   /* by MonoFieldType */
/** The names of the object flags; the first entry counts the others. */
MonoFlag mono_object_flags[10] = {{0xa, "Flags"}, {0xa0, "A0? "}, {0x20, "ACTIVE "}, {0x80, "STUN "}, {0x40, "INV "}, {0x10, "LOOK "}, {8, "GET "}, {4, "TALK "}, {2, "USE "}, {1, "WALK "}};
MonoTemplate g_window_template[3] = {{"LIST_STRUCT", 3, 0, ""}, {"Node", 7, 1, "%p"}, {"List", 7, 1, "%p",
    (struct MonoFlag *)g_window_template}};
MonoTemplate g_field_template[67] = {{"WIN_STRUCT", 21, 0, ""}, {"X", 3, 1, "%d"}, {"Y", 3, 1, "%d"}, {"W", 3, 1, "%d"}, {"H", 3, 1,
    "%d"}, {"sX", 3, 1, "%d"}, {"sY", 3, 1, "%d"}, {"sL", 3, 1, "%d"}, {"offX", 3, 1, "%d"}, {"offY", 3, 1, "%d"}, {"fX", 3, 1, "%d"},
    {"fY", 3, 1, "%d"}, {"eX", 3, 1, "%d"}, {"eY", 3, 1, "%d"}, {"active", 3, 1, "%d"}, {"buffer", 7, 1, "%p"}, {"shrunk", 1, 1, "%d"},
    {"changed", 0, 1, "%c"}, {"dialog", 0, 1, "%c"}, {"name", 0, 18, "%c"}, {"list", 7, 1, "%p", (struct MonoFlag *)g_window_template},
    {"OBJECT_CLASS", 46, 0, ""}, {"ID", 4, 1, "%lx", 0, 1}, {"Scrn", 0, 1, "%d"}, {"Aggressive", 0, 1, "%d"}, {"Defensive", 0, 1, "%d"},
    {"Garbage", 0, 1, "%d"}, {"Width", 2, 1, "%hd"}, {"Height", 2, 1, "%hd"}, {"World X", 2, 1, "%hd"}, {"World Y", 2, 1, "%hd"},
    {"World Z", 2, 1, "%hd"}, {"Garbage", 2, 1, "%hd"}, {"Univ X", 2, 1, "%hd"}, {"Univ Y", 2, 1, "%hd"}, {"Univ Z", 2, 1, "%hd"},
    {"Garbage", 2, 1, "%hd"}, {"BackFront", 2, 1, "%hd"}, {"AnimIndex", 2, 1, "%hd"}, {"Bitmap", 2, 1, "%hd"}, {"Conversation", 2, 1,
    "%hd"}, {"RegionID", 4, 1, "%ld"}, {"Flags", 10, 1, "%x", mono_object_flags, 1}, {"State", 0, 1, "%d"},
    {"#USE Cond", 0, 1, "%d"}, {"#GET Cond", 0, 1, "%d"}, {"#LOOK Cond", 0, 1, "%d"}, {"User Control", 1, 1, "%d"}, {"Walkable?", 0, 1,
    "%d"}, {"# Descripts", 0, 1, "%d"}, {"Name", 0, 20, "%s"}, {"DescPtr", 7, 1, "%p"}, {"Transition", 4, 1, "%ld"}, {"USE ResPtr", 7,
    1, "%p"}, {"GET ResPtr", 7, 1, "%p"}, {"LOOK ResPtr", 7, 1, "%p"}, {"TIME ResPtr", 7, 1, "%p"}, {"Skills", 2, 1, "%hd"}, {"Timer",
    2, 1, "%hd"}, {"TalkString", 8, 1, "%s"}, {"Char Loc X", 2, 1, "%hd"}, {"Char Loc Y", 2, 1, "%hd"}, {"Phrase", 4, 1, "%ld"},
    {"World", 4, 1, "%ld"}, {"TalkStart", 0, 1, "%d"}, {"TalkEnd", 0, 1, "%d"}, {"AnimOnInit?", 2, 1, "%hd"}};
MonoTemplate g_text_object_struct[45] = {{"OBJECT_STRUCT", 44, 0, ""}, {"Id", 4, 1, "%lx"}, {"Obj_flags", 3, 1, "%d"}, {"Obj_state", 0,
    1, "%d"}, {"-----", 0, 1, "%d"}, {"Bf", 2, 1, "%hd"}, {"Anim_index", 2, 1, "%hd"}, {"Bmp", 2, 1, "%hd"}, {"World_loc", 3, 3, "%hd"},
    {"Univ_loc", 3, 3, "%hd"}, {"Loc", 3, 2, "%hd"}, {"Screen", 0, 1, "%d"}, {"Aggressive", 0, 1, "%d"}, {"Defensive", 0, 1, "%d"},
    {"-----", 0, 1, "%d"}, {"Phrase", 4, 1, "%ld"}, {"World", 4, 1, "%ld"}, {"Conversation", 2, 1, "%hd"}, {"Width", 2, 1, "%hd"},
    {"Height", 2, 1, "%hd"}, {"-----", 2, 1, "%hd"}, {"Phaser", 7, 1, "%p"}, {"Name", 0, 20, "%s"}, {"Talk_string", 0, 100, "%s"},
    {"Talk_start", 0, 1, "%d"}, {"Talk_end", 0, 1, "%d"}, {"-----", 2, 1, "%hd"}, {"Region_id", 4, 1, "%ld"}, {"User_controlled", 0, 1,
    "%d"}, {"Walkable", 0, 1, "%d"}, {"-----", 2, 1, "%hd"}, {"Transition", 4, 1, "%ld"}, {"Skill", 2, 1, "%hd"}, {"Timer", 2, 1,
    "%hd"}, {"Description", 7, 1, "%p"}, {"Action", 7, 4, "%p"}, {"Sprite", 7, 1, "%p"}, {"Sprite_type", 3, 1, "%d"}, {"Anim_init", 2,
    1, "%hd"}, {"-----", 2, 1, "%hd"}, {"COOKIE", 4, 1, "%ld"}, {"Obj_type", 3, 1, "%d"}, {"Obj_changed", 3, 1, "%d"}, {"Obj_timer", 4,
    1, "%ld"}, {"Diff_state", 3, 1, "%p"}};
char g_field_text[80];
char g_line_text[80];
int g_mono_mouse_column;
int g_mono_mouse_row;
signed char *g_mono_mouse_cell;
signed char *g_mono_last_cell;
signed char g_mono_shown_attr;
signed char g_mono_cell_attr;
char g_mono_counter_text[8];
char *g_mono_counter_cell;
char *g_mono_status_cell;
char g_mono_modal_flag;
MonoScreen *g_mono_screen;
MonoWindow *g_mono_print_window;
char *g_mono_stdio_buf;
ListNode *g_mono_menus;
int g_mono_menu_in;
int g_mono_icon_x;
int g_mono_icon_y;
