/** @file lowlevel.h
 *  @brief Prototypes of the hand-written assembly: drawing, mouse, blits */
#ifndef TREK_LOWLEVEL_H
#define TREK_LOWLEVEL_H
#include "types.h"
#include "vesa_vbe.h"

struct ClipRect;

extern "C" {
void adpcm_decode_mono(void *from, void *to, int bytes, void *state);
void adpcm_decode_stereo(void *from, void *to, int bytes, void *state);
uint bios_kbd_access(uint function);
void blit_set_transparent_color(char color);
void critical_error_install(void);
void critical_error_remove(void);
int display_init(void);
void display_restore_mode(void);
int display_set_movie_mode(int mode);
int display_shutdown(void);
void display_update(void);
void image_to_masked_words(void *image, void *masked);
void image_unpack(int width, int height, void *packed, void *image);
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
void screen_draw_hline(int y, int left, int right, int color);
void screen_draw_image(int x, int y, void *image);
void screen_draw_image_clipped(int x, int y, void *image);
void screen_draw_line(int x1, int y1, int x2, int y2, int color);
void screen_draw_packed(int x, int y, int width, int height, void *packed);
void screen_draw_scaled(int x, int y, void *image, int size, int scale, int origin_x, int origin_y);
void screen_draw_string(int x, int y, const char *text);
void screen_draw_text(int x, int y, const char *text);
void screen_draw_transparent(int x, int y, void *image);
void screen_draw_vline(int x, int top, int bottom, int color);
void screen_grab_rect(short x, short y, short width, short height, void *pixels, int flags);
void screen_mark_dirty(int left, int top, int right, int bottom);
void screen_put_pixel(int x, int y, int color);
void screen_restore_text_state(void);
void screen_save_text_state(void);
void screen_select_font(int font);
void screen_set_clip(ClipRect *rect);
void screen_set_text_colors(int color, int background);
void screen_xor_frame(int left, int top, int right, int bottom);
int text_pixel_width(const char *text, int length);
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
