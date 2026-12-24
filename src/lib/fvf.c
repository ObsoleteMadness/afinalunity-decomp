/** @file fvf.c
 *  @brief The FVF movie codec's C layer: opening and closing the codec and building its tables.
 *  @compile optimised
 *  @compiler watcom95
 *  @cflags -4s -otlr -s
 *
 *  The codec has two layers.  This file is the C part (DOS VA 0xb41f0-0xb4ce3, and fvfframe.c; optimised Watcom C, stack calling: no
 *  `mov ebp,esp` frame in the original).  The hand-written assembly is in platform/dos/fvfcodec.asm (0xe3870-0xe8899): the palette
 *  and RGB555 inverse table, the block decoder, the per-format blitters and the SVGA bank switchers.  The FVF player that streams
 *  chunks from the file and plays the audio is platform/dos/fvfaudio*.cpp: it fills the settings block g_fvf_settings (0x189768)
 *  and calls FvdInit(), then FvdProcessVideoFrame() once per video chunk, then FvdClose().
 *
 *  Picture format [asm e5740 / e43c5, matches github.com/discully/afinalunity AFU/Video.py]: 320x200, 4x4 luma blocks (ids 0-3999) at full
 *  resolution plus two colour planes at half resolution (block ids 4000-5999).  Each block has a status byte (0x185140); 0x0f means
 *  unchanged, so the blitters copy only changed blocks.  The front and back buffers swap on key frames.  The colour planes and the
 *  RGB555 inverse table are allocated only when the settings ask for them: greyscale output (mode bit 1) decodes luma only, and
 *  only an 8-bit CLUT screen (format 0) needs the inverse table.
 *
 *  Every buffer comes from the game's locked allocator (fvf_locked_alloc, with a tag 0-9 that only names it), is filled with 0xab, and
 *  is DPMI-locked again as a region: the decoder runs at interrupt time on some paths, so nothing it touches may be paged out. */

#include <string.h>
#include "fvf_state.h"

/* the original calls fvf_free() and the offset helpers: no inline expansion of this file's functions */
#pragma inline_depth(0)


/* ---- what this file needs from the rest of the game ---- */
FvfCodec  *g_fvf;                    /**< DOS 0x2117f8 */
FvfRegion  g_fvf_regions[6];         /**< DOS 0x2117b0 */
unsigned short g_fvf_offs_row;           /**< DOS 0x2117fc: block row being filled by fvf_fill_*_offsets */
unsigned short g_fvf_offs_count;         /**< DOS 0x2117fe: entries written so far */
short      g_fvf_offs_half;          /**< DOS 0x211800: nonzero: half-width rows */
signed char g_fvf_luma_row[16] = {0, 0, 4, 4, 0, 0, 4, 4, 8, 8, 12, 12, 8, 8, 12, 12};      /**< DOS 0x168a54: row of each block within a 16-block group */
signed char g_fvf_luma_col[16] = {0, 4, 0, 4, 8, 12, 8, 12, 0, 4, 0, 4, 8, 12, 8, 12};      /**< DOS 0x168a64: column offset of each block */
signed char g_fvf_colour_row[16] = {0, 0, 1, 1, 0, 0, 1, 1, 2, 2, 3, 3, 2, 2, 3, 3};    /**< DOS 0x168a74 */
signed char g_fvf_colour_col[16] = {0, 1, 0, 1, 2, 3, 2, 3, 0, 1, 0, 1, 2, 3, 2, 3};    /**< DOS 0x168a84 */

/** Allocates one codec buffer as region r: records it for fvf_free, fills it with 0xab and DPMI-locks it; gives up when either fails. */
#define LOCK_PLANE(plane) \
  p = g_fvf->allocs[g_fvf->nallocs] = fvf_locked_alloc(size, r); \
  if (p == 0) { fvf_free(); return -1; } \
  g_fvf->nallocs++; \
  memset(p, 0xab, size); \
  g_fvf_regions[r].addr = p; \
  g_fvf_regions[r].size = size; \
  g_fvf_regions[r].flags = flags; \
  g_fvf->plane = &g_fvf_regions[r]; \
  if (!dpmi_lock_regions(1, &g_fvf_regions[r])) { fvf_free(); return -1; } \
  g_fvf->nlocked++


/** @brief Opens the codec for one movie.
 *  @param settings the player's settings (g_fvf_settings)
 *  @return 0, -1 when memory runs out, -6 when the movie has no colour planes and greyscale output was not asked for
 *  @note DOS VA 0xb41f0, 1569 bytes [dec]. */
short FvdInit(FvfSettings *settings)
{
    void *p;
    short flags;
    int size;
    int r;
    short result;

    size = 64000;
    result = 0;
    flags = 0x4002;
    if (settings->colour == 0 && (settings->mode & 2) == 0)
        return -6;
    g_fvf = fvf_locked_alloc(sizeof(FvfCodec), 7);
    if (g_fvf == 0)
        return -1;
    p = g_fvf->settings = fvf_locked_alloc(sizeof(FvfSettings), 8);
    if (p == 0)
        return -1;
    memcpy(g_fvf->settings, settings, sizeof(FvfSettings));
    g_fvf->nallocs = 0;
    g_fvf->nlocked = 0;

    r = 0;
    LOCK_PLANE(luma_front);

    r = 1;
    LOCK_PLANE(luma_back);

    g_fvf->pal_pending = 0;
    g_fvf->inverse = 0;
    r = 2;
    if ((settings->mode & 2) == 0) {
        size /= r;
        LOCK_PLANE(colour_front);

        r = 3;
        LOCK_PLANE(colour_back);
        r = 4;
        if (settings->format == 0) {
            /* the inverse table is not filled with 0xab: fvd_make_color_lookup_table writes all of it */
            p = g_fvf->allocs[g_fvf->nallocs] = fvf_locked_alloc(0x8010, r);
            if (p == 0) { fvf_free(); return -1; }
            g_fvf->nallocs++;
            g_fvf_regions[r].addr = p;
            g_fvf_regions[r].size = 0x8010;
            g_fvf_regions[r].flags = flags;
            g_fvf->inverse = &g_fvf_regions[r];
            if (!dpmi_lock_regions(1, &g_fvf_regions[r])) { fvf_free(); return -1; }
            g_fvf->nlocked++;
            r = 5;
            size = g_fvf->settings->pal_movie * 3;
            p = g_fvf->pal_copy = g_fvf->allocs[g_fvf->nallocs] = fvf_locked_alloc(size, r);
            if (p == 0) { fvf_free(); return -1; }
            g_fvf->nallocs++;
            fvd_color_init(settings->palette, settings->pal_fixed, settings->pal_movie, settings->pal_first);
            fvd_update_palette(settings->palette, settings->pal_first, settings->pal_fixed);
            /* the movie palettes alternate between two DAC ranges above the fixed colours */
            if (settings->page == 0) {
                g_fvf->pal_base = settings->pal_first + settings->pal_fixed;
                g_fvf->pal_next = settings->pal_movie + g_fvf->pal_base;
                g_fvf->page = 0;
            } else {
                g_fvf->pal_next = settings->pal_first + settings->pal_fixed;
                g_fvf->pal_base = g_fvf->pal_next + settings->pal_movie;
                g_fvf->page = 2;
            }
        }
    } else if (settings->format == 0) {
        fvf_set_grey_palette(settings->pal_first);
    }
    p = g_fvf->allocs[g_fvf->nallocs] = fvf_locked_alloc(0x8000, 6);
    if (p == 0) { fvf_free(); return -1; }
    g_fvf->nallocs++;
    g_fvf_regions[r].addr = p;
    g_fvf_regions[r].size = 0x8000;
    g_fvf_regions[r].flags = flags;
    g_fvf->work = &g_fvf_regions[r];
    if (!dpmi_lock_regions(1, &g_fvf_regions[r])) { fvf_free(); return -1; }
    g_fvf->nlocked++;

    g_fvf->redraw = 0;
    g_fvf->last_width = -1;
    g_fvf->last_height = -1;
    fvd_asm_init();
    fvd_clear_display_flag();
    fvf_build_block_offsets(g_fvf->luma_offsets, g_fvf->colour_offsets);
    fvf_build_block_table();
    make_pq_table();
    return result;
}

/** @brief Greyscale on an 8-bit CLUT screen: a 64-step grey ramp in the DAC from `first`.
 *  @return 0, -1 when memory runs out
 *  @note DOS VA 0xb4820, 105 bytes [dec]. */
long fvf_set_grey_palette(unsigned char first)
{
    unsigned char *rgb;
    short i, k;

    rgb = fvf_locked_alloc(0xc0, 9);
    if (rgb == 0)
        return -1;
    k = 0;
    i = 0;
    do {
        rgb[k + 2] = i;
        rgb[k + 1] = i;
        rgb[k] = i;
        i++;
        k += 3;
    } while (i != 0x40);
    fvd_update_palette(rgb, (short)first, 0x40);
    fvf_locked_free(rgb);
    return 0;
}

/** @brief Fills the luma block offset table: for each block row, `groups` groups of `per_group` blocks, `stride` bytes per line.
 *  @note DOS VA 0xb4aa0, 202 bytes [dec].  Helper of fvf_build_block_offsets. */
void fvf_fill_luma_offsets(short stride, short group_w, short per_group, long *out, short base)
{
    short groups, g, k;

    groups = stride / group_w;
    if (g_fvf_offs_half)
        groups /= 2;
    for (g = 0; g != groups; g++)
        for (k = 0; k < per_group; k++) {
            out[g_fvf_offs_count] = g * group_w + (g_fvf_offs_row + g_fvf_luma_row[k]) * stride + g_fvf_luma_col[k] + base;
            g_fvf_offs_count++;
        }
}

/** @brief Fills the colour-plane block offset table (quarter-width lines: stride / 4 bytes each).
 *  @note DOS VA 0xb4b70, 234 bytes [dec].  Helper of fvf_build_block_offsets. */
void fvf_fill_colour_offsets(short stride, short group_w, short per_group, long *out, short base)
{
    short groups, g, k;

    groups = stride / (group_w * 4);
    if (g_fvf_offs_half)
        groups /= 2;
    for (g = 0; g != groups; g++)
        for (k = 0; k < per_group; k++) {
            out[g_fvf_offs_count] = g * group_w + (stride * (g_fvf_offs_row / 4 + g_fvf_colour_row[k])) / 4 + g_fvf_colour_col[k] + base;
            g_fvf_offs_count++;
        }
}

/** @brief Builds the block id -> offset tables in the order the decoder visits blocks: 16x16 groups down to row 192, one row of
 *  16x8 groups, then the half-width rows for the two colour planes (the second at +0xa0 / +0x28).
 *  @note DOS VA 0xb4890, 522 bytes [dec]. */
void fvf_build_block_offsets(long *luma, long *colour)
{
    g_fvf_offs_count = 0;
    g_fvf_offs_half = 0;
    g_fvf_offs_row = 0;
    do {
        fvf_fill_luma_offsets(320, 16, 16, luma, 0);
        g_fvf_offs_row += 16;
    } while (g_fvf_offs_row != 192);
    fvf_fill_luma_offsets(320, 16, 8, luma, 0);
    g_fvf_offs_half = 1;
    g_fvf_offs_row = 0;
    do {
        fvf_fill_luma_offsets(320, 16, 8, luma, 0);
        g_fvf_offs_row += 8;
    } while (g_fvf_offs_row != 96);
    fvf_fill_luma_offsets(320, 8, 2, luma, 0);
    g_fvf_offs_row = 0;
    do {
        fvf_fill_luma_offsets(320, 16, 8, luma, 0xa0);
        g_fvf_offs_row += 8;
    } while (g_fvf_offs_row != 96);
    fvf_fill_luma_offsets(320, 8, 2, luma, 0xa0);

    g_fvf_offs_count = 0;
    g_fvf_offs_half = 0;
    g_fvf_offs_row = 0;
    do {
        fvf_fill_colour_offsets(320, 4, 16, colour, 0);
        g_fvf_offs_row += 16;
    } while (g_fvf_offs_row != 192);
    fvf_fill_colour_offsets(320, 4, 8, colour, 0);
    g_fvf_offs_half = 1;
    g_fvf_offs_row = 200;
    do {
        fvf_fill_colour_offsets(320, 4, 8, colour, 0);
        g_fvf_offs_row += 8;
    } while (g_fvf_offs_row != 296);
    fvf_fill_colour_offsets(320, 2, 2, colour, 0);
    g_fvf_offs_row = 200;
    do {
        fvf_fill_colour_offsets(320, 4, 8, colour, 0x28);
        g_fvf_offs_row += 8;
    } while (g_fvf_offs_row != 296);
    fvf_fill_colour_offsets(320, 2, 2, colour, 0x28);
}

/** @brief Closes the codec.
 *  @note DOS VA 0xb4c60, 8 bytes [asm]. */
long FvdClose(void)
{
    fvf_free();
    return 0;
}

/** @brief Frees every buffer (newest first), unlocks the regions, then frees the settings copy and the state.
 *  @note DOS VA 0xb4c70, 116 bytes [asm]. */
void fvf_free(void)
{
    short i, n;

    i = g_fvf->nallocs - 1;
    while (i >= 0)
        fvf_locked_free(g_fvf->allocs[i--]);
    n = g_fvf->nlocked;
    if (n > 0)
        dpmi_unlock_regions(n, g_fvf_regions);
    fvf_locked_free(g_fvf->settings);
    fvf_locked_free(g_fvf);
}
