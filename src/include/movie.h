/** @file movie.h
 *  @brief Functions of lib/movie.cpp. */
#ifndef TREK_MOVIE_H
#define TREK_MOVIE_H

/** Numbers of movies in movie.map that the code itself plays [data]. */
enum { MOVIE_STARBASE_DOCKING = 19, MOVIE_WARP_1 = 21 };   /* warpout1 to warpout5 */
#include <stdio.h>
#include "types.h"

void movie_filename_by_id(int movie_id, char *out_filename);
/** A movie as a line of the holodeck's menu. */
struct MovieMenuItem {
    char *title;
    int movie_id;
};
void movie_list_seen(int *out_count, MovieMenuItem *out_items, int max_count);
void movie_mark_seen(char *filename);
void movie_play(char *filename);
void movie_play_by_id(int movie_id);
bool movie_play_cinematic_sequence(char *filename);
void movie_static_init(void);
void movie_table_free(void);
void movie_table_load(void);
int saveio_videos(FILE *fp, int count);

#endif
