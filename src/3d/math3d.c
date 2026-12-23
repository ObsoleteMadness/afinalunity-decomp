/** @file math3d.c
 *  @brief 3D renderer (lib3d): angle, vector and matrix math.
 *  @compile optimised
 *
 *  DOS VA 0xb77d0-0xb94c7 (the math, the current transform g_matrix and its stack, rotations).
 *  The camera (0xb94d0 on) is the next object module, trek/3d/camera.c: the original pads rotate_z with zeros to 16 bytes.  Hand-written from the original instructions
 *  (Watcom 10.0a `-5s -oneatx -s`); tools/src/verify_trek.py compares every function with STTNG.OVL.
 *
 *  Conventions of the renderer [asm]:
 *  - An angle is a 14-bit integer: 0x4000 is a full turn, 0x1000 a right angle.  Every function masks with 0x3fff.
 *  - g_cos_table (0x168ac8) is a quarter-wave cosine in 8.24 fixed point: g_cos_table[i] = cos(i * 90 deg / 0x1000) * 2^24, 0x1001 entries.
 *  - A matrix is 9 floats, row-major; a vector times a matrix is a row vector times M (vec_mul_matrix).
 *  - Floats are returned in EAX (`fstp [esp]; mov eax,[esp]`), the Watcom stack-convention ABI.
 */

#include <math.h>
#include <string.h>
#include "math3d.h"

extern int g_cos_table[0x1001];         /**< DOS 0x168ac8: quarter-wave cosine, 8.24 fixed point */
extern float g_fixed24_scale;           /**< DOS 0x101cac: 2^-24, the scale of g_cos_table */
extern float g_matrix[12];              /**< DOS 0x211e34: the current transform: 3x3 rotation rows, then the translation (m[9..11]) */
extern float g_matrix_stack[32][12];    /**< DOS 0x211834: matrix_push/matrix_pop stack */
extern int g_matrix_depth;              /**< DOS 0x16cacc: entries on g_matrix_stack */


void sttng3d_debug_enter_stub(void);                       /**< DOS 0x9a767 */
void sttng3d_mono_print_wrapper(const char *s);  /**< DOS 0x9a744 */
int bios_key_wait(void);                         /**< DOS 0x9a660 */
void sttng3d_debug_leave_stub(void);                        /**< DOS 0x9a778 */
void help_fatal_exit(void);                           /**< DOS 0x9a6a0 */

/** @brief Clamp a double to -1..1 before asin/acos. */
#define CLAMP1(x) if ((x) < -1.0) (x) = -1.0; else if (1.0 < (x)) (x) = 1.0

/** @brief Rotation matrix for a view along a direction: pitch from asin of its y, heading from its x and z,
 *  then matrix_from_dir_up with the heading-and-pitch matrix's own up vector (no roll).
 *  @param dir direction (any length)
 *  @param out 3x3 matrix
 *  @note DOS VA 0xb77d0 [asm]. */
void matrix_from_dir(float *dir, float *out)
{
    int a;
    int b;
    int pitch;
    double r;
    double k;
    double c;
    float v[3];
    float up[3];
    float d[3];
    float spare[3];
    float m[9];

    c = 1.0 / sqrt(dir[1] * dir[1] + dir[0] * dir[0] + dir[2] * dir[2]);
    d[0] = dir[0] * c;
    d[1] = dir[1] * c;
    d[2] = dir[2] * c;
    c = asin(-d[1]);
    pitch = (int)(c * 2607.594588);
    c = cos(c);
    k = 2607.594588;
    if (c != 0.0) {
        r = d[2] / c;
        CLAMP1(r);
        a = acos(r) * k;
        r = d[0] / c;
        CLAMP1(r);
        r = asin(r);
        b = r * k;
    } else {
        b = 0;
        a = 0;
    }
    if (a < 0)
        a = 0x2000 - b;
    else if (b < 0)
        a = -a;
    euler_to_matrix(a, pitch, 0, m);
    v[0] = 0.0f;
    v[1] = 1.0f;
    v[2] = 0.0f;
    vec_mul_matrix(up, v, m);
    matrix_from_dir_up(d, up, out);
}

/** @brief The three 14-bit angles of a rotation matrix, the inverse of euler_to_matrix_zxy's product (each angle comes
 *  back negated).  A zero cos(b) (looking straight up or down) gives a = c = 0.
 *  @note DOS VA 0xb79a8 [asm]. */
void matrix_to_euler(float *m, int *a, int *b, int *c)
{
    int c1;
    int a1;
    int s1;
    int s2;
    double r1;
    double r2;
    double t;
    double k;

    t = asin(m[5]);
    *b = (int)(t * -2607.594588);
    t = cos(t);
    k = 2607.594588;
    if (t != 0.0) {
        t = 1.0 / t;
        r1 = m[8] * t;
        CLAMP1(r1);
        a1 = acos(r1) * k;
        r1 = -m[2] * t;
        CLAMP1(r1);
        r1 = asin(r1);
        s1 = r1 * k;
        if (a1 < 0)
            a1 = 0x2000 - s1;
        else if (s1 < 0)
            a1 = -a1;
        *a = -a1;
        r2 = m[4] * t;
        CLAMP1(r2);
        c1 = acos(r2) * k;
        r2 = -m[3] * t;
        CLAMP1(r2);
        r2 = asin(r2);
        s2 = r2 * k;
        if (c1 < 0)
            c1 = 0x2000 - s2;
        else if (s2 < 0)
            c1 = -c1;
        *c = -c1;
    } else {
        *c = 0;
        *a = *c;
    }
}

/** @brief Rotation matrix looking along dir with up as near to up as it can be: first a matrix whose third row is dir
 *  (rotated about x, then y), then a roll about its z that brings up into its y axis.
 *  @note DOS VA 0xb7bf0 [asm]. */
void matrix_from_dir_up(float *dir, float *up, float *out)
{
    double n;
    double y;
    double spare;
    double len;
    double x;
    float s, c;
    float r[9];

    len = sqrt(dir[1] * dir[1] + dir[2] * dir[2]);
    if (len != 0.0) {
        s = dir[1] / len;
        c = dir[2] / len;
        r[0] = len;
        r[1] = 0.0f;
        r[2] = dir[0];
        r[3] = -dir[0] * s;
        r[4] = c;
        r[5] = dir[1];
        r[6] = -dir[0] * c;
        r[7] = -s;
        r[8] = dir[2];
    } else {
        r[0] = 0.0f;
        r[1] = 0.0f;
        r[2] = dir[0];
        r[3] = 0.0f;
        r[4] = 1.0f;
        r[5] = 0.0f;
        r[6] = -r[2];
        r[7] = 0.0f;
        r[8] = 0.0f;
    }
    x = up[1] * r[3] + up[0] * r[0] + up[2] * r[6];
    y = up[1] * r[4] + up[0] * r[1] + up[2] * r[7];
    n = sqrt(x * x + y * y);
    if (n != 0.0) {
        x /= n;
        y /= n;
    }
    out[0] = r[0] * y - r[1] * x;
    out[1] = r[0] * x + r[1] * y;
    out[2] = r[2];
    out[3] = r[3] * y - r[4] * x;
    out[4] = r[3] * x + r[4] * y;
    out[5] = r[5];
    out[6] = r[6] * y - r[7] * x;
    out[7] = r[6] * x + r[7] * y;
    out[8] = r[8];
}

/** @brief Convert a 14-bit angle to radians.  @note DOS VA 0xb7ee8 [asm]. */
float angle_to_radians(int a)
{
    return a * 0.000383495197; /* 2 pi / 0x4000 */
}

/** @brief Convert a 14-bit angle to degrees.  @note DOS VA 0xb7f00 [asm]. */
float angle_to_degrees(int a)
{
    return a * 0.02197265625; /* 360 / 0x4000 */
}

/** @brief arctan of y/x for 0 <= y, x, as an angle 0..0x1000.
 *  A rational approximation of atan on 0..1: t = 0x4000 * ratio, atan = (t + (0x4000 - t) * t / 0xb400) / 8.
 *  @note DOS VA 0xb7f60 [asm]. */
int atan_ratio(float y, float x)
{
    int t;

    if (y < x) {
        t = (int)(y * 16384.0f / x);
        t = t + (0x4000 - t) * t / 0xb400;
        t >>= 3;
    } else {
        t = (int)(x * 16384.0f / y);
        t = t + (0x4000 - t) * t / 0xb400;
        t = 0x1000 - (t >> 3);
    }
    return t;
}

/** @brief Sine and cosine of a 14-bit angle from the quarter-wave table.
 *  @param s receives sin(a)
 *  @param c receives cos(a)
 *  @note DOS VA 0xb8004 [asm]. */
void sin_cos(float *s, float *c, int a)
{
    int i;
    int v[2];  /* [0] sine, [1] cosine (8.24) */

    i = a & 0x3fff;
    if (i & 0x1000) {
        if (i & 0x2000) {
            v[0] = -g_cos_table[i - 0x3000];
            v[1] = g_cos_table[0x4000 - i];
        } else {
            v[0] = g_cos_table[i - 0x1000];
            v[1] = -g_cos_table[0x2000 - i];
        }
    } else {
        if (i & 0x2000) {
            v[0] = -g_cos_table[0x3000 - i];
            v[1] = -g_cos_table[i - 0x2000];
        } else {
            v[0] = g_cos_table[0x1000 - i];
            v[1] = g_cos_table[i];
        }
    }
    *s = v[0] * g_fixed24_scale;
    *c = v[1] * g_fixed24_scale;
}

/** @brief atan2 as a 14-bit angle: 0 along +x, 0x1000 along +y.
 *  @note DOS VA 0xb80bc [asm].  Zero tests compare the float bits without the sign (`x == 0.0f`). */
int angle_atan2(float y, float x)
{
    int neg_y, neg_x, a, r;

    if (y == 0.0f) {
        if (x < 0.0f)
            return 0x2000;
        return 0;
    }
    if (x == 0.0f) {
        if (y < 0.0f)
            return 0x3000;
        return 0x1000;
    }
    if (y < 0.0f) {
        y = -y;
        neg_y = 1;
    } else {
        neg_y = 0;
    }
    if (x < 0.0f) {
        x = -x;
        neg_x = 1;
    } else {
        neg_x = 0;
    }
    a = atan_ratio(y, x);
    r = a;
    if (a == 0) {
        if (neg_x)
            return 0x2000;
        return a;
    }
    if (neg_y) {
        if (neg_x)
            r = a + 0x2000;
        else
            r = 0x4000 - a;
    } else if (neg_x) {
        r = 0x2000 - a;
    }
    return r;
}

/** @brief Distance between two points.  @note DOS VA 0xb81ec [asm]. */
float vec_distance(float *a, float *b)
{
    double dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2];

    return sqrt(dx * dx + dy * dy + dz * dz);
}

/** @brief Length of a vector.  @note DOS VA 0xb8228 [asm]. */
float vec_length(float *v)
{
    return sqrt(v[1] * v[1] + v[0] * v[0] + v[2] * v[2]);
}

/** @brief Unit vector of v; a zero vector is copied unchanged.  @note DOS VA 0xb8250 [asm]: the length is kept in double. */
void vec_normalize(float *v, float *out)
{
    double len = sqrt(v[1] * v[1] + v[0] * v[0] + v[2] * v[2]);

    if (len != 0.0) {
        len = 1.0 / len;
        out[0] = v[0] * len;
        out[1] = v[1] * len;
        out[2] = v[2] * len;
    } else {
        out[0] = v[0];
        out[1] = v[1];
        out[2] = v[2];
    }
}

/** @brief Rotation matrix from three angles (the order of the camera and the objects).
 *  @note DOS VA 0xb82c0 [asm]: the sines and cosines of the first two angles are kept in doubles. */
void euler_to_matrix(unsigned a, unsigned b, unsigned c, float *m)
{
    float s, co;
    double sa, ca, sb, cb, sc, cc;

    sin_cos(&s, &co, a);
    sa = s;
    ca = co;
    sin_cos(&s, &co, b);
    sb = s;
    cb = co;
    sin_cos(&s, &co, c);
    sc = s;
    cc = co;
    m[0] = ca * cc + sb * sa * sc;
    m[1] = cb * sc;
    m[2] = sb * ca * sc - sa * cc;
    m[3] = sb * sa * cc - ca * sc;
    m[4] = cb * cc;
    m[5] = sa * sc + sb * ca * cc;
    m[6] = cb * sa;
    m[7] = -sb;
    m[8] = cb * ca;
}

/** @brief The camera's rotation matrix: the inverse rotation of euler_to_matrix (each angle negated, the product taken in the
 *  opposite order), so that world points times it land in camera space.
 *  @note DOS VA 0xb83b8 [asm]. */
void euler_to_matrix_zxy(unsigned a, unsigned b, unsigned c, float *m)
{
    float co, s;
    double sa, ca, sb, cb, sc, cc;

    sin_cos(&s, &co, -a);
    sa = s;
    ca = co;
    sin_cos(&s, &co, -b);
    sb = s;
    cb = co;
    sin_cos(&s, &co, -c);
    sc = s;
    cc = co;
    m[0] = ca * cc - sb * sa * sc;
    m[1] = ca * sc + sb * sa * cc;
    m[2] = -(cb * sa);
    m[3] = -(cb * sc);
    m[4] = cb * cc;
    m[5] = sb;
    m[6] = sa * cc + sb * ca * sc;
    m[7] = sa * sc - sb * ca * cc;
    m[8] = cb * ca;
}

/** @brief out = v * m (row vector times a 3x3 matrix).  @note DOS VA 0xb84b8 [asm]. */
void vec_mul_matrix(float *out, float *v, float *m)
{
    out[0] = v[1] * m[3] + v[0] * m[0] + v[2] * m[6];
    out[1] = v[1] * m[4] + v[0] * m[1] + v[2] * m[7];
    out[2] = v[1] * m[5] + v[0] * m[2] + v[2] * m[8];
}

/** @brief out = a * b (3x3 matrices, row-major).  @note DOS VA 0xb8510 [asm]. */
void mat_mul(float *out, float *a, float *b)
{
    out[0] = a[0] * b[0] + a[1] * b[3] + a[2] * b[6];
    out[1] = a[0] * b[1] + a[1] * b[4] + a[2] * b[7];
    out[2] = a[0] * b[2] + a[1] * b[5] + a[2] * b[8];
    out[3] = a[3] * b[0] + a[4] * b[3] + a[5] * b[6];
    out[4] = a[3] * b[1] + a[4] * b[4] + a[5] * b[7];
    out[5] = a[3] * b[2] + a[4] * b[5] + a[5] * b[8];
    out[6] = a[6] * b[0] + a[7] * b[3] + a[8] * b[6];
    out[7] = a[6] * b[1] + a[7] * b[4] + a[8] * b[7];
    out[8] = a[6] * b[2] + a[7] * b[5] + a[8] * b[8];
}

/** @brief Sign of the dot product of two vectors: -1, 0 or 1 (facing tests).  @note DOS VA 0xb884c [asm]: the sum is kept in double. */
int vec_dot_sign(float *a, float *b)
{
    double d = a[1] * b[1] + a[0] * b[0] + a[2] * b[2];

    if (d < 0.0)
        return -1;
    if (d != 0.0)
        return 1;
    return 0;
}

/** @brief out[i] = in[i] * m for n vectors (row vector times a 3x3 matrix).  @note DOS VA 0xb88a8 [asm]: its loop exit is the
 *  epilogue of vec_dot_sign (the compiler shares it), so the two must stay together in this order. */
void vec_mul_matrix_n(float *out, float *in, float *m, int n)
{
    while (n-- != 0) {
        out[0] = in[1] * m[3] + in[0] * m[0] + in[2] * m[6];
        out[1] = in[1] * m[4] + in[0] * m[1] + in[2] * m[7];
        out[2] = in[1] * m[5] + in[0] * m[2] + in[2] * m[8];
        out += 3;
        in += 3;
    }
}

/** @brief Copy the current transform out (12 floats).  @note DOS VA 0xb8910 [asm]. */
void matrix_get(float *m)
{
    memcpy(m, g_matrix, sizeof(g_matrix));
}

/** @brief Replace the current transform.  @note DOS VA 0xb8934 [asm]. */
void matrix_load(float *m)
{
    memcpy(g_matrix, m, sizeof(g_matrix));
}

/** @brief Push the current transform.  32 levels; on overflow the original prints an error and quits.
 *  @note DOS VA 0xb8958 [asm]. */
void matrix_push(void)
{
    if (g_matrix_depth >= 32) {
        sttng3d_debug_enter_stub();
        sttng3d_mono_print_wrapper("Matrix Stack is overflow! Program is terminated...\n");
        sttng3d_mono_print_wrapper("\nPress any key to continue...\n");
        bios_key_wait();
        sttng3d_mono_print_wrapper("\nProgram is terminated!\n");
        sttng3d_debug_leave_stub();
        help_fatal_exit();
    }
    memcpy(g_matrix_stack[g_matrix_depth], g_matrix, sizeof(g_matrix));
    g_matrix_depth++;
}

/** @brief Pop the transform pushed last; nothing when the stack is empty.  @note DOS VA 0xb89dc [asm]. */
void matrix_pop(void)
{
    if (g_matrix_depth != 0) {
        g_matrix_depth--;
        memcpy(g_matrix, g_matrix_stack[g_matrix_depth], sizeof(g_matrix));
    }
}

/** @brief out[i] = in[i] * current transform (rotation and translation) for n points.
 *  @note DOS VA 0xb8a24 [asm]: its loop exit is matrix_pop's epilogue. */
void transform_points(float *out, float *in, int n)
{
    while (n-- != 0) {
        out[0] = in[1] * g_matrix[3] + in[0] * g_matrix[0] + in[2] * g_matrix[6] + g_matrix[9];
        out[1] = in[1] * g_matrix[4] + in[0] * g_matrix[1] + in[2] * g_matrix[7] + g_matrix[10];
        out[2] = in[1] * g_matrix[5] + in[0] * g_matrix[2] + in[2] * g_matrix[8] + g_matrix[11];
        out += 3;
        in += 3;
    }
}

/** @brief out = in * current transform for one point.  @note DOS VA 0xb8ab8 [asm]. */
void transform_point(float *out, float *in)
{
    out[0] = in[1] * g_matrix[3] + in[0] * g_matrix[0] + in[2] * g_matrix[6] + g_matrix[9];
    out[1] = in[1] * g_matrix[4] + in[0] * g_matrix[1] + in[2] * g_matrix[7] + g_matrix[10];
    out[2] = in[1] * g_matrix[5] + in[0] * g_matrix[2] + in[2] * g_matrix[8] + g_matrix[11];
}

/** @brief Reset the current transform to the identity.  @note DOS VA 0xb8ddc [asm]. */
void matrix_identity(void)
{
    g_matrix[0] = g_matrix[4] = g_matrix[8] = 1.0f;
    g_matrix[1] = g_matrix[2] = g_matrix[3] = g_matrix[5] = g_matrix[6] = g_matrix[7] = g_matrix[9] = g_matrix[10] = g_matrix[11] = 0.0f;
}

/** @brief Add (x, y, z) to the translation.  @note DOS VA 0xb8e30 [asm]. */
void matrix_translate(float x, float y, float z)
{
    g_matrix[9] += x;
    g_matrix[10] += y;
    g_matrix[11] += z;
}

/** @brief Scale the transform's x, y and z columns (rotation and translation).  @note DOS VA 0xb8e64 [asm]. */
void matrix_scale(float x, float y, float z)
{
    g_matrix[0] *= x;
    g_matrix[3] *= x;
    g_matrix[6] *= x;
    g_matrix[9] *= x;
    g_matrix[1] *= y;
    g_matrix[4] *= y;
    g_matrix[7] *= y;
    g_matrix[10] *= y;
    g_matrix[2] *= z;
    g_matrix[5] *= z;
    g_matrix[8] *= z;
    g_matrix[11] *= z;
}

/** Components of a rotation axis that are not zero. */
enum { AXIS_X = 1, AXIS_Y = 2, AXIS_Z = 4 };

/** @brief Rotate the current transform by `angle` about the axis (x, y, z): directly for a coordinate axis, otherwise by turning
 *  the axis onto z (rotate_x / rotate_y), rotating about z and turning back.
 *  @note DOS VA 0xb8f30 [asm]; its 7-entry jump table sits just before it (0xb8f14).  Zero tests compare the float bits. */
void rotate_axis(int angle, float x, float y, float z)
{
    int axes;
    float s, c, xx, yy, zz, a, b;
    double inv, p, q, r;

    axes = 0;
    if (x != 0.0f)
        axes = 1;
    if (y != 0.0f)
        axes |= 2;
    if (z != 0.0f)
        axes |= 4;
    sin_cos(&s, &c, angle);
    yy = y * y;
    xx = x * x;
    zz = z * z;
    switch (axes) {
    case AXIS_X:
        rotate_x(c, s);
        return;
    case AXIS_Y:
        rotate_y(c, s);
        return;
    case AXIS_Z:
        rotate_z(c, s);
        return;
    case AXIS_X | AXIS_Y:
        inv = 1.0 / sqrt(yy + xx);
        p = x * inv;
        q = y * inv;
        rotate_x(0.0f, 1.0f);
        a = q;
        rotate_y(a, -p);
        rotate_z(c, s);
        rotate_y(a, p);
        rotate_x(0.0f, -1.0f);
        return;
    case AXIS_X | AXIS_Z:
        inv = 1.0 / sqrt(zz + xx);
        p = x * inv;
        a = z * inv;
        rotate_y(a, -p);
        rotate_z(c, s);
        rotate_y(a, p);
        return;
    case AXIS_Y | AXIS_Z:
        inv = 1.0 / sqrt(zz + yy);
        r = y * inv;
        a = z * inv;
        rotate_x(a, r);
        rotate_z(c, s);
        rotate_x(a, -r);
        return;
    case AXIS_X | AXIS_Y | AXIS_Z:
        {
            double yz = sqrt(zz + yy), len = sqrt(xx + (zz + yy));

            r = y * (1.0 / yz);
            b = z * (1.0 / yz);
            p = x * (1.0 / len);
            q = yz * (1.0 / len);
        }
        rotate_x(b, r);
        a = q;
        rotate_y(a, -p);
        rotate_z(c, s);
        rotate_y(a, p);
        rotate_x(b, -r);
        return;
    }
}

/** @brief Rotate the current transform about x by the angle with cosine c and sine s: each row's (y, z) becomes
 *  (y c - z s, z c + y s).  @note DOS VA 0xb922c [asm]. */
void rotate_x(float c, float s)
{
    double t;

    t = g_matrix[1];
    g_matrix[1] = t * c - g_matrix[2] * s;
    g_matrix[2] = g_matrix[2] * c + t * s;
    t = g_matrix[4];
    g_matrix[4] = t * c - g_matrix[5] * s;
    g_matrix[5] = g_matrix[5] * c + t * s;
    t = g_matrix[7];
    g_matrix[7] = t * c - g_matrix[8] * s;
    g_matrix[8] = g_matrix[8] * c + t * s;
    t = g_matrix[10];
    g_matrix[10] = t * c - g_matrix[11] * s;
    g_matrix[11] = g_matrix[11] * c + t * s;
}

/** @brief Rotate the current transform about y: each row's (x, z) becomes (x c + z s, z c - x s).  @note DOS VA 0xb9304 [asm]. */
void rotate_y(float c, float s)
{
    double t;

    t = g_matrix[0];
    g_matrix[0] = t * c + g_matrix[2] * s;
    g_matrix[2] = g_matrix[2] * c + -t * s;
    t = g_matrix[3];
    g_matrix[3] = t * c + g_matrix[5] * s;
    g_matrix[5] = g_matrix[5] * c + -t * s;
    t = g_matrix[6];
    g_matrix[6] = t * c + g_matrix[8] * s;
    g_matrix[8] = g_matrix[8] * c + -t * s;
    t = g_matrix[9];
    g_matrix[9] = t * c + g_matrix[11] * s;
    g_matrix[11] = g_matrix[11] * c + -t * s;
}

/** @brief Rotate the current transform about z: each row's (x, y) becomes (x c - y s, y c + x s).  @note DOS VA 0xb93f0 [asm]. */
void rotate_z(float c, float s)
{
    double t;

    t = g_matrix[0];
    g_matrix[0] = t * c - g_matrix[1] * s;
    g_matrix[1] = g_matrix[1] * c + t * s;
    t = g_matrix[3];
    g_matrix[3] = t * c - g_matrix[4] * s;
    g_matrix[4] = g_matrix[4] * c + t * s;
    t = g_matrix[6];
    g_matrix[6] = t * c - g_matrix[7] * s;
    g_matrix[7] = g_matrix[7] * c + t * s;
    t = g_matrix[9];
    g_matrix[9] = t * c - g_matrix[10] * s;
    g_matrix[10] = g_matrix[10] * c + t * s;
}
