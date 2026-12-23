/** @file encountr.h
 *  @brief Functions of astro/encountr.cpp, encountr. */
#ifndef TREK_ENCOUNTR_H
#define TREK_ENCOUNTR_H
#include "types.h"

class AstroCourse;
struct AstroPoint;
struct AstroSector;
struct PlanetGlobe;

double encountr_dot_product(double *left,double *right);
int encountr_fractal_midpoint(int x0,int y0,int x,int y,int x1,int y1);
void encountr_fractal_subdivide(int x0,int y0,int x1,int y1);
void encountr_schedule_route_triggers(const AstroPoint *origin, AstroCourse *course, AstroSector *sectors, int warp);
void encountr_subtract_vectors(double *left,double *right,double *difference);
int *encountr_copy_description(int *destination,int *source);
PlanetGlobe *encountr_globe_params_init(PlanetGlobe *globe);

#endif
