/** @file util.cpp */

#define NOPROTO_mono_scroll
#define NOPROTO_mono_clear
#define NOPROTO_key_enable_held
#define NOPROTO_key_disable_held
#define NOPROTO_mono_newline
#define NOPROTO_key_read_one
#define NOPROTO_key_read_last
#define NOPROTO_key_read_scancode
#define NOPROTO_key_read_struct
#define NOPROTO_key_poll_raw

#define NOPROTO_mono_print
#define NOPROTO_mouse_set_range_x
#define NOPROTO_mouse_set_range_y
#define NOPROTO_mouse_wait_release
#define NOPROTO_mouse_clear_buttons
#define NOPROTO_util_random_below
#define NOPROTO_key_to_command_code
#define NOPROTO_cheat_word_matcher
#define NOPROTO_checkbox_switch_off
#define NOPROTO_checkbox_switch_on
#define NOPROTO_button_release_if_due
#define NOPROTO_button_press
#define NOPROTO_menu_button_release_if_due
#define NOPROTO_menu_button_draw_released
#define NOPROTO_menu_button_press
#define NOPROTO_toggle_release_if_due
#define NOPROTO_toggle_draw_released
#define NOPROTO_toggle_draw_pressed
#define NOPROTO_toggle_debug_option
#define NOPROTO_toggle_add_click_areas
#define NOPROTO_mono_mouse_reset
#define NOPROTO_button_draw_released
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "panel.h"
#include "mono.h"
#include "space_env.h"

/** Mouse pointer X. [asm] (DOS 0x158384) */
extern int g_mouse_x;  /**< DOS 0x158384 */

/** Mouse pointer Y. [asm] (DOS 0x158388) */
extern int g_mouse_y;  /**< DOS 0x158388 */

/** Flag latched by flight_combined_reactor_output (also tested there). Note: this function mixes movie, palette and window code that has little to do with reactor output. [inf] (DOS 0x20fb74) */
extern int g_flight_cheat_menu_active;  /**< DOS 0x20fb74 */

/** Flag cleared by flight_combined_reactor_output. [inf] (DOS 0x20fb78) */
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


/** The mouse record of the window code (0x30 bytes). */
struct MouseState {
  char visible;                   /**< +0x00 the pointer is shown */
  char pressed;                   /**< +0x01 [inf] */
  char double_click;                  /**< +0x02 [inf] */
  char double_click_armed;              /**< +0x03 [inf] */
  char reserved_04;
  char unused_05;
  short reserved_06;
  int last_press_time;
  int x;                          /**< +0x0c */
  int y;                          /**< +0x10 */
  int reserved_14[2];
  int buttons;
  int press_counts[4];
};
/** One key press, split up. */
struct KeyState {
  int shift;                      /**< +0x00 shift state, or the raw low word when keypad keys are held */
  int character;                  /**< +0x04 */
  int scan;                       /**< +0x08 scan code in bits 8-15 */
  signed char *held;              /**< +0x0c list of held keypad keys, ended by -1; 0 when none */
};


/** The panel data. [asm] DOS 0x1896a4. */
extern SpcEnv *g_space_env;  /**< DOS 0x1896a4 */
/** The debug monitor's window. */
#define g_mono_window (*(MonoWindow **)&g_mono_print_window)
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
extern int g_keypad_codes[];  /**< DOS 0x1031a4 */
/** The word that must be typed next. [asm] DOS 0x10330c. */
extern signed char g_cheat_word[];  /**< DOS 0x10330c */
/** The seven second words. [asm] DOS 0x103330. */
extern signed char *g_cheat_list[];  /**< DOS 0x103330 */
/** The clock as a signed number. */
#define g_clock (*(int *)&g_game_clock)

void mono_scroll(void);
void mono_clear(void);
void key_enable_held(void);
void key_disable_held(void);

int crt_rand(void);
int crt_vsprintf(char *text, const char *format, void *args);
unsigned char *mono_newline(void);
short key_read_one(void);
short key_read_last(void);
int key_read_scancode(void);
KeyState *key_read_struct(void);
int key_poll_raw(void);
void mono_print(char *format,...);
void mouse_set_range_x(short left,short right);
void mouse_set_range_y(short top,short bottom);
void mouse_clear_buttons(MouseState *mouse);
void cheat_word_matcher(int key);
void button_draw_released(PanelButton *button);
void menu_button_draw_released(PanelTextButton *button);
void toggle_draw_released(PanelToggle *button);
void toggle_draw_pressed(PanelToggle *button);

/** @brief Resets the mouse record: pointer in the middle of the screen, no buttons, full-screen limits; shows the pointer.
 *  @note [asm] DOS VA 0x27a54, 160 bytes. */
void mono_mouse_reset(MouseState *mouse)
{
  mouse->x = 0x140;
  mouse->y = 0xf0;
  mouse->buttons = 0;
  mouse->pressed = 0;
  mouse->double_click = 0;
  mouse->visible = 1;
  mouse->unused_05 = 1;
  mouse->press_counts[1] = 0;
  mouse->press_counts[0] = 0;
  mouse->press_counts[3] = 0;
  mouse->press_counts[2] = 0;
  mouse_state_show((byte *)mouse);
  mouse_set_range_x(0,0x27f);
  mouse_set_range_y(0,0x1df);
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
    presses = mouse_press_info(3,&x,&y,&buttons);
    if ((g_mouse_buttons == 0 && presses == 0) || polls >= 500) {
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

  presses = mouse_press_info(3,&x,&y,&buttons);
  presses = mouse_press_info(3,&x,&y,&buttons);
  mouse->buttons = 0;
  mouse->pressed = 0;
  mouse->double_click_armed = 0;
  mouse->last_press_time = 0;
  mouse->press_counts[1] = 0;
  mouse->press_counts[0] = 0;
  mouse->press_counts[3] = 0;
  mouse->press_counts[2] = 0;
}

/** @brief Puts the pointer back where it was and shows or hides it.
 *  @note DOS VA 0x27e1f, 71 bytes. */
void mouse_restore_state(char *state)

{
  mouse_set_position(*(ushort *)(state + 0xc),*(ushort *)(state + 0x10));
  if (*state != '\0') {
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
void mouse_state_show(byte *state)

{
  *state = 1;
  mouse_show();
  return;
}

/** @brief Marks the mouse state hidden and hides the pointer.
 *  @note DOS VA 0x27e82, 28 bytes. */
void mouse_state_hide(byte *state)

{
  *state = 0;
  mouse_hide();
  return;
}

/** @brief printf to the monochrome debug monitor (or its RAM copy) at the text cursor, scrolling as needed.
 *  @note [asm] DOS VA 0x27eac, 347 bytes. */
void mono_print(char *format,...)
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
  length = crt_vsprintf(g_mono_text,format,args);
  if (length > 0xff) {
    sttng_fatal_error(7,"MonoPrint buffer compromised.",7);
  }
  va_end(args);
  if (g_mono_stdio_buf != 0) {
    cell = (unsigned char *)(g_mono_stdio_buf + (g_mono_row * 0xa0 + g_mono_column * 2));
  }
  else {
    cell = (unsigned char *)(g_mono_row * 0xa0 + g_mono_column * 2 + 0xb0000);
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
    if (g_mono_column > 0x4f) {
      cell = mono_newline();
    }
  }
  if (g_mono_window->active == 0) {
    mono_window_to_front((MonoWindow *)g_mono_window);
  }
  if (*(char *)&g_mono_window->minimized == (char)0) {
    mono_text_window_draw((MonoWindow *)g_mono_window,0);
  }
}

/** @brief Moves the debug monitor's cursor to the start of the next line, scrolling at the bottom.
 *  @return address of the character cell at the cursor
 *  @note [asm] DOS VA 0x28007, 137 bytes. */
unsigned char *mono_newline(void)
{
  g_mono_column = 0;
  ++g_mono_row;
  if (g_mono_row > 0x18) {
    mono_scroll();
    g_mono_row = 0x18;
  }
  if (g_mono_stdio_buf != 0) {
    return (unsigned char *)(g_mono_stdio_buf + (g_mono_row * 0xa0 + g_mono_column * 2));
  }
  else {
    return (unsigned char *)(g_mono_row * 0xa0 + g_mono_column * 2 + 0xb0000);
  }
}

/** @brief Scrolls the monochrome text page (or its RAM copy) up one row and blanks the last row.
 *  @note DOS VA 0x28090, 127 bytes. */
void mono_scroll(void)

{
  if (g_mono_stdio_buf != 0) {
    memmove(g_mono_stdio_buf,g_mono_stdio_buf + 0xa0,0xf00);
    memset(g_mono_stdio_buf + 0xf00,0,0xa0);
  }
  else {
    memmove(0xb0000,0xb00a0,0xf00);
    memset(0xb0f00,0,0xa0);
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
      memset(g_mono_stdio_buf,0,4000);
    }
    else {
      memset(0xb0000,0,4000);
    }
    g_mono_column = 0;
    g_mono_row = 0;
    if (g_mono_window->active == 0) {
      mono_window_to_front((MonoWindow *)g_mono_window);
    }
    if (!g_mono_window->minimized) {
      mono_text_window_draw((MonoWindow *)g_mono_window,0);
    }
  }
  return;
}

/** @brief A random number from 0 to limit (the low byte of rand scaled and rounded).
 *  @note [asm] DOS VA 0x281dd, 139 bytes. */
unsigned util_random_below(unsigned limit)
{
  unsigned value;

  value = crt_rand();
  value &= 0xff;
  value *= limit;
  value += 0x80;
  value >>= 8;
  if (value > limit) {
    mono_print("%s\n","Rog was right, but...  we will never see this.");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n","..\\lib\\util.cpp",0xd7);
    sttng_fatal_error(0,"Rog was right, but...  we will never see this.",config_error_exit_code());
  }
  return value;
}

/** @brief Starts key capture so that held keys can be polled.
 *  @note Mac TrekGame.ppc: 0x1996f8.
 *  @note DOS VA 0x28274, 32 bytes.
 *  @note Merged from the DOS and Mac builds (control flow 90% identical). Mac call -> DOS call: compat_mac_199390 -> keypad_capture_start.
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
  if ((key & 0xffff0000) == 0xfedc0000) {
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
  if ((key & 0xffff0000) == 0xfedc0000) {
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
    key |= 0xfedc0000;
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
      g_key_command = g_keypad_codes[g_key_command];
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
    for (i = 0; i < 7; i++) {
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
void util_control_init(PanelItem *control)

{
  control->visible = 1;
  control->left = 0;
  control->top = 0;
  control->right = 0;
  control->bottom = 0;
  control->type = 0;
  control->widget = 0;
  control->sound = 0;
  control->enabled = 0;
  ((unsigned char *)control)[0x2d] = 0;
  control->help_text = 0;
  control->on_over = 0;
  control->on_press = 0;
  control->on_click = 0;
  control->on_release = 0;
  control->next_in_ring = 0;
  *(ushort *)((unsigned char *)control + 0x50) = 0;
  control->next_click = 0;
  control->has_draw = 0;
  control->draw = 0;
  return;
}

/** @brief Returns the value at +0x0c of a control: for a tab, its page number.
 *  @note DOS VA 0x288ff, 31 bytes. */
int util_control_get_value(int control)

{
  return *(int *)(control + 0xc);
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

/** @brief Switches a check box off (at most every 0x24 clock units) and redraws it.
 *  @note [asm] DOS VA 0x28956, 136 bytes. */
void checkbox_switch_off(PanelCheckbox *box)
{
  int wait;

  if (box->time - g_clock > 0) {
    wait = box->time - g_clock;
  }
  else {
    wait = -(box->time - g_clock);
  }
  if (wait > 0x110d) {
    box->time = g_clock;
  }
  if (box->time <= g_clock) {
    box->on = 0;
    box->time = g_clock + 0x24;
    color_box_draw(box);
  }
}

/** @brief Switches a check box on (at most every 0x24 clock units) and redraws it.
 *  @note [asm] DOS VA 0x289de, 136 bytes. */
void checkbox_switch_on(PanelCheckbox *box)
{
  int wait;

  if (box->time - g_clock > 0) {
    wait = box->time - g_clock;
  }
  else {
    wait = -(box->time - g_clock);
  }
  if (wait > 0x110d) {
    box->time = g_clock;
  }
  if (box->time <= g_clock) {
    box->on = 1;
    box->time = g_clock + 0x24;
    color_box_draw(box);
  }
}

/** @brief Mouse handler: sets a gauge to 0-100 from the pointer's position along its 113 pixels. */
void util_gauge_drag_percent(int gauge)
{
  int a;
  int b;
  float t;
  a = g_mouse_x;
  b = g_mouse_y;
  if (a <= *(int *)(gauge + 0x10)) {
    *(int *)(gauge + 4) = 0;
  } else if (*(int *)(gauge + 0x10) + 0x71 <= a) {
    *(int *)(gauge + 4) = 100;
  } else {
    a -= *(int *)(gauge + 0x10);
    t = a / 113.0 * 100.0;
    *(int *)(gauge + 4) = t;
  }
  gauge_draw((Gauge *)gauge);
}

/** @brief Mouse handler: sets a gauge to 0-10 from the pointer's position along its 113 pixels. */
void util_gauge_drag_speed(int gauge)
{
  int a;
  int b;
  float t;
  a = g_mouse_x;
  b = g_mouse_y;
  if (a <= *(int *)(gauge + 0x10)) {
    *(int *)(gauge + 4) = 0;
  } else if (*(int *)(gauge + 0x10) + 3 >= a) {
    *(int *)(gauge + 4) = 1;
  } else {
    a -= *(int *)(gauge + 0x10);
    t = a / 113.0 * 10.0;
    *(int *)(gauge + 4) = t;
  }
  gauge_draw((Gauge *)gauge);
}

/** @brief Mouse handler: sets a gauge to 0-10 from the pointer's position along its 95 pixels.
 *  @note DOS VA 0x28b78, 137 bytes. */
void util_gauge_drag_impulse(int gauge)
{
  int a;
  int b;
  float t;
  a = g_mouse_x;
  b = g_mouse_y;
  if (a <= *(int *)(gauge + 0x10)) {
    *(int *)(gauge + 4) = 0;
  } else if (*(int *)(gauge + 0x10) + 0x60 <= a) {
    *(int *)(gauge + 4) = 10;
  } else {
    a -= *(int *)(gauge + 0x10);
    t = a / 95.0 * 10.0;
    *(int *)(gauge + 4) = t;
  }
  gauge_draw((Gauge *)gauge);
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
  if (button->time - g_clock > 0) {
    wait = button->time - g_clock;
  }
  else {
    wait = -(button->time - g_clock);
  }
  if (wait > 0x110d) {
    button->time = g_clock;
  }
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
  cpputils_fill_rect(button->left,button->top,button->right,button->bottom,0);
  screen_draw_transparent(button->left,button->top,button->image);
  screen_mark_dirty(button->left,button->top,button->right,button->bottom);
  button->time = g_clock + 0x48;
  button->pressed = 0;
}

/** @brief Lights a button; a locked button blinks instead.
 *  @note [asm] DOS VA 0x28d24, 277 bytes. */
void button_press(PanelButton *button)
{
  if (button->locked != (char)0) {
    if (button->time < g_clock) {
      if ((char)button->pressed != (char)0) {
        screen_draw_transparent(button->left,button->top,button->image);
        screen_mark_dirty(button->left,button->top - 1,button->right,button->bottom);
        button->pressed = 0;
      }
      else {
        screen_draw_transparent(button->left,button->top,button->pressed_image);
        screen_mark_dirty(button->left,button->top - 1,button->right,button->bottom);
        button->pressed = 1;
      }
    }
  }
  else {
    screen_draw_transparent(button->left,button->top,button->pressed_image);
    screen_mark_dirty(button->left,button->top - 1,button->right,button->bottom);
    button->pressed = 1;
  }
  button->time = g_clock + 0x91;
}

/** @brief Draws a lit menu button released when its time is over, and redraws its menu.
 *  @return 1 when it was redrawn
 *  @note [asm] DOS VA 0x28e39, 214 bytes. */
bool menu_button_release_if_due(PanelTextButton *button)
{
  int wait;

  if ((char)button->pressed == (char)0) {
    return 0;
  }
  if (button->time - g_clock > 0) {
    wait = button->time - g_clock;
  }
  else {
    wait = -(button->time - g_clock);
  }
  if (wait > 0x110d) {
    button->time = g_clock;
  }
  if (g_clock < button->time) {
    return 0;
  }
  if (button->selectable == 0) {
    if (button->menu->open != 0) {
      menu_heading_close((int)button->menu);
    }
    else {
      menu_heading_open((int)button->menu);
    }
  }
  else if (button->locked != (char)0) {
    return 0;
  }
  menu_button_draw_released(button);
  return 1;
}

/** @brief Draws a menu button released, with its text.
 *  @note [asm] DOS VA 0x28f0f, 255 bytes. */
void menu_button_draw_released(PanelTextButton *button)
{
  int wait;

  if (button->time - g_clock > 0) {
    wait = button->time - g_clock;
  }
  else {
    wait = -(button->time - g_clock);
  }
  if (wait > 0x110d) {
    button->time = g_clock;
  }
  screen_draw_transparent(button->left,button->top,button->image);
  if (button->text != 0) {
    screen_select_font(2);
    if (button->selectable != 0) {
      screen_draw_string(button->text_x + 0xf,button->text_y,button->text);
    }
    else {
      screen_draw_string(button->text_x,button->text_y,button->text);
    }
  }
  screen_mark_dirty(button->left,button->top,button->right,button->bottom);
  button->time = g_clock + 0x48;
  button->pressed = 0;
}

/** @brief Presses a menu button: opens its menu, or selects it (and blinks it when it is locked).
 *  @note [asm] DOS VA 0x2900e, 702 bytes. */
void menu_button_press(PanelTextButton *button)
{
  int wait;

  if (button->time - g_clock > 0) {
    wait = button->time - g_clock;
  }
  else {
    wait = -(button->time - g_clock);
  }
  if (wait > 0x110d) {
    button->time = g_clock;
  }
  if (button->selectable == 0) {
    if (button->time < g_clock) {
      if (button->menu->open != 0) {
        menu_heading_close((int)button->menu);
      }
      else {
        menu_heading_open((int)button->menu);
      }
      screen_draw_transparent(button->left,button->top,button->image);
      if (button->text != 0) {
        screen_select_font(2);
        if (button->selectable != 0) {
          screen_draw_string(button->text_x + 0xf,button->text_y,button->text);
        }
        else {
          screen_draw_string(button->text_x,button->text_y,button->text);
        }
      }
      button->time = g_clock + 0x48;
      button->pressed = 0;
      screen_mark_dirty(button->left,button->top,button->right,button->bottom);
      g_menu_selected = -1;
    }
  }
  else {
    if (button->locked != (char)0) {
      if (button->time < g_clock) {
        if ((char)button->pressed != (char)0) {
          screen_draw_transparent(button->left,button->top,button->image);
          screen_mark_dirty(button->left,button->top,button->right,button->bottom);
          button->pressed = 0;
          exit_engage_command(0);
        }
        else {
          screen_draw_transparent(button->left,button->top,button->pressed_image);
          screen_mark_dirty(button->left,button->top,button->right,button->bottom);
          button->pressed = 1;
        }
      }
    }
    else {
      screen_draw_transparent(button->left,button->top,button->pressed_image);
      screen_mark_dirty(button->left,button->top,button->right,button->bottom);
      button->pressed = 1;
    }
    if (button->text != 0) {
      screen_select_font(2);
      if (button->selectable != 0) {
        screen_draw_string(button->text_x + 0xf,button->text_y,button->text);
      }
      else {
        screen_draw_string(button->text_x,button->text_y,button->text);
      }
    }
    button->time = g_clock + 0x48;
    g_menu_selected = button->item;
  }
}

/** @brief Draws a pressed toggle button released when its time is over.
 *  @return 1 when it was redrawn
 *  @note [asm] DOS VA 0x292cc, 143 bytes. */
bool toggle_release_if_due(PanelToggle *button)
{
  int wait;

  if (button->time - g_clock > 0) {
    wait = button->time - g_clock;
  }
  else {
    wait = -(button->time - g_clock);
  }
  if (wait > 0x110d) {
    button->time = g_clock;
  }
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
  button->time = g_clock + 0x24;
  button->pressed = 1;
}

/** @brief Click callback of the debug toggle: flips the option, chooses the matching images and redraws the button.
 *  @note [asm] DOS VA 0x2944d, 146 bytes. */
void toggle_debug_option(PanelToggle *button)
{
  g_space_env->delegate_on = !g_space_env->delegate_on;
  if ((char)g_space_env->delegate_on != (char)0) {
    button->light = g_space_env->art[14];
    button->pressed_light = g_space_env->art[15];
  }
  else {
    button->light = g_space_env->art[15];
    button->pressed_light = g_space_env->art[14];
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
    list->items[*count].type = 7;
    list->items[*count].widget = button;
    list->items[*count].left = g_space_env->toggles[i].area_left;
    list->items[*count].top = g_space_env->toggles[i].area_top;
    list->items[*count].right = g_space_env->toggles[i].area_right;
    list->items[*count].bottom = g_space_env->toggles[i].area_bottom;
    list->items[*count].help_text = "DEBUG: Toggle";
    list->items[*count].on_press = (code *)toggle_draw_pressed;
    ++*count;
  }
}
