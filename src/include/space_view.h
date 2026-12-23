/** @file space_view.h
 *  @brief Where on the screen the battle is drawn. */
#ifndef SPACE_VIEW_H
#define SPACE_VIEW_H

struct SpaceView {
  int left, top, right, bottom;
  int width, height;
  int pixel_offset;                /**< +0x18 of its first pixel in the frame buffer */
};
extern SpaceView g_space_view;  /**< DOS 0x16838c */

/** The full view: the whole width of the screen, between the bars. */
#define SPACE_VIEW_FULL() \
  g_space_view.left = 0; \
  g_space_view.top = 0x13; \
  g_space_view.right = 0x280; \
  g_space_view.bottom = 0x128; \
  g_space_view.width = 0x281; \
  g_space_view.height = 0x116; \
  g_space_view.pixel_offset = 0x13 * 0x280

/** The usual view: the upper right quarter of the screen, beside the tactical grid. */
#define SPACE_VIEW_SIDE() \
  g_space_view.left = 0x13f; \
  g_space_view.top = 0x17; \
  g_space_view.right = 0x27f; \
  g_space_view.bottom = 0xf3; \
  g_space_view.width = 0x140; \
  g_space_view.height = 0xdc; \
  g_space_view.pixel_offset = 0x17 * 0x280 + 0x13f

#endif
