/** @file unpack.c
 *  @brief Unpacks the pictures of the game's archives, to memory or straight to the frame buffer.
 *
 *  A packed picture is a dword and a stream of bits, the highest first.  The dword's low byte is the background colour, its high word
 *  the kind (PackedKind).  The original's routines are assembly; the other platforms use the C next to each.
 *  @cflags -5s -s */
#include "unpack.h"

#if defined(PLATFORM_DOS)

#include "../platform/dos/unpack_asm.h"

void (*g_rle_run_writer)(void) = 0;         /**< the routine that writes a run */
/** image_unpack: where the top 6 bits of the stream lead */
void *g_rle_fill_entries[64] = {
    UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL,
    UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL,
    UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL,
    UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL,
    UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL,
    UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL,
    UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL,
    UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL, UNPACK_NEAR_PIXEL,
    UNPACK_NEAR_RUN, UNPACK_NEAR_RUN, UNPACK_NEAR_RUN, UNPACK_NEAR_RUN,
    UNPACK_NEAR_RUN, UNPACK_NEAR_RUN, UNPACK_NEAR_RUN, UNPACK_NEAR_RUN,
    UNPACK_NEAR_RUN, UNPACK_NEAR_RUN, UNPACK_NEAR_RUN, UNPACK_NEAR_RUN,
    UNPACK_NEAR_RUN, UNPACK_NEAR_RUN, UNPACK_NEAR_RUN, UNPACK_NEAR_RUN,
    UNPACK_BRIGHT_RUN_2, UNPACK_BRIGHT_RUN_2, UNPACK_BRIGHT_RUN_2, UNPACK_BRIGHT_RUN_2,
    UNPACK_BRIGHT_RUN_2, UNPACK_BRIGHT_RUN_2, UNPACK_BRIGHT_RUN_2, UNPACK_BRIGHT_RUN_2,
    UNPACK_BACKGROUND_RUN, UNPACK_BACKGROUND_RUN, UNPACK_BACKGROUND_RUN, UNPACK_BACKGROUND_RUN,
    UNPACK_BRIGHT_RUN_16, UNPACK_BRIGHT_RUN_16, UNPACK_LONG_RUN, UNPACK_ROW_OF_BACKGROUND
};
/** screen_draw_packed: the same */
void *g_rle_clipped_fill_entries[64] = {
    DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL,
    DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL,
    DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL,
    DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL,
    DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL,
    DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL,
    DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL,
    DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL, DRAW_PACKED_NEAR_PIXEL,
    DRAW_PACKED_NEAR_RUN, DRAW_PACKED_NEAR_RUN, DRAW_PACKED_NEAR_RUN, DRAW_PACKED_NEAR_RUN,
    DRAW_PACKED_NEAR_RUN, DRAW_PACKED_NEAR_RUN, DRAW_PACKED_NEAR_RUN, DRAW_PACKED_NEAR_RUN,
    DRAW_PACKED_NEAR_RUN, DRAW_PACKED_NEAR_RUN, DRAW_PACKED_NEAR_RUN, DRAW_PACKED_NEAR_RUN,
    DRAW_PACKED_NEAR_RUN, DRAW_PACKED_NEAR_RUN, DRAW_PACKED_NEAR_RUN, DRAW_PACKED_NEAR_RUN,
    DRAW_PACKED_BRIGHT_RUN_2, DRAW_PACKED_BRIGHT_RUN_2, DRAW_PACKED_BRIGHT_RUN_2, DRAW_PACKED_BRIGHT_RUN_2,
    DRAW_PACKED_BRIGHT_RUN_2, DRAW_PACKED_BRIGHT_RUN_2, DRAW_PACKED_BRIGHT_RUN_2, DRAW_PACKED_BRIGHT_RUN_2,
    DRAW_PACKED_BACKGROUND_RUN, DRAW_PACKED_BACKGROUND_RUN, DRAW_PACKED_BACKGROUND_RUN, DRAW_PACKED_BACKGROUND_RUN,
    DRAW_PACKED_BRIGHT_RUN_16, DRAW_PACKED_BRIGHT_RUN_16, DRAW_PACKED_LONG_RUN, DRAW_PACKED_ROW_OF_BACKGROUND
};
/** image_unpack_fixed: the four codes */
void *g_rle_image_ops[4] = {
    RLE_IMAGE_LONG_RUN, RLE_IMAGE_PIXEL, RLE_IMAGE_SHORT_RUN, RLE_IMAGE_RUN
};
/** screen_draw_packed_fixed: the four codes */
void *g_rle_screen_ops[4] = {
    RLE_SCREEN_SKIP_RUN, RLE_SCREEN_PIXEL, RLE_SCREEN_SHORT_RUN, RLE_SCREEN_RUN
};

#else

#include "frame_pixels.h"

/** The high word of a packed picture. */
enum PackedKind {
    PACKED_DELTAS = 1,      /**< codes of 4 to 22 bits, most of them relative to the last colour */
    PACKED_RUNS = 2,        /**< a 2-bit code, a colour and a length */
    PACKED_BEFORE = 3,      /**< the picture was stored earlier: this address minus the next dword */
    PACKED_RAW = 4          /**< plain pixels */
};

/** A packed picture that is being read. */
struct PackedReader {
    const unsigned char *next;
    unsigned bits;                  /**< the lowest `held` bits come next */
    int held;
    int kind;
    int row_pixels;                 /**< the length of the code for a whole row */
    unsigned char background;
    unsigned char color;            /**< of the last run */
};

/** The next `count` bits (at most 24), which stay there. */
static unsigned peek_bits(struct PackedReader *reader, int count)
{
    while (reader->held < count) { reader->bits = reader->bits << 8 | *reader->next++; reader->held += 8; }
    return reader->bits >> (reader->held - count) & ((1u << count) - 1);
}
static unsigned take_bits(struct PackedReader *reader, int count)
{
    unsigned value = peek_bits(reader, count);
    reader->held -= count;
    return value;
}

/** Starts to read a picture; follows a reference to an earlier one. */
static void open_packed(struct PackedReader *reader, const unsigned char *packed, int width)
{
    if (READ_16(packed + 2) == PACKED_BEFORE) packed -= READ_32(packed + 4);
    reader->next = packed + 4;
    reader->bits = 0;
    reader->held = 0;
    reader->kind = READ_16(packed + 2);
    reader->row_pixels = width;
    reader->background = packed[0];
    reader->color = 0xff;
}

/** Reads one run: returns its length and leaves its colour in the reader. */
static int next_run(struct PackedReader *reader)
{
    unsigned code;
    if (reader->kind == PACKED_RUNS) {
        switch (take_bits(reader, 2)) {
        case 0: reader->color = reader->background; return take_bits(reader, 8) + 1;
        case 1: reader->color = take_bits(reader, 8); return 1;
        case 2: reader->color = take_bits(reader, 8); return take_bits(reader, 3) + 1;
        default: reader->color = take_bits(reader, 8); return take_bits(reader, 8) + 1;
        }
    }
    if (peek_bits(reader, 1) == 0) {            /* 0dcc: one pixel, up to 4 colours away */
        code = take_bits(reader, 4);
        reader->color += code & 4 ? -1 - (int)(code & 3) : 1 + (int)(code & 3);
        return 1;
    }
    if (peek_bits(reader, 2) == 2) {            /* 10dc nnn: a run, up to 2 colours away */
        code = take_bits(reader, 7);
        reader->color += code & 0x10 ? -1 - (int)(code >> 3 & 1) : 1 + (int)(code >> 3 & 1);
        return (code & 7) + 1;
    }
    if (peek_bits(reader, 3) == 6) {            /* 110 ccccccc n: a colour from 0x80 */
        code = take_bits(reader, 11);
        reader->color = (code >> 1 & 0x7f) + 0x80;
        return (code & 1) + 1;
    }
    if (peek_bits(reader, 4) == 14) {           /* 1110 nnnnn: background */
        reader->color = reader->background;
        return (take_bits(reader, 9) & 0x1f) + 1;
    }
    if (peek_bits(reader, 5) == 30) {           /* 11110 ccccccc nnnn: a colour from 0x80 */
        code = take_bits(reader, 16);
        reader->color = (code >> 4 & 0x7f) + 0x80;
        return (code & 15) + 1;
    }
    if (peek_bits(reader, 6) == 62) {           /* 111110 cccccccc nnnnnnnn: any colour */
        code = take_bits(reader, 22);
        reader->color = code >> 8;
        return (code & 0xff) + 1;
    }
    take_bits(reader, 7);                       /* 111111x: a row of background */
    reader->color = reader->background;
    return reader->row_pixels;
}

#endif

#if defined(PLATFORM_DOS)      /* in the original's order: they jump into one another */
/** Writes a run and may write up to 3 bytes too many: the next run overwrites them. In: EDI = destination, ECX = length, EAX = the
 *  colour in all four bytes. Out: EDI behind the run. */
void rle_fill_run(void)
{
    rle_fill_run_asm();
}

/** Writes a run of exactly ECX bytes: used on the screen, where the byte behind a run belongs to the picture below. */
void rle_fill_run_exact(void)
{
    rle_fill_run_exact_1(); rle_fill_run_exact_2();
}

/** Stores EAX 32 times, last dword first, so that a jump into the middle writes a shorter run. */
void rle_fill_block(void)
{
    rle_fill_block_asm();
}

/** image_unpack for type 2 pictures; its first six instructions are never used. */
void image_unpack_fixed(void)
{
    image_unpack_fixed_1(); image_unpack_fixed_2(); image_unpack_fixed_3(RLE_IMAGE_NEXT_CODE); image_unpack_fixed_4();
    image_unpack_fixed_5(RLE_IMAGE_NEXT_CODE);
}

/** image_unpack for type 4 pictures; its first five instructions are never used. */
void image_unpack_plain(void)
{
    image_unpack_plain_asm();
}
#endif

/** @brief Unpacks a picture into one with a header (draw_image.h). */
void image_unpack(int width, int height, void *packed, void *image)
{
#if defined(PLATFORM_DOS)
    image_unpack_1(); image_unpack_2(); image_unpack_3(UNPACK_NEXT_CODE); image_unpack_4(UNPACK_NEXT_CODE); image_unpack_5();
    image_unpack_6(UNPACK_NEXT_CODE); image_unpack_7(); image_unpack_8();
#else
    struct PackedReader reader;
    unsigned char *to = (unsigned char *)image;
    int pixels = width * height, count;
    open_packed(&reader, (const unsigned char *)packed, width);
    if (reader.kind == PACKED_RAW && READ_16((const unsigned char *)packed + 2) == PACKED_BEFORE) return;   /* the original does not know this case */
    if (reader.kind != PACKED_DELTAS && reader.kind != PACKED_RUNS && reader.kind != PACKED_RAW) return;
    *to++ = width; *to++ = width >> 8;
    *to++ = height; *to++ = height >> 8;
    if (reader.kind == PACKED_RAW) {
        for (; pixels > 0; pixels--, to++, reader.next++) if (*reader.next != reader.background) *to = *reader.next;
        return;
    }
    while (pixels > 0) {
        count = next_run(&reader);
        for (; count > 0 && pixels > 0; count--, pixels--) *to++ = reader.color;
    }
#endif
}

#if defined(PLATFORM_DOS)
/** screen_draw_packed for type 2 pictures; its first six instructions are never used. */
void screen_draw_packed_fixed(void)
{
    screen_draw_packed_fixed_1(); screen_draw_packed_fixed_2(); screen_draw_packed_fixed_3(); screen_draw_packed_fixed_4();
    screen_draw_packed_fixed_5(RLE_SCREEN_NEXT_CODE); screen_draw_packed_fixed_6(); screen_draw_packed_fixed_7(RLE_SCREEN_NEXT_CODE);
}
#endif

/** @brief Draws a packed picture with its corner at (x, y), without its background; what is below the screen is left out. */
void screen_draw_packed(int x, int y, int width, int height, void *packed)
{
#if defined(PLATFORM_DOS)
    screen_draw_packed_1(); screen_draw_packed_2(); screen_draw_packed_3(); screen_draw_packed_4(); screen_draw_packed_5();
    screen_draw_packed_6(); screen_draw_packed_7(DRAW_PACKED_NEXT_CODE); screen_draw_packed_8();
    screen_draw_packed_9(DRAW_PACKED_NEXT_CODE); screen_draw_packed_10();
#else
    struct PackedReader reader;
    int rows = height < g_screen_height - y ? height : g_screen_height - y, column = 0, row = 0, count;
    open_packed(&reader, (const unsigned char *)packed, width);
    if (reader.kind != PACKED_DELTAS && reader.kind != PACKED_RUNS) return;
    while (row < rows) {
        count = next_run(&reader);
        for (; count > 0 && row < rows; count--) {
            if (reader.color != reader.background) put_pixel(x + column, y + row, reader.color);
            if (++column == width) { column = 0; row++; }
        }
    }
#endif
}
