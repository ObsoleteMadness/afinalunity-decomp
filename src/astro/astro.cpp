/** Address of the sector-screen-point callback/vtable record (data label, not a function). (DOS 0x42d20) [inf] */
#define astro_sector_screen_points_cb ScreenPoint_typesig


/** Array constructor helper for ScreenPoint objects (count, element size, type signature). [inf] (DOS 0xb76c0) */
#define ScreenPoint_array_destroy crt_wcpp_2_dtor_array


/** @file astro.cpp
 *  @brief The astro module (DOS 0x42f76-0x506a0), in the original's link order.
 *  Matched by hand (tools/src/verify_trek.py). */


#include <stdio.h>
#include "exit_codes.h"
#include "colors.h"
#include "map_picture.h"
#include "codes.h"
#include "keys.h"
#include "object_codes.h"
#include "space.h"
#include "astro_codes.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "adminmnu.h"
#include "astgrid.h"
#include "awayteam.h"
#include "bridge.h"
#include "config.h"
#include "cpputils.h"
#include "crt.h"
#include "damage.h"
#include "diff.h"
#include "encountr.h"
#include "fvfaudio.h"
#include "lowlevel.h"
#include "movie.h"
#include "object.h"
#include "sensor.h"
#include "sounds.h"
#include "sttng.h"
#include "universe.h"
#include "univrtns.h"
#include "util.h"
#include "viewscr.h"
#include "string_casts.h"
#include "trigger.h"
#include "newwins.h"

#include "astro.h"
#include "astro_course.h"
#include "screen_point.h"
#include "warp.h"
/* universe.cpp's description texts for the sensor panel: (place, x, y colour?, line height); see astro_plot_course. */
/** The course record astro_plot_course builds for a new destination (0x30 bytes, astromap.cpp); handed to warp_state_set_course and
 *  encountr_schedule_route_triggers. */
/** Projects a grid point to the screen (astgrid.cpp). DOS 0x53f9c. */
void astgrid_project(AstroPoint p,ScreenPoint &out);
/** Projects a grid point to the screen and returns depth (astgrid.cpp). DOS 0x5402d. */
void astgrid_project_with_depth(AstroPoint p,ScreenPoint &out,float &depth);
int universe_sector_of(AstroPoint p);   /**< DOS 0x5e609: the sector index of a galaxy position */
#define g_ast ((AstroStat *)g_ast_stat)   /**< DOS 0x210764: ast_stat.dat */
#include "resmgr.h"
#include "sprite.h"
#include "globe.h"

/* Rectangles of the screen: left, top, right, bottom. */
#define LOCATION_LINES 0xa, 0x158, 0x183, 0x16c   /**< the lines under the map that describe the selection */
#define PLANET_PICTURE 0x8c, 0xb0, 0x104, 0x128   /**< the turning planet of the info panel */
#define MAP_VIEW 0xa, 0x13, 0x183, 0x155   /**< the map */
#define SECTOR_TITLE 0x61, 0, 0x183, 0x12   /**< the name and place of the sector above the map */
#define SELECTION_TITLE 0xa, 0x1e, 0x183, 0x27   /**< the name of the selection at the top of the map */
#define ELEVATION_NUMBER 0x29, 0x158, 0x43, 0x16b
#define AZIMUTH_NUMBER 0x165, 0x158, 0x17f, 0x16b
#define CURSOR_CELL 0xc1, 0x19d, 0x119, 0x1b2   /**< the grid cell under the cursor */
/* The buttons of the display panel. */
#define SYSTEMS_BUTTON 0x18e, 0x66, 0x208, 0x78
#define GRID_BUTTON 0x18e, 0x7e, 0x208, 0x90
#define INHABITED_BUTTON 0x1a7, 0x134, 0x208, 0x146
#define STARBASES_BUTTON 0x1a7, 0x14c, 0x208, 0x15e
#define ALLEGIANCE_BUTTON(y) 0x1a7, y, 0x208, y + 0x12     /**< y: ALLEGIANCE_BUTTON_TOP(allegiance) */
#define ALLEGIANCE_BUTTON_TOP(allegiance) (allegiance * 0x18 + 0xa9)

/** Fills the route's two ends: the chosen place and the origin. */
#define SET_ROUTE_FROM(from, to, route) \
  to.x = to.y = to.z = 0; \
  route.space.x = from.x; \
  route.space.y = from.y; \
  route.space.z = from.z; \
  route.sector.z = to.z; \
  route.sector.y = to.y; \
  route.sector.x = to.x;
extern char *g_text_stars;  /**< DOS 0x159d8c */
extern char *g_text_grid;  /**< DOS 0x159d90 */
extern char *g_text_federation;  /**< DOS 0x159d94 */
extern char *g_text_romulan;  /**< DOS 0x159d98 */
extern char *g_text_neutral;  /**< DOS 0x159d9c */
extern char *g_text_nebula;  /**< DOS 0x159da0 */
extern char *g_text_nonaligned;  /**< DOS 0x159da4 */
extern char *g_text_inhabited;  /**< DOS 0x159da8 */
extern char *g_text_starbases;  /**< DOS 0x159dac */
extern char *g_text_accessing_astrogation_charts;  /**< DOS 0x159db0 */
extern char *g_text_no_planets;  /**< DOS 0x159db4 */
extern char *g_text_updating_records_per_sensor_log;  /**< DOS 0x159db8 */
extern char *g_text_unscanned_star_system;  /**< DOS 0x159dbc */
extern char *g_text_sector_aligned_with_federation;  /**< DOS 0x159dc0 */
extern char *g_text_sector_aligned_with_romulans;  /**< DOS 0x159dc4 */
extern char *g_text_this_sector_is_nonaligned;  /**< DOS 0x159dc8 */
extern char *g_text_sector_in_z_tarnis_nebula;  /**< DOS 0x159dcc */
extern char *g_text_this_sector_is_in_the_neutral_zo;  /**< DOS 0x159dd0 */
extern char *g_voice_systems_shown;  /**< DOS 0x159dd4 */
extern char *g_voice_systems_hidden;  /**< DOS 0x159dd8 */
extern char *g_voice_grid_shown;  /**< DOS 0x159ddc */
extern char *g_voice_grid_hidden;  /**< DOS 0x159de0 */
extern char *g_voice_allegiance_filter_lines[10];  /**< DOS 0x159de4 */
extern char *g_voice_inhabited_shown;  /**< DOS 0x159e0c */
extern char *g_voice_inhabited_hidden;  /**< DOS 0x159e10 */
extern char *g_voice_starbases_shown;  /**< DOS 0x159e14 */
extern char *g_voice_starbases_hidden;  /**< DOS 0x159e18 */
extern char *g_voice_quasaroid_selected;  /**< DOS 0x159e1c */
extern char *g_voice_subspace_vortex_selected;  /**< DOS 0x159e20 */
extern char *g_voice_ion_storm_selected;  /**< DOS 0x159e24 */
extern char *g_voice_black_hole_selected;  /**< DOS 0x159e28 */
extern char *g_voice_max_warp_selected;  /**< DOS 0x159e44 */
extern char *g_voice_engaging;  /**< DOS 0x159e48 */
extern char *g_voice_too_far_for_impulse;  /**< DOS 0x159e4c */
extern char *g_voice_too_far_warp_unavailable;  /**< DOS 0x159e60 */
extern char *g_voice_max_warp_unavailable;  /**< DOS 0x159e64 */
extern char *g_warp_movies[5];  /**< DOS 0x159ea8 */

/** Scratch planet/moon globe generator record (first byte set to 1 before fractal_generate_planet; address passed to the fractal_* and astro_50a* setters). [inf] (DOS 0x21035c) */
extern PlanetGlobe g_globe_gen_params;  /**< DOS 0x21035c */
/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern "C" int g_screen_width;  /**< DOS 0x105340 */
/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern "C" int g_screen_height;  /**< DOS 0x105344 */
/** Sound volume setting (read by sound_get_volume / shiploop_get_sound_volume). Lives in the INI/options data area. [asm] (DOS 0x102ac4) */
extern int g_sound_volume;  /**< DOS 0x102ac4 */
/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */
/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] (DOS 0x167f8c) */
extern int g_viewscr_trigger_arg;  /**< DOS 0x167f8c */
/** The ship's power, fuel and course. (DOS 0x210980) */
extern WarpFuelState g_warp_state;  /**< DOS 0x210980 */
/** 3000-byte text buffer for the system/body description text. [asm] (DOS 0x210698) */
extern char *g_universe_text_buf;  /**< DOS 0x210698 */
#include "bridge_sounds.h"
#include "astro_art.h"
#define PIXEL_OUTSIDE 0x80               /**< the colour round a globe: not drawn */
#define SECTOR_VIEW_SCALE 210
#define TITLE_BYTES 101
#define NEUTRAL_ZONE_REMARKS 5           /**< triggers to choose from when the ship enters the neutral zone */
#define NEBULA_REMARKS 6
#define KM_PER_UNIT 87600000.0           /**< of the galaxy, as the course panel counts */
#define IMPULSE_RANGE 512000.0
/* Travel times count years of twelve months of 30 days. */
#define DAYS_A_YEAR 360.0
#define DAYS_A_MONTH 30.0
#define HOURS_A_DAY 24.0
#define MINUTES_A_DAY 1440.0
#define SECONDS_A_DAY 86400.0
#define PART_YEARS 0                     /**< places in AstroScreen::distance_parts */
#define PART_MONTHS 1
#define PART_DAYS 2
#define PART_HOURS 3
#define PART_MINUTES 4
#define PART_SECONDS 5
#define START_ELEVATION 6                /**< degrees the star map opens with */
#define START_AZIMUTH 3
#define SLICE_ELEVATION 3                /**< and those of the side view */
#define SLICE_AZIMUTH 6
#define INFO_PANEL_WIDTH 231                 /**< the panel that describes a place */
#define INFO_PANEL_HEIGHT 256
#define INFO_LINE_HEIGHT 18
#define VIEW_BOUNDS 0x314                /**< given to screen_draw_scaled for the star view */
#define STATION_BOX 4                    /**< size of the box a click hits: a station, */
#define MOVED_BOX_WIDTH 9                /**< and an object that the story moves; stars and bodies below use their pictures' sizes */
#define MOVED_BOX_HEIGHT 5
#define STATION_PICTURE_WIDTH 13
#define STATION_PICTURE_HEIGHT 18
/* The display panel's switches: left, top, right, bottom. */
#define FILTER_SYSTEMS 398, 102, 521, 121
#define FILTER_GRID 398, 126, 521, 145
#define FILTER_SIDE_0 423, 169, 521, 188
#define FILTER_SIDE_1 423, 193, 521, 212
#define FILTER_SIDE_2 423, 217, 521, 236
#define FILTER_SIDE_3 423, 241, 521, 260
#define FILTER_SIDE_4 423, 265, 521, 303
#define FILTER_INHABITED 398, 308, 521, 327
#define FILTER_STARBASES 398, 332, 521, 351
#define TURN_STEP 3                      /**< degrees that a click turns the star map */
#define WARP_STEP 10                     /**< the course panel's buttons change the warp by 0.1, */
#define WARP_STEP_FAST 30                /**< or by 0.3 */
#define IMPULSE_STEP_FAST 3
#define SECONDS_PER_MINUTE 60            /**< of an angle, as positions are written */
#define SECONDS_PER_DEGREE 3600
#define STAR_MAP_LOOP 0x1b140            /**< where the star map's ambience starts again, in samples */
#define STAR_FULL_SIZE 0xe0              /**< a star's scale in 256ths, less its magnitude */
#define SPRITE_HALF_SIZE 14
#define PLANET_ROW_Y 76                  /**< system view: the line the planets stand on, */
#define PLANET_ROW_LEFT 47               /**< where it starts, */
#define PLANET_ROW_STEP 10               /**< and the pixels in a unit of a planet's spacing */
#define SLOWDOWN 25                      /**< warp a story-set course loses when the engines cannot reach its speed */
#define GRID_ALL_SIDES 7

/* Places on the screen: left, top, right, bottom (or left, top). */
#define WARP_SIDE 0x18b, 0x5d, 0x1dd, 0x99       /**< course panel: chooses warp */
#define IMPULSE_SIDE 0x228, 0x5d, 0x27d, 0x99    /**< course panel: chooses impulse */
#define SPEED_UP_BUTTON 0x1de, 0x5d, 0x21d, 0x78
#define SPEED_DOWN_BUTTON 0x1de, 0x79, 0x21d, 0x96
#define ENGAGE_BUTTON 0x188, 0xa1, 0x27c, 0xbc
#define DISENGAGE_BUTTON 0x188, 0xbd, 0x27c, 0xd8
#define SPACE_VIEW_BUTTON 0x7c, 0x178, 0xab, 0x197 /**< the galaxy */
#define SECTOR_VIEW_BUTTON 0x7c, 0x198, 0xab, 0x1b7
#define SYSTEM_VIEW_BUTTON 0x7c, 0x1b8, 0xab, 0x1d7
#define X_UP_BUTTON 0xbf, 0x174, 0xdb, 0x191     /**< the arrows of the cell's three numbers */
#define X_DOWN_BUTTON 0xbf, 0x1bd, 0xdb, 0x1da
#define Y_UP_BUTTON 0xdf, 0x174, 0xfb, 0x191
#define Y_DOWN_BUTTON 0xdf, 0x1bd, 0xfb, 0x1da
#define Z_UP_BUTTON 0xff, 0x174, 0x11b, 0x191
#define Z_DOWN_BUTTON 0xff, 0x1bd, 0x11b, 0x1da
#define BRIDGE_BUTTON 0x1ea, 0x171, 0x260, 0x191
#define COMPUTER_BUTTON 0x1ea, 0x191, 0x260, 0x1b0
#define ENGINEERING_BUTTON 0x1ea, 0x1b0, 0x260, 0x1d4
#define INFO_TAB 0x185, 0x31, 0x1cc, 0x49
#define COURSE_TAB 0x1df, 0x31, 0x227, 0x49
#define DISPLAY_TAB 0x237, 0x31, 0x27f, 0x49
#define MAP_WINDOW 10, 0x13, 0x17f, 0x16e
#define INFO_PANEL 0x180, 0x18
#define INFO_TEXT 0x187, 0x5b, 0x27d, 0x168
#define INFO_AREA 0x168, 0x17, 0x27d, 0x168
#define DISPLAY_PANEL 0x185, 0x1c
#define DISPLAY_FILTERS 0x185, 0xa4
#define STARS_LABEL 0x210, 0x66
#define GRID_LABEL 0x210, 0x7e
#define FEDERATION_LABEL 0x210, 0xa9
#define ROMULAN_LABEL 0x210, 0xc1
#define NEUTRAL_LABEL 0x210, 0xd9
#define NEBULA_LABEL 0x210, 0xf1
#define NONALIGNED_LABEL 0x210, 0x109
#define INHABITED_LABEL 0x210, 0x134
#define STARBASES_LABEL 0x210, 0x14c
#define ACCESSING_MESSAGE 0x50, 0x8c
#define UPDATING_MESSAGE 0x49, 0x8c
#define UPDATING_AREA 0x49, 0x8c, 0x157, 0xa0
#define GLOBE_PLACE 0x8c, 0xb0
#define UNCHARTED_MESSAGE 0x92, 0x83
#define STATION_PICTURE 0x62, 0x7f
#define STATION_AREA 0x62, 0x7f, 0x114, 0x14c
#define MAP_MESSAGE 0xc3, 0xb9                   /**< centre of a line in the middle of the map */
#define MAP_MESSAGE_AREA 100, 0xb9, 300, 0xcd
#define STATION_NAME 0xc3, 0x136
#define SECTOR_NAME 0x65, 1
#define ELEVATION_TEXT 0x10, 0x158
#define AZIMUTH_TEXT 0x145, 0x158
#define CURSOR_X 0xc5, 0x1a1                     /**< the three numbers of the chosen cell */
#define CURSOR_Y 0xe5, 0x1a1
#define CURSOR_Z 0x105, 0x1a1
#define SHIP_CELL 0x13b, 0x19d, 0x193, 0x1b2
#define SHIP_CELL_AREA 0x13b, 0x19d, 0x194, 0x1b3
#define SHIP_X 0x13e, 0x1a1                      /**< and of the ship's */
#define SHIP_Y 0x15e, 0x1a1
#define SHIP_Z 0x17e, 0x1a1
#define MAP_CENTRE 0xc2,0xb8            /**< of the space and sector views */
#define INFO_MARGIN 0xd                 /**< the text of the info panel; nothing uses the margin and the lines */
#define INFO_WIDTH 0xdf
#define INFO_LINES 20
#define WARP_MOVIES 5                   /**< shown one after the other, then at random */
#define SPIN_UNITS_PER_DEGREE 0x13     /**< a spinning map turns by a degree in this many clock units */
#define DOUBLE_CLICK_UNITS 0x3c        /**< a second click on a turn button within a fifth of a second starts a spin */
/** Non-zero once the computer rectangle has been set. [inf] (DOS 0x210350) */
extern int g_course_pending;  /**< DOS 0x210350 */
/** Default value 0x2da stored by camera_try_warp_out. [inf] (DOS 0x210354) */
extern int g_course_warp;  /**< DOS 0x210354 */
/** Bridge flag tested in bridge_on_arrival. [inf] (DOS 0x210334) */
extern char *g_bridge_pending_log_text;  /**< DOS 0x210334 */
/** Astrogation resource block freed on exit. [inf] (DOS 0x210764) */
extern AstroStat *g_ast_stat;  /**< DOS 0x210764 */
/** Script handle used to load "ast_stat.dat". [inf] (DOS 0x210760) */
extern int g_ast_stat_script;  /**< DOS 0x210760 */
/** Hover/selection A, 0xffffffff = none. [inf] (DOS 0x210748) */
extern int g_astro_drawn_planet_kind;  /**< DOS 0x210748 */
/** Hover/selection B, 0xffffffff = none. [inf] (DOS 0x21074c) */
extern int g_astro_drawn_planet_image;  /**< DOS 0x21074c */
/** Astro screen button A (flag +0x14 |= 4). [inf] (DOS 0x2106a8) */
extern NewwinsWindow *g_astro_map_window;  /**< DOS 0x2106a8 */
/** Argument saved by astro_idle_tick. [inf] (DOS 0x210358) */
extern byte g_astro_automatic;  /**< DOS 0x210358 */
/** Astro screen button B (+0x15 |= 0x10). [inf] (DOS 0x2106bc) */
extern NewwinsButton *g_astro_space_view_button;  /**< DOS 0x2106bc */
/** Astro screen button C. [inf] (DOS 0x2106c0) */
extern NewwinsButton *g_astro_computer_button;  /**< DOS 0x2106c0 */
/** Astro screen button D. [inf] (DOS 0x2106c4) */
extern NewwinsButton *g_astro_engineering_button;  /**< DOS 0x2106c4 */
/** Idle tick enabled flag. [inf] (DOS 0x210230) */
extern int g_astro_idle_enabled;  /**< DOS 0x210230 */
/** Idle tick counter. [inf] (DOS 0x21022c) */
extern int g_astro_idle_counter;  /**< DOS 0x21022c */
/** Course window passed to astro_engage_pressed. [inf] (DOS 0x2106b4) */
extern NewwinsButton *g_astro_course_window;  /**< DOS 0x2106b4 */
/** Game clock of the last rotate click (fast if < 0x3c ticks). [inf] (DOS 0x210234) */
extern int g_astro_rotate_clock;  /**< DOS 0x210234 */
/** Astro UI sound sample A. [inf] (DOS 0x210688) */
extern AudioSample *g_astro_button_sound;  /**< DOS 0x210688 */
/** Sector index of the cursor cell. [inf] (DOS 0x2102d8) */
/** Astro UI sound sample B (cursor movement). [inf] (DOS 0x210684) */
extern AudioSample *g_astro_cursor_sound;  /**< DOS 0x210684 */
/** Astro panel A resource. [inf] (DOS 0x210678) */
extern NewwinsWindow *g_astro_course_panel;  /**< DOS 0x210678 */
/** Cleared when the course panel opens or closes. [inf] (DOS 0x2106ac) */
extern NewwinsButton *g_astro_warp_impulse_button;  /**< DOS 0x2106ac */
/** Astro panel B resource. [inf] (DOS 0x21067c) */
extern NewwinsWindow *g_astro_display_panel;  /**< DOS 0x21067c */
/** Speed button record (flag +0x15 & 0x10). [inf] (DOS 0x2106b0) */
extern NewwinsButton *g_astro_speed_button;  /**< DOS 0x2106b0 */
/** Astro UI sound sample C (engage). [inf] (DOS 0x210690) */
extern AudioSample *g_astro_refusal_sound;  /**< DOS 0x210690 */
#define ASTRO_MIN_DISTANCE 3.5
/** Astro flag tested with body picture type 5. [inf] (DOS 0x21066c) */
extern char g_new_warp_movie_wanted;  /**< DOS 0x21066c */
/** Engage button object (NewwinsButton). [inf] (DOS 0x2106b8) */
extern NewwinsButton *g_astro_engage_button;  /**< DOS 0x2106b8 */
/** Set to 1 while a journey is in progress. [inf] (DOS 0x21066d) */
extern byte g_astro_journey_flag;  /**< DOS 0x21066d */
/** Copy of g_bridge_sounds[SOUND_SELECT]. [inf] (DOS 0x21068c) */
extern AudioSample *g_astro_saved_select_sound;  /**< DOS 0x21068c */
/** AstroPoint template for the cursor cube. [inf] (DOS 0x15a0fc) */
extern AstroPoint g_astro_cursor_cube_points;  /**< DOS 0x15a0fc */
/** AstroPoint template for the distance line. [inf] (DOS 0x15a108) */
extern AstroPoint g_astro_distance_line_points;  /**< DOS 0x15a108 */
extern ClipRect g_astro_map_clip;  /**< DOS 0x159ec0: the whole screen [data] */
/** AstroPoint template for the course line. [inf] (DOS 0x15a114) */
extern AstroPoint g_astro_course_line_points;  /**< DOS 0x15a114 */
/** AstroPoint template for the space map. [inf] (DOS 0x15a120) */
extern AstroPoint g_astro_space_map_points;  /**< DOS 0x15a120 */
/** Sector coordinate A in the status text. [inf] (DOS 0x210298) */
/** Sector coordinate B. [inf] (DOS 0x21029c) */
/** Sector coordinate C. [inf] (DOS 0x2102a0) */
/** Non-zero when speed is limited. [inf] (DOS 0x210238) */
extern byte g_astro_speed_limited;  /**< DOS 0x210238 */
/** Table of body indices flagged by astro_mark_body. [inf] (DOS 0x15a178) */
extern long g_story_bodies[];  /**< DOS 0x15a178 */
/** The square of a galaxy-unit difference (inlined by the original). */
inline long square(long v) { return v * v; }
#define ASTRO_FILE "..\\astro\\astro.cpp"
/** astro.mrg. (DOS 0x210670) */
extern MrgFile *g_astro_mrg;  /**< DOS 0x210670: astro.mrg */
/** astro.mrg entry pointers. (DOS 0x210668) */
extern void **g_astro_images;  /**< DOS 0x210668: astro.mrg entry pointers */
extern AstroSector *g_sectors;  /**< DOS 0x210694: the sector table */
#define KNOWN_PLACE_COUNT 23
extern AstroKnownPlace g_known_places[KNOWN_PLACE_COUNT];  /**< DOS 0x159f38: fixed places of the story */
/** Second global astromap_pos built by phasanim_static_init. [inf] (DOS 0x210310) */
extern AstroBox g_astro_skip_place;  /**< DOS 0x210310: a place whose next sensor entry astro_sensor_entry skips */
/** sector.ast, loaded by astro_sector_name. (DOS 0x210330) */
extern char *g_sector_names;  /**< DOS 0x210330: sector.ast, loaded by astro_sector_name */
/** game time of the last speed-button step. (DOS 0x210768) */
extern long g_speed_click;  /**< DOS 0x210768: game time of the last speed-button step */
/** clock units until the next speed-button step (100 .. 24). (DOS 0x15a0f8) */
extern long g_speed_delay;  /**< DOS 0x15a0f8: clock units until the next speed-button step (100 .. 24) */
/* The crew's remarks when the ship enters a sector of another allegiance (astro_pick_remark): six tables, end to end. */
#define CREW_REMARKS 16
extern short g_remark_allegiances[CREW_REMARKS];   /**< DOS 0x15a12c: the Allegiance that the remark of trigger 0xd0 + i is about */
extern short g_remarks_neutral_zone[];             /**< DOS 0x15a14c: 5 trigger ids */
extern short g_remarks_romulan_space[];            /**< DOS 0x15a156: 4 trigger ids, before the Romulan invasion */
extern short g_remarks_romulan_invasion[];         /**< DOS 0x15a15e: 4 trigger ids, in Romulan space after it */
extern short g_remarks_nebula[];                   /**< DOS 0x15a166: 6 trigger ids */
extern short g_remarks_federation[];               /**< DOS 0x15a172: 2 trigger ids */
/** Global astromap_pos built by the static initialiser phasanim_static_init. [inf] (DOS 0x2102f0) */
extern AstroBox g_selected;  /**< DOS 0x2102f0 */
/** the destination's name (astro_plot_course). (DOS 0x2106c8) */
extern char g_course_name[];  /**< DOS 0x2106c8: the destination's name (astro_plot_course) */
/** . (DOS 0x21076c) */
extern AstroPoint g_ship_pos;  /**< DOS 0x21076c */
extern AstroScreen g_astro_screen;  /**< DOS 0x210258: the astrogation screen's state */
/** A screen rectangle: origin and size. */
struct AstroRect {
    long x;
    long y;
    long w;
    long h;
};
/** the five panel tabs' rectangles. (DOS 0x15a0a8) */
extern AstroRect g_panel_rects[];  /**< DOS 0x15a0a8: the five panel tabs' rectangles */
/** the space, sector and system tabs. (DOS 0x21069c) */
extern NewwinsWindow *g_screen_tabs[];  /**< DOS 0x21069c: the space, sector and system tabs */
/** astro.mrg entry of each tab, selected. (DOS 0x159d68) */
extern int g_tab_on_images[];  /**< DOS 0x159d68: astro.mrg entry of each tab, selected */
/** and not selected. (DOS 0x159d74) */
extern int g_tab_off_images[];  /**< DOS 0x159d74: and not selected */
/** the name of the selected place. (DOS 0x210708) */
extern char g_place_name[];  /**< DOS 0x210708: the name of the selected place */
/** how many of g_astro_screen.boxes. (DOS 0x210754) */
extern int g_box_count;  /**< DOS 0x210754: how many of g_astro_screen.boxes */
/** Per-body ushort flag table (index = body id at +2); bit 0 = route encounter already visited. [inf] (DOS 0x210758) */
extern ushort *g_body_states;  /**< DOS 0x210758: a state word per universe body (ast_stat body states); 8 scanned */
extern short *g_sector_body_base;       /**< DOS 0x21075c: first body-state index of each sector (513 entries) */
extern signed char g_departure_movie;   /**< DOS 0x159ebc: how many of the warp movies have been shown; up to 5 */
extern PlanetSize g_planet_sizes[];  /**< DOS 0x159ef6 */
/** the list of ships in open space (entries start with the object id). (DOS 0x2115cc) */
extern ListNode *g_galaxy_moves;  /**< DOS 0x2115cc: the list of ships in open space (entries start with the object id) */
/** a colour per sector allegiance. (DOS 0x159ece) */
extern short g_allegiance_colours[];  /**< DOS 0x159ed0: a colour per sector allegiance */
/** @brief The astrogation screens' refresh after the selection changed: recomputes, redraws the selection marker, the
 *  info panel text and the distance.  The original ends with a comparison of the panel against 1 that it never uses. */
#define ASTRO_REFRESH_SELECTION() \
  { \
    astro_selection_to_cursor(); \
    astro_selection_position(); \
    astro_update_distance(); \
    astro_update_travel_time(); \
    if (g_astro_screen.which_panel == ASTRO_PANEL_COURSE) {} \
  }
/** engine.spr. (DOS 0x210674) */
extern Sprite *g_engine_sprite;  /**< DOS 0x210674: engine.spr */
void astro_free_resource(void);
double astro_get_selection_distance(void);


/** Cells along an axis of the space grid and of a sector. */
#define SPACE_GRID_CELLS 8
#define SECTOR_GRID_CELLS 20
/** Body of the buttons that move the grid cursor up along an axis, wrapping. */
#define CURSOR_NEXT_CELL(axis) \
  if (g_astro_screen.which_screen == ASTRO_VIEW_SYSTEM) \
    return EVENT_DONE; \
  sound_play(g_astro_cursor_sound,sound_get_volume()); \
  if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) { \
  g_astro_screen.space_cell.axis++; \
  if (g_astro_screen.space_cell.axis >= SPACE_GRID_CELLS) \
    g_astro_screen.space_cell.axis -= SPACE_GRID_CELLS; \
  } \
  else { \
  g_astro_screen.sector_cell.axis++; \
  if (g_astro_screen.sector_cell.axis >= SECTOR_GRID_CELLS) \
    g_astro_screen.sector_cell.axis -= SECTOR_GRID_CELLS; \
  } \
  astro_cursor_moved(); \
  return EVENT_DONE;
/** Body of the buttons that move the grid cursor down along an axis, wrapping. */
#define CURSOR_PREVIOUS_CELL(axis) \
  if (g_astro_screen.which_screen == ASTRO_VIEW_SYSTEM) \
    return EVENT_DONE; \
  sound_play(g_astro_cursor_sound,sound_get_volume()); \
  if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) { \
  g_astro_screen.space_cell.axis--; \
  if (g_astro_screen.space_cell.axis < 0) \
    g_astro_screen.space_cell.axis += SPACE_GRID_CELLS; \
  } \
  else { \
  g_astro_screen.sector_cell.axis--; \
  if (g_astro_screen.sector_cell.axis < 0) \
    g_astro_screen.sector_cell.axis += SECTOR_GRID_CELLS; \
  } \
  astro_cursor_moved(); \
  return EVENT_DONE;

/* qsort() (DOS 0xb720d, clib3s.lib) is declared extern "C" in <stdlib.h>. */
void astro_update_max_warp(void);
int astro_tab_clicked(NewwinsWindow *window, WinHandler *tab);
long astro_rotate_clicked(NewwinsWindow *window,WinInput *ev);
void astro_cursor_moved(void);
int astro_cursor_next_x(void);
int astro_cursor_prev_x(void);
int astro_cursor_next_y(void);
int astro_cursor_prev_y(void);
int astro_cursor_next_z(void);
int astro_cursor_prev_z(void);
long astro_map_clicked(int window,int item,void *data);
long astro_close_course_panel(NewwinsWindow *window,WinInput *ev,WinInput *arg);
long astro_display_clicked(NewwinsWindow *window,WinInput *ev);
void astro_draw_speed(void);
long astro_speed_up(void);
long astro_speed_down(void);
bool astro_engage(signed char under_way);
long astro_open_course_panel(NewwinsWindow *window,WinInput *ev,WinInput *arg);
long astro_open_display_panel(NewwinsWindow *window,WinInput *ev,long arg);
void astro_open_resources(void);
void astro_close_resources(void);
void astro_selection_to_cursor(void);
void astro_selection_position(void);
void astro_draw_info_panel(void);
void astro_update_distance(void);
void astro_update_travel_time(void);
void astro_draw_planet_image(int kind,int image,signed char regenerate);
void astro_draw_cursor_cube(void);
void astro_draw_distance_line(void);
void astro_draw_system_view(void);
void astro_draw_station_panel(void);
void astro_draw_course_line(void);
void astro_draw_space_map(void);
void astro_draw_cursor_cell(void);
void astro_draw_ship_cell(void);
void astro_build_space_boxes(void);
void astro_build_sector_boxes(void);
char **astro_ship_text(Object *ship,short x,short y,short width);
bool astro_limit_speed(void);
void astro_set_moving(signed char moving);


/* Forward declarations, so that the functions can stay in address order. */
void astro_sensor_entry(AstroLocation *loc,int kind,void *window);
void astro_plot_course(signed char under_way);
void astro_create_windows(NewwinsWindow *parent);
void astro_find_at_point(AstroPoint where,AstroLocation *loc);
short astro_selection_kind(AstroBox *sel);
AstroPoint astro_cell_offset(AstroPoint *p);
double astro_point_key(int a,int b,int c);
int astro_box_of(AstroLocation *loc,short view);
short astro_place_kind(AstroLocation *loc);
short astro_place_size(AstroLocation *loc);
long astro_place_picture(AstroLocation *loc);
void astro_location_name(AstroLocation *loc,char *name);
bool astro_allegiance_shown(int filter, int allegiance);
int astro_box_at(int x,int y);
void astro_set_static_position(ushort sector,ushort system,ushort planet,ushort moon, ushort station,ushort body);

/** @brief Loads ast_stat.dat, the astrogation state: ship position and course, then at +0x25c the astrogation screen's settings
 *  (copied to 0x210258), the table of where each sector's bodies end (+0x2e0) and the body states (+0x6e2).
 *  Layout: github.com/discully/afinalunity AFU/AstroState.py.
 *  @note [asm] DOS 0x42f76. */
void astro_load_state(void)
{
  g_ast_stat = (AstroStat *)resmgr_load("ast_stat.dat",&g_ast_stat_script);
  FILE_NUMBERS(g_ast_stat,g_ast_stat_script,ASTRO_STAT_FIELDS);
  g_astro_screen.saved = &g_ast_stat->screen;
  *(AstroScreenSaved *)(&g_astro_screen) = *g_astro_screen.saved;
  g_sector_body_base = (short *)(g_astro_screen.saved + 1);
  g_body_states = (unsigned short *)(g_sector_body_base + SECTOR_COUNT + 1);
}

/** @brief Frees the astrogation screen's picture resource.
 *  @note DOS VA 0x42fdf, 31 bytes. */
void astro_free_resource(void)

{
  resmgr_free(g_ast_stat);
  return;
}

/** @note DOS VA 0x42ffe. */
int saveio_aststat(FILE *stream,int size)

{
  int result;
  
  result = -1;
  if (size == 0) {
    g_ast_stat->selected.sector = g_selected.loc.sector;
    g_ast_stat->selected.system = g_selected.loc.system;
    g_ast_stat->selected.planet = g_selected.loc.planet;
    g_ast_stat->selected.moon = g_selected.loc.moon;
    g_ast_stat->selected.station = g_selected.loc.station;
    g_ast_stat->selected.body = g_selected.loc.body;
    *g_astro_screen.saved = *(AstroScreenSaved *)(&g_astro_screen);
    if (record_write_as(g_ast_stat,g_ast_stat_script,1,stream,ASTRO_STAT_FIELDS) == 1) {
      result = g_ast_stat_script;
    }
  }
  else if (size == g_ast_stat_script) {
    if (record_read_as(g_ast_stat,size,1,stream,ASTRO_STAT_FIELDS) == 1) {
      result = size;
    }
    g_ast_stat->flags[0] = 1;
    g_selected.loc.sector = g_ast_stat->selected.sector;
    g_selected.loc.system = g_ast_stat->selected.system;
    g_selected.loc.planet = g_ast_stat->selected.planet;
    g_selected.loc.moon = g_ast_stat->selected.moon;
    g_selected.loc.station = g_ast_stat->selected.station;
    g_selected.loc.body = g_ast_stat->selected.body;
    *(AstroScreenSaved *)(&g_astro_screen) = *g_astro_screen.saved;
  }
  return result;
}

/** @note DOS VA 0x43197. */
/** @brief Plays a voice file (.vac), stopping the one before; with wait, waits until it ends or Esc is pressed.
 *  @note [asm] DOS 0x43197. */
void voice_play(char *name,int wait)
{
  if (g_current_voice != 0) {
    sound_free_sample(g_current_voice);
  }
  g_current_voice = sound_open_stream(0,name,0,0,g_sound_volume);
  if (wait != 0) {
    if (g_current_voice != 0) {
      do {
        if (!sound_is_playing(g_current_voice)) break;
        newwins_run_window_events(&g_main_window,RUN_ONCE);
        screen_update_frame();
      } while (key_read() != CHAR_ESC);
      sound_free_sample(g_current_voice);
      g_current_voice = 0;
    }
  }
}

/** @brief Sets the maximum warp (astrogation state +0xc, hundredths of warp) from the engines: 1.0 + 0.1 per level of
 *  damage_propulsion_rating(0), rounded down to a tenth, and 9.4 when out of range.
 *  @note [asm] DOS 0x43235, Mac 0x102d34. */
void astro_update_max_warp(void)
{
  g_astro_screen.max_warp = damage_propulsion_rating(0) * 10 + WARP(1);
  g_astro_screen.max_warp -= g_astro_screen.max_warp % WARP_STEP;
  if (g_astro_screen.max_warp > MAX_CRUISE_WARP || g_astro_screen.max_warp < 0) {
    g_astro_screen.max_warp = MAX_CRUISE_WARP;
  }
}

/** Sets the warp factor that came with a course from another screen. */
#define TAKE_COURSE_WARP() \
  if (g_course_warp != 0) { \
    if (g_course_warp == MAX_WARP) { \
      astro_update_max_warp(); \
      g_astro_screen.warp = g_astro_screen.max_warp; \
    } \
    else { \
      g_astro_screen.warp = g_course_warp; \
    } \
    g_course_warp = 0; \
  }

/** Brings the cursor, the distance, the time and the click areas of the current view up to date. */
#define REFRESH_STAR_MAP() \
  astro_selection_to_cursor(); \
  astro_selection_position(); \
  astro_update_distance(); \
  astro_update_travel_time(); \
  object_move_in_galaxy(); \
  g_astro_drawn_planet_kind = -1; \
  g_astro_drawn_planet_image = -1; \
  switch (g_astro_screen.which_screen) { \
  case ASTRO_VIEW_SPACE: \
    astro_build_space_boxes(); \
    break; \
  case ASTRO_VIEW_SECTOR: \
    astro_build_sector_boxes(); \
    break; \
  case ASTRO_VIEW_SYSTEM: \
    astro_build_system_boxes(); \
    break; \
  }

/** @note DOS VA 0x43295. */
/** @brief Opens the astrogation screen on where the ship is: selects that place (0x2102f0), chooses the sector or system
 *  screen, applies a pending warp setting (0x210354; 0x3de means the maximum), draws, and writes the place's name (0x210708).
 *  @note [asm] DOS 0x43295. */
void astro_open(void)
{
  AstroSystem *system;
  AstroPlanet *planet;
  AstroMoon *moon;
  AstroBody *body;
  AstroStation *sector_station;
  AstroSector *sector;
  int kind;
  AstroStation *station;
  short system_index;
  short sector_index;
  short moon_index;
  short station_index;
  short body_index;
  short planet_index;

  if ((short)(g_course_place.kind & KIND_GROUP) == (short)KIND_GROUP_BODY) {
    sector_index = g_course_place.sector;
    system_index = g_course_place.system;
    planet_index = g_course_place.planet;
    moon_index = -1;
    station_index = -1;
    body_index = g_course_place.index;
  }
  else {
    sector_index = g_course_place.sector;
    system_index = g_course_place.system;
    planet_index = g_course_place.planet;
    moon_index = -1;
    station_index = g_course_place.index;
    body_index = -1;
  }
  if (sector_index != -1) {
    g_selected.loc.sector = sector_index;
    g_selected.loc.system = system_index;
    g_selected.loc.planet = planet_index;
    g_selected.loc.moon = moon_index;
    g_selected.loc.station = station_index;
    g_selected.loc.body = body_index;
    g_astro_screen.which_screen = ASTRO_VIEW_SECTOR;
    kind = astro_selection_kind(&g_selected);
    if (KIND_IS_SYSTEM(kind)) {
      kind = astro_place_kind(&g_selected.loc);
      if (kind != -1)
        g_astro_screen.which_screen = ASTRO_VIEW_SYSTEM;
    }
  }
  else if (g_selected.loc.system != -1 || g_selected.loc.station != -1 || g_selected.loc.body != -1) {
    if (g_selected.loc.planet == -1)
      g_astro_screen.which_screen = ASTRO_VIEW_SECTOR;
    else
      g_astro_screen.which_screen = ASTRO_VIEW_SYSTEM;
    kind = astro_selection_kind(&g_selected);
    if (KIND_IS_SYSTEM(kind)) {
      kind = astro_place_kind(&g_selected.loc);
      if (kind != -1)
        g_astro_screen.which_screen = ASTRO_VIEW_SYSTEM;
    }
  }
  REFRESH_STAR_MAP();
  g_course_pending = 0;
  TAKE_COURSE_WARP();
  g_astro_screen.which_panel = ASTRO_PANEL_COURSE;
  astro_open_course_panel(0,0,0);
  sector = &g_sectors[g_selected.loc.sector];
  if (KIND_IS_SYSTEM(kind)) {
    system = &sector->systems[g_selected.loc.system];
    kind = astro_place_kind(&g_selected.loc);
    if (kind != -1) {
      universe_gen_planets(system,g_selected.loc.sector);
      planet = &system->planets[g_selected.loc.planet];
      if (kind == ASTRO_KIND_PLANET) {
        strcpy(g_place_name,universe_planet_name(planet));
      }
      else if (kind == ASTRO_KIND_MOON) {
        moon = &planet->moons[g_selected.loc.moon];
        strcpy(g_place_name,universe_moon_name(moon));
      }
      else if (kind == ASTRO_KIND_STARBASE || kind == ASTRO_KIND_OUTPOST) {
        station = system->station;
        strcpy(g_place_name,station->name);
      }
      universe_free_planets(system);
    }
    else {
      strcpy(g_place_name,universe_system_name(system));
    }
  }
  else if (KIND_IS_STATION(kind)) {
    if (kind == ASTRO_KIND_STARBASE || kind == ASTRO_KIND_OUTPOST) {
      system = &sector->systems[g_selected.loc.system];
      strcpy(g_place_name,system->station->name);
    }
    else {
      sector_station = &sector->stations[g_selected.loc.station];
      strcpy(g_place_name,sector_station->name);
    }
  }
  else if (KIND_IS_BODY(kind)) {
    body = &sector->bodies[g_selected.loc.body];
    strcpy(g_place_name,body->name);
  }
  else {
    strcpy(g_place_name,astro_sector_name(g_selected.loc.sector));
  }
  astro_sensor_entry(&g_selected.loc,kind,g_place_name);
  g_astro_skip_place = g_selected;
  g_astro_map_window->flags |= WIN_REDRAW;
  astro_draw_screen_tabs(0,0,0);
}

/** @brief Set, the map is about to engage a course of the story by itself: the buttons for the bridge, the computer and engineering are off, and
 *  warp is chosen. Clear, the buttons are on again.
 *  @note [asm] DOS 0x43772.
 *  @note Mac TrekGame.ppc: 0x103250.
 *  @note DOS VA 0x43772, 97 bytes. */
void astro_set_automatic(signed char on)
{
  g_astro_automatic = on;
  if (g_astro_automatic) {
    g_astro_space_view_button->flags |= WIN_DISABLED;
    g_astro_computer_button->flags |= WIN_DISABLED;
    g_astro_engineering_button->flags |= WIN_DISABLED;
    g_astro_screen.speed_mode = 0;
  }
  else {
    g_astro_space_view_button->flags &= ~WIN_DISABLED;
    g_astro_computer_button->flags &= ~WIN_DISABLED;
    g_astro_engineering_button->flags &= ~WIN_DISABLED;
  }
  return;
}

/** @note DOS VA 0x437d3. */
/** @brief The astrogation screen's idle tick: spins the space view, keeps the system view's fractal
 *  backdrop drawn, and once per pass (re-entry guarded) moves the galaxy, runs triggers and the bridge.
 *  @return -1, or bridge_dispatch_pending's result, or astro_engage_pressed's when the screen closes. */
int astro_idle_tick(void)
{
  int result;
  int angle;

  result = -1;
  if (g_astro_screen.which_screen != ASTRO_VIEW_SYSTEM) {
    if (g_astro_screen.rotating) {
      angle = (short)(((g_game_clock - g_astro_screen.spin_start) / SPIN_UNITS_PER_DEGREE) % DEGREES);
      if (g_astro_screen.spin_elevation_dir) {
        g_astro_screen.elevation = g_astro_screen.spin_elevation +
            (g_astro_screen.spin_elevation_dir > 0 ? angle : -angle);
        if (g_astro_screen.elevation < 0)
          g_astro_screen.elevation += DEGREES;
        else if (g_astro_screen.elevation >= DEGREES)
          g_astro_screen.elevation -= DEGREES;
      }
      if (g_astro_screen.spin_azimuth_dir) {
        g_astro_screen.azimuth = g_astro_screen.spin_azimuth +
            (g_astro_screen.spin_azimuth_dir > 0 ? angle : -angle);
        if (g_astro_screen.azimuth < 0)
          g_astro_screen.azimuth += DEGREES;
        else if (g_astro_screen.azimuth >= DEGREES)
          g_astro_screen.azimuth -= DEGREES;
      }
      g_astro_map_window->flags |= WIN_REDRAW;
    }
    else if (g_galaxy_moves != 0 || g_ast->moving) {
      g_astro_map_window->flags |= WIN_REDRAW;
    }
  }
  else if (!g_globe_gen_params.outdated) {
    g_globe_gen_params.spin();
    g_globe_gen_params.render(0);
    screen_draw_image(GLOBE_PLACE,g_globe_gen_params.image_pixels());
    screen_mark_dirty(PLANET_PICTURE);
  }
  if (g_astro_idle_enabled == 0) {
    g_astro_idle_enabled = 1;
    viewscr_refresh();
    object_move_in_galaxy();
    awayteam_pump(1);
    g_astro_idle_counter++;
    if ((g_astro_idle_counter % 0x10 == 0) || g_pending_hail.conversation != -1) {
      viewscr_refresh();
      trigger_tick(0);
      if (g_astro_automatic) {
        astro_set_automatic(0);
        g_astro_idle_enabled = 0;
        return astro_engage_pressed(g_astro_course_window,0,0);
      }
      result = bridge_dispatch_pending();
      if (g_course_pending != 0) {
        astro_open();
        astro_set_automatic(1);
      }
      if (g_ast->moving)
        astro_draw_ship_cell();
    }
    g_astro_idle_enabled = 0;
  }
  return result;
}

/** @note DOS VA 0x43a75. */
/** @brief A screen tab's click handler: switches the astrogation view to the tab's screen (space, sector or
 *  system), redraws, and marks the window and the tab for repaint.
 *  @param window the tab's window.  @param tab its event; the argument is the tab's screen.
 *  @return -2 (handled). */
int astro_tab_clicked(NewwinsWindow *window, WinHandler *tab)
{
  switch (g_astro_screen.which_screen = (AstroView)tab->arg) {
  case ASTRO_VIEW_SPACE:
    astro_build_space_boxes();
    break;
  case ASTRO_VIEW_SECTOR:
    astro_build_sector_boxes();
    break;
  case ASTRO_VIEW_SYSTEM:
    astro_build_system_boxes();
    g_globe_gen_params.stale = 1;
    g_globe_gen_params.outdated = 1;
    g_astro_drawn_planet_kind = -1;
    g_astro_drawn_planet_image = -1;
    break;
  }
  astro_draw_info_panel();
  g_astro_map_window->flags |= WIN_REDRAW;
  window->flags |= WIN_REDRAW;
  return EVENT_DONE;
}

/** @brief Draws the three screen tabs (space, sector, system), the current one highlighted.  A window callback.
 *  @note [asm] DOS 0x43b17.
 *  @note DOS VA 0x43b17, 247 bytes. */
int astro_draw_screen_tabs(int window,int item,int event)
{
  int i;

  for (i = 0; i < 3; ++i) {
    screen_draw_image(g_screen_tabs[i]->rect.left,g_screen_tabs[i]->rect.top,
                   g_astro_images[g_astro_screen.which_screen == i ? g_tab_on_images[i] : g_tab_off_images[i]]);
    screen_mark_dirty(g_screen_tabs[i]->rect.left,g_screen_tabs[i]->rect.top,g_screen_tabs[i]->rect.bottom,g_screen_tabs[i]->rect.bottom);
  }
  return EVENT_PASS_ON;
}

/** @brief Window callback: draws the tab picture for the event's item number (0-4).
 *  @note DOS VA 0x43c0e, 206 bytes. */
int astro_draw_tab_image(NewwinsWindow *window,WinHandler *item)
{
  void *image;

  switch (item->arg) {
  case ASTRO_TURN_UP:
    image = g_astro_images[MAP_ART_TURN_UP];
    break;
  case ASTRO_TURN_DOWN:
    image = g_astro_images[MAP_ART_TURN_DOWN];
    break;
  case ASTRO_TURN_RIGHT:
    image = g_astro_images[MAP_ART_TURN_ARROW_LEFT];
    break;
  case ASTRO_TURN_LEFT:
    image = g_astro_images[MAP_ART_TURN_ARROW_RIGHT];
    break;
  case ASTRO_TURN_STOP:
    image = g_astro_images[MAP_ART_TURN_STOP];
    break;
  }
  screen_draw_image(window->rect.left,window->rect.top,image);
  screen_mark_dirty(window->rect.left,window->rect.top,window->rect.right,window->rect.bottom);
  return EVENT_PASS_ON;
}

/** @brief The space view's rotate buttons (item 0/1 elevation up/down, 2/3 azimuth up/down, 4 stop or reset).  A click
 *  within 0x3c clock units of the last one starts the view spinning that way (spin_*_dir 3 or -3); a single click turns it
 *  by 3 degrees.  Button 4 stops a spin, or resets the view to (3, 6).  Draws the pressed button and marks the map and the
 *  button bar for redraw.
 *  @return -1.
 *  @note [asm] DOS 0x43cf0. */
long astro_rotate_clicked(NewwinsWindow *window,WinInput *ev)
{
  bool fast = g_astro_rotate_clock + DOUBLE_CLICK_UNITS > g_game_clock ? (bool)1 : (bool)0;
  void *image;

  sound_play(g_astro_button_sound,sound_get_volume());
  switch (ev->x) {
  case ASTRO_TURN_UP:
    if (!fast) {
      g_astro_screen.rotating = 0;
      g_astro_screen.elevation += TURN_STEP;
      if (g_astro_screen.elevation >= DEGREES)
        g_astro_screen.elevation -= DEGREES;
      g_astro_screen.spin_elevation_dir = 0;
    }
    else {
      g_astro_screen.rotating = 1;
      g_astro_screen.spin_start = g_game_clock;
      g_astro_screen.spin_elevation_dir = TURN_STEP;
    }
    image = g_astro_images[MAP_ART_TURN_UP_PRESSED];
    break;
  case ASTRO_TURN_DOWN:
    if (!fast) {
      g_astro_screen.rotating = 0;
      g_astro_screen.elevation -= TURN_STEP;
      if (g_astro_screen.elevation < 0)
        g_astro_screen.elevation += DEGREES;
      g_astro_screen.spin_elevation_dir = 0;
    }
    else {
      g_astro_screen.rotating = 1;
      g_astro_screen.spin_start = g_game_clock;
      g_astro_screen.spin_elevation_dir = -TURN_STEP;
    }
    image = g_astro_images[MAP_ART_TURN_DOWN_PRESSED];
    break;
  case ASTRO_TURN_RIGHT:
    if (!fast) {
      g_astro_screen.rotating = 0;
      g_astro_screen.azimuth += TURN_STEP;
      if (g_astro_screen.azimuth >= DEGREES)
        g_astro_screen.azimuth -= DEGREES;
      g_astro_screen.spin_azimuth_dir = 0;
    }
    else {
      g_astro_screen.rotating = 1;
      g_astro_screen.spin_start = g_game_clock;
      g_astro_screen.spin_azimuth_dir = TURN_STEP;
    }
    image = g_astro_images[MAP_ART_TURN_ARROW_LEFT_PRESSED];
    break;
  case ASTRO_TURN_LEFT:
    if (!fast) {
      g_astro_screen.rotating = 0;
      g_astro_screen.azimuth -= TURN_STEP;
      if (g_astro_screen.azimuth < 0)
        g_astro_screen.azimuth += DEGREES;
      g_astro_screen.spin_azimuth_dir = 0;
    }
    else {
      g_astro_screen.rotating = 1;
      g_astro_screen.spin_azimuth_dir = -TURN_STEP;
    }
    image = g_astro_images[MAP_ART_TURN_ARROW_RIGHT_PRESSED];
    break;
  case ASTRO_TURN_STOP:
    if (g_astro_screen.rotating) {
      g_astro_screen.rotating = 0;
      g_astro_screen.spin_azimuth_dir = 0;
      g_astro_screen.spin_elevation_dir = 0;
    }
    else {
      g_astro_screen.elevation = START_ELEVATION;
      g_astro_screen.azimuth = START_AZIMUTH;
    }
    image = g_astro_images[MAP_ART_TURN_STOP_PRESSED];
    break;
  }
  g_astro_screen.spin_start = g_game_clock;
  g_astro_screen.spin_azimuth = g_astro_screen.azimuth;
  g_astro_screen.spin_elevation = g_astro_screen.elevation;
  screen_draw_image(window->rect.left,window->rect.top,image);
  screen_mark_dirty(window->rect.left,window->rect.top,window->rect.right,window->rect.bottom);
  screen_update_frame();
  cpputils_delay(1);
  if (g_astro_screen.which_screen != ASTRO_VIEW_SYSTEM)
    g_astro_map_window->flags |= WIN_REDRAW;
  window->flags |= WIN_REDRAW;
  g_astro_rotate_clock = g_game_clock;
  return EVENT_PASS_ON;
}

/** @brief After the cursor moved: finds the place under the cursor and makes it the selection.  In the space view that is
 *  the sector of the space cell (universe_sector_index); otherwise the known system, body or station at the galaxy point of the
 *  sector cell (astro_find_at_point).  The system view also clears the selected system.  Then redraws (map dirty bit 4).
 *  @note [asm] DOS 0x43fdc. */
void astro_cursor_moved(void)
{
  AstroPoint where;

  g_astro_screen.selected_sector = universe_sector_index(g_astro_screen.space_cell.x,g_astro_screen.space_cell.y,g_astro_screen.space_cell.z);
  if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
    g_selected.clear();
    g_selected.loc.sector = g_astro_screen.selected_sector;
    astro_selection_to_cursor();
    astro_selection_position();
  }
  else {
    g_selected.clear_places();
    where.x = g_astro_screen.sector_cell.x + g_astro_screen.space_cell.x * CELL_LIGHT_YEARS;
    where.y = g_astro_screen.sector_cell.y + g_astro_screen.space_cell.y * CELL_LIGHT_YEARS;
    where.z = g_astro_screen.sector_cell.z + g_astro_screen.space_cell.z * CELL_LIGHT_YEARS;
    astro_find_at_point(where,&g_selected.loc);
    astro_selection_position();
  }
  if (g_astro_screen.which_screen == ASTRO_VIEW_SYSTEM) {
    g_globe_gen_params.outdated = 0;
    g_selected.loc.system = -1;
  }
  astro_draw_info_panel();
  g_astro_map_window->flags |= WIN_REDRAW;
  astro_update_distance();
  astro_update_travel_time();
}

/** @brief Moves the grid cursor one cell up along x, wrapping (space grid 8 cells, sector grid 20); a button callback.
 *  Does nothing on the system view.
 *  @return -2 (handled).
 *  @note DOS VA 0x440d7, 127 bytes. */
int astro_cursor_next_x(void)
{
  CURSOR_NEXT_CELL(x);
}

/** @brief Moves the grid cursor one cell down along x, wrapping (space grid 8 cells, sector grid 20); a button callback.
 *  Does nothing on the system view.
 *  @return -2 (handled).
 *  @note DOS VA 0x44156, 127 bytes. */
int astro_cursor_prev_x(void)
{
  CURSOR_PREVIOUS_CELL(x);
}

/** @brief Moves the grid cursor one cell up along y, wrapping (space grid 8 cells, sector grid 20); a button callback.
 *  Does nothing on the system view.
 *  @return -2 (handled).
 *  @note DOS VA 0x441d5, 127 bytes. */
int astro_cursor_next_y(void)
{
  CURSOR_NEXT_CELL(y);
}

/** @brief Moves the grid cursor one cell down along y, wrapping (space grid 8 cells, sector grid 20); a button callback.
 *  Does nothing on the system view.
 *  @return -2 (handled).
 *  @note DOS VA 0x44254, 127 bytes. */
int astro_cursor_prev_y(void)
{
  CURSOR_PREVIOUS_CELL(y);
}

/** @brief Moves the grid cursor one cell up along z, wrapping (space grid 8 cells, sector grid 20); a button callback.
 *  Does nothing on the system view.
 *  @return -2 (handled).
 *  @note DOS VA 0x442d3, 127 bytes. */
int astro_cursor_next_z(void)
{
  CURSOR_NEXT_CELL(z);
}

/** @brief Moves the grid cursor one cell down along z, wrapping (space grid 8 cells, sector grid 20); a button callback.
 *  Does nothing on the system view.
 *  @return -2 (handled).
 *  @note DOS VA 0x44352, 127 bytes. */
int astro_cursor_prev_z(void)
{
  CURSOR_PREVIOUS_CELL(z);
}

/** @brief Window callback: redraws the sector grid, the cursor cell and the ship's cell.
 *  @note DOS VA 0x443d1, 44 bytes. */
int astro_redraw_space_cells(void)

{
  astro_redraw_sector_grid();
  astro_draw_cursor_cell();
  astro_draw_ship_cell();
  return EVENT_PASS_ON;
}

/** @brief Click on the map. Space view: the clicked point (map origin (100, 90), 200x180 pixels) picks the 8x8 space
 *  cell, selects its sector, or the click box under the mouse; then the selection, distance, travel time and alignment
 *  are refreshed. Sector and system views: selects the click box under the mouse (on the system view only boxes that
 *  are not a body). Sets the redraw bit 4 of the window at DOS 0x2106a8.
 *  @return -1.
 *  @note [asm] DOS 0x443fd. */
long astro_map_clicked(int window,int item,void *data)
{
  WinInput *ev = (WinInput *)data;
  int x;
  int y;
  int box;

  if (g_astro_screen.boxes) {
    if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
      x = ev->x - 100;
      y = ev->y - 90;
      if (x < 0)
        x = 0;
      else if (x > 199)
        x = 199;
      if (y < 0)
        y = 0;
      else if (y > 179)
        y = 179;
      x = (x << 3) / 200;
      y = 7 - (y << 3) / 180;
      g_astro_screen.space_cell.x = (short)x;
      g_astro_screen.space_cell.y = (short)y;
      g_selected.clear();
      g_selected.loc.sector = universe_sector_index(g_astro_screen.space_cell.x,g_astro_screen.space_cell.y,g_astro_screen.space_cell.z);
      box = astro_box_at(ev->x,ev->y);
      if (box != -1)
        g_selected = g_astro_screen.boxes[box];
      astro_selection_to_cursor();
      astro_selection_position();
      astro_update_distance();
      astro_update_travel_time();
      astro_draw_info_panel();
      g_astro_map_window->flags |= WIN_REDRAW;
    }
    else {
      box = astro_box_at(ev->x,ev->y);
      if (box != -1) {
        if (g_astro_screen.which_screen == ASTRO_VIEW_SYSTEM) {
          if (g_astro_screen.boxes[box].loc.body == -1) {
            g_selected = g_astro_screen.boxes[box];
            astro_selection_position();
          }
        }
        else {
          g_selected = g_astro_screen.boxes[box];
          astro_selection_to_cursor();
          astro_selection_position();
        }
        astro_update_distance();
        astro_update_travel_time();
        astro_draw_info_panel();
        g_astro_map_window->flags |= WIN_REDRAW;
      }
    }
  }
  return EVENT_PASS_ON;
}

/** @brief Button callback of the first screen tab: ends the window loop with result 0.
 *  @note DOS VA 0x44607, 29 bytes. */
int astro_result_space(void)

{
  return 0;
}

/** @brief Button callback of the second screen tab: goes to the computer.
 *  @note DOS VA 0x44624, 29 bytes. */
int astro_open_computer(void)

{
  return SCREEN_COMPUTER;
}

/** @brief Button callback of the third screen tab: goes to engineering.
 *  @note DOS VA 0x44641, 29 bytes. */
int astro_open_engineering(void)

{
  return SCREEN_ENGINEERING;
}

/** @brief Closes the course panel: hides engine.spr, deletes the two course windows (0x210678 with its button bar
 *  0x2106ac, and 0x21067c), shows the info panel again and redraws the panel area.
 *  @return -1.
 *  @note [asm] DOS 0x4465e. */
long astro_close_course_panel(NewwinsWindow *window,WinInput *ev,WinInput *arg)
{
  g_engine_sprite->hide_sprite();
  if (g_astro_course_panel != 0) {
    delete g_astro_course_panel;
    g_astro_course_panel = 0;
    g_astro_warp_impulse_button = 0;
  }
  if (g_astro_display_panel != 0) {
    delete g_astro_display_panel;
    g_astro_display_panel = 0;
  }
  g_astro_screen.which_panel = ASTRO_PANEL_INFO;
  screen_draw_image(INFO_PANEL,g_astro_images[MAP_ART_INFO_PANEL]);
  cpputils_fill_rect(INFO_TEXT,COLOR_BLACK);
  screen_mark_dirty(INFO_AREA);
  astro_draw_info_panel();
  return EVENT_PASS_ON;
}

/** @brief Shows the sensor entry of the place loc in window, or, when loc is the place at DOS 0x210310 (set by the
 *  caller to suppress one entry), clears that place instead.  kind is passed on as a signed char.  Frees the sprite at
 *  0x210334 afterwards.
 *  @note [asm] DOS 0x44776. */
void astro_sensor_entry(AstroLocation *loc,int kind,void *window)
{
  if (g_astro_skip_place.loc.sector == loc->sector && g_astro_skip_place.loc.system == loc->system && g_astro_skip_place.loc.planet == loc->planet
      && g_astro_skip_place.loc.moon == loc->moon && g_astro_skip_place.loc.station == loc->station && g_astro_skip_place.loc.body == loc->body) {
    g_astro_skip_place.loc.sector = -1;
    g_astro_skip_place.loc.system = -1;
    g_astro_skip_place.loc.planet = -1;
    g_astro_skip_place.loc.moon = -1;
    g_astro_skip_place.loc.station = -1;
    g_astro_skip_place.loc.body = -1;
  }
  else {
    sensor_add_entry((char *)window,g_bridge_pending_log_text,0,g_warp_state.get_course(),loc,kind);
    if (g_bridge_pending_log_text != 0) {
      mem_free(g_bridge_pending_log_text,"..\\astro\\astro.cpp",0x674);
      g_bridge_pending_log_text = 0;
    }
  }
}

/** Fills in a route from one place of a system to another. */
#define ROUTE_WITHIN_SYSTEM() \
  route.space.x = from.x; \
  route.space.y = from.y; \
  route.space.z = from.z; \
  route.sector.z = to.z; \
  route.sector.y = to.y; \
  route.sector.x = to.x

/** A journey takes at least 25 days at warp, 8.5 at impulse. */
#define LIMIT_JOURNEY_DAYS(days) \
  switch (g_astro_screen.speed_mode) { \
    case SPEED_WARP: \
      if (days < 25.0) { \
        days = 25.0; \
      } \
      break; \
    case SPEED_IMPULSE: \
      if (days < 8.5) { \
        days = 8.5; \
      } \
      break; \
  }

/** @brief Sets course for the place selected on the astrogation screen (g_selected): works out its name (g_course_name),
 *  the system-level position (route.space) and the position inside the system (route.sector), builds the course record
 *  (AstroCourse, when under way or for a body) and shows the place's description; then fills the journey in
 *  ast_stat (origin = here, destination, start time, duration in days with the warp/impulse minimum, straight-line
 *  distance), starts moving, adds the sensor entry and records the destination place, kind and name.
 *  Kinds: -1 a point in open space, 0x20 a system (0x21 planet, 0x22 moon, 0x83/0x84 its station),
 *  0x80 a station in open space, 0x40 a body (asteroid field, nebula...).
 *  @param under_way the ship is already moving (astro_engage): then the course record is handed to warp_state_set_course and
 *         encountr_schedule_route_triggers.
 *  @note [asm] DOS 0x44880. The parameter must be `signed char`: as an `int` (cast at each use) Watcom size-sorts
 *  the frame instead of allocating each local as it is declared. */
void astro_plot_course(signed char under_way)
{
  AstroCourse *course = 0;
  AstroCoordPair route;
  AstroCoordPair pair2;
  AstroCoordPair pair3;

  route.set(0,0,0,0,0,0);
  screen_save_text_state();
  screen_select_font(FONT_BLUE);
  char unused_text[4];

  unused_text[0] = 0;
  AstroSector *sector;

  sector = &g_sectors[g_selected.loc.sector];
  float days;

  short kind = astro_selection_kind(&g_selected);
  AstroSystem *system;
  AstroPlanet *planet;
  AstroPoint from;

  {
    AstroPoint to;

    if (kind != -1) {
      if (KIND_IS_SYSTEM(kind)) {
        system = &sector->systems[g_selected.loc.system];
        kind = astro_place_kind(&g_selected.loc);
        if (kind != -1) {
          universe_gen_planets(system,g_selected.loc.sector);
          planet = &system->planets[g_selected.loc.planet];
          if (kind == ASTRO_KIND_PLANET) {
            strcpy(g_course_name,universe_planet_name(planet));
            from = system->pos;
            to = planet->pos;
            ROUTE_WITHIN_SYSTEM();
            course = new (ASTRO_FILE,0x6b9) AstroCourse(universe_planet_name(planet),from,to,0,-1,g_selected.loc.sector,ASTRO_KIND_PLANET,
                                                      g_selected.loc.system,g_selected.loc.planet,
                                                      ((unsigned short)(g_body_states[system->id] & BODY_EXPLORED)) ? (signed char)1 : (signed char)0,astro_course_default_flag());
            universe_describe_planet(sector,system,planet,0,INFO_MARGIN,INFO_WIDTH,INFO_LINES);
            g_bridge_pending_log_text = util_strdup(g_universe_text_buf);
            universe_free_text(planet);
          }
          else if (kind == ASTRO_KIND_MOON) {
            AstroMoon *moon = &planet->moons[g_selected.loc.moon];
            from = system->pos;
            to = moon->pos;
            ROUTE_WITHIN_SYSTEM();
            strcpy(g_course_name,universe_moon_name(moon));
            course = new (ASTRO_FILE,0x6d2) AstroCourse(universe_moon_name(moon),from,to,0,-1,g_selected.loc.sector,ASTRO_KIND_MOON,
                                                      g_selected.loc.system,g_selected.loc.planet,
                                                      moon->id_flags & MOON_KNOWN,astro_course_default_flag());
            universe_describe_moon(moon,INFO_MARGIN,INFO_WIDTH,INFO_LINES);
            g_bridge_pending_log_text = util_strdup(g_universe_text_buf);
            universe_free_text(moon);
          }
          else if (kind == ASTRO_KIND_STARBASE || kind == ASTRO_KIND_OUTPOST) {
            AstroStation *station = system->station;
            if (station == 0) {
              sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
            }
            from = system->pos;
            to = station->pos;
            ROUTE_WITHIN_SYSTEM();
            strcpy(g_course_name,station->name);
            course = new (ASTRO_FILE,0x6ef) AstroCourse(station->name,from,to,0,-1,g_selected.loc.sector,kind,
                                                      g_selected.loc.system,g_selected.loc.planet,1,astro_course_default_flag());
#if defined(FIX_1995_BUGS)
            universe_describe_station(station,INFO_MARGIN,INFO_WIDTH,INFO_LINES,system);
#else
            universe_describe_station((AstroStation *)&station,INFO_MARGIN,INFO_WIDTH,INFO_LINES,system);  /* [asm] 0x44e57: the original passes the address of its local, not the station */
#endif
            g_bridge_pending_log_text = util_strdup(g_universe_text_buf);
            universe_free_text(station);
          }
          universe_free_planets(system);
        }
        else {
          from = system->pos;
          SET_ROUTE_FROM(from, to, route);
          strcpy(g_course_name,universe_system_name(system));
          course = new (ASTRO_FILE,0x70a) AstroCourse(universe_system_name(system),from,to,0,-1,g_selected.loc.sector,ASTRO_KIND_SYSTEM,
                                                    g_selected.loc.system,-1,
                                                    ((unsigned short)(g_body_states[system->id] & BODY_KNOWN) == (unsigned short)BODY_KNOWN) ? (signed char)1 : (signed char)0,astro_course_default_flag());
          universe_system_text(system,g_selected.loc.sector,INFO_MARGIN,INFO_WIDTH,INFO_LINES);
          g_bridge_pending_log_text = util_strdup(g_universe_text_buf);
          universe_free_text(system);
        }
      }
      else if (KIND_IS_STATION(kind)) {
        AstroStation *station = &sector->stations[g_selected.loc.station];
        strcpy(g_course_name,station->name);
        from = station->pos;
        SET_ROUTE_FROM(from, to, route);
        course = new (ASTRO_FILE,0x725) AstroCourse(station->name,from,to,0,-1,g_selected.loc.sector,kind,
                                                  g_selected.loc.station,-1,1,astro_course_default_flag());
      }
      else if (KIND_IS_BODY(kind)) {
        AstroBody *body = &sector->bodies[g_selected.loc.body];
        if (body == 0) {
          sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
        }
        from = body->pos;
        SET_ROUTE_FROM(from, to, route);
        if (((unsigned short)(g_body_states[body->id] & BODY_KNOWN) == (unsigned short)BODY_KNOWN) ? 1 : 0) {
          strcpy(g_course_name,body->name);
        }
        else {
          strcpy(g_course_name,astro_sector_name(g_selected.loc.sector));
        }
        course = new (ASTRO_FILE,0x73d) AstroCourse(g_course_name,from,to,body->encounter,-1,g_selected.loc.sector,kind,
                                                  g_selected.loc.body,-1,
                                                  ((unsigned short)(g_body_states[body->id] & BODY_KNOWN) == (unsigned short)BODY_KNOWN) ? (signed char)1 : (signed char)0,astro_course_default_flag());
        universe_describe_phenomenon(body,INFO_MARGIN,INFO_WIDTH,INFO_LINES);
        g_bridge_pending_log_text = util_strdup(g_universe_text_buf);
        universe_free_text(body);
      }
    }
    else {
      from.x = g_astro_screen.space_cell.x * CELL_LIGHT_YEARS + g_astro_screen.sector_cell.x;
      from.y = g_astro_screen.space_cell.y * CELL_LIGHT_YEARS + g_astro_screen.sector_cell.y;
      from.z = g_astro_screen.space_cell.z * CELL_LIGHT_YEARS + g_astro_screen.sector_cell.z;
      SET_ROUTE_FROM(from, to, route);
      strcpy(g_course_name,astro_sector_name(g_selected.loc.sector));
      if (under_way) {
        course = new (ASTRO_FILE,0x75b) AstroCourse(0,from,to,0,-1,g_selected.loc.sector,-1,-1,-1,0,astro_course_default_flag());
      }
    }
    if (under_way) {
      g_warp_state.set_course(course);
      encountr_schedule_route_triggers(&g_ast->current_space,course,g_sectors,g_astro_screen.warp);
    }
    (*g_ast).origin_space = g_ast->current_space;
  }
  g_ast->destination_space.x = route.space.x;
  g_ast->destination_space.y = route.space.y;
  g_ast->destination_space.z = route.space.z;
  {
    g_ast->destination_system.z = route.sector.z;
    g_ast->destination_system.y = route.sector.y;
    g_ast->destination_system.x = route.sector.x;
    g_ast->journey_start = g_game_clock;
    days = (float)g_astro_screen.distance_parts[PART_YEARS] * DAYS_A_YEAR;
    days += (float)g_astro_screen.distance_parts[PART_MONTHS] * DAYS_A_MONTH;
    days += g_astro_screen.distance_parts[PART_DAYS];
    days += (float)g_astro_screen.distance_parts[PART_HOURS] / HOURS_A_DAY;
    days += (float)g_astro_screen.distance_parts[PART_MINUTES] / MINUTES_A_DAY;
    days += (float)g_astro_screen.distance_parts[PART_SECONDS] / SECONDS_A_DAY;
    LIMIT_JOURNEY_DAYS(days);
    g_ast->journey_total = days;
    if (g_astro_screen.speed_mode == 0) {
      g_ast->speed = g_astro_screen.warp;
    }
    else {
      g_ast->speed = g_astro_screen.impulse;
    }
    long sx = g_ast->destination_space.x - g_ast->origin_space.x;
    sx *= sx;
    long sy = g_ast->destination_space.y - g_ast->origin_space.y;
    sy *= sy;
    long sz = g_ast->destination_space.z - g_ast->origin_space.z;
    sz *= sz;
    g_ast->journey_distance = sqrt((double)sx + sy + sz);
    astro_set_moving(1);
    astro_sensor_entry(&g_selected.loc,kind,g_course_name);
    sector = &g_sectors[g_selected.loc.sector];
    g_ast->origin_system_id = -1;
    if (g_selected.loc.system != -1) {
      system = &sector->systems[g_selected.loc.system];
      g_ast->origin_system_id = system->id;
    }
    g_ast->destination.sector = g_selected.loc.sector;
    g_ast->destination.system = g_selected.loc.system;
    g_ast->destination.planet = g_selected.loc.planet;
    g_ast->destination.moon = g_selected.loc.moon;
    g_ast->destination.station = g_selected.loc.station;
    g_ast->destination.body = g_selected.loc.body;
    g_ast->destination_kind = kind;
    strcpy(g_ast->destination_name,g_course_name);
    g_course_place.sector = g_selected.loc.sector;
    screen_restore_text_state();
  }
}

/** @brief Switch callback: event value 0 stops the ship animation (impulse), anything else starts it (warp); updates distance and travel time.
 *  @note DOS VA 0x45952, 209 bytes. */
int astro_toggle_warp_impulse(NewwinsWindow *window,WinHandler *item,WinInput *event)

{
  void *normal_image;
  void *pressed_image;
  
  if (item->arg == 0) {
    g_engine_sprite->set_animation(0);
    g_astro_screen.speed_mode = 0;
    normal_image = g_astro_images[MAP_ART_WARP_UP];
    pressed_image = g_astro_images[MAP_ART_WARP_UP_PRESSED];
    g_astro_warp_impulse_button->swap_images(&normal_image,&pressed_image,0);
  }
  else {
    g_engine_sprite->set_animation(2);
    g_astro_screen.speed_mode = 1;
    normal_image = g_astro_images[MAP_ART_IMPULSE_UP];
    pressed_image = g_astro_images[MAP_ART_IMPULSE_UP_PRESSED];
    g_astro_warp_impulse_button->swap_images(&normal_image,&pressed_image,0);
  }
  g_astro_warp_impulse_button->flags |= WIN_REDRAW;
  astro_update_distance();
  astro_update_travel_time();
  return EVENT_PASS_ON;
}

/** The display panel's voice lines, an (on, off) pair per allegiance filter button (DOS 0x159de4). */
#define g_filter_voices g_voice_allegiance_filter_lines
/** Colours of a button of the display panel. */
#define FILTER_ON_COLOUR COLOR_CYAN
#define FILTER_OFF_COLOUR COLOR_BLUE_4
/** Draws the button of a show_features bit, lit when the bit is set. */
#define DRAW_FEATURE_BUTTON(bit, rect) \
  if ((int)g_astro_screen.show_features & bit) { \
    cpputils_fill_rect(rect,FILTER_ON_COLOUR); \
  } \
  else { \
    cpputils_fill_rect(rect,FILTER_OFF_COLOUR); \
  }
/** The same after it was pressed, with the line that says so. */
#define SAY_FEATURE_BUTTON(bit, rect, shown, hidden) \
    if ((int)g_astro_screen.show_features & bit) { \
      cpputils_fill_rect(rect,FILTER_ON_COLOUR); \
      voice_play(shown,0); \
    } \
    else { \
      cpputils_fill_rect(rect,FILTER_OFF_COLOUR); \
      voice_play(hidden,0); \
    } \
    screen_mark_dirty(rect)
/** Frees the click boxes of the view. */
#define FREE_CLICK_BOXES() \
  if (g_astro_screen.boxes) { \
    delete[] g_astro_screen.boxes; \
    g_astro_screen.boxes = 0; \
  }
/** @brief Rebuilds the click boxes of the showing view after a display filter changed. */
#define ASTRO_REBUILD_BOXES() \
    if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) \
      astro_build_space_boxes(); \
    else if (g_astro_screen.which_screen == ASTRO_VIEW_SECTOR) \
      astro_build_sector_boxes(); \
    else if (g_astro_screen.which_screen == ASTRO_VIEW_SYSTEM) \
      astro_build_system_boxes();
/** @brief The display panel's buttons: 0 systems and 1 grid (show_features bits 2 and 1), 2-6 the allegiance filters
 *  (show_systems bit item-2), 7 and 8 show_features bits 4 and 8.  Toggles the bit, rebuilds the view's click boxes (not for
 *  0 and 1), lights or clears the button (colour 0x90 or 0xac) and speaks its on or off line.  Marks the panel and the map
 *  for redraw.
 *  @return -1.
 *  @note [asm] DOS 0x45a23. */
long astro_display_clicked(NewwinsWindow *window,WinInput *ev)
{
  int y;
  unsigned n;

  switch (ev->x) {
  case ASTRO_SHOW_SYSTEMS:
    g_astro_screen.show_features ^= FEATURE_SYSTEMS;
    SAY_FEATURE_BUTTON(FEATURE_SYSTEMS, SYSTEMS_BUTTON, g_voice_systems_shown, g_voice_systems_hidden);
    break;
  case ASTRO_SHOW_GRID:
    g_astro_screen.show_features ^= FEATURE_GRID;
    SAY_FEATURE_BUTTON(FEATURE_GRID, GRID_BUTTON, g_voice_grid_shown, g_voice_grid_hidden);
    break;
  case ASTRO_SHOW_SIDE_0:
  case ASTRO_SHOW_SIDE_1:
  case ASTRO_SHOW_SIDE_2:
  case ASTRO_SHOW_SIDE_3:
  case ASTRO_SHOW_SIDE_4:
    n = ev->x - 2;
    g_astro_screen.show_systems ^= 1 << n;
    ASTRO_REBUILD_BOXES();
    y = ALLEGIANCE_BUTTON_TOP(n);
    if (g_astro_screen.show_systems & 1 << n) {
      cpputils_fill_rect(ALLEGIANCE_BUTTON(y),COLOR_CYAN);
      voice_play(g_filter_voices[n * 2],0);
    }
    else {
      cpputils_fill_rect(ALLEGIANCE_BUTTON(y),COLOR_BLUE_4);
      voice_play(g_filter_voices[n * 2 + 1],0);
    }
    screen_mark_dirty(ALLEGIANCE_BUTTON(y));
    break;
  case ASTRO_SHOW_INHABITED:
    g_astro_screen.show_features ^= FEATURE_INHABITED;
    ASTRO_REBUILD_BOXES();
    SAY_FEATURE_BUTTON(FEATURE_INHABITED, INHABITED_BUTTON, g_voice_inhabited_shown, g_voice_inhabited_hidden);
    break;
  case ASTRO_SHOW_STARBASES:
    g_astro_screen.show_features ^= FEATURE_STARBASES;
    ASTRO_REBUILD_BOXES();
    SAY_FEATURE_BUTTON(FEATURE_STARBASES, STARBASES_BUTTON, g_voice_starbases_shown, g_voice_starbases_hidden);
    break;
  }
  window->flags |= WIN_REDRAW;
  g_astro_map_window->flags |= WIN_REDRAW;
  return EVENT_PASS_ON;
}

/** @brief Draws the speed readout: the warp factor ("%.1f" of warp / 100) at x 0x1a9, or the impulse percentage ("%d%%" of
 *  impulse * 10) at x 0x242.
 *  @note [asm] DOS 0x45e3d. */
void astro_draw_speed(void)
{
  char text[20];
  int x;

  screen_save_text_state();
  screen_select_font(FONT_LARGE_BLUE);
  if (g_astro_screen.speed_mode == 0) {
    x = 0x1a9;
    sprintf(text,"%.1f",g_astro_screen.warp / 100.0);
  }
  else {
    x = 0x242;
    sprintf(text,"%d%%",g_astro_screen.impulse * 10);
  }
  cpputils_fill_rect(x,0x61,x + 0x23,0x73,COLOR_BLACK);
  screen_mark_dirty(x,0x61,x + 0x23,0x73);
  screen_draw_text(x,0x61,text);
  screen_restore_text_state();
}

/** @brief Window callback: draws the speed readout.
 *  @note DOS VA 0x45f03, 34 bytes. */
int astro_speed_window_draw(void)

{
  astro_draw_speed();
  return EVENT_PASS_ON;
}

/** After this pause a held speed button starts slowly again. */
#define SPEED_CLICK_PAUSE 0x78

/** A held speed button: returns until its delay is over, and makes the next delay a fifth shorter. */
#define REPEAT_SPEED_CLICK() \
  if (g_speed_click + SPEED_CLICK_PAUSE < g_game_clock) { \
    g_speed_delay = SPEED_DELAY_SLOW; \
  } \
  if (g_speed_click + g_speed_delay > g_game_clock) { \
    return EVENT_REPEAT_PRESS; \
  } \
  g_speed_delay -= g_speed_delay / 5; \
  if (g_speed_delay < SPEED_DELAY_FAST) { \
    g_speed_delay = SPEED_DELAY_FAST; \
  } \
  g_speed_click = g_game_clock; \
  sound_play(g_astro_cursor_sound,sound_get_volume())

/** @brief The speed up button (held down): repeats with an accelerating delay (from 100 clock units down to
 *  24, restarting after a pause of 120); each step adds 0.1 warp or 10% impulse (0.3 / 30% once at full
 *  speed), up to warp 9.9 or 100%, where this button is marked at its limit; the other button is
 *  unmarked.  Then the travel time is recomputed.
 *  @return -4.
 *  @note [asm] DOS 0x45f25. */
long astro_speed_up(void)
{
  REPEAT_SPEED_CLICK();
  if (g_astro_screen.speed_mode == 0) {
    if (g_speed_delay == SPEED_DELAY_FAST) {
      g_astro_screen.warp += WARP_STEP_FAST;
    }
    else {
      g_astro_screen.warp += WARP_STEP;
    }
    if (g_astro_screen.warp >= MAX_WARP) {
      g_astro_screen.warp = MAX_WARP;
      g_astro_warp_impulse_button->flags |= WIN_DISABLED;
    }
  }
  else {
    if (g_speed_delay == SPEED_DELAY_FAST) {
      g_astro_screen.impulse += IMPULSE_STEP_FAST;
    }
    else {
      g_astro_screen.impulse++;
    }
    if (g_astro_screen.impulse >= FULL_IMPULSE) {
      g_astro_screen.impulse = FULL_IMPULSE;
      g_astro_warp_impulse_button->flags |= WIN_DISABLED;
    }
  }
  if (g_astro_speed_button->flags & WIN_DISABLED) {
    g_astro_speed_button->flags &= ~WIN_DISABLED;
  }
  astro_update_travel_time();
  return EVENT_REPEAT_PRESS;
}

/** @brief The speed down button (held down): repeats with an accelerating delay (from 100 clock units down to
 *  24, restarting after a pause of 120); each step subtracts 0.1 warp or 10% impulse (0.3 / 30% once at full
 *  speed), down to warp 1 or 10%, where this button is marked at its limit; the other button is
 *  unmarked.  Then the travel time is recomputed.
 *  @return -4.
 *  @note [asm] DOS 0x4605a. */
long astro_speed_down(void)
{
  REPEAT_SPEED_CLICK();
  if (g_astro_screen.speed_mode == 0) {
    if (g_speed_delay == SPEED_DELAY_FAST) {
      g_astro_screen.warp -= WARP_STEP_FAST;
    }
    else {
      g_astro_screen.warp -= WARP_STEP;
    }
    if (g_astro_screen.warp <= WARP(1)) {
      g_astro_screen.warp = WARP(1);
      g_astro_speed_button->flags |= WIN_DISABLED;
    }
  }
  else {
    if (g_speed_delay == SPEED_DELAY_FAST) {
      g_astro_screen.impulse -= IMPULSE_STEP_FAST;
    }
    else {
      g_astro_screen.impulse--;
    }
    if (g_astro_screen.impulse <= 1) {
      g_astro_screen.impulse = 1;
      g_astro_speed_button->flags |= WIN_DISABLED;
    }
  }
  if (g_astro_warp_impulse_button->flags & WIN_DISABLED) {
    g_astro_warp_impulse_button->flags &= ~WIN_DISABLED;
  }
  astro_update_travel_time();
  return EVENT_REPEAT_PRESS;
}

/** @brief Whether the ship can engage: not with no distance to travel (a click sound); at warp not beyond the maximum
 *  warp (the speed is lowered to it, with the voice fe090090.vac, or cm_258.vac when the maximum is warp 1); at impulse
 *  not further than 512000 km (fe090092.vac, or fe0900c2.vac when the maximum is warp 1).
 *  @return 1 to go ahead, else 0.
 *  @note [asm] DOS 0x4618c. */
bool astro_can_engage(void)
{
  char warp_ok;

  if (g_astro_screen.distance_km == 0.0) {
    sound_play(g_astro_refusal_sound,sound_get_volume());
    return 0;
  }
  astro_update_max_warp();
  if (g_astro_screen.max_warp == WARP(1)) {
    warp_ok = 0;
  }
  else {
    warp_ok = 1;
  }
  if (g_astro_screen.speed_mode == 0) {
    if (g_astro_screen.warp > g_astro_screen.max_warp || !warp_ok) {
      g_astro_screen.warp = g_astro_screen.max_warp;
      g_astro_warp_impulse_button->flags |= WIN_REDRAW;
      g_astro_warp_impulse_button->flags &= ~WIN_DISABLED;
      if (warp_ok) {
        voice_play(g_voice_max_warp_selected,1);
      }
      else {
        voice_play(g_voice_max_warp_unavailable,1);
      }
      return 0;
    }
    return 1;
  }
  else if (g_astro_screen.distance_km > IMPULSE_RANGE) {
    if (warp_ok) {
      voice_play(g_voice_too_far_for_impulse,1);
    }
    else {
      voice_play(g_voice_too_far_warp_unavailable,1);
    }
    return 0;
  }
  else {
    return 1;
  }
}

/** @brief "Engage": sets off for the destination.  Saves the current position as the origin, records the
 *  start time and speed, works out the distance and the trip's duration in days, and starts moving.
 *  @param under_way nonzero when the ship is already moving: then astro_plot_course changes course instead.
 *  @return false if astro_can_engage refuses the course.
 *  @note DOS VA 0x4629e. */
bool astro_engage(signed char under_way)
{
  if (!astro_can_engage()) {
    return false;
  }
  if (!under_way) {
    g_ast->origin_space = g_ast->current_space;
    g_ast->journey_start = g_game_clock;
    if (g_astro_screen.speed_mode == 0) {
      g_ast->speed = g_astro_screen.warp;
    }
    else {
      g_ast->speed = g_astro_screen.impulse;
    }
    long dx = g_ast->destination_space.x - g_ast->origin_space.x;
    long dy = g_ast->destination_space.y - g_ast->origin_space.y;
    long dz = g_ast->destination_space.z - g_ast->origin_space.z;
    double distance = sqrt(dx * dx + dy * dy + dz * dz);
    double km = distance * KM_PER_UNIT;
    g_astro_screen.distance_km = km;
    g_astro_screen.distance = distance;
    astro_update_travel_time();
    float days = (float)g_astro_screen.distance_parts[PART_YEARS] * DAYS_A_YEAR;
    days += (float)g_astro_screen.distance_parts[PART_MONTHS] * DAYS_A_MONTH;
    days += g_astro_screen.distance_parts[PART_DAYS];
    days += (float)g_astro_screen.distance_parts[PART_HOURS] / HOURS_A_DAY;
    days += (float)g_astro_screen.distance_parts[PART_MINUTES] / MINUTES_A_DAY;
    days += (float)g_astro_screen.distance_parts[PART_SECONDS] / SECONDS_A_DAY;
    LIMIT_JOURNEY_DAYS(days);
    g_ast->journey_total = days;
    long sx = g_ast->destination_space.x - g_ast->origin_space.x;
    sx *= sx;
    long sy = g_ast->destination_space.y - g_ast->origin_space.y;
    sy = sy * sy;
    long sz = g_ast->destination_space.z - g_ast->origin_space.z;
    sz = sz * sz;
    g_ast->journey_distance = sqrt((double)sx + sy + sz);
    astro_set_moving(1);
  }
  else {
    astro_plot_course(under_way);
  }
  return true;
}

/** @brief Button callback of ENGAGE: starts the journey, or stops it when the ship is moving. */
int astro_engage_pressed(NewwinsButton *button,int item,int event)
{
  float distance;

  if (g_astro_screen.distance_km != 0.0) {
    sound_play(g_astro_button_sound,sound_get_volume());
  }
  else {
    sound_play(g_astro_refusal_sound,sound_get_volume());
  }
  memcpy(g_ast_stat->globe_palette,g_globe_gen_params.get_palette(),sizeof(g_ast_stat->globe_palette));
  if (g_ast_stat->moving != (signed char)0) {
    if (astro_engage(1)) {
      voice_play(g_voice_engaging,1);
      return SCREEN_WITH_ARG(SCREEN_BRIDGE, 1);
    }
    return EVENT_PASS_ON;
  }
  if ((&g_astro_screen)->which_panel == ASTRO_PANEL_COURSE) {
    screen_draw_image(button->rect.left,button->rect.top,g_astro_images[MAP_ART_ENGAGE_PRESSED]);
    screen_mark_dirty(button->rect.left,button->rect.top,button->rect.right,
                                button->rect.bottom);
    screen_update_frame();
  }
  if (!astro_can_engage()) {
    return EVENT_PASS_ON;
  }
  astro_plot_course(1);
  distance = sqrt((g_ast_stat->current_space.x - g_ast_stat->destination_space.x) * (g_ast_stat->current_space.x - g_ast_stat->destination_space.x) + (g_ast_stat->current_space.y - g_ast_stat->destination_space.y) * (g_ast_stat->current_space.y - g_ast_stat->destination_space.y) + (g_ast_stat->current_space.z - g_ast_stat->destination_space.z) * (g_ast_stat->current_space.z - g_ast_stat->destination_space.z));
  if (distance > ASTRO_MIN_DISTANCE) {
    g_viewscr_trigger_arg = -1;
  }
  voice_play(g_voice_engaging,1);
  if (g_astro_screen.speed_mode == 0) {
    int clock;

    sounds_fade(FADE_OUT, FADE_SOUND | FADE_SCREEN);
    if (g_new_warp_movie_wanted && g_departure_movie == WARP_MOVIES) {
      g_new_warp_movie_wanted = 0;
    }
    sounds_load_ambient_track("",0,0,AMBIENT_VOLUME);
    clock = g_game_clock;
    if (g_new_warp_movie_wanted || (char)g_departure_movie == '\0') {
      g_new_warp_movie_wanted = 0;
      ++g_departure_movie;
      movie_play(g_warp_movies[g_departure_movie - 1]);
    }
    else {
      movie_play(g_warp_movies[(rand() >> 3) % (g_departure_movie)]);
    }
    g_game_clock = clock;
  }
  return SCREEN_WITH_ARG(SCREEN_BRIDGE, 1);
}

/** @brief Button callback: plays the click and stops the ship when it is moving.
 *  @note DOS VA 0x46847, 71 bytes. */
int astro_stop_pressed(void)

{
  
  sound_play(g_astro_button_sound,sound_get_volume());
  if (g_ast_stat->moving != (signed char)'\0') {
    astro_set_moving(0);
  }
  return EVENT_PASS_ON;
}

/** @brief The COURSE tab's window callback: on first use builds the course panel (its container window, the warp and
 *  impulse mode buttons, the speed up/down buttons, and two more buttons, the last disabled while the ship is not
 *  moving), makes the course panel current, closes the display panel, hides the engine sprite and reselects the
 *  current speed mode.
 *  @note [asm] DOS 0x4688e. */
long astro_open_course_panel(NewwinsWindow *window,WinInput *ev,WinInput *arg)
{
  NewwinsWindow *mode;
  WinHandler handler;

  if (g_astro_course_panel == 0) {
    g_astro_course_panel = new (ASTRO_FILE,0x9ce) NewwinsWindow(&g_main_window,0,0,1,1,0);
    mode = new (ASTRO_FILE,0x9d0) NewwinsWindow(g_astro_course_panel,WARP_SIDE,0);
    ADD_HANDLER(mode, handler, WIN_PRESS, 0, astro_toggle_warp_impulse);
    mode = new (ASTRO_FILE,0x9d3) NewwinsWindow(g_astro_course_panel,IMPULSE_SIDE,0);
    ADD_HANDLER(mode, handler, WIN_PRESS, 1, astro_toggle_warp_impulse);
    g_astro_warp_impulse_button = new (ASTRO_FILE,0x9d6) NewwinsButton(g_astro_course_panel,SPEED_UP_BUTTON,
        g_astro_screen.speed_mode == 0 ? g_astro_images[MAP_ART_WARP_UP] : g_astro_images[MAP_ART_IMPULSE_UP],
        g_astro_screen.speed_mode == 0 ? g_astro_images[MAP_ART_WARP_UP_PRESSED] : g_astro_images[MAP_ART_IMPULSE_UP_PRESSED],
        g_astro_screen.speed_mode == 0 ? g_astro_images[MAP_ART_WARP_UP] : g_astro_images[MAP_ART_IMPULSE_UP],
        (void *)astro_speed_up);
    g_astro_warp_impulse_button->flags |= WIN_REDRAW;
    ADD_HANDLER(g_astro_warp_impulse_button, handler, WIN_DRAW, 0, astro_speed_window_draw);
    g_astro_speed_button = new (ASTRO_FILE,0x9df) NewwinsButton(g_astro_course_panel,SPEED_DOWN_BUTTON,
        g_astro_images[MAP_ART_SPEED_DOWN],g_astro_images[MAP_ART_SPEED_DOWN_PRESSED],g_astro_images[MAP_ART_SPEED_DOWN],(void *)astro_speed_down);
    g_astro_course_window = new (ASTRO_FILE,0x9e5) NewwinsButton(g_astro_course_panel,ENGAGE_BUTTON,
        g_astro_images[MAP_ART_ENGAGE],g_astro_images[MAP_ART_ENGAGE_PRESSED],g_astro_images[MAP_ART_ENGAGE],(void *)astro_engage_pressed);
    g_astro_engage_button = new (ASTRO_FILE,0x9eb) NewwinsButton(g_astro_course_panel,DISENGAGE_BUTTON,
        g_astro_images[MAP_ART_DISENGAGE],g_astro_images[MAP_ART_DISENGAGE_PRESSED],g_astro_images[MAP_ART_DISENGAGE],(void *)astro_stop_pressed);
    if (!g_ast->moving)
      DISABLE_BUTTON(g_astro_engage_button);
  }
  g_astro_screen.which_panel = ASTRO_PANEL_COURSE;
  if (g_astro_display_panel != 0) {
    delete g_astro_display_panel;
    g_astro_display_panel = 0;
  }
  g_engine_sprite->show_sprite();
  handler.arg = g_astro_screen.speed_mode == 0 ? 0 : 1;
  astro_toggle_warp_impulse(mode,&handler,arg);
  return EVENT_PASS_ON;
}

int display_delete_window(int *window); /* DOS 0x279d0 */

// The DOS allocator returns storage separately from the window constructor result.
/** Makes one button of the display panel: its line in the original file, its rectangle and its AstroDisplayButton. */
#define ADD_DISPLAY_FILTER(line, place, button) \
    filter = new (ASTRO_FILE,line) NewwinsWindow(g_astro_display_panel,place,0); \
    handler.event = WIN_PRESS; \
    handler.arg = button; \
    handler.callback = (void *)astro_display_clicked; \
    filter->add_item(&handler)

/** @brief The DISPLAY tab's window callback: closes the course panel, builds the display panel's nine filter windows on
 *  first use (each calls astro_display_clicked with its filter number), makes the display panel current and draws it:
 *  the two panel frames, the filter names, and each filter's box lit (0x90) when its bit is set, else dim (0xac).
 *  @note [asm] DOS 0x46d4d. */
long astro_open_display_panel(NewwinsWindow *window,WinInput *ev,long arg)
{
  NewwinsWindow *filter;
  WinHandler handler;
  int feature;
  int y;

  if (g_astro_course_panel != 0) {
    delete g_astro_course_panel;
    g_astro_course_panel = 0;
    g_astro_warp_impulse_button = 0;
    g_astro_course_window = 0;
    g_engine_sprite->hide_sprite();
  }
  if (g_astro_display_panel == 0) {
    g_astro_display_panel = new (ASTRO_FILE,0xa14) NewwinsWindow(&g_main_window,0,0,1,1,0);
    ADD_DISPLAY_FILTER(0xa16, FILTER_SYSTEMS, ASTRO_SHOW_SYSTEMS);
    ADD_DISPLAY_FILTER(0xa19, FILTER_GRID, ASTRO_SHOW_GRID);
    ADD_DISPLAY_FILTER(0xa1c, FILTER_SIDE_0, ASTRO_SHOW_SIDE_0);
    ADD_DISPLAY_FILTER(0xa1f, FILTER_SIDE_1, ASTRO_SHOW_SIDE_1);
    ADD_DISPLAY_FILTER(0xa22, FILTER_SIDE_2, ASTRO_SHOW_SIDE_2);
    ADD_DISPLAY_FILTER(0xa25, FILTER_SIDE_3, ASTRO_SHOW_SIDE_3);
    ADD_DISPLAY_FILTER(0xa28, FILTER_SIDE_4, ASTRO_SHOW_SIDE_4);
    ADD_DISPLAY_FILTER(0xa2b, FILTER_INHABITED, ASTRO_SHOW_INHABITED);
    ADD_DISPLAY_FILTER(0xa2e, FILTER_STARBASES, ASTRO_SHOW_STARBASES);
  }
  g_astro_screen.which_panel = ASTRO_PANEL_DISPLAY;
  screen_save_text_state();
  screen_select_font(FONT_LARGE_BLUE);
  screen_draw_image(DISPLAY_PANEL,g_astro_images[MAP_ART_DISPLAY_PANEL]);
  screen_draw_image(DISPLAY_FILTERS,g_astro_images[MAP_ART_DISPLAY_FILTERS]);
  screen_draw_text(STARS_LABEL,g_text_stars);
  screen_draw_text(GRID_LABEL,g_text_grid);
  screen_draw_text(FEDERATION_LABEL,g_text_federation);
  screen_draw_text(ROMULAN_LABEL,g_text_romulan);
  screen_draw_text(NEUTRAL_LABEL,g_text_neutral);
  screen_draw_text(NEBULA_LABEL,g_text_nebula);
  screen_draw_text(NONALIGNED_LABEL,g_text_nonaligned);
  screen_draw_text(INHABITED_LABEL,g_text_inhabited);
  screen_draw_text(STARBASES_LABEL,g_text_starbases);
  DRAW_FEATURE_BUTTON(FEATURE_SYSTEMS, SYSTEMS_BUTTON);
  DRAW_FEATURE_BUTTON(FEATURE_GRID, GRID_BUTTON);
  for (feature = 0; feature < 5; feature++) {
    y = ALLEGIANCE_BUTTON_TOP(feature);
    if (g_astro_screen.show_systems & 1 << feature) {
      cpputils_fill_rect(ALLEGIANCE_BUTTON(y),COLOR_CYAN);
    }
    else {
      cpputils_fill_rect(ALLEGIANCE_BUTTON(y),COLOR_BLUE_4);
    }
  }
  DRAW_FEATURE_BUTTON(FEATURE_INHABITED, INHABITED_BUTTON);
  {
    if ((int)g_astro_screen.show_features & FEATURE_STARBASES) {
      cpputils_fill_rect(STARBASES_BUTTON,COLOR_CYAN);
    }
    else {
      cpputils_fill_rect(STARBASES_BUTTON,COLOR_BLUE_4);
    }
    screen_mark_dirty(0,0,g_screen_width - 1,g_screen_height - 1);
    screen_restore_text_state();
  }
  return EVENT_PASS_ON;
}

#undef ADD_DISPLAY_FILTER
#undef BUILD_DISPLAY_WINDOW

/** @brief Builds the astrogation screen's child windows under parent: the space, sector and system tabs
 *  (g_screen_tabs, click astro_tab_clicked), the five panel tabs (g_panel_rects), the cursor arrow buttons, the speed
 *  buttons and the course, map and engage controls.
 *  @note [asm] DOS 0x47639. */
void astro_create_windows(NewwinsWindow *parent)

{
  WinHandler handler;
  NewwinsWindow *window;
  int i;
  
  window = new("..\\astro\\astro.cpp",0xa77) NewwinsWindow(parent,SPACE_VIEW_BUTTON,0);
  g_screen_tabs[0] = window;
  ADD_HANDLER(window, handler, WIN_PRESS, 0, astro_tab_clicked);
  ADD_HANDLER(window, handler, WIN_DRAW, 0, astro_draw_screen_tabs);
  window = new("..\\astro\\astro.cpp",0xa7d) NewwinsWindow(parent,SECTOR_VIEW_BUTTON,0);
  g_screen_tabs[1] = window;
  ADD_HANDLER(window, handler, WIN_PRESS, 1, astro_tab_clicked);
  ADD_HANDLER(window, handler, WIN_DRAW, 1, astro_draw_screen_tabs);
  window = new("..\\astro\\astro.cpp",0xa83) NewwinsWindow(parent,SYSTEM_VIEW_BUTTON,0);
  g_screen_tabs[2] = window;
  ADD_HANDLER(window, handler, WIN_PRESS, 2, astro_tab_clicked);
  ADD_HANDLER(window, handler, WIN_DRAW, 2, astro_draw_screen_tabs);
  for (i = 0; i < 5; i = i + 1) {
    window = new("..\\astro\\astro.cpp",0xa8c) NewwinsWindow(parent,g_panel_rects[i].x,g_panel_rects[i].y,
                 g_panel_rects[i].x + g_panel_rects[i].w - 1,g_panel_rects[i].y + g_panel_rects[i].h - 1,0);
    ADD_HANDLER(window, handler, WIN_DRAW, i, astro_draw_tab_image);
    ADD_HANDLER(window, handler, WIN_PRESS, i, astro_rotate_clicked);
  }
  window = new("..\\astro\\astro.cpp",0xa97) NewwinsButton(parent,X_UP_BUTTON, g_astro_images[MAP_ART_STEP_UP], g_astro_images[MAP_ART_STEP_UP_PRESSED],0,(void *)astro_cursor_next_x);
  window = new("..\\astro\\astro.cpp",0xa99) NewwinsButton(parent,X_DOWN_BUTTON, g_astro_images[MAP_ART_STEP_DOWN], g_astro_images[MAP_ART_STEP_DOWN_PRESSED],0,(void *)astro_cursor_prev_x);
  window = new("..\\astro\\astro.cpp",0xa9b) NewwinsButton(parent,Y_UP_BUTTON, g_astro_images[MAP_ART_STEP_UP], g_astro_images[MAP_ART_STEP_UP_PRESSED],0,(void *)astro_cursor_next_y);
  window = new("..\\astro\\astro.cpp",0xa9d) NewwinsButton(parent,Y_DOWN_BUTTON, g_astro_images[MAP_ART_STEP_DOWN], g_astro_images[MAP_ART_STEP_DOWN_PRESSED],0,(void *)astro_cursor_prev_y);
  window = new("..\\astro\\astro.cpp",0xa9f) NewwinsButton(parent,Z_UP_BUTTON, g_astro_images[MAP_ART_STEP_UP], g_astro_images[MAP_ART_STEP_UP_PRESSED],0,(void *)astro_cursor_next_z);
  window = new("..\\astro\\astro.cpp",0xaa1) NewwinsButton(parent,Z_DOWN_BUTTON, g_astro_images[MAP_ART_STEP_DOWN], g_astro_images[MAP_ART_STEP_DOWN_PRESSED],0,(void *)astro_cursor_prev_z);
  g_astro_space_view_button = new("..\\astro\\astro.cpp",0xaa4) NewwinsButton(parent,BRIDGE_BUTTON, g_astro_images[MAP_ART_BRIDGE], g_astro_images[MAP_ART_BRIDGE_PRESSED],0,(void *)astro_result_space);
  g_astro_computer_button = new("..\\astro\\astro.cpp",0xaa6) NewwinsButton(parent,COMPUTER_BUTTON, g_astro_images[MAP_ART_COMPUTER], g_astro_images[MAP_ART_COMPUTER_PRESSED],0,(void *)astro_open_computer);
  g_astro_engineering_button = new("..\\astro\\astro.cpp",0xaa8) NewwinsButton(parent,ENGINEERING_BUTTON, g_astro_images[MAP_ART_ENGINEERING],g_astro_images[MAP_ART_ENGINEERING_PRESSED] ,0,(void *)astro_open_engineering);
  window = new("..\\astro\\astro.cpp",0xaab) NewwinsWindow(parent,INFO_TAB,0);
  ADD_HANDLER(window, handler, WIN_PRESS, 0, astro_close_course_panel);
  window = new("..\\astro\\astro.cpp",0xaae) NewwinsWindow(parent,COURSE_TAB,0);
  ADD_HANDLER(window, handler, WIN_PRESS, 0, astro_open_course_panel);
  window = new("..\\astro\\astro.cpp",0xab1) NewwinsWindow(parent,DISPLAY_TAB,0);
  ADD_HANDLER(window, handler, WIN_PRESS, 0, astro_open_display_panel);
  g_astro_map_window = new("..\\astro\\astro.cpp",0xab5) NewwinsWindow(parent,MAP_WINDOW,0);
  ADD_HANDLER(g_astro_map_window, handler, WIN_PRESS, 1, astro_map_clicked);
  ADD_HANDLER(g_astro_map_window, handler, WIN_DRAW, 1, astro_redraw_space_cells);
  return;
}

/** @brief Opens astro.mrg and engine.spr and indexes astro.mrg's images.
 *  @note [asm] DOS 0x480d3.
 *  @note DOS VA 0x480d3, 296 bytes. */
void astro_open_resources(void)
{
  short i;
  int count;

  g_astro_mrg = new (ASTRO_FILE, 0xac1) MrgFile("astro.mrg");
  count = g_astro_mrg->count();
  g_engine_sprite = new (ASTRO_FILE, 0xac4) Sprite("engine.spr", 0);
  g_engine_sprite->hide_sprite();
  g_astro_images = (void **)util_alloc_zeroed_array(size_t(count * sizeof(void *)), ASTRO_FILE, 0xac8);
  for (i = 0; i < count; i++)
    g_astro_images[i] = g_astro_mrg->entry(i);
}

/** @brief Frees the astrogation resources: astro.mrg, engine.spr and the resource table at 0x210668.
 *  @note [asm] DOS 0x481fb. */
void astro_close_resources(void)
{
  if (g_astro_mrg != NULL) {
    delete g_astro_mrg;
    g_astro_mrg = NULL;
  }
  delete g_engine_sprite;
  util_free(g_astro_images);
}

/** @brief The astrogation screen.  Opens the screen window and the astro resources, restores the screen settings
 *  (or sets the defaults on the first visit), selects the given place (sector .. body; sector -1 keeps the last
 *  selection, or the ship's place on the first visit), builds the view's click boxes and child windows, reopens the
 *  course panel if a course was being set, and runs the window until it closes; then tears everything down.  The
 *  first visits raise triggers 2 (after trigger 0x15) and 0x47 (after 0x45).
 *  @return the window's result; 2 and 0x102 (hail) become the viewscreen session's result.
 *  @note [asm] DOS 0x4828f. */
short astro_run(short sector,short system,short planet,short moon,short station,short body)
{
  AstroSystem *sys;
  util_heap_check_stub();
  dbgmenu_tools_memory_sanity_check();
  if (0) return 0;
  AstroCoordPair unused_b;
  AstroCoordPair unused_a;
  AstroCoordPair unused_c;

  g_speed_click = 0;
  g_speed_delay = SPEED_DELAY_SLOW;
  g_astro_journey_flag = 1;
  NewwinsWindow *window = new (ASTRO_FILE,0xb22) NewwinsWindow(&g_main_window,0,0,g_screen_width - 1,g_screen_height - 1,0);
  if (g_ast->moving) {
    Object *ship = object_find(OBJECT_ENTERPRISE);
    if (ship == 0) {
      sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
    }
    g_ast->current_space.x = ship->universe.x;
    g_ast->current_space.y = ship->universe.y;
    g_ast->current_space.z = ship->universe.z;
  }
  cpputils_show_picture("astropnl.ast",PICTURE_PALETTE | PICTURE_128_COLOURS);
  screen_save_text_state();
  screen_select_font(FONT_LARGE_BLUE);
  screen_draw_text(ACCESSING_MESSAGE,g_text_accessing_astrogation_charts);
  screen_mark_dirty(0,0,g_screen_width - 1,g_screen_height - 1);
  screen_update_frame();
  universe_load(&g_sectors);
  g_universe_text_buf = (char *)mem_alloc(UNIVERSE_TEXT_BYTES,"astcom",ASTRO_FILE,0xb3e);
  astro_open_resources();
  screen_draw_text(UPDATING_MESSAGE,g_text_updating_records_per_sensor_log);
  screen_mark_dirty(UPDATING_AREA);
  screen_update_frame();
  g_globe_gen_params.alloc_surface();
  if (g_astro_screen.fresh) {
    memset(&g_astro_screen,0,sizeof(AstroScreenSaved));
    g_astro_screen.rotating = 1;
    g_astro_screen.which_screen = ASTRO_VIEW_SPACE;
    g_astro_screen.which_panel = ASTRO_PANEL_INFO;
    g_astro_screen.speed_mode = 0;
    g_astro_screen.warp = WARP(5);
    g_astro_screen.impulse = FULL_IMPULSE;
    g_astro_screen.azimuth = SLICE_AZIMUTH;
    g_astro_screen.elevation = SLICE_ELEVATION;
    g_astro_screen.show_filter = 0;
    g_astro_screen.show_systems = ALL_ALLEGIANCES;
    g_astro_screen.show_features = FEATURE_GRID | FEATURE_SYSTEMS;
    g_astro_screen.fresh = 1;
  }
  g_astro_screen.unused_state = 0;
  g_astro_screen.spin_start = g_game_clock;
  g_astro_screen.spin_elevation = g_astro_screen.elevation;
  g_astro_screen.spin_azimuth = g_astro_screen.azimuth;
  g_astro_screen.spin_azimuth_dir = -TURN_STEP;
  g_astro_screen.spin_elevation_dir = 0;
  int kind;

  if (sector != -1) {
    g_selected.loc.sector = sector;
    g_selected.loc.system = system;
    g_selected.loc.planet = planet;
    g_selected.loc.moon = moon;
    g_selected.loc.station = station;
    g_selected.loc.body = body;
    g_astro_screen.which_screen = ASTRO_VIEW_SECTOR;
    kind = astro_selection_kind(&g_selected);
    if (KIND_IS_SYSTEM(kind)) {
      kind = astro_place_kind(&g_selected.loc);
      if (kind != -1) {
        g_astro_screen.which_screen = ASTRO_VIEW_SYSTEM;
      }
    }
  }
  else {
    if (g_astro_screen.fresh) {
      g_selected.clear();
      g_selected.loc.sector = g_ast->origin.sector;
      g_selected.loc.system = g_ast->origin.system;
      g_selected.loc.planet = g_ast->origin.planet;
      g_selected.loc.moon = g_ast->origin.moon;
      g_selected.loc.station = g_ast->origin.station;
      g_selected.loc.body = g_ast->origin.body;
      g_astro_screen.fresh = 0;
    }
    if (g_selected.loc.system != -1 || g_selected.loc.station != -1 || g_selected.loc.body != -1) {
      if (g_selected.loc.planet == -1) {
        g_astro_screen.which_screen = ASTRO_VIEW_SECTOR;
      }
      else {
        g_astro_screen.which_screen = ASTRO_VIEW_SYSTEM;
      }
      kind = astro_selection_kind(&g_selected);
      if (KIND_IS_SYSTEM(kind)) {
        kind = astro_place_kind(&g_selected.loc);
        if (kind != -1) {
          g_astro_screen.which_screen = ASTRO_VIEW_SYSTEM;
        }
      }
    }
  }
  REFRESH_STAR_MAP();
  astro_create_windows(window);
  if (g_course_pending == 0) {
    astro_close_course_panel(0,0,0);
  }
  else {
    g_course_pending = 0;
    astro_set_automatic(1);
    TAKE_COURSE_WARP();
    g_astro_screen.which_panel = ASTRO_PANEL_COURSE;
    astro_open_course_panel(0,0,0);
    AstroSector *sec = &g_sectors[g_selected.loc.sector];
    kind = astro_selection_kind(&g_selected);
    if (KIND_IS_SYSTEM(kind)) {
      sys = &sec->systems[g_selected.loc.system];
      kind = astro_place_kind(&g_selected.loc);
      if (kind != -1) {
        universe_gen_planets(sys,g_selected.loc.sector);
        AstroPlanet *pl = &sys->planets[g_selected.loc.planet];
        if (kind == ASTRO_KIND_SYSTEM) {
          strcpy(g_place_name,universe_system_name(sys));
        }
        else if (kind == ASTRO_KIND_PLANET) {
          strcpy(g_place_name,universe_planet_name(pl));
        }
        else if (kind == ASTRO_KIND_MOON) {
          AstroMoon *mn = &pl->moons[g_selected.loc.moon];
          strcpy(g_place_name,universe_moon_name(mn));
        }
        else if (kind == ASTRO_KIND_STARBASE || kind == ASTRO_KIND_OUTPOST) {
          AstroStation *st = sys->station;
          strcpy(g_place_name,st->name);
        }
        universe_free_planets(sys);
      }
      else {
        strcpy(g_place_name,universe_system_name(sys));
      }
    }
    else if (KIND_IS_STATION(kind)) {
      if (kind == ASTRO_KIND_STARBASE || kind == ASTRO_KIND_OUTPOST) {
        sys = &sec->systems[g_selected.loc.system];
        strcpy(g_place_name,sys->station->name);
      }
      else {
        AstroStation *st = &sec->stations[g_selected.loc.station];
        strcpy(g_place_name,st->name);
      }
    }
    else if (KIND_IS_BODY(kind)) {
      AstroBody *bd = &sec->bodies[g_selected.loc.body];
      if (((unsigned short)(g_body_states[bd->id] & BODY_KNOWN) == (unsigned short)BODY_KNOWN) ? 1 : 0) {
        strcpy(g_place_name,bd->name);
      }
      else {
        strcpy(g_place_name,astro_sector_name(g_selected.loc.sector));
      }
    }
    else {
      strcpy(g_place_name,astro_sector_name(g_selected.loc.sector));
    }
    astro_sensor_entry(&g_selected.loc,kind,g_place_name);
    g_astro_skip_place = g_selected;
  }
  g_astro_cursor_sound = g_bridge_sounds[SOUND_CLICK];
  g_astro_button_sound = g_bridge_sounds[SOUND_BUTTON];
  g_astro_saved_select_sound = g_bridge_sounds[SOUND_SELECT];
  g_astro_refusal_sound = g_bridge_sounds[SOUND_BEEP_1];
  sounds_set_master_volume(FULL_VOLUME);
  sounds_load_ambient_track("astro.rac",1,STAR_MAP_LOOP,FULL_VOLUME * 3 / 4);
  WinHandler idle;

  ADD_HANDLER(window, idle, WIN_POLL, 0, astro_idle_tick);
  if (!g_ast->flags[1]) {
    Trigger *trigger = trigger_find_by_id(TRIGGER_GARIDIAN_SECTOR);
    if (trigger == 0) {
      sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
    }
    if (trigger->enabled) {
      trigger = trigger_find_by_id(TRIGGER_FORCE_GARIDIANS);
      if (trigger == 0) {
        sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
      }
      trigger->enabled = 1;
      trigger->changed = 1;
    }
    else {
      g_ast->flags[1] = 1;
    }
  }
  if (!g_ast->lab_cowardice_raised) {
    Trigger *trigger2 = trigger_find_by_id(TRIGGER_LAB_CORE_DUMP);
    if (trigger2 == 0) {
      sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
    }
    if (trigger2->enabled) {
      trigger2 = trigger_find_by_id(TRIGGER_LAB_COWARDICE);
      if (trigger2 == 0) {
        sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
      }
      trigger2->enabled = 1;
      trigger2->changed = 1;
      g_ast->lab_cowardice_raised = 1;
    }
  }
  int result = newwins_run_window_events(window,RUN_LOOP);
  if (g_current_voice != 0) {
    sound_free_sample(g_current_voice);
    g_current_voice = 0;
  }
  FREE_CLICK_BOXES();
  if (g_astro_course_panel != 0) {
    delete g_astro_course_panel;
    g_astro_course_panel = 0;
    g_astro_warp_impulse_button = 0;
    g_astro_course_window = 0;
  }
  if (g_astro_display_panel != 0) {
    delete g_astro_display_panel;
    {
      g_astro_display_panel = 0;
    }
  }
  sounds_fade(FADE_OUT, FADE_SOUND | FADE_SCREEN);
  sounds_enable_ambient(0);
  g_globe_gen_params.free_buffer();
  astro_close_resources();
  resmgr_free(g_sectors);
  mem_free(g_universe_text_buf,ASTRO_FILE,0xc84);
  screen_restore_text_state();
  delete window;
  util_heap_check_stub();
  if (result == SCREEN_VIEWSCREEN || result == SCREEN_WITH_ARG(SCREEN_VIEWSCREEN, 1)) {
    result = bridge_viewscreen_session(result == SCREEN_VIEWSCREEN ? (signed char)0 : (signed char)1,g_hail_target);
  }
  g_astro_journey_flag = 0;
  return result;
}

/** @brief The name of sector n: the n-th entry of sector.ast (loaded on first use; line ends become NULs, so each
 *  entry is followed by two NULs).
 *  @note [asm] DOS 0x48ec6. */
char *astro_sector_name(int n)
{
  char *name;
  int i;

  if (g_sector_names == NULL) {
    char *p;
    int size;
    int j;

    p = (char *)resmgr_load("sector.ast",&size);
    g_sector_names = p;
    for (j = 0; j < size; j++) {
      if (*p == '\n' || *p == '\r') {
        *p = '\0';
      }
      p++;
    }
  }
  name = g_sector_names;
  for (i = 0; i < n; i++) {
    name += strlen(name) + 2;
  }
  return name;
}

/** @brief Puts the cursor on the selection: the selected system, station, body or object's space cell
 *  (universe_unpack_sector) and its offset inside the cell (sector_cell), and selected_sector.  Selecting a scanned body of
 *  type A, B, D or E plays its voice line.
 *  @note [asm] DOS 0x48f70. */
void astro_selection_to_cursor(void)
{
  AstroSector *sector;
  AstroSystem *system;
  AstroStation *station;
  AstroBody *body;
  AstroPoint offset;

  sector = &g_sectors[g_selected.loc.sector];
  if (g_selected.loc.system != -1) {
    system = &sector->systems[g_selected.loc.system];
    offset = astro_cell_offset(&system->pos);
  }
  else if (g_selected.loc.station != -1) {
    station = &sector->stations[g_selected.loc.station];
    offset = astro_cell_offset(&station->pos);
  }
  else if (g_selected.loc.body != -1) {
    body = &sector->bodies[g_selected.loc.body];
    offset = astro_cell_offset(&body->pos);
    if (((unsigned short)(g_body_states[body->id] & BODY_KNOWN) == (unsigned short)BODY_KNOWN) ? 1 : 0) {
      switch (body->kind) {
      case 'A':
        voice_play(g_voice_ion_storm_selected,0);
        break;
      case 'B':
        voice_play(g_voice_quasaroid_selected,0);
        break;
      case 'D':
        voice_play(g_voice_black_hole_selected,0);
        break;
      case 'E':
        voice_play(g_voice_subspace_vortex_selected,0);
        break;
      }
    }
  }
  else if (g_selected.special != -1) {
    Object *obj = (Object *)object_find(g_selected.special);
    if (obj == 0)
      sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
    offset.x = obj->universe.x % CELL_LIGHT_YEARS;
    offset.y = obj->universe.y % CELL_LIGHT_YEARS;
    offset.z = obj->universe.z % CELL_LIGHT_YEARS;
  }
  else
    offset.x = offset.y = offset.z = 0;
  universe_unpack_sector(g_selected.loc.sector,(uint *)(&g_astro_screen.space_cell.x),(uint *)(&g_astro_screen.space_cell.y),(uint *)(&g_astro_screen.space_cell.z));
  g_astro_screen.sector_cell.x = offset.x;
  g_astro_screen.sector_cell.y = offset.y;
  g_astro_screen.sector_cell.z = offset.z;
  g_astro_screen.selected_sector = g_selected.loc.sector;
}

/** @brief Stores the position of the place chosen on the astrogation screen (planet, moon, station, body, system or sector); the ship's own position when nothing is chosen.
 *  @note Mac TrekGame.ppc: 0x108cf8.
 *  @note DOS VA 0x4920b, 298 bytes. */
void astro_selection_position(void)
{
  AstroSystem *system;
  AstroStation *station;
  AstroSector *sector;
  AstroMoon *moon;
  AstroPoint pos;
  AstroPlanet *planet;

  pos = g_ship_pos;
  if (g_selected.special == -1) {
    sector = &g_sectors[g_selected.loc.sector];
    if (g_selected.loc.system != -1) {
      system = &sector->systems[g_selected.loc.system];
      if (g_selected.loc.planet != -1) {
        universe_gen_planets(system, g_selected.loc.sector);
        planet = &system->planets[g_selected.loc.planet];
        pos = planet->pos;
        if (g_selected.loc.moon != -1) {
          moon = &planet->moons[g_selected.loc.moon];
          pos = moon->pos;
        }
        else if (g_selected.loc.station != -1) {
          station = system->station;
          pos = station->pos;
        }
        universe_free_planets(system);
      }
    }
    /* the place is kept with x and z exchanged; astro_update_distance allows for it */
    g_astro_screen.selected_system.x = pos.z;
    g_astro_screen.selected_system.y = pos.y;
    g_astro_screen.selected_system.z = pos.x;
  }
}

/** @brief The info panel (when it is the showing panel): clears it and writes the selection's name (with its class in
 *  brackets, if any) and its description lines.  The texts come from the universe code (made on demand into the place's
 *  text field) and are freed again after drawing; a sector shows its allegiance line and description; an unscanned body or
 *  a body of kind 0x49 shows nothing.
 *  @note [asm] DOS 0x49335. */
void astro_draw_info_panel(void)
{
  /*D*/
  short y;
  AstroSystem *system;
  short text_x;
  AstroMoon *moon;
  AstroStation *station;
  short w;
  AstroBody *body;
  short kind;
  char text[64];
  short generated;
  char *given_name;
  AstroSector *sector;
  short count;
  char **sector_text;
  short x;
  AstroPlanet *planet;
  AstroStation *system_station;
  short h;
  char **lines;
  char *name;
  char **ship_text;
  /*E*/

  sector = 0;
  system = 0;
  planet = 0;
  moon = 0;
  station = 0;
  system_station = 0;
  body = 0;
  lines = 0;
  sector_text = 0;
  ship_text = 0;
  given_name = 0;
  name = 0;
  x = 0x18f;
  y = 0x62;
  w = INFO_PANEL_WIDTH;
  h = INFO_PANEL_HEIGHT;
  count = INFO_LINES;
  text_x = 0xd;
  generated = 0;
  if (g_astro_screen.which_panel != ASTRO_PANEL_INFO)
    return;
  cpputils_fill_rect(x,y,x + w - 1,y + h - 1,COLOR_BLACK);
  screen_mark_dirty(x,y,x + w - 1,y + h - 1);
  screen_save_text_state();
  screen_select_font(FONT_BLUE);
  sector = &g_sectors[g_selected.loc.sector];
  kind = astro_selection_kind(&g_selected);
  if (kind != -1) {
    if (KIND_IS_SYSTEM(kind)) {
      system = &sector->systems[g_selected.loc.system];
      if (g_astro_screen.which_screen != ASTRO_VIEW_SYSTEM) {
        given_name = system->given_name;
        name = system->name;
        universe_system_text(system,g_selected.loc.sector,INFO_MARGIN,INFO_WIDTH,count);
        lines = system->text;
      }
      else {
        kind = astro_place_kind(&g_selected.loc);
        if (kind != -1) {
          universe_gen_planets(system,g_selected.loc.sector);
          generated = 1;
          planet = &system->planets[g_selected.loc.planet];
          if (kind == ASTRO_KIND_PLANET) {
            given_name = planet->given_name;
            name = planet->name;
            universe_describe_planet(sector,system,planet,0,INFO_MARGIN,INFO_WIDTH,count);
            lines = planet->text;
          }
          else if (kind == ASTRO_KIND_MOON) {
            moon = &planet->moons[g_selected.loc.moon];
            universe_describe_moon(moon,INFO_MARGIN,INFO_WIDTH,count);
            lines = moon->text;
            given_name = moon->given_name;
            name = moon->name;
          }
          else if (KIND_IS_STATION(kind)) {
            system_station = system->station;
            universe_describe_station(system_station,INFO_MARGIN,INFO_WIDTH,count,system);
            lines = system_station->text;
            name = system_station->name;
          }
        }
      }
    }
    else if (KIND_IS_STATION(kind)) {
      station = &sector->stations[g_selected.loc.station];
      universe_describe_station(station,INFO_MARGIN,INFO_WIDTH,count,0);
      lines = station->text;
      name = station->name;
    }
    else if (KIND_IS_BODY(kind)) {
      body = &sector->bodies[g_selected.loc.body];
      if (kind == ASTRO_KIND_HIDDEN_BODY || !(((unsigned short)(g_body_states[body->id] & BODY_KNOWN) == (unsigned short)BODY_KNOWN) ? 1 : 0)) {
        screen_restore_text_state();
        return;
      }
      universe_describe_phenomenon(body,INFO_MARGIN,INFO_WIDTH,count);
      lines = body->text;
      name = body->name;
    }
    else if (KIND_IS_ENTERPRISE(kind)) {
      Object *obj = (Object *)object_find(g_selected.special);
      if (obj == 0)
        sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
      name = obj->name;
      ship_text = astro_ship_text(obj,INFO_MARGIN,INFO_WIDTH,count);
      lines = ship_text;
    }
  }
  else if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
    long allegiance = sector->allegiance;
    strcpy(text,"Sector ");
    strcat(text,astro_sector_name(g_selected.loc.sector));
    name = text;
    memset(g_universe_text_buf,0,UNIVERSE_TEXT_BYTES);
    switch (allegiance) {
    case ALLEGIANCE_FEDERATION:
      strcpy(g_universe_text_buf,g_text_sector_aligned_with_federation);
      break;
    case ALLEGIANCE_ROMULAN:
      strcpy(g_universe_text_buf,g_text_sector_aligned_with_romulans);
      break;
    case ALLEGIANCE_NONE:
      strcpy(g_universe_text_buf,g_text_this_sector_is_nonaligned);
      break;
    case ALLEGIANCE_ZTARNIS_NEBULA:
      strcpy(g_universe_text_buf,g_text_sector_in_z_tarnis_nebula);
      break;
    case ALLEGIANCE_NEUTRAL_ZONE:
      strcpy(g_universe_text_buf,g_text_this_sector_is_in_the_neutral_zo);
      break;
    }
    if (sector->description) {
      strcat(g_universe_text_buf,"  ");
      strcat(g_universe_text_buf,sector->description);
    }
    sector_text = (char **)univrtns_wrap_text(g_universe_text_buf,text_x,w);
    lines = sector_text;
  }
  if (lines) {
    if (given_name == 0)
      screen_draw_text(x,y,name);
    else {
      char *title = (char *)util_alloc_zeroed_array((size_t)TITLE_BYTES,(char *)ASTRO_FILE,(int)0xde8);
      strcpy(title,name);
      strcat(title," ( ");
      strcat(title,given_name);
      strcat(title," )");
      screen_draw_text(x,y,title);
      util_free(title);
    }
    int ly = y + 0x24;
    short i;
    for (i = 0; i < count; i++) {
      if (*lines) {
        if (strcmp(*lines,"\x02") == 0)
          i = count;
        else
          screen_draw_text(x,ly,*lines);
      }
      lines++;
      ly += INFO_LINE_HEIGHT;
    }
    if (station)
      universe_free_text(station);
    else if (body)
      universe_free_text(body);
    else if (moon)
      universe_free_text(moon);
    else if (planet)
      universe_free_text(planet);
    else if (system)
      universe_free_text(system);
    else if (ship_text)
      univrtns_free_lines(ship_text);
    else if (sector_text)
      univrtns_free_lines(sector_text);
  }
  if (generated)
    universe_free_planets(system);
  screen_restore_text_state();
}

/** @brief Finds the known (body state bit 0) system, body or station of sector loc->sector at the point where, and stores its
 *  index in loc->system, loc->body or loc->station: systems first, then bodies, then stations.
 *  @note [asm] DOS 0x49b40. */
void astro_find_at_point(AstroPoint where,AstroLocation *loc)
{
  AstroPoint p;
  AstroSystem *system;
  AstroStation *station;
  AstroBody *body;
  AstroSector *sector;
  int i;
  int count;
  char found;

  found = 0;
  sector = &g_sectors[loc->sector];
  count = sector->system_count;
  found = 0;
  i = 0;
  system = sector->systems;
  while (!found && i < count) {
    p = system->pos;
    if (p.x == where.x && p.y == where.y && p.z == where.z && (((short)(g_body_states[system->id] & BODY_KNOWN) == (short)BODY_KNOWN) ? 1 : 0)) {
      loc->system = i;
      found = 1;
    }
    else {
      i++, system++;
    }
  }
  if (!found) {
    count = sector->body_count;
    i = 0;
    body = sector->bodies;
    while (!found && i < count) {
      p = body->pos;
      if (p.x == where.x && p.y == where.y && p.z == where.z && (((short)(g_body_states[body->id] & BODY_KNOWN) == (short)BODY_KNOWN) ? 1 : 0)) {
        loc->body = i;
        found = 1;
      }
      else {
        i++, body++;
      }
    }
  }
  if (!found) {
    count = sector->station_count;
    i = 0;
    station = sector->stations;
    while (!found && i < count) {
      p = station->pos;
      if (p.x == where.x && p.y == where.y && p.z == where.z && (((short)(g_body_states[station->id] & BODY_KNOWN) == (short)BODY_KNOWN) ? 1 : 0)) {
        loc->station = i;
        found = 1;
      }
      else {
        i++, station++;
      }
    }
  }
}

/** @brief The kind byte (+6) of the system, station or body at loc (in that order of preference); 0x90 for a special place
 *  (selection field +0xc), else -1.
 *  @note [asm] DOS 0x49d90. */
short astro_selection_kind(AstroBox *sel)
{
  AstroSector *sector;
  AstroSystem *system;
  AstroStation *station;
  AstroBody *body;

  sector = &g_sectors[sel->loc.sector];
  if (sel->loc.system != -1) {
    system = &sector->systems[sel->loc.system];
    return ((unsigned char *)system)[6];
  }
  else if (sel->loc.station != -1) {
    station = &sector->stations[sel->loc.station];
    return station->kind;
  }
  else if (sel->loc.body != -1) {
    body = &sector->bodies[sel->loc.body];
    return body->kind;
  }
  else if (sel->special != -1) {
    return ASTRO_KIND_ENTERPRISE;
  }
  else {
    return -1;
  }
}

/** @brief Works out the distance from the ship to the cursor cell (galaxy units, and km = distance * 87600000), plus
 *  a term from the in-system positions (astro_point_key of the ship's system position and the selected system):
 *  their difference when the cells coincide, else their sum. Both go to g_astro_screen (+0x28, +0x30); 0 when no cell
 *  is selected. hours_per_year (8760) is set and never read.
 *  @note [asm] DOS 0x49e6a. */
void astro_update_distance(void)
{
  long hours_per_year = 365 * 24;
  long dx;
  long dy;
  long dz;
  double km;
  double distance;

  if (g_astro_screen.space_cell.x == -1 || g_astro_screen.space_cell.y == -1 || g_astro_screen.space_cell.z == -1) {
    distance = 0.0;
    km = 0.0;
  }
  else {
    double from;
    double to;
    double diff;

    dx = g_ast->current_space.x - (g_astro_screen.space_cell.x * CELL_LIGHT_YEARS + g_astro_screen.sector_cell.x);
    dy = g_ast->current_space.y - (g_astro_screen.space_cell.y * CELL_LIGHT_YEARS + g_astro_screen.sector_cell.y);
    dz = g_ast->current_space.z - (g_astro_screen.space_cell.z * CELL_LIGHT_YEARS + g_astro_screen.sector_cell.z);
    distance = sqrt(dx * dx + dy * dy + dz * dz);
    km = distance * KM_PER_UNIT;
    from = astro_point_key(g_ast->current_system.z,g_ast->current_system.y,g_ast->current_system.x);
    to = astro_point_key(g_astro_screen.selected_system.x,g_astro_screen.selected_system.y,g_astro_screen.selected_system.z);
    if (km == 0.0) {
      if (from >= to)
        diff = from - to;
      else
        diff = to - from;
    }
    else {
      diff = from;
      diff += to;
    }
    km += diff;
  }
  g_astro_screen.distance_km = km;
  g_astro_screen.distance = distance;
}

/** @brief Returns the distance to the selection (g_astro_screen.distance, DOS 0x210288).
 *  @note DOS VA 0x4a017, 41 bytes. */
double astro_get_selection_distance(void)

{
  return g_astro_screen.distance;
}

/** @brief Recomputes the travel time to the selection at the current speed (warp or impulse): its parts
 *  (distance_parts), and the two values at +0x38 and +0x3c; then marks the course panel dirty.
 *  @note [asm] DOS 0x4a040. */
void astro_update_travel_time(void)
{
  long speed;

  speed = g_astro_screen.speed_mode == 0 ? g_astro_screen.warp : g_astro_screen.impulse;
  astro_estimate_travel_time(&g_warp_state,speed,g_astro_screen.distance_km,&g_astro_screen.distance_parts[PART_YEARS],
                &g_astro_screen.distance_parts[PART_MONTHS],&g_astro_screen.distance_parts[PART_DAYS],&g_astro_screen.distance_parts[PART_HOURS],
                &g_astro_screen.distance_parts[PART_MINUTES],&g_astro_screen.distance_parts[PART_SECONDS]);
  g_astro_screen.impulse_power = astro_estimate_impulse_power(&g_warp_state,speed,g_astro_screen.distance_parts[PART_YEARS],
                g_astro_screen.distance_parts[PART_MONTHS],g_astro_screen.distance_parts[PART_DAYS],g_astro_screen.distance_parts[PART_HOURS],
                g_astro_screen.distance_parts[PART_MINUTES],g_astro_screen.distance_parts[PART_SECONDS]);
  g_astro_screen.warp_power = astro_estimate_warp_power(&g_warp_state,speed,g_astro_screen.distance_parts[PART_YEARS],
                g_astro_screen.distance_parts[PART_MONTHS],g_astro_screen.distance_parts[PART_DAYS],g_astro_screen.distance_parts[PART_HOURS],
                g_astro_screen.distance_parts[PART_MINUTES],g_astro_screen.distance_parts[PART_SECONDS]);
  if (g_astro_warp_impulse_button != 0) {
    g_astro_warp_impulse_button->flags |= WIN_REDRAW;
  }
}

/** @brief A position's offset inside its 20-unit cell (each coordinate modulo 20).
 *  @note [asm] DOS 0x4a141 (returns the struct through the hidden ESI pointer).
 *  @note DOS VA 0x4a141, 114 bytes. */
AstroPoint astro_cell_offset(AstroPoint *p)
{
  AstroPoint r;

  r.x = p->x % CELL_LIGHT_YEARS;
  r.y = p->y % CELL_LIGHT_YEARS;
  r.z = p->z % CELL_LIGHT_YEARS;
  return r;
}

/** @brief A scalar key for a position inside a system, called as (z, y, x): (a * 3600 + b * 60 + c) * 10000 / 3600, or 0
 *  for the origin.
 *  @note [asm] DOS 0x4a1b3. */
double astro_point_key(int a,int b,int c)
{
  double key;

  if (a == 0 && b == 0 && c == 0) {
    return 0.0;
  }
  key = c;
  key += b * SECONDS_PER_MINUTE;
  key += a * SECONDS_PER_DEGREE;
  key *= 10000.0;
  key /= 3600.0;
  return key;
}

/** @note DOS VA 0x4a23f. */
void astro_draw_planet_image(int kind,int image,signed char regenerate)
{
  if (kind == g_astro_drawn_planet_kind && image == g_astro_drawn_planet_image)
    return;
  cpputils_fill_rect(GLOBE_PLACE,0xa0,0x128,COLOR_BLACK);
  screen_mark_dirty(PLANET_PICTURE);
  g_astro_drawn_planet_kind = kind;
  g_astro_drawn_planet_image = image;
  if (regenerate) {
    g_globe_gen_params.set_kind((signed char)kind);
    g_globe_gen_params.set_system((short)PICTURE_SYSTEM(image));
    g_globe_gen_params.set_picture((short)PICTURE_NUMBER(image));
    g_globe_gen_params.stale = 1;
    g_globe_gen_params.outdated = 1;
  }
  if (g_globe_gen_params.outdated) {
    g_globe_gen_params.generate(0);
    g_globe_gen_params.outdated = 0;
  }
  g_globe_gen_params.render(PIXEL_OUTSIDE);
  screen_draw_image(GLOBE_PLACE,g_globe_gen_params.image_pixels());
  screen_mark_dirty(PLANET_PICTURE);
  screen_update_frame();
}

/** @brief Space view: draws the cursor's space cell as a cube (its 8 corners projected, 12 edges in colour 0x8a) and
 *  the cell's x, y, z digits (colours 0xd3, 0xcf, 0xc7) beside its bottom-right corner (x at most 0x16b).
 *  @note [asm] DOS 0x4a388. */
void astro_draw_cursor_cube(void)
{
  AstroPoint p;
  short min_x;
  short max_x;
  short i;
  short max_y;
  short min_y;
  char text[8];
  AstroPoint q;
  ScreenPoint corner[8];

  p = g_astro_cursor_cube_points;
  astgrid_set_view(g_astro_screen.azimuth,g_astro_screen.elevation,&p,ScreenPoint(MAP_CENTRE),astro_default_view_scale());
  p.x = 0;
  p.y = 0;
  p.z = 0;
  q.x = (unsigned short)(g_astro_screen.space_cell.x * CELL_LIGHT_YEARS);
  q.y = (unsigned short)(g_astro_screen.space_cell.y * CELL_LIGHT_YEARS);
  q.z = (unsigned short)(g_astro_screen.space_cell.z * CELL_LIGHT_YEARS);
  astgrid_project(q,corner[0]);
  q.x += CELL_LIGHT_YEARS;
  astgrid_project(q,corner[1]);
  q.y += CELL_LIGHT_YEARS;
  astgrid_project(q,corner[2]);
  q.x -= CELL_LIGHT_YEARS;
  astgrid_project(q,corner[3]);
  q.y -= CELL_LIGHT_YEARS;
  q.z += CELL_LIGHT_YEARS;
  astgrid_project(q,corner[4]);
  q.x += CELL_LIGHT_YEARS;
  astgrid_project(q,corner[5]);
  q.y += CELL_LIGHT_YEARS;
  astgrid_project(q,corner[6]);
  q.x -= CELL_LIGHT_YEARS;
  astgrid_project(q,corner[7]);
  min_x = min_y = 0x280;
  max_x = max_y = 0;
  for (i = 0; i < 8; i++) {
    if (corner[i].get_x() < min_x)
      min_x = corner[i].get_x();
    if (corner[i].get_x() > max_x)
      max_x = corner[i].get_x();
    if (corner[i].get_y() < min_y)
      min_y = corner[i].get_y();
    if (corner[i].get_y() > max_y)
      max_y = corner[i].get_y();
  }
  max_x += 2;
  max_y += 2;
  screen_draw_line(corner[0].get_x(),corner[0].get_y(),corner[1].get_x(),corner[1].get_y(),COLOR_GREY_10);
  screen_draw_line(corner[1].get_x(),corner[1].get_y(),corner[2].get_x(),corner[2].get_y(),COLOR_GREY_10);
  screen_draw_line(corner[2].get_x(),corner[2].get_y(),corner[3].get_x(),corner[3].get_y(),COLOR_GREY_10);
  screen_draw_line(corner[3].get_x(),corner[3].get_y(),corner[0].get_x(),corner[0].get_y(),COLOR_GREY_10);
  screen_draw_line(corner[4].get_x(),corner[4].get_y(),corner[5].get_x(),corner[5].get_y(),COLOR_GREY_10);
  screen_draw_line(corner[5].get_x(),corner[5].get_y(),corner[6].get_x(),corner[6].get_y(),COLOR_GREY_10);
  screen_draw_line(corner[6].get_x(),corner[6].get_y(),corner[7].get_x(),corner[7].get_y(),COLOR_GREY_10);
  screen_draw_line(corner[7].get_x(),corner[7].get_y(),corner[4].get_x(),corner[4].get_y(),COLOR_GREY_10);
  screen_draw_line(corner[0].get_x(),corner[0].get_y(),corner[4].get_x(),corner[4].get_y(),COLOR_GREY_10);
  screen_draw_line(corner[1].get_x(),corner[1].get_y(),corner[5].get_x(),corner[5].get_y(),COLOR_GREY_10);
  screen_draw_line(corner[2].get_x(),corner[2].get_y(),corner[6].get_x(),corner[6].get_y(),COLOR_GREY_10);
  screen_draw_line(corner[3].get_x(),corner[3].get_y(),corner[7].get_x(),corner[7].get_y(),COLOR_GREY_10);
  screen_save_text_state();
  screen_select_font(FONT_SMALL);
  text[1] = 0;
  if (max_x > 0x16b)
    max_x = 0x16b;
  screen_set_text_colors(COLOR_VIOLET_3,COLOR_BLACK);
  text[0] = g_astro_screen.space_cell.x + '0';
  screen_draw_text(max_x,max_y,text);
  screen_set_text_colors(COLOR_FIRE_7,COLOR_BLACK);
  text[0] = g_astro_screen.space_cell.y + '0';
  screen_draw_text(max_x + 8,max_y,text);
  screen_set_text_colors(COLOR_GREEN_7,COLOR_BLACK);
  text[0] = g_astro_screen.space_cell.z + '0';
  screen_draw_text(max_x + 0x10,max_y,text);
  screen_restore_text_state();
}

/** @brief Space view overlay: a line (colour 0x90) from the ship to the cursor with the distance ("%.3lf LY", the
 *  distance rounded down to 1/1000) beside its middle; then the ship's marker and, while it travels, the course line
 *  (colour 0xa7) to the destination with its marker and the course name.  Refreshes the distance and travel time first
 *  while the ship moves.
 *  @note [asm] DOS 0x4aa60. */
void astro_draw_distance_line(void)
{
  AstroPoint q;
  ScreenPoint ship;
  ScreenPoint dest;
  ScreenPoint cursor;
  AstroPoint p;

  p = g_astro_distance_line_points;
  astgrid_set_view(g_astro_screen.azimuth,g_astro_screen.elevation,&p,ScreenPoint(MAP_CENTRE),astro_default_view_scale());
  p.x = 0;
  p.y = 0;
  p.z = 0;
  char text[64];
  long ly;
  int dx;
  bool left;
  int dy;
  int mx;
  int my;
  int w;
  if (g_ast->moving) {
    viewscr_refresh();
    astro_update_distance();
    astro_update_travel_time();
  }
  astgrid_project(g_ast->current_space,ship);
  q.x = g_astro_screen.sector_cell.x + g_astro_screen.space_cell.x * CELL_LIGHT_YEARS;
  q.y = g_astro_screen.sector_cell.y + g_astro_screen.space_cell.y * CELL_LIGHT_YEARS;
  q.z = g_astro_screen.sector_cell.z + g_astro_screen.space_cell.z * CELL_LIGHT_YEARS;
  astgrid_project(q,cursor);
  screen_draw_line(ship.get_x(),ship.get_y(),cursor.get_x(),cursor.get_y(),COLOR_CYAN);
  ly = g_astro_screen.distance * 1000.0;
  sprintf(text,"%.3lf LY",ly / 1000.0);
  dx = ship.get_x() - cursor.get_x();
  dy = ship.get_y() - cursor.get_y();
  left = dx * dy > 0 ? (bool)1 : (bool)0;
  mx = (ship.get_x() + cursor.get_x()) / 2;
  my = (ship.get_y() + cursor.get_y()) / 2;
  screen_save_text_state();
  screen_select_font(FONT_SMALL);
  screen_set_text_colors(COLOR_CYAN,COLOR_BLACK);
  if (left) {
    int tw;

    tw = text_pixel_width(text,1000);
    screen_draw_text(mx - tw - 4,my,text);
  }
  else {
    screen_draw_text(mx + 4,my + 8,text);
  }
  screen_restore_text_state();
  if (!g_ast->moving) {
    screen_draw_image_clipped(ship.get_x(),ship.get_y(),g_astro_images[MAP_ART_OWN_SHIP]);
  }
  else {
    astgrid_project(g_ast->destination_space,dest);
    screen_draw_line(ship.get_x(),ship.get_y(),dest.get_x(),dest.get_y(),COLOR_RED_7);
    screen_draw_image_clipped(ship.get_x(),ship.get_y(),g_astro_images[MAP_ART_OWN_SHIP]);
    screen_draw_image_clipped(dest.get_x(),dest.get_y(),g_astro_images[MAP_ART_DESTINATION]);
    screen_save_text_state();
    screen_select_font(FONT_SMALL);
    screen_set_text_colors(COLOR_RED_7,COLOR_BLACK);
    w = text_pixel_width(g_course_name,1000);
    if (dest.get_x() + 9 + w < 0x180) {
      screen_draw_text(dest.get_x() + 9,dest.get_y() - 4,g_course_name);
    }
    else {
      screen_draw_text(0x180 - w,dest.get_y() - 0xc,g_course_name);
    }
    screen_restore_text_state();
  }
}

/** A depth-sorted sprite entry queued for rendering in the sector view (0x14 bytes). */
struct SectorDrawItem {
  void *image;      /**< +0x00 astro.mrg image handle */
  short x;        /**< +0x04 projected screen X */
  short y;        /**< +0x06 projected screen Y */
  short base_x;   /**< +0x08 projected floor-plane X for vertical drop line */
  short base_y;   /**< +0x0a projected floor-plane Y for vertical drop line */
  short scale;    /**< +0x0c sprite scale (0x100 = 1:1) */
  short pad;      /**< +0x0e */
  long depth;     /**< +0x10 camera-space Z used for draw order */
};

/** @brief Orders projected sprites from farthest to nearest for qsort.
 *  @note DOS VA 0x4aefd, 81 bytes. */
int astro_compare_sector_depth(const void *first_item, const void *second_item)
{
  int first_depth;
  int second_depth;

  first_depth = ((const SectorDrawItem *)first_item)->depth;
  second_depth = ((const SectorDrawItem *)second_item)->depth;
  if (first_depth < second_depth)
    return 1;
  if (first_depth > second_depth)
    return -1;
  return 0;
}

enum {
  SECTOR_UNITS_PER_CELL   = 20,    /**< galaxy units per space grid cell (0x14) */
  ASTRO_COLOR_CURSOR_XY   = COLOR_BLUE_6,  /**< XY-plane wireframe square */
  ASTRO_COLOR_CURSOR_YZ   = COLOR_RED_6,  /**< YZ-plane wireframe square + crosshairs */
  ASTRO_COLOR_CURSOR_XZ   = COLOR_GREEN_6,  /**< XZ-plane wireframe square + crosshairs */
  ASTRO_COLOR_DROP_LINE   = COLOR_GREY_6,  /**< vertical drop line from object to sector floor */
  ASTRO_COLOR_SELECT_BOX  = COLOR_BLUE_4,  /**< 32x32 selection frame around chosen body */
  ASTRO_SPRITE_SCALE_1X   = 0x100, /**< unscaled 1:1 sprite factor */
  ASTRO_SPRITE_SCALE_MIN  = 0x40,
};

/** @brief Sector view: draws the 3D cursor wireframe (three orthogonal squares with crosshairs)
 *  centered on the currently selected sector cell.
 *  @note [asm] DOS VA 0x4af4e, 2040 bytes. */
void astro_draw_sector_cursor(void)
{
  short y2, y3, x0, x3, y0, x1, y1, x2;
  ScreenPoint projected(0,0);
  AstroPoint world_pt;

  /* XY-plane square (z = cursor.z) */
  world_pt.x = g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.x - 1;
  world_pt.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.y + 1;
  world_pt.z = g_astro_screen.sector_cell.z + g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL;
  astgrid_project(world_pt,projected);
  x0 = projected.get_x();
  y0 = projected.get_y();

  world_pt.x = g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.x + 1;
  world_pt.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.y + 1;
  world_pt.z = g_astro_screen.sector_cell.z + g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL;
  astgrid_project(world_pt,projected);
  x1 = projected.get_x();
  y1 = projected.get_y();

  world_pt.x = g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.x + 1;
  world_pt.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.y - 1;
  world_pt.z = g_astro_screen.sector_cell.z + g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL;
  astgrid_project(world_pt,projected);
  x2 = projected.get_x();
  y2 = projected.get_y();

  world_pt.x = g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.x - 1;
  world_pt.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.y - 1;
  world_pt.z = g_astro_screen.sector_cell.z + g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL;
  astgrid_project(world_pt,projected);
  x3 = projected.get_x();
  y3 = projected.get_y();

  screen_draw_line(x0,y0,x1,y1,ASTRO_COLOR_CURSOR_XY);
  screen_draw_line(x1,y1,x2,y2,ASTRO_COLOR_CURSOR_XY);
  screen_draw_line(x2,y2,x3,y3,ASTRO_COLOR_CURSOR_XY);
  screen_draw_line(x3,y3,x0,y0,ASTRO_COLOR_CURSOR_XY);

  /* YZ-plane square + midpoint crosshairs (x = cursor.x) */
  world_pt.x = g_astro_screen.sector_cell.x + g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL;
  world_pt.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.y + 1;
  world_pt.z = g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.z - 1;
  astgrid_project(world_pt,projected);
  x0 = projected.get_x();
  y0 = projected.get_y();

  world_pt.x = g_astro_screen.sector_cell.x + g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL;
  world_pt.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.y + 1;
  world_pt.z = g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.z + 1;
  astgrid_project(world_pt,projected);
  x1 = projected.get_x();
  y1 = projected.get_y();

  world_pt.x = g_astro_screen.sector_cell.x + g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL;
  world_pt.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.y - 1;
  world_pt.z = g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.z + 1;
  astgrid_project(world_pt,projected);
  x2 = projected.get_x();
  y2 = projected.get_y();

  world_pt.x = g_astro_screen.sector_cell.x + g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL;
  world_pt.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.y - 1;
  world_pt.z = g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.z - 1;
  astgrid_project(world_pt,projected);
  x3 = projected.get_x();
  y3 = projected.get_y();

  screen_draw_line(x0,y0,x1,y1,ASTRO_COLOR_CURSOR_YZ);
  screen_draw_line(x1,y1,x2,y2,ASTRO_COLOR_CURSOR_YZ);
  screen_draw_line(x2,y2,x3,y3,ASTRO_COLOR_CURSOR_YZ);
  screen_draw_line(x3,y3,x0,y0,ASTRO_COLOR_CURSOR_YZ);
  screen_draw_line((x0 + x1) >> 1,(y0 + y1) >> 1,(x2 + x3) >> 1,(y2 + y3) >> 1,ASTRO_COLOR_CURSOR_YZ);
  screen_draw_line((x0 + x3) >> 1,(y0 + y3) >> 1,(x1 + x2) >> 1,(y1 + y2) >> 1,ASTRO_COLOR_CURSOR_YZ);

  /* XZ-plane square + midpoint crosshairs (y = cursor.y) */
  world_pt.x = g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.x - 1;
  world_pt.y = g_astro_screen.sector_cell.y + g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL;
  world_pt.z = g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.z + 1;
  astgrid_project(world_pt,projected);
  x0 = projected.get_x();
  y0 = projected.get_y();

  world_pt.x = g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.x + 1;
  world_pt.y = g_astro_screen.sector_cell.y + g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL;
  world_pt.z = g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.z + 1;
  astgrid_project(world_pt,projected);
  x1 = projected.get_x();
  y1 = projected.get_y();

  world_pt.x = g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.x + 1;
  world_pt.y = g_astro_screen.sector_cell.y + g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL;
  world_pt.z = g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.z - 1;
  astgrid_project(world_pt,projected);
  x2 = projected.get_x();
  y2 = projected.get_y();

  world_pt.x = g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.x - 1;
  world_pt.y = g_astro_screen.sector_cell.y + g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL;
  world_pt.z = g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL + g_astro_screen.sector_cell.z - 1;
  astgrid_project(world_pt,projected);
  x3 = projected.get_x();
  y3 = projected.get_y();

  screen_draw_line(x0,y0,x1,y1,ASTRO_COLOR_CURSOR_XZ);
  screen_draw_line(x1,y1,x2,y2,ASTRO_COLOR_CURSOR_XZ);
  screen_draw_line(x2,y2,x3,y3,ASTRO_COLOR_CURSOR_XZ);
  screen_draw_line(x3,y3,x0,y0,ASTRO_COLOR_CURSOR_XZ);
  screen_draw_line((x0 + x1) >> 1,(y0 + y1) >> 1,(x2 + x3) >> 1,(y2 + y3) >> 1,ASTRO_COLOR_CURSOR_XZ);
  screen_draw_line((x0 + x3) >> 1,(y0 + y3) >> 1,(x1 + x2) >> 1,(y1 + y2) >> 1,ASTRO_COLOR_CURSOR_XZ);
}

/** The floor-grid switch occupies the low bit of this packed word's high half. */

/** DOS stack storage for the visible objects, projection inputs, and marker coordinates. */
struct SectorProjection {
  byte temporary_box[0x20];
  AstroPoint corner;
  short floor_tri[3][2];
  AstroPoint origin;
  AstroBody *body;
  AstroStation *station;
  void *floor_result;
  AstroSystem *sys;
  void *point_result;
  void *image;
  short screen_pt[2];
  void *box_result;
  SectorDrawItem *cur;
  float triangle_a_x;
  AstroSector *sector;
  float triangle_c_x;
  float triangle_a_y;
  float triangle_b_y;
  AstroBox *box;
  volatile float interpolated_floor_y;
  float depth;
  int item_count;
  short projection_center[2];
  long sector_idx;
  int scale;
  float triangle_b_x;
  SectorDrawItem *items;
  float triangle_c_y;
  short kind;
  short alignment_after_kind;
  short selection_x;
  short alignment_after_selection_x;
  int i;
  short selection_y;
  short alignment_after_selection_y;
  bool grid_behind;
  byte alignment_after_grid_behind[3];
  signed char grid_flag;
  byte alignment_after_grid_flag[3];
  unsigned char lifetime_flags;
  byte alignment_after_lifetime_flags[3];
};

extern char ScreenPoint_typesig;
#pragma aux ScreenPoint_typesig "W?$Wts0fn$ScreenPoint$$$nx[]uc"

/* Construct the 4-byte screen points using the original Watcom type record. */
extern "C" void *construct_sector_screen_points(void *array, int count, const void *type);
extern "C" void *copy_sector_screen_point(short *destination, const short *point);
#pragma aux construct_sector_screen_points "__wcpp_2_ctor_array_"
#pragma aux copy_sector_screen_point "W?$ct:ScreenPoint$n(rnx$0$)_"

/** @brief Sector view: configures the 3D projection for the active sector, determines whether the
 *  5x5x5 sector floor grid lies behind or in front of objects, collects and depth-sorts all systems,
 *  stations, bodies, and the Enterprise, draws drop lines and sprites, and frames the selection
 *  (or draws the 3D cursor wireframe via astro_draw_sector_cursor).
 *  @note [asm] DOS VA 0x4b746, 2900 bytes. */
void astro_draw_sector_view(void)
{
  signed char grid_flag;
  AstroStation *station;
  short selection_y;
  ScreenPoint screen_pt(MAP_CENTRE);
  AstroBody *body;
  short kind;
  void *image;
  ScreenPoint floor_tri[3];
  bool grid_behind;
  AstroSystem *sys;
  float depth;
  AstroSector *sector;
  AstroBox temporary_box;
  SectorDrawItem *cur;
  AstroPoint origin;
  float triangle_a_x;
  SectorDrawItem *items;
  float triangle_c_x;
  float triangle_a_y;
  AstroPoint corner;
  float triangle_b_x;
  float triangle_b_y;
  AstroBox *box;
  float interpolated_floor_y;
  float triangle_c_y;
  int item_count;

  /* Center the sector projection at the midpoint of the 20x20x20 sector cube. */
  origin.x = g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL + SECTOR_UNITS_PER_CELL / 2;
  origin.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL + SECTOR_UNITS_PER_CELL / 2;
  origin.z = g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL + SECTOR_UNITS_PER_CELL / 2;
  astgrid_set_view(g_astro_screen.azimuth, g_astro_screen.elevation, &origin,ScreenPoint(screen_pt),SECTOR_VIEW_SCALE);
  origin.x -= 10;
  origin.y -= 10;
  origin.z -= SECTOR_UNITS_PER_CELL / 2;
  /* Test the winding/orientation of the sector floor to decide grid draw order. */
  corner.x = g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL;
  corner.y = SECTOR_UNITS_PER_CELL * g_astro_screen.space_cell.y;
  long sector_idx;
  short i;
  int scale;
  corner.z = g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL;
  astgrid_project(corner, floor_tri[0]);
  corner.x += SECTOR_UNITS_PER_CELL;
  astgrid_project(corner, floor_tri[1]);
  corner.z += SECTOR_UNITS_PER_CELL;
  astgrid_project(corner, floor_tri[2]);
  triangle_a_x = floor_tri[0].get_x();
  triangle_a_y = floor_tri[0].get_y();
  triangle_b_x = floor_tri[1].get_x();
  triangle_b_y = floor_tri[1].get_y();
  triangle_c_x = floor_tri[2].get_x();
  triangle_c_y = floor_tri[2].get_y();
  if (floor_tri[2].get_x() > floor_tri[1].get_x()) {
    interpolated_floor_y = ((triangle_a_x - triangle_b_x) / (triangle_c_x - triangle_b_x)) * (triangle_c_y - triangle_b_y) + triangle_b_y;
    if (interpolated_floor_y > triangle_a_y) {
      grid_behind = true;
    }
    else {
      grid_behind = false;
    }
  }
  else if (floor_tri[2].get_x() < floor_tri[1].get_x()) {
    interpolated_floor_y = ((triangle_a_x - triangle_c_x) / (triangle_b_x - triangle_c_x)) * (triangle_b_y - triangle_c_y) + triangle_c_y;
    if (interpolated_floor_y < triangle_a_y) {
      grid_behind = true;
    }
    else {
      grid_behind = false;
    }
  }
  else if (triangle_a_x > triangle_b_x) {
    grid_behind = true;
  }
  else {
    grid_behind = false;
  }
  grid_flag = 0;
  if ((int)g_astro_screen.show_features & FEATURE_GRID) {
    grid_flag |= 4;
  }
  if (grid_flag && grid_behind) {
    astgrid_drawgrids_screen_points(grid_flag,5,5,5,4,origin,&g_astro_map_clip);
  }
  /* Collect and project all sector click boxes (systems, stations, bodies). */
  sector_idx = universe_sector_index(g_astro_screen.space_cell.x,g_astro_screen.space_cell.y,g_astro_screen.space_cell.z);
  sector = &g_sectors[sector_idx];
  box = g_astro_screen.boxes;
  item_count = 0;
  items = (SectorDrawItem *)util_alloc_zeroed_array(size_t((g_box_count + 1) * sizeof(SectorDrawItem)),
                                               ASTRO_FILE, 0x1177);
  cur = items;
  for (i = 0; i < g_box_count; i++) {
    scale = ASTRO_SPRITE_SCALE_1X;
    kind = astro_selection_kind(box);
    if (KIND_IS_SYSTEM(kind)) {
      sys = &sector->systems[box->loc.system];
      origin = sys->pos;
      image = g_astro_images[(sys->star_class / STAR_SUBCLASSES) + MAP_ART_STARS];
      scale = STAR_FULL_SIZE - sys->magnitude;
      if (scale < ASTRO_SPRITE_SCALE_MIN) {
        scale = ASTRO_SPRITE_SCALE_MIN;
      }
      if (scale > ASTRO_SPRITE_SCALE_1X) {
        scale = ASTRO_SPRITE_SCALE_1X;
      }
    }
    else if (KIND_IS_STATION(kind)) {
      station = &sector->stations[box->loc.station];
      origin = station->pos;
      image = g_astro_images[station->kind - (ASTRO_KIND_DEEP_SPACE_STATION - MAP_ART_STATIONS)];
    }
    else if (KIND_IS_BODY(kind)) {
      body = &sector->bodies[box->loc.body];
      origin = body->pos;
      image = g_astro_images[body->kind - (ASTRO_KIND_ANTIMATTER_CLOUD - MAP_ART_BODIES)];
    }
    astgrid_project_with_depth(origin, screen_pt, depth);
    cur->depth = depth;
    box->x = screen_pt.get_x();
    box->y = screen_pt.get_y();
    if ((int)g_astro_screen.show_features & FEATURE_GRID) {
      origin.y = SECTOR_UNITS_PER_CELL * g_astro_screen.space_cell.y;
      astgrid_project(origin, screen_pt);
      box->base_x = screen_pt.get_x();
      box->base_y = screen_pt.get_y();
    }
    if (kind != ASTRO_KIND_HIDDEN_BODY) {
      cur->image = image;
      cur->scale = scale;
      cur->x = box->x;
      cur->y = box->y;
      cur->base_x = box->base_x;
      cur->base_y = box->base_y;
      cur++;
      item_count++;
    }
    box++;
  }
  /* Append the Enterprise marker if the ship is currently inside this sector. */
  origin = g_ast->current_space;
  if (origin.x / SECTOR_UNITS_PER_CELL == g_astro_screen.space_cell.x &&
      origin.y / SECTOR_UNITS_PER_CELL == g_astro_screen.space_cell.y &&
      origin.z / SECTOR_UNITS_PER_CELL == g_astro_screen.space_cell.z) {
    item_count++;
    image = g_astro_images[MAP_ART_ENTERPRISE];
    astgrid_project_with_depth(origin, screen_pt, depth);
    cur->depth = depth;
    short ship_x;

    ship_x = screen_pt.get_x();
    short ship_y = screen_pt.get_y();
    short ship_base_x;                       /* set, and drawn from, only with the grid */
    short ship_base_y;
    if ((int)g_astro_screen.show_features & FEATURE_GRID) {
      origin.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL;
      astgrid_project(origin, screen_pt);
      ship_base_x = screen_pt.get_x();
      ship_base_y = screen_pt.get_y();
    }
    cur->image = image;
    cur->scale = ASTRO_SPRITE_SCALE_1X;
    cur->x = ship_x;
    cur->y = ship_y;
    cur->base_x = ship_base_x;
    cur->base_y = ship_base_y;
  }
  /* Painter's algorithm: sort back-to-front by camera depth and draw drop lines + sprites. */
  short selection_x;
  qsort(items, item_count, sizeof(SectorDrawItem), astro_compare_sector_depth);
  cur = items;
  for (i = 0; i < item_count; i++) {
    if ((int)g_astro_screen.show_features & FEATURE_GRID) {
      screen_draw_line(cur->x,cur->y,cur->base_x,cur->base_y,ASTRO_COLOR_DROP_LINE);
    }
    if (cur->scale == ASTRO_SPRITE_SCALE_1X) {
      screen_draw_image_clipped(cur->x,cur->y,cur->image);
    }
    else {
      int bounds_code = VIEW_BOUNDS;
      int half_size = (cur->scale * SPRITE_HALF_SIZE) / ASTRO_SPRITE_SCALE_1X;
      screen_draw_scaled(cur->x - half_size,cur->y - half_size,cur->image,bounds_code,cur->scale,0,0);
    }
    cur++;
  }
  /* Frame the selected object (32x32 box), or draw the 3D sector cursor when nothing is selected. */
  if (g_box_count != 0) {
    i = astro_box_of(&g_selected.loc,g_astro_screen.which_screen);
    if (i != -1) {
      kind = astro_selection_kind(&g_astro_screen.boxes[i]);
    }
    if (i != -1 && kind != ASTRO_KIND_HIDDEN_BODY) {
      selection_x = g_astro_screen.boxes[i].x;
      selection_y = g_astro_screen.boxes[i].y;
      screen_draw_hline(selection_y - 0x10,selection_x - 0x10,selection_x + 0x10,ASTRO_COLOR_SELECT_BOX);
      screen_draw_hline(selection_y + 0x10,selection_x - 0x10,selection_x + 0x10,ASTRO_COLOR_SELECT_BOX);
      screen_draw_vline(selection_x - 0x10,selection_y - 0x10,selection_y + 0x10,ASTRO_COLOR_SELECT_BOX);
      screen_draw_vline(selection_x + 0x10,selection_y - 0x10,selection_y + 0x10,ASTRO_COLOR_SELECT_BOX);
    }
    else {
      astro_draw_sector_cursor();
    }
  }
  else {
    astro_draw_sector_cursor();
  }
  if (grid_flag && !grid_behind) {
    origin.x = g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL + SECTOR_UNITS_PER_CELL / 2;
    origin.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL + SECTOR_UNITS_PER_CELL / 2;
    origin.z = g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL + SECTOR_UNITS_PER_CELL / 2;
    origin.x -= 10;
    origin.y -= 10;
    origin.z -= SECTOR_UNITS_PER_CELL / 2;
    astgrid_drawgrids_screen_points(grid_flag,5,5,5,4,origin,&g_astro_map_clip);
  }
  util_free(items);
}

/** A star's picture on the system view (DOS 0x159eda, indexed by spectral class 0..6, O to M). */
struct StarPicture {
  short picture;                 /**< astro.mrg entry (the second star of a binary uses the next one) */
  short height;                  /**< drawn with its top at 0x4c - height */
};
/** Global star pictures. [inf] (DOS 0x159eda) */
extern StarPicture g_star_pictures[];  /**< DOS 0x159eda */

/** @brief The system view: the star (both, for a binary) with its spectral type ("G2") and magnitude ("-1.5"); each
 *  click box's planet (with its class letter, an orbit line from the last one and a tick per moon), moon, station or
 *  body; then the selected planet's picture or station.  With no click boxes the system is unscanned or has no planets,
 *  and the view says so; a system not yet charted (g_body_states bit 1) is marked "UNCHARTED".
 *  @note [asm] DOS 0x4c29a. */
void astro_draw_system_view(void)
{
  /*D*/
  char text[12];
  short magnitude;
  short x;
  short i;
  short rem;
  short n;
  short line_x;
  short star_class;
  AstroPlanet *planet;
  short picture;
  int image;
  int cls;
  AstroSector *sector;
  AstroBox *box;
  short remaining;
  AstroSystem *system;

  /*E*/
  screen_save_text_state();
  screen_select_font(FONT_BLUE);
  cpputils_fill_rect(LOCATION_LINES,COLOR_BLACK);
  screen_mark_dirty(LOCATION_LINES);
  sector = &g_sectors[g_selected.loc.sector];
  system = &sector->systems[g_selected.loc.system];
  star_class = system->star_class;
  magnitude = system->magnitude;
  picture = g_star_pictures[star_class / STAR_SUBCLASSES].picture;
  x = 10;
  i = 0;
  n = 0;
  while (n == (short)0) {
    rem = star_class % 10;
    star_class /= STAR_SUBCLASSES;
    screen_draw_image(x,0x4c - g_star_pictures[star_class].height,g_astro_images[picture]);
    switch ((unsigned long)(star_class * STAR_SUBCLASSES)) {
      case STAR_O:
        strcpy(text,"O");
        break;
      case STAR_B:
        strcpy(text,"B");
        break;
      case STAR_A:
        strcpy(text,"A");
        break;
      case STAR_F:
        strcpy(text,"F");
        break;
      case STAR_G:
        strcpy(text,"G");
        break;
      case STAR_K:
        strcpy(text,"K");
        break;
      case STAR_M:
        strcpy(text,"M");
        break;
    }
    itoa(rem,text + 5,10);
    strcat(text,text + 5);
    screen_draw_text(x + 3,0x83,text);
    text[0] = '\0';
    if ((int)magnitude < 0) {
      magnitude *= -1;
      strcpy(text,"-");
    }
    rem = magnitude % 10;
    magnitude = magnitude / 10;
    itoa(magnitude,text + 5,10);
    strcat(text,text + 5);
    strcat(text,".");
    itoa(rem,text + 8,10);
    strcat(text,text + 8);
    screen_draw_text(x + 3,0x93,text);
    if (i == 0) {
      if ((bool)(system->flags & SYSTEM_BINARY)) {
        universe_binary_star(system,(short *)&star_class,(ushort *)&magnitude);
        picture = g_star_pictures[star_class / STAR_SUBCLASSES].picture + 1;
        x = 0x15e;
        i++;
      }
      else {
        n = 1;
      }
    }
    else {
      n = 1;
    }
  }
  if (!(((unsigned short)(g_body_states[system->id] & BODY_KNOWN) == (unsigned short)BODY_KNOWN) ? 1 : 0)) {
    screen_select_font(FONT_LARGE_BLUE);
    char *uncharted = "UNCHARTED";
    screen_draw_text(UNCHARTED_MESSAGE,uncharted);
  }
  if (g_astro_screen.boxes) {
    universe_gen_planets(system,g_selected.loc.sector);
    remaining = 0;
    box = g_astro_screen.boxes;
    for (i = 0; i < g_box_count; i++) {
      if (box->loc.moon == -1 && box->loc.station == -1 && box->loc.body == -1) {
        remaining++;
      }
      box++;
    }
    line_x = 0x26;
    box = g_astro_screen.boxes;
    for (i = 0; i < g_box_count; i++) {
      planet = &system->planets[box->loc.planet];
      if (box->loc.moon != -1) {
        screen_draw_image_clipped(box->x,box->y,g_astro_images[MAP_ART_MOON]);
      }
      else if (box->loc.station != -1) {
        switch (system->station_kind) {
          case ASTRO_KIND_OUTPOST:
            screen_draw_image_clipped(box->x,box->y,g_astro_images[MAP_ART_OUTPOST]);
            break;
          case ASTRO_KIND_STARBASE:
            screen_draw_image_clipped(box->x,box->y,g_astro_images[MAP_ART_STARBASE_IN_ORBIT]);
            break;
        }
      }
      else if (box->loc.body != -1) {
        screen_draw_image_clipped(box->x,box->y,g_astro_images[MAP_ART_ASTEROID_BELT]);
      }
      else {
        remaining--;
        cls = planet->planet_class;
        if (remaining != (short)0) {
          screen_draw_hline(0x4c,line_x,box->x + g_planet_sizes[cls].radius,COLOR_GREY_6);
          line_x = box->x + g_planet_sizes[cls].radius;
        }
        else {
          screen_draw_hline(0x4c,line_x,box->x,COLOR_GREY_6);
        }
        screen_draw_image_clipped(box->x,box->y,g_astro_images[cls + MAP_ART_PLANETS]);
        switch (cls) {
          case CLASS_S:
            strcpy(text,"S");
            break;
          case CLASS_T:
            strcpy(text,"T");
            break;
          case CLASS_A:
            strcpy(text,"A");
            break;
          case CLASS_B:
            strcpy(text,"B");
            break;
          case CLASS_G:
            strcpy(text,"G");
            break;
          case CLASS_M:
            strcpy(text,"M");
            break;
          case CLASS_N:
            strcpy(text,"N");
            break;
          case CLASS_F:
            strcpy(text,"F");
            break;
          case CLASS_E:
            strcpy(text,"E");
            break;
          case CLASS_D:
            strcpy(text,"D");
            break;
          case CLASS_C:
            strcpy(text,"C");
            break;
          case CLASS_J:
            strcpy(text,"J");
            break;
          case CLASS_K:
            strcpy(text,"K");
            break;
          case CLASS_L:
            strcpy(text,"L");
            break;
          case CLASS_H:
            strcpy(text,"H");
            break;
          case CLASS_I:
            strcpy(text,"I");
            break;
        }
        screen_draw_text(box->x,0x66,text);
        n = planet->moon_count;
        if (n) {
          screen_set_clip(&g_astro_map_clip);
          screen_draw_line(box->x,box->y - g_planet_sizes[cls].radius,box->x - n * 3,
                                      PLANET_ROW_Y - g_planet_sizes[cls].radius - n * 9,COLOR_GREY_6);
        }
      }
      box++;
    }
    universe_free_planets(system);
    if (g_box_count != 0) {
      i = astro_box_of(&g_selected.loc,(short)g_astro_screen.which_screen);
      if (i != -1) {
        short kind = astro_place_kind(&g_selected.loc);
        if (!(kind == ASTRO_KIND_STARBASE || kind == ASTRO_KIND_OUTPOST)) {
          screen_draw_image_clipped(g_astro_screen.boxes[i].x,0x92,g_astro_images[MAP_ART_POINTER]);
          cls = astro_place_size(&g_astro_screen.boxes[i].loc);
          image = astro_place_picture(&g_astro_screen.boxes[i].loc);
          astro_draw_planet_image(cls,image,1);
        }
        else {
          screen_draw_image_clipped(g_astro_screen.boxes[i].x,0x92,g_astro_images[MAP_ART_POINTER]);
          g_globe_gen_params.outdated = 1;
          g_astro_drawn_planet_kind = -1;
          g_astro_drawn_planet_image = -1;
          if (kind == ASTRO_KIND_STARBASE) {
            screen_draw_image(STATION_PICTURE,g_astro_images[MAP_ART_STARBASE_LARGE]);
          }
          else if (kind == ASTRO_KIND_OUTPOST) {
            screen_draw_image(STATION_PICTURE,g_astro_images[MAP_ART_OUTPOST_LARGE]);
          }
          screen_mark_dirty(STATION_AREA);
        }
      }
    }
  }
  else {
    screen_save_text_state();
    screen_select_font(FONT_LARGE_BLUE);
    if (!(((bool)(g_body_states[system->id] & BODY_SCANNED)) ? 1 : 0)) {
      astgrid_draw_centered_text(MAP_MESSAGE,g_text_unscanned_star_system);
    }
    else {
      astgrid_draw_centered_text(MAP_MESSAGE,g_text_no_planets);
    }
    screen_restore_text_state();
  }
  screen_restore_text_state();
}

/** @brief Draws the selected station's panel: its picture by kind (0x80, 0x81, 0x82: resource table +0x140, +0x148,
 *  +0x13c) centred above (0xc3, 0x128), and its name below.
 *  @note [asm] DOS 0x4cd7f. */
void astro_draw_station_panel(void)
{
  AstroSector *sector;
  AstroStation *station;
  short *picture;
  short *p;
  short w;
  short h;

  screen_save_text_state();
  screen_select_font(FONT_BLUE);
  cpputils_fill_rect(LOCATION_LINES,COLOR_BLACK);
  screen_mark_dirty(LOCATION_LINES);
  sector = &g_sectors[g_selected.loc.sector];
  station = &sector->stations[g_selected.loc.station];
  switch (station->kind) {
  case ASTRO_KIND_DEEP_SPACE_STATION:
    picture = (short *)g_astro_images[MAP_ART_DEEP_SPACE_STATION_LARGE];
    break;
  case ASTRO_KIND_COMM_RELAY:
    picture = (short *)g_astro_images[MAP_ART_COMM_RELAY_LARGE];
    break;
  case ASTRO_KIND_BUOY:
    picture = (short *)g_astro_images[MAP_ART_BUOY_LARGE];
    break;
  default:
    break;
  }
  p = picture;
  w = *p++;
  h = *p;
  screen_draw_image((short)(0xc3 - w / 2),(short)(0x128 - h),picture);
  astgrid_draw_centered_text(STATION_NAME,station->name);
  screen_restore_text_state();
}

/** @brief Space view: sets the grid projection (view angles, origin DOS 0x15a114, centre (0xc2, 0xb8)), draws the
 *  8x8x8 grid with the cursor cell selected, the bodies (astro_draw_cursor_cube), then a line (colour 0x90) from the ship's
 *  sector to the cursor cell.
 *  @note [asm] DOS 0x4cecc. */
void astro_draw_course_line(void)
{
  AstroPoint p;

  p = g_astro_course_line_points;
  astgrid_set_view(g_astro_screen.azimuth,g_astro_screen.elevation,&p,ScreenPoint(MAP_CENTRE),astro_default_view_scale());
  p.x = 0;
  p.y = 0;
  p.z = 0;
  astgrid_draw_selected_slices(8,8,8,0x14,p,&g_astro_map_clip,g_astro_screen.space_cell.x,g_astro_screen.space_cell.y,
                                     g_astro_screen.space_cell.z);
  astro_draw_cursor_cube();
  ScreenPoint a;
  ScreenPoint b;
  p = g_ast->current_space;
  astgrid_project(p,a);
  p.x = g_astro_screen.space_cell.x * CELL_LIGHT_YEARS + g_astro_screen.sector_cell.x;
  p.y = g_astro_screen.space_cell.y * CELL_LIGHT_YEARS + g_astro_screen.sector_cell.y;
  p.z = g_astro_screen.space_cell.z * CELL_LIGHT_YEARS + g_astro_screen.sector_cell.z;
  astgrid_project(p,b);
  screen_draw_line(a.get_x(),a.get_y(),b.get_x(),b.get_y(),COLOR_CYAN);
}

/** @brief Space view: sets the grid projection (view angles, origin DOS 0x15a120, centre (0xc2, 0xb8)).  Without the
 *  "systems" feature bit (show_features & 2) it draws the course-line view (astro_draw_course_line); otherwise it draws
 *  the grid (show_features & 1), projects every click box's place (system, station, body or object) to the screen,
 *  stores the screen position in the box, and draws each one: a dot (5 dots when show_features & 4 and the box has
 *  filter bit 1, a ring of 8 when show_features & 8 and filter bit 4), or an object's dot and name.  Then the bodies
 *  (astro_draw_cursor_cube, with the grid) and the scale (astro_draw_distance_line).
 *  @note [asm] DOS 0x4d05f.  i and colour are shorts (Watcom 10.0 stores a short with `mov dword`/`inc dword`); the
 *  declaration order is the one whose Shell-sorted frame gives the original's slots. */
void astro_draw_space_map(void)
{
  short i;
  AstroStation *station;
  short colour;
  short kind;
  AstroBody *body;
  AstroSector *sector;
  AstroSystem *system;
  AstroPoint *points;
  ScreenPoint *screen;
  signed char grid;
  AstroBox *box;
  AstroPoint p;
  ScreenPoint unused[8];

  p = g_astro_space_map_points;
  astgrid_set_view(g_astro_screen.azimuth,g_astro_screen.elevation,&p,ScreenPoint(MAP_CENTRE),astro_default_view_scale());
  p.x = 0;
  p.y = 0;
  p.z = 0;
  grid = 0;
  if ((int)g_astro_screen.show_features & FEATURE_GRID)
    grid = GRID_ALL_SIDES;
  if (!((int)g_astro_screen.show_features & FEATURE_SYSTEMS))
    astro_draw_course_line();
  else {
  if (grid)
    astgrid_drawgrids_screen_points(grid,8,8,8,0x14,p,&g_astro_map_clip);
  if (g_box_count != 0) {
    points = new (ASTRO_FILE,0x13f8) AstroPoint[g_box_count];
    screen = new (ASTRO_FILE,0x13f9) ScreenPoint[g_box_count];
    box = g_astro_screen.boxes;
    for (i = 0; i < g_box_count; i++) {
      sector = &g_sectors[box->loc.sector];
      kind = astro_selection_kind(box);
      if (KIND_IS_SYSTEM(kind)) {
        system = &sector->systems[box->loc.system];
        p = system->pos;
      }
      else if (KIND_IS_STATION(kind)) {
        station = &sector->stations[box->loc.station];
        p = station->pos;
      }
      else if (KIND_IS_BODY(kind)) {
        body = &sector->bodies[box->loc.body];
        p = body->pos;
      }
      else if (KIND_IS_ENTERPRISE(kind)) {
        Object *obj = object_find(box->special);
        if (obj == 0)
          sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
        p.x = obj->universe.x;
        p.y = obj->universe.y;
        p.z = obj->universe.z;
      }
      points[i].x = p.x;
      points[i].y = p.y;
      points[i].z = p.z;
      box++;
    }
    sounds_service();
    astgrid_renderpoints_transformed_buffer(g_box_count,points,screen);
    box = g_astro_screen.boxes;
    for (i = 0; i < g_box_count; i++) {
      box->x = screen[i].get_x();
      box->y = screen[i].get_y();
      kind = astro_selection_kind(box);
      if (!(KIND_IS_ENTERPRISE(kind))) {
        if (box->loc.sector == g_selected.loc.sector)
          colour = COLOR_RED_7;
        else
          colour = COLOR_GREY_13;
        if ((bool)(box->filter & BOX_STARBASE)) {
          if ((int)g_astro_screen.show_features & FEATURE_STARBASES) {
            screen_put_pixel(box->x - 1,box->y - 1,COLOR_GREY_13);
            screen_put_pixel(box->x,box->y - 1,COLOR_GREY_13);
            screen_put_pixel(box->x + 1,box->y - 1,COLOR_GREY_13);
            screen_put_pixel(box->x - 1,box->y,COLOR_GREY_13);
            screen_put_pixel(box->x + 1,box->y,COLOR_GREY_13);
            screen_put_pixel(box->x - 1,box->y + 1,COLOR_GREY_13);
            screen_put_pixel(box->x,box->y + 1,COLOR_GREY_13);
            screen_put_pixel(box->x + 1,box->y + 1,COLOR_GREY_13);
          }
          else
            screen_put_pixel(box->x,box->y,box->colour);
        }
        else if ((bool)(box->filter & BOX_INHABITED)) {
          if ((int)g_astro_screen.show_features & FEATURE_INHABITED) {
            screen_put_pixel(box->x,box->y - 1,box->colour);
            screen_put_pixel(box->x - 1,box->y,box->colour);
            screen_put_pixel(box->x,box->y,box->colour);
            screen_put_pixel(box->x + 1,box->y,box->colour);
            screen_put_pixel(box->x,box->y + 1,box->colour);
          }
          else
            screen_put_pixel(box->x,box->y,box->colour);
        }
        else
          screen_put_pixel(box->x,box->y,box->colour);
      }
      else {
        screen_draw_image_clipped(box->x,box->y,g_astro_images[MAP_ART_SHIP]);
        Object *obj = object_find(box->special);
        if (obj == 0)
          sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
        screen_save_text_state();
        screen_select_font(FONT_SMALL);
        screen_set_text_colors(COLOR_GREY_14,COLOR_BLACK);
        int w = text_pixel_width(obj->name,1000);
        if (box->x + 9 + w < 0x180)
          screen_draw_text(box->x + 9,box->y - 4,obj->name);
        else
          screen_draw_text(0x180 - w,box->y - 0xc,obj->name);
        screen_restore_text_state();
      }
      box++;
    }
    util_free(screen);
    util_free(points);
  }
  if ((int)g_astro_screen.show_features & FEATURE_GRID)
    astro_draw_cursor_cube();
  astro_draw_distance_line();
  }
}

/** @brief Redraws the sector cells of the space screen. */
void astro_redraw_sector_grid(void)
{
  AstroSector shown;
  char text[200];

  cpputils_fill_rect(MAP_VIEW,COLOR_BLACK);
  screen_mark_dirty(MAP_VIEW);
  screen_save_text_state();
  screen_select_font(FONT_LARGE_BLUE);
  shown = (*(&g_sectors))[g_astro_screen.selected_sector];
  cpputils_fill_rect(SECTOR_TITLE,COLOR_BLACK);
  screen_mark_dirty(SECTOR_TITLE);
  strcpy(text,astro_sector_name(g_selected.loc.sector));
  sprintf(text,"%s %d-%d-%d",astro_sector_name(g_selected.loc.sector),g_astro_screen.space_cell.x,g_astro_screen.space_cell.y,g_astro_screen.space_cell.z);
  string_to_upper(text);
  screen_draw_text(SECTOR_NAME,text);
  screen_select_font(FONT_BLUE);
  if (g_selected.loc.sector != -1 && g_astro_screen.which_screen != ASTRO_VIEW_SYSTEM) {
    astro_location_name(&g_selected.loc,text);
  cpputils_fill_rect(SELECTION_TITLE,COLOR_BLACK);
  screen_mark_dirty(SELECTION_TITLE);
    screen_draw_text(199 - (strlen(text) >> 1) * 4,0x1e,text);
  }
  screen_select_font(FONT_LARGE_BLUE);
  cpputils_fill_rect(ELEVATION_NUMBER,COLOR_BLACK);
  screen_mark_dirty(ELEVATION_NUMBER);
  sprintf(text,"@E: %03d",g_astro_screen.elevation);
  screen_draw_text(ELEVATION_TEXT,text);
  cpputils_fill_rect(AZIMUTH_NUMBER,COLOR_BLACK);
  screen_mark_dirty(AZIMUTH_NUMBER);
  sprintf(text,"@A: %03d",g_astro_screen.azimuth);
  screen_draw_text(AZIMUTH_TEXT,text);
  screen_restore_text_state();
  switch (g_astro_screen.which_screen) {
  case ASTRO_VIEW_SPACE:
    astro_draw_space_map();
    break;
  case ASTRO_VIEW_SECTOR:
    astro_draw_sector_view();
    break;
  case ASTRO_VIEW_SYSTEM:
    screen_save_text_state();
    screen_select_font(FONT_LARGE_BLUE);
    if (g_selected.loc.system != -1) {
      AstroSector *sector = &(*(&g_sectors))[g_selected.loc.sector];
      AstroSystem *system = &sector->systems[g_selected.loc.system];
      astro_draw_system_view();
      return;
    }
    else if (g_selected.loc.station != -1) {
      astro_draw_station_panel();
      return;
    }
    else {
      astgrid_draw_centered_text(MAP_MESSAGE,g_text_no_planets);
      screen_mark_dirty(MAP_MESSAGE_AREA);
      screen_restore_text_state();
    }
  }
}

/** @brief The click box of the place loc: matched by system (and, in the system view, by planet, moon and station too), else
 *  by station, else by body.
 *  @return its index in the box list, or -1 (also when there are no boxes).
 *  @note [asm] DOS 0x4dba6. */
int astro_box_of(AstroLocation *loc,short view)
{
  AstroBox *box;
  int i;
  char found;

  found = 0;
  i = 0;
  if (g_astro_screen.boxes != NULL) {
    box = g_astro_screen.boxes;
    while (!found && (short)i < g_box_count) {
      if (loc->system != -1) {
        if (loc->system == box->loc.system) {
          if (view == 2) {
            if (loc->planet == box->loc.planet && loc->moon == box->loc.moon && loc->station == box->loc.station) {
              found = 1;
            }
            else {
              i++, box++;
            }
          }
          else {
            found = 1;
          }
        }
        else {
          i++, box++;
        }
      }
      else if (loc->station != -1) {
        if (loc->station == box->loc.station) {
          found = 1;
        }
        else {
          i++, box++;
        }
      }
      else if (loc->body != -1) {
        if (loc->body == box->loc.body) {
          found = 1;
        }
        else {
          i++, box++;
        }
      }
      else {
        i++, box++;
      }
    }
    if (found) {
      return i;
    }
    else {
      return -1;
    }
  }
  else {
    return -1;
  }
}

/** @brief The kind code of the place loc: -1 without a planet, 0x22 a moon, the system's byte +0x23 for a station, 0x47 a body,
 *  else 0x21 (a planet).
 *  @note [asm] DOS 0x4dd14. */
short astro_place_kind(AstroLocation *loc)
{
  AstroSector *sector;
  AstroSystem *system;
  int kind;

  sector = &g_sectors[loc->sector];
  system = &sector->systems[loc->system];
  if (loc->planet != -1) {
    if (loc->moon != -1) {
      kind = ASTRO_KIND_MOON;
    }
    else if (loc->station != -1) {
      kind = system->station_kind;
    }
    else if (loc->body != -1) {
      kind = ASTRO_KIND_ORBITING_BODY;
    }
    else {
      kind = ASTRO_KIND_PLANET;
    }
  }
  else {
    kind = -1;
  }
  return kind;
}

/** @brief The size (index into g_planet_sizes) of the planet or moon at loc; generates the system's planets for the lookup.
 *  The result is undefined when loc names no planet.
 *  @note [asm] DOS 0x4ddc1. */
short astro_place_size(AstroLocation *loc)
{
  AstroSystem *system;
  AstroSector *sector;
  short size;
  AstroPlanet *planet;

  if (loc->sector != -1) {
    sector = &g_sectors[loc->sector];
    if (loc->system != -1) {
      system = &sector->systems[loc->system];
      if (loc->planet != -1) {
        universe_gen_planets(system,loc->sector);
        planet = &system->planets[loc->planet];
        if (loc->moon != -1) {
          AstroMoon *moon;
          moon = &planet->moons[loc->moon];
          size = moon->planet_class;
        }
        else {
          size = planet->planet_class;
        }
        universe_free_planets(system);
      }
    }
  }
  return size;
}

/** @brief The picture number of the planet or moon at loc (for astro_draw_planet_image); generates the system's planets
 *  for the lookup.  The result is undefined when loc names no planet.
 *  @note [asm] DOS 0x4dea8. */
long astro_place_picture(AstroLocation *loc)
{
  AstroSector *sector;
  AstroSystem *system;
  AstroPlanet *planet;
  AstroMoon *moon;
  long picture;

  if (loc->sector != -1) {
    sector = &g_sectors[loc->sector];
    if (loc->system != -1) {
      system = &sector->systems[loc->system];
      if (loc->planet != -1) {
        universe_gen_planets(system,loc->sector);
        planet = &system->planets[loc->planet];
        if (loc->moon != -1) {
          moon = &planet->moons[loc->moon];
          picture = moon->seed;
        }
        else {
          picture = planet->seed;
        }
        universe_free_planets(system);
      }
    }
  }
  return picture;
}

/** @brief Redraws the cursor-cell readout under the map (x 0xc1..0x119, y 0x19d..0x1b2): the space-grid cell
 *  (g_astro_screen.space_cell) on the space view, else the sector-grid cell, each axis "%02d".
 *  @note [asm] DOS 0x4df8b. */
void astro_draw_cursor_cell(void)
{
  char text[4];

  cpputils_fill_rect(CURSOR_CELL,COLOR_BLACK);
  screen_mark_dirty(CURSOR_CELL);
  screen_save_text_state();
  screen_select_font(FONT_BLUE);
  if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
    sprintf(text,"%02d",g_astro_screen.space_cell.x);
    screen_draw_text(CURSOR_X,text);
    sprintf(text,"%02d",g_astro_screen.space_cell.y);
    screen_draw_text(CURSOR_Y,text);
    sprintf(text,"%02d",g_astro_screen.space_cell.z);
    screen_draw_text(CURSOR_Z,text);
  }
  else {
    sprintf(text,"%02d",g_astro_screen.sector_cell.x);
    screen_draw_text(CURSOR_X,text);
    sprintf(text,"%02d",g_astro_screen.sector_cell.y);
    screen_draw_text(CURSOR_Y,text);
    sprintf(text,"%02d",g_astro_screen.sector_cell.z);
    screen_draw_text(CURSOR_Z,text);
  }
  screen_restore_text_state();
}

/** @brief Redraws the ship-cell readout (x 0x13b..0x193): on the space view the ship's sector (current_space / 20),
 *  else its cell inside the sector (current_space % 20), each axis "%02d".
 *  @note [asm] DOS 0x4e115. */
void astro_draw_ship_cell(void)
{
  char text[4];

  cpputils_fill_rect(SHIP_CELL,COLOR_BLACK);
  screen_save_text_state();
  screen_select_font(FONT_BLUE);
  if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
    long x;
    long y;
    long z;
    x = g_ast->current_space.x / CELL_LIGHT_YEARS;
    y = g_ast->current_space.y / CELL_LIGHT_YEARS;
    z = g_ast->current_space.z / CELL_LIGHT_YEARS;
    sprintf(text,"%02d",x);
    screen_draw_text(SHIP_X,text);
    sprintf(text,"%02d",y);
    screen_draw_text(SHIP_Y,text);
    sprintf(text,"%02d",z);
    screen_draw_text(SHIP_Z,text);
  }
  else {
    long x;
    long y;
    long z;
    x = g_ast->current_space.x % CELL_LIGHT_YEARS;
    y = g_ast->current_space.y % CELL_LIGHT_YEARS;
    z = g_ast->current_space.z % CELL_LIGHT_YEARS;
    sprintf(text,"%02d",x);
    screen_draw_text(SHIP_X,text);
    sprintf(text,"%02d",y);
    screen_draw_text(SHIP_Y,text);
    sprintf(text,"%02d",z);
    screen_draw_text(SHIP_Z,text);
  }
  screen_restore_text_state();
  screen_mark_dirty(SHIP_CELL_AREA);
}

/** @note DOS VA 0x4e329. */
/** @brief Writes a location's name: the moon, the system's station, "Asteroid belt", the planet or the system, or a station
 *  in open space; empty for anything else.
 *  @note [asm] DOS 0x4e329. */
void astro_location_name(AstroLocation *loc,char *name)
{
  AstroSector *sector;
  AstroSystem *system;
  AstroPlanet *planet;
  AstroMoon *moon;
  AstroStation *sector_station;
  AstroStation *station;

  strcpy(name,"");
  if (loc->sector != -1) {
    sector = &g_sectors[loc->sector];
    if (loc->system != -1) {
      system = &sector->systems[loc->system];
      if (loc->planet != -1) {
        universe_gen_planets(system,loc->sector);
        planet = &system->planets[loc->planet];
        if (loc->moon != -1) {
          moon = &planet->moons[loc->moon];
          strcpy(name,universe_moon_name(moon));
        }
        else if (loc->station != -1) {
          station = system->station;
          strcpy(name,station->name);
        }
        else if (loc->body != -1) {
          strcpy(name,"Asteroid belt");
        }
        else {
          strcpy(name,universe_planet_name(planet));
        }
        universe_free_planets(system);
      }
      else {
        strcpy(name,universe_system_name(system));
      }
    }
    else if (loc->station != -1) {
      sector_station = &sector->stations[loc->station];
      strcpy(name,sector_station->name);
    }
    else if (loc->body != -1) {
    }
  }
}

/** @brief Whether the space view shows the systems of an allegiance (g_astro_screen.show_systems bit).
 *  @param filter unused.  @param allegiance AstroSector::allegiance.
 *  @note DOS VA 0x4e4e8. */
bool astro_allegiance_shown(int filter, int allegiance)
{
  if (g_astro_screen.show_systems & (1 << allegiance))
    return true;
  return false;
}


/** @brief Builds the space view's click boxes: in every sector, one per scanned system whose allegiance is shown
 *  (2x2 when inhabited or universe_system_uninhabited says so, else 4x4 for its station), one per station; then one per ship
 *  in space (the list at 0x2115cc) at its galaxy cell.  Clears the selection if the filter now hides it.
 *  @note DOS VA 0x4e51f. */
void astro_build_space_boxes(void)
{
  AstroSystem *system;
  int allegiance;
  char unused_flag;
  AstroBody *body;
  int filter;
  int n;
  int j;
  int count;
  AstroBox *box;
  Object *object;
  AstroSector *sector;
  unused_flag = 0;
  AstroCoordPair unused;
  AstroStation *station;
  ListNode *node;
  int *entry;
  int colour;

  FREE_CLICK_BOXES();
  g_box_count = 0;
  sector = g_sectors;
  for (n = 0; n < SECTOR_COUNT; n++) {
    g_box_count += sector->system_count + sector->body_count + sector->station_count;
    sector++;
  }
  if (g_box_count != 0) {
    g_astro_screen.boxes = new (ASTRO_FILE, 0x175c) AstroBox[g_box_count];
    g_box_count = 0;
  }
  sector = g_sectors;
  box = g_astro_screen.boxes;
  for (n = 0; n < SECTOR_COUNT; n++) {
    count = sector->system_count;
    allegiance = sector->allegiance;
    colour = g_allegiance_colours[allegiance];
    system = sector->systems;
    for (j = 0; j < count; j++) {
      if (((short)(g_body_states[system->id] & BODY_KNOWN) == (short)BODY_KNOWN) ? 1 : 0) {
        filter = 0;
        if ((bool)(system->flags & SYSTEM_INHABITED) && ((bool)(g_body_states[system->id] & BODY_SCANNED) ? 1 : 0)) {
          filter |= BOX_INHABITED;
        }
        if ((bool)(g_body_states[system->id] & BODY_LISTED) ? 1 : 0) {
          filter |= BOX_LISTED;
        }
        if ((bool)(system->flags & SYSTEM_HAS_STARBASE)) {
          filter |= BOX_STARBASE;
        }
        if (astro_allegiance_shown(filter, allegiance)) {
          if (universe_system_uninhabited(system) || (bool)(system->flags & SYSTEM_INHABITED)) {
            box->loc.sector = sector->index;
            box->loc.system = j;
            box->w = 2;
            box->h = 2;
            box->colour = colour;
            box->filter = filter;
            box++;
            g_box_count++;
          }
          else if ((bool)(system->flags & SYSTEM_HAS_STATION)) {
            box->loc.sector = sector->index;
            box->loc.system = j;
            box->loc.planet = system->station_planet;
            box->loc.station = 0;
            box->w = STATION_BOX;
            box->h = STATION_BOX;
            box->colour = colour;
            box->filter = filter;
            box++;
            g_box_count++;
          }
        }
      }
      system++;
    }
    count = sector->station_count;
    station = sector->stations;
    box = &g_astro_screen.boxes[g_box_count];
    for (j = 0; j < count; j++) {
      filter = 0;
      if ((bool)(g_body_states[station->id] & BODY_LISTED) ? 1 : 0) {
        filter |= BOX_LISTED;
      }
      if (astro_allegiance_shown(filter, allegiance)) {
        box->loc.sector = sector->index;
        box->loc.station = j;
        box->w = STATION_BOX;
        box->h = STATION_BOX;
        box->colour = colour;
        box++;
        g_box_count++;
      }
      station++;
    }
    sector++;
  }
  if (g_galaxy_moves) {
    for (n = 0; ; ++n) {
      node = lists_nth(g_galaxy_moves, n);
      if (node == 0) {
        break;
      }
      entry = (int *)node->data;
      object = object_find(*entry);
      if (object == 0) {
        sttng_fatal_error(EXIT_INTERNAL_ERROR, "Internal Error\n", config_error_exit_code());
      }
      box->loc.sector = (object->universe.y / SECTOR_UNITS_PER_CELL) * 8 + object->universe.x / SECTOR_UNITS_PER_CELL + (object->universe.z / SECTOR_UNITS_PER_CELL) * 64;
      box->special = *entry;
      box->w = MOVED_BOX_WIDTH;
      box->h = MOVED_BOX_HEIGHT;
      box++;
      g_box_count++;
    }
  }
  sector = &g_sectors[g_selected.loc.sector];
  if (g_selected.loc.system != -1) {
    system = &sector->systems[g_selected.loc.system];
    filter = 0;
    if ((bool)(system->flags & SYSTEM_INHABITED) && ((bool)(g_body_states[system->id] & BODY_SCANNED) ? 1 : 0)) {
      filter |= BOX_INHABITED;
    }
    if ((bool)(g_body_states[system->id] & BODY_LISTED) ? 1 : 0) {
      filter |= BOX_LISTED;
    }
    if ((filter & g_astro_screen.show_filter) != g_astro_screen.show_filter) {
      g_selected.clear_places();
      ASTRO_REFRESH_SELECTION();
    }
  }
  else if (g_selected.loc.station != -1) {
    station = &sector->stations[g_selected.loc.station];
    filter = 0;
    if ((g_astro_screen.show_filter & filter) != BOX_LISTED) {
      g_selected.clear_places();
      ASTRO_REFRESH_SELECTION();
    }
  }
  else if (g_selected.loc.body != -1) {
    body = &sector->bodies[g_selected.loc.body];
    filter = 0;
    astro_selection_to_cursor();
    astro_selection_position();
    astro_update_distance();
    if (g_astro_screen.which_panel == ASTRO_PANEL_COURSE) {
    }
  }
}


/** @brief Builds the sector view's click boxes: one per scanned system (sized by its star class), one per scanned
 *  body and one per station.  If the selection is in another sector it moves to the first box; if nothing matches it is
 *  cleared (unless the ship is at a 0x48 place, or at a body/station of kind 0x40).
 *  @note The flags it works out for each system (inhabited, scanned, starbase) are never used.
 *  @note DOS VA 0x4ebee. */
void astro_build_sector_boxes(void)
{
  AstroSector *sector;
  AstroSystem *system;
  AstroStation *station;
  AstroBody *body;
  int i;
  int filter;
  int star;
  AstroBox *box;
  AstroCoordPair unused;

  sector = &g_sectors[g_astro_screen.selected_sector];
  FREE_CLICK_BOXES();
  g_box_count = sector->system_count + sector->body_count + sector->station_count;
  if (g_box_count != 0) {
    g_astro_screen.boxes = new (ASTRO_FILE, 0x183c) AstroBox[g_box_count];
    g_box_count = 0;
  }
  system = sector->systems;
  box = g_astro_screen.boxes;
  for (i = 0; i < sector->system_count; i++) {
    if (((short)(g_body_states[system->id] & BODY_KNOWN) == (short)BODY_KNOWN) ? 1 : 0) {
      filter = 0;
      if ((bool)(system->flags & SYSTEM_INHABITED) && ((bool)(g_body_states[system->id] & BODY_SCANNED) ? 1 : 0))
        filter |= BOX_INHABITED;
      if ((bool)(g_body_states[system->id] & BODY_LISTED) ? 1 : 0)
        filter |= BOX_LISTED;
      if ((bool)(system->flags & SYSTEM_HAS_STARBASE))
        filter |= BOX_STARBASE;
      box->loc.system = i;
      box->loc.sector = sector->index;
      star = (short)(system->star_class / STAR_SUBCLASSES + STAR_PICTURE_O);
      switch (star) {
      case STAR_PICTURE_O:
        box->w = 22;
        box->h = 22;
        break;
      case STAR_PICTURE_B:
        box->w = 18;
        box->h = 18;
        break;
      case STAR_PICTURE_A:
        box->w = 8;
        box->h = 8;
        break;
      case STAR_PICTURE_F:
        box->w = 16;
        box->h = 16;
        break;
      case STAR_PICTURE_G:
        box->w = 14;
        box->h = 14;
        break;
      case STAR_PICTURE_K:
        box->w = 24;
        box->h = 24;
        break;
      case STAR_PICTURE_M:
        box->w = 28;
        box->h = 28;
        break;
      }
      box++;
      g_box_count++;
    }
    system++;
  }
  body = sector->bodies;
  for (i = 0; i < sector->body_count; i++) {
    if (((short)(g_body_states[body->id] & BODY_KNOWN) == (short)BODY_KNOWN) ? 1 : 0) {
      box->loc.sector = sector->index;
      box->loc.body = i;
      box->w = 18;
      box->h = 18;
      box++;
      g_box_count++;
    }
    body++;
  }
  station = sector->stations;
  for (i = 0; i < sector->station_count; i++) {
    box->loc.sector = sector->index;
    box->loc.station = i;
    box->w = 18;
    box->h = 18;
    box++;
    g_box_count++;
    station++;
  }
  if (g_box_count != 0) {
    if (g_selected.loc.sector != sector->index) {
      g_selected = *g_astro_screen.boxes;
      ASTRO_REFRESH_SELECTION();
      i = 0;
    }
    else {
      i = (short)astro_box_of(&g_selected.loc, (short)g_astro_screen.which_screen);
    }
    if (i == -1) {
      if (g_course_place.kind != ASTRO_KIND_UNITY_DEVICE)
        g_selected.clear_places();
      ASTRO_REFRESH_SELECTION();
    }
  }
  else {
    if (g_course_place.kind != ASTRO_KIND_UNITY_DEVICE &&
        !(KIND_IS_BODY(g_course_place.kind)))
      g_selected.clear_places();
    ASTRO_REFRESH_SELECTION();
  }
}

/** The place and size of a box of the star map. */
#define SET_BOX_AREA(px, py, pw, ph) \
  box->x = px; \
  box->y = py; \
  box->w = pw; \
  box->h = ph

/** What a box of the system view stands for: planet i, or something at it. */
#define SET_BOX_PLANET() \
  box->loc.sector = sector->index; \
  box->loc.system = system->index; \
  box->loc.planet = i

/** @brief Builds the system view's click boxes (g_astro_screen.boxes, g_box_count of them): one per planet, one per
 *  moon (a column above it), one for the system's station beside its planet and one for an asteroid belt beyond a planet.  Planets that
 *  fail the display filter get none.  The selection is cleared when nothing on the screen matches it.
 *  The planets are generated for the duration (universe_gen_planets / universe_free_planets).
 *  @note The station's box keeps the moon column's position (and an uninitialised size) when the station's kind is
 *  neither 0x83 nor 0x84: as the original.
 *  @note DOS VA 0x4f116. */
void astro_build_system_boxes(void)
{
  AstroSector *sector;
  AstroSystem *system;
  AstroPlanet *planet;
  AstroBox *box;
  short orbit;
  short gap;
  short centre;
  short size;
  short position;
  short prev_orbit;
  short i;
  short moon;
  short moon_count;
  short x;
  short y;
  short w;
  short h;
  short filter;
  short half;

  FREE_CLICK_BOXES();
  if (g_selected.loc.system == -1)
    return;
  sector = &g_sectors[g_selected.loc.sector];
  system = &sector->systems[g_selected.loc.system];
  if (((bool)(g_body_states[system->id] & BODY_EXPLORED) ? 1 : 0) == 0) {
    g_box_count = 0;
    return;
  }
  universe_gen_planets(system, g_selected.loc.sector);
  g_box_count = system->planet_count;
  if (g_box_count != 0) {
    if ((bool)(system->flags & SYSTEM_HAS_STATION))
      g_box_count++;
    planet = system->planets;
    for (i = 0; i < system->planet_count; i++) {
      g_box_count += planet->moon_count;
      if ((bool)(planet->flags & PLANET_BEFORE_BELT))
        g_box_count++;
      planet++;
    }
    if (g_box_count != 0) {
      g_astro_screen.boxes = new (ASTRO_FILE, 0x191a) AstroBox[g_box_count];
      g_box_count = 0;
    }
    prev_orbit = -1;
    position = 0;
    half = 0;
    planet = system->planets;
    box = g_astro_screen.boxes;
    for (i = 0; i < system->planet_count; i++) {
      size = planet->planet_class;
      orbit = planet->orbit;
      gap = orbit - prev_orbit - 1;
      prev_orbit = orbit;
      position = position + half + gap * g_planet_sizes[size].spacing + g_planet_sizes[size].spacing / 2;
      half = g_planet_sizes[size].spacing / 2;
      centre = position * PLANET_ROW_STEP + PLANET_ROW_LEFT;
      filter = 0;
      if ((bool)(g_body_states[planet->id] & BODY_LISTED) ? 1 : 0)
        filter |= BOX_LISTED;
      if ((bool)(planet->flags & PLANET_INHABITED))
        filter |= BOX_INHABITED;
      if ((bool)(system->flags & SYSTEM_HAS_STARBASE))
        filter |= BOX_STARBASE;
      if ((filter & g_astro_screen.show_filter) == g_astro_screen.show_filter) {
        SET_BOX_AREA(centre, PLANET_ROW_Y, g_planet_sizes[size].radius * 2, g_planet_sizes[size].radius * 2);
        SET_BOX_PLANET();
        box++;
        g_box_count++;
        moon_count = planet->moon_count;
        x = centre - 3;
        y = PLANET_ROW_Y - g_planet_sizes[size].radius - 9;
        for (moon = 0; moon < moon_count; moon++) {
          SET_BOX_AREA(x, y, 6, 6);
          SET_BOX_PLANET();
          box->loc.moon = moon;
          box++;
          g_box_count++;
          x += -3;
          y += -9;
        }
        if ((bool)(system->flags & SYSTEM_HAS_STATION) && system->station_planet == (signed char)i) {
          switch (system->station->kind) {
          case ASTRO_KIND_STARBASE:
          case ASTRO_KIND_OUTPOST:
            x = centre + 0xd;
            y = PLANET_ROW_Y - g_planet_sizes[size].radius - 0x12;
            w = STATION_PICTURE_WIDTH;
            h = STATION_PICTURE_HEIGHT;
            break;
          }
          SET_BOX_AREA(x, y, w, h);
          SET_BOX_PLANET();
          box->loc.station = 0;
          box++;
          g_box_count++;
        }
        if ((bool)(planet->flags & PLANET_BEFORE_BELT)) {
          x = centre + g_planet_sizes[size].radius + 4;
          y = 0x4c;
          SET_BOX_AREA(x, y, 4, 100);
          SET_BOX_PLANET();
          box->loc.body = 0;
          box++;
          g_box_count++;
        }
      }
      planet++;
    }
    if (g_box_count != 0) {
      i = astro_box_of(&g_selected.loc, g_astro_screen.which_screen);
      if (i == -1)
        g_selected.clear_inside_sector();
    }
    else {
      g_selected.clear_inside_sector();
    }
  }
  universe_free_planets(system);
}

/** @brief The click box under the point (x, y): the first box whose w x h rectangle, centred on (box->x, box->y), contains it.
 *  @return its index in the box list, or -1.
 *  @note [asm] DOS 0x4f6f4. */
int astro_box_at(int x,int y)
{
  AstroBox *box;
  int top;
  int i;
  int left;
  int right;
  int bottom;
  char found;

  found = 0;
  i = 0;
  box = g_astro_screen.boxes;
  while (!found && i < g_box_count) {
    left = box->x - box->w / 2;
    right = left + box->w;
    top = box->y - box->h / 2;
    bottom = top + box->h;
    if (x >= left && x <= right && y >= top && y <= bottom) {
      found = 1;
    }
    else {
      i++, box++;
    }
  }
  if (found) {
    return i;
  }
  else {
    return -1;
  }
}

/** @brief Sets the ship's place (g_course_place) from the known place with space cell `cell`, if there is one.
 *  @note [asm] DOS 0x4f7ec. */
void astro_set_ship_place(long cell)
{
  unsigned int i;

  for (i = 0; i < KNOWN_PLACE_COUNT; i++) {
    if (cell == g_known_places[i].cell) {
      g_course_place.sector = g_known_places[i].sector;
      g_course_place.system = g_known_places[i].system;
      g_course_place.planet = g_known_places[i].planet;
      g_course_place.kind = g_known_places[i].kind;
      g_course_place.index = g_known_places[i].index;
      break;
    }
  }
}


/** @brief The sensor text of a ship in open space: its name, its position (cell and sector), and its destination (a star
 *  system, body or station at that exact point, else the position), formatted into the text window by univrtns_wrap_text.
 *  @note [asm] DOS 0x4f88f. */
char **astro_ship_text(Object *ship,short x,short y,short width)
{
  signed char found;
  GalaxyMove *entry;

  entry = 0;
  {
  AstroPoint pos;
  pos.x = ship->universe.x;
  pos.y = ship->universe.y;
  pos.z = ship->universe.z;
  long sector = universe_sector_of(pos);
  int i;
  ListNode *node;
  for (i = 0; (node = lists_nth(g_galaxy_moves,i)) != 0; ++i) {
    entry = (GalaxyMove *)node->data;
    if (object_find(entry->id) == ship)
      break;
  }
  if (entry == 0)
    sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
  memset(g_universe_text_buf,0,UNIVERSE_TEXT_BYTES);
  strcpy(g_universe_text_buf,"This is the ship ");
  strcat(g_universe_text_buf,ship->name);
  strcat(g_universe_text_buf,".  ");
  char text[128];
  sprintf(text,"Its current position is %d-%d-%d in Sector %s.  ",pos.x % CELL_LIGHT_YEARS,pos.y % CELL_LIGHT_YEARS,pos.z % CELL_LIGHT_YEARS,
                astro_sector_name(sector));
  strcat(g_universe_text_buf,text);
  pos.x = entry->to.x;
  pos.y = entry->to.y;
  pos.z = entry->to.z;
  sector = universe_sector_of(pos);
  AstroSector *s = &g_sectors[sector];
  found = 0;
  AstroSystem *system = 0;
  AstroBody *body = 0;
  AstroStation *station = 0;
  for (i = 0; i < s->system_count; i++) {
    if (s->systems[i].pos.x == pos.x && s->systems[i].pos.y == pos.y && s->systems[i].pos.z == pos.z) {
      system = &s->systems[i];
      found = 1;
      break;
    }
  }
  if (!found) {
    for (i = 0; i < s->body_count; i++) {
      if (s->bodies[i].pos.x == pos.x && s->bodies[i].pos.y == pos.y && s->bodies[i].pos.z == pos.z) {
        body = &s->bodies[i];
        found = 1;
        break;
      }
    }
  }
  if (!found) {
    for (i = 0; i < s->station_count; i++) {
      if (s->stations[i].pos.x == pos.x && s->stations[i].pos.y == pos.y && s->stations[i].pos.z == pos.z) {
        station = &s->stations[i];
        found = 1;
        break;
      }
    }
  }
  if (found) {
    if (system)
      sprintf(text,"Its current destination is the %s star system.",system->name);
    else if (body)
      sprintf(text,"Its current destination is %s.",body->name);
    else
      sprintf(text,"Its current destination is %s.",station->name);
  }
  else
    sprintf(text,"Its current destination is position is %d-%d-%d in Sector %s.  ",pos.x % CELL_LIGHT_YEARS,pos.y % CELL_LIGHT_YEARS,
                  pos.z % CELL_LIGHT_YEARS,astro_sector_name(sector));
  strcat(g_universe_text_buf,text);
  return univrtns_wrap_text(g_universe_text_buf,x,y);
  }
}

/** @brief Keeps a journey within the maximum warp: when the ship's speed exceeds the (re-read) maximum warp, the speed is
 *  lowered to it (less 25 hundredths above warp 1.25 unless 0x21066d), the voice fe090090.vac is played and the course is
 *  re-engaged; at warp with a maximum of exactly 1 (100) it plays cm_258.vac and stops the ship instead.  0x210238 guards
 *  against re-entry.
 *  @return 0 when the ship was stopped, else 1.
 *  @note [asm] DOS 0x4fd19. */
bool astro_limit_speed(void)
{
  char warp_ok;

  if (g_astro_speed_limited) {
    return 1;
  }
  g_astro_speed_limited = 1;
  astro_update_max_warp();
  if (g_astro_screen.max_warp >= g_ast->speed) {
    g_astro_speed_limited = 0;
    return 1;
  }
  astro_update_max_warp();
  if (!g_astro_journey_flag && g_astro_screen.max_warp > WARP(1) + SLOWDOWN) {
    g_astro_screen.max_warp -= SLOWDOWN;
  }
  g_astro_screen.warp = g_ast->speed;
  g_astro_screen.speed_mode = g_ast->impulse;
  if (g_astro_screen.max_warp == WARP(1)) {
    warp_ok = 0;
  }
  else {
    warp_ok = 1;
  }
  if (g_astro_screen.speed_mode == 0) {
    g_astro_screen.warp = g_astro_screen.max_warp;
    if (warp_ok) {
      voice_play(g_voice_max_warp_selected,1);
    }
    else {
      voice_play(g_voice_max_warp_unavailable,1);
      astro_set_moving(0);
      g_astro_speed_limited = 0;
      return 0;
    }
  }
  astro_engage(0);
  g_astro_speed_limited = 0;
  return 1;
}

/** @brief The journey tick: while the ship is moving (and astro_limit_speed allows it), journey_progress = elapsed time / journey_total.
 *  Under 1 the ship's galaxy position is interpolated from origin to destination; at 1 the ship arrives: the destination
 *  becomes the origin, moving stops, and trigger 8 (arrived at a kind-0x83 place, also sets 0x167f8c = 80) or trigger 10 (arrived
 *  at a planet, unless 0x21066d) is enabled.  The ship object (0x5f0100) gets the new position and dirty bit 2.
 *  @note [asm] DOS 0x4fe29. */
void astro_journey_tick(void)
{
  double t;

  if (g_ast->moving) {
    Object *ship;
    if (astro_limit_speed()) {
      t = (long)(g_game_clock - g_ast->journey_start);
      t = t * 0.005219887772412894;
      t = t * 0.6583333333333333;
      g_ast->journey_progress = t / g_ast->journey_total;
      if (g_ast->journey_progress >= 1.0) {
        g_ast->journey_progress = 1.0;
        g_ast->current_space = g_ast->destination_space;
        g_ast->current_system = g_ast->destination_system;
        g_ast->speed = 0;
        g_ast->origin.sector = g_ast->destination.sector;
        g_ast->origin.system = g_ast->destination.system;
        g_ast->origin.planet = g_ast->destination.planet;
        g_ast->origin.moon = g_ast->destination.moon;
        g_ast->origin.station = g_ast->destination.station;
        g_ast->origin.body = g_ast->destination.body;
        g_ast->origin_kind = g_ast->destination_kind;
        g_ast->moving = 0;
        universe_mark_system(g_ast->origin_system_id);
        if (g_ast->origin_kind == ASTRO_KIND_STARBASE) {
          Trigger *trigger;
          trigger = trigger_find_by_id(TRIGGER_STARBASE);
          if (trigger == NULL) {
            sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
          }
          trigger->enabled = 1;
          trigger->changed = 1;
          g_viewscr_trigger_arg = COMBAT_SCREEN_STARBASE;
        }
        else if (g_ast->origin.planet != -1 && !g_astro_journey_flag) {
          Trigger *trigger2;
          trigger2 = trigger_find_by_id(TRIGGER_STANDARD_ORBIT);
          if (trigger2 == NULL) {
            sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
          }
          trigger2->enabled = 1;
          trigger2->changed = 1;
        }
      }
      else {
        g_ast->current_space.x = (g_ast->destination_space.x - g_ast->origin_space.x) * g_ast->journey_progress + g_ast->origin_space.x;
        g_ast->current_space.y = (g_ast->destination_space.y - g_ast->origin_space.y) * g_ast->journey_progress + g_ast->origin_space.y;
        g_ast->current_space.z = (g_ast->destination_space.z - g_ast->origin_space.z) * g_ast->journey_progress + g_ast->origin_space.z;
      }
      ship = object_find(OBJECT_ENTERPRISE);
      if (ship != NULL) {
        ship->universe.x = g_ast->current_space.x;
        ship->universe.y = g_ast->current_space.y;
        ship->universe.z = g_ast->current_space.z;
        ship->dirty |= 2;
      }
    }
  }
}

/** @brief Marks the ship as under way or stopped and resets the journey state.
 *  @note Mac TrekGame.ppc: 0x10f454.
 *  @note DOS VA 0x5013f, 165 bytes. */
void astro_set_moving(signed char moving)

{
  g_ast_stat->moving = moving;
  if (moving) {
    g_ast_stat->journey_progress = 0.0f;
    g_ast_stat->origin.system = NOWHERE;
    g_ast_stat->origin.planet = NOWHERE;
    g_ast_stat->origin.moon = NOWHERE;
    g_ast_stat->origin.station = NOWHERE;
    g_ast_stat->origin.body = NOWHERE;
    g_ast_stat->origin_kind = NOWHERE;
    g_ast_stat->impulse = g_astro_screen.speed_mode;
  }
  else {
    g_ast_stat->journey_progress = 0.0f;
    g_ast_stat->speed = 0;
    g_ast_stat->destination_name[0] = 0;
  }
  return;
}

/** @brief Puts the astrogation state in its starting position: cell (90,90,90), sector 0x124, no system or planet, warp factor 1.
 *  @note DOS VA 0x501e4, 171 bytes. */
void astro_reset_status(void)

{
  g_ast_stat->current_space.x = START_CELL;
  g_ast_stat->current_space.y = START_CELL;
  g_ast_stat->current_space.z = START_CELL;
  g_ast_stat->origin.sector = START_SECTOR;
  g_ast_stat->origin.system = NOWHERE;
  g_ast_stat->origin.planet = NOWHERE;
  g_ast_stat->origin.moon = NOWHERE;
  g_ast_stat->origin.station = NOWHERE;
  g_ast_stat->origin.body = NOWHERE;
  g_ast_stat->origin_kind = NOWHERE;
  g_ast_stat->moving = 0;
  g_ast_stat->journey_total = 1.0f;
  universe_mark_sector(g_ast_stat->origin.sector);
  return;
}

/** @note DOS VA 0x5028f. */
void astro_origin_kind(int *kind,byte **record)
{
  if (g_ast->origin.system != -1) {
    if (g_ast->origin.planet != -1) {
      if (g_ast->origin.moon != -1)
        *kind = ASTRO_KIND_MOON;
      else
        *kind = ASTRO_KIND_PLANET;
    }
    else {
      *kind = ASTRO_KIND_SYSTEM;
    }
    *record = g_globe_gen_params.get_palette();
  }
  else {
    *kind = -1;
    *record = 0;
  }
}

/** @brief Sets the fixed star map position: sector, system, planet, moon, station and body.
 *  @note DOS VA 0x50318, 85 bytes. */
void astro_set_static_position(ushort sector,ushort system,ushort planet,ushort moon,
                 ushort station,ushort body)

{
  g_selected.clear();
  g_selected.loc.sector = sector;
  g_selected.loc.system = system;
  g_selected.loc.planet = planet;
  g_selected.loc.moon = moon;
  g_selected.loc.station = station;
  g_selected.loc.body = body;
  return;
}

/** @brief A crew remark when the ship enters a sector of another allegiance.  Turns off the remarks for the allegiance that it
 *  leaves (trigger 0xd0 + i for entry i of g_remark_allegiances), then turns on one at random for the one that it enters: Romulan
 *  space always when coming from elsewhere and one time in four inside it, with other remarks after the Romulan invasion;
 *  federation space and the neutral zone only after the Romulan invasion, the nebula only after the Chodak invasion.
 *  @note [asm] DOS 0x5036d; called by bridge_on_arrival. */
void astro_pick_remark(int allegiance,int previous)
{
  unsigned char romulan_invasion;
  unsigned char chodak_invasion;
  char chance;
  Object *obj;
  int i;
  int r;
  Trigger *trig;

  for (i = 0; i < CREW_REMARKS; i++) {
    if (g_remark_allegiances[i] == previous) {
      trig = trigger_find_by_id(i + TRIGGER_ENCOUNTERS);
      if (trig == NULL)
        sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
      trig->enabled = 0;
      trig->changed = 1;
    }
  }
  obj = (Object *)object_find(OBJECT_DID_ROMULAN_INVASION);
  if (obj == NULL)
    sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
  romulan_invasion = obj->state;
  obj = (Object *)object_find(OBJECT_DID_CHODAK_INVASION);
  if (obj == NULL)
    sttng_fatal_error(EXIT_INTERNAL_ERROR,"Internal Error\n",config_error_exit_code());
  chodak_invasion = obj->state;
  chance = 0;
  trig = NULL;
  switch (allegiance) {
  case ALLEGIANCE_NEUTRAL_ZONE:
    if (romulan_invasion) {
      r = rand();
      r %= NEUTRAL_ZONE_REMARKS;
      trig = trigger_find_by_id(g_remarks_neutral_zone[r]);
    }
    break;
  case ALLEGIANCE_ROMULAN:
    if (previous != ALLEGIANCE_ROMULAN)
      chance = 1;
    else {
      int roll = rand() & 3;
      if (roll == 3)
        chance = 1;
    }
    if (chance) {
      r = rand() % 4;
      if (!romulan_invasion)
        trig = trigger_find_by_id(g_remarks_romulan_space[r]);
      else
        trig = trigger_find_by_id(g_remarks_romulan_invasion[r]);
    }
    break;
  case ALLEGIANCE_ZTARNIS_NEBULA:
    if (chodak_invasion) {
      r = rand();
      r %= NEBULA_REMARKS;
      trig = trigger_find_by_id(g_remarks_nebula[r]);
    }
    break;
  case ALLEGIANCE_FEDERATION:
    if (romulan_invasion) {
      r = rand();
      r %= 2;
      trig = trigger_find_by_id(g_remarks_federation[r]);
    }
    break;
  }
  if (trig != NULL) {
    trig->enabled = 1;
    trig->timer.last = 0;
    trig->changed = 1;
  }
}

/** @brief Sets bit 0x10 in the body state of the i-th body of the table at DOS 0x15a178 (a long body id per entry).
 *  @note [asm] DOS 0x505e4. */
void astro_mark_body(int i)
{
  g_body_states[g_story_bodies[i]] |= BODY_STORY_TOLD;
}

/** @brief Whether the ship may stop at the space cell (x, y, z): 1 unless the cell is one of the known places (DOS 0x159f38)
 *  with a planet, in which case 1 only when the ship's origin planet is that planet.
 *  @note [asm] DOS 0x5060d. */
bool astro_at_location(int x,int y,int z)
{
  unsigned int i;
  long cell;

  cell = x * 1000000 + y * 1000 + z;
  for (i = 0; i < KNOWN_PLACE_COUNT; i++) {
    if (cell == g_known_places[i].cell) {
      if (g_known_places[i].planet != -1) {
        if (g_ast->origin.planet == g_known_places[i].planet) {
          return 1;
        }
        else {
          return 0;
        }
      }
    }
  }
  return 1;
}

/* ---- Inline/COMDAT tail helpers emitted at the end of astro.cpp (DOS 0x50900-0x50b0c) ---- */

int ScreenPoint_array_destroy(void *points, int count, void *type);
#pragma aux crt_wcpp_2_dtor_array "__wcpp_2_dtor_array_"
extern char ScreenPoint_typesig;
#pragma aux ScreenPoint_typesig "W?$Wts0fn$ScreenPoint$$$nx[]uc"

/** @brief Array-destructor thunk for ScreenPoint[8] (passes count=8 and ScreenPoint type record).
 *  @note [asm] DOS VA 0x50900, 45 bytes. */
int astro_destroy_eight_points(void *array_ptr)
{
  return ScreenPoint_array_destroy(array_ptr,8,&astro_sector_screen_points_cb);
}

/** @brief Array-destructor thunk for ScreenPoint[3] (passes count=3 and ScreenPoint type record).
 *  @note [asm] DOS VA 0x50930, 45 bytes. */
int astro_destroy_three_points(void *array_ptr)
{
  return ScreenPoint_array_destroy(array_ptr,3,&astro_sector_screen_points_cb);
}

/** @brief Copies the screen coordinates into a new point.
 *  @note [asm] DOS VA 0x50960, 54 bytes. */
ScreenPoint::ScreenPoint(const ScreenPoint &source)
{
  x = source.x;
  y = source.y;
}

/** @brief Destructor: only that of the place in it.
 *  @note [asm] DOS VA 0x50998, 45 bytes. */
AstroPlace::~AstroPlace()
{
}

/** @brief Constructor: the default place.
 *  @note [asm] DOS VA 0x509c8, 49 bytes. */
AstroPlace::AstroPlace()
{
}

/** @brief Sets the course the ship flies.
 *  @note [asm] DOS VA 0x509fc, 26 bytes. */
void WarpFuelState::set_course(AstroCourse *course)
{
  this->course = course;
}

/** @brief Returns the course the ship flies.
 *  @note [asm] DOS VA 0x50a18, 31 bytes. */
AstroCourse *WarpFuelState::get_course()
{
  return this->course;
}

/** How large the space view is drawn: the distance of the projection plane. */
#define SPACE_VIEW_SCALE 0x780

/** @brief Returns the default space-view projection scale.
 *  @note [asm] DOS VA 0x50a38, 29 bytes. */
int astro_default_view_scale(void)
{
  return SPACE_VIEW_SCALE;
}

/** @brief The palette of the globe picture.
 *  @note [asm] DOS VA 0x50a58, 33 bytes. */
unsigned char *PlanetGlobe::get_palette()
{
  return (unsigned char *)this->palette;
}

/** @brief Sets the short field at offset +0x08 (e.g. planet index).
 *  @note [asm] DOS VA 0x50a7c, 27 bytes. */
void PlanetGlobe::set_picture(int value)
{
  this->picture = value;
}

/** @brief Sets the short field at offset +0x06 (e.g. system index).
 *  @note [asm] DOS VA 0x50a98, 27 bytes. */
void PlanetGlobe::set_system(int value)
{
  this->system = value;
}

/** @brief Sets the signed short field at offset +0x04 from a signed char argument (e.g. sector index).
 *  @note [asm] DOS VA 0x50ab4, 29 bytes. */
void PlanetGlobe::set_kind(int value)
{
  this->kind = (signed char)value;
}

/** @brief Default stub returning 0.
 *  @note [asm] DOS VA 0x50ad4, 26 bytes. */
bool astro_course_default_flag(void)
{
  return 0;
}

/* The compiler puts the inline destructors ~AstroBox (0x50af0) and ~AstroCoordPair (0x50b0c), defined in astro.h, here. */

/* ---- the globals that this module owns ---- */
int g_tab_on_images[3] = {1, 3, 5};
int g_tab_off_images[3] = {0, 2, 4};
char *g_text_stars = "STARS";
char *g_text_grid = "GRID";
char *g_text_federation = "FEDERATION";
char *g_text_romulan = "ROMULAN";
char *g_text_neutral = "NEUTRAL";
char *g_text_nebula = "NEBULA";
char *g_text_nonaligned = "NONALIGNED";
char *g_text_inhabited = "INHABITED";
char *g_text_starbases = "STARBASES";
char *g_text_accessing_astrogation_charts = "ACCESSING ASTROGATION CHARTS";
char *g_text_no_planets = "NO PLANETS";
char *g_text_updating_records_per_sensor_log = "UPDATING RECORDS PER SENSOR LOG";
char *g_text_unscanned_star_system = "UNSCANNED STAR SYSTEM";
char *g_text_sector_aligned_with_federation = "This sector is aligned with the Federation.";
char *g_text_sector_aligned_with_romulans = "This sector is aligned with the Romulans.";
char *g_text_this_sector_is_nonaligned = "This sector is nonaligned.";
char *g_text_sector_in_z_tarnis_nebula = "This sector is in the Z'Tarnis Nebula.";
char *g_text_this_sector_is_in_the_neutral_zo = "This sector is in the neutral zone.";
char *g_voice_systems_shown = "fe090055.vac";
char *g_voice_systems_hidden = "fe090057.vac";
char *g_voice_grid_shown = "fe090058.vac";
char *g_voice_grid_hidden = "fe090059.vac";
char *g_voice_allegiance_filter_lines[10] = {"fe09005a.vac", "fe09005b.vac", "fe09005c.vac", "fe09005d.vac", "fe09005e.vac", "fe09005f.vac",
    "fe090060.vac", "fe090061.vac", "fe090062.vac", "fe090063.vac"};
char *g_voice_inhabited_shown = "fe090064.vac";
char *g_voice_inhabited_hidden = "fe090065.vac";
char *g_voice_starbases_shown = "fe090068.vac";
char *g_voice_starbases_hidden = "fe090069.vac";
char *g_voice_quasaroid_selected = "fe09006e.vac";
char *g_voice_subspace_vortex_selected = "fe09006f.vac";
char *g_voice_ion_storm_selected = "fe090070.vac";
char *g_voice_black_hole_selected = "fe090071.vac";
char *g_voice_max_warp_selected = "fe090090.vac";
char *g_voice_engaging = "fe000287.vac";
char *g_voice_too_far_for_impulse = "fe090092.vac";
char *g_voice_too_far_warp_unavailable = "fe0900c2.vac";
char *g_voice_max_warp_unavailable = "cm_258.vac";
char *g_warp_movies[5] = {"warpout1.fvf", "warpout2.fvf", "warpout3.fvf", "warpout4.fvf", "warpout5.fvf"};
signed char g_departure_movie = 1;
ClipRect g_astro_map_clip = {0, 0, 639, 479};
short g_allegiance_colours[5] = {174, 198, 200, 166, 204};
StarPicture g_star_pictures[7] = {{30, 51}, {30, 51}, {30, 51}, {30, 51}, {30, 51}, {30, 51}, {30, 51}};
PlanetSize g_planet_sizes[16] = {{14, 4}, {14, 4}, {11, 4}, {11, 4}, {11, 4}, {11, 4}, {11, 4}, {6, 2}, {4, 2}, {6, 2}, {6, 2}, {6, 2},
    {11, 4}, {11, 4}, {21, 6}, {21, 6}};
/** The cell of a known place as one number. */
#define KNOWN_CELL(x, y, z) ((x) * 1000000L + (y) * 1000L + (z))
/** The fixed places of the story.  The names are those of astro.db; planets count from 0 [data]. */
AstroKnownPlace g_known_places[KNOWN_PLACE_COUNT] = {
    /* cell, sector, system, planet, kind, index of the body */
    {KNOWN_CELL(92, 76, 56),   156,  3,  3, ASTRO_KIND_PLANET, -1},      /* Steger Delta IV */
    {KNOWN_CELL(106, 84, 99),  293,  3,  2, ASTRO_KIND_PLANET, -1},      /* Tothe Delta III */
    {KNOWN_CELL(55, 50, 101),  338,  4,  1, ASTRO_KIND_PLANET, -1},      /* Euterpe Epsilon II: Morassia */
    {KNOWN_CELL(88, 45, 105),  340,  4,  5, ASTRO_KIND_PLANET, -1},      /* Shonoisho Epsilon VI: Frigis */
    {KNOWN_CELL(31, 67, 130),  409,  3,  2, ASTRO_KIND_PLANET, -1},      /* Cashat Delta III */
    {KNOWN_CELL(51, 69, 131),  410,  4, -1, ASTRO_KIND_SYSTEM, -1},      /* Teagra Epsilon */
    {KNOWN_CELL(43, 128, 52),  178,  5,  2, ASTRO_KIND_PLANET, -1},      /* Brinus Zeta III: Allanor */
    {KNOWN_CELL(69, 34, 76),   203, -1, -1, ASTRO_KIND_UNITY_DEVICE, 1}, /* the Unity Device */
    {KNOWN_CELL(139, 74, 145), 478, -1, -1, ASTRO_KIND_UNITY_DEVICE, 2}, /* Black Hole Jericho 1 */
    {KNOWN_CELL(153, 99, 136), 423, -1, -1, ASTRO_KIND_UNITY_DEVICE},    /* the Singelea sector's body */
    {KNOWN_CELL(152, 98, 134), 423,  0, -1, ASTRO_KIND_SYSTEM, -1},      /* Singelea Alpha */
    {KNOWN_CELL(100, 85, 61),  229,  6,  1, ASTRO_KIND_OUTPOST},         /* Outpost 543 at Goldur Eta */
    {KNOWN_CELL(111, 90, 65),  229, -1, -1, ASTRO_KIND_COMM_RELAY},      /* Comm Relay 543 */
    {KNOWN_CELL(115, 83, 76),  229,  3, -1, ASTRO_KIND_SYSTEM, -1},      /* Goldur Delta */
    {KNOWN_CELL(70, 91, 75),   227,  2, -1, ASTRO_KIND_SYSTEM, -1},      /* Ruinore Gamma */
    {KNOWN_CELL(103, 98, 73),  229,  4, -1, ASTRO_KIND_SYSTEM},          /* Goldur Epsilon */
    {KNOWN_CELL(97, 73, 51),   156, -1, -1, ASTRO_KIND_HIDDEN_BODY, 3},  /* the Alien Device */
    {KNOWN_CELL(77, 94, 66),   227, -1, -1, ASTRO_KIND_HIDDEN_BODY, 2},  /* the Ruinore sector's body */
    {KNOWN_CELL(90, 90, 90),   292, -1, -1, -1, -1},                     /* the start: open space */
    {KNOWN_CELL(131, 74, 86),  286,  3,  3, ASTRO_KIND_OUTPOST, -1},     /* Outpost Delta-0-8 at Kamyar Delta */
    {KNOWN_CELL(89, 90, 94),   292,  5, -1, ASTRO_KIND_SYSTEM, -1},      /* M'kyru Zeta */
    {0,                         89,  0,  0, ASTRO_KIND_STARBASE},        /* Starbase 131 at Hastings Alpha, after a flight from a battle (camera.cpp) */
    {1,                        352,  0,  0, ASTRO_KIND_STARBASE}         /* Starbase 45 at Godel Alpha, the same */
};
#undef KNOWN_CELL
AstroRect g_panel_rects[5] = {{9, 374, 99, 28}, {9, 445, 99, 28}, {9, 374, 28, 99}, {80, 374, 28, 99}, {37, 402, 43, 43}};
long g_speed_delay = 100;
AstroPoint g_astro_cursor_cube_points = {80, 80, 80};
AstroPoint g_astro_distance_line_points = {80, 80, 80};
AstroPoint g_astro_course_line_points = {80, 80, 80};
AstroPoint g_astro_space_map_points = {80, 80, 80};
short g_remark_allegiances[CREW_REMARKS] = {2, 1, 2, 2, 1, 0, 0, 3, 2, 2, 2, 3, 3, 3, 3, 3};
short g_remarks_neutral_zone[5] = {210, 211, 216, 217, 218};
short g_remarks_romulan_space[4] = {207, 209, 209, 209};
short g_remarks_romulan_invasion[4] = {207, 212, 212, 212};
short g_remarks_nebula[6] = {215, 219, 220, 221, 222, 223};
short g_remarks_federation[3] = {213, 214};
long g_story_bodies[5] = {1326, 2577, 3914, 3858, 3906};
int g_astro_idle_counter;
int g_astro_idle_enabled;
int g_astro_rotate_clock;
byte g_astro_speed_limited;
AstroScreen g_astro_screen;
char *g_sector_names;
char *g_bridge_pending_log_text;
CoursePlace g_course_place;
int g_course_pending;
int g_course_warp;
byte g_astro_automatic;
void **g_astro_images;
char g_new_warp_movie_wanted;
byte g_astro_journey_flag;
MrgFile *g_astro_mrg;
Sprite *g_engine_sprite;
NewwinsWindow *g_astro_course_panel;
NewwinsWindow *g_astro_display_panel;
AudioSample *g_astro_cursor_sound;
AudioSample *g_astro_button_sound;
AudioSample *g_astro_saved_select_sound;
AudioSample *g_astro_refusal_sound;
AstroSector *g_sectors;
char *g_universe_text_buf;
NewwinsWindow *g_screen_tabs[3];
NewwinsWindow *g_astro_map_window;
NewwinsButton *g_astro_warp_impulse_button;
NewwinsButton *g_astro_speed_button;
NewwinsButton *g_astro_course_window;
NewwinsButton *g_astro_engage_button;
NewwinsButton *g_astro_space_view_button;
NewwinsButton *g_astro_computer_button;
NewwinsButton *g_astro_engineering_button;
char g_course_name[64];
char g_place_name[64];
int g_astro_drawn_planet_kind;
int g_astro_drawn_planet_image;
AudioSample *g_current_voice;
int g_box_count;
ushort *g_body_states;
short *g_sector_body_base;
int g_ast_stat_script;
AstroStat *g_ast_stat;
long g_speed_click;
AstroPoint g_ship_pos;
