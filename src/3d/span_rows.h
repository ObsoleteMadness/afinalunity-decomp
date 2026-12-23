/** @file span_rows.h
 *  @brief 3D renderer (lib3d): the rows of a triangle, for span_function.h.  No include guard. */
#if LIGHT != NONE
#define LIT(colour) light_row[colour]
#else
#define LIT(colour) (colour)
#endif
#if FADE != NONE
#define FADED(colour) fade_row[LIT(colour)]
#else
#define FADED(colour) LIT(colour)
#endif
#define CUR_TEXEL ((unsigned char *)g_fill_cur->tex_top)
#define CUR_LIGHT ((unsigned char *)g_fill_cur->light_top)
#define CUR_FADE ((unsigned char *)g_fill_cur->fade_top)
    do {
        x = g_fill_cur->x0 >> 16;
        count = (g_fill_cur->x1 >> 16) - x;
        if (count > 0) {
#if HAS_Z
            if (*g_fill_lines == 0) {
                *g_fill_lines = 1;
                clear_row(g_fill_zbuf, g_rb_width);
            }
#if !Z_LATE
            z = g_fill_cur->z_top;
#endif
#endif
#if DOUBLED
            dst = (unsigned char *)g_fill_dst + x + x;
#else
            dst = (unsigned char *)g_fill_dst + x;
#endif
#if HAS_Z
            zbuf = g_fill_zbuf + x;
#if Z_LATE
            z = g_fill_cur->z_top;
#endif
#endif
#if SOURCE != PLAIN
            g_span_u_frac = g_fill_cur->uv_frac[0];
            g_span_v_frac = g_fill_cur->uv_frac[1];
#ifndef ONE_TEXEL
            texel = CUR_TEXEL;
#endif
#endif

#if SOURCE == PLAIN && LIGHT == CONSTANT
            /* the light is looked up once for the row, and the fade with it unless it changes */
#if FADE == STEPPED && HAS_Z && !DOUBLED
            fade_row = CUR_FADE;
            x = CUR_LIGHT[plain];
            g_span_fade_frac = g_fill_cur->fade_frac0;
#elif FADE == STEPPED
            light_row = CUR_LIGHT;
#if !BLEND && !DOUBLED
            x = light_row[plain];
#endif
            fade_row = CUR_FADE;
#if BLEND && !HAS_Z
            shade = light_row[plain];
#elif DOUBLED
            lit = light_row[plain];
#endif
            g_span_fade_frac = g_fill_cur->fade_frac0;
#elif FADE == CONSTANT
            light_row = CUR_LIGHT;
            fade_row = CUR_FADE;
#if BLEND && HAS_Z
            shade = fade_row[light_row[plain]];
            shade = g_fill_cur->fill_shades[shade];
#elif BLEND
            shade = light_row[plain];
            mixed = fade_row[shade];
            mixed = g_fill_cur->fill_shades[mixed];
#elif HAS_Z || DOUBLED
            x = fade_row[light_row[plain]];
#else
            x = light_row[plain];
            x = fade_row[x];
#endif
#else
            light_row = CUR_LIGHT;
#if BLEND
            shade = light_row[plain];
            shade = g_fill_cur->fill_shades[shade];
#else
            x = light_row[plain];
#endif
#endif
#elif defined(ONE_TEXEL)
            x = CUR_FADE[CUR_LIGHT[*CUR_TEXEL]];
#else
#if FADE == STEPPED
            g_span_fade_frac = g_fill_cur->fade_frac0;
#endif
#if LIGHT == STEPPED
            g_span_light_frac = g_fill_cur->light_frac0;
#endif
#if LIGHT != NONE
            light_row = CUR_LIGHT;
#endif
#if FADE != NONE
            fade_row = CUR_FADE;
#endif
#endif

#if SAME_COLOUR && !BLEND && !HAS_Z
#if DOUBLED
            count += count;
#if LIGHT == NONE
            fill_doubled(dst, count, mixed);
            fill_doubled(g_screen_pitch + dst, count, mixed);
#else
            fill_colour(dst, count, x);
            fill_colour(g_screen_pitch + dst, count, x);
#endif
#else
#if LIGHT != NONE
            mixed = four_pixels(x);
#endif
            fill_row(dst, count, mixed);
#endif
#elif defined(ONE_TEXEL)
            do {
                if (z > *zbuf) {
                    *zbuf = z;
                    *dst = x;
                }
                zbuf++;
                dst++;
                z += dz;
            } while (--count != 0);
#elif FADE == CONSTANT && !BLEND && !SAME_COLOUR
            if (fade_row == g_fade_tables[0]) {     /* the first table changes no colour */
#define ROW_FADE NONE
#include "span_row.h"
            } else {
#define ROW_FADE CONSTANT
#include "span_row.h"
            }
#else
#define ROW_FADE FADE
#include "span_row.h"
#endif
        }
        if (g_edge_step() == 0)
            break;
        g_fill_dst += g_rb_pitch;
#if HAS_Z
        g_fill_zbuf += g_rb_width2;
        g_fill_lines++;
#endif
    } while (--g_span_rows != 0);
#undef LIT
#undef FADED
#undef CUR_TEXEL
#undef CUR_LIGHT
#undef CUR_FADE
