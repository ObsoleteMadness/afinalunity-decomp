/** @file fixed.c
 *  @brief The 3D library's fixed-point steps, which the MS-DOS build has as inline assembly (3d/lib3d.h, 3d/fill_steps.h). */
#if defined(PLATFORM_SDL)
#include "../../3d/lib3d.h"
#include "../../3d/fill_steps.h"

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
#endif
