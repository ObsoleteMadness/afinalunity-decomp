/** @file palette.c
 *  @brief 3D renderer (lib3d): the palette and its colour tables.  The renderer works in 5:5:5 RGB: g_red_to_rgb15/g_green_to_rgb15/g_blue_to_rgb15
 *         turn an 8-bit channel into its part of a 15-bit colour, and in the 8-bit mode g_inverse turns a 15-bit colour
 *         back into the nearest palette index.  From the palette it builds the 50% blend table, the shade table (64
 *         levels), the fog table (17 steps to the fog colour) and the light table (33 levels, 0 to 2.0, clamped to the
 *         light colour).  The VGA DAC is written and read through inline port code (DOS only).
 *  @compile optimised
 *
 *  DOS VA 0xbfca0-0xc0a56, one object module: it follows the C library's strstr (0xbfbd0) and the C library follows it
 *  (0xc0a56 on, unaligned).  Watcom 10.0a `-5s -oneatx -s`, C. */

#include "lib3d.h"

extern int g_colour_mode;                   /**< DOS 0x2114bc: 0 8-bit VGA, 1 15-bit, 2 16-bit, 3 8-bit without the DAC */
extern unsigned char g_pal_r[256];          /**< DOS 0x24e284: the palette in use, red */
extern unsigned char g_pal_g[256];          /**< DOS 0x23c484 */
extern unsigned char g_pal_b[256];          /**< DOS 0x23d884 */
extern unsigned char g_base_r[256];         /**< DOS 0x24df84: the palette as palette_set was given it */
extern unsigned char g_base_g[256];         /**< DOS 0x24e084 */
extern unsigned char g_base_b[256];         /**< DOS 0x24e184 */
extern unsigned short g_red_to_rgb15[256];           /**< DOS 0x23c584: red channel -> its part of a 5:5:5 colour */
extern unsigned short g_green_to_rgb15[256];           /**< DOS 0x245d84 */
extern unsigned short g_blue_to_rgb15[256];           /**< DOS 0x245b84 */
extern unsigned char g_inverse[32768];      /**< DOS 0x23db84: 5:5:5 colour -> nearest palette index (8-bit mode) */
extern unsigned short g_pal_hicolour[256];  /**< DOS 0x23d984: palette index -> hi-colour pixel (or nearest index) */
extern unsigned short g_shade_tables[64][256];   /**< DOS 0x245f84: colour at level/64, as a 5:5:5 colour */
extern unsigned char g_fade_tables[17][256];  /**< DOS 0x23c784: colour i, step/16 of the way to the fog colour */
extern unsigned char g_light_tables[33][256];/**< DOS 0x24e384: colour i at level/16, clamped to the light colour */
extern unsigned char g_blend[65536];        /**< DOS 0x250484: 50% blend of colours (a << 8) | b */
extern unsigned char g_fade_r[256];         /**< DOS 0x23c184: pal_fade's working palette */
extern unsigned char g_fade_g[256];         /**< DOS 0x23c284 */
extern unsigned char g_fade_b[256];         /**< DOS 0x23c384 */
extern int g_fog_r;                         /**< DOS 0x26048c: fog colour */
extern int g_fog_g;                         /**< DOS 0x260494 */
extern int g_fog_b;                         /**< DOS 0x260484 */
extern int g_fog15;                         /**< DOS 0x260490: the fog colour as 5:5:5 */
extern long g_fog_index4;                   /**< DOS 0x260488: the fog colour's palette index, four times */

#if defined(__WATCOMC__) && defined(__386__)
/** @brief Wait for vertical retrace, then write 256 DAC entries from three planes (8-bit values, top six bits). */
void dac_put(unsigned char *r, unsigned char *g, unsigned char *b);
#pragma aux dac_put = \
    "mov dx,3dah" \
    0xec 0x24 0x08 0x75 0xfb \
    0xec 0x24 0x08 0x74 0xfb \
    "mov ecx,100h" \
    "mov ax,100h" \
    "mov dx,3c8h" \
    "sub ax,cx" \
    "out dx,al" \
    "mov dx,3c9h" \
    "mov al,[ebx]" \
    "inc ebx" \
    "shr al,2" \
    "out dx,al" \
    "mov al,[edi]" \
    "inc edi" \
    "shr al,2" \
    "out dx,al" \
    "lodsb" \
    "shr al,2" \
    "out dx,al" \
    0xe2 0xdb \
    parm [ebx] [edi] [esi] modify exact [eax ebx ecx edx esi edi];

/** @brief Wait for vertical retrace, then read the 256 DAC entries into three planes (as 8-bit values). */
void dac_get(unsigned char *r, unsigned char *g, unsigned char *b);
#pragma aux dac_get = \
    "mov dx,3dah" \
    0xec 0x24 0x08 0x75 0xfb \
    0xec 0x24 0x08 0x74 0xfb \
    "mov ecx,100h" \
    "mov ax,100h" \
    "mov dx,3c7h" \
    "sub ax,cx" \
    "out dx,al" \
    "mov dx,3c9h" \
    "in al,dx" \
    "shl al,2" \
    "mov [ebx],al" \
    "inc ebx" \
    "in al,dx" \
    "shl al,2" \
    "mov [esi],al" \
    "inc esi" \
    "in al,dx" \
    "shl al,2" \
    "stosb" \
    0xe2 0xdb \
    parm [ebx] [esi] [edi] modify exact [eax ebx ecx edx esi edi];

/** @brief Wait for vertical retrace, then write the DAC from g_pal_r/g_pal_g/g_pal_b. */
void dac_load(void);
#pragma aux dac_load = \
    "mov dx,3dah" \
    0xec 0x24 0x08 0x75 0xfb \
    0xec 0x24 0x08 0x74 0xfb \
    "mov ecx,100h" \
    "sub ebx,ebx" \
    "mov dx,3c8h" \
    "mov al,bl" \
    "out dx,al" \
    "inc dx" \
    "mov al,g_pal_r[ebx]" \
    "shr al,2" \
    "out dx,al" \
    "mov al,g_pal_g[ebx]" \
    "shr al,2" \
    "out dx,al" \
    "mov al,g_pal_b[ebx]" \
    "shr al,2" \
    "out dx,al" \
    "inc ebx" \
    0xe2 0xd6 \
    modify exact [eax ebx ecx edx];

/** @brief Fill n dwords at p with v (rep stosd). */
void fill_dwords(void *p, long v, int n);
#pragma aux fill_dwords = \
    "rep stosd" \
    parm [edi] [eax] [ecx] modify exact [ecx edi];
/** @brief inverse_build's run of 32 blues, in eight hand-written unrolled parts of 4 (a #pragma aux body is at most
 *         127 bytes): for each slot k, when distance d
 *         is less than s[k] claim it (q[k] = i, s[k] = d); the distance to the next blue grows by db + 2k.  Each part
 *         returns d for the next. */
int inv_run0(short *s, int d, int db, int i, unsigned char *q);   /**< blues 0-3 */
#pragma aux inv_run0 = \
    "cmp ax, [esi]" \
    0x7d 0x05 \
    "mov [ebx], cl" \
    "mov [esi], ax" \
    "add ax, dx" \
    "cmp ax, [esi + 2]" \
    0x7d 0x07 \
    "mov [ebx + 1], cl" \
    "mov [esi + 2], ax" \
    "add ax, 2" \
    "add ax, dx" \
    "cmp ax, [esi + 4]" \
    0x7d 0x07 \
    "mov [ebx + 2], cl" \
    "mov [esi + 4], ax" \
    "add ax, 4" \
    "add ax, dx" \
    "cmp ax, [esi + 6]" \
    0x7d 0x07 \
    "mov [ebx + 3], cl" \
    "mov [esi + 6], ax" \
    "add ax, 6" \
    "add ax, dx" \
    parm [esi] [eax] [edx] [ecx] [ebx] value [eax] modify exact [eax];
int inv_run1(short *s, int d, int db, int i, unsigned char *q);   /**< blues 4-7 */
#pragma aux inv_run1 = \
    "cmp ax, [esi + 8]" \
    0x7d 0x07 \
    "mov [ebx + 4], cl" \
    "mov [esi + 8], ax" \
    "add ax, 8" \
    "add ax, dx" \
    "cmp ax, [esi + 0ah]" \
    0x7d 0x07 \
    "mov [ebx + 5], cl" \
    "mov [esi + 0ah], ax" \
    "add ax, 0ah" \
    "add ax, dx" \
    "cmp ax, [esi + 0ch]" \
    0x7d 0x07 \
    "mov [ebx + 6], cl" \
    "mov [esi + 0ch], ax" \
    "add ax, 0ch" \
    "add ax, dx" \
    "cmp ax, [esi + 0eh]" \
    0x7d 0x07 \
    "mov [ebx + 7], cl" \
    "mov [esi + 0eh], ax" \
    "add ax, 0eh" \
    "add ax, dx" \
    parm [esi] [eax] [edx] [ecx] [ebx] value [eax] modify exact [eax];
int inv_run2(short *s, int d, int db, int i, unsigned char *q);   /**< blues 8-11 */
#pragma aux inv_run2 = \
    "cmp ax, [esi + 10h]" \
    0x7d 0x07 \
    "mov [ebx + 8], cl" \
    "mov [esi + 10h], ax" \
    "add ax, 10h" \
    "add ax, dx" \
    "cmp ax, [esi + 12h]" \
    0x7d 0x07 \
    "mov [ebx + 9], cl" \
    "mov [esi + 12h], ax" \
    "add ax, 12h" \
    "add ax, dx" \
    "cmp ax, [esi + 14h]" \
    0x7d 0x07 \
    "mov [ebx + 0ah], cl" \
    "mov [esi + 14h], ax" \
    "add ax, 14h" \
    "add ax, dx" \
    "cmp ax, [esi + 16h]" \
    0x7d 0x07 \
    "mov [ebx + 0bh], cl" \
    "mov [esi + 16h], ax" \
    "add ax, 16h" \
    "add ax, dx" \
    parm [esi] [eax] [edx] [ecx] [ebx] value [eax] modify exact [eax];
int inv_run3(short *s, int d, int db, int i, unsigned char *q);   /**< blues 12-15 */
#pragma aux inv_run3 = \
    "cmp ax, [esi + 18h]" \
    0x7d 0x07 \
    "mov [ebx + 0ch], cl" \
    "mov [esi + 18h], ax" \
    "add ax, 18h" \
    "add ax, dx" \
    "cmp ax, [esi + 1ah]" \
    0x7d 0x07 \
    "mov [ebx + 0dh], cl" \
    "mov [esi + 1ah], ax" \
    "add ax, 1ah" \
    "add ax, dx" \
    "cmp ax, [esi + 1ch]" \
    0x7d 0x07 \
    "mov [ebx + 0eh], cl" \
    "mov [esi + 1ch], ax" \
    "add ax, 1ch" \
    "add ax, dx" \
    "cmp ax, [esi + 1eh]" \
    0x7d 0x07 \
    "mov [ebx + 0fh], cl" \
    "mov [esi + 1eh], ax" \
    "add ax, 1eh" \
    "add ax, dx" \
    parm [esi] [eax] [edx] [ecx] [ebx] value [eax] modify exact [eax];
int inv_run4(short *s, int d, int db, int i, unsigned char *q);   /**< blues 16-19 */
#pragma aux inv_run4 = \
    "cmp ax, [esi + 20h]" \
    0x7d 0x07 \
    "mov [ebx + 10h], cl" \
    "mov [esi + 20h], ax" \
    "add ax, 20h" \
    "add ax, dx" \
    "cmp ax, [esi + 22h]" \
    0x7d 0x07 \
    "mov [ebx + 11h], cl" \
    "mov [esi + 22h], ax" \
    "add ax, 22h" \
    "add ax, dx" \
    "cmp ax, [esi + 24h]" \
    0x7d 0x07 \
    "mov [ebx + 12h], cl" \
    "mov [esi + 24h], ax" \
    "add ax, 24h" \
    "add ax, dx" \
    "cmp ax, [esi + 26h]" \
    0x7d 0x07 \
    "mov [ebx + 13h], cl" \
    "mov [esi + 26h], ax" \
    "add ax, 26h" \
    "add ax, dx" \
    parm [esi] [eax] [edx] [ecx] [ebx] value [eax] modify exact [eax];
int inv_run5(short *s, int d, int db, int i, unsigned char *q);   /**< blues 20-23 */
#pragma aux inv_run5 = \
    "cmp ax, [esi + 28h]" \
    0x7d 0x07 \
    "mov [ebx + 14h], cl" \
    "mov [esi + 28h], ax" \
    "add ax, 28h" \
    "add ax, dx" \
    "cmp ax, [esi + 2ah]" \
    0x7d 0x07 \
    "mov [ebx + 15h], cl" \
    "mov [esi + 2ah], ax" \
    "add ax, 2ah" \
    "add ax, dx" \
    "cmp ax, [esi + 2ch]" \
    0x7d 0x07 \
    "mov [ebx + 16h], cl" \
    "mov [esi + 2ch], ax" \
    "add ax, 2ch" \
    "add ax, dx" \
    "cmp ax, [esi + 2eh]" \
    0x7d 0x07 \
    "mov [ebx + 17h], cl" \
    "mov [esi + 2eh], ax" \
    "add ax, 2eh" \
    "add ax, dx" \
    parm [esi] [eax] [edx] [ecx] [ebx] value [eax] modify exact [eax];
int inv_run6(short *s, int d, int db, int i, unsigned char *q);   /**< blues 24-27 */
#pragma aux inv_run6 = \
    "cmp ax, [esi + 30h]" \
    0x7d 0x07 \
    "mov [ebx + 18h], cl" \
    "mov [esi + 30h], ax" \
    "add ax, 30h" \
    "add ax, dx" \
    "cmp ax, [esi + 32h]" \
    0x7d 0x07 \
    "mov [ebx + 19h], cl" \
    "mov [esi + 32h], ax" \
    "add ax, 32h" \
    "add ax, dx" \
    "cmp ax, [esi + 34h]" \
    0x7d 0x07 \
    "mov [ebx + 1ah], cl" \
    "mov [esi + 34h], ax" \
    "add ax, 34h" \
    "add ax, dx" \
    "cmp ax, [esi + 36h]" \
    0x7d 0x07 \
    "mov [ebx + 1bh], cl" \
    "mov [esi + 36h], ax" \
    "add ax, 36h" \
    "add ax, dx" \
    parm [esi] [eax] [edx] [ecx] [ebx] value [eax] modify exact [eax];
int inv_run7(short *s, int d, int db, int i, unsigned char *q);   /**< blues 28-31 */
#pragma aux inv_run7 = \
    "cmp ax, [esi + 38h]" \
    0x7d 0x07 \
    "mov [ebx + 1ch], cl" \
    "mov [esi + 38h], ax" \
    "add ax, 38h" \
    "add ax, dx" \
    "cmp ax, [esi + 3ah]" \
    0x7d 0x07 \
    "mov [ebx + 1dh], cl" \
    "mov [esi + 3ah], ax" \
    "add ax, 3ah" \
    "add ax, dx" \
    "cmp ax, [esi + 3ch]" \
    0x7d 0x07 \
    "mov [ebx + 1eh], cl" \
    "mov [esi + 3ch], ax" \
    "add ax, 3ch" \
    "add ax, dx" \
    "cmp ax, [esi + 3eh]" \
    0x7d 0x07 \
    "mov [ebx + 1fh], cl" \
    "mov [esi + 3eh], ax" \
    parm [esi] [eax] [edx] [ecx] [ebx] value [eax] modify exact [eax];
#else
void dac_put(unsigned char *r, unsigned char *g, unsigned char *b);  /**< platform layer */
void dac_get(unsigned char *r, unsigned char *g, unsigned char *b);  /**< platform layer */
void dac_load(void);                                                 /**< platform layer */
static short inv_part(short *s, short d, short db, int i, unsigned char *q, int k0)
{
    int k;

    for (k = k0; k < k0 + 4; k++) {
        if (d < s[k]) {
            q[k] = i;
            s[k] = d;
        }
        d += db + k * 2;
    }
    return d;
}
#define inv_run0(s, d, db, i, q) inv_part(s, d, db, i, q, 0)
#define inv_run1(s, d, db, i, q) inv_part(s, d, db, i, q, 4)
#define inv_run2(s, d, db, i, q) inv_part(s, d, db, i, q, 8)
#define inv_run3(s, d, db, i, q) inv_part(s, d, db, i, q, 12)
#define inv_run4(s, d, db, i, q) inv_part(s, d, db, i, q, 16)
#define inv_run5(s, d, db, i, q) inv_part(s, d, db, i, q, 20)
#define inv_run6(s, d, db, i, q) inv_part(s, d, db, i, q, 24)
#define inv_run7(s, d, db, i, q) inv_part(s, d, db, i, q, 28)
static void fill_dwords(void *p, long v, int n)
{
    long *d = p;
    while (n-- > 0)
        *d++ = v;
}
#endif

/** @brief Build g_blend: each pair of palette colours mixed half and half, as the nearest palette index.
 *  @note DOS VA 0xbfca0 [asm]; palette_set calls it in the 8-bit mode. */
void blend_build(void)
{
    unsigned g;
    unsigned i;
    unsigned ri;
    unsigned j;
    unsigned char *d;
    unsigned gi;
    unsigned bi;
    unsigned r;
    unsigned b;

    d = g_blend;
    for (i = 0; i < 256; i++) {
        ri = g_pal_r[i];
        gi = g_pal_g[i];
        bi = g_pal_b[i];
        for (j = 0; j < 256; j++) {
            r = (g_pal_r[j] + ri) >> 1;
            g = (g_pal_g[j] + gi) >> 1;
            b = (g_pal_b[j] + bi) >> 1;
            *d++ = g_inverse[g_red_to_rgb15[r] + g_green_to_rgb15[g] + g_blue_to_rgb15[b]];
        }
    }
}

/** @brief Write a planar palette (256 red, then green, then blue bytes) to the DAC, in the 8-bit mode only.
 *  @note DOS VA 0xbfd5c [asm]; no direct caller found. */
void pal_write(unsigned char *pal)
{
    if (g_colour_mode == 0)
        dac_put(pal, pal + 0x100, pal + 0x200);
}

/** @brief Read the DAC into a planar palette, then fade the screen from it to black.
 *  @note DOS VA 0xbfdb4 [asm]; no direct caller found. */
void pal_fade_out(unsigned char *pal)
{
    unsigned char *g;
    unsigned char *b;

    g = pal + 0x100;
    b = pal + 0x200;
    dac_get(pal, g, b);
    pal_fade(pal, g, b);
}

/** @brief Fade the DAC from a planar palette to black in 100 steps, one a frame.
 *  @note DOS VA 0xbfe30 [asm]. */
void pal_fade(unsigned char *r, unsigned char *g, unsigned char *b)
{
    unsigned mr;
    unsigned char *pb;
    unsigned mg;
    unsigned mb;
    unsigned i;
    unsigned v;
    unsigned ar;
    unsigned char *pg;
    unsigned ab;
    unsigned char *pr;
    unsigned ag;
    unsigned char *fr;
    unsigned char *fg;
    unsigned char *fb;
    unsigned k;

    mb = 0;
    mg = 0;
    mr = 0;
    for (i = 0; i < 256; i++) {
        if (r[i] > mr)
            mr = r[i];
        if (g[i] > mg)
            mg = g[i];
        if (b[i] > mb)
            mb = b[i];
    }
    mr = (mr << 8) / 100;
    mg = (mg << 8) / 100;
    ar = 0;
    ab = 0;
    mb = (mb << 8) / 100;
    ag = 0;
    for (k = 0; k < 100; k++) {
        pr = r;
        pg = g;
        fr = g_fade_r;
        pb = b;
        fg = g_fade_g;
        fb = g_fade_b;
        for (i = 0; i < 256; i++) {
            v = ((*pr << 8) - ar) >> 8;
            if (v & 0xffffff00)
                v = 0;
            *fr = v;
            v = ((*pg << 8) - ag) >> 8;
            if (v & 0xffffff00)
                v = 0;
            *fg = v;
            v = ((*pb << 8) - ab) >> 8;
            if (v & 0xffffff00)
                v = 0;
            pr++;
            *fb = v;
            fg++;
            fr++;
            pg++;
            fb++;
            pb++;
        }
        ar += mr;
        ag += mg;
        ab += mb;
        dac_put(g_fade_r, g_fade_g, g_fade_b);
    }
}

/** @brief Build g_shade_tables: each palette colour at 64 levels (level/64), as 5:5:5 colours.
 *  @note DOS VA 0xbfff4 [asm]; palette_set calls it in the 8-bit mode. */
void shade15_build(void)
{
    unsigned i;
    unsigned k;
    unsigned b;
    unsigned short *col;
    unsigned ab;
    unsigned r;
    unsigned ar;
    unsigned ag;
    unsigned short *p;
    unsigned g;

    col = g_shade_tables[0];
    for (i = 0; i < 256; i++) {
        ar = 0;
        ag = 0;
        p = col;
        ab = 0;
        r = g_pal_r[i];
        g = g_pal_g[i];
        b = g_pal_b[i];
        col++;
        for (k = 0; k < 64; k++) {
            *p = g_red_to_rgb15[ar >> 6] + g_green_to_rgb15[ag >> 6] + g_blue_to_rgb15[ab >> 6];
            p += 256;
            ar += r;
            ag += g;
            ab += b;
        }
    }
}

/** @brief Take a new palette (256 RGB triples): load it, rebuild the tables, reset the fog and light colours to white,
 *         and keep a copy in g_base_r/g/b.
 *  @note DOS VA 0xc00c8 [asm]; called by geoload (0x96110). */
void palette_set(signed char *pal)
{
    int i;
    unsigned char *r;
    unsigned char *g;
    unsigned char *b;

    palette_load(pal);
    if (g_colour_mode == 0) {
        inverse_build();
        blend_build();
        shade15_build();
    }
    fog_set(0xff, 0xff, 0xff);
    light_set_colour(0xff, 0xff, 0xff);
    r = g_base_r;
    g = g_base_g;
    b = g_base_b;
    for (i = 0; i < 256; i++) {
        *r++ = *pal++;
        *g++ = *pal++;
        *b++ = *pal++;
    }
}

/** @brief A 5:5:5 colour moved level/0x10000 of the way to the fog colour.
 *  @note DOS VA 0xc0154 [asm]; part_draw and poly_flush use it for depth fog. */
int fog_mix(int level, int c)
{
    int r;
    int g;
    int b;

    if (level != 0) {
        if (level == 0x10000)
            return g_fog15;
        r = (c >> 10) << 3;
        g = ((c >> 5) & 0x1f) << 3;
        b = (c & 0x1f) << 3;
        r += (g_fog_r - r) * level >> 16;
        g += (g_fog_g - g) * level >> 16;
        b += (g_fog_b - b) * level >> 16;
        c = g_red_to_rgb15[r] + g_green_to_rgb15[g] + g_blue_to_rgb15[b];
    }
    return c;
}

/** @brief Set the fog colour; in the 8-bit mode rebuild g_fade_tables.
 *  @note DOS VA 0xc01f4 [asm]. */
void fog_set(int r, int g, int b)
{
    union {
        long l;
        unsigned char c[4];
    } idx;
    int i;
    int k;
    unsigned char *col;
    unsigned char *p;
    int fr;
    int fg;
    int fb;
    int ar;
    int ag;
    int ab;
    int dr;
    int dg;
    int db;

    g_fog15 = g_red_to_rgb15[r] + g_green_to_rgb15[g] + g_blue_to_rgb15[b];
    g_fog_b = b;
    g_fog_r = r;
    g_fog_g = g;
    idx.c[3] = idx.c[2] = idx.c[1] = idx.c[0] = g_inverse[g_fog15];
    g_fog_index4 = idx.l;
    if (g_colour_mode == 0) {
        fb = b << 16;
        fr = r << 16;
        fg = g << 16;
        col = g_fade_tables[0];
        for (i = 0; i < 256; i++) {
            p = col;
            ab = g_pal_b[i] << 16;
            ar = g_pal_r[i] << 16;
            ag = g_pal_g[i] << 16;
            db = (fb - ab) >> 4;
            dr = (fr - ar) >> 4;
            dg = (fg - ag) >> 4;
            col++;
            for (k = 0; k < 17; k++) {
                *p = g_inverse[g_red_to_rgb15[ar >> 16] + g_green_to_rgb15[ag >> 16] + g_blue_to_rgb15[ab >> 16]];
                ab += db;
                ar += dr;
                ag += dg;
                p += 256;
            }
        }
    }
}

/** @brief Build g_light_tables in the 8-bit mode: colour i at level/16 (0 to 2.0), each channel at most the light colour.
 *  @note DOS VA 0xc0384 [asm]; light_set_colour calls it. */
void light_tables_build(void)
{
    int g;
    int k;
    int db;
    unsigned char *col;
    int i;
    int ar;
    unsigned char *p;
    int ab;
    int b;
    int ag;
    int dg;
    int r;
    int dr;

    if (g_colour_mode == 0) {
        col = g_light_tables[32];
        for (i = 0; i < 256; i++) {
            ar = g_pal_r[i] << 17;
            p = col;
            col++;
            ag = g_pal_g[i] << 17;
            ab = g_pal_b[i] << 17;
            dr = ar >> 5;
            dg = ag >> 5;
            db = ab >> 5;
            for (k = 0; k < 33; k++) {
                r = ar >> 16;
                if (g_light_r < r)
                    r = g_light_r;
                g = ag >> 16;
                if (g > g_light_g)
                    g = g_light_g;
                b = ab >> 16;
                if (b > g_light_b)
                    b = g_light_b;
                *p = g_inverse[g_red_to_rgb15[r] + g_green_to_rgb15[g] + g_blue_to_rgb15[b]];
                ar -= dr;
                ag -= dg;
                p -= 256;
                ab -= db;
            }
        }
    }
}

/** @brief Load a palette (256 RGB triples) into g_pal_r/g/b and set the channel tables for the colour mode; in the
 *         8-bit VGA mode also write the DAC.  In the 16-bit mode the green table still steps by 5 bits (as the
 *         original).
 *  @note DOS VA 0xc04b8 [asm]; its jump table is at 0xc04a8. */
void palette_load(signed char *pal)
{
    int w;
    int c;
    int i;
    int v;

    switch (g_colour_mode) {
    case COLOUR_8BIT:
    case COLOUR_8BIT_NO_DAC:
        for (i = 0; i < 256; i++) {
            g_pal_r[i] = *pal++;
            g_pal_g[i] = *pal++;
            g_pal_b[i] = *pal++;
            v = i >> 3;
            g_red_to_rgb15[i] = v << 10;
            g_green_to_rgb15[i] = v << 5;
            g_blue_to_rgb15[i] = v;
            g_blue_to_rgb15[i] = v;
            g_green_to_rgb15[i] = v << 5;
        }
        if (g_colour_mode == 0)
            dac_load();
        break;
    case COLOUR_15BIT:
        for (i = 0; i < 256; i++) {
            c = *pal++;
            w = c;
            g_pal_r[i] = c;
            c = *pal++;
            g_pal_g[i] = c;
            w >>= 3;
            w <<= 5;
            w |= c >> 3;
            c = *pal++;
            g_pal_b[i] = c;
            w <<= 5;
            w |= c >> 3;
            c = i >> 3;
            g_pal_hicolour[i] = w;
            g_red_to_rgb15[i] = c << 10;
            g_green_to_rgb15[i] = c << 5;
            g_blue_to_rgb15[i] = c;
        }
        break;
    case COLOUR_16BIT:
        for (i = 0; i < 256; i++) {
            c = *pal++;
            w = c;
            g_pal_r[i] = c;
            c = *pal++;
            w >>= 3;
            g_pal_g[i] = c;
            w <<= 6;
            w |= c >> 2;
            c = *pal++;
            g_pal_b[i] = c;
            w <<= 5;
            w |= c >> 3;
            c = i >> 3;
            g_pal_hicolour[i] = w;
            g_red_to_rgb15[i] = c << 11;
            g_green_to_rgb15[i] = c << 5;
            g_blue_to_rgb15[i] = c;
        }
        break;
    }
}

/** @brief Build g_inverse (and, in the 8-bit mode, g_pal_hicolour as the nearest index of each colour): for every
 *         5:5:5 colour the palette index nearest in squared distance.  The distances are kept in the work buffer
 *         (or the screen buffer when there is none) and walked incrementally.
 *  @note DOS VA 0xc065c [asm]; palette_set calls it in the 8-bit mode. */
void inverse_build(void)
{
    int dr;
    short *dist;
    int d0;
    int rn;
    int b;
    int db;
    int gn;
    short *p;
    int r;
    int dgl;
    int rowd;
    int i;
    short idx;
    int d;
    int dg;
    int g;

    if (g_lib3d_work != 0)
        dist = g_lib3d_work;
    else
        dist = g_screen_pixels;
    fill_dwords(dist, 0x7fff7fff, 0x4000);
    for (i = 0; i < 256; i++) {
        r = g_pal_r[i] >> 3;
        dr = 1 - r * 2;
        g = g_pal_g[i] >> 3;
        rn = 32;
        b = g_pal_b[i] >> 3;
        g_pal_hicolour[i] = g_inverse[((r << 5) | g) << 5 | b];
        dg = 1 - g * 2;
        db = 1 - b * 2;
        p = dist;
        d0 = r * r + g * g + b * b;
        idx = 0;
        while (--rn != -1) {
            rowd = d0;
            d0 += dr;
            dgl = dg;
            dr += 2;
            gn = 32;
            while (--gn != -1) {
                d = inv_run0(p, rowd, db, i, &g_inverse[idx]);
                d = inv_run1(p, d, db, i, &g_inverse[idx]);
                d = inv_run2(p, d, db, i, &g_inverse[idx]);
                d = inv_run3(p, d, db, i, &g_inverse[idx]);
                d = inv_run4(p, d, db, i, &g_inverse[idx]);
                d = inv_run5(p, d, db, i, &g_inverse[idx]);
                d = inv_run6(p, d, db, i, &g_inverse[idx]);
                inv_run7(p, d, db, i, &g_inverse[idx]);
                idx += 32;
                rowd += dgl;
                p += 32;
                dgl += 2;
            }
        }
    }
}

/* ---- the globals that this module owns ---- */
unsigned char g_fade_r[256];
unsigned char g_fade_g[256];
unsigned char g_fade_b[256];
unsigned char g_pal_g[256];
unsigned short g_red_to_rgb15[256];
unsigned char g_fade_tables[17][256];
unsigned char g_pal_b[256];
unsigned short g_pal_hicolour[256];
unsigned char g_inverse[32768];
unsigned short g_blue_to_rgb15[256];
unsigned short g_green_to_rgb15[256];
unsigned short g_shade_tables[64][256];
unsigned char g_base_r[256];
unsigned char g_base_g[256];
unsigned char g_base_b[256];
unsigned char g_pal_r[256];
unsigned char g_light_tables[33][256];
unsigned char g_blend[65536];
int g_fog_b;
long g_fog_index4;
int g_fog_r;
int g_fog15;
int g_fog_g;
