/** @file draw_image.h
 *  @brief Copying pictures to and from the frame buffer (lib/draw_image.c).  A picture is two shorts, width and height, and its pixels. */
#ifndef DRAW_IMAGE_H
#define DRAW_IMAGE_H

#ifdef __cplusplus
extern "C" {
#endif
void blit_set_transparent_color(char color);
void image_to_masked_words(void *image, void *masked);
void screen_draw_image(int x, int y, void *image);
void screen_draw_image_clipped(int x, int y, void *image);
void screen_draw_scaled(int x, int y, void *image, int size, int scale, int origin_x, int origin_y);
void screen_draw_transparent(int x, int y, void *image);
void screen_grab_rect(short x, short y, short width, short height, void *pixels, int flags);
#ifdef __cplusplus
}
#endif

#endif
