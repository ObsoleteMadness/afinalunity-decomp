/** @file lowlevel.h
 *  @brief Prototypes of the hand-written assembly (display, mouse, keyboard, timer) and of the drawing routines of lib/ */
#ifndef TREK_LOWLEVEL_H
#define TREK_LOWLEVEL_H
#include "types.h"
#include "vesa_vbe.h"
#include "adpcm.h"
#include "draw_image.h"
#include "draw_line.h"
#include "draw_text.h"
#include "unpack.h"

extern "C" {
uint bios_kbd_access(uint function);
void critical_error_install(void);
void critical_error_remove(void);
int display_init(void);
void display_restore_mode(void);
int display_set_movie_mode(int mode);
int display_shutdown(void);
void display_update(void);
void keyboard_install(void);
void keyboard_remove(void);
void keypad_capture_start(void);
void keypad_capture_stop(void);
byte *keypad_held_list(void);
int lock_code_region(void *start, int bytes);
int lock_data_region(void *start, int bytes);
void mouse_hide(void);
int mouse_init(void);
bool mouse_is_visible(void);
ushort mouse_press_info(char buttons,ushort *out_x,ushort *out_y,int *out_time);
ushort mouse_release_info(char buttons,ushort *out_x,ushort *out_y,int *out_time);
void mouse_reset(void);
void mouse_set_position(int x, int y);
void mouse_set_range_x(unsigned short left, unsigned short right);
void mouse_set_range_y(unsigned short top, unsigned short bottom);
void mouse_show(void);
int movie_double_close(void);
int movie_double_init(int bits_per_pixel, int top, int banks_per_window, void *frame);
void movie_double_page_address(void);
int movie_double_present(void);
void palette_write(void *colors, int count, int first);
void palette_write_queue(char *queue);
void screen_mark_dirty(int left, int top, int right, int bottom);
void screen_xor_frame(int left, int top, int right, int bottom);
int timer_install(void);
void timer_remove(void);
void timer_set_callback(void (*tick)(void));
void timer_set_rate(int divisor);
int unlock_code_region(void *start, int bytes);
int unlock_data_region(void *start, int bytes);
void vesa_copy_row(byte first_byte);
void vesa_copy_row_dwords(byte first_byte);
void vesa_draw_cursor_row(byte *row,byte color);
void vesa_invert_hline(byte first_byte);
}

#endif
