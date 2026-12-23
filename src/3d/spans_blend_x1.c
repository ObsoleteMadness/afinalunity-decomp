/** @file spans_blend_x1.c
 *  @brief 3D renderer (lib3d): row fillers without the depth buffer, blended with the picture, doubled pixels.
 *  @compile optimised
 *
 *  DOS VA 0xd66c0, table 0x188bac.  The shared text is in spans.h and span_function.h. */
#include "spans.h"

#define SET blend_x1
#define HAS_Z 0
#define BLEND 1
#define DOUBLED 1

/** @brief Texture with holes, a steady light and a steady fade. */
#define KIND cutout_light_fade
#define SOURCE CUTOUT
#define LIGHT CONSTANT
#define FADE CONSTANT
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x; \
    int shade;
#include "span_function.h"

/** @brief Texture with holes, a steady light and a fade that changes along the row. */
#define KIND cutout_light_fade_step
#define SOURCE CUTOUT
#define LIGHT CONSTANT
#define FADE STEPPED
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x; \
    int shade;
#include "span_function.h"

/** @brief Texture with holes, a light that changes along the row and a steady fade. */
#define KIND cutout_light_step_fade
#define SOURCE CUTOUT
#define LIGHT STEPPED
#define FADE CONSTANT
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x; \
    int shade;
#include "span_function.h"

/** @brief Texture with holes, a light that changes along the row and a fade that changes along the row. */
#define KIND cutout_light_step_fade_step
#define SOURCE CUTOUT
#define LIGHT STEPPED
#define FADE STEPPED
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x; \
    int shade;
#include "span_function.h"

/** @brief Texture with holes, a steady fade. */
#define KIND cutout_fade
#define SOURCE CUTOUT
#define LIGHT NONE
#define FADE CONSTANT
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief Texture with holes, a fade that changes along the row. */
#define KIND cutout_fade_step
#define SOURCE CUTOUT
#define LIGHT NONE
#define FADE STEPPED
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief Texture with holes, a steady light. */
#define KIND cutout_light
#define SOURCE CUTOUT
#define LIGHT CONSTANT
#define FADE NONE
#define LOCALS int count; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief Texture with holes, a light that changes along the row. */
#define KIND cutout_light_step
#define SOURCE CUTOUT
#define LIGHT STEPPED
#define FADE NONE
#define LOCALS int count; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief Texture with holes, neither light nor fade. */
#define KIND cutout
#define SOURCE CUTOUT
#define LIGHT NONE
#define FADE NONE
#define LOCALS int count; unsigned char *texel; int mixed; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief Texture, a steady light and a steady fade. */
#define KIND texture_light_fade
#define SOURCE TEXTURE
#define LIGHT CONSTANT
#define FADE CONSTANT
#define LOCALS unsigned char *dst; int count; int mixed; int x; int shade; unsigned char *texel; unsigned char *fade_row; \
    unsigned char *light_row;
#include "span_function.h"

/** @brief Texture, a steady light and a fade that changes along the row. */
#define KIND texture_light_fade_step
#define SOURCE TEXTURE
#define LIGHT CONSTANT
#define FADE STEPPED
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x; \
    int shade;
#include "span_function.h"

/** @brief Texture, a light that changes along the row and a steady fade. */
#define KIND texture_light_step_fade
#define SOURCE TEXTURE
#define LIGHT STEPPED
#define FADE CONSTANT
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x; \
    int shade;
#include "span_function.h"

/** @brief Texture, a light that changes along the row and a fade that changes along the row. */
#define KIND texture_light_step_fade_step
#define SOURCE TEXTURE
#define LIGHT STEPPED
#define FADE STEPPED
#define LOCALS unsigned char *dst; int count; int mixed; int x; int shade; unsigned char *texel; unsigned char *fade_row; \
    unsigned char *light_row;
#include "span_function.h"

/** @brief Texture, a steady fade. */
#define KIND texture_fade
#define SOURCE TEXTURE
#define LIGHT NONE
#define FADE CONSTANT
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief Texture, a fade that changes along the row. */
#define KIND texture_fade_step
#define SOURCE TEXTURE
#define LIGHT NONE
#define FADE STEPPED
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief Texture, a steady light. */
#define KIND texture_light
#define SOURCE TEXTURE
#define LIGHT CONSTANT
#define FADE NONE
#define LOCALS int count; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief Texture, a light that changes along the row. */
#define KIND texture_light_step
#define SOURCE TEXTURE
#define LIGHT STEPPED
#define FADE NONE
#define LOCALS int count; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief Texture, neither light nor fade. */
#define KIND texture
#define SOURCE TEXTURE
#define LIGHT NONE
#define FADE NONE
#define LOCALS int count; unsigned char *texel; int mixed; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief One colour, a steady light and a steady fade. */
#define KIND smooth_light_fade
#define SOURCE PLAIN
#define LIGHT CONSTANT
#define FADE CONSTANT
#define LOCALS int plain; int count; unsigned char *fade_row; int mixed; unsigned char *light_row; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief One colour, a steady light and a fade that changes along the row. */
#define KIND smooth_light_fade_step
#define SOURCE PLAIN
#define LIGHT CONSTANT
#define FADE STEPPED
#define LOCALS unsigned char *fade_row; int x; int plain; int count; unsigned char *dst; int shade; int lit; int mixed; \
    unsigned char *light_row;
#include "span_function.h"

/** @brief One colour, a light that changes along the row and a steady fade. */
#define KIND smooth_light_step_fade
#define SOURCE PLAIN
#define LIGHT STEPPED
#define FADE CONSTANT
#define LOCALS int plain; int count; unsigned char *fade_row; int mixed; unsigned char *light_row; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief One colour, a light that changes along the row and a fade that changes along the row. */
#define KIND smooth_light_step_fade_step
#define SOURCE PLAIN
#define LIGHT STEPPED
#define FADE STEPPED
#define LOCALS int plain; unsigned char *fade_row; int count; int x; unsigned char *light_row; unsigned char *dst; int mixed; int shade;
#include "span_function.h"

/** @brief One colour, a steady light. */
#define KIND smooth_light
#define SOURCE PLAIN
#define LIGHT CONSTANT
#define FADE NONE
#define LOCALS int plain; int count; int mixed; unsigned char *light_row; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief One colour, a light that changes along the row. */
#define KIND smooth_light_step
#define SOURCE PLAIN
#define LIGHT STEPPED
#define FADE NONE
#define LOCALS int plain; int count; int mixed; unsigned char *light_row; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief One colour, neither light nor fade. */
#define KIND flat
#define SOURCE PLAIN
#define LIGHT NONE
#define FADE NONE
#define LOCALS int plain; int count; int mixed; unsigned char *dst; int x; int shade;
#include "span_function.h"

/** @brief The functions by FillKind and by what changes along a row. */
SpanFn g_spans_blend_x1[48] = SPAN_TABLE;     /* DOS 0x188bac */
