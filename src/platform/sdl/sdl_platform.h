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
/** Sets where files are written and first looked for, and the player's copy of the game: a directory, or an image of the CD, or a
 *  directory with an image in it. */
void files_set_directories(const std::string &writable, const std::string &game);
/** The file of this machine that a DOS path of the game means, whatever its letter case and drive.  A file that does not exist is placed
 *  in the writable directory. */
std::string files_find(const char *dos_path, bool *exists = 0);
/** The name for cd_open (platform/cd.h) of a file that only the CD image has, or "". */
std::string files_find_on_cd(const char *dos_path);
/** Whether there is a sttng.ini of the player: in the writable directory or an installed game.  One on a CD is not: that of June 1995 has
 *  the sound switched off. */
bool files_have_options(void);

#if !defined(PLATFORM_SCUMMVM)          /* platform/scummvm has only the files and the clock of this header */
/* ---- window and input (video.cpp, input.cpp) ---- */
/** Opens the window; an error text or 0. */
const char *video_open(void);
/** Shows the picture and reads the input until the game's thread has ended (`video_stop`). */
void video_run(void);
void video_stop(void);
/** Copies the mouse pointer for the main thread; only from the game's thread, 60 times a second. */
void video_take_cursor(void);
/** Waits for the next refresh of the screen, as the DOS code does for the vertical retrace. */
void video_wait_retrace(void);
/** The picture that the player sees now, as 640 x 480 pixels of 0xAARRGGBB. */
void video_picture(unsigned *pixels);
/** The picture of a movie, 320 x 200 pixels of 0xRRGGBB, shown doubled; only while a movie mode is set. */
void video_show_movie_frame(const unsigned *pixels);
/** Handles a keyboard or mouse event; the mouse position is in pixels of the game's screen. */
void input_event(const SDL_Event &event);
/** Moves the mouse where the game asked for it.  Returns false when it did not ask. */
bool input_take_warp(int *x, int *y);
void input_forget_keys(void);
void input_mouse_move(int x, int y);
/** SDL's number of the button. */
void input_mouse_button(int button, bool down, int x, int y);
/** Both buttons are held or let go, without a click: what opens the debug menu. */
void input_hold_both_buttons(bool down);

/* ---- the monochrome debug monitor (mono_window.cpp) ---- */
/** `--show-mono`: the game finds a monochrome card. */
void mono_enable(void);
/** Opens its window if it is enabled; an error text or 0. */
const char *mono_open(SDL_Window *game_window);
/** Handles the events of its window; false for one that the game gets. */
bool mono_event(SDL_Event &event);
/** The mouse in its window, over a cell; button 0 for a movement. */
void mono_mouse(int button, bool down, int column, int row);
bool mono_menu_is_open(void);
const unsigned *mono_picture(int *width, int *height);
void mono_show(void);
int mono_port_read(int port);
void mono_port_write(int port, int value);

/* ---- sound (audio.cpp) ---- */
/** Keeps the mixer and its callbacks out while the game changes what they read. */
void audio_lock(void);
void audio_unlock(void);
/** Plays the sound of this much time without the sound card: the clock runs faster than the computer's. */
void audio_play_unheard(uint64_t nanoseconds);

#endif

/* ---- clock (timer.cpp) ---- */
enum { CLOCK_MOST_SPEED = 1000 };
/** The game runs this many times as fast as it should (1 to CLOCK_MOST_SPEED), or as fast as the computer can. */
void clock_set_speed(int times);
int clock_speed(void);
/** The time that the game lives in, in nanoseconds. */
uint64_t clock_ns(void);
/** The game's thread is alive and looks at the screen, the mouse or the keyboard: the script plays its next step. */
void clock_beat(void);
/** Waits; only for the game's thread. */
void clock_wait_until(uint64_t time);
void clock_delay(uint64_t nanoseconds);
/** The time stands still from here to `clock_release`; only for the game's thread. */
void clock_hold(void);
void clock_release(void);
void timer_stop_thread(void);

#endif
