/** @file math3d.h
 *  @brief The 3D renderer's math layer and camera (trek/3d/math3d.c, DOS VA 0xb77d0-0xb94c7; trek/3d/camera.c, 0xb94d0-0xb9b7a): 14-bit angles, the quarter-wave
 *  sine table, vectors, 3x3 matrices, the current transform g_matrix with its 32-deep stack, and the camera.
 *  Angles are 14-bit (0x4000 = 360 degrees). The current transform is 12 floats: three rows then the translation. */
#ifndef MATH3D_H
#define MATH3D_H

/** Angles: a full turn is 0x4000. */
#define ANGLE_MASK          0x3fff
#define ANGLE_QUARTER       0x1000
#define ANGLE_HALF          0x2000
#define ANGLE_THREE_QUARTER 0x3000

#ifdef __cplusplus
extern "C" {
#endif

void matrix_from_dir(float *dir, float *out);
void matrix_to_euler(float *m, int *a, int *b, int *c);
void matrix_from_dir_up(float *dir, float *up, float *out);
float angle_to_radians(int a);
float angle_to_degrees(int a);
int atan_ratio(float y, float x);
void sin_cos(float *s, float *c, int a);
int angle_atan2(float y, float x);
float vec_distance(float *a, float *b);
float vec_length(float *v);
void vec_normalize(float *v, float *out);
void euler_to_matrix(unsigned a, unsigned b, unsigned c, float *m);
void euler_to_matrix_zxy(unsigned a, unsigned b, unsigned c, float *m);
void vec_mul_matrix(float *out, float *v, float *m);
void mat_mul(float *out, float *a, float *b);
int vec_dot_sign(float *a, float *b);
void vec_mul_matrix_n(float *out, float *in, float *m, int n);
void matrix_get(float *m);
void matrix_load(float *m);
void matrix_push(void);
void matrix_pop(void);
void transform_points(float *out, float *in, int n);
void transform_point(float *out, float *in);
void matrix_identity(void);
void matrix_translate(float x, float y, float z);
void matrix_scale(float x, float y, float z);
void rotate_axis(int angle, float x, float y, float z);
void rotate_x(float c, float s);
void rotate_y(float c, float s);
void rotate_z(float c, float s);
float *camera_matrix(void);
void camera_set_angles_only(unsigned x, unsigned y, unsigned z);
void camera_get_position(float *p);
void camera_set_position(float *p);
void camera_set_angles(unsigned x, unsigned y, unsigned z);
void viewport_update(void);
void camera_set_scale(int scale);
void viewport_set(float x0, float y0, float x1, float y1, float cx, float cy, int fov);
void viewport_get(float *x0, float *y0, float *x1, float *y1, float *cx, float *cy);
void viewport_set_frac(float x0, float y0, float x1, float y1, float cx, float cy);
void viewport_get_rect(int *x0, int *y0, int *x1, int *y1, int *cx, int *cy);
void viewport_set_rect(int x0, int y0, int x1, int y1, int cx, int cy);
void camera_set_fov(int fov);
int camera_get_fov(void);

#ifdef __cplusplus
}
#endif

#endif
