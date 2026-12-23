/** @file raster.c
 *  @brief 3D renderer (lib3d): the half-size view's doubling, and the triangle row loop: picking the span routines
 *         for a triangle, stepping its edges a row at a time, and stepping the shading along the left edge.
 *  @compile optimised
 *
 *  DOS VA 0xbdc60-0xbe9f0, one object module: the original zero-fills after the lights module (trek/3d/light.c) to
 *  0xbdc60 and after this one to 0xbe9f0.  Watcom 10.0a `-5s -oneatx -s`, C.  The span routines themselves (the
 *  tables at 0x1888ac-0x188dec, code at 0xcb580-0xdd928) call back through g_edge_step for every row.
 *
 *  How a triangle is filled [asm]: fill_rows_z / fill_rows copy the per-pixel steps the span code needs into
 *  globals, choose g_left_step / g_left_switch for the shading kind and g_edge_step for the side the middle vertex
 *  is on, then call the span routine for (kind, light stepped, fade stepped).  The span routine draws a row and
 *  calls g_edge_step, which moves both edges down a row and steps the left edge's shading (g_left_step); at the
 *  middle vertex the left edge changes, and g_left_switch reloads the shading from the middle vertex. */

#include "lib3d.h"

/** Rasterizer state flag, cleared by raster_reset_flag. [asm] (DOS 0x1888a8) */
extern int g_raster_unused_flag;  /**< DOS 0x1888a8 */

typedef void (*SpanFn)(void);
typedef int (*EdgeFn)(void);

extern int g_render_scale;              /**< DOS 0x16cad0: 0 full size, 1 half size on every other line, 2 half size */
extern int g_screen_pitch;              /**< DOS 0x2114c0: bytes per screen line */
extern unsigned char g_blend[];         /**< DOS 0x250484: 256 x 256 colour blend, index (a << 8) | b */

extern SpanFn g_left_switch_fns[12];    /**< DOS 0x16cb88: g_left_switch by shading kind */
extern SpanFn g_left_step_fns[12];      /**< DOS 0x16cbb8: g_left_step by shading kind */
extern SpanFn g_spans_z_shade_1x[48];   /**< DOS 0x1888ac: per-pixel-buffer spans, depth-shaded, render scale 1 */
extern SpanFn g_spans_z_1x[48];         /**< DOS 0x18896c */
extern SpanFn g_spans_z_shade_2x[48];   /**< DOS 0x188a2c: other render scales */
extern SpanFn g_spans_z_2x[48];         /**< DOS 0x188aec */
extern SpanFn g_spans_shade_1x[48];     /**< DOS 0x188bac: spans without the per-pixel buffer */
extern SpanFn g_spans_1x[48];           /**< DOS 0x188c6c */
extern SpanFn g_spans_shade_2x[48];     /**< DOS 0x188d2c */
extern SpanFn g_spans_2x[48];           /**< DOS 0x188dec */

extern SpanFn g_left_step;              /**< DOS 0x2370a4: step the left edge's shading a row */
extern SpanFn g_left_switch;            /**< DOS 0x2370a8: start the lower left edge at the middle vertex */
extern EdgeFn g_edge_step;              /**< DOS 0x2370b0: next row; 0 when the triangle is done */
extern int g_span_du;                   /**< DOS 0x2370ac: u_dx.f.lo */
extern int g_span_tex_w;                /**< DOS 0x2370b4: v_dx.w */
extern int g_span_dv;                   /**< DOS 0x2370b8: v_dx.f.lo */
extern int g_span_dlight_hi;            /**< DOS 0x2370c4: light_dx.hi */
extern int g_span_dfade_hi;             /**< DOS 0x2370c8: fade_dx.hi */
extern int g_span_dlight_lo;            /**< DOS 0x2370cc: light_dx.lo */
extern int g_span_dfade_lo;             /**< DOS 0x2370d0: fade_dx.lo */
extern int g_span_dv_hi;                /**< DOS 0x2370d8: v_dx.f.hi */
extern int g_span_uv_kind;              /**< DOS 0x2370dc: 1 u steps, 2 v steps */
extern int g_span_rows;                 /**< DOS 0x2370e4 */

int edge_step_r(void);                               /**< DOS 0xbe304 */
int edge_step_l(void);                               /**< DOS 0xbe3a8 */
int edge_step_rz(void);                              /**< DOS 0xbe43c */
int edge_step_lz(void);                              /**< DOS 0xbe504 */

/** @brief Add a 32.32 left-edge step to a table-row pointer's fraction: frac += step.lo, and the result is step.hi
 *         plus one table row (0x100) on the carry [asm: left_step_lfu]. */
int edge_carry(int *frac, Fix64 *step);
#pragma aux edge_carry = \
    "mov edx,[ecx]" \
    "mov eax,0" \
    "add [ebx],edx" \
    "adc ah,al" \
    "add eax,[ecx+4]" \
    parm [ebx] [ecx] value [eax] modify exact [eax edx];

/** @brief The texel step of the left edge: u's fraction with u.lo, v's with v.lo; the result is v.hi (u's and v's
 *         whole steps, folded), plus one texel on u's carry and one texture row (v.w) on v's [asm: left_step_lfu]. */
int uv_carry(int *frac, int ulo, TexStep *v);
#pragma aux uv_carry = \
    "mov eax,[ecx+4]" \
    "add [ebx],edx" \
    "mov edx,[ecx]" \
    "adc eax,0" \
    "add [ebx+4],edx" \
    0x73 0x03 \
    "add eax,[ecx+8]" \
    parm [ebx] [edx] [ecx] value [eax] modify exact [eax edx];

/** @brief A blend-table index: the two colours in its low two bytes [asm: screen_double]. */
typedef union BlendIndex {
    int i;
    struct {
        unsigned char lo;
        unsigned char hi;
    } b;
} BlendIndex;

/** @brief Double the half-size view to the full render area, in place, from the bottom-right corner up: each pixel
 *         becomes 2 x 2, and the pixel between two becomes their blend.  At render scale 2 the line between two
 *         rows is blended too; at higher scales it repeats the row.  Nothing below scale 2.
 *  @note DOS VA 0xbdc60 [asm]. */
void screen_double(void)
{
    unsigned char *s;
    unsigned char *d;
    unsigned char *d2;
    unsigned char *up;
    int n;
    int off;
    int skip;
    int skip2;
    int rows;
    int y;
    int k;
    unsigned char prev;
    unsigned char c;
    unsigned char m;
    BlendIndex ix;

    if (g_render_scale >= 2) {
        off = (g_rb_height - 1) * g_screen_pitch + (g_rb_width2 - 1);
        s = g_screen_pixels + off + g_rb_offset;
        skip = g_screen_pitch - g_rb_width2;
        skip2 = skip + skip;
        d = s + off;
        up = d;
        d2 = d + g_screen_pitch;
        n = g_rb_width2;
        ix.i = 0;
        ix.b.lo = *s;
        d[0] = ix.b.lo;
        d[1] = ix.b.lo;
        s--;
        d2[0] = ix.b.lo;
        d2[1] = ix.b.lo;
        d -= 2;
        d2 -= 2;
        while (--n != 0) {
            c = *s;
            ix.b.hi = c;
            m = g_blend[ix.i];
            s--;
            d[0] = c;
            d -= 2;
            d2[0] = c;
            d2 -= 2;
            d[3] = m;
            ix.b.lo = c;
            d2[3] = m;
        }
        if (g_render_scale == 2) {
            rows = g_rb_height;
            while (--rows != 0) {
                s -= skip;
                d -= skip2;
                prev = *s;
                d[0] = prev;
                d[1] = prev;
                up -= 2;
                ix.b.lo = up[2];
                d2 -= skip2;
                ix.b.hi = prev;
                n = g_rb_width2;
                c = g_blend[ix.i];
                s--;
                d2[0] = c;
                d2[1] = c;
                d -= 2;
                d2 -= 2;
                while (--n != 0) {
                    c = *s;
                    ix.b.hi = c;
                    d[0] = c;
                    ix.b.lo = up[0];
                    d2[0] = g_blend[ix.i];
                    ix.b.lo = prev;
                    ix.b.hi = g_blend[ix.i];
                    d[1] = ix.b.hi;
                    s--;
                    ix.b.lo = up[1];
                    d -= 2;
                    d2 -= 2;
                    up -= 2;
                    prev = c;
                    d2[3] = g_blend[ix.i];
                }
                up -= skip2;
            }
        } else {
            y = g_rb_height;
            while (--y != 0) {
                s -= skip;
                d -= skip2;
                d2 -= skip2;
                ix.b.lo = *s;
                k = g_rb_width2;
                d[0] = ix.b.lo;
                d[1] = ix.b.lo;
                s--;
                d2[0] = ix.b.lo;
                d2[1] = ix.b.lo;
                d -= 2;
                d2 -= 2;
                while (--k != 0) {
                    c = *s;
                    s--;
                    d[0] = c;
                    ix.b.hi = c;
                    d2[0] = c;
                    d -= 2;
                    m = g_blend[ix.i];
                    d2 -= 2;
                    d[3] = m;
                    ix.b.lo = c;
                    d2[3] = m;
                }
            }
        }
    }
}

/** @brief Fill the current triangle (g_fill_cur) with the per-pixel buffer: set up the span globals and run the
 *         span routine for the shading kind, whether light and fade change across a row, the depth shading (mode
 *         0x20) and the render scale.
 *  @note DOS VA 0xbde24 [asm]. */
void fill_rows_z(int rows)
{
    int kind;
    int idx;

    kind = g_fill_cur->mode & 0x1f;
    idx = kind * 4;
    g_span_uv_kind = 0;
    switch (kind) {
    case FILL_TEXTURE_LIGHT_FADE:
    case FILL_TEXTURE2_LIGHT_FADE:
        g_span_dlight_hi = g_fill_cur->light_dx.hi;
        g_span_dlight_lo = g_fill_cur->light_dx.lo;
        if (g_span_dlight_lo != 0 || g_span_dlight_hi != 0)
            idx += 2;
        /* fall through */
    case FILL_TEXTURE_FADE:
    case FILL_TEXTURE2_FADE:
        g_span_dfade_hi = g_fill_cur->fade_dx.hi;
        g_span_dfade_lo = g_fill_cur->fade_dx.lo;
        if (g_span_dfade_lo != 0 || g_span_dfade_hi != 0)
            idx++;
        g_span_du = g_fill_cur->u_dx.f.lo;
        g_span_dv = g_fill_cur->v_dx.f.lo;
        g_span_dv_hi = g_fill_cur->v_dx.f.hi;
        g_span_tex_w = g_fill_cur->v_dx.w;
        if (g_span_du != 0)
            g_span_uv_kind++;
        if (g_span_dv != 0)
            g_span_uv_kind += 2;
        break;
    case FILL_TEXTURE_LIGHT:
    case FILL_TEXTURE2_LIGHT:
        g_span_dlight_hi = g_fill_cur->light_dx.hi;
        g_span_dlight_lo = g_fill_cur->light_dx.lo;
        if (g_span_dlight_lo != 0 || g_span_dlight_hi != 0)
            idx += 2;
        g_span_du = g_fill_cur->u_dx.f.lo;
        g_span_dv = g_fill_cur->v_dx.f.lo;
        g_span_dv_hi = g_fill_cur->v_dx.f.hi;
        g_span_tex_w = g_fill_cur->v_dx.w;
        if (g_span_du != 0)
            g_span_uv_kind++;
        if (g_span_dv != 0)
            g_span_uv_kind += 2;
        break;
    case FILL_TEXTURE:
    case FILL_TEXTURE2:
        g_span_du = g_fill_cur->u_dx.f.lo;
        g_span_dv = g_fill_cur->v_dx.f.lo;
        g_span_dv_hi = g_fill_cur->v_dx.f.hi;
        g_span_tex_w = g_fill_cur->v_dx.w;
        if (g_span_du != 0)
            g_span_uv_kind++;
        if (g_span_dv != 0)
            g_span_uv_kind += 2;
        break;
    case FILL_SMOOTH_FADE:
        g_span_dfade_hi = g_fill_cur->fade_dx.hi;
        g_span_dfade_lo = g_fill_cur->fade_dx.lo;
        if (g_span_dfade_lo != 0 || g_span_dfade_hi != 0)
            idx++;
        /* fall through */
    case FILL_SMOOTH:
        g_span_dlight_hi = g_fill_cur->light_dx.hi;
        g_span_dlight_lo = g_fill_cur->light_dx.lo;
        if (g_span_dlight_lo != 0 || g_span_dlight_hi != 0)
            idx += 2;
        break;
    case FILL_FLAT:
    case FILL_VERTEX_LIGHTS:
        break;
    }
    g_left_step = g_left_step_fns[kind];
    g_left_switch = g_left_switch_fns[kind];
    if (g_fill_cur->mode & 0x40)
        g_edge_step = edge_step_rz;
    else
        g_edge_step = edge_step_lz;
    g_span_rows = rows;
    if (g_render_scale == 1) {
        if (g_fill_cur->mode & 0x20)
            g_spans_z_shade_1x[idx]();
        else
            g_spans_z_1x[idx]();
    } else {
        if (g_fill_cur->mode & 0x20)
            g_spans_z_shade_2x[idx]();
        else
            g_spans_z_2x[idx]();
    }
}

/** @brief Fill the current triangle (g_fill_cur) without the per-pixel buffer; as fill_rows_z.
 *  @note DOS VA 0xbe0ac [asm]. */
void fill_rows(int rows)
{
    int kind;
    int idx;

    kind = g_fill_cur->mode & 0x1f;
    idx = kind * 4;
    g_span_uv_kind = 0;
    switch (kind) {
    case FILL_TEXTURE_LIGHT_FADE:
    case FILL_TEXTURE2_LIGHT_FADE:
        g_span_dlight_hi = g_fill_cur->light_dx.hi;
        g_span_dlight_lo = g_fill_cur->light_dx.lo;
        if (g_span_dlight_lo != 0 || g_span_dlight_hi != 0)
            idx += 2;
        /* fall through */
    case FILL_TEXTURE_FADE:
    case FILL_TEXTURE2_FADE:
        g_span_dfade_hi = g_fill_cur->fade_dx.hi;
        g_span_dfade_lo = g_fill_cur->fade_dx.lo;
        if (g_span_dfade_lo != 0 || g_span_dfade_hi != 0)
            idx++;
        g_span_du = g_fill_cur->u_dx.f.lo;
        g_span_dv = g_fill_cur->v_dx.f.lo;
        g_span_dv_hi = g_fill_cur->v_dx.f.hi;
        g_span_tex_w = g_fill_cur->v_dx.w;
        if (g_span_du != 0)
            g_span_uv_kind++;
        if (g_span_dv != 0)
            g_span_uv_kind += 2;
        break;
    case FILL_TEXTURE_LIGHT:
    case FILL_TEXTURE2_LIGHT:
        g_span_dlight_hi = g_fill_cur->light_dx.hi;
        g_span_dlight_lo = g_fill_cur->light_dx.lo;
        if (g_span_dlight_lo != 0 || g_span_dlight_hi != 0)
            idx += 2;
        g_span_du = g_fill_cur->u_dx.f.lo;
        g_span_dv = g_fill_cur->v_dx.f.lo;
        g_span_dv_hi = g_fill_cur->v_dx.f.hi;
        g_span_tex_w = g_fill_cur->v_dx.w;
        if (g_span_du != 0)
            g_span_uv_kind++;
        if (g_span_dv != 0)
            g_span_uv_kind += 2;
        break;
    case FILL_TEXTURE:
    case FILL_TEXTURE2:
        g_span_du = g_fill_cur->u_dx.f.lo;
        g_span_dv = g_fill_cur->v_dx.f.lo;
        g_span_dv_hi = g_fill_cur->v_dx.f.hi;
        g_span_tex_w = g_fill_cur->v_dx.w;
        if (g_span_du != 0)
            g_span_uv_kind++;
        if (g_span_dv != 0)
            g_span_uv_kind += 2;
        break;
    case FILL_SMOOTH_FADE:
        g_span_dfade_hi = g_fill_cur->fade_dx.hi;
        g_span_dfade_lo = g_fill_cur->fade_dx.lo;
        if (g_span_dfade_lo != 0 || g_span_dfade_hi != 0)
            idx++;
        /* fall through */
    case FILL_SMOOTH:
        g_span_dlight_hi = g_fill_cur->light_dx.hi;
        g_span_dlight_lo = g_fill_cur->light_dx.lo;
        if (g_span_dlight_lo != 0 || g_span_dlight_hi != 0)
            idx += 2;
        break;
    case FILL_FLAT:
    case FILL_VERTEX_LIGHTS:
        break;
    }
    g_left_step = g_left_step_fns[kind];
    g_left_switch = g_left_switch_fns[kind];
    if (g_fill_cur->mode & 0x40)
        g_edge_step = edge_step_r;
    else
        g_edge_step = edge_step_l;
    g_span_rows = rows;
    if (g_render_scale == 1) {
        if (g_fill_cur->mode & 0x20)
            g_spans_shade_1x[idx]();
        else
            g_spans_1x[idx]();
    } else {
        if (g_fill_cur->mode & 0x20)
            g_spans_shade_2x[idx]();
        else
            g_spans_2x[idx]();
    }
}

/** @brief Next row, middle vertex on the right (mode 0x40), no per-pixel buffer: the left edge is the long one.
 *         Returns 0 when the triangle is done.
 *  @note DOS VA 0xbe304 [asm]. */
int edge_step_r(void)
{
    FillState *f;

    f = g_fill_cur;
    if (f->dy != 0) {
        if (--f->dy != 0) {
            f->x1 += f->dx_tm;
            f->x0 += f->dx_tb;
            g_left_step();
            return 1;
        }
        if (f->dy2 != 0) {
            f->x1 = f->xm;
            f->x0 += f->dx_tb;
            g_left_step();
            return 1;
        }
    } else if (f->dy2 != 0 && --f->dy2 != 0) {
        f->x0 += f->dx_tb;
        f->x1 += f->dx_mb;
        g_left_step();
        return 1;
    }
    return 0;
}

/** @brief Next row, middle vertex on the left, no per-pixel buffer: at the middle vertex the left edge switches.
 *  @note DOS VA 0xbe3a8 [asm]. */
int edge_step_l(void)
{
    FillState *f;

    f = g_fill_cur;
    if (f->dy != 0) {
        if (--f->dy != 0) {
            f->x1 += f->dx_tb;
            f->x0 += f->dx_tm;
            g_left_step();
            return 1;
        }
        if (f->dy2 != 0) {
            f->x1 += f->dx_tb;
            g_left_switch();
            return 1;
        }
    } else if (f->dy2 != 0 && --f->dy2 != 0) {
        f->x1 += f->dx_tb;
        f->x0 += f->dx_mb;
        g_left_step();
        return 1;
    }
    return 0;
}

/** @brief Next row, middle vertex on the right, with depth stepped down the left edge.
 *  @note DOS VA 0xbe43c [asm]. */
int edge_step_rz(void)
{
    FillState *f;

    f = g_fill_cur;
    if (f->dy != 0) {
        if (--f->dy != 0) {
            f->x1 += f->dx_tm;
            f->x0 += f->dx_tb;
            f->z_top += f->dz_edge1;
            g_left_step();
            return 1;
        }
        if (f->dy2 != 0) {
            f->x1 = f->xm;
            f->x0 += f->dx_tb;
            f->z_top += f->dz_edge1;
            g_left_step();
            return 1;
        }
    } else if (f->dy2 != 0 && --f->dy2 != 0) {
        f->x0 += f->dx_tb;
        f->x1 += f->dx_mb;
        f->z_top += f->dz_edge1;
        g_left_step();
        return 1;
    }
    return 0;
}

/** @brief Next row, middle vertex on the left, with depth: at the middle vertex depth restarts from it.
 *  @note DOS VA 0xbe504 [asm]. */
int edge_step_lz(void)
{
    FillState *f;

    f = g_fill_cur;
    if (f->dy != 0) {
        if (--f->dy != 0) {
            f->x1 += f->dx_tb;
            f->x0 += f->dx_tm;
            f->z_top += f->dz_edge1;
            g_left_step();
            return 1;
        }
        if (f->dy2 != 0) {
            f->x1 += f->dx_tb;
            f->z_top = f->z_mid;
            f->dz_edge1 = f->dz_edge2;
            g_left_switch();
            return 1;
        }
    } else if (f->dy2 != 0 && --f->dy2 != 0) {
        f->x1 += f->dx_tb;
        f->x0 += f->dx_mb;
        f->z_top += f->dz_edge1;
        g_left_step();
        return 1;
    }
    return 0;
}

/** @brief Start the lower left edge: texture, light and fade from the middle vertex.  @note DOS VA 0xbe5c8 [asm]. */
void left_switch_ulf(void)
{
    FillState *f;

    f = g_fill_cur;
    f->x0 = f->xm;
    f->u_e1.f.lo = f->u_e2.f.lo;
    f->v_e1.f.lo = f->v_e2.f.lo;
    f->v_e1.f.hi = f->v_e2.f.hi;
    f->v_e1.w = f->v_e2.w;
    f->uv_frac[0] = f->uv_frac[2];
    f->uv_frac[1] = f->uv_frac[3];
    f->tex_top = f->tex_mid;
    f->light_e1.lo = f->light_e2.lo;
    f->light_e1.hi = f->light_e2.hi;
    f->light_frac0 = f->light_frac1;
    f->light_top = f->light_mid;
    f->fade_e1.lo = f->fade_e2.lo;
    f->fade_e1.hi = f->fade_e2.hi;
    f->fade_frac0 = f->fade_frac1;
    f->fade_top = f->fade_mid;
}

/** @brief Start the lower left edge: texture and light.  @note DOS VA 0xbe660 [asm]. */
void left_switch_ul(void)
{
    FillState *f;

    f = g_fill_cur;
    f->x0 = f->xm;
    f->u_e1.f.lo = f->u_e2.f.lo;
    f->v_e1.f.lo = f->v_e2.f.lo;
    f->v_e1.f.hi = f->v_e2.f.hi;
    f->v_e1.w = f->v_e2.w;
    f->uv_frac[0] = f->uv_frac[2];
    f->uv_frac[1] = f->uv_frac[3];
    f->tex_top = f->tex_mid;
    f->light_e1.lo = f->light_e2.lo;
    f->light_e1.hi = f->light_e2.hi;
    f->light_frac0 = f->light_frac1;
    f->light_top = f->light_mid;
}

/** @brief Start the lower left edge: texture and fade.  @note DOS VA 0xbe6d8 [asm]. */
void left_switch_uf(void)
{
    FillState *f;

    f = g_fill_cur;
    f->x0 = f->xm;
    f->u_e1.f.lo = f->u_e2.f.lo;
    f->v_e1.f.lo = f->v_e2.f.lo;
    f->v_e1.f.hi = f->v_e2.f.hi;
    f->v_e1.w = f->v_e2.w;
    f->uv_frac[0] = f->uv_frac[2];
    f->uv_frac[1] = f->uv_frac[3];
    f->tex_top = f->tex_mid;
    f->fade_e1.lo = f->fade_e2.lo;
    f->fade_e1.hi = f->fade_e2.hi;
    f->fade_frac0 = f->fade_frac1;
    f->fade_top = f->fade_mid;
}

/** @brief Start the lower left edge: texture.  @note DOS VA 0xbe758 [asm]. */
void left_switch_u(void)
{
    FillState *f;

    f = g_fill_cur;
    f->x0 = f->xm;
    f->u_e1.f.lo = f->u_e2.f.lo;
    f->v_e1.f.lo = f->v_e2.f.lo;
    f->v_e1.f.hi = f->v_e2.f.hi;
    f->v_e1.w = f->v_e2.w;
    f->uv_frac[0] = f->uv_frac[2];
    f->uv_frac[1] = f->uv_frac[3];
    f->tex_top = f->tex_mid;
}

/** @brief Start the lower left edge: light and fade.  @note DOS VA 0xbe7b8 [asm]. */
void left_switch_lf(void)
{
    FillState *f;

    f = g_fill_cur;
    f->x0 = f->xm;
    f->light_e1.lo = f->light_e2.lo;
    f->light_e1.hi = f->light_e2.hi;
    f->light_frac0 = f->light_frac1;
    f->light_top = f->light_mid;
    f->fade_e1.lo = f->fade_e2.lo;
    f->fade_e1.hi = f->fade_e2.hi;
    f->fade_frac0 = f->fade_frac1;
    f->fade_top = f->fade_mid;
}

/** @brief Start the lower left edge: light.  @note DOS VA 0xbe7fc [asm]. */
void left_switch_l(void)
{
    FillState *f;

    f = g_fill_cur;
    f->x0 = f->xm;
    f->light_e1.lo = f->light_e2.lo;
    f->light_e1.hi = f->light_e2.hi;
    f->light_frac0 = f->light_frac1;
    f->light_top = f->light_mid;
}

/** @brief Start the lower left edge: flat.  @note DOS VA 0xbe820 [asm]. */
void left_switch(void)
{
    g_fill_cur->x0 = g_fill_cur->xm;
}

/** @brief Step light, fade and texture down the left edge a row.  @note DOS VA 0xbe82c [asm]. */
void left_step_lfu(void)
{
    g_fill_cur->light_top += edge_carry(&g_fill_cur->light_frac0, &g_fill_cur->light_e1);
    g_fill_cur->fade_top += edge_carry(&g_fill_cur->fade_frac0, &g_fill_cur->fade_e1);
    g_fill_cur->tex_top += uv_carry(g_fill_cur->uv_frac, g_fill_cur->u_e1.f.lo, &g_fill_cur->v_e1);
}

/** @brief Step light and texture.  @note DOS VA 0xbe8a0 [asm]. */
void left_step_lu(void)
{
    g_fill_cur->light_top += edge_carry(&g_fill_cur->light_frac0, &g_fill_cur->light_e1);
    g_fill_cur->tex_top += uv_carry(g_fill_cur->uv_frac, g_fill_cur->u_e1.f.lo, &g_fill_cur->v_e1);
}

/** @brief Step fade and texture.  @note DOS VA 0xbe8f4 [asm]. */
void left_step_fu(void)
{
    g_fill_cur->fade_top += edge_carry(&g_fill_cur->fade_frac0, &g_fill_cur->fade_e1);
    g_fill_cur->tex_top += uv_carry(g_fill_cur->uv_frac, g_fill_cur->u_e1.f.lo, &g_fill_cur->v_e1);
}

/** @brief Step texture.  @note DOS VA 0xbe94c [asm]. */
void left_step_u(void)
{
    g_fill_cur->tex_top += uv_carry(g_fill_cur->uv_frac, g_fill_cur->u_e1.f.lo, &g_fill_cur->v_e1);
}

/** @brief Step fade and light.  @note DOS VA 0xbe984 [asm]. */
void left_step_fl(void)
{
    g_fill_cur->fade_top += edge_carry(&g_fill_cur->fade_frac0, &g_fill_cur->fade_e1);
    g_fill_cur->light_top += edge_carry(&g_fill_cur->light_frac0, &g_fill_cur->light_e1);
}

/** @brief Step light.  @note DOS VA 0xbe9c8 [asm]. */
void left_step_l(void)
{
    g_fill_cur->light_top += edge_carry(&g_fill_cur->light_frac0, &g_fill_cur->light_e1);
}


/** @brief Clears the rasterizer state flag at DOS 0x1888a8.  @note DOS VA 0xc8670 [asm], 9 bytes. */
void raster_reset_flag(void)
{
    g_raster_unused_flag = 0;
}

/** @brief Flat: nothing to step.  @note DOS VA 0xbe9ec [asm]. */
void left_step(void)
{
}
