#ifndef TREK_FVD_CODEC_H
#define TREK_FVD_CODEC_H

typedef struct FvfSettings FvfSettings;
typedef struct FvfChunk FvfChunk;

#pragma pack(1)
/** The codec settings the FVF player fills in (0x1c bytes; the player's copy is g_fvf_settings at 0x189768, the codec's own copy
 *  hangs off FvfCodec::settings).  Byte-packed: the palette pointer sits at +0x11 [dec b41f0: state + 0x11]. */
struct FvfSettings {
    unsigned char  colour;          /**< +0x00 nonzero: the movie has colour planes */
    unsigned char  codec;           /**< +0x01 copied from the movie header, then cleared */
    unsigned short src_width;       /**< +0x02 movie size */
    unsigned short src_height;      /**< +0x04 */
    unsigned short mode;            /**< +0x06 bit 0: half-size output, bit 1: greyscale (luma only) [asm e8560: (mode << 3 | format) << 2] */
    unsigned short screen_width;    /**< +0x08 */
    unsigned short screen_height;   /**< +0x0a */
    unsigned short format;          /**< +0x0c screen pixel format: 0 8-bit CLUT, 1/2 15-bit, 3/4 16-bit, 5/6 24-bit (table 0x1876ab) */
    unsigned char  pal_first;       /**< +0x0e first DAC index the codec may use */
    unsigned char  pal_movie;       /**< +0x0f colours in one movie palette */
    unsigned char  pal_fixed;       /**< +0x10 fixed colours at pal_first (the game's own) */
    unsigned char *palette;         /**< +0x11 the fixed colours, 3 bytes each */
    unsigned char  page;            /**< +0x15 which half of the DAC range the first movie palette goes to */
    short          stride;          /**< +0x16 screen bytes per line */
    void         (*bank)(void);     /**< +0x18 SVGA bank-switch routine for fvf_blit_blocks, called with the bank number in al (svga_select_bank_switch or the game's own) */
};

/** A video chunk handed to FvdProcessVideoFrame() by the player. */
struct FvfChunkHeader {
    unsigned char  unread_bytes[4];
    unsigned short flags;          /**< +0x04 bit 0 key frame, bit 2 swap, bit 3 skip */
};
typedef struct FvfChunkHeader FvfChunkHeader;

struct FvfChunk {
    unsigned char *data;            /**< +0x00 the chunk; the 16-bit flags at +4: bit 0 key frame (decoded 16 times), bit 2 swap, bit 3 skip */
    short          pending;         /**< +0x04 nonzero: a frame waits to be shown; cleared when one is dropped */
    short          no_present;      /**< +0x06 nonzero: decode only, leave the screen to the caller */
    unsigned short x, y;            /**< +0x08 place on the screen */
    unsigned char *palette;         /**< +0x0c new movie palette for this chunk, or 0 */
};
#pragma pack()

#ifdef __cplusplus
extern "C" {
#endif

/* platform/dos/fvfcodec.asm (MS-DOS only) */
void  fvd_update_palette(unsigned char *rgb, int first, int count);
short fvd_make_color_lookup_table(unsigned char *rgb, int first);
void  fvd_color_init(unsigned char *rgb, int count, int movie, int first);
void  fvd_display_frame(void);
void  fvd_clear_display_flag(void);
short fvd_decode_frame(void);
void  fvd_asm_init(void);
void  make_pq_table(void);
void  fvf_build_block_table(void);
/* lib/fvf.c, lib/fvfframe.c */
short FvdInit(FvfSettings *settings);
long FvdClose(void);
short FvdProcessVideoFrame(FvfChunk *chunk, long *page);

#ifdef __cplusplus
}
#endif

#endif
