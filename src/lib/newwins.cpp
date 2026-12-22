/** @file newwins.cpp */

#define NOPROTO_newwins_icon_map
#define NOPROTO_newwins_free_images
#define NOPROTO_newwins_restore_saved
#define NOPROTO_newwins_compare_order
#define NOPROTO_newwins_restore_background
#define NOPROTO_newwins_button_draw
#define NOPROTO_newwins_button_press
#define NOPROTO_newwins_button_hover
#define NOPROTO_newwins_frame_drag
#define NOPROTO_newwins_frame_drop
#define NOPROTO_newwins_frame_grab
#define NOPROTO_newwins_return_arg
#define NOPROTO_newwins_popup_draw_row
#define NOPROTO_newwins_key_is_escape
#define NOPROTO_newwins_draw_lines
#define NOPROTO_newwins_draw_portrait
#define NOPROTO_newwins_dialog_event
#define NOPROTO_newwins_talk_tick
#define NOPROTO_newwins_scroll_enter
#define NOPROTO_newwins_scroll_leave
#define NOPROTO_newwins_scroll_up
#define NOPROTO_newwins_scroll_down
#define NOPROTO_newwins_scroll_clear
#define NOPROTO_newwins_scroll_draw
#define NOPROTO_newwins_scroll_key
#define NOPROTO_newwins_draw_answer
#define NOPROTO_resmgr_entry_ptr
#define NOPROTO_sound_is_playing

#define NOPROTO_newwins_dispatch
#define NOPROTO_newwins_icon_file
#define NOPROTO_univrtns_cvt_string
#define NOPROTO_sound_load_sample
#define NOPROTO_newwins_get_layer
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <dos.h>
#include <math.h>
#include <sys/stat.h>
/* classes.h (the decompiler's class list) has an older Object and WorldObj; this module uses the ones of object.h. */
#define Object DraftObject
#define WorldObj DraftWorldObj
#define PhaserData DraftPhaserData
#define ListNode DraftListNode
#include "classes.h"
#undef Object
#undef WorldObj
#undef PhaserData
#undef ListNode
#include "object.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "mouse_poll.h"
#include "newwins.h"
#include "resmgr.h"

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width (DAT_00105340)

/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_height (DAT_00105344)

/** Sound volume setting (read by adminmnu_get_dat_102ac4 / shiploop_get_dat_102ac4). Lives in the INI/options data area. [asm] Was Ghidra DAT_00102ac4 (DOS 0x102ac4). */
#define g_sound_volume (DAT_00102ac4)

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Flag byte inside the main window record (+0x15); energize ORs 0x40 into it. [inf] Was Ghidra DAT_0018aa59 (DOS 0x18aa59). */
#define g_main_window_flags (DAT_0018aa59)

/** Sprite list/manager passed to sprite_update_all. [inf] Was Ghidra DAT_0020fa10 (DOS 0x20fa10). */
#define g_sprite_list (DAT_0020fa10)

/** Data directory prefix prepended to sttng.zip, MISC\ and VOICE\ resource paths. [dec] Was Ghidra DAT_001895f0 (DOS 0x1895f0). */
#define g_data_dir_prefix (DAT_001895f0)

/** Open zip record for the game resource archive (sttng.zip) used by resmgr. [dec] Was Ghidra DAT_0018aafc (DOS 0x18aafc). */
#define g_resource_zip (DAT_0018aafc)

/** Value copied into the sub-record at +0xc. [inf] Was Ghidra DAT_0021092c (DOS 0x21092c). */
#define g_space_env_c (DAT_0021092c)

/** Boolean option toggled (!) by the admin menu panels. [inf] Was Ghidra DAT_00102abc (DOS 0x102abc). */
#define g_admin_option_toggle (DAT_00102abc)

/** Voices= of STTNG.INI: speech is played. Raising the sound volume in the admin menu switches it on. [data] INI table 0x102b6c; DOS 0x18955a. */
#define g_voices_on (DAT_0018955a)

/** Table of framebuffer row pointers indexed by y. [inf] Was Ghidra DAT_00150350 (DOS 0x150350). */
#define g_screen_row_table (DAT_00150350)

/** Sprite mode saved by newwins_run_window_events. [inf] Was Ghidra DAT_0018a63c (DOS 0x18a63c). */
#define g_window_sprite_mode (DAT_0018a63c)

/** Re-entrancy guard of newwins_run_window_events. [inf] Was Ghidra DAT_0018aa88 (DOS 0x18aa88). */
#define g_window_events_busy (DAT_0018aa88)

/** Last key event seen by newwins_run_window_events (with its time). [inf] Was Ghidra DAT_0018a634 (DOS 0x18a634). */
#define g_window_last_key (DAT_0018a634)

/** Number of items added to the window (newwins_add_item). [inf] Was Ghidra DAT_0018aaf0 (DOS 0x18aaf0). */
#define g_window_item_count (DAT_0018aaf0)

/** Set by the dialog event handler when the dialog finishes. [inf] Was Ghidra DAT_0018aae4 (DOS 0x18aae4). */
#define g_dialog_done (DAT_0018aae4)

/** Mouse state record polled by newwins_dialog_event. [asm] Was Ghidra DAT_0018aac0 (DOS 0x18aac0). */
#define g_dialog_mouse (DAT_0018aac0)

/** Theme record used for popup menus. [inf] Was Ghidra DAT_00102f34 (DOS 0x102f34). */
#define g_popup_theme (DAT_00102f34)

/** Selected index A, 0xffffffff = none. [inf] Was Ghidra DAT_0018aacc (DOS 0x18aacc). */
#define g_popup_sel_a (DAT_0018aacc)

/** Selected index B, 0xffffffff = none. [inf] Was Ghidra DAT_0018aad0 (DOS 0x18aad0). */
#define g_popup_sel_b (DAT_0018aad0)


/** Word record of the first icon id (high word -1 = none). [inf] Was Ghidra DAT_00102f16 (DOS 0x102f16). */
#define g_window_icon_a (DAT_00102f16)

/** Position of the window icon. [inf] Was Ghidra DAT_00102f1a (DOS 0x102f1a). */
#define g_window_icon_pos (DAT_00102f1a)

/** Non-zero while an item is being laid out. [inf] Was Ghidra DAT_0020feac (DOS 0x20feac). */
#define g_window_item_busy (DAT_0020feac)

/** Bounds word A of the scrolling text window. [inf] Was Ghidra DAT_00102f6c (DOS 0x102f6c). */
#define g_window_bounds_a (DAT_00102f6c)

/** Bounds word B. [inf] Was Ghidra DAT_00102f70 (DOS 0x102f70). */
#define g_window_bounds_b (DAT_00102f70)

/** Bounds word C. [inf] Was Ghidra DAT_00102f74 (DOS 0x102f74). */
#define g_window_bounds_c (DAT_00102f74)

/** Word record of the second icon id (high word -1 = none). [inf] Was Ghidra DAT_00102f12 (DOS 0x102f12). */
#define g_window_icon_b (DAT_00102f12)


/** sttng's dialog.mrg: the window border tiles, buttons and portrait frame. */
extern MrgFile *g_dialog_images;           /**< DOS 0x18aa7c */
/** A line of icon.map: a portrait or icon and its sprite file. */
struct IconName {
  long id;
  char *file;
};
extern int g_icon_count;                   /**< DOS 0x18aa80 */
extern WindowBorderTheme g_window_theme_default;   /**< DOS 0x102f1c */
extern IconName *g_icon_map;               /**< DOS 0x18aa84 */
/** Every window, in drawing order. */
extern int g_managed_window_count;         /**< DOS 0x18a640 */
extern NewwinsWindow *g_window_list[];     /**< DOS 0x18a644 */
/** Where the next talk box shows its portrait when only that is shown, x -1 for none (newwins_talk_set_position). */
extern short g_talk_x;                     /**< DOS 0x18aaf4 */
extern short g_talk_y;                     /**< DOS 0x18aaf6 */
/** The sprite hidden while the portrait talks in its place. */
extern void *g_talk_hidden_sprite;         /**< DOS 0x18aaf8 */
/** A sprite that stands for the portrait of g_stand_in_speaker (newwins_talk_set_stand_in). */
extern void *g_stand_in_sprite;            /**< DOS 0x102f64 */
extern int g_stand_in_speaker;             /**< DOS 0x102f68 */
/** The speaker's sprite while it faces the responder (converse.cpp). */
extern int g_turned_sprite;                /**< DOS 0x2114dc */
/** Where the player left the last talk box, x -1 before the first. */
extern short g_talk_box_x;                 /**< DOS 0x102f18 */
extern short g_talk_box_y;                 /**< DOS 0x102f1a */
/** Where the player left the last scrolling text. */
extern short g_scroll_box_x;               /**< DOS 0x102f14 */
extern short g_scroll_box_y;               /**< DOS 0x102f16 */
/** The callback that runs every turn of the event loop while a talk box is open. */
extern code *g_talk_tick;                  /**< DOS 0x18aa8c */
/** The rectangle the next scrolling text fills, left -1 for none, and the middle of its buttons (newwins_scroll_set_area). */
extern WindowRect g_scroll_area;           /**< DOS 0x102f6c */
extern short g_scroll_buttons_x;           /**< DOS 0x102f74 */
extern short g_scroll_buttons_y;           /**< DOS 0x102f76 */
extern WindowBorderTheme g_scrolling_text_theme;   /**< DOS 0x102f4c */
typedef int WinCallback(NewwinsWindow *window, WinHandler *handler, void *input);

int newwins_dispatch(NewwinsWindow *window,WinEventType event,void *input,unsigned which);
char *newwins_icon_file(int id);
char **univrtns_cvt_string(char *text,short margin,short width);
void *sound_load_sample(char *file,char loop,char unknown);
void newwins_frame_build(FramedWindow *window,int *width,int *height,WindowBorderTheme *theme);
int newwins_get_layer(NewwinsWindow *window);
int runtime_b0b03(...);
int runtime_b290c(...);
int runtime_b5935(...);
int runtime_b595a(...);
void newwins_icon_map(void);
void newwins_free_images(void);
int newwins_compare_order(undefined4 *param_1,undefined4 *param_2);
void newwins_restore_background(int param_1,short *param_2);
undefined4 newwins_button_draw(int param_1,undefined4 param_2,int param_3);
int newwins_button_press(int param_1,int param_2,undefined4 param_3);
undefined4 newwins_button_hover(undefined4 param_1,int param_2,int param_3);
void *resmgr_entry_ptr(MrgFile *res, short idx);
unsigned char sound_is_playing(int sample);

undefined4 newwins_frame_drag(undefined4 param_1,int param_2,int param_3);
int newwins_frame_drop(NewwinsWindow *, WinHandler *handler, WinInput *input);
int newwins_frame_grab(NewwinsWindow *, WinHandler *handler, WinInput *input);
undefined4 newwins_return_arg(undefined4 param_1,int param_2,int param_3);
int newwins_popup_draw_row(NewwinsWindow *window, WinHandler *handler);
undefined4 newwins_key_is_escape(undefined4 param_1,char *param_2,int *param_3);
int newwins_draw_lines(NewwinsWindow *window, WinHandler *handler);
int newwins_draw_portrait(NewwinsWindow *window, WinHandler *handler);
undefined4 newwins_dialog_event(undefined4 param_1,char *param_2,int *param_3);
int newwins_talk_tick(TalkWindow *window);
int newwins_scroll_enter(NewwinsWindow *window,WinHandler *handler);
int newwins_scroll_leave(NewwinsWindow *window,WinHandler *handler);
undefined4 newwins_scroll_up(undefined4 param_1);
undefined4 newwins_scroll_down(undefined4 param_1);
int newwins_scroll_clear(NewwinsWindow *window);
int newwins_scroll_draw(NewwinsWindow *window,WinHandler *,int *hover);
undefined4 newwins_scroll_key(undefined4 param_1,undefined4 param_2,int *param_3);
int newwins_draw_answer(NewwinsWindow *window, WinHandler *handler);

/** @brief Opens the dialog images (dialog.mrg) and reads icon.map, the list "hex id, sprite file" of the portraits.
 *  @note [asm] DOS VA 0x1a85c, 466 bytes. */
void newwins_icon_map(void)
{
  g_dialog_images = new ("..\\lib\\newwins.cpp", 0x8f) MrgFile("dialog.mrg");
  char name[256];
  int size;
  char *file;
  char *line;
  char *end;
  int length;
  int id;
  int i;
  char *names;

  size = 0;
  file = (char *)resmgr_2160c("icon.map", (SCRIPT *)&length);
  end = file + length;
  line = file;
  g_icon_count = 0;
  do {
    if (*line != '#') {
      runtime_b5935(line, "%lx %s", &id, name);
      size += strlen(name) + 9;
      ++g_icon_count;
    }
    line = (char *)runtime_b290c(line, 10);
    if (line == 0) {
      break;
    }
    line++;
  } while (line < end);
  g_icon_map = (IconName *)_ncalloc(size, "readicon", "..\\lib\\newwins.cpp", 0xa7);
  if (g_icon_map == 0) {
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  }
  names = (char *)(g_icon_map + g_icon_count);
  line = file;
  i = 0;
  while (i < g_icon_count) {
    if (*line != '#') {
      runtime_b5935(line, "%lx %s", &g_icon_map[i].id, names);
      g_icon_map[i].file = names;
      while (*names++) {
      }
      i++;
    }
    line = (char *)(runtime_b290c(line, 10) + 1);
  }
  resmgr_free((Menu *)file);
}

/** @brief Frees the dialog images and the icon map.
 *  @note [asm] DOS VA 0x1aa2e, 130 bytes. */
void newwins_free_images(void)
{
  if (g_dialog_images != 0) {
    delete g_dialog_images;
    g_dialog_images = 0;
  }
  if (g_icon_map != 0) {
    sprite_free(g_icon_map, "..\\lib\\newwins.cpp", 0xc4);
    g_icon_map = 0;
  }
}

/** @brief Offers an event to a window's handlers, then to its children and its later siblings, until one takes it.
 *  @details First moves the window along with its parent.  The mouse events only reach a handler with the mouse inside the window;
 *  WIN_ENTER and WIN_LEAVE also need WIN_ENTERED to change.  A disabled window only gets WIN_DRAW, and one with WIN_MODAL keeps
 *  everything but WIN_DRAW and WIN_IDLE from its siblings.
 *  @param which  1: go on to the siblings, 2: to the children
 *  @return the handler's result, -1 when none was called, -2 when which is 0 and none was
 *  @note DOS VA 0x1aab0, 917 bytes. */
int newwins_dispatch(NewwinsWindow *window, WinEventType event, void *input, unsigned which)
{
  int result = -1;
  int handled = 0;
  WinInput *mouse = (WinInput *)input;
  int outside;
  int i;
  WinHandler *handler;

  if ((NewwinsWindow *)&g_main_window != window) {
    window->rect.left = window->parent->rect.left + window->inner.left;
    window->rect.top = window->parent->rect.top + window->inner.top;
    window->rect.right = window->parent->rect.left + window->inner.right;
    window->rect.bottom = window->parent->rect.top + window->inner.bottom;
  }
  if (!(window->flags & WIN_DISABLED) || event == WIN_DRAW) {
    if (window->handler_count != 0) {
      if (!(event == WIN_DRAW || event == WIN_IDLE || event == WIN_KEY || event == WIN_POLL)) {
        outside = (window->rect.left > mouse->x || window->rect.right < mouse->x || window->rect.top > mouse->y ||
                   window->rect.bottom < mouse->y) ? 1 : 0;
      }
      if (window->events & (1 << event)) {
        for (i = 0; i < window->handler_count; ++i) {
          handler = &window->handlers[i];
          if (handler->event == event) {
            switch (handler->event) {
            case WIN_KEY:
            case WIN_DRAW:
            case WIN_IDLE:
            case WIN_POLL:
              if (handler->callback != 0) {
                result = ((WinCallback)handler->callback)(window, handler, input);
                handled = 1;
              }
              break;
            case WIN_LEAVE:
              if (outside != 0) {
                if (window->flags & WIN_ENTERED) {
                  window->flags &= ~WIN_ENTERED;
                  if (handler->callback != 0) {
                    result = ((WinCallback)handler->callback)(window, handler, input);
                    handled = 1;
                  }
                }
              }
              break;
            case WIN_ENTER:
              if (outside == 0) {
                if (!(window->flags & WIN_ENTERED)) {
                  window->flags |= WIN_ENTERED;
                  if (handler->callback != 0) {
                    result = ((WinCallback)handler->callback)(window, handler, input);
                    handled = 1;
                  }
                }
              }
              break;
            default:
              if (outside == 0) {
                if (handler->callback != 0) {
                  result = ((WinCallback)handler->callback)(window, handler, input);
                  handled = 1;
                }
              }
              break;
            }
            if (result != -1) {
              return result;
            }
          }
        }
      }
    }
    if (!(window->flags & WIN_DISABLED)) {
      if (window->flags & WIN_MODAL) {
        switch (event) {
        case WIN_DRAW:
        case WIN_IDLE:
          break;
        default:
          which = 2;
          break;
        }
      }
      if (result == -1 && (which & 2)) {
        if (window->child != 0) {
          result = newwins_dispatch(window->child, event, input, 3);
          if (result >= 0) {
            return result;
          }
        }
      }
    }
  }
  if (result == -1 && (which & 1)) {
    if (window->next != 0) {
      result = newwins_dispatch(window->next, event, input, 3);
      if (result >= 0) {
        return result;
      }
    }
  }
  if (which == 0) {
    if (handled == 0) {
      result = -2;
    }
  }
  return result;
}

/** @brief Sets up a window: links it in front of its parent's children and enters it in the window list, one layer below its parent.
 *  @param saves_background  nonzero: keep what is under the window and put it back when it goes
 *  @note [asm] DOS VA 0x1ae45, 332 bytes. */
int *newwins_window_init(NewwinsWindow *self, NewwinsWindow *parent, int left, int top, int right, int bottom, int saves_background)
{
  self->flags = 4;
  adminmnu_set_layer(self, (parent != 0) ? (parent->layer - 1) : -100);
  self->inner.left = left;
  self->inner.top = top;
  self->inner.right = right;
  self->inner.bottom = bottom;
  self->handler_count = 0;
  self->handlers = 0;
  self->events = 0;
  self->saved = 0;
  if (saves_background != 0) {
    self->flags |= 0x110;
  }
  g_window_list[g_managed_window_count++] = self;
  self->child = 0;
  self->next = 0;
  self->previous = 0;
  self->parent = parent;
  if (parent == 0) {
    self->rect.left = left;
    self->rect.top = top;
    self->rect.right = right;
    self->rect.bottom = bottom;
  }
  else {
    self->next = parent->child;
    if (self->next != 0) {
      self->next->previous = self;
    }
    parent->child = self;
    g_main_window_flags = g_main_window_flags | 0x40;
  }
  return (int *)self;
}

/** @brief Destroys a window and its children, unlinks it and puts its saved background back.
 *  @note [asm] DOS VA 0x1af91, 405 bytes. */
int *newwins_window_destroy(NewwinsWindow *window, int)
{
  int i;

  if ((NewwinsWindow *)&g_main_window != window) {
    for (i = 0; i < (int)g_managed_window_count; ++i) {
      if (g_window_list[i] == window) {
        g_window_list[i] = g_window_list[g_managed_window_count - 1];
        --g_managed_window_count;
        break;
      }
    }
    while (window->child != 0) {
      delete window->child;
    }
    if (window->previous != 0) {
      window->previous->next = window->next;
      if (window->next != 0) {
        window->next->previous = window->previous;
      }
    }
    else if (window->parent != 0) {
      window->parent->child = window->next;
      if (window->next != 0) {
        window->next->previous = 0;
      }
    }
    if (window->handlers != 0) {
      util_free(window->handlers);
    }
    g_main_window_flags |= 0x40;
    if ((window->flags & WIN_SAVES_BACKGROUND) && window->saved != 0) {
      if (window->saved->top < 0) {
        sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
      }
      newwins_restore_background((int)window, &window->saved->left);
      if (window->saved != 0) {
        util_free(window->saved);
      }
    }
  }
  return (int *)window;
}



/** Stack layout of the original background restore routine. */
struct WindowRestoreFrame {
  int clipped_bottom;
  int clipped_right;
  int left;
  int top;
  int right;
  int bottom;
  int source_x;
  int source_y;
  int saved_right;
  int saved_bottom;
  int span_width;
  int y;
};

/** @brief Copy the requested part of a saved background back into the drawing buffer.
 *  @note DOS VA 0x1b126, 404 bytes. */
void newwins_restore_saved(const WindowBackingStore *backing, const WindowRect *rect)
{
  WindowRestoreFrame frame;

  if (rect->right < backing->left) {
    return;
  }

  if (rect->left < backing->left) {
    frame.left = backing->left;
    frame.source_x = 0;
  }
  else {
    frame.left = rect->left;
    frame.source_x = rect->left - backing->left;
  }
  frame.saved_right = backing->left + backing->width - 1;
  if (rect->right < frame.saved_right) {
    frame.clipped_right = rect->right;
  }
  else {
    frame.clipped_right = frame.saved_right;
  }
  frame.right = frame.clipped_right;
  if (frame.left > frame.right) {
    return;
  }

  if (rect->top < backing->top) {
    frame.top = backing->top;
    frame.source_y = 0;
  }
  else {
    frame.top = rect->top;
    frame.source_y = rect->top - backing->top;
  }
  frame.saved_bottom = backing->top + backing->height - 1;
  if (rect->bottom < frame.saved_bottom) {
    frame.clipped_bottom = rect->bottom;
  }
  else {
    frame.clipped_bottom = frame.saved_bottom;
  }

  frame.bottom = frame.clipped_bottom;
  frame.span_width = frame.right - frame.left + 1;
  for (frame.y = frame.top; frame.y <= frame.bottom; ++frame.y) {
    memcpy((void *)((&g_screen_row_table)[frame.y] + frame.left),
           backing->pixels + frame.source_y * backing->width + frame.source_x, frame.span_width);
    frame.source_y++;
  }
}

/** @brief The list of all windows, in drawing order.
 *  @param count  set to their number
 *  @note DOS VA 0x1b2ba, 40 bytes. */
NewwinsWindow **newwins_window_list(undefined4,int *count)
{
  *count = g_managed_window_count;
  return g_window_list;
}

/** @brief Marks the windows that a change of one window uncovers, and those over them in turn.
 *  @param flags  WIN_* bits to set; 8 also restores their saved backgrounds
 *  @param rect   the changed part of the screen
 *  @param all    nonzero: do not skip the windows in front of a WIN_BEHIND window
 *  @note [asm] DOS VA 0x1b2e2, 694 bytes. */
void newwins_mark_overlapped(NewwinsWindow *window, unsigned flags, WindowRect *rect, int all)
{
  NewwinsWindow *other;
  int i;

  if ((window->events & 0x100) && !(window->flags & 0x200)) {
    for (i = 0; i < g_managed_window_count; ++i) {
      other = g_window_list[i];
      if ((NewwinsWindow *)&g_main_window != other) {
        if ((other->flags & flags) != flags) {
          if (all == 0) {
            if ((window->flags & 0x2000) && !(flags & 8)) {
              if (newwins_get_layer(window) < newwins_get_layer(other)) {
                continue;
              }
            }
          }
          if (window->flags & 0x400) {
            if (other->flags & 0x400) {
              continue;
            }
            if (newwins_get_layer(window) < newwins_get_layer(other)) {
              continue;
            }
          }
          else if ((other->flags & 0x400) && newwins_get_layer(window) < newwins_get_layer(other)) {
            continue;
          }
          if (rect->right < other->rect.left || rect->left > other->rect.right || rect->bottom < other->rect.top ||
              rect->top > other->rect.bottom) {
            continue;
          }
          if (flags & 8) {
            if ((other->flags & WIN_SAVES_BACKGROUND) && other->saved != 0) {
              WindowRect overlap;
              int left;
              int top;
              int right;
              int bottom;

              left = other->saved->left;
              right = other->saved->width + left - 1;
              top = other->saved->top;
              bottom = other->saved->height + top - 1;
              overlap.left = rect->left < left ? left : rect->left;
              overlap.top = rect->top < top ? top : rect->top;
              overlap.right = rect->right > right ? right : rect->right;
              overlap.bottom = rect->bottom > bottom ? bottom : rect->bottom;
              newwins_restore_saved(other->saved, &overlap);
            }
          }
          if ((other->events & 0x100) && !(other->flags & 0x200)) {
            other->flags |= flags & ~8;
            newwins_mark_overlapped(other, flags & ~8, &other->rect, 0);
          }
        }
      }
    }
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1b598, 69 bytes. */
int newwins_compare_order(undefined4 *param_1,undefined4 *param_2)

{
  int a;
  int b;

  a = *param_1;
  b = *param_2;
  return newwins_get_layer((NewwinsWindow *)b) - newwins_get_layer((NewwinsWindow *)a);
}

/** @brief Sorts a table of pointers in place (used on the window list, by layer).
 *  @param compare  greater than 0 when its first argument (a pointer to an entry) belongs after the second
 *  @note [asm] DOS VA 0x1b5dd, 196 bytes. */
void newwins_sort(undefined4 *table, unsigned count, undefined4 size, code *compare)
{
  unsigned i;
  unsigned j;
  int moved;
  undefined4 *first;
  undefined4 *second;
  undefined4 *entry;
  undefined4 saved;

  moved = 0;
  i = 0;
  first = table;
  while (i < count) {
    j = i + 1;
    second = first + 1;
    for (; j < count; ++j, ++second) {
      if ((*compare)(first, second) > 0) {
        saved = *first;
        for (entry = first; entry < second; entry++) {
          *entry = entry[1];
        }
        *entry = saved;
        moved = 1;
      }
    }
    if (moved == 0) {
      i++;
      first++;
    }
    else {
      moved = 0;
    }
  }
}

/** @brief Restores a window's saved background rectangle, updates screen bounds, and optionally frees the backing store.
 *  @note [asm] DOS VA 0x1b6a1, 230 bytes. */
void newwins_restore_background(int param_1,short *param_2)
{
  WindowRect rect;
  short y1;
  short x2;
  short y2;
  short x1;

  x1 = param_2[0];
  x2 = param_2[0] + param_2[2] - 1;
  y1 = param_2[1];
  y2 = param_2[1] + param_2[3] - 1;
  if (y1 < 0) {
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  }
  rect.left = x1;
  rect.top = y1;
  rect.right = x2;
  rect.bottom = y2;
  newwins_mark_overlapped(param_1, 4, (int *)&rect, 0);
  newwins_restore_saved(*(WindowBackingStore **)(param_1 + 0x34), &rect);
  awayteam_update_span_bounds(x1, y1, x2, y2);
  if ((*(unsigned *)(param_1 + 0x14) & 0x20) != 0) {
    util_free(*(Menu **)(param_1 + 0x34));
    *(undefined4 *)(param_1 + 0x34) = 0;
  }
}

/** Update managed window bounds, saved backgrounds, and paint events.
 *  @note DOS VA 0x1b787, 1635 bytes. */
void newwins_refresh_and_paint(int *result)
{
  NewwinsWindow *capture_window;
  int width;
  int height;
  int needed_bytes;
  int dirty_below;
  unsigned long repaint_mask;
  int below;
  WindowRect *bounds;
  NewwinsWindow *window;
  NewwinsWindow *occluder;
  int index;
  int old_left;
  int old_top;

  for (index = 0; index < (int)g_managed_window_count; ++index) {
    window = g_window_list[index];
    if ((NewwinsWindow *)&g_main_window != window) {
      window->rect.left = window->parent->rect.left + window->inner.left;
      window->rect.top = window->parent->rect.top + window->inner.top;
      window->rect.right = window->parent->rect.left + window->inner.right;
      window->rect.bottom = window->parent->rect.top + window->inner.bottom;
    }
  }
  if ((((NewwinsWindow *)&g_main_window)->flags & 0x4000)) {
    newwins_sort(&DAT_0018a644, g_managed_window_count, 4, newwins_compare_order);
    g_main_window_flags &= 0xbf;
  }

  /* Suppress paint requests for windows that are fully covered. */
  occluder = 0;
  for (index = 0; index < (int)g_managed_window_count; ++index) {
    window = g_window_list[index];
    if ((window->flags & 0x200) == 0) {
      if ((window->flags & 0x10) != 0) {
        newwins_mark_overlapped(window, 10, &window->rect, 0);
        if ((window->flags & 0x2000) != 0) {
          occluder = window;
          for (below = index - 1; below >= 0; below--) {
            bounds = &g_window_list[below]->rect;
            if (bounds->left >= window->rect.left && bounds->right <= window->rect.right &&
                bounds->top >= window->rect.top && bounds->bottom <= window->rect.bottom) {
              g_window_list[below]->flags &= ~6;
            }
          }
        }
      }
      else if ((window->flags & 6) != 0) {
        if ((window->flags & 0x2000) != 0) {
          occluder = window;
          for (dirty_below = index - 1; dirty_below >= 0; dirty_below--) {
            bounds = &g_window_list[dirty_below]->rect;
            if (bounds->left >= window->rect.left && bounds->right <= window->rect.right &&
                bounds->top >= window->rect.top && bounds->bottom <= window->rect.bottom) {
              repaint_mask = 6;
              if (window->saved != 0) {
                repaint_mask |= 8;
              }
              g_window_list[dirty_below]->flags &= ~repaint_mask;
            }
          }
        }
        if (occluder != 0) {
          bounds = &window->rect;
          if (bounds->left >= occluder->rect.left && bounds->right <= occluder->rect.right &&
              bounds->top >= occluder->rect.top && bounds->bottom <= occluder->rect.bottom) {
          }
          else {
            newwins_mark_overlapped(window, 10, &window->rect, 0);
          }
        }
        else {
          newwins_mark_overlapped(window, 10, &window->rect, 0);
        }
      }
    }
  }

  /* Restore saved pixels before capturing the new window positions. */
  for (index = 0; index < (int)g_managed_window_count; ++index) {
    window = g_window_list[index];
    if ((window->flags & 0x108) == 0x108) {
      if (window->saved != 0) {
        newwins_restore_background((int)window, &window->saved->left);
      }
    }
  }
  for (index = 0; index < (int)g_managed_window_count; ++index) {
    window = g_window_list[index];
    if ((window->flags & 0x310) == 0x110) {
      width = ((int)window->rect.right - window->rect.left) + 1;
      height = ((int)window->rect.bottom - window->rect.top) + 1;
      if (width + height > 2) {
        needed_bytes = width * height + 0xf;
        if (window->saved != 0) {
          old_left = -1;
          old_top = -1;
          if (window->saved->capacity < needed_bytes) {
            util_free(window->saved);
            window->saved = (WindowBackingStore *)util_alloc_zeroed_b(needed_bytes, "..\\lib\\newwins.cpp", 0x2e5);
            window->saved->width = 0;
          }
          else {
            old_left = (int)window->saved->left;
            old_top = (int)window->saved->top;
            needed_bytes = window->saved->capacity;
          }
        }
        else {
          window->saved = (WindowBackingStore *)util_alloc_zeroed_b(needed_bytes, "..\\lib\\newwins.cpp", 0x2f1);
          window->saved->width = 0;
        }
        window->saved->left = window->rect.left;
        window->saved->top = window->rect.top;
        window->saved->capacity = needed_bytes;
        if ((int)window->saved->left != old_left ||
            (int)window->saved->top != old_top ||
            (int)window->saved->width != width ||
            (int)window->saved->height != height) {
          capture_window = window;
          awayteam_330b6((int)window->saved->left,
                         (int)window->saved->top,
                         (int)(short)width, (int)(short)height, window->saved->pixels, 0);
          window->saved->width = (short)width;
          window->saved->height = (short)height;
        }
      }
    }
  }

  /* Dispatch paint events until a window supplies a mode result. */
  for (index = 0; index < (int)g_managed_window_count; ++index) {
    window = g_window_list[index];
    if ((window->flags & 6) != 0 && (window->flags & 0x200) == 0) {
      if (window->rect.right > window->rect.left && window->rect.bottom > window->rect.top) {
        *result = newwins_dispatch(window, WIN_DRAW, 0, 0);
        if (*result >= 0) {
          return;
        }
        if ((window->flags & 4) != 0 && *result != -2) {
          awayteam_update_span_bounds(window->rect.left, window->rect.top, window->rect.right, window->rect.bottom);
        }
      }
    }
    window->flags &= ~0x3e;
  }
}

/** @brief Forgets the saved background of every window, after the whole screen changed, and has them drawn again.
 *  @note [asm] Mac TrekGame.ppc: 0x18ba74; DOS VA 0x1bdea, 99 bytes. */
void newwins_discard_backgrounds(undefined4)
{
  int i;
  NewwinsWindow *window;

  for (i = 0; i < g_managed_window_count; ++i) {
    window = g_window_list[i];
    if (window->saved != 0) {
      util_free(window->saved);
      window->saved = 0;
      window->flags |= 0x14;
    }
  }
}

extern MousePollState window_mouse;             /* DOS 0x18aac0 */
extern MousePollState window_previous_mouse;    /* DOS 0x18aa90 */
extern int window_left_presses;                        /* DOS 0x18aae0 */
extern int window_left_releases;                       /* DOS 0x18aae4 */
extern int window_right_presses;                       /* DOS 0x18aae8 */
extern int window_right_releases;                      /* DOS 0x18aaec */


/** One entry of a window's item table (0x14 bytes, copied whole). */
struct WinItem {
  signed char kind; /**< item kind: bit index into the window's kind mask */
  char pad[3];
  int key;          /**< id the item is looked up by */
  int data[3];      /**< item payload */
};
#define WIN_ITEM(w,i) (*(WinItem *)(*(int *)((w) + 0x30) + (i) * 0x14)) /**< entry i of the window's item table */

/** Run the window input loop or refresh sprites, as selected by the caller's mode.
 *  @note DOS VA 0x1be4d, 2029 bytes. */
int newwins_run_window_events(undefined4 context, int mode)
{
  int post_update_result;
  int *key_event;
  MousePollState keyboard_click;
  NewwinsWindow *window;
  int window_index;
  int result;
  int pending_mode;
  unsigned int finish_mode;
  int repeat_click;
  unsigned int saved_sprite_mode;

  result = -1;
  pending_mode = mode;
  finish_mode = 1;
  repeat_click = 0;
  saved_sprite_mode = g_window_sprite_mode;
  switch (pending_mode) {
  case 0:
    g_window_sprite_mode = 1;
    break;
  case 5:
    g_window_sprite_mode = 1;
    pending_mode = 0;
    break;
  case 7:
    pending_mode = 0;
    g_window_sprite_mode = 4;
    break;
  case 9:
    pending_mode = 0;
    mode = 0;
    g_window_sprite_mode = 6;
    break;
  case 1:
    g_window_sprite_mode = 0;
    mouse_wait_release(&window_mouse);
    mouse_poll(&window_mouse);
    window_mouse.x = (unsigned int)-1;
    window_mouse.y = (unsigned int)-1;
    break;
  case 6:
    g_window_sprite_mode = 0;
    finish_mode = 0;
    mouse_wait_release(&window_mouse);
    mouse_poll(&window_mouse);
    window_mouse.x = (unsigned int)-1;
    window_mouse.y = (unsigned int)-1;
    break;
  case 2:
    g_window_sprite_mode = 1;
    mouse_wait_release(&window_mouse);
    mouse_poll(&window_mouse);
    break;
  case 3:
    g_window_sprite_mode = 1;
    sprite_update_all(&g_sprite_list,g_window_sprite_mode);
    for (window_index = 0; window_index < g_managed_window_count; ++window_index) {
      window = g_window_list[window_index];
      if ((NewwinsWindow *)&g_main_window != window) {
        window->rect.left = window->parent->rect.left + window->inner.left;
        window->rect.top = window->parent->rect.top + window->inner.top;
        window->rect.right = window->parent->rect.left + window->inner.right;
        window->rect.bottom = window->parent->rect.top + window->inner.bottom;
      }
    }
    g_window_sprite_mode = saved_sprite_mode;
    return result;
  case 4:
    g_window_sprite_mode = 3;
    finish_mode = 3;
    pending_mode = 0;
    mode = 0;
    break;
  case 8:
    g_window_sprite_mode = 0;
    finish_mode = 0;
    pending_mode = 0;
    mode = 0;
    break;
  }

dispatch_events:
  if (pending_mode == 0) goto finish_dispatch;
  if (g_window_events_busy == 0) {
    sprite_update_all(&g_sprite_list,g_window_sprite_mode);
    newwins_refresh_and_paint(&result);
    sprite_2769f();
    if (result < 0) {
      if (g_talk_tick) {
        result = (*g_talk_tick)(context, 0, 0);
        if (result >= 0) goto finish_dispatch;
      }
    }
  }
  awayteam_pump(1);
  result = newwins_dispatch((NewwinsWindow *)&g_main_window,WIN_POLL,&pending_mode,3);
  if (result >= 0 || result == -3) goto finish_dispatch;
  /* Preserve the last position before polling and draining button events. */
  window_previous_mouse = window_mouse;
  mouse_poll(&window_mouse);
  if (repeat_click != 0) {
    repeat_click = 0;
    if (window_left_releases != 0) {
      --window_left_releases;
    }
    else {
      ++window_left_presses;
    }
  }
  while (window_left_presses > 0 || window_left_releases > 0) {
    if (g_window_events_busy == 0) {
      if (window_left_presses > 0) {
        result = newwins_dispatch((NewwinsWindow *)&g_main_window,WIN_PRESS,&window_mouse,3);
        if (result >= 0 || result == -3) goto after_left_button;
        if (result == -4) {
          repeat_click = 1;
        }
        else if (result == -5) {
          int suppressed_presses = window_left_presses - 1;
          window_left_presses = window_left_presses - suppressed_presses;
          window_left_releases = window_left_releases - suppressed_presses;
          if (window_left_releases < 0) {
            window_left_releases = 0;
          }
        }
        --window_left_presses;
      }
    }
    else {
      window_left_presses = 0;
    }
    if (0 < window_left_releases) {
      result = newwins_dispatch((NewwinsWindow *)&g_main_window,WIN_RELEASE,&window_mouse,3);
      if (result >= 0 || result == -3) goto after_left_button;
      --window_left_releases;
      repeat_click = 0;
    }
    if ((g_window_events_busy == 0) && (result < 0)) {
      sprite_update_all(&g_sprite_list,g_window_sprite_mode);
    }
    newwins_refresh_and_paint(&result);
    sounds_service();
  }
after_left_button:
  if (result >= 0 || result == -3) goto finish_dispatch;
  while (window_right_presses > 0 || window_right_releases > 0) {
    if (0 < window_right_presses) {
      result = newwins_dispatch((NewwinsWindow *)&g_main_window,WIN_RIGHT_PRESS,&window_mouse,3);
      if (result >= 0 || result == -3) goto after_right_button;
      --window_right_presses;
    }
    if (0 < window_right_releases) {
      result = newwins_dispatch((NewwinsWindow *)&g_main_window,WIN_RIGHT_RELEASE,&window_mouse,3);
      if (result >= 0 || result == -3) goto after_right_button;
      --window_right_releases;
    }
    if ((g_window_events_busy == 0) && (result < 0)) {
      sprite_update_all(&g_sprite_list,g_window_sprite_mode);
    }
    newwins_refresh_and_paint(&result);
    sounds_service();
  }
after_right_button:
  if (result >= 0 || result == -3) goto finish_dispatch;
  if (window_mouse.x != window_previous_mouse.x || window_mouse.y != window_previous_mouse.y) {
    if (g_window_events_busy == 0) {
      newwins_dispatch((NewwinsWindow *)&g_main_window,WIN_LEAVE,&window_mouse,3);
      newwins_dispatch((NewwinsWindow *)&g_main_window,WIN_ENTER,&window_mouse,3);
    }
    result = newwins_dispatch((NewwinsWindow *)&g_main_window,window_mouse.buttons == 0 ? WIN_MOVE : WIN_DRAG,&window_mouse,3);
    if (result >= 0 || result == -3) goto finish_dispatch;
  }
  if (g_window_events_busy == 0) {
    key_event = (int *)key_read_struct();
    if (key_event[2] == 0x3b00) {
    }
    if (*key_event > 0 || key_event[2] != 0) {
      if ((g_window_last_key != *key_event) || (0x48 < runtime_b595a(g_window_last_key - g_game_clock))) {
        g_window_last_key = g_game_clock;
        result = newwins_dispatch((NewwinsWindow *)&g_main_window,WIN_KEY,key_event,3);
        if (result >= 0 || result == -3) goto finish_dispatch;
        /* Enter activates the focused control using synthetic press and release events. */
        if (*key_event == 0xd) {
          keyboard_click = window_mouse;
          keyboard_click.buttons = 0;
          result = newwins_dispatch((NewwinsWindow *)&g_main_window,WIN_PRESS,&keyboard_click,3);
          if (result >= 0 || result == -3) goto finish_dispatch;
          result = newwins_dispatch((NewwinsWindow *)&g_main_window,WIN_RELEASE,&keyboard_click,3);
          if (result >= 0 || result == -3) goto finish_dispatch;
        }
      }
    }
    else {
      g_window_last_key = 0;
    }
  }
  goto dispatch_events;

finish_dispatch:
  if (g_window_events_busy == 0) {
    sprite_update_all(&g_sprite_list,pending_mode == 1 ? 2 : finish_mode);
    if ((result < 0) && (((mode == 0 || (mode == 1)) || (mode == 5)))) {
      post_update_result = -1;
      newwins_refresh_and_paint(&post_update_result);
      if ((post_update_result >= 0) && (result < 0)) {
        result = post_update_result;
      }
      if (mode != 5) {
        sprite_2769f();
      }
    }
    sounds_service();
  }
  g_window_sprite_mode = saved_sprite_mode;
  return result;
}

undefined4 newwins_add_item(int param_1,byte *param_2)

{
  Menu *self;
  void *dst;

  self = *(Menu **)(param_1 + 0x30);
  dst = util_alloc_zeroed_b((*(int *)(param_1 + 0x28) + 1) * 0x14,"..\\lib\\newwins.cpp",0x44d);
  if (self != (Menu *)0x0) {
    if (*(int *)(param_1 + 0x28) != 0) {
      memcpy(dst,self,*(int *)(param_1 + 0x28) * 0x14);
    }
    util_free(self);
  }
  g_window_item_count = g_window_item_count + 1;
  ((WinItem *)param_2)->key = g_window_item_count;
  *(WinItem *)((int)dst + *(int *)(param_1 + 0x28) * 0x14) = *(WinItem *)param_2;
  *(void **)(param_1 + 0x30) = dst;
  *(uint *)(param_1 + 0x2c) |= 1 << ((WinItem *)param_2)->kind;
  *(int *)(param_1 + 0x28) = *(int *)(param_1 + 0x28) + 1;
  return ((WinItem *)param_2)->key;
}

/** @brief Removes an event handler from a window.
 *  @param id  what newwins_add_item returned
 *  @note Mac TrekGame.ppc: 0x18c4d4.
 *  @note DOS VA 0x1c6fc, 185 bytes. */
void newwins_remove_item(NewwinsWindow *window, int id)
{
  int i;
  unsigned events;

  for (i = 0; i < window->handler_count; ++i) {
    if (window->handlers[i].id == id) {
      if (window->handler_count - 1 != i) {
        window->handlers[i] = window->handlers[window->handler_count - 1];
      }
      --window->handler_count;
      break;
    }
  }
  events = 0;
  for (i = 0; i < window->handler_count; ++i) {
    events |= 1 << window->handlers[i].event;
  }
  window->events = events;
}

/** @brief Paints a button window using its disabled, pressed, or normal sprite.
 *  @note [asm] DOS VA 0x1c7b5, 212 bytes. */
undefined4 newwins_button_draw(int param_1,undefined4 param_2,int param_3)
{
  int local_18;
  int local_14;

  local_18 = param_1;
  local_14 = 0;
  if ((*(unsigned *)(local_18 + 0x15) & 0x10) != 0) {
    local_14 = *(int *)(local_18 + 0x40);
  }
  else {
    local_14 = (*(int *)(local_18 + 0x44) != 0) ? *(int *)(local_18 + 0x3c) : *(int *)(local_18 + 0x38);
  }
  if (local_14 != 0) {
    screen_draw_transparent(*(int *)(local_18 + 0x1e) >> 0x10,*(int *)(local_18 + 0x20) >> 0x10,local_14);
  }
  awayteam_update_span_bounds (*(int *)(local_18 + 0x1e) >> 0x10,*(int *)(local_18 + 0x20) >> 0x10, *(int *)(local_18 + 0x22) >> 0x10,*(int *)(local_18 + 0x24) >> 0x10);
  if (((*(unsigned *)(local_18 + 0x15) & 0x10) == 0) && (param_3 != 0)) {
    *(byte *)(local_18 + 0x14) |= 4;
    sprite_2769f();
  }
  return 0xffffffff;
}

/** @brief Handles a button press: draws pressed state, invokes callback, and resets if negative.
 *  @note [asm] DOS VA 0x1c889, 142 bytes. */
int newwins_button_press(int param_1,int param_2,undefined4 param_3)
{
  int self;
  code *cb;
  int iVar1;

  self = param_1;
  *(undefined4 *)(self + 0x44) = 1;
  newwins_button_draw(param_1,param_2,param_1);
  cpputils_delay(1);
  cb = *(code **)(param_2 + 0xc);
  iVar1 = (*cb)(param_1,param_2,param_3);
  *(undefined4 *)(self + 0x44) = 0;
  if (iVar1 < 0) {
    newwins_button_draw(param_1,param_2,0);
  }
  return iVar1;
}

/** @brief Pushes or pops the hover cursor when entering/leaving a button window.
 *  @note [asm] DOS VA 0x1c917, 66 bytes. */
undefined4 newwins_button_hover(undefined4 param_1,int param_2,int param_3)
{
  int ev;

  ev = param_3;
  if (*(int *)(param_2 + 0xc) == 0) {
    awaycurs_cursor_stack(1);
  }
  else {
    awaycurs_cursor_stack(0);
  }
  return 0xffffffff;
}

/** @brief Constructs a button window with normal/pressed/disabled sprites and click/hover handlers.
 *  @note [asm] Mac TrekGame.ppc: 0x18c788; DOS VA 0x1c959, 260 bytes. */
int * newwins_button_init(int *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                  undefined4 param_5,undefined4 param_6,int param_7,int param_8,int param_9,
                  undefined4 param_10)
{
  WinHandler handler;
  int **self_ref;

  param_1 = newwins_window_init(param_1,param_2,param_3,param_4,param_5,param_6,0);
  self_ref = &param_1;
  param_1[0xe] = param_7;
  param_1[0xf] = param_8;
  param_1[0x10] = param_9;
  param_1[0x11] = 0;
  param_1[0x12] = awaycurs_cursor_stack(0xffffffff);
  handler.event = WIN_DRAW;
  handler.arg = (long)param_1;
  handler.callback = (void *)newwins_button_draw;
  newwins_add_item(param_1, &handler);
  handler.event = WIN_PRESS;
  handler.arg = param_10;
  handler.callback = (void *)newwins_button_press;
  newwins_add_item(param_1, &handler);
  handler.event = WIN_ENTER;
  handler.arg = 0;
  handler.callback = (void *)newwins_button_hover;
  newwins_add_item(param_1, &handler);
  handler.event = WIN_LEAVE;
  handler.arg = 1;
  handler.callback = (void *)newwins_button_hover;
  newwins_add_item(param_1, &handler);
  return param_1;
}

/** @brief Exchanges the images of a button for others; 0 leaves one as it is.
 *  @note Mac TrekGame.ppc: 0x18c8ac.
 *  @note DOS VA 0x1ca5d, 121 bytes. */
void newwins_button_swap_images(NewwinsButton *button, void **up, void **down, void **off)
{
  void *old;

  if (up != 0) {
    old = button->up;
    button->up = *up;
    *up = old;
  }
  if (down != 0) {
    old = button->down;
    button->down = *down;
    *down = old;
  }
  if (off != 0) {
    old = button->off;
    button->off = *off;
    *off = old;
  }
}

/** @brief Destroys a button window after restoring the cursor stack to its saved depth.
 *  @note [asm] DOS VA 0x1cad6, 77 bytes. */
int * newwins_button_destroy(int param_1,undefined4 param_2)
{
  while (awaycurs_cursor_stack(0xffffffff) > *(int *)(param_1 + 0x48)) {
    awaycurs_cursor_stack(0);
  }
  param_1 = (int)newwins_window_destroy(param_1, 1);
  return (int *)param_1;
}

/** @brief The sprite file of a portrait or icon id, "deficon.spr" when icon.map does not have it.
 *  @note [asm] Mac TrekGame.ppc: 0x18c984; DOS VA 0x1cb23, 97 bytes. */
char *newwins_icon_file(int id)
{
  int i;

  for (i = 0; i < g_icon_count; ++i) {
    if (g_icon_map[i].id == id) {
      return g_icon_map[i].file;
    }
  }
  return "deficon.spr";
}

/** @brief Constructs a themed modal dialog window with default font metrics and saves the game clock.
 *  @note [asm] DOS VA 0x1cb84, 276 bytes. */
int * newwins_frame_init(int *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                  int param_5)
{
  int **self_ref;

  param_1 = newwins_window_init(param_1,param_2,param_3,param_4,param_3,param_4,1);
  self_ref = &param_1;
  param_1[0x16] = 2;
  param_1[0x17] = 8;
  param_1[0x18] = 0x10;
  param_1[0x19] = 0;
  param_1[0x1a] = 0;
  param_1[0x1b] = 0;
  param_1[0x1c] = 0;
  param_1[0x10] = -1;
  param_1[0x11] = -1;
  param_1[0x1d] = param_1[0x18] / 4;
  *(short *)(param_1 + 0x1e) = (short)param_3;
  *(short *)((char *)param_1 + 0x7a) = (short)param_4;
  *(short *)(param_1 + 0x1f) = (short)param_3;
  *(short *)((char *)param_1 + 0x7e) = (short)param_4;
  param_1[0x14] = param_5;
  adminmnu_set_layer(param_1,0xfffff830);
  *(byte *)((char *)param_1 + 0x15) |= 0x28;
  param_1[0x20] = g_game_clock;
  return param_1;
}

/** @brief Destroys a modal dialog frame, restoring the game clock and advancing paused sprites.
 *  @note [asm] DOS VA 0x1cc98, 133 bytes. */
int * newwins_frame_destroy(int param_1,undefined4 param_2)
{
  int iVar1;

  *(byte *)(param_1 + 0x15) &= 0xdf;
  newwins_mark_overlapped(param_1,4,param_1 + 0x20,1);
  iVar1 = g_game_clock - *(int *)(param_1 + 0x80);
  g_game_clock = *(undefined4 *)(param_1 + 0x80);
  do {
  } while (key_read() != 0);
  sprite_shift_clock(&g_sprite_list,iVar1);
  param_1 = (int)newwins_window_destroy(param_1,1);
  return (int *)param_1;
}



#define BORDER_COORD(window, edge) (*(int *)((char *)&(window)->edge - 2) >> 16)
#define BORDER_SIZE(field) (*(int *)((char *)&(field) - 3) >> 24)

/** Fills a window and tiles its four edges and corners from the border theme.
 *  @note DOS VA 0x1cd1d, 1086 bytes.
 */
int newwins_draw_themed_frame(NewwinsWindow *window)
{
  FramedWindow *record;
  int position;
  int end;
  WindowBorderTheme *theme;
  record = (FramedWindow *)window;
  theme = record->theme;

  cpputils_fill_rect(window->rect.left + theme->left.width,
                    window->rect.top + theme->top.height,
                    window->rect.right - theme->right.width,
                    window->rect.bottom - theme->bottom.height, 0x80);
  awayteam_set_dat_1041b0(0xd);

  end = window->rect.right - theme->right.width -
              theme->top.width / 2 + 1;
  for (position = window->rect.left + theme->left.width +
                        theme->top.width / 2;
       position <= end; position += theme->top.width) {
    screen_draw_image_clipped(position, theme->top.height / 2 + window->rect.top,
                   resmgr_entry_ptr(g_dialog_images, theme->top.sprite));
    screen_draw_image_clipped(position, window->rect.bottom - theme->bottom.height / 2 + 1,
                   resmgr_entry_ptr(g_dialog_images, theme->bottom.sprite));
  }

  end = window->rect.bottom - theme->bottom.height -
              theme->left.height / 2 + 1;
  for (position = window->rect.top + theme->top.height +
                        theme->left.height / 2;
       position <= end; position += theme->left.height) {
    screen_draw_image_clipped(theme->left.width / 2 + window->rect.left, position,
                   resmgr_entry_ptr(g_dialog_images, theme->left.sprite));
    screen_draw_image_clipped(window->rect.right - theme->right.width / 2 + 1, position,
                   resmgr_entry_ptr(g_dialog_images, theme->right.sprite));
  }

  screen_draw_image_clipped(theme->upper_left.width / 2 + window->rect.left,
                 theme->upper_left.height / 2 + window->rect.top,
                 resmgr_entry_ptr(g_dialog_images, theme->upper_left.sprite));
  screen_draw_image_clipped(window->rect.right - theme->upper_right.width / 2 + 1,
                 theme->upper_right.height / 2 + window->rect.top,
                 resmgr_entry_ptr(g_dialog_images, theme->upper_right.sprite));
  screen_draw_image_clipped(theme->lower_left.width / 2 + window->rect.left,
                 window->rect.bottom - theme->lower_left.height / 2,
                 resmgr_entry_ptr(g_dialog_images, theme->lower_left.sprite));
  screen_draw_image_clipped(window->rect.right - theme->lower_right.width / 2 + 1,
                 window->rect.bottom - theme->lower_right.height / 2,
                 resmgr_entry_ptr(g_dialog_images, theme->lower_right.sprite));

  awayteam_update_span_bounds(window->rect.left, window->rect.top,
                             window->rect.right, window->rect.bottom);
  return -1;
}

#undef BORDER_COORD
#undef BORDER_SIZE

/** @brief Updates the XOR drag outline while dragging a themed window across the screen.
 *  @note [asm] DOS VA 0x1d15b, 478 bytes. */
undefined4 newwins_frame_drag(undefined4 param_1,int param_2,int param_3)
{
  int local_20;
  int ev;
  int local_18;
  int local_14;

  local_20 = *(int *)(param_2 + 0xc);
  ev = param_3;
  local_18 = *(int *)(ev + 0xc) - *(int *)(local_20 + 0x40);
  local_14 = *(int *)(ev + 0x10) - *(int *)(local_20 + 0x44);
  if ((*(int *)(local_20 + 0x22) >> 0x10) + local_18 + (*(int *)(local_20 + 0x7a) >> 0x10) >= (int)g_screen_width) {
    local_18 = (((int)g_screen_width - (*(int *)(local_20 + 0x22) >> 0x10)) - (*(int *)(local_20 + 0x7a) >> 0x10)) - 1;
  }
  else if ((*(int *)(local_20 + 0x1e) >> 0x10) + local_18 + (*(int *)(local_20 + 0x76) >> 0x10) < 0) {
    local_18 = -((*(int *)(local_20 + 0x1e) >> 0x10) + (*(int *)(local_20 + 0x76) >> 0x10));
  }
  if ((*(int *)(local_20 + 0x24) >> 0x10) + local_14 + (*(int *)(local_20 + 0x7c) >> 0x10) >= (int)g_screen_height) {
    local_14 = (((int)g_screen_height - (*(int *)(local_20 + 0x24) >> 0x10)) - (*(int *)(local_20 + 0x7c) >> 0x10)) - 1;
  }
  else if ((*(int *)(local_20 + 0x20) >> 0x10) + local_14 + (*(int *)(local_20 + 0x78) >> 0x10) < 0) {
    local_14 = -((*(int *)(local_20 + 0x20) >> 0x10) + (*(int *)(local_20 + 0x78) >> 0x10));
  }
  awayteam_34050((*(int *)(local_20 + 0x1e) >> 0x10) + *(int *)(local_20 + 0x48), (*(int *)(local_20 + 0x20) >> 0x10) + *(int *)(local_20 + 0x4c), (*(int *)(local_20 + 0x22) >> 0x10) + *(int *)(local_20 + 0x48), (*(int *)(local_20 + 0x24) >> 0x10) + *(int *)(local_20 + 0x4c));
  *(int *)(local_20 + 0x48) = local_18;
  *(int *)(local_20 + 0x4c) = local_14;
  awayteam_34050((*(int *)(local_20 + 0x1e) >> 0x10) + *(int *)(local_20 + 0x48), (*(int *)(local_20 + 0x20) >> 0x10) + *(int *)(local_20 + 0x4c), (*(int *)(local_20 + 0x22) >> 0x10) + *(int *)(local_20 + 0x48), (*(int *)(local_20 + 0x24) >> 0x10) + *(int *)(local_20 + 0x4c));
  return 0xfffffffe;
}

/** @brief The mouse button released while a frame is dragged: moves the window to where the outline is.
 *  @note [asm] DOS VA 0x1d339, 328 bytes. */
int newwins_frame_drop(NewwinsWindow *, WinHandler *handler, WinInput *input)
{
  FramedWindow *frame;
  unsigned long flags;
  NewwinsWindow *child;

  frame = (FramedWindow *)handler->arg;
  newwins_remove_item((NewwinsWindow *)&g_main_window, frame->drag_handler);
  newwins_remove_item((NewwinsWindow *)&g_main_window, frame->drop_handler);
  frame->flags |= 0x1c;
  flags = frame->flags;
  frame->flags &= ~0x2000;
  newwins_mark_overlapped(frame, 4, &frame->rect, 1);
  frame->flags = flags;
  child = (NewwinsWindow *)newwins_get_child(frame);
  while (child != 0) {
    child->flags |= 0x1c;
    child = (NewwinsWindow *)newwins_get_next(child);
  }
  awayteam_34050(frame->rect.left + frame->drag_dx, frame->rect.top + frame->drag_dy, frame->rect.right + frame->drag_dx,
                 frame->rect.bottom + frame->drag_dy);
  frame->inner.left += frame->drag_dx;
  frame->inner.top += frame->drag_dy;
  frame->inner.right += frame->drag_dx;
  frame->inner.bottom += frame->drag_dy;
  g_window_events_busy = 0;
  mouse_state_show(input);
  return -2;
}

/** @brief The mouse pressed on a frame's border: draws the outline and has the main window follow the mouse until it is released.
 *  @note [asm] DOS VA 0x1d481, 244 bytes. */
int newwins_frame_grab(NewwinsWindow *, WinHandler *handler, WinInput *input)
{
  WinHandler drag;
  WinInput *mouse;
  FramedWindow *frame;

  mouse = input;
  frame = (FramedWindow *)handler->arg;
  drag.event = WIN_DRAG;
  drag.arg = (long)frame;
  drag.callback = (void *)newwins_frame_drag;
  frame->drag_handler = newwins_add_item(&g_main_window, &drag);
  drag.event = WIN_RELEASE;
  drag.arg = (long)frame;
  drag.callback = (void *)newwins_frame_drop;
  frame->drop_handler = newwins_add_item(&g_main_window, &drag);
  frame->drag_x = mouse->x;
  frame->drag_y = mouse->y;
  mouse_state_hide(mouse);
  awayteam_34050(frame->rect.left, frame->rect.top, frame->rect.right, frame->rect.bottom);
  frame->drag_dx = 0;
  frame->drag_dy = 0;
  g_window_events_busy = 1;
  return -2;
}

/** @brief Handles a popup/dialog item click, waiting for button release if pressed.
 *  @note [asm] DOS VA 0x1d575, 86 bytes. */
undefined4 newwins_return_arg(undefined4 param_1,int param_2,int param_3)
{
  int ev;

  ev = param_3;
  if (*(int *)(ev + 0x1c) != 0) {
    while (g_dialog_done == 0) {
      mouse_poll(&g_dialog_mouse);
      sounds_service();
    }
    g_dialog_done = 0;
  }
  return *(undefined4 *)(param_2 + 0xc);
}

/** @brief Gives a framed window its border: rounds its size up to whole border tiles and adds four edge windows that drag it.
 *  @param width,height  the size inside the border, in and out
 *  @note [asm] DOS VA 0x1d5cb, 847 bytes. */
void newwins_frame_build(FramedWindow *window, int *width, int *height, WindowBorderTheme *theme)
{
  WinHandler handler;
  NewwinsWindow *box;
  NewwinsWindow *edge;

  box = window;
  *width = ((*width + window->left_margin + window->right_margin + (theme->top.width - 1)) / theme->top.width) * theme->top.width;
  *height = ((*height + window->top_margin + window->bottom_margin + (theme->left.height - 1)) / theme->left.height) * theme->left.height;
  handler.event = WIN_DRAW;
  handler.arg = 0;
  handler.callback = (void *)newwins_draw_themed_frame;
  newwins_add_item(box, &handler);
  handler.event = WIN_PRESS;
  handler.callback = (void *)newwins_frame_grab;
  handler.arg = (long)window;
  edge = new ("..\\lib\\newwins.cpp", 0x632) NewwinsWindow(box, 0, 0, theme->left.width - 1, theme->top.height + *height + theme->bottom.height - 1, 0);
  newwins_add_item(edge, &handler);
  edge = new ("..\\lib\\newwins.cpp", 0x63b) NewwinsWindow(box, 0, 0, theme->left.width + *width + theme->right.width - 1, theme->top.height - 1, 0);
  newwins_add_item(edge, &handler);
  edge = new ("..\\lib\\newwins.cpp", 0x643) NewwinsWindow(box, 0, theme->top.height + *height - 1, theme->left.width + *width + theme->right.width - 1,
                                                       theme->top.height + *height + theme->bottom.height - 1, 0);
  newwins_add_item(edge, &handler);
  edge = new ("..\\lib\\newwins.cpp", 0x64b) NewwinsWindow(box, theme->left.width + *width - 1, 0, theme->left.width + *width + theme->right.width - 1,
                                                       theme->top.height + *height + theme->bottom.height - 1, 0);
  newwins_add_item(edge, &handler);
  window->overhang.left = 0;
  window->overhang.top = 0;
  window->overhang.right = 0;
  window->overhang.bottom = 0;
  if (window->inner.top < 0) {
    window->inner.left = 0;
    window->inner.top = 0;
  }
}

/** @brief Draws a popup menu row, in the bright font with the mouse on it.
 *  @note DOS VA 0x1d91a, 220 bytes. */
int newwins_popup_draw_row(NewwinsWindow *window, WinHandler *handler)
{
  FramedWindow *frame;
  int lit;

  frame = (FramedWindow *)newwins_get_parent(window);
  awayteam_save_draw_state();
  if (handler->event == WIN_ENTER || (handler->event != WIN_LEAVE && (window->flags & WIN_ENTERED))) {
    lit = 1;
  }
  else {
    lit = 0;
  }
  awayteam_select_font(frame->font + lit);
  screen_draw_text(frame->margin / 2 + window->rect.left, window->rect.top, (char *)handler->arg);
  awayteam_update_span_bounds(window->rect.left, window->rect.top, window->rect.right, window->rect.bottom);
  awayteam_restore_draw_state();
  return -1;
}

/** @brief Returns -3 (cancel) on Escape or outside click, -2 on other keys.
 *  @note [asm] DOS VA 0x1d9f6, 66 bytes. */
undefined4 newwins_key_is_escape(undefined4 param_1,char *param_2,int *param_3)
{
  int *sel;

  sel = param_3;
  if (*param_2 == (char)5) {
    int key = *sel;
    if (key != 0x1b) {
      return -2;
    }
  }
  return -3;
}


/** Create the popup, register its row and backdrop events, and fit it on screen.
 *  @note DOS VA 0x1da38, 1174 bytes. */
int *newwins_build_popup_menu(PopupMenuWindow *self, int left, int top, PopupMenuRow *rows, int row_count)
{
  PopupMenuWindow **self_ref;
  WinHandler handler;
  NewwinsWindow *box;
  FramedWindow *frame;
  NewwinsWindow *row_window;
  int index;
  WindowBorderTheme *theme;
  int row_width;
  int height;
  int width;

  self = (PopupMenuWindow *)newwins_frame_init((int *)self, &g_main_window, left, top, &g_popup_theme);
  self_ref = &self;
  box = self;
  frame = self;
  awayteam_save_draw_state();
  awayteam_select_font(self->font);
  frame->left_margin = frame->margin / 4;
  frame->right_margin = frame->left_margin;
  frame->top_margin = frame->line_height / 4;
  frame->bottom_margin = frame->line_height / 4;
  self->rows = (PopupMenuRow *)util_alloc_zeroed_b(row_count * sizeof(PopupMenuRow), "..\\lib\\newwins.cpp", 0x6a3);
  memcpy(self->rows, rows, row_count * sizeof(PopupMenuRow));
  self->row_count = row_count;
  theme = (WindowBorderTheme *)&g_popup_theme;
  height = 0;
  width = 0;
  for (index = 0; index < row_count; ++index) {
    row_width = awayteam_33d30(rows[index].label, strlen(rows[index].label));
    if (width < row_width) {
      width = row_width;
    }
    height += frame->line_height + frame->line_gap;
  }
  height -= frame->line_gap;
  newwins_frame_build(frame, &width, &height, theme);

  self->backdrop = new ("..\\lib\\newwins.cpp", 0x6b9) NewwinsWindow(box, -g_screen_width, -g_screen_height, g_screen_width, g_screen_height, 0);
  adminmnu_set_layer(self->backdrop, 10);
  handler.event = WIN_PRESS;
  handler.arg = 0;
  handler.callback = (void *)newwins_key_is_escape;
  newwins_add_item(self->backdrop, &handler);

  int row_x = theme->left.width;
  int row_y = frame->left_margin + theme->top.height;
  for (index = 0; index < row_count; ++index) {
    row_window = new ("..\\lib\\newwins.cpp", 0x6c1) NewwinsWindow(box, row_x, row_y, row_x + width, row_y + frame->line_height + frame->line_gap - 1, 0);
    handler.event = WIN_ENTER;
    handler.arg = (long)self->rows[index].label;
    handler.callback = (void *)newwins_popup_draw_row;
    newwins_add_item(row_window, &handler);
    handler.event = WIN_LEAVE;
    handler.arg = (long)self->rows[index].label;
    handler.callback = (void *)newwins_popup_draw_row;
    newwins_add_item(row_window, &handler);
    handler.event = WIN_PRESS;
    handler.arg = self->rows[index].command;
    handler.callback = (void *)newwins_return_arg;
    newwins_add_item(row_window, &handler);
    handler.event = WIN_DRAW;
    handler.arg = (long)self->rows[index].label;
    handler.callback = (void *)newwins_popup_draw_row;
    newwins_add_item(row_window, &handler);
    row_y += frame->line_height + frame->line_gap;
  }
  width += theme->left.width + theme->right.width;
  height += theme->top.height + theme->bottom.height;
  if (left + width >= (int)g_screen_width) {
    left = g_screen_width - width;
  }
  if (top + height >= (int)g_screen_height) {
    top = g_screen_height - height;
  }
  box->inner.left = left;
  box->inner.top = top;
  box->inner.right = left + width - 1;
  box->inner.bottom = top + height - 1;
  box->flags |= 0x1c;
  handler.event = WIN_KEY;
  handler.arg = 0;
  handler.callback = (void *)newwins_key_is_escape;
  newwins_add_item(box, &handler);
  g_popup_sel_a = 0xffffffff;
  g_popup_sel_b = 0xffffffff;
  awaycurs_cursor_stack(1);
  awayteam_restore_draw_state();
  return (int *)self;
}

/** @brief Destroys a popup menu with its backdrop and its rows.
 *  @note [asm] DOS VA 0x1dece, 124 bytes. */
int *newwins_popup_destroy(PopupMenuWindow *self, int)
{
  awaycurs_cursor_stack(0);
  delete self->backdrop;
  util_free(self->rows);
  self = (PopupMenuWindow *)newwins_frame_destroy((int)self, 1);
  return (int *)self;
}

/** @brief Sets where a talk box shows its portrait when only that is shown.
 *  @param hidden_sprite  a sprite to hide meanwhile, or 0
 *  @note DOS VA 0x1df4a, 43 bytes. */
void newwins_talk_set_position(int x, int y, void *hidden_sprite)
{
  g_talk_x = x;
  g_talk_y = y;
  g_talk_hidden_sprite = hidden_sprite;
}

/** @brief Names a sprite that is animated in place of a speaker's portrait.
 *  @note Mac TrekGame.ppc: 0x18dcf8.
 *  @note DOS VA 0x1df75, 33 bytes. */
void newwins_talk_set_stand_in(void *sprite, int speaker)
{
  g_stand_in_sprite = sprite;
  g_stand_in_speaker = speaker;
}

/** @brief Draws the wrapped text (handler->arg) of a framed window.
 *  @note [asm] DOS VA 0x1df96, 218 bytes. */
int newwins_draw_lines(NewwinsWindow *window, WinHandler *handler)
{
  FramedWindow *frame;
  char **line;
  int y;
  int x;

  frame = (FramedWindow *)newwins_get_parent(window);
  line = (char **)handler->arg;
  awayteam_save_draw_state();
  awayteam_select_font(frame->font);
  y = frame->top_margin + window->rect.top;
  x = frame->left_margin + window->rect.left;
  while (*line != 0) {
    screen_draw_text(x, y, *line);
    y += frame->line_height + frame->line_gap;
    line++;
  }
  awayteam_update_span_bounds(window->rect.left, window->rect.top, window->rect.right, window->rect.bottom);
  awayteam_restore_draw_state();
  return -1;
}

/** @brief Draws the frame of a talk box's portrait and puts the sprite (handler->arg) in it.
 *  @note [asm] DOS VA 0x1e070, 134 bytes. */
int newwins_draw_portrait(NewwinsWindow *window, WinHandler *handler)
{
  Sprite *portrait;
  int y;
  int x;

  portrait = (Sprite *)handler->arg;
  y = window->rect.top + 0x3a;
  x = window->rect.left + 0x1d;
  screen_draw_image_clipped(x, y - 0x1d, resmgr_entry_ptr(g_dialog_images, 8));
  sprite_place(portrait, x + 1, y - 4, 0);
  return -1;
}

/** @brief Ends the speech of a talk box: frees the voice and puts the portrait and the speaker's sprite back in their rest animations.
 *  @note [asm] DOS VA 0x1e0f6, 375 bytes. */
void newwins_talk_stop(TalkWindow *self)
{
  int sprite;
  Object *object;

  sprite = 0;
  object = 0;
  if (self->voice != 0) {
    sound_free_sample(self->voice);
    self->voice = 0;
  }
  if (self->speaker != -1 && self->speaker == g_stand_in_speaker) {
    sprite_set_animation(g_stand_in_sprite, 1);
  }
  else {
    sprite_set_animation(&self->portrait, 1);
    if (self->speaker < 0x10) {
      if (g_turned_sprite != 0) {
        object = (Object *)newwins_sprite_get_object(g_turned_sprite);
        if (object != 0 && object->id == self->speaker) {
          sprite = g_turned_sprite;
        }
        else {
          object = 0;
        }
      }
    }
    if (object == 0) {
      object = (Object *)object_find(self->speaker);
      if (object != 0) {
        if (object->sprite != 0 && object->spriteKind == 1) {
          if (newwins_sprite_get_flags(object->sprite) & 1) {
            sprite = (int)object->sprite;
          }
        }
      }
    }
    if (sprite != 0 && (sttng_142c8(sprite) & 1) && self->rest_animation >= 0) {
      sprite_set_animation(sprite, self->rest_animation);
    }
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x1e26d, 163 bytes. */
undefined4 newwins_dialog_event(undefined4 param_1,char *param_2,int *param_3)

{
  int *sel;

  sel = param_3;
  if (*param_2 != (char)5) {
    if (sel[7] != 0) {
      newwins_talk_stop(*(undefined4 *)(param_2 + 0xc));
      while (g_dialog_done == 0) {
        mouse_poll(&g_dialog_mouse);
        sounds_service();
      }
      g_dialog_done = 0;
    }
  }
  else {
    {
      int iVar1;
      int *ev = param_3;
      if (*ev == 8) {
        iVar1 = newwins_get_parent(param_1);
        if (*(int *)(iVar1 + 0x144) == 0) {
          converse_replay_last_voices();
          return 0xffffffff;
        }
      }
    }
  }
  return 0;
}

/** @brief Every turn of the event loop while a talk box is open: when the voice ends (or the time, without one) stops the talking, and
 *  closes the box when the text option is off.
 *  @return 0 to close the box, else -1
 *  @note [asm] DOS VA 0x1e310, 192 bytes. */
int newwins_talk_tick(TalkWindow *window)
{
  TalkWindow *self;
  int done;
  int result;

  self = window;
  if (self->voice != 0) {
    done = !sound_is_playing((int)self->voice);
  }
  else {
    done = ((int)g_game_clock > self->close_time);
  }
  if (done) {
    if (g_admin_option_toggle) {
      result = -1;
    }
    else {
      result = 0;
    }
    newwins_talk_stop(self);
    g_talk_tick = 0;
  }
  else {
    result = -1;
  }
  return result;
}

/** @brief Opens a talk box: the text in a framed window, the speaker's animated portrait, and the voice.
 *  @details With the text option off, a set position (newwins_talk_set_position) and a voice file, only the portrait is shown, at that position.
 *  @param speaker  an object id, below 0x10 a crew member; -1 for none
 *  @param voice    the voice file, or 0
 *  @param talk_animation,rest_animation  animations for the speaker's own sprite, -1 for none
 *  @note [asm] DOS VA 0x1e3d0, 2058 bytes. */
int *newwins_talk_open(TalkWindow *self, int x, int y, char *text, int speaker, char *voice, int talk_animation, int rest_animation)
{
  TalkWindow **base_self;
  WinHandler handler;
  NewwinsWindow *box;
  FramedWindow *frame;
  NewwinsWindow *child;
  TalkWindow **portrait_self;
  int sprite;
  Object *object;

  self = (TalkWindow *)newwins_frame_init((int *)self, &g_main_window, x, y, &g_window_theme_default);
  base_self = &self;
  self = (TalkWindow *)((char *)sprite_init((int *)&self->portrait, (int)newwins_icon_file(speaker), 0) - 0x8c);
  portrait_self = &self;
  box = self;
  frame = self;
  sprite = 0;
  object = 0;
  g_talk_tick = (code *)newwins_talk_tick;
  self->speaker = speaker;
  self->close_time = g_game_clock + strlen(text) / 0xc * 0x96;
  self->talk_animation = -1;
  self->rest_animation = -1;
  if (speaker != -1 && speaker == g_stand_in_speaker) {
    sprite_set_animation(g_stand_in_sprite, 2);
  }
  else {
    self->portrait.flags |= 0x2400;
    sprite_set_animation(&self->portrait, 2);
    if (self->speaker < 0x10) {
      if (g_turned_sprite != 0) {
        object = (Object *)newwins_sprite_get_object(g_turned_sprite);
        if (object != 0 && object->id == self->speaker) {
          self->talk_animation = talk_animation;
          self->rest_animation = rest_animation;
          sprite = g_turned_sprite;
        }
        else {
          object = 0;
        }
      }
    }
    if (object == 0) {
      object = (Object *)object_find(self->speaker);
      if (object != 0) {
        if (object->sprite != 0 && object->spriteKind == 1) {
          if (newwins_sprite_get_flags(object->sprite) & 1) {
            sprite = (int)object->sprite;
            self->talk_animation = talk_animation;
            self->rest_animation = rest_animation;
          }
        }
      }
    }
    if (sprite != 0 && (sttng_142c8(sprite) & 1) && self->talk_animation >= 0) {
      sprite_set_animation(sprite, self->talk_animation);
    }
  }
  self->voice = 0;
  newwins_sprite_show(&self->portrait);
  adminmnu_set_layer(&self->portrait, newwins_get_layer(self) - 10);
  self->lines = 0;
  self->click_window = new ("..\\lib\\newwins.cpp", 0x7d5) NewwinsWindow(self, -g_screen_width, -g_screen_height, g_screen_width, g_screen_height, 0);
  adminmnu_set_layer(self->click_window, newwins_get_layer(self) + 10);
  handler.event = WIN_PRESS;
  handler.arg = (long)self;
  handler.callback = (void *)newwins_dialog_event;
  newwins_add_item(self->click_window, &handler);
  if (g_admin_option_toggle || g_talk_x == -1 || voice == 0) {
    if (g_talk_box_x != -1) {
      x = g_talk_box_x;
      y = g_talk_box_y;
    }
    WindowBorderTheme *theme;
    int height;
    int width;
    char **line;
    awayteam_save_draw_state();
    awayteam_select_font(self->font);
    frame->left_margin = 0x1d;
    frame->right_margin = self->margin;
    frame->top_margin = self->line_height;
    frame->bottom_margin = self->line_height * 3 / 4;
    frame->line_gap = self->line_height / 2;
    self->lines = univrtns_cvt_string(text, self->margin, 0x140);
    theme = &g_window_theme_default;
    height = 0;
    width = 0;
    line = self->lines;
    while (*line != 0) {
      int text_width = awayteam_33d30(*line, strlen(*line));
      if (width < text_width) {
        width = text_width;
      }
      height += frame->line_height + frame->line_gap;
      line++;
    }
    height -= frame->line_gap;
    int total = height + frame->top_margin + frame->bottom_margin;
    if (total < 0x4e) {
      int missing = 0x4e - total;
      frame->top_margin += missing / 3;
      height = total - frame->top_margin + frame->bottom_margin;
    }
    newwins_frame_build(frame, &width, &height, theme);
    child = new ("..\\lib\\newwins.cpp", 0x805) NewwinsWindow(frame, -0x19, height / 2 - 0x13, 0, 0, 1);
    child->inner.right = child->inner.left + 0x1e;
    child->inner.bottom = child->inner.top + 0x39;
    frame->overhang.left = -0x18;
    handler.event = WIN_DRAW;
    handler.arg = (long)&self->portrait;
    handler.callback = (void *)newwins_draw_portrait;
    newwins_add_item(child, &handler);
    child = new ("..\\lib\\newwins.cpp", 0x80d) NewwinsWindow(box, theme->left.width, theme->top.height, theme->left.width + width, theme->top.height + height, 0);
    handler.event = WIN_DRAW;
    handler.arg = (long)self->lines;
    handler.callback = (void *)newwins_draw_lines;
    newwins_add_item(child, &handler);
    handler.event = WIN_PRESS;
    handler.arg = (long)self;
    handler.callback = (void *)newwins_dialog_event;
    newwins_add_item(child, &handler);
    handler.event = WIN_KEY;
    handler.arg = (long)self;
    handler.callback = (void *)newwins_dialog_event;
    newwins_add_item(child, &handler);
    width += theme->left.width + theme->right.width;
    height += theme->top.height + theme->bottom.height;
    if (x + width >= (int)g_screen_width) {
      x = g_screen_width - width;
    }
    if (y + height >= (int)g_screen_height) {
      y = g_screen_height - height;
    }
    box->inner.left = x;
    box->inner.top = y;
    box->inner.right = x + width - 1;
    box->inner.bottom = y + height - 1;
    box->flags |= 0x1c;
    awayteam_restore_draw_state();
    awaycurs_cursor_stack(1);
  }
  else {
    if (g_talk_x != -1) {
      if (g_talk_hidden_sprite != 0) {
        sprite_hide(g_talk_hidden_sprite);
      }
      sprite_place(&self->portrait, g_talk_x, g_talk_y, 0);
    }
    if (g_window_item_busy == 0) {
      awaycurs_cursor_stack(1);
    }
  }
  if (g_voices_on && voice != 0 && resmgr_215b4(voice)) {
    self->voice = sound_load_sample(voice, 0, 0);
    sound_play(self->voice, g_sound_volume);
    for (int i = 0; i < 100; ++i) {
      sounds_service();
      if (sound_is_playing((int)self->voice)) {
        break;
      }
    }
  }
  return (int *)self;
}

/** @brief Destroys a talk box: stops the voice, frees the text and removes the portrait.
 *  @note [asm] DOS VA 0x1ebda, 494 bytes. */
int *newwins_talk_close(TalkWindow *self, int)
{
  int unused;

  unused = 0;
  g_talk_tick = 0;
  if (g_admin_option_toggle || g_talk_x == -1 || self->voice == 0 || g_window_item_busy == 0) {
    awaycurs_cursor_stack(0);
  }
  if (g_talk_hidden_sprite != 0 && !g_admin_option_toggle) {
    newwins_sprite_show(g_talk_hidden_sprite);
  }
  newwins_talk_stop(self);
  if (self->lines != 0) {
    univrtns_5f262((Doab *)self->lines);
  }
  delete self->click_window;
  if (!g_admin_option_toggle) {
    cpputils_fill_rect(self->portrait.left, self->portrait.top, self->portrait.right, self->portrait.bottom, 0x80);
    awayteam_update_span_bounds(self->portrait.left, self->portrait.top, self->portrait.right, self->portrait.bottom);
    self->portrait.flags &= ~0x2400;
    newwins_mark_overlapped((NewwinsWindow *)&self->portrait, 4, (WindowRect *)&self->portrait.left, 1);
  }
  if (newwins_frame_get_drag_x((int)self) != -1) {
    g_talk_box_x = self->rect.left;
    g_talk_box_y = self->rect.top;
  }
  self = (TalkWindow *)((char *)sprite_destroy(&self->portrait, 0) - 0x8c);
  self = (TalkWindow *)newwins_frame_destroy((int)self, 1);
  return (int *)self;
}

/** @brief The mouse enters a paragraph of a scrolling text: draws it bright.
 *  @note DOS VA 0x1edc8, 57 bytes. */
int newwins_scroll_enter(NewwinsWindow *window,WinHandler *handler)
{
  return newwins_scroll_draw((NewwinsWindow *)newwins_get_parent(window),handler,(int *)&handler->arg);
}

/** @brief The mouse leaves a paragraph: draws the text with none bright.
 *  @note DOS VA 0x1ee01, 61 bytes. */
int newwins_scroll_leave(NewwinsWindow *window,WinHandler *handler)
{
  int none;

  none = -1;
  return newwins_scroll_draw((NewwinsWindow *)newwins_get_parent(window),handler,&none);
}

/** @brief Sets the rectangle that the next scrolling text fills and the middle of its buttons; left -1 for none.
 *  @note DOS VA 0x1ee3e, 71 bytes. */
void newwins_scroll_set_area(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 undefined4 param_5,undefined4 param_6)

{
  (*(undefined2 *)((char *)&g_window_bounds_a + 0)) = (undefined2)param_1;
  (*(undefined2 *)((char *)&g_window_bounds_a + 2)) = (undefined2)param_2;
  (*(undefined2 *)((char *)&g_window_bounds_b + 0)) = (undefined2)param_3;
  (*(undefined2 *)((char *)&g_window_bounds_b + 2)) = (undefined2)param_4;
  (*(undefined2 *)((char *)&g_window_bounds_c + 0)) = (undefined2)param_5;
  (*(undefined2 *)((char *)&g_window_bounds_c + 2)) = (undefined2)param_6;
  return;
}

/** @brief Scrolls a scrolling text window up by one line (crossing paragraph boundaries).
 *  @note [asm] DOS VA 0x1ee85, 241 bytes. */
undefined4 newwins_scroll_up(undefined4 param_1)
{
  int line;
  int row;
  int iVar2;

  iVar2 = newwins_get_parent(param_1);
  if ((*(int *)(iVar2 + 0x90))-- == 0) {
    if (*(int *)(iVar2 + 0x8c) != 0) {
      *(int *)(iVar2 + 0x8c) = *(int *)(iVar2 + 0x8c) + -1;
      row = *(int *)(*(int *)(iVar2 + 0x88) + *(int *)(iVar2 + 0x8c) * 4);
      *(undefined4 *)(iVar2 + 0x90) = 0xffffffff;
      do {
        *(int *)(iVar2 + 0x90) = *(int *)(iVar2 + 0x90) + 1;
        line = *(int *)(*(int *)(iVar2 + 0x90) * 4 + row);
      } while (line != 0);
      *(int *)(iVar2 + 0x90) = *(int *)(iVar2 + 0x90) + -1;
    }
    else {
      *(undefined4 *)(iVar2 + 0x90) = 0;
    }
  }
  sound_play(g_space_env_c,adminmnu_get_dat_102ac4());
  *(byte *)(iVar2 + 0x14) |= 4;
  newwins_mark_overlapped(iVar2,4,iVar2 + 0x20,0);
  return 0xfffffffc;
}

/** @brief Scrolls a scrolling text window down by one line (crossing paragraph boundaries).
 *  @note [asm] DOS VA 0x1ef76, 211 bytes. */
undefined4 newwins_scroll_down(undefined4 param_1)
{
  int next_line;
  int row;
  int iVar1;

  iVar1 = newwins_get_parent(param_1);
  row = *(int *)(*(int *)(iVar1 + 0x88) + *(int *)(iVar1 + 0x8c) * 4);
  next_line = *(int *)(*(int *)(iVar1 + 0x90) * 4 + row + 4);
  if (next_line == 0) {
    if (*(int *)(*(int *)(iVar1 + 0x88) + *(int *)(iVar1 + 0x8c) * 4 + 4) != 0) {
      *(int *)(iVar1 + 0x8c) = *(int *)(iVar1 + 0x8c) + 1;
      *(undefined4 *)(iVar1 + 0x90) = 0;
    }
  }
  else {
    *(int *)(iVar1 + 0x90) = *(int *)(iVar1 + 0x90) + 1;
  }
  sound_play(g_space_env_c,adminmnu_get_dat_102ac4());
  *(byte *)(iVar1 + 0x14) |= 4;
  newwins_mark_overlapped(iVar1,4,iVar1 + 0x20,0);
  return 0xfffffffc;
}

/** @brief Clears a scrolling text window that has no border.
 *  @note DOS VA 0x1f049, 82 bytes. */
int newwins_scroll_clear(NewwinsWindow *window)
{
  cpputils_fill_rect(window->rect.left, window->rect.top, window->rect.right, window->rect.bottom, 0x80);
  return -1;
}

/** @brief Draws a scrolling text window from its first visible line, and lays a hover window over each paragraph.
 *  @param hover  the paragraph under the mouse (-1 none), or 0 to leave it
 *  @note [asm] DOS VA 0x1f09b, 935 bytes. */
int newwins_scroll_draw(NewwinsWindow *window, WinHandler *, int *hover)
{
  WinHandler handler;
  ScrollTextWindow *self;
  FramedWindow *frame;
  int y;
  int x;
  int left;
  int top;
  int right;
  int bottom;
  int paragraph;
  int row;
  char *text;
  char **lines;
  int fits;

  frame = (FramedWindow *)newwins_get_parent(window);
  self = (ScrollTextWindow *)frame;
  if (hover != 0) {
    self->hover = *hover;
  }
  awayteam_save_draw_state();
  awayteam_select_font(frame->font);
  while (newwins_get_child(self->text_window) != 0) {
    delete (NewwinsWindow *)newwins_get_child(self->text_window);
  }
  y = frame->top_margin;
  x = frame->left_margin;
  paragraph = self->first_paragraph;
  row = self->first_line;
  left = x;
  top = y;
  while (1) {
    fits = window->inner.bottom - (frame->line_height + frame->bottom_margin + g_window_theme_default.bottom.height) > y ? 1 : 0;
    lines = self->paragraphs[paragraph];
    text = lines[row];
    if (fits == 0 || text == 0) {
      right = window->inner.right - frame->right_margin;
      bottom = y;
      NewwinsWindow *area = new ("..\\lib\\newwins.cpp", 0x8e3) NewwinsWindow(self->text_window, left, top, right, bottom - 1, 0);
      area->flags |= 0x2000;
      handler.event = WIN_LEAVE;
      handler.arg = paragraph;
      handler.callback = (void *)newwins_scroll_leave;
      newwins_add_item(area, &handler);
      handler.event = WIN_ENTER;
      handler.arg = paragraph;
      handler.callback = (void *)newwins_scroll_enter;
      newwins_add_item(area, &handler);
      handler.event = WIN_PRESS;
      handler.arg = paragraph;
      handler.callback = (void *)newwins_return_arg;
      newwins_add_item(area, &handler);
      top = y;
      y += frame->line_height;
      row = 0;
      paragraph++;
      lines = self->paragraphs[paragraph];
      if (lines == 0) {
        break;
      }
      text = lines[row];
      if (fits == 0) {
        break;
      }
    }
    if (self->hover == paragraph && self->count != 1) {
      awayteam_select_font(frame->font + 1);
    }
    screen_draw_text(window->rect.left + x, window->rect.top + y, text);
    awayteam_select_font(frame->font);
    y += frame->line_height + frame->line_gap;
    row++;
  }
  awayteam_update_span_bounds(window->rect.left, window->rect.top, window->rect.right, window->rect.bottom);
  if (self->first_paragraph == 0 && self->first_line == 0) {
    self->up_button->flags |= WIN_DISABLED;
  }
  else {
    self->up_button->flags &= ~WIN_DISABLED;
  }
  if (text == 0) {
    self->down_button->flags |= WIN_DISABLED;
  }
  else {
    self->down_button->flags &= ~WIN_DISABLED;
  }
  self->down_button->flags |= WIN_REDRAW;
  self->up_button->flags |= WIN_REDRAW;
  awayteam_restore_draw_state();
  return -2;
}

/** @brief Replays the last spoken conversation voices when Backspace (key 8) is pressed.
 *  @note [asm] DOS VA 0x1f442, 48 bytes. */
undefined4 newwins_scroll_key(undefined4 param_1,undefined4 param_2,int *param_3)
{
  int *ev;

  ev = param_3;
  if (*ev == 8) {
    converse_replay_last_voices();
  }
  return 0xfffffffe;
}

/** @brief Opens a framed list of wrapped paragraphs with two scroll buttons.
 *  @details With a rectangle set by newwins_scroll_set_area the text fills it and has no visible border; otherwise the frame fits the text, up to
 *  250 lines of pixels high, at the place where the player left the last one.
 *  @note [asm] DOS VA 0x1f472, 2292 bytes. */
int *newwins_create_scrolling_text(ScrollTextWindow *self, int left, int top, char **paragraphs, int count)
{
  ScrollTextWindow **self_ref;
  NewwinsWindow *box;
  FramedWindow *frame;
  NewwinsWindow *content;
  int scroll_x;
  WinHandler handler;
  int scroll_y;
  WindowBorderTheme *theme;
  int height;
  int width;
  int index;
  char **paragraph;

  self = (ScrollTextWindow *)newwins_frame_init((int *)self, &g_main_window, left, top, &g_window_theme_default);
  self_ref = &self;
  box = self;
  frame = self;
  height = 0;
  width = 0;
  if (g_scroll_box_x != -1) {
    left = g_scroll_box_x;
    top = g_scroll_box_y;
  }
  awayteam_save_draw_state();
  awayteam_select_font(self->font);
  frame->left_margin = self->margin;
  frame->right_margin = self->margin + 0x1d;
  frame->top_margin = self->line_height;
  frame->bottom_margin = self->line_height * 3 / 4;
  frame->line_gap = self->line_height / 3;
  self->hover = -1;
  self->paragraphs = (char ***)util_alloc_zeroed_b(count * 4 + 4, "..\\lib\\newwins.cpp", 0x93b);
  self->paragraphs[count] = 0;
  paragraph = paragraphs;
  self->first_line = 0;
  self->first_paragraph = 0;
  self->count = count;
  handler.event = WIN_KEY;
  handler.arg = 0;
  handler.callback = (void *)newwins_scroll_key;
  newwins_add_item(self, &handler);
  if (g_scroll_area.left != -1) {
    left = g_scroll_area.left;
    top = g_scroll_area.top;
    width = g_scroll_area.right - g_scroll_area.left + 1;
    height = g_scroll_area.bottom - g_scroll_area.top + 1;
    for (index = 0; index < count; ++index) {
      self->paragraphs[index] = univrtns_cvt_string(*paragraph, self->margin, width);
      paragraph++;
    }
    theme = &g_window_theme_default;
    frame->top_margin = 5;
    frame->bottom_margin = 5;
    height -= frame->bottom_margin;
    frame->right_margin = self->margin;
    handler.event = WIN_DRAW;
    handler.arg = 0;
    handler.callback = (void *)newwins_scroll_clear;
    newwins_add_item(box, &handler);
    frame->overhang.left = 0;
    frame->overhang.top = 0;
    frame->overhang.right = 0;
    frame->overhang.bottom = 0;
    scroll_x = g_scroll_buttons_x - left;
    scroll_y = g_scroll_buttons_y - top;
    theme = &g_scrolling_text_theme;
  }
  else {
    for (index = 0; index < count; ++index) {
      self->paragraphs[index] = univrtns_cvt_string(*paragraph, self->margin, 0x140);
      paragraph++;
    }
    theme = &g_window_theme_default;
    for (index = 0; index < count; ++index) {
      char **line;

      line = self->paragraphs[index];
      while (*line != 0) {
        int line_width = awayteam_33d30(*line, strlen(*line));
        if (width < line_width) {
          width = line_width;
        }
        height += frame->line_height + frame->line_gap;
        line++;
      }
      if (self->paragraphs[index + 1] != 0) {
        height += frame->line_height * 3 / 2 - frame->line_gap;
      }
    }
    height -= frame->line_gap;
    if (height > 0xfa) {
      height = 0xfa / (frame->line_height + frame->line_gap) * (frame->line_height + frame->line_gap);
    }
    newwins_frame_build(frame, &width, &height, theme);
    frame->overhang.right = 0x1d;
    scroll_x = width + theme->left.width + theme->right.width / 2;
    scroll_y = (height + theme->top.height + theme->bottom.height) / 2;
  }
  if (g_scroll_area.left != -1) {
    self->up_button = new ("..\\lib\\newwins.cpp", 0x98b) NewwinsButton(frame, scroll_x - 0x1d, scroll_y - 0x1d, scroll_x + 0x1d, scroll_y,
                                                           (long)resmgr_entry_ptr(g_dialog_images, 0x19), (long)resmgr_entry_ptr(g_dialog_images, 0x1a),
                                                           (long)resmgr_entry_ptr(g_dialog_images, 0x1b), (void *)newwins_scroll_up);
    self->down_button = new ("..\\lib\\newwins.cpp", 0x995) NewwinsButton(frame, scroll_x - 0x1d, scroll_y + 1, scroll_x + 0x1d, scroll_y + 0x1e,
                                                           (long)resmgr_entry_ptr(g_dialog_images, 0x1c), (long)resmgr_entry_ptr(g_dialog_images, 0x1d),
                                                           (long)resmgr_entry_ptr(g_dialog_images, 0x1e), (void *)newwins_scroll_down);
  }
  else {
    self->up_button = new ("..\\lib\\newwins.cpp", 0x9a0) NewwinsButton(frame, scroll_x - 0x1d, scroll_y - 0x1d, scroll_x + 0x1d, scroll_y,
                                                           (long)resmgr_entry_ptr(g_dialog_images, 0xb), (long)resmgr_entry_ptr(g_dialog_images, 0xc),
                                                           (long)resmgr_entry_ptr(g_dialog_images, 0xd), (void *)newwins_scroll_up);
    self->down_button = new ("..\\lib\\newwins.cpp", 0x9aa) NewwinsButton(frame, scroll_x - 0x1d, scroll_y + 1, scroll_x + 0x1d, scroll_y + 0x1e,
                                                           (long)resmgr_entry_ptr(g_dialog_images, 0xe), (long)resmgr_entry_ptr(g_dialog_images, 0xf),
                                                           (long)resmgr_entry_ptr(g_dialog_images, 0x10), (void *)newwins_scroll_down);
  }
  self->up_button->flags |= 0x2110;
  self->down_button->flags |= 0x2110;
  content = new ("..\\lib\\newwins.cpp", 0x9b9) NewwinsWindow(box, theme->left.width, theme->top.height, theme->left.width + width,
                                                         theme->top.height + height, 0);
  self->text_window = content;
  if (g_scroll_area.left != -1) {
    self->text_window->flags |= 0x400;
  }
  else {
    self->text_window->flags |= 0x2400;
  }
  handler.event = WIN_DRAW;
  handler.arg = (long)self;
  handler.callback = (void *)newwins_scroll_draw;
  newwins_add_item(content, &handler);
  width += theme->left.width + theme->right.width;
  height += theme->top.height + theme->bottom.height;
  if (left + width + 0x1e >= (int)g_screen_width) {
    left = g_screen_width - width - 0x1e;
  }
  if (top + height >= (int)g_screen_height) {
    top = g_screen_height - height;
  }
  box->inner.left = left;
  box->inner.top = top;
  box->inner.right = left + width - 1;
  box->inner.bottom = top + height - 1;
  box->flags |= 0x1c;
  awayteam_restore_draw_state();
  awaycurs_cursor_stack(1);
  g_popup_sel_a = 0xffffffff;
  g_popup_sel_b = 0xffffffff;
  return (int *)self;
}

/** @brief Destroys a scrolling text window; remembers its place if the player moved it.
 *  @note [asm] DOS VA 0x1fd66, 170 bytes. */
int *newwins_scroll_close(ScrollTextWindow *self, int)
{
  int i;

  for (i = 0; i < self->count; i = i + 1) {
    univrtns_5f262((Doab *)self->paragraphs[i]);
  }
  util_free(self->paragraphs);
  if (newwins_frame_get_drag_x((int)self) != -1) {
    g_scroll_box_x = self->rect.left;
    g_scroll_box_y = self->rect.top;
  }
  awaycurs_cursor_stack(0);
  self = (ScrollTextWindow *)newwins_frame_destroy((int)self, 1);
  return (int *)self;
}

/** @brief Draws an answer button of a question, centred, with a bullet; bright with the mouse on it.
 *  @note [asm] DOS VA 0x1fe10, 418 bytes. */
int newwins_draw_answer(NewwinsWindow *window, WinHandler *handler)
{
  FramedWindow *frame;
  int lit;
  char *text;
  int width;
  int x;

  frame = (FramedWindow *)newwins_get_parent((NewwinsWindow *)newwins_get_parent(window));
  awayteam_save_draw_state();
  if (handler->event == WIN_ENTER || (handler->event != WIN_LEAVE && (window->flags & WIN_ENTERED))) {
    lit = 1;
  }
  else {
    lit = 0;
  }
  awayteam_select_font(frame->font + lit);
  text = (char *)handler->arg;
  width = (awayteam_33d30(text, strlen(text)) + 0x21) + frame->margin / 2;
  x = ((window->rect.right - window->rect.left) - width) / 2;
  if (x < 0) {
    x = 0;
  }
  x += window->rect.left;
  screen_draw_image_clipped(x + 0xb, window->rect.top + 5, resmgr_entry_ptr(g_dialog_images, (lit != 0) ? (short)9 : (short)10));
  screen_draw_text(frame->margin / 2 + x + 0x16, window->rect.top, text);
  awayteam_update_span_bounds(window->rect.left, window->rect.top - 4, window->rect.right, window->rect.bottom);
  awayteam_restore_draw_state();
  return -1;
}

/** @brief Opens a question with the speaker's portrait and a row of answer buttons, and plays its voice.
 *  @param answers  the button texts, ended by 0
 *  @param speaker  the id for the portrait
 *  @param voice    the voice file, or 0
 *  @note [asm] DOS VA 0x1ffb2, 1699 bytes. */
int *newwins_portrait_question_open(TalkWindow *self, int x, int y, char *text, char **answers, int speaker, char *voice)
{
  WinHandler handler;
  TalkWindow **portrait_self;
  NewwinsWindow *box;
  FramedWindow *frame;
  NewwinsWindow *child;
  TalkWindow **base_self;
  WindowBorderTheme *theme;
  int text_width;
  int height;
  int width;
  char **line;
  int total;
  int count;
  int widest;
  int button_width;

  self = (TalkWindow *)newwins_frame_init((int *)self, &g_main_window, x, y, &g_window_theme_default);
  base_self = &self;
  self = (TalkWindow *)((char *)sprite_init((int *)&self->portrait, (int)newwins_icon_file(speaker), 0) - 0x8c);
  portrait_self = &self;
  box = self;
  frame = self;
  self->speaker = speaker;
  self->close_time = g_game_clock + 0x898;
  self->voice = 0;
  sprite_set_animation(&self->portrait, 0);
  newwins_sprite_show(&self->portrait);
  adminmnu_set_layer(&self->portrait, newwins_get_layer(self) - 10);
  awayteam_save_draw_state();
  awayteam_select_font(self->font);
  frame->left_margin = 0x1d;
  frame->right_margin = self->margin;
  frame->top_margin = self->line_height;
  frame->bottom_margin = self->line_height;
  frame->line_gap = self->line_height / 2;
  self->lines = univrtns_cvt_string(text, self->margin, 0x140);
  theme = &g_window_theme_default;
  height = 0;
  width = 0;
  line = self->lines;
  while (*line != 0) {
    text_width = awayteam_33d30(*line, strlen(*line));
    if (width < text_width) {
      width = text_width;
    }
    height += frame->line_height + frame->line_gap;
    line++;
  }
  height -= frame->line_gap;
  total = height + frame->top_margin + frame->bottom_margin;
  if (total < 0x4e) {
    int missing = 0x4e - total;
    frame->top_margin += missing / 3;
    height = total - frame->top_margin + frame->bottom_margin;
  }
  height += 0x14;
  widest = 0;
  for (count = 0; answers[count] != 0; ++count) {
    text_width = awayteam_33d30(answers[count], strlen(answers[count]));
    if (widest < text_width) {
      widest = text_width;
    }
  }
  button_width = widest + 0x21 + frame->margin / 2;
  if (button_width * count > width) {
    width = button_width * count;
  }
  else {
    button_width = width / count;
  }
  newwins_frame_build(frame, &width, &height, theme);
  child = new ("..\\lib\\newwins.cpp", 0xa60) NewwinsWindow(frame, -0x19, height / 2 - 0x13, 0, 0, 1);
  child->inner.right = child->inner.left + 0x1e;
  child->inner.bottom = child->inner.top + 0x39;
  frame->overhang.left = -0x18;
  handler.event = WIN_DRAW;
  handler.arg = (long)&self->portrait;
  handler.callback = (void *)newwins_draw_portrait;
  newwins_add_item(child, &handler);
  NewwinsWindow *text_window = new ("..\\lib\\newwins.cpp", 0xa69) NewwinsWindow(box, theme->left.width, theme->top.height, theme->left.width + width,
                                                             theme->top.height + height, 0);
  handler.event = WIN_DRAW;
  handler.arg = (long)self->lines;
  handler.callback = (void *)newwins_draw_lines;
  newwins_add_item(text_window, &handler);
  int offset = 0;
  for (int i = 0; i < count; ++i) {
    child = new ("..\\lib\\newwins.cpp", 0xa74) NewwinsWindow(text_window, frame->left_margin + offset, height - 0x15,
                                                         frame->left_margin + offset + button_width, height, 0);
    handler.event = WIN_ENTER;
    handler.arg = (long)answers[i];
    handler.callback = (void *)newwins_draw_answer;
    newwins_add_item(child, &handler);
    handler.event = WIN_LEAVE;
    handler.arg = (long)answers[i];
    handler.callback = (void *)newwins_draw_answer;
    newwins_add_item(child, &handler);
    handler.event = WIN_PRESS;
    handler.arg = i;
    handler.callback = (void *)newwins_return_arg;
    newwins_add_item(child, &handler);
    handler.event = WIN_DRAW;
    handler.arg = (long)answers[i];
    handler.callback = (void *)newwins_draw_answer;
    newwins_add_item(child, &handler);
    offset += button_width;
  }
  width += theme->left.width + theme->right.width;
  height += theme->top.height + theme->bottom.height;
  if (x + width >= (int)g_screen_width) {
    x = g_screen_width - width;
  }
  if (y + height >= (int)g_screen_height) {
    y = g_screen_height - height;
  }
  box->inner.left = x;
  box->inner.top = y;
  box->inner.right = x + width - 1;
  box->inner.bottom = y + height - 1;
  box->flags |= 0x1c;
  if (g_voices_on && voice != 0 && resmgr_215b4(voice)) {
    self->voice = sound_load_sample(voice, 0, 0);
    sound_play(self->voice, g_sound_volume);
    for (int k = 0; k < 100; ++k) {
      sounds_service();
      if (sound_is_playing((int)self->voice)) {
        break;
      }
    }
  }
  awayteam_restore_draw_state();
  awaycurs_cursor_stack(1);
  return (int *)self;
}

/** @brief Destroys a question with a portrait, and its voice.
 *  @note [asm] DOS VA 0x20655, 138 bytes. */
int *newwins_portrait_question_close(TalkWindow *self, int)
{
  if (self->voice != 0) {
    sound_free_sample(self->voice);
  }
  g_talk_tick = 0;
  univrtns_5f262((Doab *)self->lines);
  awaycurs_cursor_stack(0);
  self = (TalkWindow *)((char *)sprite_destroy(&self->portrait, 0) - 0x8c);
  self = (TalkWindow *)newwins_frame_destroy((int)self, 1);
  return (int *)self;
}

/** @brief Opens a question: a framed text with a row of answer buttons under it.
 *  @param answers  the button texts, ended by 0
 *  @note [asm] DOS VA 0x206df, 1358 bytes. */
int *newwins_question_open(QuestionFrame *self, int x, int y, char *text, char **answers)
{
  QuestionFrame **base_self;
  NewwinsWindow *box;
  FramedWindow *frame;
  NewwinsWindow *child;
  WinHandler handler;
  WindowBorderTheme *theme;
  int text_width;
  int height;
  int width;
  char **line;
  int total;
  int count;
  int widest;
  int button_width;

  self = (QuestionFrame *)newwins_frame_init((int *)self, &g_main_window, x, y, &g_window_theme_default);
  base_self = &self;
  box = self;
  frame = self;
  awayteam_save_draw_state();
  awayteam_select_font(self->font);
  frame->left_margin = 0x1d;
  frame->right_margin = self->margin;
  frame->top_margin = self->line_height;
  frame->bottom_margin = self->line_height;
  frame->line_gap = self->line_height / 2;
  self->lines = univrtns_cvt_string(text, self->margin, 0x140);
  theme = &g_window_theme_default;
  height = 0;
  width = 0;
  line = self->lines;
  while (*line != 0) {
    text_width = awayteam_33d30(*line, strlen(*line));
    if (width < text_width) {
      width = text_width;
    }
    height += frame->line_height + frame->line_gap;
    line++;
  }
  height -= frame->line_gap;
  total = height + frame->top_margin + frame->bottom_margin;
  if (total < 0x4e) {
    int missing = 0x4e - total;
    frame->top_margin += missing / 3;
    height = total - frame->top_margin + frame->bottom_margin;
  }
  height += 0x14;
  widest = 0;
  for (count = 0; answers[count] != 0; ++count) {
    text_width = awayteam_33d30(answers[count], strlen(answers[count]));
    if (widest < text_width) {
      widest = text_width;
    }
  }
  button_width = widest + 0x21 + frame->margin / 2;
  if (button_width * count > width) {
    width = button_width * count;
  }
  else {
    button_width = width / count;
  }
  newwins_frame_build(frame, &width, &height, theme);
  child = new ("..\\lib\\newwins.cpp", 0xaeb) NewwinsWindow(frame, -0x19, height / 2 - 0x13, 0, 0, 1);
  child->inner.right = child->inner.left + 0x1e;
  child->inner.bottom = child->inner.top + 0x39;
  frame->overhang.left = -0x18;
  NewwinsWindow *text_window = new ("..\\lib\\newwins.cpp", 0xaf4) NewwinsWindow(box, theme->left.width, theme->top.height, theme->left.width + width,
                                                             theme->top.height + height, 0);
  handler.event = WIN_DRAW;
  handler.arg = (long)self->lines;
  handler.callback = (void *)newwins_draw_lines;
  newwins_add_item(text_window, &handler);
  int offset = 0;
  for (int i = 0; i < count; ++i) {
    child = new ("..\\lib\\newwins.cpp", 0xaff) NewwinsWindow(text_window, frame->left_margin + offset, height - 0x15,
                                                         frame->left_margin + offset + button_width, height, 0);
    handler.event = WIN_ENTER;
    handler.arg = (long)answers[i];
    handler.callback = (void *)newwins_draw_answer;
    newwins_add_item(child, &handler);
    handler.event = WIN_LEAVE;
    handler.arg = (long)answers[i];
    handler.callback = (void *)newwins_draw_answer;
    newwins_add_item(child, &handler);
    handler.event = WIN_PRESS;
    handler.arg = i;
    handler.callback = (void *)newwins_return_arg;
    newwins_add_item(child, &handler);
    handler.event = WIN_DRAW;
    handler.arg = (long)answers[i];
    handler.callback = (void *)newwins_draw_answer;
    newwins_add_item(child, &handler);
    offset += button_width;
  }
  width += theme->left.width + theme->right.width;
  height += theme->top.height + theme->bottom.height;
  if (x + width >= (int)g_screen_width) {
    x = g_screen_width - width;
  }
  if (y + height >= (int)g_screen_height) {
    y = g_screen_height - height;
  }
  box->inner.left = x;
  box->inner.top = y;
  box->inner.right = x + width - 1;
  box->inner.bottom = y + height - 1;
  box->flags |= 0x1c;
  awayteam_restore_draw_state();
  awaycurs_cursor_stack(1);
  return (int *)self;
}

/** @brief Destroys a question.
 *  @note [asm] DOS VA 0x20c2d, 72 bytes. */
int *newwins_question_close(QuestionFrame *self, int)
{
  univrtns_5f262((Doab *)self->lines);
  awaycurs_cursor_stack(0);
  self = (QuestionFrame *)newwins_frame_destroy((int)self, 1);
  return (int *)self;
}

/** @brief The object a sprite stands for (+0xa4).
 *  @note DOS VA 0x20cec, 34 bytes. */
undefined4 newwins_sprite_get_object(int param_1)

{
  return *(undefined4 *)(param_1 + 0xa4);
}

/** @brief A sprite's animation flags (+0x3c).
 *  @note DOS VA 0x20d10, 31 bytes. */
undefined4 newwins_sprite_get_flags(int param_1)

{
  return *(undefined4 *)(param_1 + 0x3c);
}

/** @brief Shows a sprite again (undoes sprite_hide) and has it drawn.
 *  @note DOS VA 0x20d30, 40 bytes. */
void newwins_sprite_show(int param_1)

{
  *(byte *)(param_1 + 0x38) |= 1;
  *(ushort *)(param_1 + 0x14) &= 0xfddf;
  *(byte *)(param_1 + 0x14) |= 0x1c;
  return;
}

/** @brief Where the mouse took hold of a frame, -1 when it was never dragged.
 *  @note DOS VA 0x20d58, 31 bytes. */
undefined4 newwins_frame_get_drag_x(int param_1)

{
  return *(undefined4 *)(param_1 + 0x40);
}

/** @brief The layer of a window or sprite.
 *  @note DOS VA 0x20d78, 31 bytes. */
int newwins_get_layer(NewwinsWindow *window)
{
  return window->layer;
}

/** @brief The first child of a window.
 *  @note DOS VA 0x20d98, 31 bytes. */
undefined4 newwins_get_child(int param_1)

{
  return *(undefined4 *)(param_1 + 0xc);
}

/** @brief The sibling after a window.
 *  @note DOS VA 0x20db8, 31 bytes. */
undefined4 newwins_get_next(int param_1)

{
  return *(undefined4 *)(param_1 + 8);
}

/** @brief The parent of a window.
 *  @note DOS VA 0x20dd8, 30 bytes. */
undefined4 newwins_get_parent(undefined4 *param_1)

{
  return *param_1;
}

/** @brief Sets the directory that sttng.zip is read from.
 *  @note DOS VA 0x20df8, 35 bytes. */
void newwins_set_resource_path(undefined4 param_1)

{
  zip_set_path(&g_resource_zip,param_1);
  return;
}

/** What zip_add_file reads of an archive entry (0x90 bytes). */
struct LooseResourceName {
  char name[13];
  unsigned char directory;         /**< +0x0d 0x20 data directory, 0x40 install directory [inf] */
  char unknown_0e[0x82];
};

/** @brief Registers the nonempty files of a directory as resources.
 *  @note DOS VA 0x20e1b, 246 bytes. */
void newwins_register_directory(int directory_path, undefined4 directory_code)
{
  LooseResourceName resource;
  struct find_t found;
  char pattern[144];
  uint result;

  if (directory_path == 0) {
    sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
  }
  runtime_b0b03(pattern, "%s*.*", directory_path);
  result = _dos_findfirst(pattern, 0, &found);
  while (result == 0) {
    result = _dos_findnext(&found);
  }
  result = _dos_findfirst(pattern, 0, &found);
  while (result == 0) {
    if (found.size != 0) {
      strcpy(resource.name, found.name);
      resource.directory = (unsigned char)directory_code;
      zip_add_file(&g_resource_zip, &resource, found.size);
    }
    result = _dos_findnext(&found);
  }
}

/** @brief Registers a file outside sttng.zip as a resource, or with name 0 every file of the install directory.
 *  @details The result of stat is not checked: a missing file is registered with a random size.
 *  @note DOS VA 0x20f11, 168 bytes. */
void newwins_register_resource(char *name)
{
  LooseResourceName resource;
  struct stat info;
  char path[256];

  if (name != 0) {
    runtime_b0b03(path, "%s%s", &g_data_dir_prefix, name);
    stat(path, &info);
    strcpy(resource.name, name);
    resource.directory = 0x20;
    zip_add_file(&g_resource_zip, &resource, info.st_size);
  }
  else {
    zip_open(&g_resource_zip, 0, 0);
    newwins_register_directory(&g_install_path, 0x40);
  }
}
