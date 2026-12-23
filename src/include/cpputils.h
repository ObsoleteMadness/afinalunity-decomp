/** @file cpputils.h
 *  @brief Functions of lib/cpputils.cpp, lib/cpputils_opt.cpp. */
#ifndef TREK_CPPUTILS_H
#define TREK_CPPUTILS_H
#include "types.h"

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
