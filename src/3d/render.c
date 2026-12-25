/** @file render.c
 *  @brief 3D renderer (lib3d): starting and stopping the renderer, and the polygon fillers.
 *  @compile optimised
 *
 *  DOS VA 0xbcbd0-0xbd8b0, one object module: the original zero-fills after the loader module (src/3d/load3d.c) to
 *  0xbcbd0 and after this one to 0xbd8b0.  Watcom 10.0 `-5s -oneatx -s`, C.  Calls into the loader module
 *  (lib3d_reset, render_flags_load, lib3d_free_all) are real calls here, where load3d.c's own are inlined. */

#include "lib3d.h"
#ifndef PLATFORM_DOS
/* WebAssembly stops at a call without the right declaration. */
void render_flags_load(int f);
void lib3d_reset(void);
void lib3d_free_all(void);
#endif

extern unsigned short g_shade_tables[64][256];           /**< DOS 0x245f84: 64 colour tables of 0x200 bytes, by depth shade */
extern char *g_shade_near;              /**< DOS 0x236f14: the table for the polygon's shade */
extern char *g_shade_far;               /**< DOS 0x236f10: the table for 0x40 minus it */
extern PolyVertex *g_tri_top;             /**< DOS 0x236f2c: the triangle being filled; tri_setup sorts it top first */
extern PolyVertex *g_tri_middle;             /**< DOS 0x236f28 */
extern PolyVertex *g_tri_bottom;             /**< DOS 0x236f24 */
extern int g_dx_tb;                     /**< DOS 0x236f40: bottom.x - top.x */
extern int g_dx_tm;                     /**< DOS 0x236f48: middle.x - top.x */
extern int g_dx_mb;                     /**< DOS 0x236f38: bottom.x - middle.x */
extern int g_dy_tm;                     /**< DOS 0x236f44: middle.y - top.y */
extern int g_dy_mb;                     /**< DOS 0x236f30: bottom.y - middle.y */
extern int g_dy_tb;                     /**< DOS 0x236f3c: bottom.y - top.y */
extern int g_inv_cross;                 /**< DOS 0x236f34: 0x40000000 / g_tri_cross */
extern int g_tri_left;                  /**< DOS 0x236f20: 1 when the middle vertex is on the left (cross <= 0) */
extern int g_grad_dx;                   /**< DOS 0x236f4c: the gradient being set up, a pixel */
extern int g_grad_dy;                   /**< DOS 0x236f18: and a row */
extern unsigned char g_light_tables[33][256];           /**< DOS 0x24e384: light tables, 0x100 bytes a level */
extern unsigned char g_fade_tables[17][256];            /**< DOS 0x23c784: depth-fade tables, 0x100 bytes a level */
extern int g_tri_cross;                 /**< DOS 0x236f1c: twice the signed area */
extern char *g_fill_dst;                /**< DOS 0x236f54: the triangle's first screen row */
extern unsigned *g_fill_zbuf;            /**< DOS 0x236f58: its first per-pixel buffer row */
extern char *g_fill_lines;              /**< DOS 0x236f5c: its first g_line_flags byte */
extern int g_rb_pitch;                  /**< DOS 0x211f14 */

int tri_setup(void);                                 /**< DOS 0xbcfc8 */
void tri_gradients(void);                            /**< DOS 0xbd12c */
void tri_grad_z(void);                               /**< DOS 0xbd2a4 */
void tri_edges(void);                                /**< DOS 0xbd1d8 */
void tri_grad_light(void);                           /**< DOS 0xbd394 */
void tri_grad_fade(void);                            /**< DOS 0xbd488 */
void tri_grad_uv(void);                              /**< DOS 0xbd58c */
void grad_store(Fix64 *dx, Fix64 *e1, Fix64 *e2);   /**< DOS 0xbd7e8 */

/** @brief Set g_zbuf_limit.  @note DOS VA 0xbcbd0 [asm]. */
void zbuf_set_limit(int on)
{
    g_zbuf_limit = on;
}

/** @brief Start the renderer: take the 64 KB work buffer (unless the caller supplies the buffers) and the per-pixel
 *  buffer, then reset the loaders and the draw flags.  Returns 1, holding nothing, when memory runs out.
 *  @note DOS VA 0xbcbdc [asm]. */
int lib3d_init(void)
{
    if (g_zbuf_external == 0) {
        g_lib3d_work = sttng3d_alloc(0x10000);
        if (g_lib3d_work == 0) {
            sttng3d_free(g_zbuf);
            g_zbuf = 0;
            g_zbuf_size = 0;
            return 1;
        }
    }
    if (zbuf_alloc()) {
        sttng3d_free(g_lib3d_work);
        g_lib3d_work = 0;
        return 1;
    }
    lights_reset();
    lib3d_reset();
    render_flags_load(0);
    return 0;
}

/** @brief Size the per-pixel buffer to the screen (4 bytes a pixel, a quarter of that over 1,000,000 bytes with
 *  g_zbuf_limit), reallocating it when the size changed, and hand it to the fillers.  Returns 1 when memory runs out.
 *  @note DOS VA 0xbcc68 [asm]. */
int zbuf_alloc(void)
{
    int size;

    size = g_canvas_width * g_canvas_height * 4;
    if (g_zbuf_limit && size > 1000000)
        size /= 4;
    if (size != g_zbuf_size) {
        g_zbuf_size = size;
        if (g_zbuf_external == 0) {
            sttng3d_free(g_zbuf);
            g_zbuf = sttng3d_alloc(size);
            if (g_zbuf == 0) {
                g_zbuf_size = 0;
                return 1;
            }
        }
    }
    g_zbuf_cur = g_zbuf;
    return 0;
}

/** @brief Stop the renderer: free its buffers and everything loaded.  @note DOS VA 0xbccf8 [asm]. */
void lib3d_shutdown(void)
{
    sttng3d_free(g_lib3d_work);
    sttng3d_free(g_zbuf);
    lib3d_free_all();
    g_lib3d_work = 0;
    g_zbuf = 0;
    g_zbuf_size = 0;
}

/** @brief Start a frame: zero the face counters and the per-row flags.  @note DOS VA 0xbcd34 [asm]. */
void lib3d_frame_begin(void)
{
    g_faces_culled = 0;
    g_faces_clipped = 0;
    g_triangles_drawn = 0;
    lib3d_memset(g_line_flags, 0, g_rb_height);
}

/** @brief Calls screen_double.  @note DOS VA 0xbcd68 [asm]. */
void lib3d_present_double(void)
{
    screen_double();
}

/** @brief Sort the triangle g_tri_top/b/c top to bottom (rows tied: left to right), store its edge deltas and return
 *  its cross product (twice the signed area; 0 for a degenerate triangle, which is not drawn).
 *  @note DOS VA 0xbcfc8 [asm]. */
int tri_setup(void)
{
    PolyVertex *t;

    if (g_tri_top->s.y > g_tri_middle->s.y) {
        t = g_tri_top;
        g_tri_top = g_tri_middle;
        if (t->s.y > g_tri_bottom->s.y) {
            g_tri_middle = g_tri_bottom;
            g_tri_bottom = t;
            if (g_tri_top->s.y > g_tri_middle->s.y) {
                t = g_tri_top;
                g_tri_top = g_tri_middle;
                g_tri_middle = t;
            }
        } else
            g_tri_middle = t;
    } else if (g_tri_middle->s.y > g_tri_bottom->s.y) {
        t = g_tri_bottom;
        g_tri_bottom = g_tri_middle;
        if (g_tri_top->s.y > t->s.y) {
            g_tri_middle = g_tri_top;
            g_tri_top = t;
        } else
            g_tri_middle = t;
    }
    if (g_tri_top->s.y == g_tri_middle->s.y) {
        if (g_tri_top->s.x > g_tri_middle->s.x) {
            t = g_tri_top;
            g_tri_top = g_tri_middle;
            g_tri_middle = t;
        }
        if (g_tri_top->s.y == g_tri_bottom->s.y) {
            if (g_tri_top->s.x > g_tri_bottom->s.x) {
                t = g_tri_bottom;
                g_tri_bottom = g_tri_middle;
                g_tri_middle = g_tri_top;
                g_tri_top = t;
            } else if (g_tri_middle->s.x > g_tri_bottom->s.x) {
                t = g_tri_bottom;
                g_tri_bottom = g_tri_middle;
                g_tri_middle = t;
            }
        }
    } else if (g_tri_middle->s.y == g_tri_bottom->s.y && g_tri_middle->s.x > g_tri_bottom->s.x) {
        t = g_tri_middle;
        g_tri_middle = g_tri_bottom;
        g_tri_bottom = t;
    }
    g_dx_tm = g_tri_middle->s.x - g_tri_top->s.x;
    g_dx_tb = g_tri_bottom->s.x - g_tri_top->s.x;
    g_dx_mb = g_tri_bottom->s.x - g_tri_middle->s.x;
    g_dy_tm = g_tri_middle->s.y - g_tri_top->s.y;
    g_dy_tb = g_tri_bottom->s.y - g_tri_top->s.y;
    g_dy_mb = g_tri_bottom->s.y - g_tri_middle->s.y;
    g_tri_cross = g_dy_tm * g_dx_tb - g_dy_tb * g_dx_tm;
    return g_tri_cross;
}

/** @brief Set up the sorted triangle's edges and the gradients its shading mode needs: light (modes 1-7 but 3 alone
 *  takes it after fade), depth fade (1-3, 8, 9), texture coordinates (1, 2, 5, 6, 8-11).  Mode bit 0x40 is set when the
 *  middle vertex is on the left.  @note DOS VA 0xbd12c [asm]. */
void tri_gradients(void)
{
    g_inv_cross = 0x40000000 / g_tri_cross;
    if (g_tri_cross > 0) {
        g_tri_left = 0;
        g_fill_cur->mode &= ~0x40;
    } else {
        g_tri_left = 1;
        g_fill_cur->mode |= 0x40;
    }
    g_fill_cur->dy = g_dy_tm;
    g_fill_cur->dy2 = g_dy_mb;
    tri_edges();
    switch (g_fill_cur->mode & 0x1f) {
    case FILL_TEXTURE_LIGHT_FADE:
    case FILL_TEXTURE2_LIGHT_FADE:
        tri_grad_light();
    case FILL_TEXTURE_FADE:
    case FILL_TEXTURE2_FADE:
        tri_grad_fade();
        tri_grad_uv();
        break;
    case FILL_TEXTURE_LIGHT:
    case FILL_TEXTURE2_LIGHT:
        tri_grad_light();
    case FILL_TEXTURE:
    case FILL_TEXTURE2:
        tri_grad_uv();
        break;
    case FILL_SMOOTH_FADE:
        tri_grad_fade();
    case FILL_VERTEX_LIGHTS:
    case FILL_SMOOTH:
        tri_grad_light();
        break;
    }
}

/** @brief The sorted triangle's edges: start x, and x steps a row along the long edge and the two short ones.  With a
 *  flat top, the middle vertex starts the left or right edge.  @note DOS VA 0xbd1d8 [asm]. */
void tri_edges(void)
{
    g_fill_cur->x0 = g_fill_cur->x1 = g_tri_top->s.x << 16;
    g_fill_cur->xm = g_tri_middle->s.x << 16;
    g_fill_cur->dx_tb = fix_div(g_dx_tb, g_dy_tb);
    if (g_dy_tm != 0) {
        g_fill_cur->dx_tm = fix_div(g_dx_tm, g_dy_tm);
        if (g_dy_mb != 0)
            g_fill_cur->dx_mb = fix_div(g_dx_mb, g_dy_mb);
    } else {
        g_fill_cur->dx_mb = fix_div(g_dx_mb, g_dy_mb);
        if (g_tri_left)
            g_fill_cur->x1 = g_fill_cur->xm;
        else
            g_fill_cur->x0 = g_fill_cur->xm;
    }
}

/** @brief The depth gradients of the sorted triangle (for the per-pixel buffer): a step a pixel and a step a row along
 *  each left edge, and the depths at the top and middle vertices.  @note DOS VA 0xbd2a4 [asm]. */
void tri_grad_z(void)
{
    int b;
    int a;
    int c;
    int dx;
    int dy;
    int ca;
    int ba;

    c = g_tri_bottom->s.z;
    b = g_tri_middle->s.z;
    a = g_tri_top->s.z;
    ca = c - a;
    ba = b - a;
    dx = g_dy_tb * (c - b) - g_dy_mb * ca;
    dy = g_dx_tb * ba - ca * g_dx_tm;
    g_fill_cur->dz_dx = fix_mul19(dx, g_inv_cross);
    g_fill_cur->dz_edge2 = g_fill_cur->dz_edge1 = fix_mul19(dy, g_inv_cross);
    if (g_tri_left)
        g_fill_cur->dz_edge1 += fix_mul(g_fill_cur->dz_dx, g_fill_cur->dx_tb);
    else if (g_dy_tm != 0) {
        g_fill_cur->dz_edge1 += fix_mul(g_fill_cur->dz_dx, g_fill_cur->dx_tm);
        if (g_dy_mb != 0)
            g_fill_cur->dz_edge2 += fix_mul(g_fill_cur->dz_dx, g_fill_cur->dx_mb);
    } else
        g_fill_cur->dz_edge1 += fix_mul(g_fill_cur->dz_dx, g_fill_cur->dx_mb);
    g_fill_cur->z_top = a << 11;
    g_fill_cur->z_mid = b << 11;
}

/** @brief The light gradient of the sorted triangle (vertex light 20.12, rounded) and the light-table rows at its top
 *  and middle vertices.  @note DOS VA 0xbd394 [asm]. */
void tri_grad_light(void)
{
    int a;
    int b;
    int c;
    int dx;
    int dy;
    int ca;
    int ba;

    a = (g_tri_top->light + 0x800) >> 12;
    b = (g_tri_middle->light + 0x800) >> 12;
    ba = b - a;
    c = (g_tri_bottom->light + 0x800) >> 12;
    ca = c - a;
    dx = g_dy_tb * (c - b) - g_dy_mb * ca;
    dy = g_dx_tb * ba - ca * g_dx_tm;
    g_grad_dx = fix_mul14(dx, g_inv_cross);
    g_grad_dy = fix_mul14(dy, g_inv_cross);
    grad_store(&g_fill_cur->light_dx, &g_fill_cur->light_e1, &g_fill_cur->light_e2);
    g_fill_cur->light_frac0 = 0x80000000;
    g_fill_cur->light_frac1 = 0x80000000;
    g_fill_cur->light_top = (char *)g_light_tables[a];
    g_fill_cur->light_mid = (char *)g_light_tables[b];
    g_fill_cur->light_dx.hi <<= 8;
    g_fill_cur->light_e1.hi <<= 8;
    g_fill_cur->light_e2.hi <<= 8;
}

/** @brief The depth-fade gradient of the sorted triangle and the fade-table rows at its top and middle vertices.
 *  @note DOS VA 0xbd488 [asm]. */
void tri_grad_fade(void)
{
    int a;
    int b;
    int c;
    int dx;
    int dy;
    int ca;
    int ba;

    a = (g_tri_top->fade + 0x800) >> 12;
    b = (g_tri_middle->fade + 0x800) >> 12;
    ba = b - a;
    c = (g_tri_bottom->fade + 0x800) >> 12;
    ca = c - a;
    dx = g_dy_tb * (c - b) - g_dy_mb * ca;
    dy = g_dx_tb * ba - ca * g_dx_tm;
    g_grad_dx = fix_mul14(dx, g_inv_cross);
    g_grad_dy = fix_mul14(dy, g_inv_cross);
    grad_store(&g_fill_cur->fade_dx, &g_fill_cur->fade_e1, &g_fill_cur->fade_e2);
    g_fill_cur->fade_frac0 = 0x80000000;
    g_fill_cur->fade_frac1 = 0x80000000;
    g_fill_cur->fade_top = (char *)g_fade_tables[a];
    g_fill_cur->fade_mid = (char *)g_fade_tables[b];
    g_fill_cur->fade_dx.hi <<= 8;
    g_fill_cur->fade_e1.hi <<= 8;
    g_fill_cur->fade_e2.hi <<= 8;
}

/** @brief The texture-coordinate gradients of the sorted triangle (u, v 16.16, rounded), folded into texel-address
 *  steps of the bitmap g_fill.src, and the texels at its top and middle vertices.  @note DOS VA 0xbd58c [asm]. */
void tri_grad_uv(void)
{
    Bitmap *bm;
    int w;
    int ua;
    int ub;
    int uc;
    int va;
    int vb;
    int vc;
    int ba;
    int ca;
    int dx;
    int dy;
    int cb;

    bm = g_fill_cur->src;
    w = bm->width;
    ua = (g_tri_top->u + 0x8000) >> 16;
    ub = (g_tri_middle->u + 0x8000) >> 16;
    uc = (g_tri_bottom->u + 0x8000) >> 16;
    ba = ub - ua;
    ca = uc - ua;
    cb = uc - ub;
    dx = g_dy_tb * cb - g_dy_mb * ca;
    dy = g_dx_tb * ba - g_dx_tm * ca;
    g_grad_dx = fix_mul14(dx, g_inv_cross);
    g_grad_dy = fix_mul14(dy, g_inv_cross);
    grad_store(&g_fill_cur->u_dx.f, &g_fill_cur->u_e1.f, &g_fill_cur->u_e2.f);
    va = (g_tri_top->v + 0x8000) >> 16;
    vb = (g_tri_middle->v + 0x8000) >> 16;
    vc = (g_tri_bottom->v + 0x8000) >> 16;
    ba = vb - va;
    ca = vc - va;
    cb = vc - vb;
    dx = g_dy_tb * cb - g_dy_mb * ca;
    dy = g_dx_tb * ba - g_dx_tm * ca;
    g_grad_dx = fix_mul14(dx, g_inv_cross);
    g_grad_dy = fix_mul14(dy, g_inv_cross);
    grad_store(&g_fill_cur->v_dx.f, &g_fill_cur->v_e1.f, &g_fill_cur->v_e2.f);
    g_fill_cur->tex_top = ua + va * w + (char *)bm->pixels;
    g_fill_cur->tex_mid = ub + vb * w + (char *)bm->pixels;
    g_fill_cur->v_dx.f.hi *= w;
    g_fill_cur->v_dx.f.hi += g_fill_cur->u_dx.f.hi;
    g_fill_cur->v_e1.f.hi *= w;
    g_fill_cur->v_e1.f.hi += g_fill_cur->u_e1.f.hi;
    g_fill_cur->v_e2.f.hi *= w;
    g_fill_cur->v_e2.f.hi += g_fill_cur->u_e2.f.hi;
    g_fill_cur->uv_frac[0] = 0x80000000;
    g_fill_cur->uv_frac[1] = 0x80000000;
    g_fill_cur->uv_frac[2] = 0x80000000;
    g_fill_cur->uv_frac[3] = 0x80000000;
    g_fill_cur->v_dx.w = w;
    g_fill_cur->v_e1.w = w;
    g_fill_cur->v_e2.w = w;
}

/** @brief Store the gradient g_grad_dx / g_grad_dy (16.16) as 32.32 steps: a pixel, and a row along the upper and
 *  lower left edges (the row step plus the pixel step times the edge's x step).  @note DOS VA 0xbd7e8 [asm]. */
void grad_store(Fix64 *dx, Fix64 *e1, Fix64 *e2)
{
    e2->lo = e1->lo = g_grad_dy << 16;
    e2->hi = e1->hi = g_grad_dy >> 16;
    if (g_grad_dx != 0) {
        if (g_tri_left)
            mul_add64(e1, g_grad_dx, g_fill_cur->dx_tb);
        else if (g_dy_tm != 0) {
            mul_add64(e1, g_grad_dx, g_fill_cur->dx_tm);
            if (g_dy_mb != 0)
                mul_add64(e2, g_grad_dx, g_fill_cur->dx_mb);
        } else
            mul_add64(e1, g_grad_dx, g_fill_cur->dx_mb);
        dx->lo = g_grad_dx << 16;
        dx->hi = g_grad_dx >> 16;
    } else
        dx->lo = dx->hi = 0;
}

/** @brief Fill a convex polygon of n vertices as a fan of triangles from v[0], testing and writing the per-pixel
 *  buffer.  A colour of 0x100 or more is a depth shade (shade << 8; 0x4000 draws nothing) that picks the colour tables
 *  and adds mode 0x20.  Counts the triangles drawn in g_triangles_drawn.  @note DOS VA 0xbcd70 [asm]. */
void lib3d_fill_polygon_depth(PolyVertex *v, void *src, int mode, int n, int colour)
{
    int y;
    int j;
    PolyVertex *first;
    unsigned short *shades;
    unsigned *zrow;

    if (colour >= 0x100) {
        if (colour == 0x4000)
            return;
        mode |= 0x20;
        colour >>= 8;
        j = 0x40 - colour;
        g_shade_near = (char *)g_shade_tables[colour];
        g_shade_far = (char *)g_shade_tables[j];
    }
    g_fill_cur = &g_fill;
    n -= 3;
    first = v;
    g_fill.mode = mode;
    g_fill.src = src;
    g_fill.fill_shades = (unsigned short *)g_shade_far;
    v++;
    shades = (unsigned short *)g_shade_near;
    g_fill.screen_shades = shades;
    do {
        g_tri_middle = v;
        v++;
        g_tri_bottom = v;
        g_tri_top = first;
        if (tri_setup()) {
            tri_gradients();
            tri_grad_z();
            y = g_tri_top->s.y;
            if (y < g_tri_bottom->s.y) {
                g_fill_dst = g_rb_pitch * y + g_screen_pixels + g_rb_offset;
                zrow = (unsigned *)g_zbuf_cur + g_rb_width2 * y;
                g_fill_zbuf = zrow;
                g_fill_lines = &g_line_flags[y];
                fill_rows_z(g_tri_bottom->s.y - y + 1);
                g_triangles_drawn++;
            }
        }
    } while (n-- != 0);
}

/** @brief lib3d_fill_polygon_depth without the per-pixel buffer (draw flag 0x8000).  @note DOS VA 0xbceb8 [asm]. */
void lib3d_fill_polygon(PolyVertex *v, void *src, int mode, int n, int colour)
{
    int j;
    PolyVertex *first;
    int y;

    if (colour >= 0x100) {
        if (colour == 0x4000)
            return;
        colour >>= 8;
        j = 0x40 - colour;
        mode |= 0x20;
        g_shade_near = (char *)g_shade_tables[colour];
        g_shade_far = (char *)g_shade_tables[j];
    }
    g_fill_cur = &g_fill;
    first = v;
    v++;
    g_fill.mode = mode;
    g_fill.src = src;
    g_fill.screen_shades = (unsigned short *)g_shade_near;
    n -= 3;
    g_fill.fill_shades = (unsigned short *)g_shade_far;
    do {
        g_tri_middle = v;
        v++;
        g_tri_top = first;
        g_tri_bottom = v;
        if (tri_setup()) {
            tri_gradients();
            y = g_tri_top->s.y;
            if (g_tri_bottom->s.y > y) {
                g_fill_dst = g_rb_pitch * y + g_screen_pixels + g_rb_offset;
                fill_rows(g_tri_bottom->s.y - y + 1);
                g_triangles_drawn++;
            }
        }
    } while (n-- != 0);
}

/* ---- the globals that this module owns ---- */
int g_zbuf_limit;
int g_zbuf_size;
void *g_zbuf;
void *g_lib3d_work;
int g_zbuf_external;
int g_triangles_drawn;
char g_line_flags[1024];
FillState g_fill;
void *g_zbuf_cur;
char *g_shade_far;
char *g_shade_near;
int g_grad_dy;
int g_tri_cross;
int g_tri_left;
PolyVertex *g_tri_bottom;
PolyVertex *g_tri_middle;
PolyVertex *g_tri_top;
int g_dy_mb;
int g_inv_cross;
int g_dx_mb;
int g_dy_tb;
int g_dx_tb;
int g_dy_tm;
int g_dx_tm;
int g_grad_dx;
FillState *g_fill_cur;
char *g_fill_dst;
unsigned *g_fill_zbuf;
char *g_fill_lines;
