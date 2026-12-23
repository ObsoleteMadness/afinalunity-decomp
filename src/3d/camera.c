/** @file camera.c
 *  @brief 3D renderer (lib3d): the camera's angles, position and rotation matrix.
 *  @compile optimised
 *
 *  DOS VA 0xb94d0-0xb9b7a, its own object module (the original zero-fills from 0xb9b7a to the next object at 0xb9b80): rotate_z (trek/3d/math3d.c) ends at 0xb94c7 and the original fills to
 *  0xb94d0 with zeros, the padding between objects, where functions inside one object are padded with `lea eax,[eax]`.
 *  Watcom 10.0a `-5s -oneatx -s`, C.
 *
 *  The camera keeps its position as (x, -z, y) of the game's world coordinates (camera_set_position) [asm].
 *
 *  The viewport [asm]: g_view_x0..g_view_y1 is the clip rectangle on the screen (inclusive; the width is rounded down to
 *  16 pixels, the height to 4), g_view_cx/cy the screen point the view axis passes through.  viewport_update derives the
 *  render buffer from it: at g_render_scale 0 the renderer draws straight into the screen (offset 0, the screen pitch);
 *  at 1 or 2 it draws a half-size picture (half width and height, the centre halved) at the clip rectangle's screen
 *  offset, scale 1 skipping every other line (twice the pitch).  camera_set_fov then derives the projection scale and
 *  the view frustum's edges at unit depth from the field of view (a 14-bit angle). */

#include <math.h>

#include "math3d.h"

extern float g_view_matrix[9];          /**< DOS 0x211e94: camera rotation matrix */
extern float g_camera_pos[3];           /**< DOS 0x211f2c: camera position, renderer axes (x, -z, y) */
extern unsigned g_camera_angle_x;       /**< DOS 0x211f1c: camera angle about x (pitch) [inf] */
extern unsigned g_camera_angle_z;       /**< DOS 0x211f24: camera angle, third argument [inf] */
extern unsigned g_camera_angle_y;       /**< DOS 0x211f28: camera angle, second argument [inf] */
extern double g_screen_aspect;          /**< DOS 0x2114b0: pixel aspect; above 1 scales the projection's y, below 1 its x */
extern int g_screen_bpp;                /**< DOS 0x2114b8: bytes per pixel of the screen */
extern int g_screen_pitch;              /**< DOS 0x2114c0: bytes per screen line */
extern int g_canvas_width;              /**< DOS 0x2114c4 */
extern int g_canvas_height;             /**< DOS 0x2114c8 */
extern int g_render_scale;              /**< DOS 0x16cad0: 0 full size, 1 half size on every other line, 2 half size */
extern int g_view_x0;                   /**< DOS 0x211f10: clip rectangle on the screen, inclusive */
extern int g_view_x1;                   /**< DOS 0x211f0c */
extern int g_view_y0;                   /**< DOS 0x211f08 */
extern int g_view_y1;                   /**< DOS 0x211ef8 */
extern int g_view_cx;                   /**< DOS 0x211f20: screen x of the view axis */
extern int g_view_cy;                   /**< DOS 0x211ee4: screen y of the view axis */
extern int g_rb_x0;                     /**< DOS 0x211efc: render-buffer clip rectangle, x1/y1 exclusive */
extern int g_rb_x1;                     /**< DOS 0x211ee0 */
extern int g_rb_y0;                     /**< DOS 0x211f18 */
extern int g_rb_y1;                     /**< DOS 0x211edc */
extern int g_rb_cx;                     /**< DOS 0x211ecc: render-buffer x of the view axis */
extern int g_rb_cy;                     /**< DOS 0x211ec8 */
extern int g_rb_offset;                 /**< DOS 0x211ed8: byte offset of the render buffer in the screen */
extern int g_rb_pitch;                  /**< DOS 0x211f14: bytes per render-buffer line */
extern int g_rb_width;                  /**< DOS 0x211eec */
extern int g_rb_height;                 /**< DOS 0x211ee8 */
extern int g_rb_size;                   /**< DOS 0x211ef0: width * height */
extern int g_rb_size2;                  /**< DOS 0x211ec4: width * height again [inf: a second user] */
extern int g_rb_width2;                 /**< DOS 0x211ed4: the width again */
extern int g_fov;                       /**< DOS 0x211ef4: field of view, 14-bit angle */
extern double g_proj_x;                 /**< DOS 0x211e7c: projection scale, x (render pixels at unit depth) */
extern double g_proj_y;                 /**< DOS 0x211e74: projection scale, y */
extern int g_proj_x_fixed;              /**< DOS 0x211f04: g_proj_x * 65536 */
extern int g_fov_scale;                 /**< DOS 0x211ed0: 2 g_proj_x tan(fov/2) / fov * 4096 [inf: a level-of-detail scale] */
extern int g_fov_scale2;                /**< DOS 0x211f00: twice g_fov_scale */
extern double g_frustum_left;           /**< DOS 0x211e6c: (g_rb_x0 - g_rb_cx) / g_proj_x, the frustum's left edge at unit depth */
extern double g_frustum_right;          /**< DOS 0x211e64: (g_rb_x1 - g_rb_cx) / g_proj_x */
extern double g_frustum_top;            /**< DOS 0x211e84: (g_rb_y0 - g_rb_cy) / g_proj_x */
extern double g_frustum_bottom;         /**< DOS 0x211e8c: (g_rb_y1 - g_rb_cy) / g_proj_x */

/** @brief The camera rotation matrix.  @note DOS VA 0xb94d0 [asm]. */
float *camera_matrix(void)
{
    return g_view_matrix;
}

/** @brief Set the camera angles without rebuilding the matrix.  @note DOS VA 0xb94d8 [asm]. */
void camera_set_angles_only(unsigned x, unsigned y, unsigned z)
{
    g_camera_angle_x = x & ANGLE_MASK;
    g_camera_angle_y = y & ANGLE_MASK;
    g_camera_angle_z = z & ANGLE_MASK;
}

/** @brief Fit the clip rectangle to 16 x 4 pixels and derive the render buffer from it (see the file comment).
 *  @note DOS VA 0xb9504 [asm]. */
void viewport_update(void)
{
    int height;
    int x1;
    int w;
    int h;
    int width;

    w = (g_view_x1 - g_view_x0 + 1) & ~15;
    g_view_x1 = g_view_x0 + w - 1;
    h = (g_view_y1 - g_view_y0 + 1) & ~3;
    g_view_y1 = g_view_y0 + h - 1;
    if (g_render_scale != 0) {
        g_rb_x0 = 0;
        h >>= 1;
        g_rb_y0 = 0;
        g_rb_y1 = h - 1;
        w >>= 1;
        x1 = w - 1;
        width = w;
        height = h;
        g_rb_cx = (g_view_cx - g_view_x0) >> 1;
        g_rb_cy = (g_view_cy - g_view_y0) >> 1;
        if (g_render_scale == 1)
            g_rb_pitch = g_screen_pitch * 2;
        else
            g_rb_pitch = g_screen_pitch;
        g_rb_offset = g_view_y0 * g_screen_pitch + g_view_x0 * g_screen_bpp;
    } else {
        x1 = g_view_x1;
        width = g_canvas_width;
        g_rb_y0 = g_view_y0;
        g_rb_cy = g_view_cy;
        height = g_canvas_height;
        g_rb_pitch = g_screen_pitch;
        g_rb_y1 = g_view_y1;
        g_rb_x0 = g_view_x0;
        g_rb_offset = 0;
        g_rb_cx = g_view_cx;
    }
    x1++;
    g_rb_height = height;
    g_rb_x1 = x1;
    g_rb_size = height * width;
    g_rb_width2 = width;
    g_rb_width = width;
    g_rb_size2 = width * height;
    g_rb_y1++;
}

/** @brief Set the render scale (0 full, 1 half on every other line, 2 half) and rebuild the viewport and projection.
 *  @note DOS VA 0xb966c [asm]. */
void camera_set_scale(int scale)
{
    g_render_scale = scale;
    viewport_update();
    camera_set_fov(g_fov);
}

/** @brief The camera position in world axes.  @note DOS VA 0xb968c [asm]. */
void camera_get_position(float *p)
{
    p[0] = g_camera_pos[0];
    p[1] = g_camera_pos[2];
    p[2] = -g_camera_pos[1];
}

/** @brief Set the camera position from world axes; kept as (x, -z, y).  @note DOS VA 0xb96b0 [asm]. */
void camera_set_position(float *p)
{
    g_camera_pos[0] = p[0];
    g_camera_pos[1] = -p[2];
    g_camera_pos[2] = p[1];
}

/** @brief Set the camera angles and rebuild g_view_matrix.  @note DOS VA 0xb96f8 [asm]. */
void camera_set_angles(unsigned x, unsigned y, unsigned z)
{
    g_camera_angle_x = x & ANGLE_MASK;
    g_camera_angle_y = y & ANGLE_MASK;
    g_camera_angle_z = z & ANGLE_MASK;
    euler_to_matrix_zxy(x, y, z, g_view_matrix);
}

/** @brief Set the viewport from fractions of the screen (x0, y0 inclusive, x1, y1 exclusive; cx, cy the view axis)
 *  and the field of view.  @note DOS VA 0xb9744 [asm]. */
void viewport_set(float x0, float y0, float x1, float y1, float cx, float cy, int fov)
{
    g_view_x0 = x0 * g_canvas_width;
    g_view_x1 = (int)(x1 * g_canvas_width) - 1;
    g_view_y0 = y0 * g_canvas_height;
    g_view_y1 = (int)(y1 * g_canvas_height) - 1;
    g_view_cy = cy * g_canvas_height;
    g_view_cx = cx * g_canvas_width;
    viewport_update();
    camera_set_fov(fov);
}

/** @brief The viewport as fractions of the screen, the inverse of viewport_set.  @note DOS VA 0xb97dc [asm]. */
void viewport_get(float *x0, float *y0, float *x1, float *y1, float *cx, float *cy)
{
    *x0 = g_view_x0 * (1.0f / g_canvas_width);
    *x1 = (g_view_x1 + 1) * (1.0f / g_canvas_width);
    *y0 = g_view_y0 * (1.0f / g_canvas_height);
    *y1 = (g_view_y1 + 1) * (1.0f / g_canvas_height);
    *cx = g_view_cx * (1.0f / g_canvas_width);
    *cy = g_view_cy * (1.0f / g_canvas_height);
}

/** @brief viewport_set without changing the field of view.  @note DOS VA 0xb9860 [asm]. */
void viewport_set_frac(float x0, float y0, float x1, float y1, float cx, float cy)
{
    g_view_x0 = x0 * g_canvas_width;
    g_view_x1 = (int)(x1 * g_canvas_width) - 1;
    g_view_y0 = y0 * g_canvas_height;
    g_view_y1 = (int)(y1 * g_canvas_height) - 1;
    g_view_cy = cy * g_canvas_height;
    g_view_cx = cx * g_canvas_width;
    viewport_update();
}

/** @brief The viewport in screen pixels (inclusive).  @note DOS VA 0xb98e8 [asm]. */
void viewport_get_rect(int *x0, int *y0, int *x1, int *y1, int *cx, int *cy)
{
    *x0 = g_view_x0;
    *x1 = g_view_x1;
    *y0 = g_view_y0;
    *y1 = g_view_y1;
    *cx = g_view_cx;
    *cy = g_view_cy;
}

/** @brief Set the viewport in screen pixels (inclusive), clipped to the screen and put in order.
 *  @note DOS VA 0xb992c [asm]. */
void viewport_set_rect(int x0, int y0, int x1, int y1, int cx, int cy)
{
    int t;

    g_view_cx = cx;
    g_view_y1 = y1;
    g_view_x1 = x1;
    g_view_y0 = y0;
    g_view_cy = cy;
    g_view_x0 = x0;
    if (g_view_x0 < 0)
        g_view_x0 = 0;
    if (g_view_x1 >= g_canvas_width)
        g_view_x1 = g_canvas_width - 1;
    if (0 > g_view_y0)
        g_view_y0 = 0;
    if (g_view_y1 >= g_canvas_height)
        g_view_y1 = g_canvas_height - 1;
    if (g_view_x0 > g_view_x1) {
        t = g_view_x0;
        g_view_x0 = g_view_x1;
        g_view_x1 = t;
    }
    if (g_view_y0 > g_view_y1) {
        t = g_view_y0;
        g_view_y0 = g_view_y1;
        g_view_y1 = t;
    }
    viewport_update();
}

/** @brief Set the field of view (a 14-bit angle across the render buffer's width) and derive the projection scales and the
 *  frustum edges at unit depth.  @note DOS VA 0xb99b4 [asm]. */
void camera_set_fov(int fov)
{
    double scale;
    int top;
    double t;
    int left;
    int bottom;
    int right;

    g_fov = fov;
    left = (g_rb_x1 - g_rb_x0 + 1) >> 1;  /* half the width */
    t = tan(angle_to_radians(fov >> 1));
    scale = left / t;
    if (g_screen_aspect > 1.0) {
        g_proj_x = scale;
        g_proj_y = g_screen_aspect * scale;
    } else if (g_screen_aspect < 1.0) {
        g_proj_y = scale;
        g_proj_x = scale / g_screen_aspect;
    } else {
        g_proj_x = scale;
        g_proj_y = scale;
    }
    g_proj_x_fixed = (int)(g_proj_x * 65536.0);
    t = g_proj_x * 2.0 * t / fov;
    g_fov_scale = (int)(t * 4096.0);
    g_fov_scale2 = g_fov_scale * 2;
    scale = 1.0 / scale;
    left = g_rb_x0 - g_rb_cx;
    right = g_rb_x1 - g_rb_cx + 1;
    g_frustum_left = left;
    g_frustum_right = right;
    top = g_rb_y0 - g_rb_cy;
    g_frustum_top = top;
    bottom = g_rb_y1 - g_rb_cy + 1;
    g_frustum_bottom = bottom;
    g_frustum_left *= scale;
    g_frustum_top *= scale;
    g_frustum_bottom *= scale;
    g_frustum_right *= scale;
}

/** @brief The field of view.  @note DOS VA 0xb9b74 [asm]. */
int camera_get_fov(void)
{
    return g_fov;
}

/* ---- the globals that this module owns ---- */
double g_frustum_right;
double g_frustum_left;
double g_proj_y;
double g_proj_x;
double g_frustum_top;
double g_frustum_bottom;
float g_view_matrix[9];
int g_rb_size2;
int g_rb_cy;
int g_rb_cx;
int g_fov_scale;
int g_rb_width2;
int g_rb_offset;
int g_rb_y1;
int g_rb_x1;
int g_view_cy;
int g_rb_height;
int g_rb_width;
int g_rb_size;
int g_fov;
int g_view_y1;
int g_rb_x0;
int g_fov_scale2;
int g_proj_x_fixed;
int g_view_y0;
int g_view_x1;
int g_view_x0;
int g_rb_pitch;
int g_rb_y0;
unsigned g_camera_angle_x;
int g_view_cx;
unsigned g_camera_angle_z;
unsigned g_camera_angle_y;
float g_camera_pos[3];
