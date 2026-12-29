/** @file util.cpp */


#include "colors.h"
#include "fatal.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "awayteam.h"
#include "config.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "lowlevel.h"
#include "menu.h"
#include "sttng.h"
#include "trace.h"
#include "util.h"
#include "string_casts.h"
#include "panel.h"
#include "mouse_state.h"
#include "mono.h"
#include "space_env.h"
#include "codes.h"
#include "clock.h"
#include "combat_art.h"
#include "screen_size.h"
#define LONG_GAUGE 113.0                 /**< pixels from one end of a gauge to the other */
#define SHORT_GAUGE 95.0
#define HALF_OF_256 0x80                 /**< rounds before the shift by 8 */
#define BOTH_BUTTONS 3
#define PRINT_BYTES 255                  /**< longest line of the debug monitor */
#define RELEASE_POLLS 500                /**< how often to look whether the mouse button is up before giving up */
#define CHEAT_WORDS 7                   /**< words of g_cheat_list */
#define KEYPAD_HELD_MARK 0xfedc0000     /**< high half of a "key" that tells which keypad keys are held down */

/** Mouse pointer X. [asm] (DOS 0x158384) */
extern "C" int g_mouse_x;  /**< DOS 0x158384 */

/** Mouse pointer Y. [asm] (DOS 0x158388) */
extern "C" int g_mouse_y;  /**< DOS 0x158388 */

/** Flag latched by flight_warp_out (also tested there). Note: this function mixes movie, palette and window code that has little to do with reactor output. [inf] (DOS 0x20fb74) */
extern int g_flight_cheat_menu_active;  /**< DOS 0x20fb74 */

/** Flag cleared by flight_warp_out. [inf] (DOS 0x20fb78) */
extern int g_flight_cheat_menu_deadline;  /**< DOS 0x20fb78 */

/** Selected menu item, 0xffffffff = none. [inf] (DOS 0x1680f0) */
extern int g_menu_selected;  /**< DOS 0x1680f0 */

/** Non-zero when the monochrome debug monitor output is enabled. [asm] (DOS 0x1896ac) */
extern int g_mono_enabled;  /**< DOS 0x1896ac */

/** Saved text attribute byte for the monochrome monitor. [inf] (DOS 0x1032b8) */
extern byte g_mono_saved_attr;  /**< DOS 0x1032b8 */

/** Set to 1 while key_poll_raw is waiting on the keyboard. [inf] (DOS 0x20fb68) */
extern int g_key_polling;  /**< DOS 0x20fb68 */

/** Cheat-word matcher active flag (1 = collecting letters). [inf] (DOS 0x20fb64) */
extern int g_cheat_active;  /**< DOS 0x20fb64 */

/** Cheat enable flag, copied from g_flight_cheat_menu_active state. [inf] (DOS 0x20fb70) */
extern int g_cheat_enabled;  /**< DOS 0x20fb70 */

/** Index of the cheat word being matched (-1 = none). [inf] (DOS 0x10332c) */
extern int g_cheat_match_index;  /**< DOS 0x10332c */

/** Position in the current cheat word. [inf] (DOS 0x20fb60) */
extern int g_cheat_pos;  /**< DOS 0x20fb60 */


/** One key press, split up. */


/** The panel data. [asm] DOS 0x1896a4. */
extern SpcEnv *g_space_env;  /**< DOS 0x1896a4 */
/** The debug monitor's window. */
/** Text formatted by mono_print, 0x100 bytes. [asm] DOS 0x20fa5c. */
extern char g_mono_text[];  /**< DOS 0x20fa5c */
/** Text cursor of the debug monitor. [asm] DOS 0x20fb5c, 0x20fb5d. */
extern unsigned char g_mono_column;  /**< DOS 0x20fb5c */
extern unsigned char g_mono_row;  /**< DOS 0x20fb5d */
/** Keypad keys held down, ended by -1. [asm] DOS 0x20fb6c. */
extern signed char *g_keypad_held;  /**< DOS 0x20fb6c */
/** The last key, split up. [asm] DOS 0x20fb7c. */
extern KeyState g_key;  /**< DOS 0x20fb7c */
/** The last command code. [asm] DOS 0x1032bc. */
extern int g_key_command;  /**< DOS 0x1032bc */
/** Command code of each keypad key. [asm] DOS 0x1031a4. */
#define SCAN_KEYPAD_HOME 0x47             /**< the first scan code of the table */
#define KEYPAD_CODES 19
extern int g_keypad_codes[KEYPAD_CODES];  /**< DOS 0x1032c0: the key code of each scan code from SCAN_KEYPAD_HOME on */
/** The word that must be typed next. [asm] DOS 0x10330c. */
extern signed char g_cheat_word[];  /**< DOS 0x10330c */
/** The seven second words. [asm] DOS 0x103330. */
extern signed char *g_cheat_list[];  /**< DOS 0x103330 */
/** The clock as a signed number. */
#define g_clock g_game_clock


void menu_button_draw_released(PanelTextButton *button);

/** @brief Resets the mouse record: pointer in the middle of the screen, no buttons, full-screen limits; shows the pointer.
 *  @note [asm] DOS VA 0x27a54, 160 bytes. */
void mono_mouse_reset(MouseState *mouse)
{
  mouse->x = SCREEN_CENTRE_X;
  mouse->y = SCREEN_CENTRE_Y;
  mouse->buttons = 0;
  mouse->active = 0;
  mouse->double_click = 0;
  mouse->visible = 1;
  mouse->always_one = 1;
  mouse->left_releases = 0;
  mouse->left_presses = 0;
  mouse->right_releases = 0;
  mouse->right_presses = 0;
  mouse_state_show(mouse);
  mouse_set_range_x(0,SCREEN_WIDTH - 1);
  mouse_set_range_y(0,SCREEN_HEIGHT - 1);
}

/** @brief Waits (at most 500 polls) until no mouse button is down, then clears the mouse record.
 *  @note [asm] DOS VA 0x27af4, 106 bytes. */
void mouse_wait_release(MouseState *mouse)
{
  int presses;
  int buttons;
  int polls;
  unsigned short x;
  unsigned short y;

  polls = 0;
  while (1) {
    polls++;
    presses = mouse_press_info(BOTH_BUTTONS,&x,&y,&buttons);
    if ((g_mouse_buttons == 0 && presses == 0) || polls >= RELEASE_POLLS) {
      break;
    }
  }
  mouse_clear_buttons(mouse);
}

/** @brief Discards pending presses of both buttons and clears the button fields of the mouse record.
 *  @note [asm] DOS VA 0x27b5e, 161 bytes; Mac TrekGame.ppc 0x1903cc. */
void mouse_clear_buttons(MouseState *mouse)
{
  int presses;
  int buttons;
  unsigned short x;
  unsigned short y;

  presses = mouse_press_info(BOTH_BUTTONS,&x,&y,&buttons);
  presses = mouse_press_info(BOTH_BUTTONS,&x,&y,&buttons);
  mouse->buttons = 0;
  mouse->active = 0;
  mouse->double_click_armed = 0;
  mouse->last_press_time = 0;
  mouse->left_releases = 0;
  mouse->left_presses = 0;
  mouse->right_releases = 0;
  mouse->right_presses = 0;
}

/** @brief Puts the pointer back where it was and shows or hides it.
 *  @note DOS VA 0x27e1f, 71 bytes. */
void mouse_restore_state(MouseState *state)

{
  mouse_set_position((ushort)state->x,(ushort)state->y);
  if (state->visible != '\0') {
    mouse_show();
  }
  else {
    mouse_hide();
  }
  return;
}

/** @brief Marks the mouse state visible and shows the pointer.
 *  @note Mac TrekGame.ppc: 0x1906ec.
 *  @note DOS VA 0x27e66, 28 bytes. */
void mouse_state_show(MouseState *state)

{
  state->visible = 1;
  mouse_show();
  return;
}

/** @brief Marks the mouse state hidden and hides the pointer.
 *  @note DOS VA 0x27e82, 28 bytes. */
void mouse_state_hide(MouseState *state)

{
  state->visible = 0;
  mouse_hide();
  return;
}

/** @brief printf to the monochrome debug monitor (or its RAM copy) at the text cursor, scrolling as needed.
 *  @note [asm] DOS VA 0x27eac, 347 bytes. */
extern "C" void mono_print(const char *format,...)
{
  va_list args;
  unsigned char *cell;
  int i;
  int length;

  i = 0;
  va_start(args,format);
  if (format == 0 || g_mono_enabled == 0) {
    va_end(args);
    return;
  }
  length = vsprintf(g_mono_text,format,args);
  if (length > PRINT_BYTES) {
    sttng_fatal_error(EXIT_PRINT_OVERFLOW,"MonoPrint buffer compromised.",EXIT_PRINT_OVERFLOW);
  }
  va_end(args);
  if (g_mono_stdio_buf != 0) {
    cell = (unsigned char *)(g_mono_stdio_buf + (g_mono_row * MONO_ROW_BYTES + g_mono_column * 2));
  }
  else {
    cell = (unsigned char *)(g_mono_row * MONO_ROW_BYTES + g_mono_column * 2 + MONO_PAGE);
  }
  while (g_mono_text[i] != (char)0) {
    if (g_mono_text[i] == '\n') {
      cell = mono_newline();
      ++i;
    }
    else {
      *cell++ = g_mono_text[i++];
      *cell++ = g_mono_saved_attr;
    }
    ++g_mono_column;
    if (g_mono_column > MONO_LAST_COLUMN) {
      cell = mono_newline();
    }
  }
  if (g_mono_print_window->active == 0) {
    g_mono_print_window->to_front();
  }
  if (*&g_mono_print_window->minimized == (char)0) {
    g_mono_print_window->draw_text_window(0);
  }
}

/** @brief Moves the debug monitor's cursor to the start of the next line, scrolling at the bottom.
 *  @return address of the character cell at the cursor
 *  @note [asm] DOS VA 0x28007, 137 bytes. */
unsigned char *mono_newline(void)
{
  g_mono_column = 0;
  ++g_mono_row;
  if (g_mono_row > MONO_LAST_ROW) {
    mono_scroll();
    g_mono_row = MONO_LAST_ROW;
  }
  if (g_mono_stdio_buf != 0) {
    return (unsigned char *)(g_mono_stdio_buf + (g_mono_row * MONO_ROW_BYTES + g_mono_column * 2));
  }
  else {
    return (unsigned char *)(g_mono_row * MONO_ROW_BYTES + g_mono_column * 2 + MONO_PAGE);
  }
}

/** @brief Scrolls the monochrome text page (or its RAM copy) up one row and blanks the last row.
 *  @note DOS VA 0x28090, 127 bytes. */
void mono_scroll(void)

{
  if (g_mono_stdio_buf != 0) {
    memmove(g_mono_stdio_buf,g_mono_stdio_buf + MONO_ROW_BYTES,MONO_LAST_ROW * MONO_ROW_BYTES);
    memset(g_mono_stdio_buf + MONO_LAST_ROW * MONO_ROW_BYTES,0,MONO_ROW_BYTES);
  }
  else {
    memmove(MONO_PAGE,MONO_PAGE + MONO_ROW_BYTES,MONO_LAST_ROW * MONO_ROW_BYTES);
    memset(MONO_PAGE + MONO_LAST_ROW * MONO_ROW_BYTES,0,MONO_ROW_BYTES);
  }
  return;
}

/** @brief Sets the column and row where mono_print writes next.
 *  @note DOS VA 0x2810f, 33 bytes. */
void mono_set_cursor(byte column,byte row)

{
  g_mono_column = column;
  g_mono_row = row;
  return;
}

/** @brief Sets the text attribute kept for monochrome output.
 *  @note DOS VA 0x28130, 25 bytes. */
void mono_set_attribute(byte attribute)

{
  g_mono_saved_attr = attribute;
  return;
}

/** @brief Clears the monochrome text page, homes its cursor and redraws the text window unless it is minimized.
 *  @note DOS VA 0x28149, 148 bytes. */
void mono_clear(void)

{
  if (g_mono_enabled != 0) {
    if (g_mono_stdio_buf != 0) {
      memset(g_mono_stdio_buf,0,MONO_PAGE_BYTES);
    }
    else {
      memset(MONO_PAGE,0,MONO_PAGE_BYTES);
    }
    g_mono_column = 0;
    g_mono_row = 0;
    if (g_mono_print_window->active == 0) {
      g_mono_print_window->to_front();
    }
    if (!g_mono_print_window->minimized) {
      g_mono_print_window->draw_text_window(0);
    }
  }
  return;
}

/** @brief A random number from 0 to limit (the low byte of rand scaled and rounded).
 *  @note [asm] DOS VA 0x281dd, 139 bytes. */
unsigned util_random_below(unsigned limit)
{
  unsigned value;

  value = rand();
  value &= 0xff;
  value *= limit;
  value += HALF_OF_256;
  value >>= 8;
  if (value > limit) {
    FATAL_ERROR("Rog was right, but...  we will never see this.", "..\\lib\\util.cpp", 0xd7);
  }
  return value;
}

/** @brief Starts key capture so that held keys can be polled.
 *  @note Mac TrekGame.ppc: 0x1996f8.
 *  @note DOS VA 0x28274, 32 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 90% identical).
 */
void key_enable_held(void)

{
  g_key_polling = 1;
  keypad_capture_start();
  return;
}

/** @brief Stops key capture and polling.
 *  @note DOS VA 0x28294, 32 bytes. */
void key_disable_held(void)

{
  g_key_polling = 0;
  keypad_capture_stop();
  return;
}

/** @brief Takes one key from the BIOS buffer and passes its character to the cheat-word matcher.
 *  @return scan code and character, 0 when no key is waiting
 *  @note [asm] DOS VA 0x282b4, 94 bytes. */
short key_read_one(void)
{
  int key;

  key = 0;
  if (bios_kbd_access(1) == 0) {
    return 0;
  }
  key = bios_kbd_access(0);
  if (key != 0) {
    cheat_word_matcher(key & 0xff);
  }
  return key;
}

/** @brief Empties the BIOS key buffer, passing each character to the cheat-word matcher.
 *  @return the last key, 0 when none was waiting
 *  @note [asm] DOS VA 0x28312, 87 bytes. */
short key_read_last(void)
{
  int key;

  key = 0;
  while (bios_kbd_access(1) != 0) {
    key = bios_kbd_access(0);
    if (key != 0) {
      cheat_word_matcher(key & 0xff);
    }
  }
  return key;
}

/** @brief Polls the keyboard and returns the scan code in bits 8-15, 0 for no key.
 *  @note [asm] DOS VA 0x28369, 103 bytes. */
int key_read_scancode(void)
{
  int key;
  int scan;

  key = key_poll_raw();
  if (key == 0) {
    return 0;
  }
  if ((key & 0xffff0000) == KEYPAD_HELD_MARK) {
    key = *g_keypad_held;
  }
  scan = (key >> 0x10) & 0xff;
  key = (key >> 0x10) & 0xff00;
  return key;
}

/** @brief Polls the keyboard and splits the key into the key record.
 *  @return the key record, all zero when no key is waiting
 *  @note [asm] DOS VA 0x28429, 215 bytes. */
KeyState *key_read_struct(void)
{
  int key;

  key = key_poll_raw();
  if (key == 0) {
    g_key.character = 0;
    g_key.scan = 0;
    g_key.shift = 0;
    g_key.held = 0;
    return &g_key;
  }
  if ((key & 0xffff0000) == KEYPAD_HELD_MARK) {
    g_key.character = 0;
    g_key.scan = 0;
    g_key.shift = key & 0xffff;
    g_key.held = g_keypad_held;
    return &g_key;
  }
  g_key.character = key & 0xff;
  g_key.scan = (key >> 0x10) & 0xff00;
  g_key.shift = (key >> 0x10) & 0xff;
  g_key.held = 0;
  return &g_key;
}

/** @brief Reads the keyboard: key in the high word and shift state in the low word.
 *  @return 0xfedc in the high word when keypad keys are held (g_keypad_held then lists them)
 *  @note [asm] DOS VA 0x28500, 167 bytes. */
int key_poll_raw(void)
{
  int key;

  key = 0;
  g_keypad_held = 0;
  if (g_key_polling == 0) {
    key = key_read_one() << 0x10;
    key |= bios_kbd_access(2);
    return key;
  }
  g_keypad_held = (signed char *)keypad_held_list();
  if (g_keypad_held == 0 || *g_keypad_held == -1) {
    key = key_read_last() << 0x10;
    key |= bios_kbd_access(2);
  }
  else {
    key = key_read_last() & 0xffff;
    key |= KEYPAD_HELD_MARK;
  }
  return key;
}

/** @brief Takes the next command code out of a key record: held keypad keys first, then the scan code.
 *  @return the code, 0 when the record is used up
 *  @note [asm] DOS VA 0x285a7, 178 bytes. */
int key_to_command_code(KeyState *key)
{
  if (key->held != 0) {
    g_key_command = *key->held++;
    if (g_key_command == -1) {
      if (key->shift != 0) {
        g_key_command = key->shift & 0xff00;
      }
      else {
        g_key_command = 0;
      }
      key->held = 0;
    }
    else {
      g_key_command = (g_keypad_codes - SCAN_KEYPAD_HOME)[g_key_command];
    }
  }
  else if (key->scan != 0) {
    g_key_command = key->scan;
    key->scan = 0;
  }
  else {
    g_key_command = 0;
  }
  return g_key_command;
}

/** @brief Follows typed letters and digits: "makeitso" turns the cheats on; afterwards a second word can be typed.
 *  @note [asm] DOS VA 0x28659, 461 bytes. */
void cheat_word_matcher(int key)
{
  int i;

  key = tolower(key);
  if ((key < 'a' || key > 'z') && (key < '0' || key > '9')) {
    return;
  }
  if (g_cheat_active == 1) {
    g_flight_cheat_menu_active = 0;
    g_cheat_enabled = 0;
    g_cheat_match_index = -1;
    g_cheat_pos = 0;
    g_cheat_active = 0;
    return;
  }
  if (g_cheat_active == 2) {
    for (i = 0; i < CHEAT_WORDS; i++) {
      if (*g_cheat_list[i] == key) {
        strcpy(g_cheat_word,g_cheat_list[i]);
        g_cheat_active = 0;
        g_cheat_match_index = i;
        break;
      }
    }
    if (g_cheat_match_index == -1) {
      g_cheat_active = 1;
    }
  }
#if defined(FIX_1995_BUGS)
  /* the first letter took the first word of the list: go over to another one that begins with what was typed */
  if (g_cheat_word[g_cheat_pos] != key && g_cheat_match_index >= 0 && strcmp((char *)g_cheat_word,(char *)g_cheat_list[g_cheat_match_index]) == 0) {
    for (i = 0; i < CHEAT_WORDS; i++) {
      if (strncmp((char *)g_cheat_list[i],(char *)g_cheat_word,g_cheat_pos) == 0 && g_cheat_list[i][g_cheat_pos] == key) {
        strcpy((char *)g_cheat_word,(char *)g_cheat_list[i]);
        g_cheat_match_index = i;
        break;
      }
    }
  }
#endif
  if (g_cheat_word[g_cheat_pos] != key) {
    strcpy(g_cheat_word,"makeitso");
    if (g_cheat_word[0] == key) {
      g_cheat_pos = 1;
    }
    else if (*&g_flight_cheat_menu_deadline < g_clock) {
      g_cheat_active = 1;
    }
    return;
  }
  ++g_cheat_pos;
  mono_print("%c\n",key);
  if (strlen(g_cheat_word) <= g_cheat_pos) {
    if (g_flight_cheat_menu_active != 0) {
      g_cheat_enabled = 1;
    }
    else {
      g_cheat_enabled = 0;
      g_cheat_active = 2;
    }
    g_flight_cheat_menu_active = 1;
    g_flight_cheat_menu_deadline = 0;
    g_cheat_pos = 0;
  }
}

/** @brief Clears a panel control and enables it.
 *  @note DOS VA 0x28834, 203 bytes. */
void PanelItem::init()

{
  this->visible = 1;
  this->left = 0;
  this->top = 0;
  this->right = 0;
  this->bottom = 0;
  this->type = 0;
  this->widget = 0;
  this->sound = 0;
  this->enabled = 0;
  this->unused_flag = 0;
  this->help_text = 0;
  this->on_over = 0;
  this->on_press = 0;
  this->on_click = 0;
  this->on_release = 0;
  this->next_in_ring = 0;
  this->unused_value = 0;
  this->next_click = 0;
  this->has_draw = 0;
  this->draw = 0;
  return;
}

/** @brief Returns the page that a tab stands for.
 *  @note DOS VA 0x288ff, 31 bytes. */
int util_control_get_value(PanelLamp *control)

{
  return control->panel;
}

/** @brief Clears the pressed state of n page tabs.
 *  @note DOS VA 0x2891e, 56 bytes. */
void util_tabs_clear(PanelLamp *tabs,uint count)

{
  uint i;
  
  for (i = 0; i < count; i++) {
    tabs[i].lit = 0;
  }
  return;
}

/** Lets a pressed control go at once when its release time is more than 15 seconds away: the clock was set back. */
#define LIMIT_RELEASE_TIME(control) \
  if (control->time - g_clock > 0) { \
    wait = control->time - g_clock; \
  } \
  else { \
    wait = -(control->time - g_clock); \
  } \
  if (wait > SECONDS(15)) { \
    control->time = g_clock; \
  }

/** @brief Switches a check box off (at most every 0x24 clock units) and redraws it.
 *  @note [asm] DOS VA 0x28956, 136 bytes. */
void checkbox_switch_off(PanelCheckbox *box)
{
  int wait;

  LIMIT_RELEASE_TIME(box);
  if (box->time <= g_clock) {
    box->on = 0;
    box->time = g_clock + SECOND_PART(8);
    color_box_draw(box);
  }
}

/** @brief Switches a check box on (at most every 0x24 clock units) and redraws it.
 *  @note [asm] DOS VA 0x289de, 136 bytes. */
void checkbox_switch_on(PanelCheckbox *box)
{
  int wait;

  LIMIT_RELEASE_TIME(box);
  if (box->time <= g_clock) {
    box->on = 1;
    box->time = g_clock + SECOND_PART(8);
    color_box_draw(box);
  }
}

/** The place of the pointer, for the gauges below. */
#define GAUGE_POINTER() \
  a = g_mouse_x; \
  b = g_mouse_y

/** @brief Mouse handler: sets a gauge to 0-100 from the pointer's position along its 113 pixels. */
void util_gauge_drag_percent(Gauge *gauge)
{
  int a;
  int b;
  float t;
  GAUGE_POINTER();
  if (a <= gauge->left) {
    gauge->value = 0;
  } else if (gauge->left + 0x71 <= a) {
    gauge->value = 100;
  } else {
    a -= gauge->left;
    t = a / LONG_GAUGE * 100.0;
    gauge->value = t;
  }
  gauge->draw();
}

/** @brief Mouse handler: sets a gauge to 0-10 from the pointer's position along its 113 pixels. */
void util_gauge_drag_speed(Gauge *gauge)
{
  int a;
  int b;
  float t;
  GAUGE_POINTER();
  if (a <= gauge->left) {
    gauge->value = 0;
  } else if (gauge->left + 3 >= a) {
    gauge->value = 1;
  } else {
    a -= gauge->left;
    t = a / LONG_GAUGE * 10.0;
    gauge->value = t;
  }
  gauge->draw();
}

/** @brief Mouse handler: sets a gauge to 0-10 from the pointer's position along its 95 pixels.
 *  @note DOS VA 0x28b78, 137 bytes. */
void util_gauge_drag_impulse(Gauge *gauge)
{
  int a;
  int b;
  float t;
  GAUGE_POINTER();
  if (a <= gauge->left) {
    gauge->value = 0;
  } else if (gauge->left + 0x60 <= a) {
    gauge->value = 10 /* tenths: full */;
  } else {
    a -= gauge->left;
    t = a / SHORT_GAUGE * 10.0;
    gauge->value = t;
  }
  gauge->draw();
}

/** @brief Draws a flashing button released when its time is over.
 *  @return 1 when it was redrawn
 *  @note [asm] DOS VA 0x28c01, 161 bytes. */
bool button_release_if_due(PanelButton *button)
{
  int wait;

  if ((char)button->pressed == (char)0) {
    return 0;
  }
  if (button->locked != (char)0) {
    return 0;
  }
  LIMIT_RELEASE_TIME(button);
  if (g_clock < button->time) {
    return 0;
  }
  button_draw_released(button);
  return 1;
}

/** @brief Draws a flashing button released: clears its rectangle and draws the normal image.
 *  @note [asm] DOS VA 0x28ca2, 130 bytes. */
void button_draw_released(PanelButton *button)
{
  cpputils_fill_rect(button->picture.left,button->picture.top,button->picture.right,button->picture.bottom,0);
  screen_draw_transparent(button->picture.left,button->picture.top,button->image);
  screen_mark_dirty(button->picture.left,button->picture.top,button->picture.right,button->picture.bottom);
  button->time = g_clock + SECOND_PART(4);
  button->pressed = 0;
}

/** @brief Lights a button; a locked button blinks instead.
 *  @note [asm] DOS VA 0x28d24, 277 bytes. */
void button_press(PanelButton *button)
{
  if (button->locked != (char)0) {
    if (button->time < g_clock) {
      if ((char)button->pressed != (char)0) {
        screen_draw_transparent(button->picture.left,button->picture.top,button->image);
        screen_mark_dirty(button->picture.left,button->picture.top - 1,button->picture.right,button->picture.bottom);
        button->pressed = 0;
      }
      else {
        screen_draw_transparent(button->picture.left,button->picture.top,button->pressed_image);
        screen_mark_dirty(button->picture.left,button->picture.top - 1,button->picture.right,button->picture.bottom);
        button->pressed = 1;
      }
    }
  }
  else {
    screen_draw_transparent(button->picture.left,button->picture.top,button->pressed_image);
    screen_mark_dirty(button->picture.left,button->picture.top - 1,button->picture.right,button->picture.bottom);
    button->pressed = 1;
  }
  button->time = g_clock + SECOND_PART(2);
}

/** @brief Draws a lit menu button released when its time is over, and redraws its menu.
 *  @return 1 when it was redrawn
 *  @note [asm] DOS VA 0x28e39, 214 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
bool menu_button_release_if_due(PanelTextButton *button)
{
  int wait;

  if ((char)button->pressed == (char)0) {
    return 0;
  }
  LIMIT_RELEASE_TIME(button);
  if (g_clock < button->time) {
    return 0;
  }
  if (button->selectable == 0) {
    if (button->menu->open != 0) {
      menu_heading_close(button->menu);
    }
    else {
      menu_heading_open(button->menu);
    }
  }
  else if (button->locked != (char)0) {
    return 0;
  }
  menu_button_draw_released(button);
  return 1;
}

/** The text of a menu button; it moves right when an icon stands before it. */
#define DRAW_MENU_BUTTON_TEXT() \
  if (button->text != 0) { \
    screen_select_font(FONT_BLUE); \
    if (button->selectable != 0) { \
      screen_draw_string(button->text_x + 0xf,button->text_y,button->text); \
    } \
    else { \
      screen_draw_string(button->text_x,button->text_y,button->text); \
    } \
  }

/** @brief Draws a menu button released, with its text.
 *  @note [asm] DOS VA 0x28f0f, 255 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
void menu_button_draw_released(PanelTextButton *button)
{
  int wait;

  LIMIT_RELEASE_TIME(button);
  screen_draw_transparent(button->picture.left,button->picture.top,button->image);
  DRAW_MENU_BUTTON_TEXT();
  screen_mark_dirty(button->picture.left,button->picture.top,button->picture.right,button->picture.bottom);
  button->time = g_clock + SECOND_PART(4);
  button->pressed = 0;
}

/** Shows a button pressed. */
#define DRAW_BUTTON_PRESSED() \
  screen_draw_transparent(button->picture.left,button->picture.top,button->pressed_image); \
  screen_mark_dirty(button->picture.left,button->picture.top,button->picture.right,button->picture.bottom); \
  button->pressed = 1

/** @brief Presses a menu button: opens its menu, or selects it (and blinks it when it is locked).
 *  @note [asm] DOS VA 0x2900e, 702 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
void menu_button_press(PanelTextButton *button)
{
  int wait;

  LIMIT_RELEASE_TIME(button);
  if (button->selectable == 0) {
    if (button->time < g_clock) {
      if (button->menu->open != 0) {
        menu_heading_close(button->menu);
      }
      else {
        menu_heading_open(button->menu);
      }
      screen_draw_transparent(button->picture.left,button->picture.top,button->image);
      DRAW_MENU_BUTTON_TEXT();
      button->time = g_clock + SECOND_PART(4);
      button->pressed = 0;
      screen_mark_dirty(button->picture.left,button->picture.top,button->picture.right,button->picture.bottom);
      g_menu_selected = -1;
    }
  }
  else {
    if (button->locked != (char)0) {
      if (button->time < g_clock) {
        if ((char)button->pressed != (char)0) {
          screen_draw_transparent(button->picture.left,button->picture.top,button->image);
          screen_mark_dirty(button->picture.left,button->picture.top,button->picture.right,button->picture.bottom);
          button->pressed = 0;
          exit_engage_command(0);
        }
        else {
          DRAW_BUTTON_PRESSED();
        }
      }
    }
    else {
      DRAW_BUTTON_PRESSED();
    }
    DRAW_MENU_BUTTON_TEXT();
    button->time = g_clock + SECOND_PART(4);
    g_menu_selected = button->item;
  }
}

/** @brief Draws a pressed toggle button released when its time is over.
 *  @return 1 when it was redrawn
 *  @note [asm] DOS VA 0x292cc, 143 bytes. */
bool toggle_release_if_due(PanelToggle *button)
{
  int wait;

  LIMIT_RELEASE_TIME(button);
  if (button->pressed == (char)0) {
    return 0;
  }
  if (g_clock < button->time) {
    return 0;
  }
  toggle_draw_released(button);
  return 1;
}

/** @brief Draws a toggle button and its lamp released.
 *  @note [asm] DOS VA 0x2935b, 117 bytes; Mac TrekGame.ppc 0x192040. */
void toggle_draw_released(PanelToggle *button)
{
  screen_draw_transparent(button->left,button->top,button->image);
  screen_draw_transparent(button->light_x,button->light_y,button->light);
  screen_mark_dirty(button->left,button->top,button->right,button->bottom);
  button->time = 0;
  button->pressed = 0;
}

/** @brief Draws a toggle button and its lamp pressed.
 *  @note [asm] DOS VA 0x293d0, 125 bytes. */
void toggle_draw_pressed(PanelToggle *button)
{
  screen_draw_transparent(button->left,button->top,button->pressed_image);
  screen_draw_transparent(button->light_x - 1,button->light_y + 1,button->pressed_light);
  screen_mark_dirty(button->left,button->top,button->right,button->bottom);
  button->time = g_clock + SECOND_PART(8);
  button->pressed = 1;
}

/** @brief Click callback of the debug toggle: flips the option, chooses the matching images and redraws the button.
 *  @note [asm] DOS VA 0x2944d, 146 bytes. */
void toggle_debug_option(PanelToggle *button)
{
  g_space_env->delegate_on = !g_space_env->delegate_on;
  if ((char)g_space_env->delegate_on != (char)0) {
    button->light = g_space_env->art[ART_ON];
    button->pressed_light = g_space_env->art[ART_OFF];
  }
  else {
    button->light = g_space_env->art[ART_OFF];
    button->pressed_light = g_space_env->art[ART_ON];
  }
  toggle_draw_released(button);
}

/** @brief Adds toggle buttons first..last of the panel to a click-area list, released and with the debug callback.
 *  @param count number of areas in the list, updated
 *  @note [asm] DOS VA 0x294df, 322 bytes. */
void toggle_add_click_areas(Panel *list,unsigned first,unsigned last,int *count)
{
  unsigned i;
  PanelToggle *button;

  for (i = first; i <= last; i++) {
    button = &g_space_env->toggles[i];
    button->pressed = 0;
    button->time = 0;
    list->items[*count].type = PANEL_TOGGLE;
    list->items[*count].widget = button;
    TAKE_CLICK_AREA(list->items[*count], g_space_env->toggles[i]);
    list->items[*count].help_text = "DEBUG: Toggle";
    list->items[*count].on_press = (PanelHandler *)toggle_draw_pressed;
    ++*count;
  }
}

/* ---- the globals that this module owns ---- */
byte g_mono_saved_attr = 1;
int g_key_command = -1;
int g_keypad_codes[KEYPAD_CODES] = {0x4700, 0x4800, 0x4900, 0x4a00, 19200, 0x4c00, 0x4d00, 0x4e00, 0x4f00, 0x5000, 0x5100, 0x5200,
    0x5300, 3840, 7168, 0x3700, 0x5300, 0x3500, 0x3900};
signed char g_cheat_word[32] = {109, 97, 107, 101, 105, 116, 115, 111};
int g_cheat_match_index = -1;
signed char *g_cheat_list[7] = {(signed char *)"august13", (signed char *)"carly", (signed char *)"intelinside",
    (signed char *)"excruciating", (signed char *)"shesdeadjim", (signed char *)"illogical", (signed char *)"scotty"};
int g_mouse_x;
int g_mouse_y;
int g_mouse_buttons;
int g_menu_selected = -1;
int g_mono_enabled;
char g_mono_text[256];
unsigned char g_mono_column;
unsigned char g_mono_row;
int g_cheat_pos;
int g_cheat_active;
int g_key_polling;
signed char *g_keypad_held;
int g_cheat_enabled;
int g_flight_cheat_menu_active;
int g_flight_cheat_menu_deadline;
KeyState g_key;
