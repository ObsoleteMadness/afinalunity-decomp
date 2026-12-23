/** @file draw_text.h
 *  @brief Text in the frame buffer (lib/draw_text.c). */
#ifndef DRAW_TEXT_H
#define DRAW_TEXT_H

#ifdef __cplusplus
extern "C" {
#endif
void screen_draw_string(int x, int y, const char *text);
void screen_draw_text(int x, int y, const char *text);
void screen_restore_text_state(void);
void screen_save_text_state(void);
void screen_select_font(int font);
void screen_set_text_colors(int color, int background);
int text_pixel_width(const char *text, int length);
#ifdef __cplusplus
}
#endif

#endif
