/** @file spans_x1.c
 *  @brief 3D renderer (lib3d): row fillers without the depth buffer, opaque, doubled pixels.
 *  @compile optimised
 *
 *  DOS VA 0xd8470, table 0x188c6c.  The shared text is in spans.h and span_function.h. */
#include "spans.h"

#define SET x1
#define HAS_Z 0
#define BLEND 0
#define DOUBLED 1

/** @brief Texture with holes, a steady light and a steady fade. */
#define KIND cutout_light_fade
#define SOURCE CUTOUT
#define LIGHT CONSTANT
#define FADE CONSTANT
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x;
#include "span_function.h"

/** @brief Texture with holes, a steady light and a fade that changes along the row. */
#define KIND cutout_light_fade_step
#define SOURCE CUTOUT
#define LIGHT CONSTANT
#define FADE STEPPED
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x;
#include "span_function.h"

/** @brief Texture with holes, a light that changes along the row and a steady fade. */
#define KIND cutout_light_step_fade
#define SOURCE CUTOUT
#define LIGHT STEPPED
#define FADE CONSTANT
#define LOCALS unsigned char *dst; int count; int mixed; int x; unsigned char *texel; unsigned char *fade_row; unsigned char *light_row;
#include "span_function.h"

/** @brief Texture with holes, a light that changes along the row and a fade that changes along the row. */
#define KIND cutout_light_step_fade_step
#define SOURCE CUTOUT
#define LIGHT STEPPED
#define FADE STEPPED
#define LOCALS unsigned char *dst; int count; unsigned char *fade_row; int x; unsigned char *texel; int mixed; unsigned char *light_row;
#include "span_function.h"

/** @brief Texture with holes, a steady fade. */
#define KIND cutout_fade
#define SOURCE CUTOUT
#define LIGHT NONE
#define FADE CONSTANT
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *dst; int x;
#include "span_function.h"

/** @brief Texture with holes, a fade that changes along the row. */
#define KIND cutout_fade_step
#define SOURCE CUTOUT
#define LIGHT NONE
#define FADE STEPPED
#define LOCALS int count; unsigned char *fade_row; int mixed; unsigned char *texel; int x; unsigned char *dst;
#include "span_function.h"

/** @brief Texture with holes, a steady light. */
#define KIND cutout_light
#define SOURCE CUTOUT
#define LIGHT CONSTANT
#define FADE NONE
#define LOCALS int count; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x;
#include "span_function.h"

/** @brief Texture with holes, a light that changes along the row. */
#define KIND cutout_light_step
#define SOURCE CUTOUT
#define LIGHT STEPPED
#define FADE NONE
#define LOCALS unsigned char *dst; int mixed; int count; int x; unsigned char *light_row; unsigned char *texel;
#include "span_function.h"

/** @brief Texture with holes, neither light nor fade. */
#define KIND cutout
#define SOURCE CUTOUT
#define LIGHT NONE
#define FADE NONE
#define LOCALS int count; unsigned char *texel; int mixed; unsigned char *dst; int x;
#include "span_function.h"

/** @brief Texture, a steady light and a steady fade. */
#define KIND texture_light_fade
#define SOURCE TEXTURE
#define LIGHT CONSTANT
#define FADE CONSTANT
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x;
#include "span_function.h"

/** @brief Texture, a steady light and a fade that changes along the row. */
#define KIND texture_light_fade_step
#define SOURCE TEXTURE
#define LIGHT CONSTANT
#define FADE STEPPED
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x;
#include "span_function.h"

/** @brief Texture, a light that changes along the row and a steady fade. */
#define KIND texture_light_step_fade
#define SOURCE TEXTURE
#define LIGHT STEPPED
#define FADE CONSTANT
#define LOCALS unsigned char *dst; int count; unsigned char *fade_row; int x; unsigned char *texel; int mixed; unsigned char *light_row;
#include "span_function.h"

/** @brief Texture, a light that changes along the row and a fade that changes along the row. */
#define KIND texture_light_step_fade_step
#define SOURCE TEXTURE
#define LIGHT STEPPED
#define FADE STEPPED
#define LOCALS int count; unsigned char *fade_row; int mixed; unsigned char *texel; unsigned char *light_row; int x; unsigned char *dst;
#include "span_function.h"

/** @brief Texture, a steady fade. */
#define KIND texture_fade
#define SOURCE TEXTURE
#define LIGHT NONE
#define FADE CONSTANT
#define LOCALS int count; unsigned char *fade_row; unsigned char *texel; int mixed; unsigned char *dst; int x;
#include "span_function.h"

/** @brief Texture, a fade that changes along the row. */
#define KIND texture_fade_step
#define SOURCE TEXTURE
#define LIGHT NONE
#define FADE STEPPED
#define LOCALS int count; unsigned char *fade_row; int mixed; unsigned char *texel; int x; unsigned char *dst;
#include "span_function.h"

/** @brief Texture, a steady light. */
#define KIND texture_light
#define SOURCE TEXTURE
#define LIGHT CONSTANT
#define FADE NONE
#define LOCALS int count; unsigned char *texel; int mixed; unsigned char *light_row; unsigned char *dst; int x;
#include "span_function.h"

/** @brief Texture, a light that changes along the row. */
#define KIND texture_light_step
#define SOURCE TEXTURE
#define LIGHT STEPPED
#define FADE NONE
#define LOCALS unsigned char *dst; int count; int mixed; int x; unsigned char *texel; unsigned char *light_row;
#include "span_function.h"

/** @brief Texture, neither light nor fade. */
#define KIND texture
#define SOURCE TEXTURE
#define LIGHT NONE
#define FADE NONE
#define LOCALS int count; unsigned char *texel; int mixed; unsigned char *dst; int x;
#include "span_function.h"

/** @brief One colour, a steady light and a steady fade. */
#define KIND smooth_light_fade
#define SOURCE PLAIN
#define LIGHT CONSTANT
#define FADE CONSTANT
#define LOCALS unsigned char *light_row; int plain; int x; unsigned char *dst; int count; int mixed; unsigned char *fade_row;
#include "span_function.h"

/** @brief One colour, a steady light and a fade that changes along the row. */
#define KIND smooth_light_fade_step
#define SOURCE PLAIN
#define LIGHT CONSTANT
#define FADE STEPPED
#define LOCALS int plain; int count; int lit; unsigned char *fade_row; int mixed; unsigned char *light_row; unsigned char *dst; int x;
#include "span_function.h"

/** @brief One colour, a light that changes along the row and a steady fade. */
#define KIND smooth_light_step_fade
#define SOURCE PLAIN
#define LIGHT STEPPED
#define FADE CONSTANT
#define LOCALS int count; unsigned char *fade_row; int mixed; unsigned char *light_row; int x; int plain; unsigned char *dst;
#include "span_function.h"

/** @brief One colour, a light that changes along the row and a fade that changes along the row. */
#define KIND smooth_light_step_fade_step
#define SOURCE PLAIN
#define LIGHT STEPPED
#define FADE STEPPED
#define LOCALS unsigned char *light_row; unsigned char *fade_row; unsigned char *dst; int count; int plain; int mixed; int x;
#include "span_function.h"

/** @brief One colour, a steady light. */
#define KIND smooth_light
#define SOURCE PLAIN
#define LIGHT CONSTANT
#define FADE NONE
#define LOCALS unsigned char *light_row; int mixed; int plain; int count; unsigned char *dst; int x;
#include "span_function.h"

/** @brief One colour, a light that changes along the row. */
#define KIND smooth_light_step
#define SOURCE PLAIN
#define LIGHT STEPPED
#define FADE NONE
#define LOCALS int plain; int count; int mixed; unsigned char *light_row; unsigned char *dst; int x;
#include "span_function.h"

/** @brief One colour, neither light nor fade. */
#define KIND flat
#define SOURCE PLAIN
#define LIGHT NONE
#define FADE NONE
#define LOCALS int count; unsigned char *dst; int mixed; int x;
#include "span_function.h"

/** @brief The functions by FillKind and by what changes along a row. */
SpanFn g_spans_x1[48] = SPAN_TABLE;     /* DOS 0x188c6c */
