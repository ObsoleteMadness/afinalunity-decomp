/** @file host.h
 *  @brief What the game gets from Windows (host.cpp), without the names of windows.h: it and the game's headers do not go together.
 *
 *  Win32 and Windows 3.1 (Watcom's 32-bit extender Win386) use the same source.  There is one thread: `clock_poll` (clock.cpp) reads the
 *  messages, counts the clock, feeds the sound card and shows the picture whenever the game looks at the clock, the mouse, the keyboard or
 *  the screen. */
#ifndef TREK_WIN_HOST_H
#define TREK_WIN_HOST_H

enum { PICTURE_WIDTH = 640, PICTURE_HEIGHT = 480, FILM_WIDTH = 320, FILM_HEIGHT = 200, SOUND_RATE = 22050 };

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
/** Moves the mouse in the picture, if it is over the window. */
void host_move_mouse(int x, int y);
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
/** A key by the PC's scan code. */
void input_key(int scan_code, int down);
/** Shift keys as the BIOS numbers them. */
void input_shift(int flag, int down);
void input_forget_keys(void);
void input_mouse_move(int x, int y);
/** 0 the left button, 1 the right one. */
void input_mouse_button(int button, int down, int x, int y);
/** The window needs its picture again. */
void video_repaint(void);

/* ---- between the files of platform/win ---- */
/** Everything that an interrupt or another thread does elsewhere. */
void clock_poll(void);
/** The game's thread looks at the screen, the mouse or the keyboard. */
void clock_beat(void);
/** The time that the game lives in, in milliseconds. */
double clock_time(void);
void clock_wait_until(double time);
void clock_set_speed(int times);
/** Fills the sound card's blocks. */
void audio_poll(void);
/** Plays the sound of this much time without a sound card. */
void audio_play_unheard(double milliseconds);
int audio_is_silent(void);
/** Shows what has changed; at most as often as the computer can. */
void video_poll(void);
void video_show_film(const unsigned char *pixels);

#endif
