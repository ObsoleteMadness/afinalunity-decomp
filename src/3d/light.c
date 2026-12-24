/** @file light.c
 *  @brief 3D renderer (lib3d): lights.  At most ten directional or point lights, and an ambient level; each object
 *         drawn gets the lights turned into its own space, and the polygon code asks for the light of a normal.
 *  @compile optimised
 *
 *  DOS VA 0xbd8b0-0xbdc60, one object module: the original zero-fills after the renderer module (src/3d/render.c)
 *  to 0xbd8b0 and after this one to 0xbdc60.  Watcom 10.0 `-5s -oneatx -s`, C. */

#include "lib3d.h"

/** @brief Set the light colour; the per-channel limits of light_colour are its top five bits.
 *  @note DOS VA 0xbd8b0 [asm]. */
void light_set_colour(int r, int g, int b)
{
    g_light_r = r;
    g_light_g = g;
    g_light_b = b;
    g_light_gmax = g >> 3;
    g_light_rmax = r >> 3;
    g_light_bmax = b >> 3;
    light_tables_build();
}

/** @brief Set the ambient light level (0.4 after lights_reset).
 *  @note DOS VA 0xbd8f0 [asm]. */
void light_set_ambient(float a)
{
    g_light_ambient = a;
}

/** @brief Add a directional light; the direction is normalised.  Returns 0 when there are already ten lights.
 *  @note DOS VA 0xbd8fc [asm].  space code calls it with (0, -1, 1). */
int light_add_dir(float x, float y, float z)
{
    if (g_light_count == 10)
        return 0;
    g_lights[g_light_count].directional = 1;
    g_lights[g_light_count].v.v[0] = x;
    g_lights[g_light_count].v.v[1] = -z;
    g_lights[g_light_count].v.v[2] = y;
    vec_normalize(g_lights[g_light_count].v.v, g_lights[g_light_count].v.v);
    g_light_count++;
    return 1;
}

/** @brief Add a point light at a position.  Returns 0 when there are already ten lights.
 *  @note DOS VA 0xbd968 [asm]; no caller found by a direct call. */
int light_add_point(float x, float y, float z)
{
    int ok;

    if (g_light_count == 10) {
        ok = 0;
    } else {
        g_lights[g_light_count].v.v[0] = x;
        g_lights[g_light_count].v.v[2] = y;
        g_lights[g_light_count].v.v[1] = -z;
        g_lights[g_light_count].directional = 0;
        ok = 1;
        g_light_count += ok;
    }
    return ok;
}

/** @brief Remove every light and set the ambient level to 0.4.
 *  @note DOS VA 0xbd9bc [asm]. */
void lights_reset(void)
{
    g_light_count = 0;
    g_light_ambient = 0.4f;
}

/** @brief Turn the lights into an object's space: a point light's direction is from it to the object.
 *  @note DOS VA 0xbd9d4 [asm]. */
void lights_to_object(Object3D *obj)
{
    int n;
    Light *l;
    float d[3];
    float *v;

    if (g_light_count != 0) {
        l = g_lights;
        n = g_light_count;
        while (n-- != 0) {
            if (l->directional == 0) {
                v = d;
                d[0] = obj->pos[0] - l->v.v[0];
                d[1] = obj->pos[1] - l->v.v[1];
                d[2] = obj->pos[2] - l->v.v[2];
                vec_normalize(v, v);
            } else {
                v = l->v.v;
            }
            vec_mul_matrix(l->local.v, v, obj->inverse);
            l++;
        }
    }
}

/** @brief Lights in world space (no object): a point light shines towards the origin.
 *  @note DOS VA 0xbda58 [asm]; no caller found by a direct call. */
void lights_to_world(void)
{
    Light *l;
    int n;

    if (g_light_count != 0) {
        l = g_lights;
        n = g_light_count;
        while (n-- != 0) {
            if (l->directional == 0) {
                l->local.v[0] = -l->v.v[0];
                l->local.v[1] = -l->v.v[1];
                l->local.v[2] = -l->v.v[2];
                vec_normalize(l->local.v, l->local.v);
            } else {
                l->local = l->v;
            }
            l++;
        }
    }
}

/** @brief A 5:5:5 colour lit for a normal: ambient plus each light facing it, each channel clamped to the light
 *         colour.  With no lights the colour is returned as it is.
 *  @note DOS VA 0xbdac4 [asm]. */
int light_colour(float *n, int colour)
{
    float d;
    Light *l;
    float s;
    int b;
    int g;
    int c;
    int r;
    int i;

    if (g_light_count == 0) {
        c = colour;
        return c;
    } else {
        s = g_light_ambient;
        l = g_lights;
        i = g_light_count;
        while (i-- != 0) {
            d = l->local.v[0] * n[0] + l->local.v[1] * n[1] + l->local.v[2] * n[2];
            if (d > 0.0f)
                s += d;
            l++;
        }
        r = colour >> 10;
        g = (colour >> 5) & 0x1f;
        b = colour & 0x1f;
        r = r * s;
        g = g * s;
        b = b * s;
        if (r > g_light_rmax)
            r = g_light_rmax;
        if (g > g_light_gmax)
            g = g_light_gmax;
        if (b > g_light_bmax)
            b = g_light_bmax;
        c = b + ((r << 10) + (g << 5));
    }
    return c;
}

/** @brief The light on a normal: ambient plus each light facing it, 16.16, at most 2.0; 1.0 with no lights.
 *  @note DOS VA 0xbdbd0 [asm].  The facing test is an integer test of the float's bits. */
int light_level(float *n)
{
    Light *l;
    int i;
    float d;
    int r;
    float s;
    long *p;

    if (g_light_count == 0)
        return 0x10000;   /* 1.0 in 16.16: full light */
    s = g_light_ambient;
    l = g_lights;
    i = g_light_count;
    p = &d;
    while (i-- != 0) {
        d = l->local.v[0] * n[0] + l->local.v[1] * n[1] + l->local.v[2] * n[2];
        if (*p > 0)
            s += d;
        l++;
    }
    r = (int)(s * 65536.0f);
    if (r > 0x20000)
        r = 0x20000;
    return r;
}

/* ---- the globals that this module owns ---- */
Light g_lights[10];
int g_light_count;
int g_light_bmax;
int g_light_gmax;
float g_light_ambient;
int g_light_rmax;
int g_light_b;
int g_light_g;
int g_light_r;
