/** @file layer.h
 *  @brief How the shared files of this directory and the platforms meet.
 *
 *  A platform knows its window, sound card and threads; what a PC's screen, sound driver,
 *  mouse and keyboard do is here.  Neither side includes a file of another platform.  In the C++ of 1994, and without names of the game,
 *  because its headers do not go together with those of every system. */
#ifndef TREK_SHARED_LAYER_H
#define TREK_SHARED_LAYER_H

enum { SCREEN_COLORS = 256, FILM_WIDTH = 320, FILM_HEIGHT = 200, FILM_TOP = 40 };      /* a film is shown doubled, from this row on */
enum { SOUND_RATE = 22050, SOUND_CHANNELS = 2, MIXER_MOST_FRAMES = 512 };

/* ---- the clock: from the platform (sdl/timer.cpp, one_thread/clock.cpp) ---- */
enum { CLOCK_MOST_SPEED = 1000 };
/** The game runs this many times as fast as it should (1 to CLOCK_MOST_SPEED), or as fast as the computer can. */
void clock_set_speed(int times);
/** A sign of life of the game's thread: it looks at the screen or the mouse. */
void clock_beat(void);
/** The game looks at the keyboard, or again at the mouse.  Without threads the same as clock_beat, else nothing. */
void clock_look(void);
/** Without threads: does everything that an interrupt or another thread does elsewhere.  With threads there is nothing to do. */
void clock_poll(void);
/** The game waits. */
void clock_wait(unsigned milliseconds);
/** Waits for the next refresh of the screen, as the DOS code does for the vertical retrace. */
void clock_wait_retrace(void);
/** Waits until the window can show another picture: a 60th of a second after the last call. */
void clock_wait_picture(void);

/* ---- sound: mixer.cpp ---- */
/** Adds up the voices; at the end of each block it calls the game for the next.
 *  @param out     the samples for two channels, or 0 to play the time unheard
 *  @param frames  up to MIXER_MOST_FRAMES */
void mixer_play(short *out, int frames);
/** Plays the sound of this much time without the sound card: movies and speech follow it. */
void mixer_play_unheard(double milliseconds);
/* from the platform */
/** Opens the sound card; 0 when the game cannot go on with sound, not even an unheard one. */
int audio_open(void);
void audio_close(void);
/** Keeps the mixer and its callbacks out while the game changes what they read. */
void audio_lock(void);
void audio_unlock(void);

/* ---- mouse and keyboard: input.cpp ---- */
/** The BIOS's shift flags. */
enum { SHIFT_RIGHT = 1, SHIFT_LEFT = 2, SHIFT_CONTROL = 4, SHIFT_ALT = 8 };
enum { LEFT_BUTTON = 0, RIGHT_BUTTON = 1 };
/** A key by the PC's scan code. */
void input_key(int scan_code, int down);
void input_shift(int flag, int down);
void input_forget_keys(void);
/** Places are pixels of the game's screen. */
void input_mouse_move(int x, int y);
void input_mouse_button(int button, int down, int x, int y);
/* from the platform */
/** Moves the mouse in the picture, if it is over the window. */
void host_move_mouse(int x, int y);
/** Between the thread that gets the input and the game's. */
void input_lock(void);
void input_unlock(void);

/* ---- the picture: screen.cpp ---- */
/** What a VGA card would hold: 640 x 480 numbers of colours, and the colours as 0xffRRGGBB. */
extern unsigned char screen_pixels[];
extern unsigned screen_colors[SCREEN_COLORS];
/** Draws a mouse pointer into a picture of 640 x 480 numbers of colours.
 *  @param shape  width x height words: the low byte is the mask, the high byte the colour */
void screen_draw_pointer(unsigned char *picture, const unsigned short *shape, int left, int top, int width, int height);
/* from the platform */
/** The game begins to show a picture. */
void video_begin_update(void);
/** The screen has changed, and with `colors` its colours, too. */
void video_changed(int colors);
/** The screen shows a film from now on, black at first; or the game again. */
void video_set_film(int on);
/** The picture of the film, FILM_WIDTH times blue, green and red in a line, from the top.  It stays valid until the next call; 0 at the end. */
void video_show_film(const unsigned char *pixels);

#endif
