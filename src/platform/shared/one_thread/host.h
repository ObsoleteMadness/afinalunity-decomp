/** @file host.h
 *  @brief A platform with one thread: what it gives the game, without the names of its system,
 *  which do not go together with the game's headers.
 *
 *  Nothing happens beside the game: `clock_poll` (clock.cpp) reads the
 *  messages, counts the clock, feeds the sound card and shows the picture whenever the game looks at the clock, the mouse, the keyboard or
 *  the screen. */
#ifndef TREK_ONE_THREAD_HOST_H
#define TREK_ONE_THREAD_HOST_H
#include "platform/shared/layer.h"

enum { PICTURE_WIDTH = 640, PICTURE_HEIGHT = 480 };

/* ---- window ---- */
/** The computer's time in milliseconds. */
unsigned host_milliseconds(void);
/** Leaves the processor to others for about a millisecond. */
void host_rest(void);
void host_read_messages(void);
/** The colours of the picture: 256 times red, green and blue with 8 bits. */
void host_set_colors(const unsigned char *colors);
/** Shows the picture, PICTURE_WIDTH bytes in a line, from the top. */
void host_show(const unsigned char *picture);
/** Shows a movie's picture doubled, FILM_WIDTH times blue, green and red in a line, from the top. */
void host_show_film(const unsigned char *pixels);
/** Writes the picture to a BMP file, for a script; 0 when it cannot. */
int host_save_picture(const char *file);
/** 60 times a second of the game's time, whenever the game shows a sign of life. */
void host_beat(void);
/** Tells the player why the game ends. */
void host_message(const char *text);
/** Closes the window and the sound. */
void host_close(void);

/* ---- sound: blocks of SOUND_FRAMES samples for two channels ---- */
enum { SOUND_FRAMES = 512, SOUND_BLOCKS = 8 };
/** 0 when there is no sound card. */
int host_sound_open(void);
/** Whether a block can be handed over now. */
int host_sound_wants_block(void);
void host_sound_play(const short *samples);
void host_sound_close(void);

/* ---- what the host calls ---- */
/* the input_ functions of layer.h, and: */
/** The window needs its picture again. */
void video_repaint(void);

/* ---- between the files of this directory ---- */
/** The time that the game lives in, in milliseconds. */
double clock_time(void);
void clock_wait_until(double time);
/** Fills the sound card's blocks. */
void audio_poll(void);
/** The sound is open, but there is no sound card. */
int audio_is_silent(void);
/** Shows what has changed; at most as often as the computer can. */
void video_poll(void);

#endif
