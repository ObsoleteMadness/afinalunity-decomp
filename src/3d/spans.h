/** @file spans.h
 *  @brief 3D renderer (lib3d): what the eight files of row fillers share.
 *
 *  The innermost loops fill a triangle row by row: 25 kinds of shading, with or without the per-pixel depth buffer, opaque or blended with the
 *  picture, at the two pixel sizes.  fill_rows_z and fill_rows (src/3d/raster.c) pick one of the eight tables, and in it a function by the fill kind
 *  and by whether the light and the fade change along a row.  span_function.h holds the one body they all come from.
 *  tools/src/emu_compare.py draws with them and with the original's and compares the pictures. */
#ifndef SPANS_H
#define SPANS_H
#include "lib3d.h"

extern unsigned char g_inverse[32768];      /**< DOS 0x23db84 (src/3d/palette.c) */
extern unsigned char g_fade_tables[17][256];    /**< DOS 0x23c784 (src/3d/palette.c): by fade level; the first changes nothing */
extern char *g_fill_dst;                    /**< DOS 0x236f54: the current screen row */
extern unsigned *g_fill_zbuf;               /**< DOS 0x236f58: its row of the depth buffer */
extern char *g_fill_lines;                  /**< DOS 0x236f5c: its byte of g_line_flags, 0 until the row is used in this frame */
extern int g_screen_pitch;                  /**< DOS 0x2114c0 */
extern int g_rb_width;                      /**< DOS 0x211eec */
extern int g_rb_pitch;                      /**< DOS 0x211f14 */
extern int g_span_rows;                     /**< DOS 0x2370e4: rows left */
extern int g_span_du;                       /**< DOS 0x2370ac: the texel's step across the texture, fraction */
extern int g_span_dv;                       /**< DOS 0x2370b8: its step down, fraction */
extern int g_span_dv_hi;                    /**< DOS 0x2370d8: the whole texels of both */
extern int g_span_tex_w;                    /**< DOS 0x2370b4: a row of the texture */
extern int g_span_uv_kind;                  /**< DOS 0x2370dc: STEP_WHOLE ... STEP_UV */
extern int g_span_dlight_hi;                /**< DOS 0x2370c4: the light's step, whole */
extern int g_span_dlight_lo;                /**< DOS 0x2370cc: and fraction */
extern int g_span_dfade_hi;                 /**< DOS 0x2370c8: the fade's step, whole */
extern int g_span_dfade_lo;                 /**< DOS 0x2370d0: and fraction */
extern int g_span_u_frac;                   /**< DOS 0x2370c0: the texel's fraction across the texture (src/3d/raster.c) */
extern int g_span_v_frac;                   /**< DOS 0x2370bc: and down it */
extern int g_span_light_frac;               /**< DOS 0x2370e0: the fraction of the light's table row */
extern int g_span_fade_frac;                /**< DOS 0x2370d4: the fraction of the fade's */

typedef void (*SpanFn)(void);
typedef int (*EdgeFn)(void);
extern EdgeFn g_edge_step;                  /**< DOS 0x2370b0: next row; 0 when the triangle is done */

/* These are macros, not enums, because the preprocessor compares them. */
/* SOURCE: where a pixel's colour comes from.  CUTOUT: texel 0 is not drawn. */
#define PLAIN 0
#define TEXTURE 1
#define CUTOUT 2
/* LIGHT, FADE: is there one, and does it change along the row? */
#define NONE 0
#define CONSTANT 1
#define STEPPED 2
/* g_span_uv_kind: which fractions of a texel the step from pixel to pixel has */
#define STEP_WHOLE 0
#define STEP_U 1
#define STEP_V 2
#define STEP_UV 3

#define SPAN_PASTE2(set, kind) span_##set##_##kind
#define SPAN_PASTE(set, kind) SPAN_PASTE2(set, kind)
#define SPAN_NAME(kind) SPAN_PASTE(SET, kind)

/** A table's four entries for one FillKind: +2 when the light changes along a row, +1 when the fade does. */
#define SPAN_LIGHT_FADE(kind) (SpanFn)SPAN_NAME(kind##_light_fade), (SpanFn)SPAN_NAME(kind##_light_fade_step), \
    (SpanFn)SPAN_NAME(kind##_light_step_fade), (SpanFn)SPAN_NAME(kind##_light_step_fade_step)
#define SPAN_LIGHT(kind) (SpanFn)SPAN_NAME(kind##_light), (SpanFn)SPAN_NAME(kind##_light), \
    (SpanFn)SPAN_NAME(kind##_light_step), (SpanFn)SPAN_NAME(kind##_light_step)
#define SPAN_FADE(kind) (SpanFn)SPAN_NAME(kind##_fade), (SpanFn)SPAN_NAME(kind##_fade_step), \
    (SpanFn)SPAN_NAME(kind##_fade), (SpanFn)SPAN_NAME(kind##_fade_step)
#define SPAN_BARE(kind) (SpanFn)SPAN_NAME(kind), (SpanFn)SPAN_NAME(kind), (SpanFn)SPAN_NAME(kind), (SpanFn)SPAN_NAME(kind)
/** The table of a file, by FillKind. */
#define SPAN_TABLE { \
    SPAN_BARE(flat), SPAN_LIGHT_FADE(texture), SPAN_LIGHT_FADE(cutout), SPAN_LIGHT_FADE(smooth), \
    SPAN_BARE(flat), SPAN_LIGHT(texture), SPAN_LIGHT(cutout), SPAN_LIGHT(smooth), \
    SPAN_FADE(texture), SPAN_FADE(cutout), SPAN_BARE(texture), SPAN_BARE(cutout) }

/* The steps from pixel to pixel need the carry of an addition, and the fills the string instructions, so the original has them as inline assembly;
 * src/platform/shared/modern/fixed.c has them in C. */

/** @brief Step a texel whose u and v both have a fraction.  @return how far the texel pointer moves */
int uv_step(void);
#pragma aux uv_step = \
    "mov edx,g_span_du" "mov eax,g_span_dv_hi" "add g_span_u_frac,edx" "mov edx,g_span_dv" "adc eax,0" "add g_span_v_frac,edx" \
    0x73 0x06 "add eax,g_span_tex_w" value [eax] modify exact [eax edx];
/** @brief Step a texel when only u has a fraction. */
int u_step(void);
#pragma aux u_step = "mov eax,g_span_du" "add g_span_u_frac,eax" "mov eax,g_span_dv_hi" "adc eax,0" value [eax] modify exact [eax];
/** @brief Step a texel when only v has a fraction. */
int v_step(void);
#pragma aux v_step = "mov eax,g_span_dv" "add g_span_v_frac,eax" "mov eax,g_span_dv_hi" 0x73 0x06 "add eax,g_span_tex_w" \
    value [eax] modify exact [eax];
/** @brief Step the light's fraction.  @return one table row (0x100) on a carry, else 0 */
int light_carry(int step);
#pragma aux light_carry = "add g_span_light_frac,eax" "mov eax,0" "adc ah,al" parm [eax] value [eax] modify exact [eax];
/** @brief The same for the fade. */
int fade_carry(int step);
#pragma aux fade_carry = "add g_span_fade_frac,eax" "mov eax,0" "adc ah,al" parm [eax] value [eax] modify exact [eax];
/** @brief A colour in all four bytes of an int. */
int four_pixels(unsigned char colour);
#pragma aux four_pixels = "mov ah,al" "mov dx,ax" "shl eax,16" "mov ax,dx" parm [al] value [eax] modify exact [eax edx];
/** @brief Clear a row of the depth buffer. */
void clear_row(unsigned *row, int count);
#pragma aux clear_row = "xor eax,eax" "rep stosd" parm [edi] [ecx] modify exact [eax ecx edi];
/** @brief Fill a row with the colour of four_pixels. */
void fill_row(unsigned char *dst, int count, int pixels);
#pragma aux fill_row = "mov edx,ecx" "shr ecx,2" "rep stosd" "mov ecx,edx" "and ecx,3" "rep stosb" \
    parm [edi] [ecx] [eax] modify exact [ecx edx edi];
/** @brief The same, for the two rows of doubled pixels. */
void fill_doubled(unsigned char *dst, int count, int pixels);
#pragma aux fill_doubled = "mov edx,ecx" "shr ecx,2" "rep stosd" "mov ecx,edx" "and ecx,3" "rep stosb" \
    parm [edi] [ecx] [eax] modify exact [eax ecx edx edi];
/** @brief Fill a row with a colour. */
void fill_colour(unsigned char *dst, int count, unsigned char colour);
#pragma aux fill_colour = "mov ah,al" "mov dx,ax" "shl eax,16" "mov ax,dx" \
    "mov edx,ecx" "shr ecx,2" "rep stosd" "mov ecx,edx" "and ecx,3" "rep stosb" parm [edi] [ecx] [al] modify exact [eax ecx edx edi];
#endif
