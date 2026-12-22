/** @file astgrid.cpp
 *  @brief Astrogation grid drawing and world-to-screen projection.
 */

#define NOPROTO_astgrid_draw_centered_text
#define NOPROTO_astgrid_541c8

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "astro.h"
#include "screen_point.h"

/** Astrogation grid view distance (a dword; the decompile typed it as a byte). [asm] Was Ghidra DAT_002107b4 (DOS 0x2107b4). */
#define g_astgrid_view_distance (DAT_002107b4)

/** Euler rotation matrix for the astrogation grid (fractal_euler_matrix output). [dec] Was Ghidra DAT_00210780 (DOS 0x210780). */
#define g_astgrid_view_matrix (DAT_00210780)

/** Grid world origin X (GridOrigin record starts here). [dec] Was Ghidra DAT_002107a4 (DOS 0x2107a4). */
#define g_astgrid_origin_x (DAT_002107a4)

/** Grid world origin Y. [dec] Was Ghidra DAT_002107a8 (DOS 0x2107a8). */
#define g_astgrid_origin_y (DAT_002107a8)

/** Grid world origin Z. [dec] Was Ghidra DAT_002107ac (DOS 0x2107ac). */
#define g_astgrid_origin_z (DAT_002107ac)

/** Screen centre point record used to offset projected points. [dec] Was Ghidra DAT_002107b0 (DOS 0x2107b0). */
#define g_astgrid_screen_center (DAT_002107b0)

/** Array constructor helper for ScreenPoint objects (count, element size, type signature). [inf] Was Ghidra FUN_000b76c0 (DOS 0xb76c0). */
#define ScreenPoint_array_construct FUN_000b76c0
void astgrid_draw_centered_text(undefined4 center_x, undefined4 y, Menu *label);

int ScreenPoint_array_construct(...);
extern char ScreenPoint_typesig;  // Watcom type signature for a screen-point array.

int runtime_b7100(...);
void astgrid_541c8(void);
void astgrid_draw_galaxy_bound_faces(char draw_far_faces);

extern "C" {
ScreenPoint *construct_screen_point_array(void *array, int count, const void *type_signature);
extern char grid_screenpoint_typesig;
}
// Use the Watcom array constructor and the ScreenPoint type record emitted by the caller.
#pragma aux construct_screen_point_array "__wcpp_2_ctor_array_"
#pragma aux grid_screenpoint_typesig "W?$Wts0fn$ScreenPoint$$$nx[]uc"

/** Working buffers and line ranges used to project the three rectangular grid faces. */
struct GridSurfaceState {
  int line_index;
  int xz_end;
  int xz_z_lines;
  int xz_begin;
  int yz_y_lines;
  int yz_begin;
  int row_index_or_count;  // Counts generated endpoint pairs, then holds the draw count.
  int face_span;
  int endpoint_z;
  int endpoint_y;
  int endpoint_x;
  int point_index;
  int xy_y_lines;
  int xy_begin;
  ScreenPoint *screen_points;
  ScreenPoint *selected_array;
  ScreenPoint *array_test;
  ScreenPoint *array_result;
  int array_count;
  int point_count;
  AstroPoint *world_points;
};

/** @brief Projects grid lines on the selected XY, XZ, and YZ faces.
 *  @note DOS VA 0x52454, 2473 bytes. */
void astgrid_drawgrids_screen_points(signed char planes, short x_cells, short y_cells, short z_cells,
                                     short cell_size, AstroPoint origin, void *clip_rect)
{
  void *util_alloc_zeroed_b(size_t bytes, undefined4 file, undefined4 line);
  void astgrid_renderpoints_transformed_buffer(int count, Menu *world, Menu *screen);
  void util_free(Menu *memory);
  GridSurfaceState state;

  state.world_points = 0;
  state.point_count = (short)((z_cells + x_cells + 2 + (x_cells + y_cells + 2 + (z_cells + y_cells + 2))) * 2);
  state.world_points = (AstroPoint *)util_alloc_zeroed_b(state.point_count * sizeof(AstroPoint),
                                                        (undefined4)"..\astro\astgrid.cpp", 0x58);
  if (state.world_points == 0) {
    sttng_fatal_error(6, "DRAWGRIDS() - COORDINATES", config_error_exit_code());
  }
  state.array_count = state.point_count;
  state.array_result = construct_screen_point_array(
      util_alloc_zeroed_b(state.array_count << 2, (undefined4)"..\astro\astgrid.cpp", 0x5a),
      state.array_count, &grid_screenpoint_typesig);
  state.array_test = state.array_result;
  if (state.array_test != 0) {
    state.selected_array = state.array_result;
  }
  else {
    state.selected_array = state.array_test;
  }
  state.screen_points = state.selected_array;
  if (state.screen_points == 0) {
    sttng_fatal_error(6, "DRAWGRIDS() - SCREEN_POINTS", config_error_exit_code());
  }

  // The two line directions on each face occupy separate ranges of endpoints.
  state.xy_begin = 0;
  state.xy_y_lines = (short)((y_cells + 1) * 2 + state.xy_begin);
  state.point_index = state.xy_begin;
  state.endpoint_x = origin.x;
  state.endpoint_y = origin.y;
  state.endpoint_z = (unsigned short)(z_cells * cell_size + origin.z);
  state.face_span = (unsigned short)(x_cells * cell_size);
  for (state.row_index_or_count = 0; state.row_index_or_count < y_cells + 1; state.row_index_or_count++) {
    state.world_points[state.point_index].x = state.endpoint_x;
    state.world_points[state.point_index].y = state.endpoint_y;
    state.world_points[state.point_index].z = state.endpoint_z;
    state.world_points[y_cells + state.point_index + 1].x = (unsigned short)(state.endpoint_x + state.face_span);
    state.world_points[y_cells + state.point_index + 1].y = state.endpoint_y;
    state.world_points[y_cells + state.point_index + 1].z = state.endpoint_z;
    state.endpoint_y += cell_size;
    state.point_index++;
  }

  state.point_index = state.xy_y_lines;
  state.endpoint_y = origin.y;
  state.face_span = (unsigned short)(y_cells * cell_size);
  for (state.row_index_or_count = 0; state.row_index_or_count < x_cells + 1; state.row_index_or_count++) {
    state.world_points[state.point_index].x = state.endpoint_x;
    state.world_points[state.point_index].y = state.endpoint_y;
    state.world_points[state.point_index].z = state.endpoint_z;
    state.world_points[x_cells + state.point_index + 1].x = state.endpoint_x;
    state.world_points[x_cells + state.point_index + 1].y = (unsigned short)(state.endpoint_y + state.face_span);
    state.world_points[x_cells + state.point_index + 1].z = state.endpoint_z;
    state.endpoint_x += cell_size;
    state.point_index++;
  }

  state.yz_begin = (short)((x_cells + y_cells + 2) * 2 + state.xy_begin);
  state.yz_y_lines = (short)((y_cells + 1) * 2 + state.yz_begin);
  state.point_index = state.yz_begin;
  state.endpoint_x = origin.x;
  state.endpoint_y = origin.y;
  state.endpoint_z = origin.z;
  state.face_span = (unsigned short)(z_cells * cell_size);
  for (state.row_index_or_count = 0; state.row_index_or_count < y_cells + 1; state.row_index_or_count++) {
    state.world_points[state.point_index].x = state.endpoint_x;
    state.world_points[state.point_index].y = state.endpoint_y;
    state.world_points[state.point_index].z = state.endpoint_z;
    state.world_points[y_cells + state.point_index + 1].x = state.endpoint_x;
    state.world_points[y_cells + state.point_index + 1].y = state.endpoint_y;
    state.world_points[y_cells + state.point_index + 1].z = (unsigned short)(state.endpoint_z + state.face_span);
    state.endpoint_y += cell_size;
    state.point_index++;
  }

  state.point_index = state.yz_y_lines;
  state.endpoint_y = origin.y;
  state.face_span = (unsigned short)(y_cells * cell_size);
  for (state.row_index_or_count = 0; state.row_index_or_count < z_cells + 1; state.row_index_or_count++) {
    state.world_points[state.point_index].x = state.endpoint_x;
    state.world_points[state.point_index].y = state.endpoint_y;
    state.world_points[state.point_index].z = state.endpoint_z;
    state.world_points[z_cells + state.point_index + 1].x = state.endpoint_x;
    state.world_points[z_cells + state.point_index + 1].y = (unsigned short)(state.endpoint_y + state.face_span);
    state.world_points[z_cells + state.point_index + 1].z = state.endpoint_z;
    state.endpoint_z += cell_size;
    state.point_index++;
  }

  state.xz_begin = (short)((z_cells + y_cells + 2) * 2 + state.yz_begin);
  state.xz_z_lines = (short)((z_cells + 1) * 2 + state.xz_begin);
  state.xz_end = (short)((z_cells + x_cells + 2) * 2 + state.xz_begin);
  state.point_index = state.xz_begin;
  state.endpoint_x = origin.x;
  state.endpoint_y = origin.y;
  state.endpoint_z = origin.z;
  state.face_span = (unsigned short)(x_cells * cell_size);
  for (state.row_index_or_count = 0; state.row_index_or_count < z_cells + 1; state.row_index_or_count++) {
    state.world_points[state.point_index].x = state.endpoint_x;
    state.world_points[state.point_index].y = state.endpoint_y;
    state.world_points[state.point_index].z = state.endpoint_z;
    state.world_points[z_cells + state.point_index + 1].x = (unsigned short)(state.endpoint_x + state.face_span);
    state.world_points[z_cells + state.point_index + 1].y = state.endpoint_y;
    state.world_points[z_cells + state.point_index + 1].z = state.endpoint_z;
    state.endpoint_z += cell_size;
    state.point_index++;
  }

  state.point_index = state.xz_z_lines;
  state.endpoint_z = origin.z;
  state.face_span = (unsigned short)(z_cells * cell_size);
  for (state.row_index_or_count = 0; state.row_index_or_count < x_cells + 1; state.row_index_or_count++) {
    state.world_points[state.point_index].x = state.endpoint_x;
    state.world_points[state.point_index].y = state.endpoint_y;
    state.world_points[state.point_index].z = state.endpoint_z;
    state.world_points[x_cells + state.point_index + 1].x = state.endpoint_x;
    state.world_points[x_cells + state.point_index + 1].y = state.endpoint_y;
    state.world_points[x_cells + state.point_index + 1].z = (unsigned short)(state.endpoint_z + state.face_span);
    state.endpoint_x += cell_size;
    state.point_index++;
  }

  astgrid_renderpoints_transformed_buffer(state.point_count, (Menu *)state.world_points, (Menu *)state.screen_points);
  awayteam_35064(clip_rect);
  if (planes & 1) {
    state.point_index = state.yz_begin;
    state.row_index_or_count = (short)((state.yz_y_lines - state.point_index) / 2);
    for (state.line_index = 0; state.line_index < state.row_index_or_count; state.line_index++) {
      awayteam_clip_rect_contains(state.screen_points[state.point_index].get_x(),
                                  state.screen_points[state.point_index].get_y(),
                                  state.screen_points[state.point_index + state.row_index_or_count].get_x(),
                                  state.screen_points[state.point_index + state.row_index_or_count].get_y(), 0x86);
      state.point_index++;
    }
    state.point_index = state.yz_y_lines;
    state.row_index_or_count = (short)((state.xz_begin - state.point_index) / 2);
    for (state.line_index = 0; state.line_index < state.row_index_or_count; state.line_index++) {
      awayteam_clip_rect_contains(state.screen_points[state.point_index].get_x(),
                                  state.screen_points[state.point_index].get_y(),
                                  state.screen_points[state.point_index + state.row_index_or_count].get_x(),
                                  state.screen_points[state.point_index + state.row_index_or_count].get_y(), 0x86);
      state.point_index++;
    }
  }
  if (planes & 2) {
    state.point_index = state.xy_begin;
    state.row_index_or_count = (short)((state.xy_y_lines - state.point_index) / 2);
    for (state.line_index = 0; state.line_index < state.row_index_or_count; state.line_index++) {
      awayteam_clip_rect_contains(state.screen_points[state.point_index].get_x(),
                                  state.screen_points[state.point_index].get_y(),
                                  state.screen_points[state.point_index + state.row_index_or_count].get_x(),
                                  state.screen_points[state.point_index + state.row_index_or_count].get_y(), 0x86);
      state.point_index++;
    }
    state.point_index = state.xy_y_lines;
    state.row_index_or_count = (short)((state.yz_begin - state.point_index) / 2);
    for (state.line_index = 0; state.line_index < state.row_index_or_count; state.line_index++) {
      awayteam_clip_rect_contains(state.screen_points[state.point_index].get_x(),
                                  state.screen_points[state.point_index].get_y(),
                                  state.screen_points[state.point_index + state.row_index_or_count].get_x(),
                                  state.screen_points[state.point_index + state.row_index_or_count].get_y(), 0x86);
      state.point_index++;
    }
  }
  if (planes & 4) {
    state.point_index = state.xz_begin;
    state.row_index_or_count = (short)((state.xz_z_lines - state.point_index) / 2);
    for (state.line_index = 0; state.line_index < state.row_index_or_count; state.line_index++) {
      awayteam_clip_rect_contains(state.screen_points[state.point_index].get_x(),
                                  state.screen_points[state.point_index].get_y(),
                                  state.screen_points[state.point_index + state.row_index_or_count].get_x(),
                                  state.screen_points[state.point_index + state.row_index_or_count].get_y(), 0x86);
      state.point_index++;
    }
    state.point_index = state.xz_z_lines;
    state.row_index_or_count = (short)((state.xz_end - state.point_index) / 2);
    for (state.line_index = 0; state.line_index < state.row_index_or_count; state.line_index++) {
      awayteam_clip_rect_contains(state.screen_points[state.point_index].get_x(),
                                  state.screen_points[state.point_index].get_y(),
                                  state.screen_points[state.point_index + state.row_index_or_count].get_x(),
                                  state.screen_points[state.point_index + state.row_index_or_count].get_y(), 0x86);
      state.point_index++;
    }
  }
  util_free((Menu *)state.screen_points);
  util_free((Menu *)state.world_points);
}

/** @brief Projects the grid points and draws the clipped outline.
 *  @note DOS VA 0x52dfd, 463 bytes. */
void astgrid_draw_projected_outline(undefined4 point_count,Menu *grid_points,Menu *screen_points,undefined4 clip_rect,
                 undefined4 outline_color,undefined4 unused_color)

{
  int edge_index;
  
  astgrid_renderpoints_transformed_buffer(point_count,grid_points,screen_points);
  awayteam_35064(clip_rect);
  for (edge_index = 1; edge_index < 8; edge_index++) {
    awayteam_clip_rect_contains((int)phasanim_42e30((Menu *)(&screen_points->field0_0x0 + edge_index * 0x10)),(int)phasanim_42e10((Menu *)(&screen_points->field0_0x0 + edge_index * 0x10)),(int)phasanim_42e30((Menu *)(&screen_points->field_0x4 + edge_index * 0x10)),(int)phasanim_42e10((Menu *)(&screen_points->field_0x4 + edge_index * 0x10)),outline_color);
    awayteam_clip_rect_contains((int)phasanim_42e30((Menu *)((int)&screen_points->field5_0x6 + edge_index * 0x10 + 2)),(int)phasanim_42e10((Menu *)((int)&screen_points->field5_0x6 + edge_index * 0x10 + 2)),(int)phasanim_42e30((Menu *)(&screen_points->field7_0xc + edge_index * 4)),(int)phasanim_42e10((Menu *)(&screen_points->field7_0xc + edge_index * 4)),outline_color);
  }
  awayteam_clip_rect_contains((int)phasanim_42e30(screen_points),(int)phasanim_42e10(screen_points),(int)phasanim_42e30((Menu *)&screen_points->field7_0xc),(int)phasanim_42e10((Menu *)&screen_points->field7_0xc),outline_color);
  awayteam_clip_rect_contains((int)phasanim_42e30((Menu *)&screen_points->field_0x80),(int)phasanim_42e10((Menu *)&screen_points->field_0x80),(int)phasanim_42e30((Menu *)&screen_points->field_0x8c),(int)phasanim_42e10((Menu *)&screen_points->field_0x8c),outline_color);
  return;
}

/** @brief Draws the grid slices and their outlines through the selected cell. */
void astgrid_draw_selected_slices(int x_cells, int y_cells, int z_cells, int /* cell_width */, AstroPoint origin,
                                  void *clip_rect, int cell_x, int cell_y, int cell_z)
{
  AstroPoint *world_points;
  AstroPoint *outline_point;
  ScreenPoint *screen_points;
  int x;
  int y;
  int z;
  int span;
  int point_count;
  int point_index;
  int lines;
  int line_index;
  int yz_start;
  int yz_second;
  int xy_start;
  int xy_second;
  int xz_start;
  int xz_second;
  int xz_end;
  ScreenPoint *array_test;
  ScreenPoint *constructed;
  int constructor_count;

  point_count = (x_cells + y_cells + 2 + (z_cells + y_cells + 2) + (z_cells + x_cells + 2)) * 2;
  world_points = (AstroPoint *)util_alloc_zeroed_b(point_count * sizeof(AstroPoint), "..\\astro\\astgrid.cpp", 0x153);
  if (!world_points)
    sttng_fatal_error(6, "DRAWSELGRIDS() - COORDINATES", config_error_exit_code());

  constructor_count = point_count;
  constructed = construct_screen_point_array(
      util_alloc_zeroed_b(constructor_count << 2, "..\\astro\\astgrid.cpp", 0x155),
      constructor_count, &grid_screenpoint_typesig);
  array_test = constructed;
  screen_points = array_test ? constructed : array_test;
  if (!screen_points)
    sttng_fatal_error(6, "DRAWSELGRIDS() - SCREEN_POINTS", config_error_exit_code());

  xy_start = 0;
  xy_second = xy_start + (y_cells * 2 + 2);
  point_index = xy_start;
  x = 0;
  y = 0;
  z = cell_z * 20 + 10;
  span = x_cells * 20;
  for (lines = 0; y_cells + 1 > lines; lines++) {
    world_points[point_index].x = x;
    world_points[point_index].y = y;
    world_points[point_index].z = z;
    world_points[point_index + y_cells + 1].x = x + span;
    world_points[point_index + y_cells + 1].y = y;
    world_points[point_index + y_cells + 1].z = z;
    y += 20;
    point_index++;
  }

  point_index = xy_second;
  y = origin.y;
  span = y_cells * 20;
  for (lines = 0; x_cells + 1 > lines; lines++) {
    world_points[point_index].x = x;
    world_points[point_index].y = y;
    world_points[point_index].z = z;
    world_points[point_index + x_cells + 1].x = x;
    world_points[point_index + x_cells + 1].y = y + span;
    world_points[point_index + x_cells + 1].z = z;
    x += 20;
    point_index++;
  }

  yz_start = xy_start + ((x_cells + y_cells) * 2 + 4);
  yz_second = yz_start + (y_cells * 2 + 2);
  point_index = yz_start;
  x = cell_x * 20 + 10;
  y = 0;
  z = 0;
  span = z_cells * 20;
  for (lines = 0; y_cells + 1 > lines; lines++) {
    world_points[point_index].x = x;
    world_points[point_index].y = y;
    world_points[point_index].z = z;
    world_points[point_index + y_cells + 1].x = x;
    world_points[point_index + y_cells + 1].y = y;
    world_points[point_index + y_cells + 1].z = z + span;
    y += 20;
    point_index++;
  }

  point_index = yz_second;
  y = 0;
  span = y_cells * 20;
  for (lines = 0; z_cells + 1 > lines; lines++) {
    world_points[point_index].x = x;
    world_points[point_index].y = y;
    world_points[point_index].z = z;
    world_points[point_index + z_cells + 1].x = x;
    world_points[point_index + z_cells + 1].y = y + span;
    world_points[point_index + z_cells + 1].z = z;
    z += 20;
    point_index++;
  }

  xz_start = yz_start + ((z_cells + y_cells) * 2 + 4);
  xz_second = xz_start + (z_cells * 2 + 2);
  xz_end = xz_start + ((z_cells + x_cells) * 2 + 4);
  point_index = xz_start;
  x = 0;
  y = cell_y * 20 + 10;
  z = 0;
  span = x_cells * 20;
  for (lines = 0; z_cells + 1 > lines; lines++) {
    world_points[point_index].x = x;
    world_points[point_index].y = y;
    world_points[point_index].z = z;
    world_points[point_index + z_cells + 1].x = x + span;
    world_points[point_index + z_cells + 1].y = y;
    world_points[point_index + z_cells + 1].z = z;
    z += 20;
    point_index++;
  }

  point_index = xz_second;
  z = origin.z;
  span = z_cells * 20;
  for (lines = 0; x_cells + 1 > lines; lines++) {
    world_points[point_index].x = x;
    world_points[point_index].y = y;
    world_points[point_index].z = z;
    world_points[point_index + x_cells + 1].x = x;
    world_points[point_index + x_cells + 1].y = y;
    world_points[point_index + x_cells + 1].z = z + span;
    x += 20;
    point_index++;
  }

  astgrid_renderpoints_transformed_buffer(point_count, (Menu *)world_points, (Menu *)screen_points);
  awayteam_35064(clip_rect);

  point_index = yz_start;
  lines = (yz_second - point_index) / 2;
  for (line_index = 0; line_index < lines; line_index++) {
    awayteam_clip_rect_contains((int)(short)phasanim_42e30((Menu *)&screen_points[point_index]),
                                 (int)(short)phasanim_42e10((Menu *)&screen_points[point_index]),
                                 (int)(short)phasanim_42e30((Menu *)&screen_points[point_index + lines]),
                                 (int)(short)phasanim_42e10((Menu *)&screen_points[point_index + lines]), 0x82);
    point_index++;
  }

  point_index = yz_second;
  lines = (xz_start - point_index) / 2;
  for (line_index = 0; line_index < lines; line_index++) {
    awayteam_clip_rect_contains((int)(short)phasanim_42e30((Menu *)&screen_points[point_index]),
                                 (int)(short)phasanim_42e10((Menu *)&screen_points[point_index]),
                                 (int)(short)phasanim_42e30((Menu *)&screen_points[point_index + lines]),
                                 (int)(short)phasanim_42e10((Menu *)&screen_points[point_index + lines]), 0x82);
    point_index++;
  }

  point_index = xy_start;
  lines = (xy_second - point_index) / 2;
  for (line_index = 0; line_index < lines; line_index++) {
    awayteam_clip_rect_contains((int)(short)phasanim_42e30((Menu *)&screen_points[point_index]),
                                 (int)(short)phasanim_42e10((Menu *)&screen_points[point_index]),
                                 (int)(short)phasanim_42e30((Menu *)&screen_points[point_index + lines]),
                                 (int)(short)phasanim_42e10((Menu *)&screen_points[point_index + lines]), 0x82);
    point_index++;
  }

  point_index = xy_second;
  lines = (yz_start - point_index) / 2;
  for (line_index = 0; line_index < lines; line_index++) {
    awayteam_clip_rect_contains((int)(short)phasanim_42e30((Menu *)&screen_points[point_index]),
                                 (int)(short)phasanim_42e10((Menu *)&screen_points[point_index]),
                                 (int)(short)phasanim_42e30((Menu *)&screen_points[point_index + lines]),
                                 (int)(short)phasanim_42e10((Menu *)&screen_points[point_index + lines]), 0x82);
    point_index++;
  }

  point_index = xz_start;
  lines = (xz_second - point_index) / 2;
  for (line_index = 0; line_index < lines; line_index++) {
    awayteam_clip_rect_contains((int)(short)phasanim_42e30((Menu *)&screen_points[point_index]),
                                 (int)(short)phasanim_42e10((Menu *)&screen_points[point_index]),
                                 (int)(short)phasanim_42e30((Menu *)&screen_points[point_index + lines]),
                                 (int)(short)phasanim_42e10((Menu *)&screen_points[point_index + lines]), 0x82);
    point_index++;
  }

  point_index = xz_second;
  lines = (xz_end - point_index) / 2;
  for (line_index = 0; line_index < lines; line_index++) {
    awayteam_clip_rect_contains((int)(short)phasanim_42e30((Menu *)&screen_points[point_index]),
                                 (int)(short)phasanim_42e10((Menu *)&screen_points[point_index]),
                                 (int)(short)phasanim_42e30((Menu *)&screen_points[point_index + lines]),
                                 (int)(short)phasanim_42e10((Menu *)&screen_points[point_index + lines]), 0x82);
    point_index++;
  }

  point_count = 0x24;
  astgrid_draw_galaxy_bound_faces((char)0);
  outline_point = world_points;
  z = cell_z * 20 + 10;
  for (point_index = 0; point_index <= 8; point_index++) {
    outline_point->x = 0;
    outline_point->y = point_index * 20;
    outline_point->z = z;
    outline_point++;
    outline_point->x = 6;
    outline_point->y = point_index * 20;
    outline_point->z = z;
    outline_point++;
    outline_point->x = 0x9a;
    outline_point->y = point_index * 20;
    outline_point->z = z;
    outline_point++;
    outline_point->x = 0xa0;
    outline_point->y = point_index * 20;
    outline_point->z = z;
    outline_point++;
  }
  astgrid_draw_projected_outline(point_count, (Menu *)world_points, (Menu *)screen_points, clip_rect, 0xc4, 0xc2);

  outline_point = world_points;
  for (point_index = 0; point_index <= 8; point_index++) {
    outline_point->x = point_index * 20;
    outline_point->y = 0;
    outline_point->z = z;
    outline_point++;
    outline_point->x = point_index * 20;
    outline_point->y = 6;
    outline_point->z = z;
    outline_point++;
    outline_point->x = point_index * 20;
    outline_point->y = 0x9a;
    outline_point->z = z;
    outline_point++;
    outline_point->x = point_index * 20;
    outline_point->y = 0xa0;
    outline_point->z = z;
    outline_point++;
  }
  astgrid_draw_projected_outline(point_count, (Menu *)world_points, (Menu *)screen_points, clip_rect, 0xc4, 0xc2);

  outline_point = world_points;
  y = (unsigned short)(cell_y * 20 + 10);
  for (point_index = 0; point_index <= 8; point_index++) {
    outline_point->x = 0;
    outline_point->y = y;
    outline_point->z = point_index * 20;
    outline_point++;
    outline_point->x = 6;
    outline_point->y = y;
    outline_point->z = point_index * 20;
    outline_point++;
    outline_point->x = 0x9a;
    outline_point->y = y;
    outline_point->z = point_index * 20;
    outline_point++;
    outline_point->x = 0xa0;
    outline_point->y = y;
    outline_point->z = point_index * 20;
    outline_point++;
  }
  astgrid_draw_projected_outline(point_count, (Menu *)world_points, (Menu *)screen_points, clip_rect, 0xa4, 0xa2);

  outline_point = world_points;
  for (point_index = 0; point_index <= 8; point_index++) {
    outline_point->x = point_index * 20;
    outline_point->y = y;
    outline_point->z = 0;
    outline_point++;
    outline_point->x = point_index * 20;
    outline_point->y = y;
    outline_point->z = 6;
    outline_point++;
    outline_point->x = point_index * 20;
    outline_point->y = y;
    outline_point->z = 0x9a;
    outline_point++;
    outline_point->x = point_index * 20;
    outline_point->y = y;
    outline_point->z = 0xa0;
    outline_point++;
  }
  astgrid_draw_projected_outline(point_count, (Menu *)world_points, (Menu *)screen_points, clip_rect, 0xa4, 0xa2);

  outline_point = world_points;
  x = cell_x * 20 + 10;
  for (point_index = 0; point_index <= 8; point_index++) {
    outline_point->x = x;
    outline_point->y = 0;
    outline_point->z = point_index * 20;
    outline_point++;
    outline_point->x = x;
    outline_point->y = 6;
    outline_point->z = point_index * 20;
    outline_point++;
    outline_point->x = x;
    outline_point->y = 0x9a;
    outline_point->z = point_index * 20;
    outline_point++;
    outline_point->x = x;
    outline_point->y = 0xa0;
    outline_point->z = point_index * 20;
    outline_point++;
  }
  astgrid_draw_projected_outline(point_count, (Menu *)world_points, (Menu *)screen_points, clip_rect, 0xd5, 0xd7);

  outline_point = world_points;
  for (point_index = 0; point_index <= 8; point_index++) {
    outline_point->x = x;
    outline_point->y = point_index * 20;
    outline_point->z = 0;
    outline_point++;
    outline_point->x = x;
    outline_point->y = point_index * 20;
    outline_point->z = 6;
    outline_point++;
    outline_point->x = x;
    outline_point->y = point_index * 20;
    outline_point->z = 0x9a;
    outline_point++;
    outline_point->x = x;
    outline_point->y = point_index * 20;
    outline_point->z = 0xa0;
    outline_point++;
  }
  astgrid_draw_projected_outline(point_count, (Menu *)world_points, (Menu *)screen_points, clip_rect, 0xd5, 0xd7);

  util_free(screen_points);
  util_free(world_points);
}

/** The map origin: three world coordinates (12 bytes, copied whole). */
struct GridOrigin {
  int x, y, z;
};

/** @brief Sets the rotation, origin, screen centre and view distance for map projection.
 *  @note DOS VA 0x53df1 [asm].  g_astgrid_view_distance is a dword: the decompile typed it as a byte, which truncated the distance. */
void astgrid_set_view(undefined4 azimuth_degrees,undefined4 elevation_degrees,undefined4 *world_origin,Menu *screen_center,
                 undefined4 view_distance)

{
  short azimuth;
  short elevation;

  elevation = (short)(((int)(short)elevation_degrees << 0xe) / 0x168);
  azimuth = (short)(((int)(short)azimuth_degrees << 0xe) / 0x168);
  fractal_euler_matrix((int)azimuth,(int)elevation,0,(float *)(&g_astgrid_view_matrix));
  *(GridOrigin *)&g_astgrid_origin_x = *(GridOrigin *)world_origin;
  phasanim_42da0(&g_astgrid_screen_center,screen_center);
  *(undefined4 *)&g_astgrid_view_distance = view_distance;
}

void astgrid_renderpoints_transformed_buffer(int param_1,Menu *param_2,Menu *param_3)

{
  float local_2c;
  float local_28;
  float local_24;
  int local_20;
  int local_1c;
  Menu *local_18;
  int local_14;
  
  local_1c = 0x20;
  local_18 = (Menu *)0x0;
  local_18 = (Menu *)(util_alloc_zeroed_b(param_1 * 0xc,"..\\astro\\astgrid.cpp",0x308));
  if (local_18 == (Menu *)0x0) {
    sttng_fatal_error(6,"RENDERPOINTS() - TRANSFORMED BUFFER",config_error_exit_code());
  }
  for (local_14 = 0; (short)local_14 < param_1; local_14++) {
    local_2c = (float)(local_1c * (*(short *)(&param_2->field0_0x0 + (short)local_14 * 0xc) - (int)g_astgrid_origin_x));
    local_28 = (float)(local_1c * ((int)g_astgrid_origin_y - (*(int *)(&param_2->field2_0x2 + (short)local_14 * 6) >> 0x10) ));
    local_20 = local_1c * (((&param_2->field5_0x6)[(short)local_14 * 3] >> 0x10) - (int)g_astgrid_origin_z);
    local_24 = (float)local_20;
    fractal_vec_mul_matrix(&local_18->field0_0x0 + (short)local_14 * 0xc,&local_2c,&g_astgrid_view_matrix);
  }
  astgrid_project_rotated_points(param_1,local_18,param_3);
  if (local_18 != (Menu *)0x0) {
    util_free(local_18);
  }
  return;
}

/** Three rotated coordinates written by the map's matrix transform. */
struct GridViewPoint {
  float x, y, z;
};

/** @brief Rotates one world point and projects it onto the astrogation display.
 *  @note DOS VA 0x53f9c, 145 bytes. */
void astgrid_project(undefined4 world_x,undefined4 world_y,undefined4 world_z,Menu *screen_point)

{
  GridViewPoint rotated;
  float view_x;
  float view_y;
  float view_z;
  int scaled_z;
  int scale;

  scale = 0x20;
  view_x = (float)(((short)world_x - (int)g_astgrid_origin_x) * scale);
  view_y = (float)(((int)g_astgrid_origin_y - (short)world_y) * scale);
  scaled_z = ((short)world_z - (int)g_astgrid_origin_z) * scale;
  view_z = (float)scaled_z;
  fractal_vec_mul_matrix(&rotated,&view_x,&g_astgrid_view_matrix);
  astgrid_project_rotated_points(1,(Menu *)&rotated,screen_point);
  return;
}

/** @brief Projects a world point and also returns its rotated depth.
 *  @note DOS VA 0x5402d, 145 bytes. */
void astgrid_project_with_depth(int world_x,int world_y,int world_z,Menu *screen_point,undefined4 *depth_bits)

{
  GridViewPoint rotated;
  float view_x;
  float view_y;
  float view_z;
  int scaled_z;
  int scale;

  scale = 0x20;
  view_x = (float)((world_x - (int)g_astgrid_origin_x) * scale);
  view_y = (float)(((int)g_astgrid_origin_y - world_y) * scale);
  scaled_z = (world_z - (int)g_astgrid_origin_z) * scale;
  view_z = (float)scaled_z;
  fractal_vec_mul_matrix(&rotated,&view_x,&g_astgrid_view_matrix);
  *depth_bits = *(undefined4 *)&rotated.z;
  astgrid_project_rotated_points(1,(Menu *)&rotated,screen_point);
  return;
}

/** One rotated world-space point: 12 bytes. */
struct AstVec3 {
  float x;
  float y;
  float z;
};
extern float g_astgrid_focal_scale; /**< DOS 0xf623f: 80.0, multiplies the focal constant 32.0 in the projection */

/** @brief Perspective-projects @p point_count rotated points to screen coordinates around the screen centre.
 *  depth = view_distance * 32 + 32*80 + z;  screen = centre + (short)(32*80 * x (or y) / depth).
 *  @note DOS VA 0x540be [asm]. */
void astgrid_project_rotated_points(int point_count,Menu *rotated_points,Menu *screen_points)

{
  short offset;
  float focal;
  float depth;
  float scale;
  short i;
  int screen_x;
  int screen_y;

  focal = 32.0f;
  scale = focal * g_astgrid_focal_scale;
  for (i = 0; i < point_count; i++) {
    depth = (float)*(int *)&g_astgrid_view_distance * focal + scale + ((AstVec3 *)rotated_points)[i].z;
    offset = (short)(int)(scale * ((AstVec3 *)rotated_points)[i].x / depth);
    screen_x = (short)offset + (short)phasanim_42e30((Menu *)&g_astgrid_screen_center);
    offset = (short)(int)(scale * ((AstVec3 *)rotated_points)[i].y / depth);
    screen_y = (short)offset + (short)phasanim_42e10((Menu *)&g_astgrid_screen_center);
    phasanim_42df4((char *)screen_points + i * 4,(short)screen_x);
    phasanim_42dd8((char *)screen_points + i * 4,(short)screen_y);
  }
}

int fractal_atan2(...);
int fractal_sphere_point(...);
extern double _DAT_000f6243;
extern double _DAT_000f6247;
/** @brief (not yet identified; missing from Ghidra's first export, found by tools/src/func_extents.py)
 *  @note DOS VA 0x541c8, 358 bytes. */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
void astgrid_541c8(void)

{
  int *extraout_EAX;
  int *extraout_EAX_00;
  int *extraout_EAX_01;
  float10 fVar1;
  short in_stack_00000010;
  int in_stack_00000014;
  int in_stack_00000018;
  int in_stack_0000001c;
  int in_stack_00000020;
  int in_stack_00000024;
  int in_stack_00000028;
  undefined1 auStack_30 [4];
  float fStack_2c;
  float fStack_28;
  int iStack_24;
  int iStack_20;
  int iStack_1c;
  int iStack_18;
  undefined4 uStack_14;
  
  iStack_1c = in_stack_00000024 - in_stack_00000018;
  iStack_20 = in_stack_00000020 - in_stack_00000014;
  iStack_24 = in_stack_00000028 - in_stack_0000001c;
  uStack_14 = fractal_atan2(iStack_20,iStack_24);
  iStack_18 = fractal_atan2(iStack_1c,iStack_24);
  if (((short)iStack_18 != 0) && ((short)iStack_18 != 0x1000)) {
    if ((short)iStack_18 < 0x1000) {
      iStack_18 = 0x1000 - iStack_18;
    }
    else if ((((short)iStack_18 > 0x1000) && (0x1fff >= (short)iStack_18))) {
      iStack_18 = iStack_18 + -0x1000;
    }
    else {
      if ((((short)iStack_18 > 0x2000) && (0x2fff >= (short)iStack_18))) {
        iStack_18 = 0x3000 - iStack_18;
      }
      else {
        if ((0x3000 < (short)iStack_18) && ((short)iStack_18 < 0x4000)) {
          iStack_18 = iStack_18 + -0x3000;
        }
      }
    }
  }
  fractal_sphere_point(auStack_30,(int)in_stack_00000010,(int)(short)uStack_14,(int)(short)iStack_18);
  if ((iStack_1c < 0) && (0.0 < fStack_28)) {
    fStack_28 = fStack_28 * _DAT_000f6243;
  }
  if ((iStack_24 < 0) && (0.0 < fStack_2c)) {
    fStack_2c = fStack_2c * _DAT_000f6247;
  }
  fVar1 = __CHP(g_x87_lost);
  *extraout_EAX = (int)ROUND(fVar1);
  fVar1 = __CHP(g_x87_lost);
  *extraout_EAX_00 = (int)ROUND(fVar1);
  fVar1 = __CHP(g_x87_lost);
  *extraout_EAX_01 = (int)ROUND(fVar1);
  return;
}

/** @brief Draws either the far or near faces of the projected galaxy bounds.
 *  @note DOS VA 0x5432e, 2015 bytes. */
void astgrid_draw_galaxy_bound_faces(char draw_far_faces)
{
  void astgrid_renderpoints_transformed_buffer(int count, Menu *world, Menu *screen);
  undefined2 *phasanim_42da0(undefined2 *destination, Menu *source);
  ScreenPoint projected[8];
  ScreenPoint faces[6][4];
  int edge_color;
  short face_index;
  float first_x, first_y, second_x, second_y, third_x, third_y, crossing_y;
  int edge_index;

  if (draw_far_faces) {
    edge_color = 0x84;
  }
  else {
    edge_color = 0xad;
  }

  const int galaxy_edge = 0xa0;
  AstroPoint galaxy_bounds[8];
  AstroPoint *corner = galaxy_bounds;
  corner->x = 0;
  corner->y = 0;
  corner->z = 0;
  corner++;
  corner->x = 0;
  corner->y = galaxy_edge;
  corner->z = 0;
  corner++;
  corner->x = galaxy_edge;
  corner->y = galaxy_edge;
  corner->z = 0;
  corner++;
  corner->x = galaxy_edge;
  corner->y = 0;
  corner->z = 0;
  corner++;
  corner->x = 0;
  corner->y = 0;
  corner->z = galaxy_edge;
  corner++;
  corner->x = 0;
  corner->y = galaxy_edge;
  corner->z = galaxy_edge;
  corner++;
  corner->x = galaxy_edge;
  corner->y = galaxy_edge;
  corner->z = galaxy_edge;
  corner++;
  corner->x = galaxy_edge;
  corner->y = 0;
  corner->z = galaxy_edge;
  corner++;
  astgrid_renderpoints_transformed_buffer(8, (Menu *)galaxy_bounds, (Menu *)projected);

  // Keep each face's four corners in winding order.
  phasanim_42da0((undefined2 *)&faces[0][0], (Menu *)&projected[0]);
  phasanim_42da0((undefined2 *)&faces[0][1], (Menu *)&projected[1]);
  phasanim_42da0((undefined2 *)&faces[0][2], (Menu *)&projected[2]);
  phasanim_42da0((undefined2 *)&faces[0][3], (Menu *)&projected[3]);
  phasanim_42da0((undefined2 *)&faces[1][0], (Menu *)&projected[7]);
  phasanim_42da0((undefined2 *)&faces[1][1], (Menu *)&projected[6]);
  phasanim_42da0((undefined2 *)&faces[1][2], (Menu *)&projected[5]);
  phasanim_42da0((undefined2 *)&faces[1][3], (Menu *)&projected[4]);
  phasanim_42da0((undefined2 *)&faces[2][0], (Menu *)&projected[1]);
  phasanim_42da0((undefined2 *)&faces[2][1], (Menu *)&projected[5]);
  phasanim_42da0((undefined2 *)&faces[2][2], (Menu *)&projected[6]);
  phasanim_42da0((undefined2 *)&faces[2][3], (Menu *)&projected[2]);
  phasanim_42da0((undefined2 *)&faces[3][0], (Menu *)&projected[0]);
  phasanim_42da0((undefined2 *)&faces[3][1], (Menu *)&projected[3]);
  phasanim_42da0((undefined2 *)&faces[3][2], (Menu *)&projected[7]);
  phasanim_42da0((undefined2 *)&faces[3][3], (Menu *)&projected[4]);
  phasanim_42da0((undefined2 *)&faces[4][0], (Menu *)&projected[4]);
  phasanim_42da0((undefined2 *)&faces[4][1], (Menu *)&projected[5]);
  phasanim_42da0((undefined2 *)&faces[4][2], (Menu *)&projected[1]);
  phasanim_42da0((undefined2 *)&faces[4][3], (Menu *)&projected[0]);
  phasanim_42da0((undefined2 *)&faces[5][0], (Menu *)&projected[3]);
  phasanim_42da0((undefined2 *)&faces[5][1], (Menu *)&projected[2]);
  phasanim_42da0((undefined2 *)&faces[5][2], (Menu *)&projected[6]);
  phasanim_42da0((undefined2 *)&faces[5][3], (Menu *)&projected[7]);

  // Test the projected winding before drawing the requested side of the cube.
  for (face_index = 0; face_index < 6; face_index++) {
    char facing_away;
    first_x = (float)faces[face_index][0].get_x();
    first_y = (float)faces[face_index][0].get_y();
    second_x = (float)faces[face_index][1].get_x();
    second_y = (float)faces[face_index][1].get_y();
    third_x = (float)faces[face_index][2].get_x();
    third_y = (float)faces[face_index][2].get_y();
    if (faces[face_index][2].get_x() > faces[face_index][1].get_x()) {
      crossing_y = ((first_x - second_x) / (third_x - second_x)) * (third_y - second_y) + second_y;
      if (crossing_y > first_y) {
        facing_away = 1;
      }
      else {
        facing_away = 0;
      }
    }
    else if (faces[face_index][2].get_x() < faces[face_index][1].get_x()) {
      crossing_y = ((first_x - third_x) / (second_x - third_x)) * (second_y - third_y) + third_y;
      if (crossing_y < first_y) {
        facing_away = 1;
      }
      else {
        facing_away = 0;
      }
    }
    else if (first_x > second_x) {
      facing_away = 1;
    }
    else {
      facing_away = 0;
    }
    if (facing_away == draw_far_faces) {
      for (edge_index = 0; edge_index < 4; ++edge_index) {
        first_x = (float)faces[face_index][edge_index].get_x();
        first_y = (float)faces[face_index][edge_index].get_y();
        second_x = (float)faces[face_index][(edge_index + 1) % 4].get_x();
        second_y = (float)faces[face_index][(edge_index + 1) % 4].get_y();
        awayteam_clip_rect_contains((int)first_x, (int)first_y, (int)second_x, (int)second_y, (int)(short)edge_color);
      }
    }
  }
}

/** @brief Default-constructs 24 screen points in the caller's outline buffer.
 *  @note DOS VA 0x54b2c, 45 bytes. */
undefined4 astgrid_construct_outline_points(undefined4 outline_points)

{
  
  return ScreenPoint_array_construct(outline_points,0x18,&ScreenPoint_typesig);
}

/** @brief Measures the label and draws it horizontally centered at the supplied position.
 *  @note DOS VA 0x54b5c, Mac 0x1121d8. */
void astgrid_draw_centered_text(undefined4 center_x,undefined4 y,Menu *label)

{
  uint label_width;
  
  label_width = awayteam_33d30(label,1000);
  awayteam_33e06((int)(short)center_x - (int)label_width / 2,(int)(short)y,label);
  return;
}
