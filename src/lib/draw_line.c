/** @file draw_line.c
 *  @brief Draws lines and pixels in the frame buffer.
 *
 *  The original's routines are assembly; the other platforms use the C next to each.
 *  @cflags -5s -s */
#include "clip_rect.h"
#include "draw_line.h"

#if defined(PLATFORM_DOS)

int g_line_step_minor = 1;                  /**< address step of the line drawer */
int g_line_step_major = 0;
/* the clip rectangle of lines and pixels, set by screen_set_clip */
short g_line_clip_left = 0;
short g_line_clip_top = 0;
short g_line_clip_right = 0;
short g_line_clip_bottom = 0;
short g_line_pixels_left = 0;
int g_line_color = 0;

#include "../platform/dos/draw_line_asm.h"

#else

#include "frame_pixels.h"

static struct ClipRect line_clip_area = {0, 0, 0, 0};

#endif

/** @brief Draws a line, only when both of its ends are inside the clip rectangle. */
void screen_draw_line(int x1, int y1, int x2, int y2, int color)
{
#if defined(PLATFORM_DOS)
    screen_draw_line_1(); screen_draw_line_2();
#else
    int columns, rows, step_x, error, left, i;
    if (!IS_INSIDE(line_clip_area, (short)x1, (short)y1) || !IS_INSIDE(line_clip_area, (short)x2, (short)y2)) return;
    if (y1 == y2) {
        columns = x1 < x2 ? x2 - x1 : x1 - x2;
        if (columns < 4) columns++;                 /* the original leaves out the last pixel of a longer one */
        for (i = 0; i < columns; i++) put_pixel((x1 < x2 ? x1 : x2) + i, y1, (unsigned char)color);
        return;
    }
    if (y2 < y1) { i = x1; x1 = x2; x2 = i; i = y1; y1 = y2; y2 = i; }          /* always downwards */
    columns = x2 > x1 ? x2 - x1 : x1 - x2;
    rows = y2 - y1;
    step_x = x2 > x1 ? 1 : -1;
    if (columns >= rows) {
        error = 2 * rows - columns;
        for (left = columns; left >= 0; left--) {
            put_pixel(x1, y1, (unsigned char)color);
            if (error >= 0) { y1++; error -= 2 * columns; }
            x1 += step_x;
            error += 2 * rows;
        }
    } else {
        error = 2 * columns - rows;
        for (left = rows; left >= 0; left--) {
            put_pixel(x1, y1, (unsigned char)color);
            if (error >= 0) { x1 += step_x; error -= 2 * rows; }
            y1++;
            error += 2 * columns;
        }
    }
#endif
}

/** @brief Sets the clip rectangle of lines and pixels; its edges are drawn. */
void screen_set_clip(struct ClipRect *rect)
{
#if defined(PLATFORM_DOS)
    screen_set_clip_asm();
#else
    line_clip_area = *rect;
#endif
}

/** @brief Draws one pixel, if it is inside the clip rectangle. */
void screen_put_pixel(int x, int y, int color)
{
#if defined(PLATFORM_DOS)
    screen_put_pixel_asm();
#else
    if (IS_INSIDE(line_clip_area, (short)x, (short)y)) put_pixel((short)x, (short)y, (unsigned char)color);
#endif
}

/** @brief Draws a vertical line, both ends included, not clipped. */
void screen_draw_vline(int x, int top, int bottom, int color)
{
#if defined(PLATFORM_DOS)
    screen_draw_vline_asm();
#else
    int y;
    for (y = top; y <= bottom; y++) put_pixel(x, y, (unsigned char)color);
#endif
}

/** @brief Draws a horizontal line, both ends included, not clipped. */
void screen_draw_hline(int y, int left, int right, int color)
{
#if defined(PLATFORM_DOS)
    screen_draw_hline_asm();
#else
    int x;
    for (x = left; x <= right; x++) put_pixel(x, y, (unsigned char)color);
#endif
}

#if defined(PLATFORM_DOS)
/** Sets the colour (AL) and draws the line at ESI: four ints x1, y1, x2, y2. */
void line_draw_solid(void)
{
    line_draw_solid_asm();
}

/** Bresenham's algorithm, with separate ways for vertical and horizontal lines. */
void line_draw_core(void)
{
    line_draw_core_1(); line_draw_core_2(); line_draw_core_3(); line_draw_core_4(); line_draw_core_5();
}

/** Fills columns EBX to ECX of the row at EDI with g_line_color, with dwords in the middle. */
void line_fill_row(void)
{
    line_fill_row_asm();
}

#endif
