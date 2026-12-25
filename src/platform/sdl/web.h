/** @file web.h
 *  @brief The game in a browser (Emscripten): what web.cpp does for main.cpp and video.cpp. */
#ifndef TREK_SDL_WEB_H
#define TREK_SDL_WEB_H

/** Makes the browser's private file system (OPFS) the directory /opfs.  Only for a thread that may wait: the game's. */
void web_open_files(void);
/** The page shows an error. */
void web_show_error(const char *what, const char *why);
/** The game is over: the page shows its last words. */
void web_game_ended(void);

#endif
