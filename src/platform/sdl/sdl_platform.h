/** @file sdl_platform.h
 *  @brief What the files of platform/sdl share.
 *
 *  Threads: the game runs on a thread of its own and is written for MS-DOS, where interrupts move the mouse, count the clock and feed
 *  the sound card while it waits in a loop.  Here the main thread reads the input and shows the picture 60 times a second (`video_run`),
 *  a timer thread counts the clock (timer.cpp), and SDL's audio thread mixes (audio.cpp). */
#ifndef TREK_SDL_PLATFORM_H
#define TREK_SDL_PLATFORM_H
#include "platform/shared/layer.h"
#include "platform/shared/modern/clock.h"
#include "platform/shared/modern/files.h"

enum { WINDOW_FRAMES_PER_SECOND = 60, NANOSECONDS = 1000000000 };

/* ---- window and input (video.cpp, input.cpp) ---- */
/** Opens the window; an error text or 0. */
const char *video_open(void);
/** Shows the picture and reads the input until the game's thread has ended (`video_stop`). */
void video_run(void);
void video_stop(void);
/** Copies the mouse pointer for the main thread; only from the game's thread, 60 times a second. */
void video_take_cursor(void);
/** The picture that the player sees now, as 640 x 480 pixels of 0xAARRGGBB. */
void video_picture(unsigned *pixels);
/** The same as numbers of colours; not of a film. */
void video_indexed_picture(unsigned char *pixels);
/** Handles a keyboard or mouse event; the mouse position is in pixels of the game's screen. */
void input_event(const SDL_Event &event);
/** Moves the mouse where the game asked for it.  Returns false when it did not ask. */
bool input_take_warp(int *x, int *y);
/** Both buttons are held or let go, without a click: what opens the debug menu. */
void input_hold_both_buttons(bool down);

/* ---- the monochrome debug monitor (mono_window.cpp) ---- */
/** `--show-mono`: the game finds a monochrome card. */
void mono_enable(void);
/** Opens its window if it is enabled; an error text or 0. */
const char *mono_open(SDL_Window *game_window);
/** Handles the events of its window; false for one that the game gets. */
bool mono_event(SDL_Event &event);
/** The mouse in its window, over a cell; SDL's number of the button, or 0 for a movement. */
void mono_mouse(int button, bool down, int column, int row);
bool mono_menu_is_open(void);
const unsigned *mono_picture(int *width, int *height);
void mono_show(void);

/* ---- the script command `watch` (watch.cpp) ---- */
/** False when its files cannot be written. */
bool watch_begin(const char *text);
/** Takes a picture if one is due; the game's thread calls it before each step of the script. */
void watch_step(void);

/* ---- clock (timer.cpp): besides platform/shared/layer.h ---- */
int clock_speed(void);
/** Waits; only for the game's thread. */
void clock_wait_until(uint64_t time);
void clock_delay(uint64_t nanoseconds);
void timer_stop_thread(void);

#endif
