/** @file sdl_platform.h
 *  @brief What the files of platform/sdl share.
 *
 *  Threads: the game runs on a thread of its own and is written for MS-DOS, where interrupts move the mouse, count the clock and feed
 *  the sound card while it waits in a loop.  Here the main thread reads the input and shows the picture 60 times a second (`video_run`),
 *  a timer thread counts the clock (timer.cpp), and SDL's audio thread mixes (audio.cpp). */
#ifndef TREK_SDL_PLATFORM_H
#define TREK_SDL_PLATFORM_H

enum { WINDOW_FRAMES_PER_SECOND = 60, NANOSECONDS = 1000000000 };

/* ---- files (files.cpp) ---- */
/** Sets where files are written and first looked for, and the player's copy of the game. */
void files_set_directories(const std::string &writable, const std::string &game);
/** The file of this machine that a DOS path of the game means, whatever its letter case and drive.  A file that does not exist is placed
 *  in the writable directory. */
std::string files_find(const char *dos_path, bool *exists = 0);

/* ---- window and input (video.cpp, input.cpp) ---- */
/** Opens the window; an error text or 0. */
const char *video_open(void);
/** Shows the picture and reads the input until the game's thread has ended (`video_stop`). */
void video_run(void);
void video_stop(void);
/** Waits for the next refresh of the screen, as the DOS code does for the vertical retrace. */
void video_wait_retrace(void);
/** The picture of a movie, 320 x 200 pixels of 0xRRGGBB, shown doubled; only while a movie mode is set. */
void video_show_movie_frame(const unsigned *pixels);
/** Handles a keyboard or mouse event; the mouse position is in pixels of the game's screen. */
void input_event(const SDL_Event &event);
/** Moves the mouse where the game asked for it.  Returns false when it did not ask. */
bool input_take_warp(int *x, int *y);
void input_forget_keys(void);

/* ---- sound (audio.cpp) ---- */
/** Keeps the mixer and its callbacks out while the game changes what they read. */
void audio_lock(void);
void audio_unlock(void);

/* ---- clock (timer.cpp) ---- */
void timer_stop_thread(void);

#endif
