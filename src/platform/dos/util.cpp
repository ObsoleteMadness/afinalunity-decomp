/** @file util.cpp
 *  @brief DOS mouse polling and keyboard reading utilities.
 */

#include "platform.h"
#include "types.h"
#include "file_layout.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "diff.h"
#include "lowlevel.h"
#include "util.h"
#include "win.h"
#include "string_casts.h"
#include "mouse_state.h"
#define DOUBLE_CLICK_MIN 0x18          /**< clock units: a second press sooner is a bounce, one later than MAX is a click of its own */
#define DOUBLE_CLICK_MAX 0x5a
#define KEYPAD_HELD_MARK 0xfedc0000     /**< high half of a "key" that tells which keypad keys are held down */

/** Mouse pointer X. [asm] (DOS 0x158384) */
extern "C" int g_mouse_x;  /**< DOS 0x158384 */
/** Mouse pointer Y. [asm] (DOS 0x158388) */
extern "C" int g_mouse_y;  /**< DOS 0x158388 */
/** Flag: the mono-monitor debug menu is active. [asm] (DOS 0x20fc6c) */
extern int g_mono_menu_in;  /**< DOS 0x20fc6c */
/** Pointer to a key override table/byte. [inf] (DOS 0x20fb6c) */
extern signed char *g_keypad_held;  /**< DOS 0x20fb6c */


/**
 * @brief Poll DOS mouse press/release counters, position, and double-click state.
 * @note [asm] DOS VA 0x27bff
 */
void mouse_poll(MouseState *state)
{
  uint total_presses;
  uint press_time;
  uint right_time;
  uint left_time;
  uint left_presses;
  uint right_presses;
  uint press_y;
  uint left_y;
  uint left_x;
  uint press_x;
  uint right_x;
  uint right_y;
  unsigned char prev_down;

  prev_down = 0;
  if (state->buttons != 0) {
    prev_down = 1;
  }
  state->active = 0;

  left_presses = 0;
  left_presses = mouse_press_info(1, LOW_HALF(left_x), LOW_HALF(left_y), (int *)&left_time);
  if (left_presses != 0) {
    press_time = left_time;
    press_x = left_x;
    press_y = left_y;
  }

  right_presses = 0;
  right_presses = mouse_press_info(2, LOW_HALF(right_x), LOW_HALF(right_y), (int *)&right_time);
  if (right_presses != 0) {
    if (left_presses != 0) {
      if ((int)right_time > (int)left_time) {
        press_time = right_time;
        press_x = right_x;
        press_y = right_y;
      }
    }
    else {
      press_time = right_time;
      press_x = right_x;
      press_y = right_y;
    }
  }

  state->left_releases = mouse_release_info(1, LOW_HALF(left_x), LOW_HALF(left_y), (int *)&left_time);
  state->left_presses = left_presses;
  state->right_releases = mouse_release_info(2, LOW_HALF(right_x), LOW_HALF(right_y), (int *)&right_time);
  state->right_presses = right_presses;

  if ((g_mouse_buttons == 3) && (g_mono_menu_in == 0)) {
    mono_menu_modal_loop();
  }
  state->buttons = g_mouse_buttons;

  total_presses = right_presses + left_presses;
  if (total_presses == 0) {
    state->x = g_mouse_x;
    state->y = g_mouse_y;
  }
  else {
    state->x = (ushort)press_x;
    state->y = (ushort)press_y;
    if (state->buttons == 0) {
      state->buttons = 1;
    }
  }

  state->visible = mouse_is_visible();
  if ((total_presses != 0) || (state->buttons != 0)) {
    state->active = 1;
    if (state->double_click_armed) {
      if ((state->last_press_time + DOUBLE_CLICK_MIN < press_time) && (state->last_press_time + DOUBLE_CLICK_MAX > press_time)) {
        state->double_click = 1;
        state->double_click_armed = 0;
      }
      else {
        state->double_click = 0;
        state->double_click_armed = 1;
      }
    }
    else {
      state->double_click_armed = 1;
    }
    state->last_press_time = g_game_clock;
  }
  return;
}

/**
 * @brief Read a pending keyboard scancode/key value, handling 0xFEDC override sentinel.
 * @note [asm] DOS VA 0x283d0
 */
uint key_read(void)
{
  int key;
  int raw;

  raw = key_poll_raw();
  if (raw == 0) {
    return 0;
  }
  if ((raw & 0xffff0000) == KEYPAD_HELD_MARK) {
    raw = *g_keypad_held;
  }
  key = (raw >> 16) & 0xff;
  return key;
}
