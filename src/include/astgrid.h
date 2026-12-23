/** @file astgrid.h
 *  @brief Functions of astro/astgrid.cpp. */
#ifndef TREK_ASTGRID_H
#define TREK_ASTGRID_H
#include "types.h"

struct AstroPoint;
struct ClipRect;
class ScreenPoint;
struct Vec3f;

void astgrid_draw_centered_text(short center_x,short y,char *label);
void astgrid_draw_projected_outline(int point_count, AstroPoint *grid_points, ScreenPoint *screen_points, ClipRect *clip_rect, int outline_color, int unused_color);
void astgrid_project(int world_x, int world_y, int world_z, ScreenPoint *screen_point);
void astgrid_project_rotated_points(int point_count, Vec3f *rotated_points, ScreenPoint *screen_points);
void astgrid_project_with_depth(int world_x, int world_y, int world_z, ScreenPoint *screen_point, float *depth);
void astgrid_renderpoints_transformed_buffer(int count, AstroPoint *world_pts, ScreenPoint *screen_pts);
void astgrid_set_view(short azimuth_degrees,short elevation_degrees,AstroPoint *world_origin,ScreenPoint screen_center, int view_distance);

#endif
