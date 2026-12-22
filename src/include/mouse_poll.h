#ifndef TREK_MOUSE_POLL_H
#define TREK_MOUSE_POLL_H

/** Button counters, position and double-click state exchanged with the input poller. */
struct MousePollState {
  unsigned char visible;     /* +0x00 */
  unsigned char active;         /* +0x01 */
  unsigned char double_click;   /* +0x02 */
  unsigned char double_click_armed;      /* +0x03 */
  unsigned char pad_04[4];      /* +0x04 */
  unsigned int  last_time;      /* +0x08 */
  unsigned int  x;              /* +0x0c */
  unsigned int  y;              /* +0x10 */
  unsigned char pad_14[8];      /* +0x14 */
  int           buttons;        /* +0x1c */
  unsigned int  left_presses;   /* +0x20 */
  unsigned int  left_releases;  /* +0x24 */
  unsigned int  right_presses;  /* +0x28 */
  unsigned int  right_releases; /* +0x2c */
};

void mouse_poll(MousePollState *state);

#endif
