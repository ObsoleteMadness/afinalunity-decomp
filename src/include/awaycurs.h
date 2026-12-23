/** @file awaycurs.h
 *  @brief Functions of objects/awaycurs.cpp. */
#ifndef TREK_AWAYCURS_H
#define TREK_AWAYCURS_H
#include "types.h"

/** Cursors of awaycurs_select_cursor beyond the verbs: the four exits, and the plain arrow. */
enum CursorKind { CURSOR_ARROW = -1, CURSOR_EXIT_0 = 8, CURSOR_EXIT_1 = 9, CURSOR_EXIT_2 = 10, CURSOR_EXIT_3 = 11 };

/** awaycurs_idle_cursor_timer. */
enum IdleCursorAction { IDLE_CURSOR_SHOW = 0, IDLE_CURSOR_START = 1, IDLE_CURSOR_CHECK = 2 };

/** Special values of awaycurs_set_hint_timer. */
enum { HINT_CLEAR = -2, HINT_KEEP = -1 };

/** The verb the next click performs (g_away_verb; keys L, W, T, U). */
enum AwayVerb { VERB_LOOK = 0, VERB_WALK = 1, VERB_TALK = 2, VERB_USE = 3 };   /* Watcom stores it in one byte */

struct CursorImage;
class Object;
struct RegionShape;
struct ScreenRegion;
class Sprite;
struct SpriteWaypoint;

int awaycurs_avoid_walkers(SpriteWaypoint *path,int *count,int to_x,int to_y,int *depth,int walker_id);
int awaycurs_cursor_stack(int push);
int awaycurs_depth_scale_at(signed char kind,int x,int y,dword *region_id,int *scale);
int awaycurs_dist_to_segment(int x1,int y1,int x2,int y2,int px,int py, int *near_x,int *near_y);
int awaycurs_distance(int x1,int y1,int x2,int y2);
void awaycurs_entrance_position(int screen,int entrance,int slot,int *out_x,int *out_y);
char *awaycurs_find_char_in_line(char *text,int wanted);
char *awaycurs_find_hint(int speaker,int level,int *length,int *seconds);
ScreenRegion *awaycurs_find_region_at(int px,int py,signed char mode);
char *awaycurs_find_section(char *text,int section,char *end);
void awaycurs_free_cursors(void);
int awaycurs_get_hint_section(void);
void awaycurs_idle_chatter(void);
void awaycurs_idle_cursor_timer(unsigned char mode);
void awaycurs_install_cursor(Sprite *sprite,int locked_item);
void awaycurs_load_cursors(void);
ScreenRegion *awaycurs_nearest_region_edge(int *x_ptr,int *y_ptr);
int awaycurs_path_append(SpriteWaypoint *path,int *length,int x,int y,int region, int person);
void awaycurs_plan_path(int from_x,int from_y,int to_x,int to_y, int *length,void *path,Object *walker);
int awaycurs_point_in_polygon(RegionShape *polygon,int x,int y);
bool awaycurs_point_in_region(int *x_ptr,int *y_ptr,int region);
int awaycurs_region_depth(void *coordinates, int count, int x, int y);
void awaycurs_save_cursor(CursorImage *record);
int awaycurs_search_regions(ScreenRegion *region, ScreenRegion *target, int depth, int *count, SpriteWaypoint *path, int to_x, int to_y, int person);
void awaycurs_segment_intersect(int ax1,int ay1,int ax2,int ay2,int bx1,int by1, int bx2,int by2,int *hit_x,int *hit_y);
void awaycurs_select_cursor(int kind,int highlighted);
void awaycurs_set_cursor(CursorImage *record);
void awaycurs_set_hint_timer(int section,int seconds);
char *awaycurs_skip_line(char **cursor,char *end);
int awaycurs_snap_to_region_cell(int *x, int *y, ScreenRegion *region);

#endif
