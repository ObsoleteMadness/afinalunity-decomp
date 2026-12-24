/** @file fvf_state.h
 *  @brief The state of the FVF movie codec and the functions its C layer shares: lib/fvf.c and lib/fvfframe.c.  MS-DOS target only. */
#ifndef TREK_FVF_STATE_H
#define TREK_FVF_STATE_H
#include "fvd_codec.h"

#pragma pack(1)
typedef struct FvfRegion FvfRegion;
typedef struct FvfCodec FvfCodec;
/** One DPMI lock region (12 bytes; the array is g_fvf_regions at 0x2117b0). */
struct FvfRegion {
    void          *addr;            /**< +0x00 */
    unsigned long  size;            /**< +0x04 */
    unsigned short flags;           /**< +0x08 always 0x4002 here */
    unsigned short _pad0a;      /**< +0x0a */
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
    long          *luma_offsets;    /**< +0x20 block id -> luma buffer offset (0x177180), set by fvd_asm_init */
    long          *colour_offsets;  /**< +0x24 block id -> colour plane offset (0x1713c0), set by fvd_asm_init */
    short          redraw;          /**< +0x28 nonzero: the next fvd_display_frame redraws every block */
    short          last_width;      /**< +0x2a -1: the bank plan is recomputed on the first present */
    short          last_height;     /**< +0x2c -1 */
    char           state;           /**< +0x2e 2 frame shown, 3 frame shown and buffers swapped */
    signed char    page;            /**< +0x2f bit 1: which DAC half holds the current movie palette */
    unsigned char  untouched_after_page[10];  /**< +0x30 */
    void          *allocs[16];      /**< +0x3a every allocation, for fvf_free */
    short          nallocs;         /**< +0x7a */
    short          nlocked;         /**< +0x7c regions locked in g_fvf_regions */
    short          pal_base;        /**< +0x7e DAC index of the palette in use */
    short          pal_next;        /**< +0x80 DAC index the next palette goes to */
    short          pal_pending;     /**< +0x82 nonzero: pal_copy holds a palette not yet shown */
    unsigned char *pal_copy;        /**< +0x84 pal_movie * 3 bytes (8-bit CLUT only) */
};
#pragma pack()

extern FvfCodec *g_fvf;               /**< DOS 0x2117f8 */

void *fvf_locked_alloc(long size, int tag);         /**< DOS 0x178b8: the game's DPMI-locked allocator (fvf_locked_alloc) */
void  fvf_locked_free(void *p);                     /**< DOS 0x178ec (fvf_locked_free) */
int   dpmi_lock_regions(int count, FvfRegion *r);   /**< DOS 0xc33e0: nonzero on success */
void  dpmi_unlock_regions(int count, FvfRegion *r); /**< DOS 0xc34aa */

/* platform/dos/fvfcodec.asm */
void  fvd_update_palette(unsigned char *rgb, int first, int count);
short fvd_make_color_lookup_table(unsigned char *rgb, int first);
void  fvd_color_init(unsigned char *rgb, int count, int movie, int first);
void  fvd_display_frame(void);
void  fvd_clear_display_flag(void);
short fvd_decode_frame(void);
void  fvd_asm_init(void);
void  make_pq_table(void);
void  fvf_build_block_table(void);

void fvf_free(void);
long fvf_set_grey_palette(unsigned char first);
void fvf_build_block_offsets(long *luma, long *colour);
#endif
