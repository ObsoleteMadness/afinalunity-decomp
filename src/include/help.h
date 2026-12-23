/** @file help.h
 *  @brief Functions of space/help.cpp. */
#ifndef TREK_HELP_H
#define TREK_HELP_H
#include "types.h"

struct MouseState;

void f1_help_screen(void);
bool help_bottom_buttons(MouseState *mouse);
void help_draw_binding_row(int row,char *key_text,char *action_text,unsigned char highlighted);
void help_draw_bindings(void);
void help_draw_detail_status(void);
void help_draw_screen(void);
void help_draw_switch(int top,int bottom,int right_chosen,char *left_text,char *right_text);
bool help_find_duplicates(void);
char *help_key_label(int key);
void help_load_options(void);
void help_mark_duplicate(int row);
void help_option_switches(MouseState *mouse);
void help_play_sound(int sound);
void help_reset_bindings(void);
void help_restore_combat_view(void);
void help_save_options(void);
void help_setup_viewport(void);
int key_to_binding_slot(int key);
extern "C" {
extern "C" void help_fatal_exit(void);
void help_format_float(char *out,char *format,float value);
void help_format_int(char *out,char *format,int value);
extern "C" void help_format_string(char *out,char *format,char *text);
}

#endif
