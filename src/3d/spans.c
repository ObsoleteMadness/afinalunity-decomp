/** @file spans.c
 *  @brief 3D renderer (lib3d): the innermost loops, which fill a triangle row by row.
 *  @compile optimised
 *
 *  DOS VA 0xcb580-0xdd9b5, tables 0x1888ac-0x188eab.  200 functions from one macro: 25 kinds of shading, with or without the per-pixel depth buffer,
 *  opaque or blended with the picture, at the two pixel sizes.  fill_rows_z and fill_rows (trek/3d/raster.c) pick one by the fill kind and by whether
 *  the light and the fade change along a row.
 *  The original's functions differ from these in small ways that do not change the picture: some leave out a fade of level 0, and the plain textured
 *  ones of the small pixel size have a loop of their own for each kind of texel step.  tools/src/emu_compare.py checks that both draw the same. */

#include "lib3d.h"
#include "fill_steps.h"

extern unsigned char g_inverse[32768];      /**< DOS 0x23db84 (trek/3d/palette.c) */
extern char *g_fill_dst;                    /**< DOS 0x236f54: the current screen row */
extern unsigned *g_fill_zbuf;               /**< DOS 0x236f58: its row of the depth buffer */
extern char *g_fill_lines;                  /**< DOS 0x236f5c: its byte of g_line_flags, 0 until the row is used in this frame */
extern int g_screen_pitch;                  /**< DOS 0x2114c0 */
extern int g_rb_width;                      /**< DOS 0x211eec */
extern int g_rb_pitch;                      /**< DOS 0x211f14 */
extern int g_span_rows;                     /**< DOS 0x2370e4: rows left */

typedef void (*SpanFn)(void);
typedef int (*EdgeFn)(void);
extern EdgeFn g_edge_step;                  /**< DOS 0x2370b0: next row; 0 when the triangle is done */

/** Where a pixel's colour comes from.  CUTOUT: texel 0 is not drawn. */
enum { PLAIN, TEXTURE, CUTOUT };
/** Is there a light (a fade), and does it change along the row? */
enum { NONE, CONSTANT, STEPPED };

/** The colour on the screen and the new one, each weakened by a table, added as 5:5:5 colours.  The screen's colour is a signed char, as in the
 *  original: colours from 0x80 are looked up in the table of the level below. */
#define BLENDED(new_colour) \
    g_inverse[g_fill_cur->screen_shades[*(signed char *)dst] + g_fill_cur->fill_shades[new_colour]]

/** Two of the original's functions (0xd7e38 and 0xdb32c: smooth, a steady light and a changing fade, blended, no depth buffer) fade the pixel before
 *  once more instead of the lit colour, so the fade adds up along the row.  A bug, kept. */
#define FADE_ADDS_UP(source, light, fade, has_z, blend) \
    (source == PLAIN && light == CONSTANT && fade == STEPPED && blend && !has_z)

#define SPAN(name, source, light, fade, has_z, blend, doubled) \
void name(void) \
{ \
    unsigned char *dst; \
    unsigned char *texel; \
    unsigned char *light_row; \
    unsigned char *fade_row; \
    unsigned *zbuf; \
    unsigned z; \
    int dz; \
    int count; \
    int x; \
    int uv_frac[2]; \
    int light_frac; \
    int fade_frac; \
    unsigned colour; \
    unsigned plain; \
    unsigned faded; \
    \
    if (source == PLAIN) \
        plain = g_inverse[(int)g_fill_cur->src]; \
    do { \
        x = g_fill_cur->x0 >> 16; \
        count = (g_fill_cur->x1 >> 16) - x; \
        if (count > 0) { \
            if (has_z) { \
                if (*g_fill_lines == 0) { \
                    *g_fill_lines = 1; \
                    memset(g_fill_zbuf, 0, g_rb_width * sizeof(unsigned)); \
                } \
                zbuf = g_fill_zbuf + x; \
                z = g_fill_cur->z_top; \
                dz = g_fill_cur->dz_dx; \
            } \
            dst = (unsigned char *)g_fill_dst + x; \
            if (doubled) \
                dst += x; \
            if (source != PLAIN) { \
                texel = (unsigned char *)g_fill_cur->tex_top; \
                uv_frac[0] = g_fill_cur->uv_frac[0]; \
                uv_frac[1] = g_fill_cur->uv_frac[1]; \
            } \
            if (light != NONE) \
                light_row = (unsigned char *)g_fill_cur->light_top; \
            if (light == STEPPED) \
                light_frac = g_fill_cur->light_frac0; \
            if (fade != NONE) \
                fade_row = (unsigned char *)g_fill_cur->fade_top; \
            if (fade == STEPPED) \
                fade_frac = g_fill_cur->fade_frac0; \
            if (FADE_ADDS_UP(source, light, fade, has_z, blend)) \
                faded = light_row[plain]; \
            do { \
                if ((source != CUTOUT || *texel != 0) && (!has_z || z > *zbuf)) { \
                    if (has_z) \
                        *zbuf = z; \
                    if (source == PLAIN) \
                        colour = plain; \
                    else \
                        colour = *texel; \
                    if (light != NONE) \
                        colour = light_row[colour]; \
                    if (FADE_ADDS_UP(source, light, fade, has_z, blend)) { \
                        faded = fade_row[faded]; \
                        colour = faded; \
                    } else if (fade != NONE) { \
                        colour = fade_row[colour]; \
                    } \
                    if (blend) \
                        colour = BLENDED(colour); \
                    dst[0] = colour; \
                    if (doubled) { \
                        dst[1] = colour; \
                        dst[g_screen_pitch] = colour; \
                        dst[g_screen_pitch + 1] = colour; \
                    } \
                } \
                if (has_z) { \
                    zbuf++; \
                    z += dz; \
                } \
                dst += doubled ? 2 : 1; \
                if (light == STEPPED) \
                    light_row += edge_carry(&light_frac, &g_fill_cur->light_dx); \
                if (fade == STEPPED) \
                    fade_row += edge_carry(&fade_frac, &g_fill_cur->fade_dx); \
                if (source != PLAIN) \
                    texel += uv_carry(uv_frac, g_fill_cur->u_dx.f.lo, &g_fill_cur->v_dx); \
            } while (--count != 0); \
        } \
        if (g_edge_step() == 0) \
            break; \
        g_fill_dst += g_rb_pitch; \
        if (has_z) { \
            g_fill_zbuf += g_rb_width2; \
            g_fill_lines++; \
        } \
    } while (--g_span_rows != 0); \
}

/** The functions of one table, and the table: four entries for each FillKind, +2 when the light changes along a row, +1 when the fade does. */
#define SPAN_SET(set, z, blend, doubled) \
    SPAN(span_##set##_flat, PLAIN, NONE, NONE, z, blend, doubled) \
    SPAN(span_##set##_texture_light_fade, TEXTURE, CONSTANT, CONSTANT, z, blend, doubled) \
    SPAN(span_##set##_texture_light_fade_step, TEXTURE, CONSTANT, STEPPED, z, blend, doubled) \
    SPAN(span_##set##_texture_light_step_fade, TEXTURE, STEPPED, CONSTANT, z, blend, doubled) \
    SPAN(span_##set##_texture_light_step_fade_step, TEXTURE, STEPPED, STEPPED, z, blend, doubled) \
    SPAN(span_##set##_cutout_light_fade, CUTOUT, CONSTANT, CONSTANT, z, blend, doubled) \
    SPAN(span_##set##_cutout_light_fade_step, CUTOUT, CONSTANT, STEPPED, z, blend, doubled) \
    SPAN(span_##set##_cutout_light_step_fade, CUTOUT, STEPPED, CONSTANT, z, blend, doubled) \
    SPAN(span_##set##_cutout_light_step_fade_step, CUTOUT, STEPPED, STEPPED, z, blend, doubled) \
    SPAN(span_##set##_smooth_light_fade, PLAIN, CONSTANT, CONSTANT, z, blend, doubled) \
    SPAN(span_##set##_smooth_light_fade_step, PLAIN, CONSTANT, STEPPED, z, blend, doubled) \
    SPAN(span_##set##_smooth_light_step_fade, PLAIN, STEPPED, CONSTANT, z, blend, doubled) \
    SPAN(span_##set##_smooth_light_step_fade_step, PLAIN, STEPPED, STEPPED, z, blend, doubled) \
    SPAN(span_##set##_texture_light, TEXTURE, CONSTANT, NONE, z, blend, doubled) \
    SPAN(span_##set##_texture_light_step, TEXTURE, STEPPED, NONE, z, blend, doubled) \
    SPAN(span_##set##_cutout_light, CUTOUT, CONSTANT, NONE, z, blend, doubled) \
    SPAN(span_##set##_cutout_light_step, CUTOUT, STEPPED, NONE, z, blend, doubled) \
    SPAN(span_##set##_smooth_light, PLAIN, CONSTANT, NONE, z, blend, doubled) \
    SPAN(span_##set##_smooth_light_step, PLAIN, STEPPED, NONE, z, blend, doubled) \
    SPAN(span_##set##_texture_fade, TEXTURE, NONE, CONSTANT, z, blend, doubled) \
    SPAN(span_##set##_texture_fade_step, TEXTURE, NONE, STEPPED, z, blend, doubled) \
    SPAN(span_##set##_cutout_fade, CUTOUT, NONE, CONSTANT, z, blend, doubled) \
    SPAN(span_##set##_cutout_fade_step, CUTOUT, NONE, STEPPED, z, blend, doubled) \
    SPAN(span_##set##_texture, TEXTURE, NONE, NONE, z, blend, doubled) \
    SPAN(span_##set##_cutout, CUTOUT, NONE, NONE, z, blend, doubled) \
    SpanFn g_spans_##set[48] = { \
        (SpanFn)span_##set##_flat, (SpanFn)span_##set##_flat, (SpanFn)span_##set##_flat, (SpanFn)span_##set##_flat, \
        (SpanFn)span_##set##_texture_light_fade, (SpanFn)span_##set##_texture_light_fade_step, (SpanFn)span_##set##_texture_light_step_fade, (SpanFn)span_##set##_texture_light_step_fade_step, \
        (SpanFn)span_##set##_cutout_light_fade, (SpanFn)span_##set##_cutout_light_fade_step, (SpanFn)span_##set##_cutout_light_step_fade, (SpanFn)span_##set##_cutout_light_step_fade_step, \
        (SpanFn)span_##set##_smooth_light_fade, (SpanFn)span_##set##_smooth_light_fade_step, (SpanFn)span_##set##_smooth_light_step_fade, (SpanFn)span_##set##_smooth_light_step_fade_step, \
        (SpanFn)span_##set##_flat, (SpanFn)span_##set##_flat, (SpanFn)span_##set##_flat, (SpanFn)span_##set##_flat, \
        (SpanFn)span_##set##_texture_light, (SpanFn)span_##set##_texture_light, (SpanFn)span_##set##_texture_light_step, (SpanFn)span_##set##_texture_light_step, \
        (SpanFn)span_##set##_cutout_light, (SpanFn)span_##set##_cutout_light, (SpanFn)span_##set##_cutout_light_step, (SpanFn)span_##set##_cutout_light_step, \
        (SpanFn)span_##set##_smooth_light, (SpanFn)span_##set##_smooth_light, (SpanFn)span_##set##_smooth_light_step, (SpanFn)span_##set##_smooth_light_step, \
        (SpanFn)span_##set##_texture_fade, (SpanFn)span_##set##_texture_fade_step, (SpanFn)span_##set##_texture_fade, (SpanFn)span_##set##_texture_fade_step, \
        (SpanFn)span_##set##_cutout_fade, (SpanFn)span_##set##_cutout_fade_step, (SpanFn)span_##set##_cutout_fade, (SpanFn)span_##set##_cutout_fade_step, \
        (SpanFn)span_##set##_texture, (SpanFn)span_##set##_texture, (SpanFn)span_##set##_texture, (SpanFn)span_##set##_texture, \
        (SpanFn)span_##set##_cutout, (SpanFn)span_##set##_cutout, (SpanFn)span_##set##_cutout, (SpanFn)span_##set##_cutout \
    };

SPAN_SET(z_blend_x1, 1, 1, 1)       /* DOS 0x1888ac */
SPAN_SET(z_x1, 1, 0, 1)             /* DOS 0x18896c */
SPAN_SET(z_blend_x2, 1, 1, 0)       /* DOS 0x188a2c */
SPAN_SET(z_x2, 1, 0, 0)             /* DOS 0x188aec */
SPAN_SET(blend_x1, 0, 1, 1)         /* DOS 0x188bac */
SPAN_SET(x1, 0, 0, 1)               /* DOS 0x188c6c */
SPAN_SET(blend_x2, 0, 1, 0)         /* DOS 0x188d2c */
SPAN_SET(x2, 0, 0, 0)               /* DOS 0x188dec */
