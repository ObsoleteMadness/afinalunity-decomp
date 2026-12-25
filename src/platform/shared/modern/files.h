/** @file files.h
 *  @brief The player's files on this machine (files.cpp), and the end of the program (crt.cpp). */
#ifndef TREK_MODERN_FILES_H
#define TREK_MODERN_FILES_H

/** Sets where files are written and first looked for, and the player's copy of the game: a directory, or an image of the CD, or a
 *  directory with an image in it. */
void files_set_directories(const std::string &writable, const std::string &game);
/** The file of this machine that a DOS path of the game means, whatever its letter case and drive.  A file that does not exist is placed
 *  in the writable directory. */
std::string files_find(const char *dos_path, bool *exists = 0);
/** The name for cd_open (platform/shared/cd.h) of a file that only the CD image has, or "". */
std::string files_find_on_cd(const char *dos_path);
/** Where a file is written. */
std::string files_find_for_writing(const char *dos_path);
/** Whether there is a sttng.ini of the player: in the writable directory or an installed game.  One on a CD is not: that of June 1995 has
 *  the sound switched off. */
bool files_have_options(void);
/** Writes the options of a first start, if there are none. */
void files_write_first_options(void);

/** 0, or -1 when the file does not exist. */
extern "C" int crt_stat(const char *path, void *info);

int crt_exit_code(void);
/** What to tell the player when the game has ended; empty when it ended without an error. */
std::string crt_error_text(void);
/** From the platform: the game's thread stops here for good.  Does not return. */
void platform_leave(int code);

#endif
