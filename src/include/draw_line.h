/** @file draw_line.h
 *  @brief Lines and pixels in the frame buffer (lib/draw_line.c). */
#ifndef DRAW_LINE_H
#define DRAW_LINE_H

struct ClipRect;

#ifdef __cplusplus
extern "C" {
#endif
void screen_draw_hline(int y, int left, int right, int color);
void screen_draw_line(int x1, int y1, int x2, int y2, int color);
void screen_draw_vline(int x, int top, int bottom, int color);
void screen_put_pixel(int x, int y, int color);
void screen_set_clip(struct ClipRect *rect);
#ifdef __cplusplus
}
#endif

#endif
