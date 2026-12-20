/** @file fvf.cpp
 *  @brief The FVF movie codec's C layer: opening the codec, building its tables, and decoding one video chunk.
 *  @compile optimised
 *  @compiler watcom95
 *  @cflags -4s -otlr -s
 *
 *  The codec has two layers.  This file is the C part (DOS VA 0xb41f0-0xb4ce3, optimised Watcom C, stack calling: no
 *  `mov ebp,esp` frame in the original).  The hand-written assembly is in platform/dos/fvfcodec.asm (0xe3870-0xe8899): the palette
 *  and RGB555 inverse table, the block decoder, the per-format blitters and the SVGA bank switchers.  The FVF player that streams
 *  chunks from the file and plays the audio is platform/dos/fvfaudio*.cpp: it fills the settings block g_fvf_settings (0x189768)
 *  and calls fvf_open(), then fvf_decode_frame() once per video chunk, then fvf_close().
 *
 *  Picture format [asm e5740 / e43c5, matches vendor/afinalunity/AFU/Video.py]: 320x200, 4x4 luma blocks (ids 0-3999) at full
 *  resolution plus two colour planes at half resolution (block ids 4000-5999).  Each block has a status byte (0x185140); 0x0f means
 *  unchanged, so the blitters copy only changed blocks.  The front and back buffers swap on key frames.  The colour planes and the
 *  RGB555 inverse table are allocated only when the settings ask for them: greyscale output (mode bit 1) decodes luma only, and
 *  only an 8-bit CLUT screen (format 0) needs the inverse table.
 *
 *  Every buffer comes from the game's locked allocator (fvfaudio_178b8, with a tag 0-9 that only names it), is filled with 0xab, and
 *  is DPMI-locked again as a region: the decoder runs at interrupt time on some paths, so nothing it touches may be paged out. */



#include <string.h>

/* the original calls fvf_free() and the offset helpers: no inline expansion of this file's functions */
#pragma inline_depth(0)

#pragma pack(1)
typedef struct FvfSettings FvfSettings;
typedef struct FvfRegion FvfRegion;
typedef struct FvfChunk FvfChunk;
typedef struct FvfCodec FvfCodec;
/** The codec settings the FVF player fills in (0x1c bytes; the player's copy is g_fvf_settings at 0x189768, the codec's own copy
 *  hangs off FvfCodec::settings).  Byte-packed: the palette pointer sits at +0x11 [dec b41f0: param_1 + 0x11]. */
struct FvfSettings {
    unsigned char  colour;          /**< +0x00 nonzero: the movie has colour planes */
    unsigned char  unknown_01[5];   /**< +0x01 */
    unsigned short mode;            /**< +0x06 bit 0: half-size output, bit 1: greyscale (luma only) [asm e8560: (mode << 3 | format) << 2] */
    unsigned char  unknown_08[4];   /**< +0x08 */
    unsigned short format;          /**< +0x0c screen pixel format: 0 8-bit CLUT, 1/2 15-bit, 3/4 16-bit, 5/6 24-bit (table 0x1876ab) */
    unsigned char  pal_first;       /**< +0x0e first DAC index the codec may use */
    unsigned char  pal_movie;       /**< +0x0f colours in one movie palette */
    unsigned char  pal_fixed;       /**< +0x10 fixed colours at pal_first (the game's own) */
    unsigned char *palette;         /**< +0x11 the fixed colours, 3 bytes each */
    unsigned char  page;            /**< +0x15 which half of the DAC range the first movie palette goes to */
    unsigned char  unknown_16[2];   /**< +0x16 */
    void         (*bank)(void);     /**< +0x18 SVGA bank-switch routine for fvf_blit_blocks (svga_select_bank_switch or the game's own) */
};

/** One DPMI lock region (12 bytes; the array is g_fvf_regions at 0x2117b0). */
struct FvfRegion {
    void          *addr;            /**< +0x00 */
    unsigned long  size;            /**< +0x04 */
    unsigned short flags;           /**< +0x08 always 0x4002 here */
    unsigned short unknown_0a;      /**< +0x0a */
};

/** A video chunk handed to fvf_decode_frame() by the player. */
struct FvfChunk {
    unsigned char *data;            /**< +0x00 the chunk; the 16-bit flags at +4: bit 0 key frame (decoded 16 times), bit 2 swap, bit 3 skip */
    short          pending;         /**< +0x04 nonzero: a frame waits to be shown; cleared when one is dropped */
    short          no_present;      /**< +0x06 nonzero: decode only, leave the screen to the caller */
    unsigned char  unknown_08[4];   /**< +0x08 */
    unsigned char *palette;         /**< +0x0c new movie palette for this chunk, or 0 */
};

/** The codec state (0x88 bytes, from the locked allocator; g_fvf at 0x2117f8). */
struct FvfCodec {
    FvfSettings   *settings;        /**< +0x00 the codec's copy of the settings */
    FvfChunk      *chunk;           /**< +0x04 the chunk being decoded */
    FvfRegion     *luma_front;      /**< +0x08 64000 bytes */
    FvfRegion     *luma_back;       /**< +0x0c 64000 bytes */
    FvfRegion     *colour_front;    /**< +0x10 32000 bytes (colour only) */
    FvfRegion     *colour_back;     /**< +0x14 32000 bytes (colour only) */
    FvfRegion     *work;            /**< +0x18 0x8000 bytes */
    FvfRegion     *inverse;         /**< +0x1c RGB555 -> DAC index, 0x8010 bytes (8-bit CLUT only), else 0 */
    long          *luma_offsets;    /**< +0x20 block id -> luma buffer offset (0x177180), set by fvf_setup_output */
    long          *colour_offsets;  /**< +0x24 block id -> colour plane offset (0x1713c0), set by fvf_setup_output */
    short          redraw;          /**< +0x28 nonzero: the next fvf_present redraws every block */
    short          last_width;      /**< +0x2a -1: the bank plan is recomputed on the first present */
    short          last_height;     /**< +0x2c -1 */
    char           state;           /**< +0x2e 2 frame shown, 3 frame shown and buffers swapped */
    char           page;            /**< +0x2f bit 1: which DAC half holds the current movie palette */
    unsigned char  unknown_30[10];  /**< +0x30 */
    void          *allocs[16];      /**< +0x3a every allocation, for fvf_free */
    short          nallocs;         /**< +0x7a */
    short          nlocked;         /**< +0x7c regions locked in g_fvf_regions */
    short          pal_base;        /**< +0x7e DAC index of the palette in use */
    short          pal_next;        /**< +0x80 DAC index the next palette goes to */
    short          pal_pending;     /**< +0x82 nonzero: pal_copy holds a palette not yet shown */
    unsigned char *pal_copy;        /**< +0x84 pal_movie * 3 bytes (8-bit CLUT only) */
};
#pragma pack()

/* ---- what this file needs from the rest of the game ---- */
extern FvfCodec  *g_fvf;                    /**< DOS 0x2117f8 */
extern FvfRegion  g_fvf_regions[6];         /**< DOS 0x2117b0 */
extern short      g_fvf_offs_row;           /**< DOS 0x2117fc: block row being filled by fvf_fill_*_offsets */
extern short      g_fvf_offs_count;         /**< DOS 0x2117fe: entries written so far */
extern short      g_fvf_offs_half;          /**< DOS 0x211800: nonzero: half-width rows */
extern signed char g_fvf_luma_row[16];      /**< DOS 0x168a54: row of each block within a 16-block group */
extern signed char g_fvf_luma_col[16];      /**< DOS 0x168a64: column offset of each block */
extern signed char g_fvf_colour_row[16];    /**< DOS 0x168a74 */
extern signed char g_fvf_colour_col[16];    /**< DOS 0x168a84 */

void *fvf_locked_alloc(long size, int tag);         /**< DOS 0x178b8: the game's DPMI-locked allocator (fvfaudio_178b8) */
void  fvf_locked_free(void *p);                     /**< DOS 0x178ec (fvfaudio_178ec) */
int   dpmi_lock_regions(int count, FvfRegion *r);   /**< DOS 0xc33e0: nonzero on success */
void  dpmi_unlock_regions(int count, FvfRegion *r); /**< DOS 0xc34aa */

/* platform/dos/fvfcodec.asm */
void  fvf_set_dac(unsigned char *rgb, int first, int count);
short fvf_build_inverse_palette(unsigned char *rgb, int first);
void  fvf_palette_keys(unsigned char *rgb, int count, int movie, int first);
void  fvf_present(void);
void  fvf_clear_block_status(void);
short fvf_decode_planes(void);
void  fvf_setup_output(void);
void  fvf_build_modifier_table(void);
void  fvf_build_block_table(void);

void fvf_free(void);
long fvf_set_grey_palette(unsigned char first);
void fvf_build_block_offsets(long *luma, long *colour);

/** Allocates one codec buffer: records it for fvf_free, fills it with 0xab, and DPMI-locks it as region `r`.  Expands in place
 *  (the original repeats the sequence for each buffer). */
#define FVF_BUFFER(FIELD_, R_, SIZE_, TAG_)                                         \
    p = fvf_locked_alloc((SIZE_), (TAG_));                                        \
    g_fvf->allocs[g_fvf->nallocs] = p;                                          \
    if (p == 0) { fvf_free(); return -1; }                                      \
    g_fvf->nallocs++;                                                           \
    memset(p, 0xab, (SIZE_));                                                    \
    g_fvf_regions[R_].addr = p;                                                  \
    g_fvf_regions[R_].size = (SIZE_);                                             \
    g_fvf_regions[R_].flags = 0x4002;                                            \
    g_fvf->FIELD_ = &g_fvf_regions[R_];                                           \
    if (!dpmi_lock_regions(1, &g_fvf_regions[R_])) { fvf_free(); return -1; }    \
    g_fvf->nlocked++

/** @brief Opens the codec for one movie.
 *  @param settings the player's settings (g_fvf_settings)
 *  @return 0, -1 when memory runs out, -6 when the movie has no colour planes and greyscale output was not asked for
 *  @note DOS VA 0xb41f0, 1569 bytes [dec]. */
long fvf_open(FvfSettings *settings)
{
    void *p;
    short r;

    if (settings->colour == 0 && (settings->mode & 2) == 0)
        return -6;
    g_fvf = (FvfCodec *)fvf_locked_alloc(sizeof(FvfCodec), 7);
    if (g_fvf == 0)
        return -1;
    g_fvf->settings = (FvfSettings *)fvf_locked_alloc(sizeof(FvfSettings), 8);
    if (g_fvf->settings == 0)
        return -1;
    memcpy(g_fvf->settings, settings, sizeof(FvfSettings));
    g_fvf->nallocs = 0;
    g_fvf->nlocked = 0;

    FVF_BUFFER(luma_front, 0, 64000, 0);
    FVF_BUFFER(luma_back, 1, 64000, 1);
    g_fvf->pal_pending = 0;
    g_fvf->inverse = 0;
    r = 2;
    if ((settings->mode & 2) == 0) {
        FVF_BUFFER(colour_front, 2, 32000, 2);
        FVF_BUFFER(colour_back, 3, 32000, 3);
        r = 4;
        if (settings->format == 0) {
            /* the inverse table is not filled with 0xab: fvf_build_inverse_palette writes all of it */
            p = fvf_locked_alloc(0x8010, 4);
            g_fvf->allocs[g_fvf->nallocs] = p;
            if (p == 0) { fvf_free(); return -1; }
            g_fvf->nallocs++;
            g_fvf_regions[4].addr = p;
            g_fvf_regions[4].size = 0x8010;
            g_fvf_regions[4].flags = 0x4002;
            g_fvf->inverse = &g_fvf_regions[4];
            if (!dpmi_lock_regions(1, &g_fvf_regions[4])) { fvf_free(); return -1; }
            g_fvf->nlocked++;
            r = 5;
            p = fvf_locked_alloc(g_fvf->settings->pal_movie * 3, 5);
            g_fvf->allocs[g_fvf->nallocs] = p;
            g_fvf->pal_copy = (unsigned char *)p;
            if (p == 0) { fvf_free(); return -1; }
            g_fvf->nallocs++;
            fvf_palette_keys(settings->palette, settings->pal_fixed, settings->pal_movie, settings->pal_first);
            fvf_set_dac(settings->palette, settings->pal_first, settings->pal_fixed);
            /* the movie palettes alternate between two DAC ranges above the fixed colours */
            if (settings->page == 0) {
                g_fvf->pal_base = settings->pal_first + settings->pal_fixed;
                g_fvf->pal_next = settings->pal_movie + g_fvf->pal_base;
                g_fvf->page = 0;
            } else {
                g_fvf->pal_next = settings->pal_first + settings->pal_fixed;
                g_fvf->pal_base = settings->pal_movie + g_fvf->pal_next;
                g_fvf->page = 2;
            }
        }
    } else if (settings->format == 0) {
        fvf_set_grey_palette(settings->pal_first);
    }
    p = fvf_locked_alloc(0x8000, 6);
    g_fvf->allocs[g_fvf->nallocs] = p;
    if (p == 0) { fvf_free(); return -1; }
    g_fvf->nallocs++;
    g_fvf_regions[r].addr = p;
    g_fvf_regions[r].size = 0x8000;
    g_fvf_regions[r].flags = 0x4002;
    g_fvf->work = &g_fvf_regions[r];
    if (!dpmi_lock_regions(1, &g_fvf_regions[r])) { fvf_free(); return -1; }
    g_fvf->nlocked++;

    g_fvf->redraw = 0;
    g_fvf->last_width = -1;
    g_fvf->last_height = -1;
    fvf_setup_output();
    fvf_clear_block_status();
    fvf_build_block_offsets(g_fvf->luma_offsets, g_fvf->colour_offsets);
    fvf_build_block_table();
    fvf_build_modifier_table();
    return 0;
}

/** @brief Greyscale on an 8-bit CLUT screen: a 64-step grey ramp in the DAC from `first`.
 *  @return 0, -1 when memory runs out
 *  @note DOS VA 0xb4820, 105 bytes [dec]. */
long fvf_set_grey_palette(unsigned char first)
{
    unsigned char *rgb;
    short i, k;

    rgb = (unsigned char *)fvf_locked_alloc(0xc0, 9);
    if (rgb == 0)
        return -1;
    k = 0;
    i = 0;
    do {
        rgb[k + 2] = (unsigned char)i;
        rgb[k + 1] = (unsigned char)i;
        rgb[k] = (unsigned char)i;
        i++;
        k += 3;
    } while (i != 0x40);
    fvf_set_dac(rgb, (short)first, 0x40);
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
        groups = groups / 2;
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
        groups = groups / 2;
    for (g = 0; g != groups; g++)
        for (k = 0; k < per_group; k++) {
            out[g_fvf_offs_count] = group_w * g + (stride * (g_fvf_offs_row / 4 + g_fvf_colour_row[k])) / 4 + g_fvf_colour_col[k] + base;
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
long fvf_close(void)
{
    fvf_free();
    return 0;
}

/** @brief Frees every buffer (newest first), unlocks the regions, then frees the settings copy and the state.
 *  @note DOS VA 0xb4c70, 116 bytes [asm]. */
void fvf_free(void)
{
    short i;

    i = g_fvf->nallocs - 1;
    while (i >= 0)
        fvf_locked_free(g_fvf->allocs[i--]);
    if (g_fvf->nlocked > 0)
        dpmi_unlock_regions(g_fvf->nlocked, g_fvf_regions);
    fvf_locked_free(g_fvf->settings);
    fvf_locked_free(g_fvf);
}

/** Shows a new movie palette (8-bit CLUT): rebuilds the inverse table for it, loads it into the spare DAC range, swaps the ranges,
 *  and redraws every block (their DAC indices changed).  Expands in place twice in fvf_decode_frame. */
#define FVF_SWAP_PALETTE(rgb)                                                       \
    result = fvf_build_inverse_palette((rgb), g_fvf->pal_base);                     \
    if (result != 0)                                                                \
        return result;                                                              \
    fvf_set_dac((rgb), g_fvf->pal_base, g_fvf->settings->pal_movie);                \
    t = g_fvf->pal_base;                                                            \
    g_fvf->pal_base = g_fvf->pal_next;                                              \
    g_fvf->pal_next = t;                                                            \
    g_fvf->page ^= 2;                                                               \
    fvf_clear_block_status();                                                       \
    g_fvf->redraw = 1;                                                              \
    g_fvf->pal_pending = 0

/** @brief Decodes one video chunk and shows it.
 *  @param chunk the chunk; a skip chunk (flag bit 3), or a late one that is not a swap chunk, is dropped
 *  @param page  out: the DAC page of the palette now in use
 *  @return 0, or the error of fvf_build_inverse_palette / fvf_decode_planes
 *  @note DOS VA 0xb4cf0, 619 bytes [dec].  A key frame (flag bit 0) is decoded 16 times over: each pass refines blocks the
 *  previous one left [Video.py: "the first frame is iteratively rendered"]. */
long fvf_decode_frame(FvfChunk *chunk, long *page)
{
    unsigned short flags;
    short result, t, i;

    g_fvf->chunk = chunk;
    flags = *(unsigned short *)(chunk->data + 4);
    if (flags & 8) {
        g_fvf->state = 2;
        chunk->pending = 0;
        return 0;
    }
    if (chunk->palette != 0 && g_fvf->settings->format == 0) {
        if (chunk->no_present == 0) {
            FVF_SWAP_PALETTE(chunk->palette);
        } else {
            /* not shown yet: keep the palette until a chunk is */
            memcpy(g_fvf->pal_copy, chunk->palette, g_fvf->settings->pal_movie * 3);
            g_fvf->pal_pending = 1;
        }
    } else if ((flags & 4) == 0 && chunk->pending != 0) {
        /* late, and not a swap chunk: drop it */
        chunk->pending = 0;
        g_fvf->state = 2;
        return 0;
    }
    if (g_fvf->pal_pending != 0 && chunk->no_present == 0) {
        FVF_SWAP_PALETTE(g_fvf->pal_copy);
    }
    result = fvf_decode_planes();
    if (result == 0) {
        if (flags & 1) {
            i = 0;
            do {
                i++;
                fvf_decode_planes();
            } while (i != 15);
        }
        *page = g_fvf->page;
        if (chunk->no_present == 0)
            fvf_present();
        else
            g_fvf->redraw = 1;
        g_fvf->state = 2;
        if (flags & 4)
            g_fvf->state = 3;
    }
    return result;
}
