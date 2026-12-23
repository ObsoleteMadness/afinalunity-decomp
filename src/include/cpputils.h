/** @file cpputils.h
 *  @brief Functions of lib/cpputils.cpp, lib/cpputils_opt.cpp. */
#ifndef TREK_CPPUTILS_H
#define TREK_CPPUTILS_H
#include "types.h"

/** Ending codes that are not a cause of death. */
enum { ENDING_CREDITS = 3, ENDING_SHIP_LOST = 4, ENDING_CREDITS_B = 0x20 };

/** Flags of cpputils_show_picture. */
enum PictureFlags {
    PICTURE_PALETTE = 1,           /**< the file starts with a palette */
    PICTURE_128_COLOURS = 2,       /**< of 128 colours instead of 256 */
    PICTURE_RESET_PALETTE = 0x20, PICTURE_KEEP_SCREEN = 0x40,
    PICTURE_SKIP_PALETTE = 0x80    /**< do not use the file's palette */
};

void cpputils_clear_screen(int color);
void cpputils_close_data_file(void);
void cpputils_delay(short units);
uint cpputils_end_game(char *speech_tag);
void cpputils_fill_rect(int left,int top,int right,int bottom,int colour);
int cpputils_grow_array(void **array,int *capacity,int index,int item_size,const char *tag);
void cpputils_load_standard_palette(void);
void cpputils_open_data_file(void);
unsigned short cpputils_read_u16(unsigned char *bytes);
unsigned long cpputils_read_u32(unsigned char *bytes);
uint cpputils_run_ending(uint ending_code);
void cpputils_set_palette(void *colours,int count,int first,signed char temporary);
void cpputils_show_credits(char *text_res, char *audio_res);
void cpputils_show_palette(void);
void cpputils_show_picture(char *name,int flags);
void cpputils_update_rect(int left,int top,int right,int bottom);
void cpputils_wait_ticks(int ticks);

#endif
