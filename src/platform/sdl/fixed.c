/** @file fixed.c
 *  @brief The 3D library's fixed-point steps, which the MS-DOS build has as inline assembly (3d/lib3d.h, 3d/fill_steps.h, 3d/spans.h). */
#if defined(PLATFORM_SDL) || defined(PLATFORM_SCUMMVM)
#include "../../3d/lib3d.h"
#include "../../3d/fill_steps.h"
#include "../../3d/spans.h"

int fix_div(int a, int b) { return b ? (int)(((int64_t)a * 0x10000) / b) : 0; }
int fix_mul(int a, int b) { return (int)(((int64_t)a * b) >> 16); }
int fix_mul14(int a, int b) { return (int)(((int64_t)a * b) >> 14); }
int fix_mul19(int a, int b) { return (int)(((int64_t)a * b) >> 19); }

void mul_add64(Fix64 *acc, int a, int b)
{
    uint64_t sum = ((uint64_t)(unsigned)acc->hi << 32 | acc->lo) + (uint64_t)((int64_t)a * b);
    acc->lo = (unsigned)sum;
    acc->hi = (int)(sum >> 32);
}

/** Adds to a fraction; the result is the carry. */
static int add_fraction(int *fraction, unsigned step)
{
    unsigned sum = (unsigned)*fraction + step;
    *fraction = (int)sum;
    return sum < step;
}

int edge_carry(int *frac, Fix64 *step) { return step->hi + (add_fraction(frac, step->lo) << 8); }

int uv_carry(int *frac, int ulo, TexStep *v)
{
    int texels = v->f.hi + add_fraction(&frac[0], (unsigned)ulo);
    return add_fraction(&frac[1], v->f.lo) ? texels + v->w : texels;
}

void *lib3d_memset(void *p, int c, unsigned n) { return memset(p, c, n); }

/* the row fillers' steps and fills (3d/spans.h) */

int u_step(void) { return g_span_dv_hi + add_fraction(&g_span_u_frac, (unsigned)g_span_du); }
int v_step(void) { return add_fraction(&g_span_v_frac, (unsigned)g_span_dv) ? g_span_dv_hi + g_span_tex_w : g_span_dv_hi; }

int uv_step(void)
{
    int texels = u_step();
    return add_fraction(&g_span_v_frac, (unsigned)g_span_dv) ? texels + g_span_tex_w : texels;
}

int light_carry(int step) { return add_fraction(&g_span_light_frac, (unsigned)step) << 8; }
int fade_carry(int step) { return add_fraction(&g_span_fade_frac, (unsigned)step) << 8; }

int four_pixels(unsigned char colour) { return (int)(colour * 0x01010101u); }
void clear_row(unsigned *row, int count) { memset(row, 0, count * sizeof(unsigned)); }
void fill_row(unsigned char *dst, int count, int pixels) { memset(dst, pixels & 0xff, count); }
void fill_doubled(unsigned char *dst, int count, int pixels) { memset(dst, pixels & 0xff, count); }
void fill_colour(unsigned char *dst, int count, unsigned char colour) { memset(dst, colour, count); }
#endif
