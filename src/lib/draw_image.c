/** @file draw_image.c
 *  @brief Copies pictures to and from the frame buffer: opaque, with a transparent colour, clipped, or scaled.
 *
 *  A picture is two shorts, width and height, and its pixels row by row.  The original's routines are assembly and work through the
 *  helpers at the end of the file; the other platforms use the C next to each.
 *  @cflags -5s -s */
#include "colors.h"
#include "clip_rect.h"
#include "draw_image.h"
#include "screen_size.h"

#if defined(PLATFORM_DOS)

/* The clip rectangle of the pictures; all four edges are drawn. */
short g_blit_clip_left = 0;
short g_blit_clip_top = 0;
short g_blit_clip_right = SCREEN_WIDTH - 1;
short g_blit_clip_bottom = SCREEN_HEIGHT - 1;
int g_blit_transparent_color = 0;           /**< in all four bytes */
/* screen_draw_scaled: the source, the steps from pixel to pixel, and the visible part */
unsigned char *g_scaled_source = 0;
int g_scaled_width_256 = 0;                 /**< source width times the scale (256 = 1:1) */
int g_scaled_height_256 = 0;
void *g_scaled_first_col_step = 0;          /**< first visible entry of the column steps */
void *g_scaled_first_row_step = 0;
unsigned char *g_scaled_row_start = 0;      /**< source position at the start of the row */
/* the visible part of a clipped picture */
short g_blit_source_offset = 0;             /**< offset of the first visible pixel in the picture */
short g_blit_visible_width = 0;
short g_blit_visible_rows = 0;
short g_blit_row_skip = 0;                  /**< picture bytes to skip after each row */
short g_blit_left = 0;
short g_blit_top = 0;
short g_blit_right = 0;
short g_blit_bottom = 0;
short g_scaled_src_width = 0;
short g_scaled_src_height = 0;
short g_scaled_visible_width = 0;
short g_scaled_visible_height = 0;
short g_scaled_x = 0;
short g_scaled_y = 0;
short g_scaled_origin_x = 0;
short g_scaled_origin_y = 0;
short g_scaled_width = 0;
short g_scaled_height = 0;
short g_scaled_skip_cols = 0;               /**< scaled columns cut off at the left */
short g_scaled_skip_rows = 0;
unsigned char g_scaled_col_steps[2048];     /**< source step of each column, words */
unsigned char g_scaled_row_steps[1540];

#include "../platform/dos/draw_image_asm.h"

#else

#include "frame_pixels.h"

static struct ClipRect blit_clip_area = {WHOLE_SCREEN};
static unsigned char blit_transparent = 0;

/** Moves an axis that is scaled from `from` to `to` pixels one screen pixel on; returns the new error term. */
static int scale_step(int error, int from, int to, int *source)
{
    error -= from;
    if (error <= 0) do { ++*source; error += to; } while (error < 0);
    return error;
}

/** For each visible pixel of an axis: where it is in the source, `unit` bytes for each source pixel.  As in the original the error term
 *  starts afresh behind the hidden pixels, and the places have 16 bits. */
static void scale_steps(unsigned short *steps, int from, int to, int skip, int count, int unit)
{
    int error = to, source = 0;
    for (; skip > 0; skip--) error = scale_step(error, from, to, &source);
    for (error = to; count > 0; count--) {
        *steps++ = (unsigned short)(source * unit);
        error = scale_step(error, from, to, &source);
    }
}

/** Draws the pixels of a picture that differ from `transparent`; -1: all of them. */
static void draw_pixels(int x, int y, const unsigned char *image, int transparent)
{
    int width = PICTURE_WIDTH(image), height = PICTURE_HEIGHT(image), row, column;
    image += 4;
    for (row = 0; row < height; row++)
        for (column = 0; column < width; column++, image++)
            if (*image != transparent) put_pixel(x + column, y + row, *image);
}

#endif

/** @brief Draws a picture centred on (x, y), clipped, without its transparent pixels. */
void screen_draw_image_clipped(int x, int y, void *image)
{
#if defined(PLATFORM_DOS)
    screen_draw_image_clipped_asm();
#else
    const unsigned char *from = (const unsigned char *)image;
    int width = PICTURE_WIDTH(from), height = PICTURE_HEIGHT(from), row, column;
    int left = (short)x - width / 2, top = (short)y - height / 2;
    from += 4;
    for (row = 0; row < height; row++)
        for (column = 0; column < width; column++, from++)
            if (*from != blit_transparent && IS_INSIDE(blit_clip_area, left + column, top + row)) put_pixel(left + column, top + row, *from);
#endif
}

/** @brief Draws a picture with its corner at (x, y): all pixels, not clipped. */
void screen_draw_image(int x, int y, void *image)
{
#if defined(PLATFORM_DOS)
    screen_draw_image_asm();
#else
    draw_pixels((short)x, (short)y, (const unsigned char *)image, -1);
#endif
}

/** @brief Draws a picture at `scale` / 256 of its size, clipped, without its transparent pixels.
 *  @param size the picture's bytes; not used
 *  @param origin_x,origin_y the place of the picture's corner relative to (x, y), in pixels of the unscaled picture */
void screen_draw_scaled(int x, int y, void *image, int size, int scale, int origin_x, int origin_y)
{
#if defined(PLATFORM_DOS)
    screen_draw_scaled_asm();
#else
    static unsigned short column_steps[SCREEN_WIDTH], row_steps[SCREEN_HEIGHT];
    const unsigned char *from = (const unsigned char *)image, *line;
    int width = PICTURE_WIDTH(from), height = PICTURE_HEIGHT(from);
    int columns = width * (short)scale / 256, rows = height * (short)scale / 256;
    int left, top, hidden_columns = 0, hidden_rows = 0, row, column, scaled_width = columns, scaled_height = rows;
    from += 4;
    if (width == 0 || height == 0 || columns <= 0 || rows <= 0) return;
    left = (short)x + (short)origin_x * columns / width;
    top = (short)y + (short)origin_y * rows / height;
    if (left > blit_clip_area.right || left + columns <= blit_clip_area.left || top >= blit_clip_area.bottom || top + rows <= blit_clip_area.top) return;
    if (left < blit_clip_area.left) { hidden_columns = blit_clip_area.left - left; columns -= hidden_columns; left = blit_clip_area.left; }
    if (left + columns > blit_clip_area.right) columns = blit_clip_area.right - left + 1;
    if (top < blit_clip_area.top) { hidden_rows = blit_clip_area.top - top; rows -= hidden_rows; top = blit_clip_area.top; }
    if (top + rows > blit_clip_area.bottom) rows = blit_clip_area.bottom - top;     /* the original leaves out the last row */
    scale_steps(column_steps, width, scaled_width, hidden_columns, columns, 1);
    scale_steps(row_steps, height, scaled_height, hidden_rows, rows, width);
    for (row = 0; row < rows; row++) {
        line = from + row_steps[row];
        for (column = 0; column < columns; column++)
            if (line[column_steps[column]] != TRANSPARENT_COLOR) put_pixel(left + column, top + row, line[column_steps[column]]);
    }
#endif
}

/** @brief Sets the colour that screen_draw_image_clipped leaves out. */
void blit_set_transparent_color(char color)
{
#if defined(PLATFORM_DOS)
    blit_set_transparent_color_asm();
#else
    blit_transparent = (unsigned char)color;
#endif
}

/** @brief Copies a part of the frame buffer.  @param flags the page: 1 is the one behind the visible picture */
void screen_grab_rect(short x, short y, short width, short height, void *pixels, int flags)
{
#if defined(PLATFORM_DOS)
    screen_grab_rect_1(); screen_grab_rect_2();
#else
    unsigned char *to = (unsigned char *)pixels;
    int size = g_screen_width * g_screen_height, row, column, at;
    for (row = 0; row < height; row++)
        for (column = 0; column < width; column++) {
            at = flags * size + (y + row) * g_screen_width + x + column;
            *to++ = at >= 0 && at < size ? g_frame_buffer[at] : 0;
        }
#endif
}

/** @brief Turns a cursor picture into words: the low byte is ANDed with the screen, the high byte ORed.
 *  The words have no header.  The picture is as in its file: this is the only function that reads one before its size is in the computer's
 *  byte order. */
void image_to_masked_words(void *image, void *masked)
{
#if defined(PLATFORM_DOS)
    image_to_masked_words_asm();
#else
    const unsigned char *from = (const unsigned char *)image;
    unsigned short *to = (unsigned short *)masked;
    int pixels = READ_16(from) * READ_16(from + 2);
    for (from += 4; pixels > 0; pixels--, from++, to++)
        *to = *from == TRANSPARENT_COLOR ? 0xff : *from << 8;
#endif
}

/** @brief Draws a picture with its corner at (x, y), without its transparent pixels, not clipped. */
void screen_draw_transparent(int x, int y, void *image)
{
#if defined(PLATFORM_DOS)
    screen_draw_transparent_1(); screen_draw_transparent_2(); screen_draw_transparent_3(); screen_draw_transparent_4();
#else
    draw_pixels((short)x, (short)y, (const unsigned char *)image, TRANSPARENT_COLOR);
#endif
}

#if defined(PLATFORM_DOS)
/** Clips an image centred on a point. In: EBX = x, EDI = y of the centre, ESI = image (words: width, height; then the pixels). Out:
 *  carry set = nothing is visible; else EBX, EDI = first visible pixel on the screen and the g_blit_* values below it. */
void blit_clip(void)
{
    blit_clip_1(); blit_clip_2(); blit_clip_3(); blit_clip_4(); blit_clip_5();
}

/** Copies rows of pixels to the frame buffer and leaves out the transparent colour. In: EBX = x, EDI = y, ESI = first pixel, EBP =
 *  columns, CX = rows, EDX = source bytes to skip after each row. Stack during the loop: [0] columns, [4] screen bytes to the next
 *  row, [8] source bytes to the next row. */
void blit_copy_transparent(void)
{
    blit_copy_transparent_asm();
}

/** Copies a whole image (ESI, with its size words) to the frame buffer at EBX = x, EDI = y. */
void blit_copy_opaque(void)
{
    blit_copy_opaque_asm();
}

/** Works out the scaled size, clips, and copies. Arguments: [ebp+8] x, [ebp+0ch] y, [ebp+10h] scale in 1/256, [ebp+14h] width,
 *  [ebp+18h] height, [ebp+1ch] origin x, [ebp+20h] origin y. */
void scaled_draw(void)
{
    scaled_draw_1(); scaled_draw_2();
}

/** Clips the scaled image and fills the two step tables: for each screen column and row the source offset it shows. In: EAX = x, EBX
 *  = y, EDX, EBP = origin, ECX = 256. Out: carry set = nothing is visible. */
void scaled_setup(void)
{
    scaled_setup_1(); scaled_setup_2(); scaled_setup_3(); scaled_setup_4(); scaled_setup_5(); scaled_setup_6(); scaled_setup_7();
    scaled_setup_8(); scaled_setup_9(); scaled_setup_10(); scaled_setup_11();
}

/** Copies the scaled image column by column; colour 0dh is transparent. In: EBX = x, EDI = y, ECX = rows, EBP = columns, ESI =
 *  pixels, EAX = column steps, EDX = row steps. */
void scaled_blit(void)
{
    scaled_blit_1(); scaled_blit_2();
}

/** Runs the scaler's error term over the hidden columns or rows (Bresenham). In: EBX = source size, EDX = screen size, CX = steps, SI
 *  = source bytes a unit. Out: AX = source offset, DX = error term. */
void scaled_skip_steps(void)
{
    scaled_skip_steps_asm();
}

/** Stores the source offset of each visible column or row at EDI; the registers continue from scaled_skip_steps. */
void scaled_fill_steps(void)
{
    scaled_fill_steps_asm();
}

#endif
