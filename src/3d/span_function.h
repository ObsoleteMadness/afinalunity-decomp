/** @file span_function.h
 *  @brief 3D renderer (lib3d): the body of one row filler.  No include guard: a span_*.c file includes it once for each function.
 *
 *  The file sets SET, HAS_Z, BLEND and DOUBLED for its table, and before each include
 *    KIND    the function's name after span_<set>_
 *    SOURCE  PLAIN, TEXTURE or CUTOUT
 *    LIGHT   NONE, CONSTANT or STEPPED along the row
 *    FADE    the same for the fade
 *    LOCALS  the local variables.  Their order decides the compiler's registers and stack slots, so each function has its own.
 *
 *  The locals: dst the pixel, texel the texel, light_row and fade_row the table rows of the light and the fade, z and dz the depth and its step,
 *  zbuf the depth buffer, count the pixels left, plain the colour of a triangle without texture.  x is the row's first pixel and then a colour,
 *  lit, shade and mixed are steps on the way from the texel to the screen's colour. */

/* one colour for the whole row */
#define SAME_COLOUR (SOURCE == PLAIN && LIGHT != STEPPED && FADE != STEPPED)
/* textured, lit and faded: the original treats these apart */
#define ALL_THREE (SOURCE == TEXTURE && LIGHT != NONE && FADE != NONE)
/* the depth step is read once per triangle, not for every pixel */
#define DZ_LOCAL (HAS_Z && (BLEND || (SOURCE == PLAIN && LIGHT == NONE) || ALL_THREE))
/* the depth is read after the pointer into its buffer */
#define Z_LATE (!BLEND && ((SOURCE == PLAIN && LIGHT == NONE) || ALL_THREE))

void SPAN_NAME(KIND)(void)
{
    LOCALS
#if DZ_LOCAL
    dz = g_fill_cur->dz_dx;
#endif
#if SOURCE == PLAIN
#if LIGHT == NONE && !BLEND && !HAS_Z
    mixed = four_pixels(g_inverse[(int)g_fill_cur->src]);
#else
    plain = g_inverse[(int)g_fill_cur->src];
#if LIGHT == NONE && BLEND
    plain = g_fill_cur->fill_shades[plain];
#endif
#endif
#endif
#if ALL_THREE && !BLEND && !DOUBLED
    switch (g_span_uv_kind) {           /* a loop for each kind of texel step */
    case STEP_WHOLE:
#define UV_STEP STEP_WHOLE
#if HAS_Z && LIGHT == CONSTANT && FADE == CONSTANT
        if (g_span_dv_hi != 0) {
#include "span_rows.h"
        } else {                        /* the texel does not change along a row */
#define ONE_TEXEL
#include "span_rows.h"
#undef ONE_TEXEL
        }
#else
#include "span_rows.h"
#endif
#undef UV_STEP
        break;
    case STEP_U:
#define UV_STEP STEP_U
#include "span_rows.h"
#undef UV_STEP
        break;
    case STEP_V:
#define UV_STEP STEP_V
#include "span_rows.h"
#undef UV_STEP
        break;
    case STEP_UV:
#define UV_STEP STEP_UV
#include "span_rows.h"
#undef UV_STEP
        break;
    }
#else
#define UV_STEP STEP_UV
#include "span_rows.h"
#undef UV_STEP
#endif
}

#undef SAME_COLOUR
#undef ALL_THREE
#undef DZ_LOCAL
#undef Z_LATE
#undef KIND
#undef SOURCE
#undef LIGHT
#undef FADE
#undef LOCALS
