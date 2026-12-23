/** @file frame_pixels.h
 *  @brief What the portable versions of the drawing routines share: the frame buffer, and reading and writing it safely.
 *  (The MS-DOS versions are inline assembly: platform/dos/asm_moves.h.) */
#ifndef FRAME_PIXELS_H
#define FRAME_PIXELS_H

extern unsigned char *g_frame_buffer;       /**< DOS 0x10534c */
extern int g_screen_width;                  /**< DOS 0x105340 */
extern int g_screen_height;                 /**< DOS 0x105344 */

/** Words of the files, which have the low byte first on every machine. */
#define READ_16(p) ((p)[0] | (p)[1] << 8)
#define READ_32(p) (READ_16(p) | (unsigned)READ_16((p) + 2) << 16)

/** The size of a picture in memory, in the computer's byte order. */
#define PICTURE_WIDTH(picture) ((unsigned short *)(picture))[0]
#define PICTURE_HEIGHT(picture) ((unsigned short *)(picture))[1]

#define IS_INSIDE(area, x, y) ((x) >= (area).left && (x) <= (area).right && (y) >= (area).top && (y) <= (area).bottom)

/** Writes one pixel.  As on DOS an x outside the screen lands in a neighbouring row; only writes outside the buffer are left out. */
static void put_pixel(int x, int y, unsigned char color)
{
    int at = y * g_screen_width + x;
    if (at >= 0 && at < g_screen_width * g_screen_height) g_frame_buffer[at] = color;
}

#endif
