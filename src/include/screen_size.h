/** @file screen_size.h
 *  @brief The size of the game's screen, and where a sound sits between the loudspeakers for a place on it.
 */
#ifndef SCREEN_SIZE_H
#define SCREEN_SIZE_H

#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480
#define SCREEN_CENTRE_X (SCREEN_WIDTH / 2)
#define SCREEN_CENTRE_Y (SCREEN_HEIGHT / 2)

#define PAN_MIDDLE 0x8000                /**< both loudspeakers alike; 0 is one side, 0xffff the other */
#define PAN_PER_PIXEL 0x4c
/** The pan of a sound made at column x of the screen. */
#define PAN_AT(x) (((x) - SCREEN_CENTRE_X) * PAN_PER_PIXEL + PAN_MIDDLE)

#endif
