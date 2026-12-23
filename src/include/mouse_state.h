#ifndef TREK_MOUSE_STATE_H
#define TREK_MOUSE_STATE_H

/** The pointer and its buttons, as mouse_poll leaves them (0x30 bytes). */
struct MouseState {
  char visible;          /**< +0x00 the pointer is shown */
  char active;           /**< +0x01 a button is down or was pressed */
  char double_click;     /**< +0x02 */
  char double_click_armed; /**< +0x03 */
  char reserved_04;
  char unused_05;
  short reserved_06;
  int last_press_time;            /**< +0x08 */
  int x;                          /**< +0x0c */
  int y;                          /**< +0x10 */
  int reserved_14[2];
  int buttons;                    /**< +0x1c */
  int left_presses;               /**< +0x20 */
  int left_releases;              /**< +0x24 */
  int right_presses;              /**< +0x28 */
  int right_releases;             /**< +0x2c */
};

/** What key_read_struct returns. */
struct KeyState {
  int shift;                      /**< +0x00 shift state, or the raw low word when keypad keys are held */
  int character;                  /**< +0x04 */
  int scan;                       /**< +0x08 scan code in bits 8-15 */
  signed char *held;              /**< +0x0c list of held keypad keys, ended by -1; 0 when none */
};

#endif
