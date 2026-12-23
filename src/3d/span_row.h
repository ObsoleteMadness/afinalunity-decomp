/** @file span_row.h
 *  @brief 3D renderer (lib3d): the pixels of one row, for span_rows.h.  No include guard.  ROW_FADE is the fade this loop applies.
 *
 *  Two of the original's functions (0xd7e38 and 0xdb32c: smooth, a steady light and a changing fade, blended, no depth buffer) fade the shade of
 *  the pixel before once more instead of the lit colour, so the fade adds up along the row.  A bug, kept. */
#if SOURCE == PLAIN
#define FROM plain
#else
#define FROM *texel
#endif
#define FADE_ADDS_UP (SOURCE == PLAIN && LIGHT == CONSTANT && FADE == STEPPED && BLEND && !HAS_Z)
/* the pixel's colour before it is blended */
#if FADE_ADDS_UP
#define SHADED shade
#elif SOURCE == PLAIN && LIGHT == CONSTANT && ROW_FADE == STEPPED && DOUBLED
#define SHADED fade_row[lit]
#elif SOURCE == PLAIN && LIGHT == CONSTANT && ROW_FADE == STEPPED
#define SHADED fade_row[x]
#elif SAME_COLOUR && LIGHT == NONE
#define SHADED plain
#elif SAME_COLOUR
#define SHADED x
#elif ROW_FADE != NONE
#define SHADED FADED(FROM)
#else
#define SHADED LIT(FROM)
#endif
/* the row's own share of a blend, worked out before the loop */
#if LIGHT == NONE
#define ROW_SHADE plain
#elif FADE != NONE && !HAS_Z
#define ROW_SHADE mixed
#else
#define ROW_SHADE shade
#endif
#define SCREEN_SHADE g_fill_cur->screen_shades[*(signed char *)dst]
            do {
#if SOURCE == CUTOUT
                if (*texel != 0) {
#endif
#if HAS_Z
                if (z > *zbuf) {
                *zbuf = z;
#endif
#if FADE_ADDS_UP
                shade = fade_row[shade];
#endif
#if DOUBLED
#if BLEND && SAME_COLOUR
                x = g_inverse[ROW_SHADE + SCREEN_SHADE];
#elif BLEND
                mixed = SHADED;
                x = g_inverse[g_fill_cur->fill_shades[mixed] + SCREEN_SHADE];
#elif !(SAME_COLOUR && LIGHT == NONE)
                x = SHADED;
#endif
#if !BLEND && SAME_COLOUR && LIGHT == NONE
                dst[0] = plain;
                dst[1] = plain;
                *(dst + g_screen_pitch) = plain;
                *(dst + g_screen_pitch + 1) = plain;
#else
                dst[0] = x;
                dst[1] = x;
                *(dst + g_screen_pitch) = x;
                *(dst + g_screen_pitch + 1) = x;
#endif
#elif BLEND && SAME_COLOUR
                *dst = g_inverse[SCREEN_SHADE + ROW_SHADE];
#elif BLEND
                shade = SHADED;
#if !HAS_Z
                *dst = g_inverse[g_fill_cur->fill_shades[shade] + SCREEN_SHADE];
#elif SOURCE == TEXTURE && (LIGHT == CONSTANT || FADE == CONSTANT) && LIGHT != STEPPED && FADE != STEPPED
                *dst = g_inverse[SCREEN_SHADE + g_fill_cur->fill_shades[shade]];
#else
                mixed = g_fill_cur->fill_shades[shade] + SCREEN_SHADE;
                *dst = g_inverse[mixed];
#endif
#else
                *dst = SHADED;
#endif
#if HAS_Z
                }
#endif
#if SOURCE == CUTOUT
                }
#endif
#if HAS_Z
                zbuf++;
#endif
#if DOUBLED
                dst += 2;
#else
                dst++;
#endif
#if DZ_LOCAL
                z += dz;
#elif HAS_Z
                z += g_fill_cur->dz_dx;
#endif
#if LIGHT == STEPPED
                light_row += g_span_dlight_hi;
                light_row += light_carry(g_span_dlight_lo);
#endif
#if FADE == STEPPED
                fade_row += g_span_dfade_hi;
                fade_row += fade_carry(g_span_dfade_lo);
#endif
#if SOURCE != PLAIN
#if UV_STEP == STEP_WHOLE
                texel += g_span_dv_hi;
#elif UV_STEP == STEP_U
                texel += u_step();
#elif UV_STEP == STEP_V
                texel += v_step();
#else
                texel += uv_step();
#endif
#endif
            } while (--count != 0);
#undef FROM
#undef FADE_ADDS_UP
#undef SHADED
#undef ROW_SHADE
#undef SCREEN_SHADE
#undef ROW_FADE
