/** @file aststruc.h
 *  @brief Functions of astro/aststruc.cpp, aststruc. */
#ifndef TREK_ASTSTRUC_H
#define TREK_ASTSTRUC_H
#include "types.h"

struct AstroPoint;

AstroPoint *aststruc_sector_point_init(AstroPoint *point);
AstroPoint *aststruc_space_point_init(AstroPoint *point);
int screen_point_destructor(void *self,int flags);
extern "C" {
int aststruc_first_default_x(void);
int aststruc_first_default_y(void);
int aststruc_first_default_z(void);
int aststruc_second_default_x(void);
int aststruc_second_default_y(void);
int aststruc_second_default_z(void);
}

#endif
