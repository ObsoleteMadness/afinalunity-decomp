/** @file fractal.h
 *  @brief Functions of astro/fractal.cpp. */
#ifndef TREK_FRACTAL_H
#define TREK_FRACTAL_H
#include "types.h"

short fractal_atan2(int x, int y);
void fractal_euler_matrix(short yaw, short pitch, short roll, float *m);
void fractal_fill_row(short row, short count, short value);
bool fractal_no_fade(void);
void fractal_sin_cos(float *sine, float *cosine, short angle);
void fractal_sphere_point(float *v, short radius, short a, short b);
void fractal_vec_mul_matrix(float *out, float *v, float *m);

#endif
