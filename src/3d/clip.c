/** @file clip.c
 *  @brief 3D renderer (lib3d): is a point or sphere in view, projection to the screen, and polygon clipping.
 *  @compile optimised
 *
 *  DOS VA 0xc86c0-0xcb577.  A polygon is clipped edge by edge (Sutherland-Hodgman) against the planes named by its outcode: first the near plane and
 *  the four sides of the view in camera space, then the four edges of the render buffer for what rounding left outside.  The arrays hold the first
 *  vertex again after the last.  Constants of a vertex (fade, light, texel) are interpolated as the fill mode needs.
 *  Hand-written from the original instructions (Watcom 10.0a `-5s -oneatx -s`); tools/src/verify_trek.py compares it with STTNG.OVL.
 */

#include "lib3d.h"

extern double g_frustum_left;           /**< DOS 0x211e6c (trek/3d/camera.c) */
extern double g_frustum_right;          /**< DOS 0x211e64 */
extern double g_frustum_top;            /**< DOS 0x211e84 */
extern double g_frustum_bottom;         /**< DOS 0x211e8c */
extern double g_proj_x;                 /**< DOS 0x211e7c */
extern double g_proj_y;                 /**< DOS 0x211e74 */
extern int g_rb_x0;                     /**< DOS 0x211efc: the render buffer's edges */
extern int g_rb_x1;                     /**< DOS 0x211ee0 */
extern int g_rb_y0;                     /**< DOS 0x211f18 */
extern int g_rb_y1;                     /**< DOS 0x211edc */
extern int g_rb_cx;                     /**< DOS 0x211ecc: its view axis */
extern int g_rb_cy;                     /**< DOS 0x211ec8 */

/** Outcode: the sides on which a vertex is out of view. */
enum Outcode {
    OUT_NEAR = 1, OUT_LEFT = 2, OUT_RIGHT = 4, OUT_TOP = 8, OUT_BOTTOM = 0x10, OUT_VIEW = 0x1f,     /* camera space */
    OUT_X0 = 0x20, OUT_X1 = 0x40, OUT_Y0 = 0x80, OUT_Y1 = 0x100, OUT_BUFFER = 0x1e0                /* the render buffer's edges */
};

/** The previous vertex and this one, inside or outside of the plane: `side` keeps both, four bits each. */
enum Side { NOW_IN = 1, NOW_OUT = 2, WAS_IN = 0x10, WAS_OUT = 0x20, BOTH_IN = 0x11, BOTH_OUT = 0x22, SIDE_BITS = 4 };

#define NEAR_DEPTH 1.0
#define DEPTH_SCALE 1048575.0       /**< 1 / z is kept as 0..DEPTH_MAX */
#define DEPTH_MAX 0xfffff

enum { POLYGON_MAX = 50 };
ClipVertex g_clip_clipped[POLYGON_MAX]; /**< DOS 0x260fb4: the second pair of buffers; the clippers work from one to the other */
PolyVertex g_poly_clipped[POLYGON_MAX]; /**< DOS 0x2612d4 */
PolyVertex g_poly_verts[POLYGON_MAX];   /**< DOS 0x26184c */
ClipVertex g_clip_verts[POLYGON_MAX];   /**< DOS 0x261dc4 */
int g_clip_all;                         /**< DOS 0x2620e4: outcode bits all vertices share after a clipping step */

/** @brief Is any part of a sphere in view?
 *  @param pos its centre in camera space
 *  @param centre its extent: half sizes, of any sign
 *  @note DOS VA 0xc86c0 [asm]. */
int sphere_is_visible(float *pos, float *centre)
{
    double half_x;
    double half_z;
    double x;
    double y;
    double half_y;
    double far_z;

    half_z = centre[2];
    if (half_z < 0.0)
        half_z = -half_z;
    far_z = pos[2] + half_z;
    if (far_z < NEAR_DEPTH)
        return 0;
    half_x = centre[0];
    if (half_x < 0.0)
        half_x = -half_x;
    x = pos[0];
    if (x + half_x < far_z * g_frustum_left)
        return 0;
    if (x - half_x > far_z * g_frustum_right)
        return 0;
    half_y = centre[1];
    if (half_y < 0.0)
        half_y = -half_y;
    y = pos[1];
    if (y + half_y < far_z * g_frustum_top)
        return 0;
    if (y - half_y > far_z * g_frustum_bottom)
        return 0;
    return 1;
}

/** Projects the camera-space point (px, py) at depth z to the screen position `s` and adds the edges of the render buffer it is beyond to `code`. */
#define PROJECT(s, px, py, z, code) \
    inverse = 1.0 / z; \
    (s)->z = (int)(inverse * DEPTH_SCALE); \
    if ((s)->z > DEPTH_MAX) \
        (s)->z = DEPTH_MAX; \
    (s)->x = (int)(px * g_proj_y * inverse + 0.5 + g_rb_cx); \
    if ((s)->x < g_rb_x0) \
        code |= OUT_X0; \
    else if ((s)->x > g_rb_x1) \
        code |= OUT_X1; \
    (s)->y = (int)(py * g_proj_x * inverse + 0.5 + g_rb_cy); \
    if ((s)->y < g_rb_y0) \
        code |= OUT_Y0; \
    else if ((s)->y > g_rb_y1) \
        code |= OUT_Y1;

/** @brief Outcode and, when it is in the view, screen position of a transformed vertex.  @note DOS VA 0xc87b8 [asm]. */
void vertex_project(ScreenVertex *v)
{
    double x;
    double y;
    double z;
    double inverse;

    v->code = 0;
    v->s.x = v->s.y = -1;
    if (v->cam.v[2] < NEAR_DEPTH) {
        v->code |= OUT_NEAR;
        return;
    }
    z = v->cam.v[2];
    x = v->cam.v[0];
    if (x < z * g_frustum_left) {
        v->code |= OUT_LEFT;
    } else if (x > z * g_frustum_right) {
        v->code |= OUT_RIGHT;
    } else {
        y = v->cam.v[1];
        if (y < z * g_frustum_top)
            v->code |= OUT_TOP;
        else if (y > z * g_frustum_bottom)
            v->code |= OUT_BOTTOM;
    }
    if (v->code == 0) {
        PROJECT(&v->s, v->cam.v[0], v->cam.v[1], z, v->code)
    }
}

/** @brief The same for a new vertex on the near plane.  @note DOS VA 0xc8a80 [asm]. */
void clip_project_near(ClipVertex *c, PolyVertex *v)
{
    double x;
    double y;
    double z;
    double inverse;

    z = c->p.v[2];
    c->code = 0;
    x = c->p.v[0];
    if (x < z * g_frustum_left) {
        c->code |= OUT_LEFT;
    } else if (x > z * g_frustum_right) {
        c->code |= OUT_RIGHT;
    } else {
        y = c->p.v[1];
        if (y < z * g_frustum_top)
            c->code |= OUT_TOP;
        else if (y > z * g_frustum_bottom)
            c->code |= OUT_BOTTOM;
    }
    if (c->code == 0) {
        PROJECT(&v->s, c->p.v[0], c->p.v[1], z, c->code)
    }
}

/** @brief The same for a new vertex on the left side.  @note DOS VA 0xc8bc0 [asm]. */
void clip_project_left(ClipVertex *c, PolyVertex *v)
{
    double y;
    double z;
    double inverse;

    z = c->p.v[2];
    c->code = 0;
    if (c->p.v[0] > z * g_frustum_right) {
        c->code |= OUT_RIGHT;
    } else {
        y = c->p.v[1];
        if (y < z * g_frustum_top)
            c->code |= OUT_TOP;
        else if (y > z * g_frustum_bottom)
            c->code |= OUT_BOTTOM;
    }
    if (c->code == 0) {
        PROJECT(&v->s, c->p.v[0], c->p.v[1], z, c->code)
    }
}

/** @brief The same for a new vertex on the right side.  @note DOS VA 0xc8ce4 [asm]. */
void clip_project_right(ClipVertex *c, PolyVertex *v)
{
    double y;
    double z;
    double inverse;

    z = c->p.v[2];
    c->code = 0;
    y = c->p.v[1];
    if (y < z * g_frustum_top)
        c->code |= OUT_TOP;
    else if (y > z * g_frustum_bottom)
        c->code |= OUT_BOTTOM;
    if (c->code == 0) {
        PROJECT(&v->s, c->p.v[0], c->p.v[1], z, c->code)
    }
}

/** @brief The same for a new vertex on the top side.  @note DOS VA 0xc8df0 [asm]. */
void clip_project_top(ClipVertex *c, PolyVertex *v)
{
    double z;
    double inverse;

    z = c->p.v[2];
    c->code = 0;
    if (c->p.v[1] > z * g_frustum_bottom)
        c->code |= OUT_BOTTOM;
    if (c->code == 0) {
        PROJECT(&v->s, c->p.v[0], c->p.v[1], z, c->code)
    }
}

/** @brief The same for a new vertex on the bottom side.  @note DOS VA 0xc8edc [asm]. */
void clip_project_bottom(ClipVertex *c, PolyVertex *v)
{
    double z;
    double inverse;

    c->code = 0;
    z = c->p.v[2];
    if (c->code == 0) {
        PROJECT(&v->s, c->p.v[0], c->p.v[1], z, c->code)
    }
}

int clip_near(int mode, int *count, PolyVertex *in, PolyVertex *out, ClipVertex *cin, ClipVertex *cout);
int clip_left(int mode, int *count, PolyVertex *in, PolyVertex *out, ClipVertex *cin, ClipVertex *cout);
int clip_right(int mode, int *count, PolyVertex *in, PolyVertex *out, ClipVertex *cin, ClipVertex *cout);
int clip_top(int mode, int *count, PolyVertex *in, PolyVertex *out, ClipVertex *cin, ClipVertex *cout);
int clip_bottom(int mode, int *count, PolyVertex *in, PolyVertex *out, ClipVertex *cin, ClipVertex *cout);
int clip_x0(int mode, int *count, PolyVertex *in, PolyVertex *out);
int clip_x1(int mode, int *count, PolyVertex *in, PolyVertex *out);
int clip_y0(int mode, int *count, PolyVertex *in, PolyVertex *out);
int clip_y1(int mode, int *count, PolyVertex *in, PolyVertex *out);

/** One step of polygon_clip: clips from one pair of buffers to the other; the polygon is gone when too little of it is left
 *  or when all vertices are beyond another edge. */
#define CLIP_STEP(bits_left, call) \
    g_clip_all = bits_left; \
    call; \
    if (count < 3) \
        return 0; \
    if (g_clip_all != 0) \
        return 0; \
    swap = in; \
    in = out; \
    out = swap;
#define SWAP_CLIP_VERTICES \
    cswap = cin; \
    cin = cout; \
    cout = cswap;

/** @brief Clip the polygon in g_poly_verts and g_clip_verts against what g_clip_or names, and then what the new vertices turn out to be beyond.
 *  @param mode fill mode (FillKind and flags): which values of a vertex to interpolate
 *  @param n its vertices, before and after
 *  @return the clipped polygon; 0 when nothing is left
 *  @note DOS VA 0xc8fb8 [asm]. */
PolyVertex *polygon_clip(int mode, int *n)
{
    int count;
    int code;
    PolyVertex *in;
    PolyVertex *out;
    PolyVertex *swap;
    ClipVertex *cin;
    ClipVertex *cout;
    ClipVertex *cswap;

    code = g_clip_or;
    in = g_poly_verts;
    out = g_poly_clipped;
    count = *n;
    mode &= FILL_KIND_MASK;
    if (code & OUT_VIEW) {
        cin = g_clip_verts;
        cout = g_clip_clipped;
        if (code & OUT_NEAR) {
            CLIP_STEP(OUT_LEFT | OUT_RIGHT | OUT_TOP | OUT_BOTTOM, code = clip_near(mode, &count, in, out, cin, cout))
            SWAP_CLIP_VERTICES
        }
        if (code & OUT_LEFT) {
            CLIP_STEP(OUT_RIGHT | OUT_TOP | OUT_BOTTOM, code = clip_left(mode, &count, in, out, cin, cout))
            SWAP_CLIP_VERTICES
        }
        if (code & OUT_RIGHT) {
            CLIP_STEP(OUT_TOP | OUT_BOTTOM, code = clip_right(mode, &count, in, out, cin, cout))
            SWAP_CLIP_VERTICES
        }
        if (code & OUT_TOP) {
            CLIP_STEP(OUT_BOTTOM, code = clip_top(mode, &count, in, out, cin, cout))
            SWAP_CLIP_VERTICES
        }
        if (code & OUT_BOTTOM) {
            CLIP_STEP(OUT_BUFFER, code = clip_bottom(mode, &count, in, out, cin, cout))
        }
    }
    if (code & OUT_BUFFER) {
        if (code & OUT_X0) {
            CLIP_STEP(OUT_X1 | OUT_Y0 | OUT_Y1, code = clip_x0(mode, &count, in, out))
        }
        if (code & OUT_X1) {
            CLIP_STEP(OUT_Y0 | OUT_Y1, code = clip_x1(mode, &count, in, out))
        }
        if (code & OUT_Y0) {
            CLIP_STEP(OUT_Y1, code = clip_y0(mode, &count, in, out))
        }
        if (code & OUT_Y1) {
            code = clip_y1(mode, &count, in, out);
            if (count < 3)
                return 0;
            in = out;
        }
    }
    *n = count;
    return in;
}

/** A value of the new vertex, `t` of the way between the two ends of the edge. */
#define BETWEEN(field) \
    v->field = (int)((to->field - from->field) * t + from->field);

/** The values of a new vertex that its fill mode uses. */
#define INTERPOLATE \
    switch (mode) { \
    case FILL_TEXTURE_LIGHT_FADE: \
    case FILL_TEXTURE2_LIGHT_FADE: \
        BETWEEN(fade) \
    case FILL_TEXTURE_LIGHT: \
    case FILL_TEXTURE2_LIGHT: \
        BETWEEN(u) \
        BETWEEN(v) \
        BETWEEN(light) \
        break; \
    case FILL_SMOOTH_FADE: \
        BETWEEN(fade) \
    case FILL_VERTEX_LIGHTS: \
    case FILL_SMOOTH: \
        BETWEEN(light) \
        break; \
    case FILL_TEXTURE_FADE: \
    case FILL_TEXTURE2_FADE: \
        BETWEEN(fade) \
    case FILL_TEXTURE: \
    case FILL_TEXTURE2: \
        BETWEEN(u) \
        BETWEEN(v) \
        break; \
    }

/** The variables of the camera-space clippers. */
#define CLIP_VARIABLES \
    int n; \
    int i; \
    int kept; \
    int code; \
    unsigned side; \
    PolyVertex *from; \
    PolyVertex *to; \
    PolyVertex *v; \
    ClipVertex *a; \
    ClipVertex *b; \
    ClipVertex *cur; \
    ClipVertex *prev; \
    ClipVertex *c; \
    double t;

/** Is this vertex inside?  What is wholly inside clears g_clip_all, which then has nothing to say. */
#define CLIP_VERTEX_SIDE(is_in) \
    cur = &cin[i + 1]; \
    if (is_in) \
        side |= NOW_IN; \
    else \
        side |= NOW_OUT; \
    if ((side & BOTH_IN) == BOTH_IN) \
        g_clip_all = 0;

/** Copies the previous vertex, which is inside. */
#define CLIP_KEEP \
    cout[kept] = cin[i]; \
    out[kept] = in[i]; \
    code |= cout[kept].code; \
    g_clip_all &= cout[kept].code; \
    kept++;

/** The edge from the previous vertex to this one, always taken from the same side so that two polygons with the edge in common agree. */
#define CLIP_EDGE(swapped) \
    if (swapped) { \
        to = &in[i]; \
        a = cur; \
        b = prev; \
        from = &in[i + 1]; \
    } else { \
        a = prev; \
        b = cur; \
        from = &in[i]; \
        to = &in[i + 1]; \
    } \
    c = &cout[kept]; \
    v = &out[kept];

/** The new vertex where the edge meets the plane `axis = slope * z`; the other axis follows. */
#define CLIP_MEET(axis, other, slope) \
    d = b->p.v[axis] - a->p.v[axis]; \
    dz = b->p.v[2] - a->p.v[2]; \
    z = a->p.v[axis] * dz - a->p.v[2] * d; \
    divisor = slope * dz - d; \
    if (divisor != 0.0) \
        z = z / divisor; \
    c->p.v[2] = z; \
    c->p.v[axis] = z * slope; \
    if (dz != 0.0) \
        t = (c->p.v[2] - a->p.v[2]) / dz; \
    else \
        t = (c->p.v[axis] - a->p.v[axis]) / d; \
    c->p.v[other] = (b->p.v[other] - a->p.v[other]) * t + a->p.v[other];

#define CLIP_ADD(project) \
    project(c, v); \
    code |= c->code; \
    g_clip_all &= c->code; \
    INTERPOLATE \
    kept++;

/** The next edge; at the end the first vertex is repeated. */
#define CLIP_NEXT \
    side <<= SIDE_BITS; \
    prev = cur;
#define CLIP_CLOSE \
    cout[kept] = cout[0]; \
    out[kept] = out[0]; \
    *count = kept; \
    return code;

/** @brief Clip against the near plane.
 *  @param mode fill kind
 *  @param count vertices, before and after
 *  @return the outcodes of the new polygon, or-ed
 *  @note DOS VA 0xc92ec [asm]. */
int clip_near(int mode, int *count, PolyVertex *in, PolyVertex *out, ClipVertex *cin, ClipVertex *cout)
{
    CLIP_VARIABLES

    n = *count;
    code = 0;
    kept = 0;
    prev = cin;
    side = prev->p.v[2] >= NEAR_DEPTH ? WAS_IN : WAS_OUT;
    for (i = 0; i < n; i++) {
        CLIP_VERTEX_SIDE(cur->p.v[2] >= NEAR_DEPTH)
        if ((side & BOTH_OUT) != BOTH_OUT) {
            if (side & WAS_IN) {
                CLIP_KEEP
            }
            if (side & BOTH_OUT) {
                CLIP_EDGE(prev->p.v[2] < cur->p.v[2])
                t = (NEAR_DEPTH - a->p.v[2]) / (b->p.v[2] - a->p.v[2]);
                c->p.v[0] = (b->p.v[0] - a->p.v[0]) * t + a->p.v[0];
                c->p.v[1] = (b->p.v[1] - a->p.v[1]) * t + a->p.v[1];
                c->p.v[2] = NEAR_DEPTH;
                CLIP_ADD(clip_project_near)
            }
        }
        CLIP_NEXT
    }
    CLIP_CLOSE
}

/** A clipper against one side of the view.  `at_or_beyond` is true at `axis >= slope * z`: inside for the left and top sides (keep WAS_IN),
 *  outside for the right and bottom ones. */
#define CLIP_SIDE(axis, other, slope, was_kept, both_kept, both_gone, swapped, project) \
{ \
    CLIP_VARIABLES \
    double d; \
    double dz; \
    double z; \
    double divisor; \
    \
    n = *count; \
    code = 0; \
    kept = 0; \
    prev = cin; \
    side = prev->p.v[axis] >= prev->p.v[2] * slope ? WAS_IN : WAS_OUT; \
    for (i = 0; i < n; i++) { \
        cur = &cin[i + 1]; \
        z = cur->p.v[2] * slope; \
        if (cur->p.v[axis] >= z) \
            side |= NOW_IN; \
        else \
            side |= NOW_OUT; \
        if ((side & both_kept) == both_kept) \
            g_clip_all = 0; \
        if ((side & both_gone) != both_gone) { \
            if (side & was_kept) { \
                CLIP_KEEP \
            } \
            if (side & both_gone) { \
                CLIP_EDGE(swapped) \
                CLIP_MEET(axis, other, slope) \
                CLIP_ADD(project) \
            } \
        } \
        CLIP_NEXT \
    } \
    CLIP_CLOSE \
}

/** @brief Clip against the left side of the view.  @note DOS VA 0xc9698 [asm]. */
int clip_left(int mode, int *count, PolyVertex *in, PolyVertex *out, ClipVertex *cin, ClipVertex *cout)
CLIP_SIDE(0, 1, g_frustum_left, WAS_IN, BOTH_IN, BOTH_OUT, prev->p.v[0] < cur->p.v[0], clip_project_left)

/** @brief Clip against the right side.  @note DOS VA 0xc9b00 [asm]. */
int clip_right(int mode, int *count, PolyVertex *in, PolyVertex *out, ClipVertex *cin, ClipVertex *cout)
CLIP_SIDE(0, 1, g_frustum_right, WAS_OUT, BOTH_OUT, BOTH_IN, prev->p.v[0] > cur->p.v[0], clip_project_right)

/** @brief Clip against the top side.  @note DOS VA 0xc9f68 [asm]. */
int clip_top(int mode, int *count, PolyVertex *in, PolyVertex *out, ClipVertex *cin, ClipVertex *cout)
CLIP_SIDE(1, 0, g_frustum_top, WAS_IN, BOTH_IN, BOTH_OUT, prev->p.v[1] < cur->p.v[1], clip_project_top)

/** @brief Clip against the bottom side.  @note DOS VA 0xca3d4 [asm]. */
int clip_bottom(int mode, int *count, PolyVertex *in, PolyVertex *out, ClipVertex *cin, ClipVertex *cout)
CLIP_SIDE(1, 0, g_frustum_bottom, WAS_OUT, BOTH_OUT, BOTH_IN, prev->p.v[1] > cur->p.v[1], clip_project_bottom)

/** Outcode bits of a vertex for the edges that are still to come. */
#define CODE_NONE
#define CODE_Y1 \
    if (v->s.y > g_rb_y1) \
        bits = OUT_Y1;
#define CODE_Y \
    if (v->s.y < g_rb_y0) \
        bits |= OUT_Y0; \
    else if (v->s.y > g_rb_y1) \
        bits |= OUT_Y1;
#define CODE_X1_Y \
    if (v->s.x > g_rb_x1) \
        bits = OUT_X1; \
    CODE_Y

/** A clipper against one edge of the render buffer: `inside` is the comparison of a coordinate with the edge that keeps a vertex. */
#define CLIP_EDGE_OF_BUFFER(axis, other, edge, inside, kept_code, new_code) \
{ \
    int n; \
    int i; \
    int kept; \
    int code; \
    int bits; \
    PolyVertex *from; \
    PolyVertex *to; \
    PolyVertex *v; \
    double t; \
    \
    n = *count; \
    code = 0; \
    kept = 0; \
    for (i = 0; i < n; i++) { \
        from = &in[i]; \
        to = &in[i + 1]; \
        if (from->s.axis inside edge && to->s.axis inside edge) \
            g_clip_all = 0; \
        if (from->s.axis inside edge || to->s.axis inside edge) { \
            if (from->s.axis inside edge) { \
                v = &out[kept]; \
                *v = in[i]; \
                bits = 0; \
                kept_code \
                code |= bits; \
                g_clip_all &= bits; \
                kept++; \
            } \
            if (from->s.axis != edge && to->s.axis != edge && !(from->s.axis inside edge && to->s.axis inside edge)) { \
                if (!(from->s.axis inside to->s.axis)) { \
                    v = from; \
                    from = to; \
                    to = v; \
                } \
                v = &out[kept]; \
                t = (double)(edge - from->s.axis) / (double)(to->s.axis - from->s.axis); \
                v->s.axis = edge; \
                BETWEEN(s.other) \
                bits = 0; \
                new_code \
                code |= bits; \
                g_clip_all &= bits; \
                BETWEEN(s.z) \
                INTERPOLATE \
                kept++; \
            } \
        } \
    } \
    out[kept] = out[0]; \
    *count = kept; \
    return code; \
}

/** @brief Clip a projected polygon at the render buffer's left edge.  @note DOS VA 0xca840 [asm]. */
int clip_x0(int mode, int *count, PolyVertex *in, PolyVertex *out)
CLIP_EDGE_OF_BUFFER(x, y, g_rb_x0, >=, CODE_X1_Y, CODE_Y)

/** @brief At its right edge.  @note DOS VA 0xcabe0 [asm]. */
int clip_x1(int mode, int *count, PolyVertex *in, PolyVertex *out)
CLIP_EDGE_OF_BUFFER(x, y, g_rb_x1, <=, CODE_Y, CODE_Y)

/** @brief At its top edge.  @note DOS VA 0xcaf60 [asm]. */
int clip_y0(int mode, int *count, PolyVertex *in, PolyVertex *out)
CLIP_EDGE_OF_BUFFER(y, x, g_rb_y0, >=, CODE_Y1, CODE_NONE)

/** @brief At its bottom edge.  @note DOS VA 0xcb298 [asm]. */
int clip_y1(int mode, int *count, PolyVertex *in, PolyVertex *out)
CLIP_EDGE_OF_BUFFER(y, x, g_rb_y1, <=, CODE_NONE, CODE_NONE)
