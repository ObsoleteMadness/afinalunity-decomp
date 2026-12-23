/** @file unpack.h
 *  @brief Unpacking the pictures of the game's archives (lib/unpack.c). */
#ifndef UNPACK_H
#define UNPACK_H

#ifdef __cplusplus
extern "C" {
#endif
void image_unpack(int width, int height, void *packed, void *image);
void screen_draw_packed(int x, int y, int width, int height, void *packed);
#ifdef __cplusplus
}
#endif

#endif
