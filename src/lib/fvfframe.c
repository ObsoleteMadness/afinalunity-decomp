/** @file fvfframe.c
 *  @brief The FVF movie codec: decoding one video chunk.
 *  @compile optimised
 *  @compiler watcom95
 *  @cflags -4s -otlr -s
 *
 *  DOS VA 0xb4cf0-0xb4f5a.  A file of its own in the original too [asm]: behind fvf_free (0xb4ce3) lie zeros, the linker's filling between
 *  two object files, where the compiler would have put its own filler instructions.  The rest of the C layer is lib/fvf.c. */
#include <string.h>
#include "fvf_state.h"

/* the original calls the codec's functions: no inline expansion */
#pragma inline_depth(0)

/** Shows a new movie palette (8-bit CLUT): rebuilds the inverse table for it, loads it into the spare DAC range, swaps the ranges,
 *  and redraws every block (their DAC indices changed).  Expands in place twice in FvdProcessVideoFrame. */
#define FVF_SWAP_PALETTE(rgb)                                                       \
    result = fvd_make_color_lookup_table((rgb), g_fvf->pal_base);                     \
    if (result != 0)                                                                \
        return result;                                                              \
    fvd_update_palette((rgb), g_fvf->pal_base, g_fvf->settings->pal_movie);                \
    t = g_fvf->pal_base;                                                            \
    g_fvf->pal_base = g_fvf->pal_next;                                              \
    g_fvf->pal_next = t;                                                            \
    g_fvf->page ^= 2;                                                               \
    fvd_clear_display_flag();                                                       \
    g_fvf->redraw = 1;                                                              \
    g_fvf->pal_pending = 0

/** @brief Decodes one video chunk and shows it.
 *  @param chunk the chunk; a skip chunk (flag bit 3), or a late one that is not a swap chunk, is dropped
 *  @param page  out: the DAC page of the palette now in use
 *  @return 0, or the error of fvd_make_color_lookup_table / fvd_decode_frame
 *  @note DOS VA 0xb4cf0, 619 bytes [dec].  A key frame (flag bit 0) is decoded 16 times over: each pass refines blocks the
 *  previous one left [Video.py: "the first frame is iteratively rendered"]. */
short FvdProcessVideoFrame(FvfChunk *chunk, long *page)
{
    short result, t, i;
    unsigned short flags;

    g_fvf->chunk = chunk;
    flags = ((FvfChunkHeader *)chunk->data)->flags;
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
    result = fvd_decode_frame();
    if (result != 0)
        return result;
    if (flags & 1) {
        i = 0;
        do {
            i++;
            fvd_decode_frame();
        } while (i != 15);
    }
    *page = g_fvf->page;
    if (chunk->no_present == 0)
        fvd_display_frame();
    else
        g_fvf->redraw = 1;
    g_fvf->state = 2;
    if (flags & 4)
        g_fvf->state = 3;
    return result;
}
