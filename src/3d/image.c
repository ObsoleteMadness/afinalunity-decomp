/** @file image.c
 *  @brief 3D renderer (lib3d): texture image files.  GIF (files named .IMG), IFF ILBM/PBM (.LBM) and PCX, read
 *         through the sttng3d file glue into an Image: 8-bit pixels and an RGB palette.
 *  @compile optimised
 *
 *  DOS VA 0xbe9f0-0xbfbd0, one object module: the original zero-fills after the raster module (src/3d/raster.c)
 *  to 0xbe9f0; the Watcom runtime's strstr follows at 0xbfbd0.  Watcom 10.0 `-5s -oneatx -s`, C.  swap32 and swap16
 *  are defined last, so the compiler inlines them into every caller. */

#include "lib3d.h"
#include "file_layout.h"

/** @brief A GIF's logical screen descriptor, after the 6-byte signature [asm: image_read_img]. */
typedef struct GifScreen {
    char sig[6];
    short width;
    short height;
    union {
        unsigned char flags;
        struct {
            BITS_4(unsigned char,
                bits : 3,               /**< colour-table bits - 1 */
                sorted : 1,
                res : 3,
                global : 1,             /**< a global colour table follows */
                : 0)
        } f;
    } u;
    unsigned char background;
    unsigned char aspect;
} GifScreen;

/** @brief A GIF image descriptor (after its ','), read as 9 bytes [asm: image_read_img]. */
typedef struct GifImage {
    short left;
    short top;
    short width;
    short height;
    union {
        unsigned char flags;
        struct {
            BITS_5(unsigned char,
                bits : 3,               /**< local colour-table bits - 1 */
                res : 2,
                sorted : 1,
                interlaced : 1,
                local : 1,              /**< a local colour table follows */
                : 0)
        } f;
    } u;
} GifImage;

/** @brief An image as image_load returns it [asm: image_load]. */
typedef struct ImageInfo {
    int width;
    int height;
    void *palette;          /**< +0x08 */
    void *pixels;           /**< +0x0c */
} ImageInfo;

/** @brief IFF BMHD chunk, byte-swapped where read [asm: lbm_read_body, lbm_planar]. */
typedef struct LbmHeader {
    short width;
    short height;
    short x;
    short y;
    signed char planes;     /**< +0x08 */
    char masking;           /**< +0x09: 1 an extra mask plane */
    char compression;       /**< +0x0a: 0 none, else ByteRun1 */
    char pad;
    short transparent;      /**< +0x0c */
    char x_aspect;
    char y_aspect;
    short page_width;
    short page_height;
} LbmHeader;

/** @brief PCX file header, 128 bytes [asm: image_read_pcx]. */
typedef struct PcxHeader {
    char manufacturer;      /**< 10 */
    char version;           /**< 5 */
    char encoding;
    char bits;
    short xmin;             /**< +0x04 */
    short ymin;
    short xmax;             /**< +0x08 */
    short ymax;
    short hdpi;
    short vdpi;
    char colormap[48];
    char reserved;
    char planes;
    short bytes_per_line;   /**< +0x42 */
    short palette_info;
    char filler[58];
} PcxHeader;

extern unsigned char g_img_line[4096];      /**< DOS 0x237174: one decoded row */
extern unsigned short g_gif_prefix[4096];   /**< DOS 0x238178: LZW code prefixes */
extern unsigned char g_gif_suffix[4096];    /**< DOS 0x23a178: LZW code last bytes */
extern unsigned char g_gif_stack[4097];     /**< DOS 0x23b178: LZW output, reversed */
extern unsigned short g_gif_masks[13];      /**< DOS 0x16cc04: (1 << bits) - 1 */
extern unsigned short g_gif_step[5];        /**< DOS 0x16cc24: interlace row steps 8, 8, 4, 2 */
extern unsigned short g_gif_start[5];       /**< DOS 0x16cc2e: interlace pass first rows 0, 4, 2, 1 */
extern short g_lbm_pbm;                     /**< DOS 0x238174: 1 a chunky PBM, 0 a planar ILBM */
extern short g_pcx_row_bytes;               /**< DOS 0x238176 */
extern PcxHeader g_pcx_header;              /**< DOS 0x2370f4 */
extern LbmHeader *g_lbm_bmhd;               /**< DOS 0x16cbf8 */
extern void *g_lbm_body;                    /**< DOS 0x16cbfc */
extern void *g_lbm_cmap;                    /**< DOS 0x16cc00 */
extern signed char g_lbm_bitmask[8];        /**< DOS 0x16cbe8: 0x80 >> bit */
extern unsigned char g_lbm_planebit[8];     /**< DOS 0x16cbf0: 1 << plane */

int image_load(char *name, ImageInfo *out);              /**< DOS 0xbea5c */
short gif_decode(short min, Image *img);                 /**< DOS 0xbedf4 */
void gif_skip_ext(void);                                 /**< DOS 0xbf2f0 */
LbmHeader *lbm_read_bmhd(void);                          /**< DOS 0xbf4c4 */
void *lbm_read_cmap(void);                               /**< DOS 0xbf5e4 */
void *lbm_read_body(void);                               /**< DOS 0xbf6c0 */
short lbm_unpack(char *dst, short n);                    /**< DOS 0xbf888 */
void lbm_planar(signed char *src, unsigned char *dst);   /**< DOS 0xbf920 */
long swap32(long x);                                     /**< DOS 0xbf9c4 */
short swap16(short x);                                   /**< DOS 0xbf9fc */
void pcx_read_row(unsigned char *dst);                   /**< DOS 0xbfb70 */

/** @brief Free an image_load result: 0 everything, 1 the pixels, 2 the palette.
 *  @note DOS VA 0xbe9f0 [asm]; no caller found by a direct call. */
void image_free(ImageInfo *im, unsigned what)
{
    switch (what) {
    case IMAGE_ALL:
        sttng3d_free(im->pixels);
        sttng3d_free(im->palette);
        im->pixels = 0;
        im->palette = 0;
        break;
    case IMAGE_PIXELS:
        sttng3d_free(im->pixels);
        im->pixels = 0;
        break;
    case IMAGE_PALETTE:
        sttng3d_free(im->palette);
        im->palette = 0;
        break;
    }
}

/** @brief Load an image by its extension (IMG, LBM or PCX).  Returns 0, or 1 on any failure.
 *  @note DOS VA 0xbea5c [asm]; no caller found by a direct call (texture_load reads the formats itself). */
int image_load(char *name, ImageInfo *out)
{
    Image img;
    char ext[12];
    int r;

    img.palette = 0;
    img.pixels = 0;
    if (sttng3d_open(name, "rb") != 0) {
        image_get_ext(name, ext);
        r = -1;
        if (strnicmp(ext, "IMG", 3) == 0)
            r = image_read_img(&img);
        else if (strnicmp(ext, "LBM", 3) == 0)
            r = image_read_lbm(&img);
        else if (strnicmp(ext, "PCX", 3) == 0)
            r = image_read_pcx(&img);
        sttng3d_close();
        if (r == 0) {
            out->width = img.width;
            out->height = img.height;
            out->pixels = img.pixels;
            out->palette = img.palette;
            return 0;
        }
    }
    return 1;
}

/** @brief Copy the extension of a path (after its first '.') into ext.
 *  @note DOS VA 0xbeb60 [asm]. */
void image_get_ext(char *path, char *ext)
{
    while (*path != '\0' && *path != (char)'.')
        path++;
    if (*path == (char)'.')
        path++;
    while (*path != '\0')
        *ext++ = *path++;
    *ext = '\0';
}

/** @brief Read a GIF: the screen's colour table, then each image (the last one read wins).  Returns 0, 1 not a GIF,
 *         2 a read error, 6 out of memory, or gif_decode's error.
 *  @note DOS VA 0xbeb94 [asm].  A local colour table is checked against the separator byte (0x2c) rather than
 *        its own size, so an image with one always fails with 2: the original's behaviour, kept. */
short image_read_img(Image *img)
{
    GifScreen hdr;
    GifImage desc;
    int c;
    int n;
    int r;

    if (sttng3d_read(&hdr, 13) != 13 || memcmp(hdr.sig, "GIF", 3) != 0)
        return 1;
    FILE_NUMBERS(&hdr, sizeof(hdr), "b6 h2 b3");
    img->width = hdr.width;
    img->height = hdr.height;
    img->bpp = (hdr.u.flags & 7) + 1;
    img->transparent = hdr.background;
    img->palette = 0;
    if (hdr.u.f.global) {
        n = (1 << ((hdr.u.flags & 7) + 1)) * 3;
        img->palette = sttng3d_alloc(n);
        if (sttng3d_read(img->palette, n) != n) {
            sttng3d_free(img->palette);
            return 2;
        }
    }
    for (;;) {
        c = sttng3d_getc();
        if (c != ',' && c != '!' && c != 0)
            break;
        if (c == ',') {
            if (sttng3d_read(&desc, 9) != 9) {
                sttng3d_free(img->palette);
                return 2;
            }
            FILE_NUMBERS(&desc, sizeof(desc), "h4 b");
            img->width = desc.width;
            img->height = desc.height;
            img->pixels = sttng3d_alloc(img->width * img->height);
            if (img->pixels == 0) {
                sttng3d_free(img->palette);
                return 6;
            }
            if (desc.u.f.local) {
                n = (1 << ((desc.u.flags & 7) + 1)) * 3;
                sttng3d_free(img->palette);
                img->palette = sttng3d_alloc(n);
                if (sttng3d_read(img->palette, n) != c) {
                    sttng3d_free(img->palette);
                    sttng3d_free(img->pixels);
                    return 2;
                }
                img->bpp = (desc.u.flags & 7) + 1;
            }
            c = sttng3d_getc();
            if (c == -1) {
                sttng3d_free(img->palette);
                sttng3d_free(img->pixels);
                return 1;
            }
            img->flags = desc.u.flags;
            r = gif_decode(c, img);
            if (r != 0) {
                sttng3d_free(img->palette);
                sttng3d_free(img->pixels);
                return r;
            }
        } else if (c == '!') {
            gif_skip_ext();
        }
    }
    return 0;
}

/** @brief The next byte of a GIF data sub-block; refills buf from the file at its end (3 when the data runs out). */
#define GIF_NEXT_BYTE(short_data) \
    if (++p >= end) { \
        if ((k = sttng3d_getc()) < 1) \
            goto short_data; \
        n = k; \
        i = sttng3d_read(buf, n); \
        p = buf; \
        end = p + i; \
        if (end < p + n) { \
        short_data: \
            err = 3; \
            goto done; \
        } \
    }

/** @brief Decode GIF LZW data into img->pixels, de-interlacing when flags has 0x40.  Returns 0 at the end code,
 *         3 short data, 4 a code beyond the table, 5 a bad first code, 7 a bad minimum code size.
 *  @note DOS VA 0xbedf4 [asm]. */
short gif_decode(short min, Image *img)
{
    unsigned char *stack1;      /* g_gif_stack + 1 */
    int n;                      /* sub-block length */
    int left;                   /* nb, top and column: held for a moment, see GAPS.md 2026-12-25 */
    unsigned short init_size;   /* code size after a clear */
    short err;                  /* the result */
    unsigned short fin;         /* first byte of the last string */
    unsigned short nb;
    unsigned short clear;       /* the clear code; clear + 1 ends the data */
    int top;
    unsigned short x;
    unsigned short cur;         /* the code just read, kept for old */
    unsigned char *dest;        /* img->pixels */
    unsigned short first;       /* first free table slot after a clear */
    unsigned char *end;
    unsigned char *p;
    unsigned short y;           /* output row */
    unsigned short code;
    unsigned char *sp;          /* top of the LZW output stack */
    unsigned short max;         /* 1 << size */
    unsigned short bits;        /* bits already used from *p */
    unsigned char buf[256];
    int i;
    unsigned short k;           /* the length byte as read */
    unsigned short size;        /* current code size in bits */
    unsigned short old;         /* previous code, 0xffff after a clear */
    unsigned short pass;        /* interlace pass */
    unsigned short next;        /* next free table slot */
    int column;

    x = y = pass = 0;
    p = end = buf;
    bits = 8;
    if (min < 2 || min > 8) {
        err = 7;
        goto done;
    }
    clear = 1 << min;
    next = first = clear + 2;
    max = 1 << (size = min + 1);
    stack1 = g_gif_stack;
    stack1++;
    old = fin = 0xffff;
    dest = img->pixels;
    init_size = size;
    for (;;) {
        if (bits == 8) {
            GIF_NEXT_BYTE(short_data1);
            bits = 0;
        }
        code = *p;
        nb = size + bits;
        if (nb <= 8) {
            *p >>= size;
            left = nb;
            bits = left;
        } else {
            GIF_NEXT_BYTE(short_data2);
            code |= *p << (8 - bits);
            if (nb <= 16) {
                nb -= 8;
                *p >>= (bits = nb);
            } else {
                GIF_NEXT_BYTE(short_data3);
                code |= *p << (16 - bits);
                nb -= 16;
                *p >>= (bits = nb);
            }
        }
        code &= g_gif_masks[size];
        cur = code;
        if (code == clear + 1)
            break;
        if (code > next) {
            err = 4;
            goto done;
        }
        if (code == clear) {
            next = first;
            max = 1 << (size = init_size);
            old = 0xffff;
            fin = 0xffff;
            continue;
        }
        sp = g_gif_stack;
        if (code == next) {
            if (old == 0xffff) {
                err = 5;
                goto done;
            }
            g_gif_stack[0] = fin;
            code = old;
            sp = stack1;
        }
        while (code >= clear) {
            *sp++ = g_gif_suffix[code];
            code = g_gif_prefix[code];
        }
        fin = code;
        for (;;) {
            g_img_line[x++] = code;
            column = x;
            if (column >= img->width) {
                if (y < img->height)
                    memcpy(dest + y * img->width, g_img_line, img->width);
                x = 0;
                if (img->flags & 0x40) {
                    k = g_gif_step[pass];               /* the original reuses a variable here, or has one more */
                    y = y + k;
                    if (y >= img->height) {
                        pass++;
                        y = g_gif_start[pass];
                    }
                } else
                    y++;
            }
            if (sp <= g_gif_stack)
                break;
            code = *--sp;
        }
        if (next < 0x1000 && old != 0xffff) {
            g_gif_prefix[next] = old;
            g_gif_suffix[next] = fin;
            next++;
            if (next >= max && size < 12) {
                top = 1 << (size = size + 1);
                max = top;
            }
        }
        old = cur;
    }
    err = 0;
done:
    return err;
}

/** @brief Skip GIF data sub-blocks up to the empty one (or the end of the file). */
#define GIF_SKIP_BLOCKS() \
    do { \
        n = sttng3d_getc(); \
        if (n != (unsigned short)0xffff) \
            for (i = 0; i < n; i++) \
                sttng3d_getc(); \
    } while (n > 0 && n != (unsigned short)0xffff)

/** @brief Skip a GIF extension (after its '!'): plain text, graphic control, comment, application or unknown.
 *  @note DOS VA 0xbf2f0 [asm]. */
void gif_skip_ext(void)
{
    unsigned char text[13];
    unsigned char app[12];
    unsigned char gce[6];
    unsigned short n;
    unsigned short i;

    switch ((unsigned short)sttng3d_getc()) {
    case GIF_PLAIN_TEXT:
        if (sttng3d_read(text, 13) != 13)
            return;
        GIF_SKIP_BLOCKS();
        return;
    case GIF_GRAPHIC_CONTROL:
        sttng3d_read(gce, 6);
        return;
    case GIF_COMMENT:
        GIF_SKIP_BLOCKS();
        return;
    case GIF_APPLICATION:
        if (sttng3d_read(app, 12) != 12)
            return;
        GIF_SKIP_BLOCKS();
        return;
    default:
        n = sttng3d_getc();
        for (i = 0; i < n; i++)
            sttng3d_getc();
        return;
    }
}

/** @brief Read an IFF LBM: its BMHD, CMAP and BODY.  Returns 0, or 2 on any failure.
 *  @note DOS VA 0xbf428 [asm]. */
short image_read_lbm(Image *img)
{
    g_lbm_bmhd = lbm_read_bmhd();
    if (g_lbm_bmhd == 0)
        return 2;
    img->width = g_lbm_bmhd->width;
    img->height = g_lbm_bmhd->height;
    img->bpp = g_lbm_bmhd->planes;
    img->transparent = g_lbm_bmhd->transparent;
    g_lbm_cmap = lbm_read_cmap();
    if (g_lbm_cmap == 0) {
        sttng3d_free(g_lbm_bmhd);
        return 2;
    }
    img->palette = g_lbm_cmap;
    g_lbm_body = lbm_read_body();
    if (g_lbm_body == 0) {
        sttng3d_free(g_lbm_bmhd);
        return 2;
    }
    img->pixels = g_lbm_body;
    sttng3d_free(g_lbm_bmhd);
    return 0;
}

/** @brief Read the FORM header (setting g_lbm_pbm) and the BMHD chunk that must follow it.  0 when it is not there.
 *  @note DOS VA 0xbf4c4 [asm]. */
LbmHeader *lbm_read_bmhd(void)
{
    char hdr[12];
    long len;
    LbmHeader *h;

    sttng3d_seek(0, 0);
    sttng3d_read(hdr, 12);
    g_lbm_pbm = memcmp(hdr + 8, "PBM ", 4) == 0;
    sttng3d_read(hdr, 4);
    if (memcmp(hdr, "BMHD", 4) != 0)
        return 0;
    sttng3d_read(&len, 4);
    len = swap32(len);
    h = sttng3d_alloc(len);
    if (h != 0) {
        sttng3d_read(h, len);
        h->width = swap16(h->width);
        h->height = swap16(h->height);
    }
    return h;
}

/** @brief Find the CMAP chunk and read it.
 *  @note DOS VA 0xbf5e4 [asm]. */
void *lbm_read_cmap(void)
{
    long len;
    char tag[4];
    int found;
    void *p;

    found = 0;
    sttng3d_seek(12, 0);
    do {
        sttng3d_read(tag, 4);
        sttng3d_read(&len, 4);
        len = swap32(len);
        if (memcmp(tag, "CMAP", 4) != 0) {
            if (len & 1)
                len++;
            sttng3d_seek(len, 1);
        } else {
            found = 1;
        }
    } while (!found);
    p = sttng3d_alloc(len);
    if (p != 0)
        sttng3d_read(p, len);
    return p;
}

/** @brief Find the BODY chunk and decode it to 8-bit rows (chunky PBM copied, planar ILBM converted).
 *  @note DOS VA 0xbf6c0 [asm]. */
void *lbm_read_body(void)
{
    long len;
    char tag[4];
    void *pixels;
    short line;
    short y;
    int found;
    int row;
    int r;
    unsigned char *dst;

    found = 0;
    sttng3d_seek(12, 0);
    do {
        sttng3d_read(tag, 4);
        sttng3d_read(&len, 4);
        len = swap32(len);
        if (memcmp(tag, "BODY", 4) != 0) {
            if (len & 1)
                len++;
            sttng3d_seek(len, 1);
        } else {
            found = 1;
        }
    } while (!found);
    if (g_lbm_bmhd->masking == (char)1)
        line = (g_lbm_bmhd->width + 7) / 8 * (g_lbm_bmhd->planes + 1);
    else
        line = (g_lbm_bmhd->width + 7) / 8 * g_lbm_bmhd->planes;
    r = (g_lbm_bmhd->width + 7) / 8;
    if (g_lbm_bmhd->planes <= (signed char)4)
        r *= g_lbm_bmhd->planes;
    else if (g_lbm_bmhd->planes <= (signed char)8)
        r <<= 3;
    row = r;
    pixels = sttng3d_alloc(row * g_lbm_bmhd->height);
    dst = pixels;
    for (y = 0; y < g_lbm_bmhd->height; y++) {
        lbm_unpack(g_img_line, line);
        if (g_lbm_pbm)
            memcpy(dst, g_img_line, row);
        else
            lbm_planar(g_img_line, dst);
        dst += row;
    }
    return pixels;
}

/** @brief Read one row of n bytes, ByteRun1-decoded when the BMHD says so.  Returns the bytes written (0 when
 *         uncompressed).
 *  @note DOS VA 0xbf888 [asm]. */
short lbm_unpack(char *dst, short n)
{
    short i;
    unsigned short c;
    unsigned short k;           /* the length byte as read */

    i = 0;
    if (g_lbm_bmhd->compression == 0) {
        sttng3d_read(dst, n);
        return 0;
    }
    do {
        c = (unsigned char)sttng3d_getc();
        if ((unsigned short)(c & 0x80)) {
            if (c != (unsigned short)0x80) {
                k = (~c & 0xff) + 2;
                c = sttng3d_getc();
                while (--k != (unsigned short)-1)
                    dst[i++] = c;
            }
        } else {
            k = (c & 0xff) + 1;
            while (--k != (unsigned short)-1)
                dst[i++] = sttng3d_getc();
        }
    } while (i < n);
    return i;
}

/** @brief Turn one planar ILBM row (planes one after another) into 8-bit pixels.
 *  @note DOS VA 0xbf920 [asm]. */
void lbm_planar(signed char *src, unsigned char *dst)
{
    signed char *s;
    short x;
    short bytes;
    short p;

    bytes = g_lbm_bmhd->width >> 3;
    if ((char)(g_lbm_bmhd->width & 7))
        bytes++;
    for (x = 0; x < g_lbm_bmhd->width; x++) {
        s = src;
        dst[x] = 0;
        for (p = 0; p < g_lbm_bmhd->planes; p++) {
            if (s[x >> 3] & g_lbm_bitmask[x & 7])
                dst[x] |= g_lbm_planebit[p];
            s += bytes;
        }
    }
}

/** @brief Big-endian long to the machine's order.  @note DOS VA 0xbf9c4 [asm]; inlined into its callers. */
long swap32(long x)
{
#if defined(TREK_BIG_ENDIAN)
    return x;
#else
    return ((x & 0xff000000) >> 24) + ((x & 0xff0000) >> 8) + ((x & 0xff00) << 8) + ((x & 0xff) << 24);
#endif
}

/** @brief Big-endian short to the machine's order.  @note DOS VA 0xbf9fc [asm]; inlined into its callers. */
short swap16(short x)
{
#if defined(TREK_BIG_ENDIAN)
    return x;
#else
    return ((x & 0xff00) >> 8) | ((x & 0xff) << 8);
#endif
}

/** @brief Read a version-5 PCX with its 256-colour palette at the end.  Returns 0, 2 not one or a read error, or 6
 *         out of memory.
 *  @note DOS VA 0xbfa1c [asm]. */
short image_read_pcx(Image *img)
{
    short y;
    unsigned char *dst;

    if (sttng3d_read(&g_pcx_header, 0x80) == 0x80 && g_pcx_header.manufacturer == (char)10 && g_pcx_header.version == (char)5) {
        FILE_NUMBERS(&g_pcx_header, sizeof(g_pcx_header), "b4 h6 b50 h2 b*");
        img->bpp = 8;
        if (sttng3d_seek(-0x301, 2) == 0) {
            img->palette = sttng3d_alloc(0x300);
            if (img->palette == 0)
                return 6;
            if (sttng3d_getc() == 12 && sttng3d_read(img->palette, 0x300) != 0) {
                sttng3d_seek(0x80, 0);
                g_pcx_row_bytes = g_pcx_header.bytes_per_line;
                img->width = g_pcx_header.xmax - g_pcx_header.xmin + 1;
                img->height = g_pcx_header.ymax - g_pcx_header.ymin + 1;
                img->pixels = sttng3d_alloc(img->width * img->height);
                if (img->pixels == 0) {
                    sttng3d_free(img->palette);
                    return 6;
                }
                dst = img->pixels;
                for (y = 0; y < img->height; y++) {
                    pcx_read_row(dst);
                    dst += img->width;
                }
                return 0;
            }
            sttng3d_free(img->palette);
        }
    }
    return 2;
}

/** @brief Read one RLE PCX row of g_pcx_row_bytes bytes.
 *  @note DOS VA 0xbfb70 [asm]. */
void pcx_read_row(unsigned char *dst)
{
    short i;
    unsigned short c;
    short n;

    i = 0;
    do {
        c = sttng3d_getc() & 0xff;
        if ((unsigned short)(c & 0xc0) == (unsigned short)0xc0) {
            n = c & 0x3f;
            c = sttng3d_getc();
            while (n--)
                dst[i++] = c;
        } else {
            dst[i++] = c;
        }
    } while (i < g_pcx_row_bytes);
}

/* ---- the globals that this module owns ---- */
signed char g_lbm_bitmask[8] = {-128, 64, 32, 16, 8, 4, 2, 1};
unsigned char g_lbm_planebit[8] = {1, 2, 4, 8, 16, 32, 64, 128};
LbmHeader *g_lbm_bmhd;
void *g_lbm_body;
void *g_lbm_cmap;
unsigned short g_gif_masks[13] = {0, 1, 3, 7, 15, 31, 63, 127, 255, 511, 1023, 2047, 4095};
unsigned short g_gif_step[5] = {8, 8, 4, 2};
unsigned short g_gif_start[5] = {0, 4, 2, 1};
PcxHeader g_pcx_header;
unsigned char g_img_line[4096];
short g_lbm_pbm;
short g_pcx_row_bytes;
unsigned short g_gif_prefix[4096];
unsigned char g_gif_suffix[4096];
unsigned char g_gif_stack[4097];
