/** @file spans_z_blend_x2.c
 *  @brief 3D renderer (lib3d): row fillers with the depth buffer, blended with the picture, single pixels.
 *  @compile optimised
 *
 *  DOS VA 0xd06a0, table 0x188a2c.  The shared text is in spans.h and span_function.h. */
#include "spans.h"

#define SET z_blend_x2
#define HAS_Z 1
#define BLEND 1
#define DOUBLED 0

/** @brief Texture with holes, a steady light and a steady fade. */
#define KIND cutout_light_fade
#define SOURCE CUTOUT
#define LIGHT CONSTANT
#define FADE CONSTANT
#define LOCALS unsigned *zbuf; int shade; int dz; int x; unsigned char *dst; int mixed; unsigned char *light_row; int count; \
    unsigned char *texel; unsigned char *fade_row; unsigned z;
#include "span_function.h"

/** @brief Texture with holes, a steady light and a fade that changes along the row. */
#define KIND cutout_light_fade_step
#define SOURCE CUTOUT
#define LIGHT CONSTANT
#define FADE STEPPED
#define LOCALS int count; unsigned char *fade_row; int mixed; unsigned char *texel; unsigned char *light_row; int x; unsigned z; \
    unsigned char *dst; unsigned *zbuf; int dz; int shade;
#include "span_function.h"

/** @brief Texture with holes, a light that changes along the row and a steady fade. */
#define KIND cutout_light_step_fade
#define SOURCE CUTOUT
#define LIGHT STEPPED
#define FADE CONSTANT
#define LOCALS unsigned char *dst; int count; int mixed; unsigned z; int x; int shade; unsigned char *texel; unsigned char *fade_row; \
    unsigned char *light_row; int dz; unsigned *zbuf;
#include "span_function.h"

/** @brief Texture with holes, a light that changes along the row and a fade that changes along the row. */
#define KIND cutout_light_step_fade_step
#define SOURCE CUTOUT
#define LIGHT STEPPED
#define FADE STEPPED
#define LOCALS int count; int dz; int shade; unsigned char *texel; int x; unsigned char *dst; int mixed; unsigned z; \
    unsigned char *fade_row; unsigned char *light_row; unsigned *zbuf;
#include "span_function.h"

/** @brief Texture with holes, a steady fade. */
#define KIND cutout_fade
#define SOURCE CUTOUT
#define LIGHT NONE
#define FADE CONSTANT
#define LOCALS unsigned *zbuf; int x; int count; int mixed; unsigned char *texel; unsigned z; int dz; unsigned char *dst; int shade; \
    unsigned char *fade_row;
#include "span_function.h"

/** @brief Texture with holes, a fade that changes along the row. */
#define KIND cutout_fade_step
#define SOURCE CUTOUT
#define LIGHT NONE
#define FADE STEPPED
#define LOCALS unsigned char *dst; int count; unsigned z; int dz; unsigned char *texel; int x; int mixed; unsigned *zbuf; \
    unsigned char *fade_row; int shade;
#include "span_function.h"

/** @brief Texture with holes, a steady light. */
#define KIND cutout_light
#define SOURCE CUTOUT
#define LIGHT CONSTANT
#define FADE NONE
#define LOCALS int count; unsigned char *dst; unsigned *zbuf; unsigned char *light_row; int dz; unsigned z; int x; unsigned char *texel; \
    int mixed; int shade;
#include "span_function.h"

/** @brief Texture with holes, a light that changes along the row. */
#define KIND cutout_light_step
#define SOURCE CUTOUT
#define LIGHT STEPPED
#define FADE NONE
#define LOCALS int count; unsigned char *dst; int x; unsigned z; int dz; unsigned char *texel; int mixed; int shade; unsigned *zbuf; \
    unsigned char *light_row;
#include "span_function.h"

/** @brief Texture with holes, neither light nor fade. */
#define KIND cutout
#define SOURCE CUTOUT
#define LIGHT NONE
#define FADE NONE
#define LOCALS int dz; unsigned char *texel; int mixed; int shade; unsigned char *dst; unsigned *zbuf; int count; unsigned z; int x;
#include "span_function.h"

/** @brief Texture, a steady light and a steady fade. */
#define KIND texture_light_fade
#define SOURCE TEXTURE
#define LIGHT CONSTANT
#define FADE CONSTANT
#define LOCALS unsigned char *fade_row; int count; unsigned z; unsigned char *dst; int dz; int mixed; unsigned *zbuf; \
    unsigned char *texel; unsigned char *light_row; int x; int shade;
#include "span_function.h"

/** @brief Texture, a steady light and a fade that changes along the row. */
#define KIND texture_light_fade_step
#define SOURCE TEXTURE
#define LIGHT CONSTANT
#define FADE STEPPED
#define LOCALS unsigned char *texel; unsigned char *fade_row; unsigned char *light_row; int dz; int mixed; unsigned char *dst; int count; \
    unsigned *zbuf; unsigned z; int x; int shade;
#include "span_function.h"

/** @brief Texture, a light that changes along the row and a steady fade. */
#define KIND texture_light_step_fade
#define SOURCE TEXTURE
#define LIGHT STEPPED
#define FADE CONSTANT
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; int dz; unsigned z; unsigned *zbuf; \
    unsigned char *light_row; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief Texture, a light that changes along the row and a fade that changes along the row. */
#define KIND texture_light_step_fade_step
#define SOURCE TEXTURE
#define LIGHT STEPPED
#define FADE STEPPED
#define LOCALS unsigned char *dst; int mixed; int count; int x; unsigned char *fade_row; unsigned z; unsigned char *light_row; \
    unsigned char *texel; int shade; unsigned *zbuf; int dz;
#include "span_function.h"

/** @brief Texture, a steady fade. */
#define KIND texture_fade
#define SOURCE TEXTURE
#define LIGHT NONE
#define FADE CONSTANT
#define LOCALS int dz; unsigned z; unsigned char *texel; int count; unsigned char *fade_row; int mixed; unsigned char *dst; int shade; \
    unsigned *zbuf; int x;
#include "span_function.h"

/** @brief Texture, a fade that changes along the row. */
#define KIND texture_fade_step
#define SOURCE TEXTURE
#define LIGHT NONE
#define FADE STEPPED
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int x; unsigned z; int mixed; unsigned *zbuf; unsigned char *dst; \
    int dz; int shade;
#include "span_function.h"

/** @brief Texture, a steady light. */
#define KIND texture_light
#define SOURCE TEXTURE
#define LIGHT CONSTANT
#define FADE NONE
#define LOCALS int dz; int x; unsigned char *texel; int shade; unsigned *zbuf; unsigned char *dst; int mixed; unsigned z; int count; \
    unsigned char *light_row;
#include "span_function.h"

/** @brief Texture, a light that changes along the row. */
#define KIND texture_light_step
#define SOURCE TEXTURE
#define LIGHT STEPPED
#define FADE NONE
#define LOCALS int count; unsigned char *texel; int mixed; int dz; unsigned z; unsigned *zbuf; unsigned char *light_row; \
    unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief Texture, neither light nor fade. */
#define KIND texture
#define SOURCE TEXTURE
#define LIGHT NONE
#define FADE NONE
#define LOCALS int count; unsigned char *texel; int mixed; int dz; unsigned z; unsigned *zbuf; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief One colour, a steady light and a steady fade. */
#define KIND smooth_light_fade
#define SOURCE PLAIN
#define LIGHT CONSTANT
#define FADE CONSTANT
#define LOCALS int x; int plain; int dz; unsigned char *fade_row; unsigned z; unsigned char *light_row; unsigned char *dst; int shade; \
    int count; unsigned *zbuf; int mixed;
#include "span_function.h"

/** @brief One colour, a steady light and a fade that changes along the row. */
#define KIND smooth_light_fade_step
#define SOURCE PLAIN
#define LIGHT CONSTANT
#define FADE STEPPED
#define LOCALS unsigned char *fade_row; int count; int x; unsigned char *dst; int dz; int shade; int mixed; unsigned *zbuf; unsigned z; \
    int plain;
#include "span_function.h"

/** @brief One colour, a light that changes along the row and a steady fade. */
#define KIND smooth_light_step_fade
#define SOURCE PLAIN
#define LIGHT STEPPED
#define FADE CONSTANT
#define LOCALS int count; unsigned char *fade_row; int mixed; unsigned char *light_row; int x; unsigned z; int plain; unsigned char *dst; \
    unsigned *zbuf; int dz; int shade;
#include "span_function.h"

/** @brief One colour, a light that changes along the row and a fade that changes along the row. */
#define KIND smooth_light_step_fade_step
#define SOURCE PLAIN
#define LIGHT STEPPED
#define FADE STEPPED
#define LOCALS unsigned char *dst; int count; unsigned *zbuf; int shade; unsigned z; unsigned char *fade_row; int x; int mixed; int dz; \
    int plain; unsigned char *light_row;
#include "span_function.h"

/** @brief One colour, a steady light. */
#define KIND smooth_light
#define SOURCE PLAIN
#define LIGHT CONSTANT
#define FADE NONE
#define LOCALS int dz; int mixed; int count; unsigned char *light_row; int shade; int x; unsigned char *dst; unsigned z; int plain; \
    unsigned *zbuf;
#include "span_function.h"

/** @brief One colour, a light that changes along the row. */
#define KIND smooth_light_step
#define SOURCE PLAIN
#define LIGHT STEPPED
#define FADE NONE
#define LOCALS int count; int mixed; unsigned char *dst; int dz; unsigned z; int x; unsigned char *light_row; int shade; int plain; \
    unsigned *zbuf;
#include "span_function.h"

/** @brief One colour, neither light nor fade. */
#define KIND flat
#define SOURCE PLAIN
#define LIGHT NONE
#define FADE NONE
#define LOCALS int plain; unsigned z; int shade; unsigned *zbuf; int dz; int x; int mixed; unsigned char *dst; int count;
#include "span_function.h"

/** @brief The functions by FillKind and by what changes along a row. */
SpanFn g_spans_z_blend_x2[48] = SPAN_TABLE;     /* DOS 0x188a2c */
