/** Address of the sector-screen-point callback/vtable record (data label, not a function). Was Ghidra ScreenPoint_typesig (DOS 0x42d20). [inf] */
#define astro_sector_screen_points_cb ScreenPoint_typesig


/** Scratch planet/moon globe generator record (first byte set to 1 before fractal_generate_planet; address passed to the fractal_* and astro_50a* setters). [inf] Was Ghidra DAT_0021035c (DOS 0x21035c). */
#define g_globe_gen_params (DAT_0021035c)

/** Second byte of the globe generator record, set to 1 before fractal_generate_planet. [inf] Was Ghidra DAT_0021035d (DOS 0x21035d). */
#define g_globe_gen_ready (DAT_0021035d)

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_width (DAT_00105340)

/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_height (DAT_00105344)

/** Sound volume setting (read by sound_get_volume / shiploop_get_dat_102ac4). Lives in the INI/options data area. [asm] Was Ghidra DAT_00102ac4 (DOS 0x102ac4). */
#define g_sound_volume (DAT_00102ac4)

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Per-body ushort flag table (index = body id at +2); bit 0 = route encounter already visited. [inf] Was Ghidra DAT_00210758 (DOS 0x210758). */
#define g_body_visited_flags (DAT_00210758)

/** Array constructor helper for ScreenPoint objects (count, element size, type signature). [inf] Was Ghidra crt_wcpp_2_dtor_array (DOS 0xb76c0). */
#define ScreenPoint_array_construct crt_wcpp_2_dtor_array

/** Dword whose top byte bounds the random movie pick (+0x15) in flight_combined_reactor_output. [inf] Was Ghidra DAT_00159eb9 (DOS 0x159eb9). */
#define g_movie_pick_range (DAT_00159eb9)

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] Was Ghidra DAT_00167f8c (DOS 0x167f8c). */
#define g_viewscr_trigger_arg (DAT_00167f8c)

/** Record passed to viewscr_range_init. [inf] Was Ghidra DAT_00210980 (DOS 0x210980). */
#define g_viewscr_record (DAT_00210980)

/** Global astromap_pos built by the static initialiser phasanim_static_init. [inf] Was Ghidra DAT_002102f0 (DOS 0x2102f0). */
#define g_static_astromap_pos_a (DAT_002102f0)

/** Second global astromap_pos built by phasanim_static_init. [inf] Was Ghidra DAT_00210310 (DOS 0x210310). */
#define g_static_astromap_pos_b (DAT_00210310)

/** 3000-byte text buffer for the system/body description text. [asm] Was Ghidra DAT_00210698 (DOS 0x210698). */
#define g_universe_text_buf (DAT_00210698)

/** First body-state index of each sector (513 entries). [asm] Was Ghidra DAT_0021075c (DOS 0x21075c). */
#define g_sector_body_base (DAT_0021075c)

/** Value copied into the space environment record at +4 of its sub-record (index 0x29). [inf] Was Ghidra DAT_00210924 (DOS 0x210924). */
#define g_space_env_a (DAT_00210924)

/** Value copied into the sub-record at +8. [inf] Was Ghidra DAT_00210930 (DOS 0x210930). */
#define g_space_env_b (DAT_00210930)

/** Value copied into the sub-record at +0xc. [inf] Was Ghidra DAT_0021092c (DOS 0x21092c). */
#define g_space_env_c (DAT_0021092c)

/** Non-zero once the computer rectangle has been set. [inf] Was Ghidra DAT_00210350 (DOS 0x210350). */
#define g_computer_rect_valid (DAT_00210350)

/** Hail target id; 0xffffffff = none. [inf] Was Ghidra DAT_0021157c (DOS 0x21157c). */
#define g_hail_target_id (DAT_0021157c)

/** Default value 0x2da stored by camera_try_warp_out. [inf] Was Ghidra DAT_00210354 (DOS 0x210354). */
#define g_camera_default_angle (DAT_00210354)

/** Sample "beep1.mac". [dec] Was Ghidra DAT_0021093c (DOS 0x21093c). */
#define g_bridge_beep1 (DAT_0021093c)

/** Bridge flag tested in bridge_on_arrival. [inf] Was Ghidra DAT_00210334 (DOS 0x210334). */
#define g_bridge_flag_334 (DAT_00210334)

/** Astrogation resource block freed on exit. [inf] Was Ghidra DAT_00210764 (DOS 0x210764). */
#define g_astro_resource (DAT_00210764)

/** Script handle used to load "ast_stat.dat". [inf] Was Ghidra DAT_00210760 (DOS 0x210760). */
#define g_ast_stat_script (DAT_00210760)

/** Pointer to the ast_stat.dat register block (+0x25c). [inf] Was Ghidra DAT_002102dc (DOS 0x2102dc). */
#define g_ast_stat_regs (DAT_002102dc)

/** Sector X saved to ast_stat.dat (+0x248). [inf] Was Ghidra DAT_002102f4 (DOS 0x2102f4). */
#define g_ast_stat_sector_x (DAT_002102f4)

/** Sector Y saved to ast_stat.dat (+0x24c). [inf] Was Ghidra DAT_002102f8 (DOS 0x2102f8). */
#define g_ast_stat_sector_y (DAT_002102f8)

/** Hover/selection A, 0xffffffff = none. [inf] Was Ghidra DAT_00210748 (DOS 0x210748). */
#define g_astro_hover_a (DAT_00210748)

/** Hover/selection B, 0xffffffff = none. [inf] Was Ghidra DAT_0021074c (DOS 0x21074c). */
#define g_astro_hover_b (DAT_0021074c)

/** Astro screen button A (flag +0x14 |= 4). [inf] Was Ghidra DAT_002106a8 (DOS 0x2106a8). */
#define g_astro_button_a (DAT_002106a8)

/** Argument saved by astro_idle_tick. [inf] Was Ghidra DAT_00210358 (DOS 0x210358). */
#define g_astro_idle_arg (DAT_00210358)

/** Astro screen button B (+0x15 |= 0x10). [inf] Was Ghidra DAT_002106bc (DOS 0x2106bc). */
#define g_astro_button_b (DAT_002106bc)

/** Astro screen button C. [inf] Was Ghidra DAT_002106c0 (DOS 0x2106c0). */
#define g_astro_button_c (DAT_002106c0)

/** Astro screen button D. [inf] Was Ghidra DAT_002106c4 (DOS 0x2106c4). */
#define g_astro_button_d (DAT_002106c4)

/** Non-zero while the ship is moving; cleared when it stops. [inf] Was Ghidra DAT_0021025a (DOS 0x21025a). */
#define g_astro_moving (DAT_0021025a)

/** Idle tick enabled flag. [inf] Was Ghidra DAT_00210230 (DOS 0x210230). */
#define g_astro_idle_enabled (DAT_00210230)

/** Idle tick counter. [inf] Was Ghidra DAT_0021022c (DOS 0x21022c). */
#define g_astro_idle_counter (DAT_0021022c)

/** Course window passed to astro_engage_pressed. [inf] Was Ghidra DAT_002106b4 (DOS 0x2106b4). */
#define g_astro_course_window (DAT_002106b4)

/** Game clock of the last rotate click (fast if < 0x3c ticks). [inf] Was Ghidra DAT_00210234 (DOS 0x210234). */
#define g_astro_rotate_clock (DAT_00210234)

/** Astro UI sound sample A. [inf] Was Ghidra DAT_00210688 (DOS 0x210688). */
#define g_astro_sound_a (DAT_00210688)

/** Sector index of the cursor cell. [inf] Was Ghidra DAT_002102d8 (DOS 0x2102d8). */
#define g_astro_sector_index (DAT_002102d8)

/** Astro UI sound sample B (cursor movement). [inf] Was Ghidra DAT_00210684 (DOS 0x210684). */
#define g_astro_sound_b (DAT_00210684)

/** Astro panel A resource. [inf] Was Ghidra DAT_00210678 (DOS 0x210678). */
#define g_astro_panel_a (DAT_00210678)

/** Cleared when the course panel opens or closes. [inf] Was Ghidra DAT_002106ac (DOS 0x2106ac). */
#define g_astro_flag_ac (DAT_002106ac)

/** Astro panel B resource. [inf] Was Ghidra DAT_0021067c (DOS 0x21067c). */
#define g_astro_panel_b (DAT_0021067c)

/** Speed button record (flag +0x15 & 0x10). [inf] Was Ghidra DAT_002106b0 (DOS 0x2106b0). */
#define g_astro_speed_button (DAT_002106b0)

/** Astro UI sound sample C (engage). [inf] Was Ghidra DAT_00210690 (DOS 0x210690). */
#define g_astro_sound_c (DAT_00210690)

/** Destination flags (top bit masked). [inf] Was Ghidra DAT_00210284 (DOS 0x210284). */
#define g_astro_dest_flags (DAT_00210284)

/** Non-zero when a destination is set. [inf] Was Ghidra DAT_00210280 (DOS 0x210280). */
#define g_astro_dest_valid (DAT_00210280)

/** Double minimum distance for a course. [inf] Was Ghidra DAT_000f4c3b (DOS 0xf4c3b). */
#define g_astro_min_distance (DAT_000f4c3b)

/** Astro flag tested with body picture type 5. [inf] Was Ghidra DAT_0021066c (DOS 0x21066c). */
#define g_astro_flag_6c (DAT_0021066c)

/** Ambient track name loaded by the astro screen. [inf] Was Ghidra DAT_000f4c43 (DOS 0xf4c43). */
#define g_astro_ambient_track (DAT_000f4c43)

/** Engage button object (NewwinsButton). [inf] Was Ghidra DAT_002106b8 (DOS 0x2106b8). */
#define g_astro_engage_button (DAT_002106b8)

/** Set to 1 while a journey is in progress. [inf] Was Ghidra DAT_0021066d (DOS 0x21066d). */
#define g_astro_journey_flag (DAT_0021066d)

/** Copy of g_space_env_b. [inf] Was Ghidra DAT_0021068c (DOS 0x21068c). */
#define g_astro_saved_env_b (DAT_0021068c)

/** Selected position Z. [inf] Was Ghidra DAT_002102b0 (DOS 0x2102b0). */
#define g_astro_sel_z (DAT_002102b0)

/** Selected position Y. [inf] Was Ghidra DAT_002102b4 (DOS 0x2102b4). */
#define g_astro_sel_y (DAT_002102b4)

/** Selected position X. [inf] Was Ghidra DAT_002102b8 (DOS 0x2102b8). */
#define g_astro_sel_x (DAT_002102b8)

/** Double returned by astro_get_zero_constant. [inf] Was Ghidra DAT_00210288 (DOS 0x210288). */
#define g_astro_time_scale (DAT_00210288)

/** AstroPoint template for the cursor cube. [inf] Was Ghidra DAT_0015a0fc (DOS 0x15a0fc). */
#define g_astro_cursor_cube_points (DAT_0015a0fc)

/** AstroPoint template for the distance line. [inf] Was Ghidra DAT_0015a108 (DOS 0x15a108). */
#define g_astro_distance_line_points (DAT_0015a108)

/** Grid colour record passed to astgrid_drawgrids_screen_points. [inf] Was Ghidra DAT_00159ec0 (DOS 0x159ec0). */
#define g_astro_grid_colors (DAT_00159ec0)

/** AstroPoint template for the course line. [inf] Was Ghidra DAT_0015a114 (DOS 0x15a114). */
#define g_astro_course_line_points (DAT_0015a114)

/** AstroPoint template for the space map. [inf] Was Ghidra DAT_0015a120 (DOS 0x15a120). */
#define g_astro_space_map_points (DAT_0015a120)

/** Sector coordinate A in the status text. [inf] Was Ghidra DAT_00210298 (DOS 0x210298). */
#define g_astro_coord_a (DAT_00210298)

/** Sector coordinate B. [inf] Was Ghidra DAT_0021029c (DOS 0x21029c). */
#define g_astro_coord_b (DAT_0021029c)

/** Sector coordinate C. [inf] Was Ghidra DAT_002102a0 (DOS 0x2102a0). */
#define g_astro_coord_c (DAT_002102a0)

/** Energy value shown as "@E: %03d" (top word). [inf] Was Ghidra DAT_002102bc (DOS 0x2102bc). */
#define g_astro_energy (DAT_002102bc)

/** Non-zero when speed is limited. [inf] Was Ghidra DAT_00210238 (DOS 0x210238). */
#define g_astro_speed_limited (DAT_00210238)

/** Table of body indices flagged by astro_mark_body. [inf] Was Ghidra DAT_0015a178 (DOS 0x15a178). */
#define g_astro_marked_bodies (DAT_0015a178)

/** Sector id word used for the sector name. [inf] Was Ghidra DAT_002102f0 (DOS 0x2102f0). */
#define g_astro_sector_id (DAT_002102f0)
/** @file astro.cpp
 *  @brief The astro module (DOS 0x42f76-0x506a0), in the original's link order.
 *  Assembled from the drafts by tools/src/assemble_module.py; being retyped and matched by hand (tools/src/verify_trek.py). */

#define NOPROTO_astro_load_state
#define NOPROTO_sound_open_stream
#define NOPROTO_astro_destroy_points8
#define NOPROTO_astro_destroy_points3
#define NOPROTO_astro_coord_pair_destroy_in_place
#define NOPROTO_astro_coord_pair_init_defaults
#define NOPROTO_astro_default_view_scale
#define NOPROTO_astro_course_default_flag
#define NOPROTO_astro_box_destructor
#define NOPROTO_astro_coord_pair_destructor
#define NOPROTO_astro_free_resource
#define NOPROTO_saveio_aststat
#define NOPROTO_voice_play
#define NOPROTO_astro_update_max_warp
#define NOPROTO_astro_open
#define NOPROTO_astro_set_impulse_only
#define NOPROTO_astro_idle_tick
#define NOPROTO_astro_tab_clicked
#define NOPROTO_astro_draw_screen_tabs
#define NOPROTO_astro_draw_tab_image
#define NOPROTO_astro_rotate_clicked
#define NOPROTO_astro_cursor_moved
#define NOPROTO_astro_cursor_moved
#define NOPROTO_astro_cursor_next_x
#define NOPROTO_astro_cursor_prev_x
#define NOPROTO_astro_cursor_next_y
#define NOPROTO_astro_cursor_prev_y
#define NOPROTO_astro_cursor_next_z
#define NOPROTO_astro_cursor_prev_z
#define NOPROTO_astro_redraw_space_cells
#define NOPROTO_astro_map_clicked
#define NOPROTO_astro_map_clicked
#define NOPROTO_astro_result_space
#define NOPROTO_astro_result_sector
#define NOPROTO_astro_result_system
#define NOPROTO_astro_close_course_panel
#define NOPROTO_astro_close_course_panel
#define NOPROTO_astro_sensor_entry
#define NOPROTO_astro_sensor_entry
#define NOPROTO_astro_plot_course
#define NOPROTO_astro_plot_course
#define NOPROTO_astro_toggle_warp_impulse
#define NOPROTO_astro_display_clicked
#define NOPROTO_astro_draw_speed
#define NOPROTO_astro_draw_speed
#define NOPROTO_astro_speed_window_draw
#define NOPROTO_astro_speed_up
#define NOPROTO_astro_speed_up
#define NOPROTO_astro_speed_down
#define NOPROTO_astro_speed_down
#define NOPROTO_astro_can_engage
#define NOPROTO_astro_can_engage
#define NOPROTO_astro_engage
#define NOPROTO_astro_engage_pressed
#define NOPROTO_astro_stop_pressed
#define NOPROTO_astro_open_course_panel
#define NOPROTO_astro_open_course_panel
#define NOPROTO_astro_open_display_panel
#define NOPROTO_astro_open_display_panel
#define NOPROTO_astro_create_windows
#define NOPROTO_astro_create_windows
#define NOPROTO_astro_open_resources
#define NOPROTO_astro_close_resources
#define NOPROTO_astro_close_resources
#define NOPROTO_astro_updating_records_per
#define NOPROTO_astro_run
#define NOPROTO_astro_sector_name
#define NOPROTO_astro_sector_name
#define NOPROTO_astro_selection_to_cursor
#define NOPROTO_astro_selection_to_cursor
#define NOPROTO_astro_selection_position
#define NOPROTO_astro_this_sector_aligned
#define NOPROTO_astro_draw_info_panel
#define NOPROTO_astro_find_at_point
#define NOPROTO_astro_find_at_point
#define NOPROTO_astro_selection_kind
#define NOPROTO_astro_selection_kind
#define NOPROTO_astro_update_distance
#define NOPROTO_astro_update_distance
#define NOPROTO_astro_get_zero_constant
#define NOPROTO_astro_update_travel_time
#define NOPROTO_astro_update_travel_time
#define NOPROTO_astro_cell_offset
#define NOPROTO_astro_point_key
#define NOPROTO_astro_point_key
#define NOPROTO_astro_draw_planet_image
#define NOPROTO_astro_draw_cursor_cube
#define NOPROTO_astro_draw_cursor_cube
#define NOPROTO_astro_draw_distance_line
#define NOPROTO_astro_draw_distance_line
#define NOPROTO_astro_compare_sector_depth
#define NOPROTO_astro_draw_sector_cursor
#define NOPROTO_astro_draw_sector_view
#define NOPROTO_astro_unscanned_star_system
#define NOPROTO_astro_draw_system_view
#define NOPROTO_astro_draw_station_panel
#define NOPROTO_astro_draw_station_panel
#define NOPROTO_astro_draw_course_line
#define NOPROTO_astro_draw_course_line
#define NOPROTO_astro_draw_space_map
#define NOPROTO_astro_draw_space_map
#define NOPROTO_astro_redraw_sector_grid
#define NOPROTO_astro_box_of
#define NOPROTO_astro_box_of
#define NOPROTO_astro_place_kind
#define NOPROTO_astro_place_kind
#define NOPROTO_astro_place_size
#define NOPROTO_astro_place_size
#define NOPROTO_astro_place_picture
#define NOPROTO_astro_place_picture
#define NOPROTO_astro_draw_cursor_cell
#define NOPROTO_astro_draw_cursor_cell
#define NOPROTO_astro_draw_ship_cell
#define NOPROTO_astro_draw_ship_cell
#define NOPROTO_astro_asteroid_belt
#define NOPROTO_astro_location_name
#define NOPROTO_astro_allegiance_shown
#define NOPROTO_astro_build_space_boxes
#define NOPROTO_astro_build_sector_boxes
#define NOPROTO_astro_build_system_boxes
#define NOPROTO_astro_box_at
#define NOPROTO_astro_box_at
#define NOPROTO_astro_set_ship_place
#define NOPROTO_astro_set_ship_place
#define NOPROTO_astro_ship_text
#define NOPROTO_astro_limit_speed
#define NOPROTO_astro_limit_speed
#define NOPROTO_astro_journey_tick
#define NOPROTO_astro_journey_tick
#define NOPROTO_astro_set_moving
#define NOPROTO_astro_reset_status
#define NOPROTO_astro_origin_kind
#define NOPROTO_astro_set_static_position
#define NOPROTO_astro_pick_remark
#define NOPROTO_astro_pick_remark
#define NOPROTO_astro_mark_body
#define NOPROTO_astro_mark_body
#define NOPROTO_astro_at_location
#define NOPROTO_astgrid_draw_centered_text
#define NOPROTO_universe_describe_moon
#define NOPROTO_universe_describe_station
#define NOPROTO_universe_describe_planet
#define NOPROTO_universe_describe_phenomenon
#define NOPROTO_universe_system_text
#define NOPROTO_trigger_find_by_id
#define NOPROTO_trigger_tick
#define NOPROTO_trigger_create_dynamic
#define NOPROTO_trigger_free_all
#define NOPROTO_trigger_load_dat
#define NOPROTO_trigger_load_saved
#define NOPROTO_trigger_remove_all_dynamic
#define NOPROTO_trigger_remove_dynamic
#define NOPROTO_trigger_restart_timers
#define NOPROTO_trigger_resume_after_pause
#define NOPROTO_trigger_save

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "trigger.h"
#include "newwins.h"

void *sound_open_stream(int id, char *name, char loop, int pan, int volume);   /**< DOS 0x22708 */
void astgrid_draw_centered_text(short x,short y,char *text);
#define NOPROTO_draw_line
void draw_line(int x1,int y1,int x2,int y2,int color);  /**< DOS 0x34e62 (lowlevel.asm), clipped to 0x159518 */
#define NOPROTO_astgrid_set_view
#define NOPROTO_astgrid_project
#define NOPROTO_astgrid_project_with_depth
#define NOPROTO_universe_sector_of
#define NOPROTO_astgrid_drawgrids_screen_points
#define NOPROTO_astgrid_renderpoints_transformed_buffer
/** The event a newwins window callback receives (third argument): the mouse position at +0x0c/+0x10. */
struct WinEventRecord {
    long unknown_00;
    long unknown_04;
    long unknown_08;
    long x;                                             /**< +0x0c */
    long y;                                             /**< +0x10 */
};
void *sprite_alloc(unsigned size,const char *tag,const char *file,int line);   /**< DOS 0x276ec */   /**< DOS 0x54b5c: draws text centred at (x, y) [inf] */
/** maximum warp in hundredths (astrogation state +0xc). Was Ghidra DAT_00210264 (DOS 0x210264). */
#define g_max_warp (*(int *)&DAT_00210264)   /**< DOS 0x210264: maximum warp in hundredths (astrogation state +0xc) */
#include "astro.h"
#include "screen_point.h"
#include "warp.h"
/* universe.cpp's description texts for the sensor panel: (place, x, y colour?, line height); see astro_plot_course. */
void universe_describe_planet(AstroSector *sector,AstroSystem *system,AstroPlanet *planet,long unknown,
                                    unsigned char a,unsigned char b,short c);   /**< DOS 0x5c6b6: a planet */
void universe_describe_moon(AstroMoon *moon,unsigned char a,unsigned char b,short c);    /**< DOS 0x5c84e: a moon */
void universe_describe_station(AstroStation *station,unsigned char a,unsigned char b,short c,
                                  AstroSystem *system);                         /**< DOS 0x5c901: a system's station */
int universe_system_text(AstroSystem *system,short sector,unsigned char a,unsigned char b,short c);  /**< DOS 0x5c20f */
void universe_describe_phenomenon(AstroBody *body,unsigned char a,unsigned char b,short c);  /**< DOS 0x5bfaa */
/** The course record astro_plot_course builds for a new destination (0x30 bytes, astromap.cpp); handed to astro_set_record_text and
 *  encountr_schedule_route_triggers. */
class AstroCourse {
public:
    /** DOS 0x5223d (astromap_desc_init). from: the system's (or open-space) position; to: the body's inside the system. */
    AstroCourse(char *name,AstroPoint from,AstroPoint to,long unknown_a,long unknown_b,short sector,signed char kind,
                short system,short planet,signed char flag,signed char unknown_c);
    byte unknown_00[0x30];
};
/** Sets the grid projection (astgrid.cpp): view angles in degrees, origin, screen centre and scale. DOS 0x53df1. */
void astgrid_set_view(short azimuth,short elevation,AstroPoint *origin,ScreenPoint &centre,long scale);
/** Projects a grid point to the screen (astgrid.cpp). DOS 0x53f9c. */
void astgrid_project(AstroPoint p,ScreenPoint &out);
/** Projects a grid point to the screen and returns depth (astgrid.cpp). DOS 0x5402d. */
void astgrid_project_with_depth(AstroPoint p,ScreenPoint &out,float &depth);
long universe_sector_of(AstroPoint p);   /**< DOS 0x5e609: the sector index of a galaxy position */
void astgrid_renderpoints_transformed_buffer(int count,AstroPoint *points,ScreenPoint *out);
#define g_ast ((AstroStat *)g_ast_stat)   /**< DOS 0x210764: ast_stat.dat */
#include "resmgr.h"
#include "sprite.h"
/** The square of a galaxy-unit difference (inlined by the original). */
inline long square(long v) { return v * v; }
#define ASTRO_FILE "..\\astro\\astro.cpp"
/** astro.mrg. Was Ghidra DAT_00210670 (DOS 0x210670). */
#define g_astro_mrg (*(MrgFile **)&DAT_00210670)      /**< DOS 0x210670: astro.mrg */
/** astro.mrg entry pointers. Was Ghidra DAT_00210668 (DOS 0x210668). */
#define g_astro_images (*(int **)&DAT_00210668)      /**< DOS 0x210668: astro.mrg entry pointers */
#define g_sectors (*(AstroSector **)&DAT_00210694)  /**< DOS 0x210694: the sector table */
#define g_known_places ((AstroKnownPlace *)&g_location_table)  /**< DOS 0x159f38: 23 fixed places of the story */
/** Second global astromap_pos built by phasanim_static_init. [inf] Was Ghidra DAT_00210310 (DOS 0x210310). */
#define g_skip_loc (*(AstroLocation *)&DAT_00210310)  /**< DOS 0x210310: a place whose next sensor entry astro_sensor_entry skips */
/** sector.ast, loaded by astro_sector_name. Was Ghidra DAT_00210330 (DOS 0x210330). */
#define g_sector_names (*(char **)&DAT_00210330)  /**< DOS 0x210330: sector.ast, loaded by astro_sector_name */
/** game time of the last speed-button step. Was Ghidra DAT_00210768 (DOS 0x210768). */
#define g_speed_click (*(long *)&DAT_00210768)  /**< DOS 0x210768: game time of the last speed-button step */
/** clock units until the next speed-button step (100 .. 24). Was Ghidra DAT_0015a0f8 (DOS 0x15a0f8). */
#define g_speed_delay (*(long *)&DAT_0015a0f8)  /**< DOS 0x15a0f8: clock units until the next speed-button step (100 .. 24) */
/* Crew remarks on astrogation (astro_pick_remark): six short tables laid end to end at DOS 0x15a12c. */
/** 16 place ids; place i owns trigger 0xd0+i. Was Ghidra DAT_0015a128 (DOS 0x15a128). */
#define g_remark_places   ((short *)((char *)&DAT_0015a128 + 4))  /**< DOS 0x15a12c: 16 place ids; place i owns trigger 0xd0+i */
/** 5 trigger ids (event 1). Was Ghidra DAT_0015a14a (DOS 0x15a14a). */
#define g_remark_engage   ((short *)(&DAT_0015a14a + 2))          /**< DOS 0x15a14c: 5 trigger ids (event 1) */
/** 4 trigger ids (event 2, flag 0x5f0605 clear). Was Ghidra DAT_0015a154 (DOS 0x15a154). */
#define g_remark_arrive   ((short *)(&DAT_0015a154 + 2))          /**< DOS 0x15a156: 4 trigger ids (event 2, flag 0x5f0605 clear) */
/** 4 trigger ids (event 2, flag set). Was Ghidra DAT_0015a15c (DOS 0x15a15c). */
#define g_remark_arrive2  ((short *)(&DAT_0015a15c + 2))          /**< DOS 0x15a15e: 4 trigger ids (event 2, flag set) */
/** 6 trigger ids (event 3, flag 0x5f0606). Was Ghidra DAT_0015a164 (DOS 0x15a164). */
#define g_remark_event3   ((short *)(&DAT_0015a164 + 2))          /**< DOS 0x15a166: 6 trigger ids (event 3, flag 0x5f0606) */
/** 2 trigger ids (event 0). Was Ghidra DAT_0015a170 (DOS 0x15a170). */
#define g_remark_event0   ((short *)(&DAT_0015a170 + 2))          /**< DOS 0x15a172: 2 trigger ids (event 0) */
/** Global astromap_pos built by the static initialiser phasanim_static_init. [inf] Was Ghidra g_astro_sector_id (DOS 0x2102f0). */
#define g_selected (*(AstroSelection *)&DAT_002102f0)
/** the destination's name (astro_plot_course). Was Ghidra DAT_002106c8 (DOS 0x2106c8). */
#define g_course_name ((char *)&DAT_002106c8)         /**< DOS 0x2106c8: the destination's name (astro_plot_course) */
/** Rectangle field written by computer_on_set_course (starts at 0x210340; this is +2). [inf] Was Ghidra DAT_00210342 (DOS 0x210342). */
#define g_course_sector (*(short *)((char *)&DAT_00210342 + 2))  /**< DOS 0x210344: the destination's sector */ /**< DOS 0x2102f0: the place chosen on the astrogation screen */
/** . Was Ghidra DAT_0021076c (DOS 0x21076c). */
#define g_ship_pos (*(AstroPoint *)&DAT_0021076c)   /**< DOS 0x21076c */
/** . Was Ghidra DAT_00210255 (DOS 0x210255). */
#define g_astro_screen (*(AstroScreen *)((char *)&DAT_00210255 + 3))  /**< DOS 0x210258 */
/** A screen rectangle: origin and size. */
struct AstroRect {
    long x;
    long y;
    long w;
    long h;
};
/** the five panel tabs' rectangles. Was Ghidra DAT_0015a0a8 (DOS 0x15a0a8). */
#define g_panel_rects ((AstroRect *)&DAT_0015a0a8)    /**< DOS 0x15a0a8: the five panel tabs' rectangles */
/** the space, sector and system tabs. Was Ghidra DAT_0021069c (DOS 0x21069c). */
#define g_screen_tabs ((WindowHead **)&DAT_0021069c)  /**< DOS 0x21069c: the space, sector and system tabs */
/** astro.mrg entry of each tab, selected. Was Ghidra DAT_00159d68 (DOS 0x159d68). */
#define g_tab_on_images ((int *)&DAT_00159d68)        /**< DOS 0x159d68: astro.mrg entry of each tab, selected */
/** and not selected. Was Ghidra DAT_00159d74 (DOS 0x159d74). */
#define g_tab_off_images ((int *)&DAT_00159d74)       /**< DOS 0x159d74: and not selected */
extern ShipPlace g_ship_place;                    /**< DOS 0x210340 */
/** the name of the selected place. Was Ghidra DAT_00210708 (DOS 0x210708). */
#define g_place_name ((char *)&DAT_00210708)          /**< DOS 0x210708: the name of the selected place */
/** how many of g_astro_screen.boxes. Was Ghidra DAT_00210754 (DOS 0x210754). */
#define g_box_count (*(int *)&DAT_00210754)     /**< DOS 0x210754: how many of g_astro_screen.boxes */
/** Per-body ushort flag table (index = body id at +2); bit 0 = route encounter already visited. [inf] Was Ghidra DAT_00210758 (DOS 0x210758). */
#define g_body_states (*(unsigned short **)&DAT_00210758)  /**< DOS 0x210758: a state word per universe body (ast_stat body states); 8 scanned */
#define g_planet_sizes ((PlanetSize *)&DAT_00159ef6)  /**< DOS 0x159ef6 */
/** the list of ships in open space (entries start with the object id). Was Ghidra DAT_002115cc (DOS 0x2115cc). */
#define g_space_ships (*(void **)&DAT_002115cc)   /**< DOS 0x2115cc: the list of ships in open space (entries start with the object id) */
/** a colour per sector allegiance. Was Ghidra DAT_00159ece (DOS 0x159ece). */
#define g_allegiance_colours ((short *)((char *)&DAT_00159ece + 2)) /**< DOS 0x159ed0: a colour per sector allegiance */
/** @brief The astrogation screens' refresh after the selection changed: recomputes, redraws the selection marker, the
 *  info panel text and the distance.  The original ends with a comparison of the panel against 1 that it never uses. */
#define ASTRO_REFRESH_SELECTION() \
  { \
    astro_selection_to_cursor(); \
    astro_selection_position(); \
    astro_update_distance(); \
    astro_update_travel_time(); \
    if (g_astro_screen.which_panel == 1) {} \
  }
/** engine.spr. Was Ghidra DAT_00210674 (DOS 0x210674). */
#define g_engine_sprite (*(Sprite **)&DAT_00210674)   /**< DOS 0x210674: engine.spr */
int crt_fread(...);
int crt_fwrite(...);
void astro_free_resource(void);
undefined4 astro_redraw_space_cells(void);
undefined4 astro_result_space(void);
undefined4 astro_result_sector(void);
undefined4 astro_result_system(void);
undefined4 astro_speed_window_draw(void);
undefined4 astro_stop_pressed(void);
double astro_get_zero_constant(void);
void astro_reset_status(void);
undefined4 astro_default_view_scale(void);
undefined1 astro_course_default_flag(void);

extern undefined4 DAT_00210764;

int crt_rand(...);
int crt_sprintf(...);
int crt_strcmp(...);
int crt_itoa(...);
int crt_wcpp_2_ctor_array(...);
int crt_wcpp_2_dtor_array_store(...);
/* qsort() (DOS 0xb720d, clib3s.lib) is declared extern "C" in <stdlib.h>. */
int crt_wcpp_2_ctor_array_storage_g(...);
void astro_load_state(void);
void astro_update_max_warp(void);
void astro_open(void);
void astro_set_impulse_only(signed char param_1);
int astro_idle_tick(void);
int astro_tab_clicked(int window, int tab);
undefined4 astro_draw_screen_tabs(undefined4 param_1,undefined4 param_2,undefined4 param_3);
undefined4 astro_draw_tab_image(WindowHead *window,int param_2);
long astro_rotate_clicked(WindowHead *window,WinEventRecord *ev);
void astro_cursor_moved(void);
int astro_cursor_next_x(void);
int astro_cursor_prev_x(void);
int astro_cursor_next_y(void);
int astro_cursor_prev_y(void);
int astro_cursor_next_z(void);
int astro_cursor_prev_z(void);
long astro_map_clicked(int window,int item,void *data);
long astro_close_course_panel(int unused1,int unused2,int unused3);
long astro_display_clicked(WindowHead *window,WinEventRecord *ev);
void astro_draw_speed(void);
long astro_speed_up(void);
long astro_speed_down(void);
char astro_can_engage(void);
bool astro_engage(signed char under_way);
undefined4 astro_engage_pressed(int param_1,undefined4 param_2,undefined4 param_3);
long astro_open_course_panel(WindowHead *window,WinEventRecord *ev,long arg);
long astro_open_display_panel(WindowHead *window,WinEventRecord *ev,long arg);
void astro_open_resources(void);
void astro_close_resources(void);
void astro_selection_to_cursor(void);
void astro_selection_position(void);
void astro_draw_info_panel(void);
void astro_update_distance(void);
void astro_update_travel_time(void);
void astro_draw_planet_image(int param_1,int param_2,signed char param_3);
void astro_draw_cursor_cube(void);
void astro_draw_distance_line(void);
void astro_draw_system_view(void);
void astro_draw_station_panel(void);
void astro_draw_course_line(void);
void astro_draw_space_map(void);
void astro_redraw_sector_grid(void);
void astro_draw_cursor_cell(void);
void astro_draw_ship_cell(void);
void astro_build_space_boxes(void);
void astro_build_sector_boxes(void);
void astro_build_system_boxes(void);
int astro_ship_text(Object *ship,short x,short y,short width);
char astro_limit_speed(void);
void astro_journey_tick(void);
void astro_set_moving(signed char param_1);

#ifndef HAVE_BLK_84
#define HAVE_BLK_84 1
struct BLK_84 { unsigned long d[33]; };
#endif

/* Forward declarations, so that the functions can stay in address order. */
void astro_load_state(void);
void astro_free_resource(void);
int saveio_aststat(undefined4 param_1,int param_2);
void voice_play(char *name,int wait);
void astro_update_max_warp(void);
void astro_open(void);
void astro_set_impulse_only(signed char param_1);
int astro_idle_tick(void);
int astro_tab_clicked(int window, int tab);
undefined4 astro_draw_screen_tabs(undefined4 param_1,undefined4 param_2,undefined4 param_3);
undefined4 astro_draw_tab_image(WindowHead *window,int param_2);
long astro_rotate_clicked(WindowHead *window,WinEventRecord *ev);
void astro_cursor_moved(void);
int astro_cursor_next_x(void);
int astro_cursor_prev_x(void);
int astro_cursor_next_y(void);
int astro_cursor_prev_y(void);
int astro_cursor_next_z(void);
int astro_cursor_prev_z(void);
undefined4 astro_redraw_space_cells(void);
long astro_map_clicked(int window,int item,void *data);
undefined4 astro_result_space(void);
undefined4 astro_result_sector(void);
undefined4 astro_result_system(void);
long astro_close_course_panel(int unused1,int unused2,int unused3);
void astro_sensor_entry(AstroLocation *loc,int kind,void *window);
void astro_plot_course(signed char under_way);
undefined4 astro_toggle_warp_impulse(undefined4 param_1,int param_2,undefined4 param_3);
long astro_display_clicked(WindowHead *window,WinEventRecord *ev);
void astro_draw_speed(void);
undefined4 astro_speed_window_draw(void);
long astro_speed_up(void);
long astro_speed_down(void);
char astro_can_engage(void);
bool astro_engage(signed char under_way);
undefined4 astro_engage_pressed(int param_1,undefined4 param_2,undefined4 param_3);
undefined4 astro_stop_pressed(void);
long astro_open_course_panel(WindowHead *window,WinEventRecord *ev,long arg);
long astro_open_display_panel(WindowHead *window,WinEventRecord *ev,long arg);
void astro_create_windows(undefined4 param_1);
void astro_open_resources(void);
void astro_close_resources(void);
int astro_run(short sector,short system,short planet,short moon,short station,short body);
char *astro_sector_name(int n);
void astro_selection_to_cursor(void);
void astro_selection_position(void);
void astro_draw_info_panel(void);
void astro_find_at_point(AstroPoint where,AstroLocation *loc);
short astro_selection_kind(AstroSelection *sel);
void astro_update_distance(void);
double astro_get_zero_constant(void);
void astro_update_travel_time(void);
AstroPoint astro_cell_offset(AstroPoint *p);
double astro_point_key(int a,int b,int c);
void astro_draw_planet_image(int param_1,int param_2,signed char param_3);
void astro_draw_cursor_cube(void);
void astro_draw_distance_line(void);
void astro_draw_sector_cursor(void);
void astro_draw_sector_view(void);
void astro_draw_system_view(void);
void astro_draw_station_panel(void);
void astro_draw_course_line(void);
void astro_draw_space_map(void);
void astro_redraw_sector_grid(void);
int astro_box_of(AstroLocation *loc,short view);
short astro_place_kind(AstroLocation *loc);
short astro_place_size(AstroLocation *loc);
long astro_place_picture(AstroLocation *loc);
void astro_draw_cursor_cell(void);
void astro_draw_ship_cell(void);
void astro_location_name(AstroLocation *loc,char *name);
undefined4 astro_allegiance_shown(undefined4 param_1,undefined4 param_2);
void astro_build_space_boxes(void);
void astro_build_sector_boxes(void);
void astro_build_system_boxes(void);
int astro_box_at(int x,int y);
void astro_set_ship_place(long cell);
int astro_ship_text(Object *ship,short x,short y,short width);
char astro_limit_speed(void);
void astro_journey_tick(void);
void astro_set_moving(signed char param_1);
void astro_reset_status(void);
void astro_origin_kind(undefined4 *param_1,int *param_2);
void astro_set_static_position(undefined2 param_1,undefined2 param_2,undefined2 param_3,undefined2 param_4, undefined2 param_5,undefined2 param_6);
void astro_pick_remark(int event,int place);
void astro_mark_body(int i);
char astro_at_location(int x,int y,int z);

/** @brief Loads ast_stat.dat, the astrogation state: ship position and course, then at +0x25c the astrogation screen's settings
 *  (copied to 0x210258), the table of where each sector's bodies end (+0x2e0) and the body states (+0x6e2).
 *  Layout: vendor/afinalunity/AFU/AstroState.py.
 *  @note [asm] DOS 0x42f76. */
void astro_load_state(void)
{
  g_ast_stat = resmgr_load("ast_stat.dat",(SCRIPT *)&g_ast_stat_script);
  g_ast_stat_regs = (undefined4)((char *)g_ast_stat + 0x25c);
  *(BLK_84 *)((char *)&DAT_00210255 + 3) = *(BLK_84 *)g_ast_stat_regs;
  g_sector_body_base = g_ast_stat_regs + 0x84;
  g_body_visited_flags = g_sector_body_base + 0x402;
}

/** @brief Frees the astrogation screen's picture resource.
 *  @note DOS VA 0x42fdf, 31 bytes. */
void astro_free_resource(void)

{
  Menu::resmgr_free(g_astro_resource);
  return;
}

#ifndef HAVE_BLK_84
#define HAVE_BLK_84 1
struct BLK_84 { unsigned long d[33]; };
#endif
/** @note DOS VA 0x42ffe. */
int saveio_aststat(undefined4 param_1,int param_2)

{
  int local_14;
  
  local_14 = -1;
  if (param_2 == 0) {
    *(undefined2 *)(g_ast_stat + 0x244) = (undefined2)g_static_astromap_pos_a;
    *(undefined2 *)(g_ast_stat + 0x246) = (*(undefined2 *)((char *)&g_static_astromap_pos_a + 2));
    *(undefined2 *)(g_ast_stat + 0x248) = (undefined2)g_ast_stat_sector_x;
    *(undefined2 *)(g_ast_stat + 0x24a) = (*(undefined2 *)((char *)&g_ast_stat_sector_x + 2));
    *(undefined2 *)(g_ast_stat + 0x24c) = (undefined2)g_ast_stat_sector_y;
    *(undefined2 *)(g_ast_stat + 0x24e) = (*(undefined2 *)((char *)&g_ast_stat_sector_y + 2));
    *(BLK_84 *)(g_ast_stat_regs) = *(BLK_84 *)((undefined4 *)((int)&DAT_00210255 + 3));
    if (crt_fwrite(g_ast_stat,g_ast_stat_script,1,param_1) == 1) {
      local_14 = g_ast_stat_script;
    }
  }
  else if (param_2 == g_ast_stat_script) {
    if (crt_fread(g_ast_stat,param_2,1,param_1) == 1) {
      local_14 = param_2;
    }
    *(undefined1 *)(g_ast_stat + 0x23c) = 1;
    (*(undefined2 *)((char *)&g_static_astromap_pos_a + 0)) = *(undefined2 *)(g_ast_stat + 0x244);
    (*(undefined2 *)((char *)&g_static_astromap_pos_a + 2)) = *(undefined2 *)(g_ast_stat + 0x246);
    (*(undefined2 *)((char *)&g_ast_stat_sector_x + 0)) = *(undefined2 *)(g_ast_stat + 0x248);
    (*(undefined2 *)((char *)&g_ast_stat_sector_x + 2)) = *(undefined2 *)(g_ast_stat + 0x24a);
    (*(undefined2 *)((char *)&g_ast_stat_sector_y + 0)) = *(undefined2 *)(g_ast_stat + 0x24c);
    (*(undefined2 *)((char *)&g_ast_stat_sector_y + 2)) = *(undefined2 *)(g_ast_stat + 0x24e);
    *(BLK_84 *)((undefined4 *)((int)&DAT_00210255 + 3)) = *(BLK_84 *)(g_ast_stat_regs);
  }
  return local_14;
}

/** @note DOS VA 0x43197. */
/** @brief Plays a voice file (.vac), stopping the one before; with wait, waits until it ends or Esc is pressed.
 *  @note [asm] DOS 0x43197. */
void voice_play(char *name,int wait)
{
  if (g_current_voice != 0) {
    sound_free_sample(g_current_voice);
  }
  g_current_voice = (undefined4)sound_open_stream(0,name,0,0,g_sound_volume);
  if (wait != 0) {
    if (g_current_voice != 0) {
      do {
        if (!sound_is_playing(g_current_voice)) break;
        newwins_run_window_events(&g_main_window,0);
        screen_update_frame();
      } while (key_read() != 0x1b);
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
  g_max_warp = damage_propulsion_rating(0) * 10 + 100;
  g_max_warp -= g_max_warp % 10;
  if (g_max_warp > 0x3ac || g_max_warp < 0) {
    g_max_warp = 0x3ac;
  }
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

  if ((short)(g_ship_place.kind & 0xf0) == (short)0x40) {
    sector_index = g_ship_place.sector;
    system_index = g_ship_place.system;
    planet_index = g_ship_place.planet;
    moon_index = -1;
    station_index = -1;
    body_index = g_ship_place.index;
  }
  else {
    sector_index = g_ship_place.sector;
    system_index = g_ship_place.system;
    planet_index = g_ship_place.planet;
    moon_index = -1;
    station_index = g_ship_place.index;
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
    kind = (short)astro_selection_kind(&g_selected);
    if ((unsigned char)kind != 0xff && ((bool)(kind & 0x20))) {
      kind = (short)astro_place_kind((AstroLocation *)&g_selected);
      if (kind != -1)
        g_astro_screen.which_screen = ASTRO_VIEW_SYSTEM;
    }
  }
  else if (g_selected.loc.system != -1 || g_selected.loc.station != -1 || g_selected.loc.body != -1) {
    if (g_selected.loc.planet == -1)
      g_astro_screen.which_screen = ASTRO_VIEW_SECTOR;
    else
      g_astro_screen.which_screen = ASTRO_VIEW_SYSTEM;
    kind = (short)astro_selection_kind(&g_selected);
    if ((unsigned char)kind != 0xff && ((bool)(kind & 0x20))) {
      kind = (short)astro_place_kind((AstroLocation *)&g_selected);
      if (kind != -1)
        g_astro_screen.which_screen = ASTRO_VIEW_SYSTEM;
    }
  }
  astro_selection_to_cursor();
  astro_selection_position();
  astro_update_distance();
  astro_update_travel_time();
  object_move_in_galaxy();
  g_astro_hover_a = 0xffffffff;
  g_astro_hover_b = 0xffffffff;
  switch ((unsigned char)g_astro_screen.which_screen) {
  case 0:
    astro_build_space_boxes();
    break;
  case 1:
    astro_build_sector_boxes();
    break;
  case 2:
    astro_build_system_boxes();
    break;
  }
  g_computer_rect_valid = 0;
  if (g_camera_default_angle != 0) {
    if (g_camera_default_angle == 0x3de) {
      astro_update_max_warp();
      g_astro_screen.warp = g_max_warp;
    }
    else {
      g_astro_screen.warp = g_camera_default_angle;
    }
    g_camera_default_angle = 0;
  }
  g_astro_screen.which_panel = 1;
  astro_open_course_panel(0,0,0);
  sector = &g_sectors[g_selected.loc.sector];
  if ((unsigned char)kind != 0xff && ((bool)(kind & 0x20))) {
    system = &sector->systems[g_selected.loc.system];
    kind = (short)astro_place_kind((AstroLocation *)&g_selected);
    if (kind != -1) {
      universe_gen_planets(system,g_selected.loc.sector);
      planet = &system->planets[g_selected.loc.planet];
      if (kind == 0x21) {
        strcpy(g_place_name,(char *)universe_planet_name(planet));
      }
      else if (kind == 0x22) {
        moon = &planet->moons[g_selected.loc.moon];
        strcpy(g_place_name,(char *)universe_moon_name(moon));
      }
      else if (kind == 0x83 || kind == 0x84) {
        station = system->station;
        strcpy(g_place_name,station->name);
      }
      universe_free_planets(system);
    }
    else {
      strcpy(g_place_name,(char *)universe_system_name(system));
    }
  }
  else if ((unsigned char)kind != 0xff && (unsigned char)((unsigned char)kind & 0x90) == (unsigned char)0x80) {
    if (kind == 0x83 || kind == 0x84) {
      system = &sector->systems[g_selected.loc.system];
      strcpy(g_place_name,system->station->name);
    }
    else {
      sector_station = &sector->stations[g_selected.loc.station];
      strcpy(g_place_name,sector_station->name);
    }
  }
  else if ((unsigned char)kind != 0xff && ((bool)(kind & 0x40))) {
    body = &sector->bodies[g_selected.loc.body];
    strcpy(g_place_name,body->name);
  }
  else {
    strcpy(g_place_name,astro_sector_name(g_selected.loc.sector));
  }
  astro_sensor_entry((AstroLocation *)&g_selected,kind,g_place_name);
  astromap_pos_copy(&g_static_astromap_pos_b,&g_static_astromap_pos_a);
  *(byte *)(g_astro_button_a + 0x14) |= 4;
  astro_draw_screen_tabs(0,0,0);
}

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x103250.
 *  @note DOS VA 0x43772, 97 bytes. */
/** @brief Sets the flag at 0x210358: set, it disables the three speed buttons (0x2106bc..c4, button flag 0x10) and selects warp
 *  (screen state +2 = 0); clear, it enables them.
 *  @note [asm] DOS 0x43772. */
void astro_set_impulse_only(signed char param_1)
{
  g_astro_idle_arg = param_1;
  if (g_astro_idle_arg) {
    *(byte *)(g_astro_button_b + 0x15) |= 0x10;
    *(byte *)(g_astro_button_c + 0x15) |= 0x10;
    *(byte *)(g_astro_button_d + 0x15) |= 0x10;
    g_astro_moving = 0;
  }
  else {
    *(byte *)(g_astro_button_b + 0x15) &= 0xef;
    *(byte *)(g_astro_button_c + 0x15) &= 0xef;
    *(byte *)(g_astro_button_d + 0x15) &= 0xef;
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
      angle = (short)((((long)g_game_clock - g_astro_screen.spin_start) / 0x13) % 0x168);
      if (g_astro_screen.spin_elevation_dir) {
        g_astro_screen.elevation = g_astro_screen.spin_elevation +
            (g_astro_screen.spin_elevation_dir > 0 ? angle : -angle);
        if (g_astro_screen.elevation < 0)
          g_astro_screen.elevation += 0x168;
        else if (g_astro_screen.elevation >= 0x168)
          g_astro_screen.elevation -= 0x168;
      }
      if (g_astro_screen.spin_azimuth_dir) {
        g_astro_screen.azimuth = g_astro_screen.spin_azimuth +
            (g_astro_screen.spin_azimuth_dir > 0 ? angle : -angle);
        if (g_astro_screen.azimuth < 0)
          g_astro_screen.azimuth += 0x168;
        else if (g_astro_screen.azimuth >= 0x168)
          g_astro_screen.azimuth -= 0x168;
      }
      *(byte *)(g_astro_button_a + 0x14) |= 4;
    }
    else if (DAT_002115cc != 0 || g_ast->moving) {
      *(byte *)(g_astro_button_a + 0x14) |= 4;
    }
  }
  else if (!g_globe_gen_ready) {
    fractal_spin(&g_globe_gen_params);
    fractal_render_globe((int)(&g_globe_gen_params),0);
    screen_draw_image(0x8c,0xb0,fractal_image_pixels(&g_globe_gen_params));
    screen_mark_dirty(0x8c,0xb0,0x104,0x128);
  }
  if (g_astro_idle_enabled == 0) {
    g_astro_idle_enabled = 1;
    viewscr_refresh();
    object_move_in_galaxy();
    awayteam_pump(1);
    g_astro_idle_counter++;
    if (((int)g_astro_idle_counter % 0x10 == 0) || ((*(int *)((char *)&g_hail_target_id + 2)) >> 0x10 != -1)) {
      viewscr_refresh();
      trigger_tick(0);
      if (g_astro_idle_arg) {
        astro_set_impulse_only(0);
        g_astro_idle_enabled = 0;
        return astro_engage_pressed(g_astro_course_window,0,0);
      }
      result = bridge_dispatch_pending();
      if (g_computer_rect_valid != 0) {
        astro_open();
        astro_set_impulse_only(1);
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
 *  @param window the tab's window.  @param tab the tab record; +0xc is its screen.
 *  @return -2 (handled). */
int astro_tab_clicked(int window, int tab)
{
  switch (g_astro_screen.which_screen = *(AstroView *)(tab + 0xc)) {
  case ASTRO_VIEW_SPACE:
    astro_build_space_boxes();
    break;
  case ASTRO_VIEW_SECTOR:
    astro_build_sector_boxes();
    break;
  case ASTRO_VIEW_SYSTEM:
    astro_build_system_boxes();
    g_globe_gen_params = 1;
    g_globe_gen_ready = 1;
    g_astro_hover_a = 0xffffffff;
    g_astro_hover_b = 0xffffffff;
    break;
  }
  astro_draw_info_panel();
  *(byte *)(g_astro_button_a + 0x14) |= 4;
  *(byte *)(window + 0x14) |= 4;
  return -2;
}

/** @brief (not yet identified)
 *  @note DOS VA 0x43b17, 247 bytes. */
/** @brief Draws the three screen tabs (space, sector, system), the current one highlighted.  A window callback.
 *  @note [asm] DOS 0x43b17. */
undefined4 astro_draw_screen_tabs(undefined4 param_1,undefined4 param_2,undefined4 param_3)
{
  int i;

  for (i = 0; i < 3; ++i) {
    screen_draw_image(g_screen_tabs[i]->left,g_screen_tabs[i]->top,
                   g_astro_images[g_astro_screen.which_screen == i ? g_tab_on_images[i] : g_tab_off_images[i]]);
    screen_mark_dirty(g_screen_tabs[i]->left,g_screen_tabs[i]->top,g_screen_tabs[i]->bottom,g_screen_tabs[i]->bottom);
  }
  return 0xffffffff;
}

/** @brief Window callback: draws the tab picture for the event's item number (0-4).
 *  @note DOS VA 0x43c0e, 206 bytes. */
undefined4 astro_draw_tab_image(WindowHead *window,int param_2)
{
  int image;

  switch (*(int *)(param_2 + 0xc)) {
  case 0:
    image = g_astro_images[10];
    break;
  case 1:
    image = g_astro_images[12];
    break;
  case 2:
    image = g_astro_images[16];
    break;
  case 3:
    image = g_astro_images[14];
    break;
  case 4:
    image = g_astro_images[18];
    break;
  }
  screen_draw_image(window->left,window->top,image);
  screen_mark_dirty(window->left,window->top,window->right,window->bottom);
  return 0xffffffff;
}

/** @brief The space view's rotate buttons (item 0/1 elevation up/down, 2/3 azimuth up/down, 4 stop or reset).  A click
 *  within 0x3c clock units of the last one starts the view spinning that way (spin_*_dir 3 or -3); a single click turns it
 *  by 3 degrees.  Button 4 stops a spin, or resets the view to (3, 6).  Draws the pressed button and marks the map and the
 *  button bar for redraw.
 *  @return -1.
 *  @note [asm] DOS 0x43cf0. */
long astro_rotate_clicked(WindowHead *window,WinEventRecord *ev)
{
  bool fast = (long)g_astro_rotate_clock + 0x3c > (long)g_game_clock ? (bool)1 : (bool)0;
  long image;

  sound_play(g_astro_sound_a,sound_get_volume());
  switch (ev->x) {
  case 0:
    if (!fast) {
      g_astro_screen.rotating = 0;
      g_astro_screen.elevation += 3;
      if (g_astro_screen.elevation >= 0x168)
        g_astro_screen.elevation -= 0x168;
      g_astro_screen.spin_elevation_dir = 0;
    }
    else {
      g_astro_screen.rotating = 1;
      g_astro_screen.spin_start = g_game_clock;
      g_astro_screen.spin_elevation_dir = 3;
    }
    image = *(long *)(DAT_00210668 + 0x2c);
    break;
  case 1:
    if (!fast) {
      g_astro_screen.rotating = 0;
      g_astro_screen.elevation -= 3;
      if (g_astro_screen.elevation < 0)
        g_astro_screen.elevation += 0x168;
      g_astro_screen.spin_elevation_dir = 0;
    }
    else {
      g_astro_screen.rotating = 1;
      g_astro_screen.spin_start = g_game_clock;
      g_astro_screen.spin_elevation_dir = -3;
    }
    image = *(long *)(DAT_00210668 + 0x34);
    break;
  case 2:
    if (!fast) {
      g_astro_screen.rotating = 0;
      g_astro_screen.azimuth += 3;
      if (g_astro_screen.azimuth >= 0x168)
        g_astro_screen.azimuth -= 0x168;
      g_astro_screen.spin_azimuth_dir = 0;
    }
    else {
      g_astro_screen.rotating = 1;
      g_astro_screen.spin_start = g_game_clock;
      g_astro_screen.spin_azimuth_dir = 3;
    }
    image = *(long *)(DAT_00210668 + 0x44);
    break;
  case 3:
    if (!fast) {
      g_astro_screen.rotating = 0;
      g_astro_screen.azimuth -= 3;
      if (g_astro_screen.azimuth < 0)
        g_astro_screen.azimuth += 0x168;
      g_astro_screen.spin_azimuth_dir = 0;
    }
    else {
      g_astro_screen.rotating = 1;
      g_astro_screen.spin_azimuth_dir = -3;
    }
    image = *(long *)(DAT_00210668 + 0x3c);
    break;
  case 4:
    if (g_astro_screen.rotating) {
      g_astro_screen.rotating = 0;
      g_astro_screen.spin_azimuth_dir = 0;
      g_astro_screen.spin_elevation_dir = 0;
    }
    else {
      g_astro_screen.elevation = 6;
      g_astro_screen.azimuth = 3;
    }
    image = *(long *)(DAT_00210668 + 0x4c);
    break;
  }
  g_astro_screen.spin_start = g_game_clock;
  g_astro_screen.spin_azimuth = g_astro_screen.azimuth;
  g_astro_screen.spin_elevation = g_astro_screen.elevation;
  screen_draw_image(window->left,window->top,image);
  screen_mark_dirty(window->left,window->top,window->right,window->bottom);
  screen_update_frame();
  cpputils_delay(1);
  if (g_astro_screen.which_screen != ASTRO_VIEW_SYSTEM)
    ((WindowHead *)g_astro_button_a)->flags |= 4;
  window->flags |= 4;
  g_astro_rotate_clock = g_game_clock;
  return -1;
}

/** @brief After the cursor moved: finds the place under the cursor and makes it the selection.  In the space view that is
 *  the sector of the space cell (universe_sector_index); otherwise the known system, body or station at the galaxy point of the
 *  sector cell (astro_find_at_point).  The system view also clears the selected system.  Then redraws (map dirty bit 4).
 *  @note [asm] DOS 0x43fdc. */
void astro_cursor_moved(void)
{
  AstroPoint where;

  g_astro_sector_index = universe_sector_index(g_astro_screen.space_cell.x,g_astro_screen.space_cell.y,g_astro_screen.space_cell.z);
  if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
    astromap_pos_clear(&g_selected);
    g_selected.loc.sector = (short)g_astro_sector_index;
    astro_selection_to_cursor();
    astro_selection_position();
  }
  else {
    astromap_pos_clear_at2(&g_selected);
    where.x = g_astro_screen.sector_cell.x + g_astro_screen.space_cell.x * 0x14;
    where.y = g_astro_screen.sector_cell.y + g_astro_screen.space_cell.y * 0x14;
    where.z = g_astro_screen.sector_cell.z + g_astro_screen.space_cell.z * 0x14;
    astro_find_at_point(where,&g_selected.loc);
    astro_selection_position();
  }
  if (g_astro_screen.which_screen == ASTRO_VIEW_SYSTEM) {
    g_globe_gen_ready = 0;
    g_selected.loc.system = -1;
  }
  astro_draw_info_panel();
  *(byte *)(g_astro_button_a + 0x14) |= 4;
  astro_update_distance();
  astro_update_travel_time();
}

/** @brief Moves the grid cursor one cell up along x, wrapping (space grid 8 cells, sector grid 20); a button callback.
 *  Does nothing on the system view.
 *  @return -2 (handled).
 *  @note DOS VA 0x440d7, 127 bytes. */
int astro_cursor_next_x(void)
{
  if (g_astro_screen.which_screen == ASTRO_VIEW_SYSTEM)
    return -2;
  sound_play(g_astro_sound_b,sound_get_volume());
  if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
    g_astro_screen.space_cell.x++;
    if (g_astro_screen.space_cell.x >= 8)
      g_astro_screen.space_cell.x -= 8;
  }
  else {
    g_astro_screen.sector_cell.x++;
    if (g_astro_screen.sector_cell.x >= 0x14)
      g_astro_screen.sector_cell.x -= 0x14;
  }
  astro_cursor_moved();
  return -2;
}

/** @brief Moves the grid cursor one cell down along x, wrapping (space grid 8 cells, sector grid 20); a button callback.
 *  Does nothing on the system view.
 *  @return -2 (handled).
 *  @note DOS VA 0x44156, 127 bytes. */
int astro_cursor_prev_x(void)
{
  if (g_astro_screen.which_screen == ASTRO_VIEW_SYSTEM)
    return -2;
  sound_play(g_astro_sound_b,sound_get_volume());
  if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
    g_astro_screen.space_cell.x--;
    if (g_astro_screen.space_cell.x < 0)
      g_astro_screen.space_cell.x += 8;
  }
  else {
    g_astro_screen.sector_cell.x--;
    if (g_astro_screen.sector_cell.x < 0)
      g_astro_screen.sector_cell.x += 0x14;
  }
  astro_cursor_moved();
  return -2;
}

/** @brief Moves the grid cursor one cell up along y, wrapping (space grid 8 cells, sector grid 20); a button callback.
 *  Does nothing on the system view.
 *  @return -2 (handled).
 *  @note DOS VA 0x441d5, 127 bytes. */
int astro_cursor_next_y(void)
{
  if (g_astro_screen.which_screen == ASTRO_VIEW_SYSTEM)
    return -2;
  sound_play(g_astro_sound_b,sound_get_volume());
  if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
    g_astro_screen.space_cell.y++;
    if (g_astro_screen.space_cell.y >= 8)
      g_astro_screen.space_cell.y -= 8;
  }
  else {
    g_astro_screen.sector_cell.y++;
    if (g_astro_screen.sector_cell.y >= 0x14)
      g_astro_screen.sector_cell.y -= 0x14;
  }
  astro_cursor_moved();
  return -2;
}

/** @brief Moves the grid cursor one cell down along y, wrapping (space grid 8 cells, sector grid 20); a button callback.
 *  Does nothing on the system view.
 *  @return -2 (handled).
 *  @note DOS VA 0x44254, 127 bytes. */
int astro_cursor_prev_y(void)
{
  if (g_astro_screen.which_screen == ASTRO_VIEW_SYSTEM)
    return -2;
  sound_play(g_astro_sound_b,sound_get_volume());
  if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
    g_astro_screen.space_cell.y--;
    if (g_astro_screen.space_cell.y < 0)
      g_astro_screen.space_cell.y += 8;
  }
  else {
    g_astro_screen.sector_cell.y--;
    if (g_astro_screen.sector_cell.y < 0)
      g_astro_screen.sector_cell.y += 0x14;
  }
  astro_cursor_moved();
  return -2;
}

/** @brief Moves the grid cursor one cell up along z, wrapping (space grid 8 cells, sector grid 20); a button callback.
 *  Does nothing on the system view.
 *  @return -2 (handled).
 *  @note DOS VA 0x442d3, 127 bytes. */
int astro_cursor_next_z(void)
{
  if (g_astro_screen.which_screen == ASTRO_VIEW_SYSTEM)
    return -2;
  sound_play(g_astro_sound_b,sound_get_volume());
  if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
    g_astro_screen.space_cell.z++;
    if (g_astro_screen.space_cell.z >= 8)
      g_astro_screen.space_cell.z -= 8;
  }
  else {
    g_astro_screen.sector_cell.z++;
    if (g_astro_screen.sector_cell.z >= 0x14)
      g_astro_screen.sector_cell.z -= 0x14;
  }
  astro_cursor_moved();
  return -2;
}

/** @brief Moves the grid cursor one cell down along z, wrapping (space grid 8 cells, sector grid 20); a button callback.
 *  Does nothing on the system view.
 *  @return -2 (handled).
 *  @note DOS VA 0x44352, 127 bytes. */
int astro_cursor_prev_z(void)
{
  if (g_astro_screen.which_screen == ASTRO_VIEW_SYSTEM)
    return -2;
  sound_play(g_astro_sound_b,sound_get_volume());
  if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
    g_astro_screen.space_cell.z--;
    if (g_astro_screen.space_cell.z < 0)
      g_astro_screen.space_cell.z += 8;
  }
  else {
    g_astro_screen.sector_cell.z--;
    if (g_astro_screen.sector_cell.z < 0)
      g_astro_screen.sector_cell.z += 0x14;
  }
  astro_cursor_moved();
  return -2;
}

/** @brief Window callback: redraws the sector grid, the cursor cell and the ship's cell.
 *  @note DOS VA 0x443d1, 44 bytes. */
undefined4 astro_redraw_space_cells(void)

{
  astro_redraw_sector_grid();
  astro_draw_cursor_cell();
  astro_draw_ship_cell();
  return 0xffffffff;
}

/** @brief Click on the map. Space view: the clicked point (map origin (100, 90), 200x180 pixels) picks the 8x8 space
 *  cell, selects its sector, or the click box under the mouse; then the selection, distance, travel time and alignment
 *  are refreshed. Sector and system views: selects the click box under the mouse (on the system view only boxes that
 *  are not a body). Sets the redraw bit 4 of the window at DOS 0x2106a8.
 *  @return -1.
 *  @note [asm] DOS 0x443fd. */
long astro_map_clicked(int window,int item,void *data)
{
  WinEventRecord *ev = (WinEventRecord *)data;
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
      astromap_pos_clear(&g_selected);
      g_selected.loc.sector = universe_sector_index(g_astro_screen.space_cell.x,g_astro_screen.space_cell.y,g_astro_screen.space_cell.z);
      box = astro_box_at(ev->x,ev->y);
      if (box != -1)
        astromap_pos_copy(&g_selected,&g_astro_screen.boxes[box]);
      astro_selection_to_cursor();
      astro_selection_position();
      astro_update_distance();
      astro_update_travel_time();
      astro_draw_info_panel();
      *(byte *)(g_astro_button_a + 0x14) |= 4;
    }
    else {
      box = astro_box_at(ev->x,ev->y);
      if (box != -1) {
        if (g_astro_screen.which_screen == ASTRO_VIEW_SYSTEM) {
          if (g_astro_screen.boxes[box].loc.body == -1) {
            astromap_pos_copy(&g_selected,&g_astro_screen.boxes[box]);
            astro_selection_position();
          }
        }
        else {
          astromap_pos_copy(&g_selected,&g_astro_screen.boxes[box]);
          astro_selection_to_cursor();
          astro_selection_position();
        }
        astro_update_distance();
        astro_update_travel_time();
        astro_draw_info_panel();
        *(byte *)(g_astro_button_a + 0x14) |= 4;
      }
    }
  }
  return -1;
}

/** @brief Button callback of the first screen tab: ends the window loop with result 0.
 *  @note DOS VA 0x44607, 29 bytes. */
undefined4 astro_result_space(void)

{
  return 0;
}

/** @brief Button callback of the second screen tab: ends the window loop with result 5.
 *  @note DOS VA 0x44624, 29 bytes. */
undefined4 astro_result_sector(void)

{
  return 5;
}

/** @brief Button callback of the third screen tab: ends the window loop with result 9.
 *  @note DOS VA 0x44641, 29 bytes. */
undefined4 astro_result_system(void)

{
  return 9;
}

/** @brief Closes the course panel: hides engine.spr, deletes the two course windows (0x210678 with its button bar
 *  0x2106ac, and 0x21067c), shows the info panel again and redraws the panel area.
 *  @return -1.
 *  @note [asm] DOS 0x4465e. */
long astro_close_course_panel(int unused1,int unused2,int unused3)
{
  sprite_hide(g_engine_sprite);
  if (g_astro_panel_a != 0) {
    delete (NewwinsWindow *)g_astro_panel_a;
    g_astro_panel_a = 0;
    g_astro_flag_ac = 0;
  }
  if (g_astro_panel_b != 0) {
    delete (NewwinsWindow *)g_astro_panel_b;
    g_astro_panel_b = 0;
  }
  g_astro_screen.which_panel = 0;
  screen_draw_image(0x180,0x18,*(undefined4 *)(DAT_00210668 + 0x114));
  cpputils_fill_rect(0x187,0x5b,0x27d,0x168,0x80);
  screen_mark_dirty(0x168,0x17,0x27d,0x168);
  astro_draw_info_panel();
  return -1;
}

/** @brief Shows the sensor entry of the place loc in window, or, when loc is the place at DOS 0x210310 (set by the
 *  caller to suppress one entry), clears that place instead.  kind is passed on as a signed char.  Frees the sprite at
 *  0x210334 afterwards.
 *  @note [asm] DOS 0x44776. */
void astro_sensor_entry(AstroLocation *loc,int kind,void *window)
{
  if (g_skip_loc.sector == loc->sector && g_skip_loc.system == loc->system && g_skip_loc.planet == loc->planet
      && g_skip_loc.moon == loc->moon && g_skip_loc.station == loc->station && g_skip_loc.body == loc->body) {
    g_skip_loc.sector = -1;
    g_skip_loc.system = -1;
    g_skip_loc.planet = -1;
    g_skip_loc.moon = -1;
    g_skip_loc.station = -1;
    g_skip_loc.body = -1;
  }
  else {
    sensor_add_entry(window,g_bridge_flag_334,0,astro_get_record_text(&g_viewscr_record),loc,(signed char)kind);
    if (g_bridge_flag_334 != 0) {
      mem_free(g_bridge_flag_334,"..\\astro\\astro.cpp",0x674);
      g_bridge_flag_334 = 0;
    }
  }
}

#define g_ast_stat (*(int **)&g_ast_stat)
#ifndef HAVE_BLK_8
#define HAVE_BLK_8 1
struct BLK_8 { unsigned long d[2]; };
#endif
#ifndef HAVE_BLK_c
#define HAVE_BLK_c 1
struct BLK_c { unsigned long d[3]; };
#endif
/** @brief Sets course for the place selected on the astrogation screen (g_selected): works out its name (g_course_name),
 *  the system-level position (route.a) and the position inside the system (route.b), builds the course record
 *  (AstroCourse, when under way or for a body) and shows the place's description; then fills the journey in
 *  ast_stat (origin = here, destination, start time, duration in days with the warp/impulse minimum, straight-line
 *  distance), starts moving, adds the sensor entry and records the destination place, kind and name.
 *  Kinds: -1 a point in open space, 0x20 a system (0x21 planet, 0x22 moon, 0x83/0x84 its station),
 *  0x80 a station in open space, 0x40 a body (asteroid field, nebula...).
 *  @param under_way the ship is already moving (astro_engage): then the course record is handed to astro_set_record_text and
 *         encountr_schedule_route_triggers.
 *  @note [asm] DOS 0x44880. The parameter must be `signed char`: as `undefined4` (cast at each use) Watcom size-sorts
 *  the frame instead of allocating each local as it is declared. */
void astro_plot_course(signed char under_way)
{
  AstroCourse *course = 0;
  AstroCoordPair route;
  AstroCoordPair pair2;
  AstroCoordPair pair3;

  route.set(0,0,0,0,0,0);
  screen_save_text_state();
  screen_select_font(2);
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
      if ((unsigned char)kind != 0xff && ((bool)(kind & 0x20))) {
        system = &sector->systems[g_selected.loc.system];
        kind = astro_place_kind(&g_selected.loc);
        if (kind != -1) {
          universe_gen_planets(system,g_selected.loc.sector);
          planet = &system->planets[g_selected.loc.planet];
          if (kind == 0x21) {
            strcpy(g_course_name,(char *)universe_planet_name(planet));
            from = system->pos;
            to = planet->pos;
            route.a[0] = from.x;
            route.a[1] = from.y;
            route.a[2] = from.z;
            route.b[0] = to.z;
            route.b[1] = to.y;
            route.b[2] = to.x;
            course = new (ASTRO_FILE,0x6b9) AstroCourse((char *)universe_planet_name(planet),from,to,0,-1,g_selected.loc.sector,0x21,
                                                      g_selected.loc.system,g_selected.loc.planet,
                                                      ((unsigned short)(g_body_states[system->id] & 8)) ? (signed char)1 : (signed char)0,astro_course_default_flag());
            universe_describe_planet(sector,system,planet,0,0xd,0xdf,0x14);
            g_bridge_flag_334 = (undefined4)util_strdup(g_universe_text_buf);
            universe_free_text(planet);
          }
          else if (kind == 0x22) {
            AstroMoon *moon = &planet->moons[g_selected.loc.moon];
            from = system->pos;
            to = moon->pos;
            route.a[0] = from.x;
            route.a[1] = from.y;
            route.a[2] = from.z;
            route.b[0] = to.z;
            route.b[1] = to.y;
            route.b[2] = to.x;
            strcpy(g_course_name,(char *)universe_moon_name(moon));
            course = new (ASTRO_FILE,0x6d2) AstroCourse((char *)universe_moon_name(moon),from,to,0,-1,g_selected.loc.sector,0x22,
                                                      g_selected.loc.system,g_selected.loc.planet,
                                                      moon->flags & 2,astro_course_default_flag());
            universe_describe_moon(moon,0xd,0xdf,0x14);
            g_bridge_flag_334 = (undefined4)util_strdup(g_universe_text_buf);
            universe_free_text(moon);
          }
          else if (kind == 0x83 || kind == 0x84) {
            AstroStation *station = system->station;
            if (station == 0) {
              sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
            }
            from = system->pos;
            to = station->pos;
            route.a[0] = from.x;
            route.a[1] = from.y;
            route.a[2] = from.z;
            route.b[0] = to.z;
            route.b[1] = to.y;
            route.b[2] = to.x;
            strcpy(g_course_name,station->name);
            course = new (ASTRO_FILE,0x6ef) AstroCourse(station->name,from,to,0,-1,g_selected.loc.sector,kind,
                                                      g_selected.loc.system,g_selected.loc.planet,1,astro_course_default_flag());
            universe_describe_station((AstroStation *)&station,0xd,0xdf,0x14,system);  /* [asm] 0x44e57: the original passes the address of its local, not the station */
            g_bridge_flag_334 = (undefined4)util_strdup(g_universe_text_buf);
            universe_free_text(station);
          }
          universe_free_planets(system);
        }
        else {
          from = system->pos;
          to.x = to.y = to.z = 0;
          route.a[0] = from.x;
          route.a[1] = from.y;
          route.a[2] = from.z;
          route.b[0] = to.z;
          route.b[1] = to.y;
          route.b[2] = to.x;
          strcpy(g_course_name,(char *)universe_system_name(system));
          course = new (ASTRO_FILE,0x70a) AstroCourse((char *)universe_system_name(system),from,to,0,-1,g_selected.loc.sector,0x20,
                                                    g_selected.loc.system,-1,
                                                    ((unsigned short)(g_body_states[system->id] & 1) == (unsigned short)1) ? (signed char)1 : (signed char)0,astro_course_default_flag());
          universe_system_text(system,g_selected.loc.sector,0xd,0xdf,0x14);
          g_bridge_flag_334 = (undefined4)util_strdup(g_universe_text_buf);
          universe_free_text(system);
        }
      }
      else if ((unsigned char)kind != 0xff && (char)(kind & 0x90) == (char)0x80) {
        AstroStation *station = &sector->stations[g_selected.loc.station];
        strcpy(g_course_name,station->name);
        from = station->pos;
        to.x = to.y = to.z = 0;
        route.a[0] = from.x;
        route.a[1] = from.y;
        route.a[2] = from.z;
        route.b[0] = to.z;
        route.b[1] = to.y;
        route.b[2] = to.x;
        course = new (ASTRO_FILE,0x725) AstroCourse(station->name,from,to,0,-1,g_selected.loc.sector,kind,
                                                  g_selected.loc.station,-1,1,astro_course_default_flag());
      }
      else if ((unsigned char)kind != 0xff && ((bool)(kind & 0x40))) {
        AstroBody *body = &sector->bodies[g_selected.loc.body];
        if (body == 0) {
          sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
        }
        from = body->pos;
        to.x = to.y = to.z = 0;
        route.a[0] = from.x;
        route.a[1] = from.y;
        route.a[2] = from.z;
        route.b[0] = to.z;
        route.b[1] = to.y;
        route.b[2] = to.x;
        if (((unsigned short)(g_body_states[body->id] & 1) == (unsigned short)1) ? 1 : 0) {
          strcpy(g_course_name,body->name);
        }
        else {
          strcpy(g_course_name,astro_sector_name(g_selected.loc.sector));
        }
        course = new (ASTRO_FILE,0x73d) AstroCourse(g_course_name,from,to,body->unknown_24,-1,g_selected.loc.sector,kind,
                                                  g_selected.loc.body,-1,
                                                  ((unsigned short)(g_body_states[body->id] & 1) == (unsigned short)1) ? (signed char)1 : (signed char)0,astro_course_default_flag());
        universe_describe_phenomenon(body,0xd,0xdf,0x14);
        g_bridge_flag_334 = (undefined4)util_strdup(g_universe_text_buf);
        universe_free_text(body);
      }
    }
    else {
      from.x = g_astro_screen.space_cell.x * 0x14 + g_astro_screen.sector_cell.x;
      from.y = g_astro_screen.space_cell.y * 0x14 + g_astro_screen.sector_cell.y;
      from.z = g_astro_screen.space_cell.z * 0x14 + g_astro_screen.sector_cell.z;
      to.x = to.y = to.z = 0;
      route.a[0] = from.x;
      route.a[1] = from.y;
      route.a[2] = from.z;
      route.b[0] = to.z;
      route.b[1] = to.y;
      route.b[2] = to.x;
      strcpy(g_course_name,astro_sector_name(g_selected.loc.sector));
      if (under_way) {
        course = new (ASTRO_FILE,0x75b) AstroCourse(0,from,to,0,-1,g_selected.loc.sector,-1,-1,-1,0,astro_course_default_flag());
      }
    }
    if (under_way) {
      astro_set_record_text(&g_viewscr_record,course);
      encountr_schedule_route_triggers(&g_ast->current_space,course,g_sectors,g_astro_screen.warp);
    }
    (*g_ast).origin_space = g_ast->current_space;
  }
  g_ast->destination_space.x = route.a[0];
  g_ast->destination_space.y = route.a[1];
  g_ast->destination_space.z = route.a[2];
  {
    g_ast->destination_system.z = route.b[0];
    g_ast->destination_system.y = route.b[1];
    g_ast->destination_system.x = route.b[2];
    g_ast->journey_start = g_game_clock;
    days = g_astro_screen.distance_parts[0] * 360.0;
    days += g_astro_screen.distance_parts[1] * 30.0;
    days += g_astro_screen.distance_parts[2];
    days += g_astro_screen.distance_parts[3] / 24.0;
    days += g_astro_screen.distance_parts[4] / 1440.0;
    days += g_astro_screen.distance_parts[5] / 86400.0;
    switch ((unsigned char)g_astro_screen.speed_mode) {
      case 0:
        if (days < 25.0) {
          days = 25.0;
        }
        break;
      case 1:
        if (days < 8.5) {
          days = 8.5;
        }
        break;
    }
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
    g_course_sector = g_selected.loc.sector;
    screen_restore_text_state();
  }
}
#undef g_ast_stat

/** @brief Switch callback: event value 0 stops the ship animation (impulse), anything else starts it (warp); updates distance and travel time.
 *  @note DOS VA 0x45952, 209 bytes. */
undefined4 astro_toggle_warp_impulse(undefined4 param_1,int param_2,undefined4 param_3)

{
  undefined4 local_18;
  undefined4 local_14;
  
  if (*(int *)(param_2 + 0xc) == 0) {
    sprite_set_animation(DAT_00210674,0);
    g_astro_moving = 0;
    local_18 = *(undefined4 *)(DAT_00210668 + 0x11c);
    local_14 = *(undefined4 *)(DAT_00210668 + 0x120);
    newwins_button_swap_images(g_astro_flag_ac,&local_18,&local_14,0);
  }
  else {
    sprite_set_animation(DAT_00210674,2);
    g_astro_moving = 1;
    local_18 = *(undefined4 *)(DAT_00210668 + 0x124);
    local_14 = *(undefined4 *)(DAT_00210668 + 0x128);
    newwins_button_swap_images(g_astro_flag_ac,&local_18,&local_14,0);
  }
  *(byte *)(g_astro_flag_ac + 0x14) |= 4;
  astro_update_distance();
  astro_update_travel_time();
  return 0xffffffff;
}

extern char * PTR_s_fe090055_vac_00159dd4;
extern char * PTR_s_fe090057_vac_00159dd8;
extern char * PTR_s_fe090058_vac_00159ddc;
extern char * PTR_s_fe090059_vac_00159de0;
extern char * PTR_s_fe09005a_vac_00159de4;
extern char * PTR_s_fe09005b_vac_00159de8;
extern char * PTR_s_fe090064_vac_00159e0c;
extern char * PTR_s_fe090065_vac_00159e10;
extern char * PTR_s_fe090068_vac_00159e14;
extern char * PTR_s_fe090069_vac_00159e18;
/** The display panel's voice lines, an (on, off) pair per allegiance filter button (DOS 0x159de4). */
#define g_filter_voices (&PTR_s_fe09005a_vac_00159de4)
/** @brief Rebuilds the click boxes of the showing view after a display filter changed. */
#define ASTRO_REBUILD_BOXES() \
    if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) \
      astro_build_space_boxes(); \
    else if (g_astro_screen.which_screen == ASTRO_VIEW_SECTOR) \
      astro_build_sector_boxes(); \
    else if (g_astro_screen.which_screen == ASTRO_VIEW_SYSTEM) \
      astro_build_system_boxes();
/** @brief The display panel's buttons: 0 grid and 1 "systems" (show_features bits 2 and 1), 2-6 the allegiance filters
 *  (show_systems bit item-2), 7 and 8 show_features bits 4 and 8.  Toggles the bit, rebuilds the view's click boxes (not for
 *  0 and 1), lights or clears the button (colour 0x90 or 0xac) and speaks its on or off line.  Marks the panel and the map
 *  for redraw.
 *  @return -1.
 *  @note [asm] DOS 0x45a23. */
long astro_display_clicked(WindowHead *window,WinEventRecord *ev)
{
  int y;
  unsigned n;

  switch ((unsigned long)ev->x) {
  case 0:
    g_astro_screen.show_features ^= 2;
    if ((int)g_astro_screen.show_features & 2) {
      cpputils_fill_rect(0x18e,0x66,0x208,0x78,0x90);
      voice_play(PTR_s_fe090055_vac_00159dd4,0);
    }
    else {
      cpputils_fill_rect(0x18e,0x66,0x208,0x78,0xac);
      voice_play(PTR_s_fe090057_vac_00159dd8,0);
    }
    screen_mark_dirty(0x18e,0x66,0x208,0x78);
    break;
  case 1:
    g_astro_screen.show_features ^= 1;
    if ((int)g_astro_screen.show_features & 1) {
      cpputils_fill_rect(0x18e,0x7e,0x208,0x90,0x90);
      voice_play(PTR_s_fe090058_vac_00159ddc,0);
    }
    else {
      cpputils_fill_rect(0x18e,0x7e,0x208,0x90,0xac);
      voice_play(PTR_s_fe090059_vac_00159de0,0);
    }
    screen_mark_dirty(0x18e,0x7e,0x208,0x90);
    break;
  case 2:
  case 3:
  case 4:
  case 5:
  case 6:
    n = ev->x - 2;
    g_astro_screen.show_systems ^= 1 << n;
    ASTRO_REBUILD_BOXES();
    y = n * 0x18 + 0xa9;
    if ((int)g_astro_screen.show_systems & 1 << n) {
      cpputils_fill_rect(0x1a7,y,0x208,y + 0x12,0x90);
      voice_play(g_filter_voices[n * 2],0);
    }
    else {
      cpputils_fill_rect(0x1a7,y,0x208,y + 0x12,0xac);
      voice_play(g_filter_voices[n * 2 + 1],0);
    }
    screen_mark_dirty(0x1a7,y,0x208,y + 0x12);
    break;
  case 7:
    g_astro_screen.show_features ^= 4;
    ASTRO_REBUILD_BOXES();
    if ((int)g_astro_screen.show_features & 4) {
      cpputils_fill_rect(0x1a7,0x134,0x208,0x146,0x90);
      voice_play(PTR_s_fe090064_vac_00159e0c,0);
    }
    else {
      cpputils_fill_rect(0x1a7,0x134,0x208,0x146,0xac);
      voice_play(PTR_s_fe090065_vac_00159e10,0);
    }
    screen_mark_dirty(0x1a7,0x134,0x208,0x146);
    break;
  case 8:
    g_astro_screen.show_features ^= 8;
    ASTRO_REBUILD_BOXES();
    if ((int)g_astro_screen.show_features & 8) {
      cpputils_fill_rect(0x1a7,0x14c,0x208,0x15e,0x90);
      voice_play(PTR_s_fe090068_vac_00159e14,0);
    }
    else {
      cpputils_fill_rect(0x1a7,0x14c,0x208,0x15e,0xac);
      voice_play(PTR_s_fe090069_vac_00159e18,0);
    }
    screen_mark_dirty(0x1a7,0x14c,0x208,0x15e);
    break;
  }
  window->flags |= 4;
  ((WindowHead *)g_astro_button_a)->flags |= 4;
  return -1;
}

/** @brief Draws the speed readout: the warp factor ("%.1f" of warp / 100) at x 0x1a9, or the impulse percentage ("%d%%" of
 *  impulse * 10) at x 0x242.
 *  @note [asm] DOS 0x45e3d. */
void astro_draw_speed(void)
{
  char text[20];
  int x;

  screen_save_text_state();
  screen_select_font(4);
  if (g_astro_screen.speed_mode == 0) {
    x = 0x1a9;
    crt_sprintf(text,"%.1f",g_astro_screen.warp / 100.0);
  }
  else {
    x = 0x242;
    crt_sprintf(text,"%d%%",g_astro_screen.impulse * 10);
  }
  cpputils_fill_rect(x,0x61,x + 0x23,0x73,0x80);
  screen_mark_dirty(x,0x61,x + 0x23,0x73);
  screen_draw_text(x,0x61,text);
  screen_restore_text_state();
}

/** @brief Window callback: draws the speed readout.
 *  @note DOS VA 0x45f03, 34 bytes. */
undefined4 astro_speed_window_draw(void)

{
  astro_draw_speed();
  return 0xffffffff;
}

/** @brief The speed up button (held down): repeats with an accelerating delay (from 100 clock units down to
 *  24, restarting after a pause of 120); each step adds 0.1 warp or 10% impulse (0.3 / 30% once at full
 *  speed), up to warp 9.9 or 100%, where this button is marked at its limit; the other button is
 *  unmarked.  Then the travel time is recomputed.
 *  @return -4.
 *  @note [asm] DOS 0x45f25. */
long astro_speed_up(void)
{
  if (g_speed_click + 0x78 < (long)g_game_clock) {
    g_speed_delay = 100;
  }
  if (g_speed_click + g_speed_delay > (long)g_game_clock) {
    return -4;
  }
  g_speed_delay -= g_speed_delay / 5;
  if (g_speed_delay < 0x18) {
    g_speed_delay = 0x18;
  }
  g_speed_click = g_game_clock;
  sound_play(g_astro_sound_b,sound_get_volume());
  if (g_astro_screen.speed_mode == 0) {
    if (g_speed_delay == 0x18) {
      g_astro_screen.warp += 0x1e;
    }
    else {
      g_astro_screen.warp += 10;
    }
    if (g_astro_screen.warp >= 0x3de) {
      g_astro_screen.warp = 0x3de;
      *(byte *)(g_astro_flag_ac + 0x15) |= 0x10;
    }
  }
  else {
    if (g_speed_delay == 0x18) {
      g_astro_screen.impulse += 3;
    }
    else {
      g_astro_screen.impulse++;
    }
    if (g_astro_screen.impulse >= 10) {
      g_astro_screen.impulse = 10;
      *(byte *)(g_astro_flag_ac + 0x15) |= 0x10;
    }
  }
  if ((bool)(*(byte *)(g_astro_speed_button + 0x15) & 0x10)) {
    *(byte *)(g_astro_speed_button + 0x15) &= 0xef;
  }
  astro_update_travel_time();
  return -4;
}

/** @brief The speed down button (held down): repeats with an accelerating delay (from 100 clock units down to
 *  24, restarting after a pause of 120); each step subtracts 0.1 warp or 10% impulse (0.3 / 30% once at full
 *  speed), down to warp 1 or 10%, where this button is marked at its limit; the other button is
 *  unmarked.  Then the travel time is recomputed.
 *  @return -4.
 *  @note [asm] DOS 0x4605a. */
long astro_speed_down(void)
{
  if (g_speed_click + 0x78 < (long)g_game_clock) {
    g_speed_delay = 100;
  }
  if (g_speed_click + g_speed_delay > (long)g_game_clock) {
    return -4;
  }
  g_speed_delay -= g_speed_delay / 5;
  if (g_speed_delay < 0x18) {
    g_speed_delay = 0x18;
  }
  g_speed_click = g_game_clock;
  sound_play(g_astro_sound_b,sound_get_volume());
  if (g_astro_screen.speed_mode == 0) {
    if (g_speed_delay == 0x18) {
      g_astro_screen.warp -= 0x1e;
    }
    else {
      g_astro_screen.warp -= 10;
    }
    if (g_astro_screen.warp <= 100) {
      g_astro_screen.warp = 100;
      *(byte *)(g_astro_speed_button + 0x15) |= 0x10;
    }
  }
  else {
    if (g_speed_delay == 0x18) {
      g_astro_screen.impulse -= 3;
    }
    else {
      g_astro_screen.impulse--;
    }
    if (g_astro_screen.impulse <= 1) {
      g_astro_screen.impulse = 1;
      *(byte *)(g_astro_speed_button + 0x15) |= 0x10;
    }
  }
  if ((bool)(*(byte *)(g_astro_flag_ac + 0x15) & 0x10)) {
    *(byte *)(g_astro_flag_ac + 0x15) &= 0xef;
  }
  astro_update_travel_time();
  return -4;
}

extern char * PTR_s_cm_258_vac_00159e64;
extern char * PTR_s_fe090090_vac_00159e44;
extern char * PTR_s_fe090092_vac_00159e4c;
extern char * PTR_s_fe0900c2_vac_00159e60;
/** @brief Whether the ship can engage: not with no distance to travel (a click sound); at warp not beyond the maximum
 *  warp (the speed is lowered to it, with the voice fe090090.vac, or cm_258.vac when the maximum is warp 1); at impulse
 *  not further than 512000 km (fe090092.vac, or fe0900c2.vac when the maximum is warp 1).
 *  @return 1 to go ahead, else 0.
 *  @note [asm] DOS 0x4618c. */
char astro_can_engage(void)
{
  char warp_ok;

  if (g_astro_screen.distance_km == 0.0) {
    sound_play(g_astro_sound_c,sound_get_volume());
    return 0;
  }
  astro_update_max_warp();
  if (g_max_warp == 100) {
    warp_ok = 0;
  }
  else {
    warp_ok = 1;
  }
  if (g_astro_screen.speed_mode == 0) {
    if (g_astro_screen.warp > g_max_warp || !warp_ok) {
      g_astro_screen.warp = g_max_warp;
      *(byte *)(g_astro_flag_ac + 0x14) |= 4;
      *(byte *)(g_astro_flag_ac + 0x15) &= 0xef;
      if (warp_ok) {
        voice_play(PTR_s_fe090090_vac_00159e44,1);
      }
      else {
        voice_play(PTR_s_cm_258_vac_00159e64,1);
      }
      return 0;
    }
    return 1;
  }
  else if (g_astro_screen.distance_km > 512000.0) {
    if (warp_ok) {
      voice_play(PTR_s_fe090092_vac_00159e4c,1);
    }
    else {
      voice_play(PTR_s_fe0900c2_vac_00159e60,1);
    }
    return 0;
  }
  else {
    return 1;
  }
}

#define g_ast_stat (*(int **)&g_ast_stat)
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
    double km = distance * 87600000.0;
    g_astro_screen.distance_km = km;
    g_astro_screen.distance = distance;
    astro_update_travel_time();
    float days = g_astro_screen.distance_parts[0] * 360.0;
    days = days + g_astro_screen.distance_parts[1] * 30.0;
    days += g_astro_screen.distance_parts[2];
    days = days + g_astro_screen.distance_parts[3] / 24.0;
    days = days + g_astro_screen.distance_parts[4] / 1440.0;
    days += g_astro_screen.distance_parts[5] / 86400.0;
    switch ((unsigned char)g_astro_screen.speed_mode) {
      case 0:
        if (days < 25.0) {
          days = 25.0;
        }
        break;
      case 1:
        if (days < 8.5) {
          days = 8.5;
        }
        break;
    }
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
#undef g_ast_stat

extern char * PTR_s_Gas_supergiant_within_its_star_s_00159ea4;
extern char * PTR_s_fe000287_vac_00159e48;
extern char * PTR_s_warpout1_fvf_00159ea8;
/** @brief Button callback of ENGAGE: starts the journey, or stops it when the ship is moving. */
undefined4 astro_engage_pressed(int button,undefined4 param_2,undefined4 param_3)
{
  float distance;

  if ((*(float *)&g_astro_dest_flags) != 0.0f || g_astro_dest_valid != 0) {
    sound_play(g_astro_sound_a,sound_get_volume());
  }
  else {
    sound_play(g_astro_sound_c,sound_get_volume());
  }
  memcpy((void *)(g_ast_stat + 0xbc),(void *)astro_get_embedded_record(&g_globe_gen_params),0x180);
  if (*(char *)(g_ast_stat + 0xc) != '\0') {
    if (astro_engage(1)) {
      voice_play(PTR_s_fe000287_vac_00159e48,1);
      return 0x100;
    }
    return 0xffffffff;
  }
  if (*(int *)((char *)&DAT_00210255 + 1) >> 0x18 == 1) {
    screen_draw_image(*(int *)(button + 0x1e) >> 0x10,*(int *)(button + 0x20) >> 0x10,*(undefined4 *)(DAT_00210668 + 0x118));
    screen_mark_dirty(*(int *)(button + 0x1e) >> 0x10,*(int *)(button + 0x20) >> 0x10,*(int *)(button + 0x22) >> 0x10,
                                *(int *)(button + 0x24) >> 0x10);
    screen_update_frame();
  }
  if (!astro_can_engage()) {
    return 0xffffffff;
  }
  astro_plot_course(1);
  distance = sqrt((*(int *)(g_ast_stat + 0x14) - *(int *)(g_ast_stat + 0x2c)) * (*(int *)(g_ast_stat + 0x14) - *(int *)(g_ast_stat + 0x2c)) + (*(int *)(g_ast_stat + 0x18) - *(int *)(g_ast_stat + 0x30)) * (*(int *)(g_ast_stat + 0x18) - *(int *)(g_ast_stat + 0x30)) + (*(int *)(g_ast_stat + 0x1c) - *(int *)(g_ast_stat + 0x34)) * (*(int *)(g_ast_stat + 0x1c) - *(int *)(g_ast_stat + 0x34)));
  if (distance > *(double *)&g_astro_min_distance) {
    g_viewscr_trigger_arg = 0xffffffff;
  }
  voice_play(PTR_s_fe000287_vac_00159e48,1);
  if (*(signed char *)&g_astro_moving == 0) {
    int clock;

    sounds_fade(2,3);
    if (g_astro_flag_6c && *(int *)&g_movie_pick_range >> 0x18 == 5) {
      g_astro_flag_6c = 0;
    }
    sounds_load_ambient_track((char *)(&g_astro_ambient_track),0,0,0x3fff);
    clock = *(int *)&g_game_clock;
    if (g_astro_flag_6c || ((char *)&g_movie_pick_range)[3] == '\0') {
      g_astro_flag_6c = 0;
      ++((signed char *)&g_movie_pick_range)[3];
      movie_play((&PTR_s_Gas_supergiant_within_its_star_s_00159ea4)[*(int *)&g_movie_pick_range >> 0x18]);
    }
    else {
      movie_play((&PTR_s_warpout1_fvf_00159ea8)[((int)crt_rand() >> 3) % (*(int *)&g_movie_pick_range >> 0x18)]);
    }
    *(int *)&g_game_clock = clock;
  }
  return 0x100;
}

/** @brief Button callback: plays the click and stops the ship when it is moving.
 *  @note DOS VA 0x46847, 71 bytes. */
undefined4 astro_stop_pressed(void)

{
  
  sound_play(g_astro_sound_a,sound_get_volume());
  if (*(signed char *)(g_ast_stat + 0xc) != (signed char)'\0') {
    astro_set_moving(0);
  }
  return 0xffffffff;
}

/** @brief The COURSE tab's window callback: on first use builds the course panel (its container window, the warp and
 *  impulse mode buttons, the speed up/down buttons, and two more buttons, the last disabled while the ship is not
 *  moving), makes the course panel current, closes the display panel, hides the engine sprite and reselects the
 *  current speed mode.
 *  @note [asm] DOS 0x4688e. */
long astro_open_course_panel(WindowHead *window,WinEventRecord *ev,long arg)
{
  NewwinsWindow *mode;
  WinHandler handler;

  if (g_astro_panel_a == 0) {
    g_astro_panel_a = (long)new (ASTRO_FILE,0x9ce) NewwinsWindow(&g_main_window,0,0,1,1,0);
    mode = new (ASTRO_FILE,0x9d0) NewwinsWindow((void *)g_astro_panel_a,0x18b,0x5d,0x1dd,0x99,0);
    handler.event = WIN_PRESS;
    handler.arg = 0;
    handler.callback = (void *)astro_toggle_warp_impulse;
    newwins_add_item(mode,&handler);
    mode = new (ASTRO_FILE,0x9d3) NewwinsWindow((void *)g_astro_panel_a,0x228,0x5d,0x27d,0x99,0);
    handler.event = WIN_PRESS;
    handler.arg = 1;
    handler.callback = (void *)astro_toggle_warp_impulse;
    newwins_add_item(mode,&handler);
    g_astro_flag_ac = (long)new (ASTRO_FILE,0x9d6) NewwinsButton((void *)g_astro_panel_a,0x1de,0x5d,0x21d,0x78,
        g_astro_screen.speed_mode == 0 ? g_astro_images[0x47] : g_astro_images[0x49],
        g_astro_screen.speed_mode == 0 ? g_astro_images[0x48] : g_astro_images[0x4a],
        g_astro_screen.speed_mode == 0 ? g_astro_images[0x47] : g_astro_images[0x49],
        (void *)astro_speed_up);
    ((NewwinsButton *)g_astro_flag_ac)->flags |= 4;
    handler.event = WIN_DRAW;
    handler.arg = 0;
    handler.callback = (void *)astro_speed_window_draw;
    newwins_add_item(g_astro_flag_ac,&handler);
    g_astro_speed_button = (long)new (ASTRO_FILE,0x9df) NewwinsButton((void *)g_astro_panel_a,0x1de,0x79,0x21d,0x96,
        g_astro_images[0x4b],g_astro_images[0x4c],g_astro_images[0x4b],(void *)astro_speed_down);
    g_astro_course_window = (long)new (ASTRO_FILE,0x9e5) NewwinsButton((void *)g_astro_panel_a,0x188,0xa1,0x27c,0xbc,
        g_astro_images[0x54],g_astro_images[0x46],g_astro_images[0x54],(void *)astro_engage_pressed);
    g_astro_engage_button = (long)new (ASTRO_FILE,0x9eb) NewwinsButton((void *)g_astro_panel_a,0x188,0xbd,0x27c,0xd8,
        g_astro_images[0x55],g_astro_images[0x56],g_astro_images[0x55],(void *)astro_stop_pressed);
    if (!g_ast->moving)
      ((NewwinsButton *)g_astro_engage_button)->flags |= 0x1004;
  }
  g_astro_screen.which_panel = 1;
  if (g_astro_panel_b != 0) {
    delete (NewwinsWindow *)g_astro_panel_b;
    g_astro_panel_b = 0;
  }
  newwins_sprite_show(g_engine_sprite);
  handler.arg = g_astro_screen.speed_mode == 0 ? 0 : 1;
  astro_toggle_warp_impulse((undefined4)mode,(int)&handler,arg);
  return -1;
}

extern char * PTR_s_FEDERATION_00159d94;
extern char * PTR_s_GRID_00159d90;
extern char * PTR_s_INHABITED_00159da8;
extern char * PTR_s_NEBULA_00159da0;
extern char * PTR_s_NEUTRAL_00159d9c;
extern char * PTR_s_NONALIGNED_00159da4;
extern char * PTR_s_ROMULAN_00159d98;
extern char * PTR_s_STARBASES_00159dac;
extern char * PTR_s_STARS_00159d8c;
int display_delete_window(int *window); /* DOS 0x279d0 */

// The DOS allocator returns storage separately from the window constructor result.
/** @brief The DISPLAY tab's window callback: closes the course panel, builds the display panel's nine filter windows on
 *  first use (each calls astro_display_clicked with its filter number), makes the display panel current and draws it:
 *  the two panel frames, the filter names, and each filter's box lit (0x90) when its bit is set, else dim (0xac).
 *  @note [asm] DOS 0x46d4d. */
long astro_open_display_panel(WindowHead *window,WinEventRecord *ev,long arg)
{
  NewwinsWindow *filter;
  WinHandler handler;
  int feature;
  int y;

  if (g_astro_panel_a != 0) {
    delete (NewwinsWindow *)g_astro_panel_a;
    g_astro_panel_a = 0;
    g_astro_flag_ac = 0;
    g_astro_course_window = 0;
    sprite_hide(g_engine_sprite);
  }
  if (g_astro_panel_b == 0) {
    g_astro_panel_b = (long)new (ASTRO_FILE,0xa14) NewwinsWindow(&g_main_window,0,0,1,1,0);
    filter = new (ASTRO_FILE,0xa16) NewwinsWindow((void *)g_astro_panel_b,0x18e,0x66,0x209,0x79,0);
    handler.event = WIN_PRESS;
    handler.arg = 0;
    handler.callback = (void *)astro_display_clicked;
    newwins_add_item(filter,&handler);
    filter = new (ASTRO_FILE,0xa19) NewwinsWindow((void *)g_astro_panel_b,0x18e,0x7e,0x209,0x91,0);
    handler.event = WIN_PRESS;
    handler.arg = 1;
    handler.callback = (void *)astro_display_clicked;
    newwins_add_item(filter,&handler);
    filter = new (ASTRO_FILE,0xa1c) NewwinsWindow((void *)g_astro_panel_b,0x1a7,0xa9,0x209,0xbc,0);
    handler.event = WIN_PRESS;
    handler.arg = 2;
    handler.callback = (void *)astro_display_clicked;
    newwins_add_item(filter,&handler);
    filter = new (ASTRO_FILE,0xa1f) NewwinsWindow((void *)g_astro_panel_b,0x1a7,0xc1,0x209,0xd4,0);
    handler.event = WIN_PRESS;
    handler.arg = 3;
    handler.callback = (void *)astro_display_clicked;
    newwins_add_item(filter,&handler);
    filter = new (ASTRO_FILE,0xa22) NewwinsWindow((void *)g_astro_panel_b,0x1a7,0xd9,0x209,0xec,0);
    handler.event = WIN_PRESS;
    handler.arg = 4;
    handler.callback = (void *)astro_display_clicked;
    newwins_add_item(filter,&handler);
    filter = new (ASTRO_FILE,0xa25) NewwinsWindow((void *)g_astro_panel_b,0x1a7,0xf1,0x209,0x104,0);
    handler.event = WIN_PRESS;
    handler.arg = 5;
    handler.callback = (void *)astro_display_clicked;
    newwins_add_item(filter,&handler);
    filter = new (ASTRO_FILE,0xa28) NewwinsWindow((void *)g_astro_panel_b,0x1a7,0x109,0x209,0x12f,0);
    handler.event = WIN_PRESS;
    handler.arg = 6;
    handler.callback = (void *)astro_display_clicked;
    newwins_add_item(filter,&handler);
    filter = new (ASTRO_FILE,0xa2b) NewwinsWindow((void *)g_astro_panel_b,0x18e,0x134,0x209,0x147,0);
    handler.event = WIN_PRESS;
    handler.arg = 7;
    handler.callback = (void *)astro_display_clicked;
    newwins_add_item(filter,&handler);
    filter = new (ASTRO_FILE,0xa2e) NewwinsWindow((void *)g_astro_panel_b,0x18e,0x14c,0x209,0x15f,0);
    handler.event = WIN_PRESS;
    handler.arg = 8;
    handler.callback = (void *)astro_display_clicked;
    newwins_add_item(filter,&handler);
  }
  g_astro_screen.which_panel = 2;
  screen_save_text_state();
  screen_select_font(4);
  screen_draw_image(0x185,0x1c,g_astro_images[0x4d]);
  screen_draw_image(0x185,0xa4,g_astro_images[0x4e]);
  screen_draw_text(0x210,0x66,PTR_s_STARS_00159d8c);
  screen_draw_text(0x210,0x7e,PTR_s_GRID_00159d90);
  screen_draw_text(0x210,0xa9,PTR_s_FEDERATION_00159d94);
  screen_draw_text(0x210,0xc1,PTR_s_ROMULAN_00159d98);
  screen_draw_text(0x210,0xd9,PTR_s_NEUTRAL_00159d9c);
  screen_draw_text(0x210,0xf1,PTR_s_NEBULA_00159da0);
  screen_draw_text(0x210,0x109,PTR_s_NONALIGNED_00159da4);
  screen_draw_text(0x210,0x134,PTR_s_INHABITED_00159da8);
  screen_draw_text(0x210,0x14c,PTR_s_STARBASES_00159dac);
  if ((*(int *)((char *)&g_astro_screen.show_features - 2) >> 16) & 2) {
    cpputils_fill_rect(0x18e,0x66,0x208,0x78,0x90);
  }
  else {
    cpputils_fill_rect(0x18e,0x66,0x208,0x78,0xac);
  }
  if ((*(int *)((char *)&g_astro_screen.show_features - 2) >> 16) & 1) {
    cpputils_fill_rect(0x18e,0x7e,0x208,0x90,0x90);
  }
  else {
    cpputils_fill_rect(0x18e,0x7e,0x208,0x90,0xac);
  }
  for (feature = 0; feature < 5; feature++) {
    y = feature * 0x18 + 0xa9;
    if ((*(int *)((char *)&g_astro_screen.show_systems - 2) >> 16) & 1 << feature) {
      cpputils_fill_rect(0x1a7,y,0x208,y + 0x12,0x90);
    }
    else {
      cpputils_fill_rect(0x1a7,y,0x208,y + 0x12,0xac);
    }
  }
  if ((*(int *)((char *)&g_astro_screen.show_features - 2) >> 16) & 4) {
    cpputils_fill_rect(0x1a7,0x134,0x208,0x146,0x90);
  }
  else {
    cpputils_fill_rect(0x1a7,0x134,0x208,0x146,0xac);
  }
  {
    if ((*(int *)((char *)&g_astro_screen.show_features - 2) >> 16) & 8) {
      cpputils_fill_rect(0x1a7,0x14c,0x208,0x15e,0x90);
    }
    else {
      cpputils_fill_rect(0x1a7,0x14c,0x208,0x15e,0xac);
    }
    screen_mark_dirty(0,0,g_screen_width - 1,g_screen_height - 1);
    screen_restore_text_state();
  }
  return -1;
}

#undef ADD_DISPLAY_FILTER
#undef BUILD_DISPLAY_WINDOW

#ifndef HAVE_NEW_newwins_1ae45_38
#define HAVE_NEW_newwins_1ae45_38 1
struct NEW_newwins_1ae45_38 { char pad[56]; NEW_newwins_1ae45_38(...); };
#endif
#ifndef HAVE_NEW_newwins_1c959_4c
#define HAVE_NEW_newwins_1c959_4c 1
struct NEW_newwins_1c959_4c { char pad[76]; NEW_newwins_1c959_4c(...); };
#endif
/** @brief Builds the astrogation screen's child windows under parent: the space, sector and system tabs
 *  (g_screen_tabs, click astro_tab_clicked), the five panel tabs (g_panel_rects), the cursor arrow buttons, the speed
 *  buttons and the course, map and engage controls.
 *  @note [asm] DOS 0x47639. */
void astro_create_windows(undefined4 param_1)

{
  undefined1 local_b8 [12];
  int local_ac;
  code *local_a8;
  int *local_a4;
  int local_a0;
  
  local_a4 = (int *)new("..\\astro\\astro.cpp",0xa77) NEW_newwins_1ae45_38(param_1,0x7c,0x178,0xab,0x197,0);
  g_screen_tabs[0] = (WindowHead *)local_a4;
  local_b8[0] = 3;
  local_ac = 0;
  local_a8 = (code *)(astro_tab_clicked);
  newwins_add_item(local_a4,local_b8);
  local_b8[0] = 8;
  local_ac = 0;
  local_a8 = (code *)(astro_draw_screen_tabs);
  newwins_add_item(local_a4,local_b8);
  local_a4 = (int *)new("..\\astro\\astro.cpp",0xa7d) NEW_newwins_1ae45_38(param_1,0x7c,0x198,0xab,0x1b7,0);
  g_screen_tabs[1] = (WindowHead *)local_a4;
  local_b8[0] = 3;
  local_ac = 1;
  local_a8 = (code *)(astro_tab_clicked);
  newwins_add_item(local_a4,local_b8);
  local_b8[0] = 8;
  local_ac = 1;
  local_a8 = (code *)(astro_draw_screen_tabs);
  newwins_add_item(local_a4,local_b8);
  local_a4 = (int *)new("..\\astro\\astro.cpp",0xa83) NEW_newwins_1ae45_38(param_1,0x7c,0x1b8,0xab,0x1d7,0);
  g_screen_tabs[2] = (WindowHead *)local_a4;
  local_b8[0] = 3;
  local_ac = 2;
  local_a8 = (code *)(astro_tab_clicked);
  newwins_add_item(local_a4,local_b8);
  local_b8[0] = 8;
  local_ac = 2;
  local_a8 = (code *)(astro_draw_screen_tabs);
  newwins_add_item(local_a4,local_b8);
  for (local_a0 = 0; local_a0 < 5; local_a0 = local_a0 + 1) {
    local_a4 = (int *)new("..\\astro\\astro.cpp",0xa8c) NEW_newwins_1ae45_38(param_1,g_panel_rects[local_a0].x,g_panel_rects[local_a0].y,
                 g_panel_rects[local_a0].x + g_panel_rects[local_a0].w - 1,g_panel_rects[local_a0].y + g_panel_rects[local_a0].h - 1,0);
    local_b8[0] = 8;
    local_ac = local_a0;
    local_a8 = (code *)(astro_draw_tab_image);
    newwins_add_item(local_a4,local_b8);
    local_b8[0] = 3;
    local_ac = local_a0;
    local_a8 = (code *)(astro_rotate_clicked);
    newwins_add_item(local_a4,local_b8);
  }
  local_a4 = (int *)new("..\\astro\\astro.cpp",0xa97) NEW_newwins_1c959_4c(param_1,0xbf,0x174,0xdb,0x191, *(undefined4 *)(DAT_00210668 + 0x18), *(undefined4 *)(DAT_00210668 + 0x1c),0,astro_cursor_next_x);
  local_a4 = (int *)new("..\\astro\\astro.cpp",0xa99) NEW_newwins_1c959_4c(param_1,0xbf,0x1bd,0xdb,0x1da, *(undefined4 *)(DAT_00210668 + 0x20), *(undefined4 *)(DAT_00210668 + 0x24),0,astro_cursor_prev_x);
  local_a4 = (int *)new("..\\astro\\astro.cpp",0xa9b) NEW_newwins_1c959_4c(param_1,0xdf,0x174,0xfb,0x191, *(undefined4 *)(DAT_00210668 + 0x18), *(undefined4 *)(DAT_00210668 + 0x1c),0,astro_cursor_next_y);
  local_a4 = (int *)new("..\\astro\\astro.cpp",0xa9d) NEW_newwins_1c959_4c(param_1,0xdf,0x1bd,0xfb,0x1da, *(undefined4 *)(DAT_00210668 + 0x20), *(undefined4 *)(DAT_00210668 + 0x24),0,astro_cursor_prev_y);
  local_a4 = (int *)new("..\\astro\\astro.cpp",0xa9f) NEW_newwins_1c959_4c(param_1,0xff,0x174,0x11b,0x191, *(undefined4 *)(DAT_00210668 + 0x18), *(undefined4 *)(DAT_00210668 + 0x1c),0,astro_cursor_next_z);
  local_a4 = (int *)new("..\\astro\\astro.cpp",0xaa1) NEW_newwins_1c959_4c(param_1,0xff,0x1bd,0x11b,0x1da, *(undefined4 *)(DAT_00210668 + 0x20), *(undefined4 *)(DAT_00210668 + 0x24),0,astro_cursor_prev_z);
  g_astro_button_b = (undefined4)new("..\\astro\\astro.cpp",0xaa4) NEW_newwins_1c959_4c(param_1,0x1ea,0x171,0x260,0x191, *(undefined4 *)(DAT_00210668 + 0x50), *(undefined4 *)(DAT_00210668 + 0x54),0,astro_result_space);
  g_astro_button_c = (undefined4)new("..\\astro\\astro.cpp",0xaa6) NEW_newwins_1c959_4c(param_1,0x1ea,0x191,0x260,0x1b0, *(undefined4 *)(DAT_00210668 + 0x58), *(undefined4 *)(DAT_00210668 + 0x5c),0,astro_result_sector);
  g_astro_button_d = (undefined4)new("..\\astro\\astro.cpp",0xaa8) NEW_newwins_1c959_4c(param_1,0x1ea,0x1b0,0x260,0x1d4, *(undefined4 *)(DAT_00210668 + 0x60),*(undefined4 *)(DAT_00210668 + 100) ,0,astro_result_system);
  local_a4 = (int *)new("..\\astro\\astro.cpp",0xaab) NEW_newwins_1ae45_38(param_1,0x185,0x31,0x1cc,0x49,0);
  local_b8[0] = 3;
  local_ac = 0;
  local_a8 = (code *)(astro_close_course_panel);
  newwins_add_item(local_a4,local_b8);
  local_a4 = (int *)new("..\\astro\\astro.cpp",0xaae) NEW_newwins_1ae45_38(param_1,0x1df,0x31,0x227,0x49,0);
  local_b8[0] = 3;
  local_ac = 0;
  local_a8 = (code *)(astro_open_course_panel);
  newwins_add_item(local_a4,local_b8);
  local_a4 = (int *)new("..\\astro\\astro.cpp",0xab1) NEW_newwins_1ae45_38(param_1,0x237,0x31,0x27f,0x49,0);
  local_b8[0] = 3;
  local_ac = 0;
  local_a8 = (code *)(astro_open_display_panel);
  newwins_add_item(local_a4,local_b8);
  g_astro_button_a = (undefined4)new("..\\astro\\astro.cpp",0xab5) NEW_newwins_1ae45_38(param_1,10,0x13,0x17f,0x16e,0);
  local_b8[0] = 3;
  local_ac = 1;
  local_a8 = (code *)(astro_map_clicked);
  newwins_add_item(g_astro_button_a,local_b8);
  local_b8[0] = 8;
  local_ac = 1;
  local_a8 = (code *)(astro_redraw_space_cells);
  newwins_add_item(g_astro_button_a,local_b8);
  return;
}

#ifndef HAVE_NEW_resmgr_21aa9_10
#define HAVE_NEW_resmgr_21aa9_10 1
struct NEW_resmgr_21aa9_10 { char pad[16]; NEW_resmgr_21aa9_10(...); };
#endif
#ifndef HAVE_NEW_sprite_23ce6_b8
#define HAVE_NEW_sprite_23ce6_b8 1
struct NEW_sprite_23ce6_b8 { char pad[184]; NEW_sprite_23ce6_b8(...); };
#endif
/** @brief (not yet identified)
 *  @note DOS VA 0x480d3, 296 bytes. */
/** @brief Opens astro.mrg and engine.spr and indexes astro.mrg's images.
 *  @note [asm] DOS 0x480d3. */
void astro_open_resources(void)
{
  short i;
  int count;

  g_astro_mrg = new (ASTRO_FILE, 0xac1) MrgFile("astro.mrg");
  count = (short)mrg_entry_count(g_astro_mrg);
  g_engine_sprite = new (ASTRO_FILE, 0xac4) Sprite("engine.spr", 0);
  sprite_hide(g_engine_sprite);
  g_astro_images = (int *)util_alloc_zeroed_b(count << 2, ASTRO_FILE, 0xac8);
  for (i = 0; (short)i < count; i++)
    g_astro_images[i] = resmgr_entry_ptr(g_astro_mrg, i);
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
  util_free((void *)DAT_00210668);
}

extern char * PTR_s_ACCESSING_ASTROGATION_CHARTS_00159db0;
extern char * PTR_s_UPDATING_RECORDS_PER_SENSOR_LOG_00159db8;
#define DAT_00210694 (*(Doab **)&DAT_00210694)
/** @brief The astrogation screen.  Opens the screen window and the astro resources, restores the screen settings
 *  (or sets the defaults on the first visit), selects the given place (sector .. body; sector -1 keeps the last
 *  selection, or the ship's place on the first visit), builds the view's click boxes and child windows, reopens the
 *  course panel if a course was being set, and runs the window until it closes; then tears everything down.  The
 *  first visits raise triggers 2 (after trigger 0x15) and 0x47 (after 0x45).
 *  @return the window's result; 2 and 0x102 (hail) become the viewscreen session's result.
 *  @note [asm] DOS 0x4828f. */
int astro_run(short sector,short system,short planet,short moon,short station,short body)
{
  AstroSystem *sys;
  util_heap_check_stub();
  dbgmenu_tools_memory_sanity_check();
  if (0) return 0;
  AstroCoordPair unused_b;
  AstroCoordPair unused_a;
  AstroCoordPair unused_c;

  g_speed_click = 0;
  g_speed_delay = 100;
  g_astro_journey_flag = 1;
  NewwinsWindow *window = new (ASTRO_FILE,0xb22) NewwinsWindow(&g_main_window,0,0,g_screen_width - 1,g_screen_height - 1,0);
  if (g_ast->moving) {
    Object *ship = (Object *)object_find(0x5f0100);
    if (ship == 0) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    }
    g_ast->current_space.x = ship->universeX;
    g_ast->current_space.y = ship->universeY;
    g_ast->current_space.z = ship->universeZ;
  }
  cpputils_show_picture("astropnl.ast",3);
  screen_save_text_state();
  screen_select_font(4);
  screen_draw_text(0x50,0x8c,PTR_s_ACCESSING_ASTROGATION_CHARTS_00159db0);
  screen_mark_dirty(0,0,g_screen_width - 1,g_screen_height - 1);
  screen_update_frame();
  universe_load(&g_sectors);
  g_universe_text_buf = (undefined4)sprite_alloc(3000,"astcom",ASTRO_FILE,0xb3e);
  astro_open_resources();
  screen_draw_text(0x49,0x8c,PTR_s_UPDATING_RECORDS_PER_SENSOR_LOG_00159db8);
  screen_mark_dirty(0x49,0x8c,0x157,0xa0);
  screen_update_frame();
  fractal_alloc_surface(&g_globe_gen_params);
  if (g_astro_screen.fresh) {
    memset(&g_astro_screen,0,0x84);
    g_astro_screen.rotating = 1;
    g_astro_screen.which_screen = ASTRO_VIEW_SPACE;
    g_astro_screen.which_panel = 0;
    g_astro_screen.speed_mode = 0;
    g_astro_screen.warp = 500;
    g_astro_screen.impulse = 10;
    g_astro_screen.azimuth = 6;
    g_astro_screen.elevation = 3;
    g_astro_screen.show_filter = 0;
    g_astro_screen.show_systems = 0x1f;
    g_astro_screen.show_features = 3;
    g_astro_screen.fresh = 1;
  }
  g_astro_screen.zero_68 = 0;
  g_astro_screen.spin_start = g_game_clock;
  g_astro_screen.spin_elevation = g_astro_screen.elevation;
  g_astro_screen.spin_azimuth = g_astro_screen.azimuth;
  g_astro_screen.spin_azimuth_dir = -3;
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
    if ((unsigned char)kind != 0xff && ((bool)(kind & 0x20))) {
      kind = astro_place_kind(&g_selected.loc);
      if (kind != -1) {
        g_astro_screen.which_screen = ASTRO_VIEW_SYSTEM;
      }
    }
  }
  else {
    if (g_astro_screen.fresh) {
      astromap_pos_clear(&g_selected);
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
      if ((unsigned char)kind != 0xff && ((bool)(kind & 0x20))) {
        kind = astro_place_kind(&g_selected.loc);
        if (kind != -1) {
          g_astro_screen.which_screen = ASTRO_VIEW_SYSTEM;
        }
      }
    }
  }
  astro_selection_to_cursor();
  astro_selection_position();
  astro_update_distance();
  astro_update_travel_time();
  object_move_in_galaxy();
  g_astro_hover_a = 0xffffffff;
  g_astro_hover_b = 0xffffffff;
  switch (g_astro_screen.which_screen) {
    case ASTRO_VIEW_SPACE:
      astro_build_space_boxes();
      break;
    case ASTRO_VIEW_SECTOR:
      astro_build_sector_boxes();
      break;
    case ASTRO_VIEW_SYSTEM:
      astro_build_system_boxes();
      break;
  }
  astro_create_windows((undefined4)window);
  if (g_computer_rect_valid == 0) {
    astro_close_course_panel(0,0,0);
  }
  else {
    g_computer_rect_valid = 0;
    astro_set_impulse_only(1);
    if (g_camera_default_angle != 0) {
      if (g_camera_default_angle == 0x3de) {
        astro_update_max_warp();
        g_astro_screen.warp = g_max_warp;
      }
      else {
        g_astro_screen.warp = g_camera_default_angle;
      }
      g_camera_default_angle = 0;
    }
    g_astro_screen.which_panel = 1;
    astro_open_course_panel(0,0,0);
    AstroSector *sec = &g_sectors[g_selected.loc.sector];
    kind = astro_selection_kind(&g_selected);
    if ((unsigned char)kind != 0xff && ((bool)(kind & 0x20))) {
      sys = &sec->systems[g_selected.loc.system];
      kind = astro_place_kind(&g_selected.loc);
      if (kind != -1) {
        universe_gen_planets(sys,g_selected.loc.sector);
        AstroPlanet *pl = &sys->planets[g_selected.loc.planet];
        if (kind == 0x20) {
          strcpy(g_place_name,universe_system_name(sys));
        }
        else if (kind == 0x21) {
          strcpy(g_place_name,universe_planet_name(pl));
        }
        else if (kind == 0x22) {
          AstroMoon *mn = &pl->moons[g_selected.loc.moon];
          strcpy(g_place_name,universe_moon_name(mn));
        }
        else if (kind == 0x83 || kind == 0x84) {
          AstroStation *st = sys->station;
          strcpy(g_place_name,st->name);
        }
        universe_free_planets(sys);
      }
      else {
        strcpy(g_place_name,universe_system_name(sys));
      }
    }
    else if ((unsigned char)kind != 0xff && (char)(kind & 0x90) == (char)0x80) {
      if (kind == 0x83 || kind == 0x84) {
        sys = &sec->systems[g_selected.loc.system];
        strcpy(g_place_name,sys->station->name);
      }
      else {
        AstroStation *st = &sec->stations[g_selected.loc.station];
        strcpy(g_place_name,st->name);
      }
    }
    else if ((unsigned char)kind != 0xff && ((bool)(kind & 0x40))) {
      AstroBody *bd = &sec->bodies[g_selected.loc.body];
      if (((unsigned short)(g_body_states[bd->id] & 1) == (unsigned short)1) ? 1 : 0) {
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
    astromap_pos_copy(&g_skip_loc,&g_selected);
  }
  g_astro_sound_b = g_space_env_a;
  g_astro_sound_a = g_space_env_c;
  g_astro_saved_env_b = g_space_env_b;
  g_astro_sound_c = g_bridge_beep1;
  sounds_set_master_volume(0x7fff);
  sounds_load_ambient_track("astro.rac",1,0x1b140,0x5fff);
  WinHandler idle;

  idle.event = WIN_POLL;
  idle.arg = 0;
  idle.callback = (void *)astro_idle_tick;
  newwins_add_item(window,&idle);
  if (!g_ast->flags[1]) {
    Trigger *trigger = trigger_find_by_id(0x15);
    if (trigger == 0) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    }
    if (trigger->enabled) {
      trigger = trigger_find_by_id(2);
      if (trigger == 0) {
        sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
      }
      trigger->enabled = 1;
      trigger->changed = 1;
    }
    else {
      g_ast->flags[1] = 1;
    }
  }
  if (!g_ast->flag_251) {
    Trigger *trigger2 = trigger_find_by_id(0x45);
    if (trigger2 == 0) {
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    }
    if (trigger2->enabled) {
      trigger2 = trigger_find_by_id(0x47);
      if (trigger2 == 0) {
        sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
      }
      trigger2->enabled = 1;
      trigger2->changed = 1;
      g_ast->flag_251 = 1;
    }
  }
  int result = newwins_run_window_events(window,2);
  if (g_current_voice != 0) {
    sound_free_sample(g_current_voice);
    g_current_voice = 0;
  }
  if (g_astro_screen.boxes) {
    delete[] g_astro_screen.boxes;
    g_astro_screen.boxes = 0;
  }
  if (g_astro_panel_a != 0) {
    delete (NewwinsWindow *)g_astro_panel_a;
    g_astro_panel_a = 0;
    g_astro_flag_ac = 0;
    g_astro_course_window = 0;
  }
  if (g_astro_panel_b != 0) {
    delete (NewwinsWindow *)g_astro_panel_b;
    {
      g_astro_panel_b = 0;
    }
  }
  sounds_fade(2,3);
  sounds_enable_ambient(0);
  fractal_free_buffer(&g_globe_gen_params);
  astro_close_resources();
  resmgr_free(g_sectors);
  mem_free(g_universe_text_buf,ASTRO_FILE,0xc84);
  screen_restore_text_state();
  delete window;
  util_heap_check_stub();
  if (result == 2 || result == 0x102) {
    result = bridge_viewscreen_session(result == 2 ? (signed char)0 : (signed char)1,g_hail_target);
  }
  g_astro_journey_flag = 0;
  return result;
}
#undef DAT_00210694

/** @brief The name of sector n: the n-th entry of sector.ast (loaded on first use; line ends become NULs, so each
 *  entry is followed by two NULs).
 *  @note [asm] DOS 0x48ec6. */
char *astro_sector_name(int n)
{
  char *name;
  int i;

  if (g_sector_names == NULL) {
    char *p;
    long size;
    int j;

    p = (char *)resmgr_load("sector.ast",(SCRIPT *)&size);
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

extern char * PTR_s_fe09006e_vac_00159e1c;
extern char * PTR_s_fe09006f_vac_00159e20;
extern char * PTR_s_fe090070_vac_00159e24;
extern char * PTR_s_fe090071_vac_00159e28;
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
    if (((unsigned short)(g_body_states[body->id] & 1) == (unsigned short)1) ? 1 : 0) {
      switch (body->type) {
      case 'A':
        voice_play(PTR_s_fe090070_vac_00159e24,0);
        break;
      case 'B':
        voice_play(PTR_s_fe09006e_vac_00159e1c,0);
        break;
      case 'D':
        voice_play(PTR_s_fe090071_vac_00159e28,0);
        break;
      case 'E':
        voice_play(PTR_s_fe09006f_vac_00159e20,0);
        break;
      }
    }
  }
  else if (g_selected.special != -1) {
    Object *obj = (Object *)object_find(g_selected.special);
    if (obj == 0)
      sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
    offset.x = obj->universeX % 0x14;
    offset.y = obj->universeY % 0x14;
    offset.z = obj->universeZ % 0x14;
  }
  else
    offset.x = offset.y = offset.z = 0;
  universe_unpack_sector(g_selected.loc.sector,&g_astro_screen.space_cell.x,&g_astro_screen.space_cell.y,&g_astro_screen.space_cell.z);
  g_astro_screen.sector_cell.x = offset.x;
  g_astro_screen.sector_cell.y = offset.y;
  g_astro_screen.sector_cell.z = offset.z;
  g_astro_screen.selected_sector = g_selected.loc.sector;
}

#ifndef HAVE_BLK_c
#define HAVE_BLK_c 1
struct BLK_c { unsigned long d[3]; };
#endif
/** @brief (not yet identified)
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
    g_astro_sel_z = pos.z;
    g_astro_sel_y = pos.y;
    g_astro_sel_x = pos.x;
  }
}

extern char * PTR_s_This_sector_is_aligned_with_the_F_00159dc0;
extern char * PTR_s_This_sector_is_aligned_with_the_R_00159dc4;
extern char * PTR_s_This_sector_is_in_the_Z_Tarnis_N_00159dcc;
extern char * PTR_s_This_sector_is_in_the_neutral_zo_00159dd0;
extern char * PTR_s_This_sector_is_nonaligned__00159dc8;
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
  char *class_name;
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
  class_name = 0;
  name = 0;
  x = 0x18f;
  y = 0x62;
  w = 0xe7;
  h = 0x100;
  count = 0x14;
  text_x = 0xd;
  generated = 0;
  if (g_astro_screen.which_panel != 0)
    return;
  cpputils_fill_rect(x,y,x + w - 1,y + h - 1,0x80);
  screen_mark_dirty(x,y,x + w - 1,y + h - 1);
  screen_save_text_state();
  screen_select_font(2);
  sector = &g_sectors[g_selected.loc.sector];
  kind = astro_selection_kind(&g_selected);
  if (kind != -1) {
    if ((unsigned char)kind != 0xff && ((bool)(kind & 0x20))) {
      system = &sector->systems[g_selected.loc.system];
      if (g_astro_screen.which_screen != ASTRO_VIEW_SYSTEM) {
        class_name = system->class_name;
        name = system->name;
        universe_system_text(system,g_selected.loc.sector,0xd,0xdf,count);
        lines = system->text;
      }
      else {
        kind = astro_place_kind(&g_selected.loc);
        if (kind != -1) {
          universe_gen_planets(system,g_selected.loc.sector);
          generated = 1;
          planet = &system->planets[g_selected.loc.planet];
          if (kind == 0x21) {
            class_name = planet->class_name;
            name = planet->name;
            universe_describe_planet(sector,system,planet,0,0xd,0xdf,count);
            lines = planet->text;
          }
          else if (kind == 0x22) {
            moon = &planet->moons[g_selected.loc.moon];
            universe_describe_moon(moon,0xd,0xdf,count);
            lines = moon->text;
            class_name = moon->class_name;
            name = moon->name;
          }
          else if ((unsigned char)kind != 0xff && (char)(kind & 0x90) == (char)0x80) {
            system_station = system->station;
            universe_describe_station(system_station,0xd,0xdf,count,system);
            lines = system_station->text;
            name = system_station->name;
          }
        }
      }
    }
    else if ((unsigned char)kind != 0xff && (char)(kind & 0x90) == (char)0x80) {
      station = &sector->stations[g_selected.loc.station];
      universe_describe_station(station,0xd,0xdf,count,0);
      lines = station->text;
      name = station->name;
    }
    else if ((unsigned char)kind != 0xff && ((bool)(kind & 0x40))) {
      body = &sector->bodies[g_selected.loc.body];
      if (kind == 0x49 || !(((unsigned short)(g_body_states[body->id] & 1) == (unsigned short)1) ? 1 : 0)) {
        screen_restore_text_state();
        return;
      }
      universe_describe_phenomenon(body,0xd,0xdf,count);
      lines = body->text;
      name = body->name;
    }
    else if ((unsigned char)kind != 0xff && (char)(kind & 0x90) == (char)0x90) {
      Object *obj = (Object *)object_find(g_selected.special);
      if (obj == 0)
        sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
      name = obj->name;
      ship_text = (char **)astro_ship_text(obj,0xd,0xdf,count);
      lines = ship_text;
    }
  }
  else if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
    long allegiance = sector->allegiance;
    strcpy(text,"Sector ");
    strcat(text,astro_sector_name(g_selected.loc.sector));
    name = text;
    memset(g_universe_text_buf,0,3000);
    switch (allegiance) {
    case 0:
      strcpy(g_universe_text_buf,PTR_s_This_sector_is_aligned_with_the_F_00159dc0);
      break;
    case 1:
      strcpy(g_universe_text_buf,PTR_s_This_sector_is_aligned_with_the_R_00159dc4);
      break;
    case 4:
      strcpy(g_universe_text_buf,PTR_s_This_sector_is_nonaligned__00159dc8);
      break;
    case 3:
      strcpy(g_universe_text_buf,PTR_s_This_sector_is_in_the_Z_Tarnis_N_00159dcc);
      break;
    case 2:
      strcpy(g_universe_text_buf,PTR_s_This_sector_is_in_the_neutral_zo_00159dd0);
      break;
    }
    if (sector->description) {
      strcat(g_universe_text_buf,"  ");
      strcat(g_universe_text_buf,sector->description);
    }
    sector_text = (char **)univrtns_cvt_string((char *)g_universe_text_buf,text_x,w);
    lines = sector_text;
  }
  if (lines) {
    if (class_name == 0)
      screen_draw_text(x,y,name);
    else {
      char *title = (char *)util_alloc_zeroed_b(0x65,ASTRO_FILE,0xde8);
      strcpy(title,name);
      strcat(title," ( ");
      strcat(title,class_name);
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
      ly += 0x12;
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
    if (p.x == where.x && p.y == where.y && p.z == where.z && (((short)(g_body_states[system->id] & 1) == (short)1) ? 1 : 0)) {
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
      if (p.x == where.x && p.y == where.y && p.z == where.z && (((short)(g_body_states[body->id] & 1) == (short)1) ? 1 : 0)) {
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
      if (p.x == where.x && p.y == where.y && p.z == where.z && (((short)(g_body_states[station->id] & 1) == (short)1) ? 1 : 0)) {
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
short astro_selection_kind(AstroSelection *sel)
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
    return ((unsigned char *)body)[6];
  }
  else if (sel->special != -1) {
    return 0x90;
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
  long hours_per_year = 8760;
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

    dx = g_ast->current_space.x - (g_astro_screen.space_cell.x * 0x14 + g_astro_screen.sector_cell.x);
    dy = g_ast->current_space.y - (g_astro_screen.space_cell.y * 0x14 + g_astro_screen.sector_cell.y);
    dz = g_ast->current_space.z - (g_astro_screen.space_cell.z * 0x14 + g_astro_screen.sector_cell.z);
    distance = sqrt(dx * dx + dy * dy + dz * dz);
    km = distance * 87600000.0;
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

/** @brief Returns the double constant at DOS 0x210288.
 *  @note DOS VA 0x4a017, 41 bytes. */
/** @note DOS VA 0x4a017. */
/** @brief Returns the double constant at DOS 0x210288. */
double astro_get_zero_constant(void)

{
  return (*(double *)&g_astro_time_scale);
}

/** @brief Recomputes the travel time to the selection at the current speed (warp or impulse): its parts
 *  (distance_parts), and the two values at +0x38 and +0x3c; then marks the course panel dirty.
 *  @note [asm] DOS 0x4a040. */
void astro_update_travel_time(void)
{
  long speed;

  speed = g_astro_screen.speed_mode == 0 ? g_astro_screen.warp : g_astro_screen.impulse;
  astro_estimate_travel_time((const WarpFuelState *)&g_viewscr_record,speed,g_astro_screen.distance_km,&g_astro_screen.distance_parts[0],
                &g_astro_screen.distance_parts[1],&g_astro_screen.distance_parts[2],&g_astro_screen.distance_parts[3],
                &g_astro_screen.distance_parts[4],&g_astro_screen.distance_parts[5]);
  g_astro_screen.unknown_38 = astro_estimate_impulse_power((const WarpFuelState *)&g_viewscr_record,speed,g_astro_screen.distance_parts[0],
                g_astro_screen.distance_parts[1],g_astro_screen.distance_parts[2],g_astro_screen.distance_parts[3],
                g_astro_screen.distance_parts[4],g_astro_screen.distance_parts[5]);
  g_astro_screen.unknown_3c = astro_estimate_warp_power((const WarpFuelState *)&g_viewscr_record,speed,g_astro_screen.distance_parts[0],
                g_astro_screen.distance_parts[1],g_astro_screen.distance_parts[2],g_astro_screen.distance_parts[3],
                g_astro_screen.distance_parts[4],g_astro_screen.distance_parts[5]);
  if (g_astro_flag_ac != 0) {
    *(byte *)(g_astro_flag_ac + 0x14) |= 4;
  }
}

/** @brief (not yet identified)
 *  @note DOS VA 0x4a141, 114 bytes. */
/** @brief A position's offset inside its 20-unit cell (each coordinate modulo 20).
 *  @note [asm] DOS 0x4a141 (returns the struct through the hidden ESI pointer). */
AstroPoint astro_cell_offset(AstroPoint *p)
{
  AstroPoint r;

  r.x = p->x % 0x14;
  r.y = p->y % 0x14;
  r.z = p->z % 0x14;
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
  key += b * 0x3c;
  key += a * 0xe10;
  key *= 10000.0;
  key /= 3600.0;
  return key;
}

/** @note DOS VA 0x4a23f. */
void astro_draw_planet_image(int param_1,int param_2,signed char param_3)
{
  if (param_1 == g_astro_hover_a && param_2 == g_astro_hover_b)
    return;
  cpputils_fill_rect(0x8c,0xb0,0xa0,0x128,0x80);
  screen_mark_dirty(0x8c,0xb0,0x104,0x128);
  g_astro_hover_a = param_1;
  g_astro_hover_b = param_2;
  if (param_3) {
    astro_set_globe_kind(&g_globe_gen_params,(signed char)param_1);
    astro_set_globe_system(&g_globe_gen_params,(short)((param_2 & 0xf00) >> 8));
    astro_set_globe_picture(&g_globe_gen_params,(short)(param_2 & 0xff));
    g_globe_gen_params = 1;
    g_globe_gen_ready = 1;
  }
  if (g_globe_gen_ready) {
    fractal_generate_planet((int)&g_globe_gen_params,0);
    g_globe_gen_ready = 0;
  }
  fractal_render_globe((int)&g_globe_gen_params,0x80);
  screen_draw_image(0x8c,0xb0,fractal_image_pixels(&g_globe_gen_params));
  screen_mark_dirty(0x8c,0xb0,0x104,0x128);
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

  p = *(AstroPoint *)&g_astro_cursor_cube_points;
  astgrid_set_view(g_astro_screen.azimuth,g_astro_screen.elevation,&p,ScreenPoint(0xc2,0xb8),astro_default_view_scale());
  p.x = 0;
  p.y = 0;
  p.z = 0;
  q.x = (unsigned short)(g_astro_screen.space_cell.x * 0x14);
  q.y = (unsigned short)(g_astro_screen.space_cell.y * 0x14);
  q.z = (unsigned short)(g_astro_screen.space_cell.z * 0x14);
  astgrid_project(q,corner[0]);
  q.x += 0x14;
  astgrid_project(q,corner[1]);
  q.y += 0x14;
  astgrid_project(q,corner[2]);
  q.x -= 0x14;
  astgrid_project(q,corner[3]);
  q.y -= 0x14;
  q.z += 0x14;
  astgrid_project(q,corner[4]);
  q.x += 0x14;
  astgrid_project(q,corner[5]);
  q.y += 0x14;
  astgrid_project(q,corner[6]);
  q.x -= 0x14;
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
  draw_line(corner[0].get_x(),corner[0].get_y(),corner[1].get_x(),corner[1].get_y(),0x8a);
  draw_line(corner[1].get_x(),corner[1].get_y(),corner[2].get_x(),corner[2].get_y(),0x8a);
  draw_line(corner[2].get_x(),corner[2].get_y(),corner[3].get_x(),corner[3].get_y(),0x8a);
  draw_line(corner[3].get_x(),corner[3].get_y(),corner[0].get_x(),corner[0].get_y(),0x8a);
  draw_line(corner[4].get_x(),corner[4].get_y(),corner[5].get_x(),corner[5].get_y(),0x8a);
  draw_line(corner[5].get_x(),corner[5].get_y(),corner[6].get_x(),corner[6].get_y(),0x8a);
  draw_line(corner[6].get_x(),corner[6].get_y(),corner[7].get_x(),corner[7].get_y(),0x8a);
  draw_line(corner[7].get_x(),corner[7].get_y(),corner[4].get_x(),corner[4].get_y(),0x8a);
  draw_line(corner[0].get_x(),corner[0].get_y(),corner[4].get_x(),corner[4].get_y(),0x8a);
  draw_line(corner[1].get_x(),corner[1].get_y(),corner[5].get_x(),corner[5].get_y(),0x8a);
  draw_line(corner[2].get_x(),corner[2].get_y(),corner[6].get_x(),corner[6].get_y(),0x8a);
  draw_line(corner[3].get_x(),corner[3].get_y(),corner[7].get_x(),corner[7].get_y(),0x8a);
  screen_save_text_state();
  screen_select_font(0);
  text[1] = 0;
  if (max_x > 0x16b)
    max_x = 0x16b;
  screen_set_text_colors(0xd3,0x80);
  text[0] = g_astro_screen.space_cell.x + '0';
  screen_draw_text(max_x,max_y,text);
  screen_set_text_colors(0xcf,0x80);
  text[0] = g_astro_screen.space_cell.y + '0';
  screen_draw_text(max_x + 8,max_y,text);
  screen_set_text_colors(0xc7,0x80);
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

  p = *(AstroPoint *)&g_astro_distance_line_points;
  astgrid_set_view(g_astro_screen.azimuth,g_astro_screen.elevation,&p,ScreenPoint(0xc2,0xb8),astro_default_view_scale());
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
  q.x = g_astro_screen.sector_cell.x + g_astro_screen.space_cell.x * 0x14;
  q.y = g_astro_screen.sector_cell.y + g_astro_screen.space_cell.y * 0x14;
  q.z = g_astro_screen.sector_cell.z + g_astro_screen.space_cell.z * 0x14;
  astgrid_project(q,cursor);
  draw_line(ship.get_x(),ship.get_y(),cursor.get_x(),cursor.get_y(),0x90);
  ly = g_astro_screen.distance * 1000.0;
  crt_sprintf(text,"%.3lf LY",ly / 1000.0);
  dx = ship.get_x() - cursor.get_x();
  dy = ship.get_y() - cursor.get_y();
  left = dx * dy > 0 ? (bool)1 : (bool)0;
  mx = (ship.get_x() + cursor.get_x()) / 2;
  my = (ship.get_y() + cursor.get_y()) / 2;
  screen_save_text_state();
  screen_select_font(0);
  screen_set_text_colors(0x90,0x80);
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
    screen_draw_image_clipped(ship.get_x(),ship.get_y(),*(long *)(DAT_00210668 + 0x16c));
  }
  else {
    astgrid_project(g_ast->destination_space,dest);
    draw_line(ship.get_x(),ship.get_y(),dest.get_x(),dest.get_y(),0xa7);
    screen_draw_image_clipped(ship.get_x(),ship.get_y(),*(long *)(DAT_00210668 + 0x16c));
    screen_draw_image_clipped(dest.get_x(),dest.get_y(),*(long *)(DAT_00210668 + 0x170));
    screen_save_text_state();
    screen_select_font(0);
    screen_set_text_colors(0xa7,0x80);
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
  int image;      /**< +0x00 astro.mrg image handle */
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
  ASTRO_COLOR_CURSOR_XY   = 0xae,  /**< XY-plane wireframe square */
  ASTRO_COLOR_CURSOR_YZ   = 0xa6,  /**< YZ-plane wireframe square + crosshairs */
  ASTRO_COLOR_CURSOR_XZ   = 0xc6,  /**< XZ-plane wireframe square + crosshairs */
  ASTRO_COLOR_DROP_LINE   = 0x86,  /**< vertical drop line from object to sector floor */
  ASTRO_COLOR_SELECT_BOX  = 0xac,  /**< 32x32 selection frame around chosen body */
  ASTRO_SPRITE_SCALE_1X   = 0x100, /**< unscaled 1:1 sprite factor */
  ASTRO_SPRITE_SCALE_MIN  = 0x40,
  ASTRO_KIND_HIDDEN_BODY  = 0x49   /**< unscanned/hidden body type skipped in sector view */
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

  draw_line(x0,y0,x1,y1,ASTRO_COLOR_CURSOR_XY);
  draw_line(x1,y1,x2,y2,ASTRO_COLOR_CURSOR_XY);
  draw_line(x2,y2,x3,y3,ASTRO_COLOR_CURSOR_XY);
  draw_line(x3,y3,x0,y0,ASTRO_COLOR_CURSOR_XY);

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

  draw_line(x0,y0,x1,y1,ASTRO_COLOR_CURSOR_YZ);
  draw_line(x1,y1,x2,y2,ASTRO_COLOR_CURSOR_YZ);
  draw_line(x2,y2,x3,y3,ASTRO_COLOR_CURSOR_YZ);
  draw_line(x3,y3,x0,y0,ASTRO_COLOR_CURSOR_YZ);
  draw_line((x0 + x1) >> 1,(y0 + y1) >> 1,(x2 + x3) >> 1,(y2 + y3) >> 1,ASTRO_COLOR_CURSOR_YZ);
  draw_line((x0 + x3) >> 1,(y0 + y3) >> 1,(x1 + x2) >> 1,(y1 + y2) >> 1,ASTRO_COLOR_CURSOR_YZ);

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

  draw_line(x0,y0,x1,y1,ASTRO_COLOR_CURSOR_XZ);
  draw_line(x1,y1,x2,y2,ASTRO_COLOR_CURSOR_XZ);
  draw_line(x2,y2,x3,y3,ASTRO_COLOR_CURSOR_XZ);
  draw_line(x3,y3,x0,y0,ASTRO_COLOR_CURSOR_XZ);
  draw_line((x0 + x1) >> 1,(y0 + y1) >> 1,(x2 + x3) >> 1,(y2 + y3) >> 1,ASTRO_COLOR_CURSOR_XZ);
  draw_line((x0 + x3) >> 1,(y0 + y3) >> 1,(x1 + x2) >> 1,(y1 + y2) >> 1,ASTRO_COLOR_CURSOR_XZ);
}

/** The floor-grid switch occupies the low bit of this packed word's high half. */
/** Global SECTOR GRID VISIBLE. [inf] Was Ghidra DAT_002102ce (DOS 0x2102ce). */
#define SECTOR_GRID_VISIBLE (((int)DAT_002102ce >> 16) & 1)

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
  int image;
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

struct Coord2;
struct AstroPos;
Coord2 *astromap_coord2_init(Coord2 *, int x, int y);
AstroPos *astromap_pos_construct(AstroPos *);
undefined4 astro_box_destructor(undefined4, undefined4);
undefined2 screen_point_get_x(Menu *point);
undefined2 screen_point_get_y(Menu *point);
extern char ScreenPoint_typesig;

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
  AstroStation *station;
  AstroSystem *sys;
  short i;
  AstroBox temporary_box;
  bool grid_behind;
  ScreenPoint floor_tri[3];
  int image;
  float triangle_c_x;
  signed char grid_flag;
  SectorDrawItem *cur;
  float triangle_a_x;
  AstroSector *sector;
  AstroPoint origin;
  float triangle_a_y;
  float triangle_b_y;
  AstroBox *box;
  float interpolated_floor_y;
  short selection_x;
  AstroPoint corner;
  short kind;
  if (0) return;
  short selection_y;
  AstroBody *body;
  long sector_idx;
  float depth;
  int item_count;
  float triangle_b_x;
  SectorDrawItem *items;
  float triangle_c_y;
  int scale;

  ScreenPoint screen_pt(0xc2,0xb8);

  /* Center the sector projection at the midpoint of the 20x20x20 sector cube. */
  origin.x = g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL + 10;
  origin.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL + 10;
  origin.z = g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL + 10;
  astgrid_set_view(g_astro_screen.azimuth, g_astro_screen.elevation, &origin,ScreenPoint(screen_pt),0xd2);
  origin.x -= 10;
  origin.y -= 10;
  origin.z -= 10;
  /* Test the winding/orientation of the sector floor to decide grid draw order. */
  corner.x = g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL;
  corner.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL;
  corner.z = g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL;
  astgrid_project(corner, floor_tri[0]);
  corner.x += SECTOR_UNITS_PER_CELL;
  astgrid_project(corner, floor_tri[1]);
  corner.z += SECTOR_UNITS_PER_CELL;
  astgrid_project(corner, floor_tri[2]);
  triangle_a_x = (float)floor_tri[0].get_x();
  triangle_a_y = (float)floor_tri[0].get_y();
  triangle_b_x = (float)floor_tri[1].get_x();
  triangle_b_y = (float)floor_tri[1].get_y();
  triangle_c_x = (float)floor_tri[2].get_x();
  triangle_c_y = (float)floor_tri[2].get_y();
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
  if (SECTOR_GRID_VISIBLE) {
    grid_flag |= 4;
  }
  if (grid_flag && grid_behind) {
    astgrid_drawgrids_screen_points(grid_flag,5,5,5,4,origin,&g_astro_grid_colors);
  }
  /* Collect and project all sector click boxes (systems, stations, bodies). */
  sector_idx = universe_sector_index(g_astro_screen.space_cell.x,g_astro_screen.space_cell.y,g_astro_screen.space_cell.z);
  sector = &g_sectors[sector_idx];
  box = g_astro_screen.boxes;
  item_count = 0;
  items = (SectorDrawItem *)util_alloc_zeroed_b((g_box_count + 1) * sizeof(SectorDrawItem),
                                               ASTRO_FILE, 0x1177);
  cur = items;
  for (i = 0; i < g_box_count; i++) {
    scale = ASTRO_SPRITE_SCALE_1X;
    kind = astro_selection_kind((AstroSelection *)box);
    if ((unsigned char)kind != 0xff && ((bool)(kind & 0x20))) {
      sys = &sector->systems[box->loc.system];
      origin = sys->pos;
      image = g_astro_images[(sys->star_class / 10) + 0x20];
      scale = 0xe0 - sys->magnitude;
      if (scale < ASTRO_SPRITE_SCALE_MIN) {
        scale = ASTRO_SPRITE_SCALE_MIN;
      }
      if (scale > ASTRO_SPRITE_SCALE_1X) {
        scale = ASTRO_SPRITE_SCALE_1X;
      }
    }
    else if ((unsigned char)kind != 0xff && (char)(kind & 0x90) == (char)0x80) {
      station = &sector->stations[box->loc.station];
      origin = station->pos;
      image = g_astro_images[station->kind - 0x51];
    }
    else if ((unsigned char)kind != 0xff && ((bool)(kind & 0x40))) {
      body = &sector->bodies[box->loc.body];
      origin = body->pos;
      image = g_astro_images[(unsigned char)body->type - 0x19];
    }
    astgrid_project_with_depth(origin, screen_pt, depth);
    cur->depth = (long)depth;
    box->x = screen_pt.get_x();
    box->y = screen_pt.get_y();
    if (SECTOR_GRID_VISIBLE) {
      origin.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL;
      astgrid_project(origin, screen_pt);
      box->unknown_14 = screen_pt.get_x();
      box->unknown_16 = screen_pt.get_y();
    }
    if (kind != ASTRO_KIND_HIDDEN_BODY) {
      cur->image = image;
      cur->scale = scale;
      cur->x = box->x;
      cur->y = box->y;
      cur->base_x = box->unknown_14;
      cur->base_y = box->unknown_16;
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
    image = g_astro_images[0x2e];
    astgrid_project_with_depth(origin, screen_pt, depth);
    cur->depth = (long)depth;
    short ship_x;

    ship_x = screen_pt.get_x();
    short ship_y = screen_pt.get_y();
    short ship_base_x = 0;
    short ship_base_y = 0;
    if (SECTOR_GRID_VISIBLE) {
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
  qsort(items, item_count, sizeof(SectorDrawItem), astro_compare_sector_depth);
  cur = items;
  for (i = 0; i < item_count; i++) {
    if (SECTOR_GRID_VISIBLE) {
      draw_line(cur->x,cur->y,cur->base_x,cur->base_y,ASTRO_COLOR_DROP_LINE);
    }
    if (cur->scale == ASTRO_SPRITE_SCALE_1X) {
      screen_draw_image_clipped(cur->x,cur->y,cur->image);
    }
    else {
      int bounds_code = 0x314;
      int half_size = (cur->scale * 0xe) / ASTRO_SPRITE_SCALE_1X;
      screen_draw_scaled(cur->x - half_size,cur->y - half_size,cur->image,bounds_code,cur->scale,0,0);
    }
    cur++;
  }
  /* Frame the selected object (32x32 box), or draw the 3D sector cursor when nothing is selected. */
  if (g_box_count != 0) {
    i = astro_box_of(&g_selected.loc,(short)g_astro_screen.which_screen);
    if (i != -1) {
      kind = astro_selection_kind((AstroSelection *)&g_astro_screen.boxes[i]);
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
  if (grid_flag != 0 && !grid_behind) {
    origin.x = g_astro_screen.space_cell.x * SECTOR_UNITS_PER_CELL + 10;
    origin.y = g_astro_screen.space_cell.y * SECTOR_UNITS_PER_CELL + 10;
    origin.z = g_astro_screen.space_cell.z * SECTOR_UNITS_PER_CELL + 10;
    origin.x -= 10;
    origin.y -= 10;
    origin.z -= 10;
    astgrid_drawgrids_screen_points(grid_flag,5,5,5,4,origin,&g_astro_grid_colors);
  }
  util_free(items);
}
#undef SECTOR_GRID_VISIBLE

extern char * PTR_s_NO_PLANETS_00159db4;
extern char * PTR_s_UNSCANNED_STAR_SYSTEM_00159dbc;
/** A star's picture on the system view (DOS 0x159eda, indexed by spectral class 0..6, O to M). */
struct StarPicture {
  short picture;                 /**< astro.mrg entry (the second star of a binary uses the next one) */
  short height;                  /**< drawn with its top at 0x4c - height */
};
/** Global star pictures. [inf] Was Ghidra DAT_00159eda (DOS 0x159eda). */
#define g_star_pictures ((StarPicture *)&DAT_00159eda)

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
  long image;
  int cls;
  AstroSector *sector;
  AstroBox *box;
  short remaining;
  AstroSystem *system;

  /*E*/
  screen_save_text_state();
  screen_select_font(2);
  cpputils_fill_rect(10,0x158,0x183,0x16c,0x80);
  screen_mark_dirty(10,0x158,0x183,0x16c);
  sector = &g_sectors[g_selected.loc.sector];
  system = &sector->systems[g_selected.loc.system];
  star_class = system->star_class;
  magnitude = system->magnitude;
  picture = g_star_pictures[star_class / 10].picture;
  x = 10;
  i = 0;
  n = 0;
  while (n == (short)0) {
    rem = star_class % 10;
    star_class /= 10;
    screen_draw_image(x,0x4c - g_star_pictures[star_class].height,g_astro_images[picture]);
    switch ((unsigned long)(star_class * 10)) {
      case 0:
        strcpy(text,"O");
        break;
      case 10:
        strcpy(text,"B");
        break;
      case 20:
        strcpy(text,"A");
        break;
      case 30:
        strcpy(text,"F");
        break;
      case 40:
        strcpy(text,"G");
        break;
      case 50:
        strcpy(text,"K");
        break;
      case 60:
        strcpy(text,"M");
        break;
    }
    crt_itoa(rem,text + 5,10);
    strcat(text,text + 5);
    screen_draw_text(x + 3,0x83,text);
    text[0] = '\0';
    if ((int)magnitude < 0) {
      magnitude *= -1;
      strcpy(text,"-");
    }
    rem = magnitude % 10;
    magnitude = magnitude / 10;
    crt_itoa(magnitude,text + 5,10);
    strcat(text,text + 5);
    strcat(text,".");
    crt_itoa(rem,text + 8,10);
    strcat(text,text + 8);
    screen_draw_text(x + 3,0x93,text);
    if (i == 0) {
      if ((bool)(system->flags & 2)) {
        universe_binary_star(system,&star_class,&magnitude);
        picture = g_star_pictures[star_class / 10].picture + 1;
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
  if (!(((unsigned short)(g_body_states[system->id] & 1) == (unsigned short)1) ? 1 : 0)) {
    screen_select_font(4);
    char *uncharted = "UNCHARTED";
    screen_draw_text(0x92,0x83,uncharted);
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
        screen_draw_image_clipped(box->x,box->y,g_astro_images[0x1d]);
      }
      else if (box->loc.station != -1) {
        switch (system->station_kind) {
          case 0x84:
            screen_draw_image_clipped(box->x,box->y,g_astro_images[0x33]);
            break;
          case 0x83:
            screen_draw_image_clipped(box->x,box->y,g_astro_images[0x1b]);
            break;
        }
      }
      else if (box->loc.body != -1) {
        screen_draw_image_clipped(box->x,box->y,g_astro_images[0x1a]);
      }
      else {
        remaining--;
        cls = planet->size;
        if (remaining != (short)0) {
          screen_draw_hline(0x4c,line_x,box->x + g_planet_sizes[cls].radius,0x86);
          line_x = box->x + g_planet_sizes[cls].radius;
        }
        else {
          screen_draw_hline(0x4c,line_x,box->x,0x86);
        }
        screen_draw_image_clipped(box->x,box->y,g_astro_images[cls + 0x35]);
        switch (cls) {
          case 0xe:
            strcpy(text,"S");
            break;
          case 0xf:
            strcpy(text,"T");
            break;
          case 0:
            strcpy(text,"A");
            break;
          case 1:
            strcpy(text,"B");
            break;
          case 6:
            strcpy(text,"G");
            break;
          case 0xc:
            strcpy(text,"M");
            break;
          case 0xd:
            strcpy(text,"N");
            break;
          case 5:
            strcpy(text,"F");
            break;
          case 4:
            strcpy(text,"E");
            break;
          case 3:
            strcpy(text,"D");
            break;
          case 2:
            strcpy(text,"C");
            break;
          case 9:
            strcpy(text,"J");
            break;
          case 10:
            strcpy(text,"K");
            break;
          case 0xb:
            strcpy(text,"L");
            break;
          case 7:
            strcpy(text,"H");
            break;
          case 8:
            strcpy(text,"I");
            break;
        }
        screen_draw_text(box->x,0x66,text);
        n = planet->moon_count;
        if (n) {
          screen_set_clip(&g_astro_grid_colors);
          screen_draw_line(box->x,box->y - g_planet_sizes[cls].radius,box->x - n * 3,
                                      0x4c - g_planet_sizes[cls].radius - n * 9,0x86);
        }
      }
      box++;
    }
    universe_free_planets(system);
    if (g_box_count != 0) {
      i = astro_box_of(&g_selected.loc,(short)g_astro_screen.which_screen);
      if (i != -1) {
        short kind = astro_place_kind(&g_selected.loc);
        if (!(kind == 0x83 || kind == 0x84)) {
          screen_draw_image_clipped(g_astro_screen.boxes[i].x,0x92,g_astro_images[0x1c]);
          cls = astro_place_size(&g_astro_screen.boxes[i].loc);
          image = astro_place_picture(&g_astro_screen.boxes[i].loc);
          astro_draw_planet_image(cls,image,1);
        }
        else {
          screen_draw_image_clipped(g_astro_screen.boxes[i].x,0x92,g_astro_images[0x1c]);
          g_globe_gen_ready = 1;
          g_astro_hover_a = 0xffffffff;
          g_astro_hover_b = 0xffffffff;
          if (kind == 0x83) {
            screen_draw_image(0x62,0x7f,g_astro_images[0x34]);
          }
          else if (kind == 0x84) {
            screen_draw_image(0x62,0x7f,g_astro_images[0x51]);
          }
          screen_mark_dirty(0x62,0x7f,0x114,0x14c);
        }
      }
    }
  }
  else {
    screen_save_text_state();
    screen_select_font(4);
    if (!(((bool)(g_body_states[system->id] & 4)) ? 1 : 0)) {
      astgrid_draw_centered_text(0xc3,0xb9,PTR_s_UNSCANNED_STAR_SYSTEM_00159dbc);
    }
    else {
      astgrid_draw_centered_text(0xc3,0xb9,PTR_s_NO_PLANETS_00159db4);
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
  screen_select_font(2);
  cpputils_fill_rect(10,0x158,0x183,0x16c,0x80);
  screen_mark_dirty(10,0x158,0x183,0x16c);
  sector = &g_sectors[g_selected.loc.sector];
  station = &sector->stations[g_selected.loc.station];
  switch (station->kind) {
  case 0x80:
    picture = *(short **)(DAT_00210668 + 0x140);
    break;
  case 0x81:
    picture = *(short **)(DAT_00210668 + 0x148);
    break;
  case 0x82:
    picture = *(short **)(DAT_00210668 + 0x13c);
    break;
  default:
    break;
  }
  p = picture;
  w = *p++;
  h = *p;
  screen_draw_image((short)(0xc3 - w / 2),(short)((short)0x128 - h),picture);
  astgrid_draw_centered_text(0xc3,0x136,station->name);
  screen_restore_text_state();
}

/** @brief Space view: sets the grid projection (view angles, origin DOS 0x15a114, centre (0xc2, 0xb8)), draws the
 *  8x8x8 grid with the cursor cell selected, the bodies (astro_draw_cursor_cube), then a line (colour 0x90) from the ship's
 *  sector to the cursor cell.
 *  @note [asm] DOS 0x4cecc. */
void astro_draw_course_line(void)
{
  AstroPoint p;

  p = *(AstroPoint *)&g_astro_course_line_points;
  astgrid_set_view(g_astro_screen.azimuth,g_astro_screen.elevation,&p,ScreenPoint(0xc2,0xb8),astro_default_view_scale());
  p.x = 0;
  p.y = 0;
  p.z = 0;
  astgrid_draw_selected_slices(8,8,8,0x14,p,&g_astro_grid_colors,g_astro_screen.space_cell.x,g_astro_screen.space_cell.y,
                                     g_astro_screen.space_cell.z);
  astro_draw_cursor_cube();
  ScreenPoint a;
  ScreenPoint b;
  p = g_ast->current_space;
  astgrid_project(p,a);
  p.x = g_astro_screen.space_cell.x * 0x14 + g_astro_screen.sector_cell.x;
  p.y = g_astro_screen.space_cell.y * 0x14 + g_astro_screen.sector_cell.y;
  p.z = g_astro_screen.space_cell.z * 0x14 + g_astro_screen.sector_cell.z;
  astgrid_project(p,b);
  draw_line(a.get_x(),a.get_y(),b.get_x(),b.get_y(),0x90);
}

/** @brief Space view: sets the grid projection (view angles, origin DOS 0x15a120, centre (0xc2, 0xb8)).  Without the
 *  "systems" feature bit (show_features & 2) it draws the course-line view (astro_draw_course_line); otherwise it draws
 *  the grid (show_features & 1), projects every click box's place (system, station, body or object) to the screen,
 *  stores the screen position in the box, and draws each one: a dot (5 dots when show_features & 4 and the box has
 *  filter bit 1, a ring of 8 when show_features & 8 and filter bit 4), or an object's dot and name.  Then the bodies
 *  (astro_draw_cursor_cube, with the grid) and the scale (astro_draw_distance_line).
 *  @note [asm] DOS 0x4d05f.  i and colour are shorts (Watcom 10.0a stores a short with `mov dword`/`inc dword`); the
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

  p = *(AstroPoint *)&g_astro_space_map_points;
  astgrid_set_view(g_astro_screen.azimuth,g_astro_screen.elevation,&p,ScreenPoint(0xc2,0xb8),astro_default_view_scale());
  p.x = 0;
  p.y = 0;
  p.z = 0;
  grid = 0;
  if ((int)g_astro_screen.show_features & 1)
    grid = 7;
  if (!((int)g_astro_screen.show_features & 2))
    astro_draw_course_line();
  else {
  if (grid)
    astgrid_drawgrids_screen_points(grid,8,8,8,0x14,p,&g_astro_grid_colors);
  if (g_box_count != 0) {
    points = new (ASTRO_FILE,0x13f8) AstroPoint[g_box_count];
    screen = new (ASTRO_FILE,0x13f9) ScreenPoint[g_box_count];
    box = g_astro_screen.boxes;
    for (i = 0; i < g_box_count; i++) {
      sector = &g_sectors[box->loc.sector];
      kind = astro_selection_kind((AstroSelection *)box);
      if ((unsigned char)kind != 0xff && ((bool)(kind & 0x20))) {
        system = &sector->systems[box->loc.system];
        p = system->pos;
      }
      else if ((unsigned char)kind != 0xff && (char)(kind & 0x90) == (char)0x80) {
        station = &sector->stations[box->loc.station];
        p = station->pos;
      }
      else if ((unsigned char)kind != 0xff && ((bool)(kind & 0x40))) {
        body = &sector->bodies[box->loc.body];
        p = body->pos;
      }
      else if ((unsigned char)kind != 0xff && (char)(kind & 0x90) == (char)0x90) {
        Object *obj = (Object *)object_find(box->special);
        if (obj == 0)
          sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
        p.x = obj->universeX;
        p.y = obj->universeY;
        p.z = obj->universeZ;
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
      kind = astro_selection_kind((AstroSelection *)box);
      if ((unsigned char)kind == 0xff || (char)(kind & 0x90) != (char)0x90) {
        if (box->loc.sector == g_selected.loc.sector)
          colour = 0xa7;
        else
          colour = 0x8d;
        if ((bool)(box->filter & 4)) {
          if ((int)g_astro_screen.show_features & 8) {
            screen_put_pixel(box->x - 1,box->y - 1,0x8d);
            screen_put_pixel(box->x,box->y - 1,0x8d);
            screen_put_pixel(box->x + 1,box->y - 1,0x8d);
            screen_put_pixel(box->x - 1,box->y,0x8d);
            screen_put_pixel(box->x + 1,box->y,0x8d);
            screen_put_pixel(box->x - 1,box->y + 1,0x8d);
            screen_put_pixel(box->x,box->y + 1,0x8d);
            screen_put_pixel(box->x + 1,box->y + 1,0x8d);
          }
          else
            screen_put_pixel(box->x,box->y,box->colour);
        }
        else if ((bool)(box->filter & 1)) {
          if ((int)g_astro_screen.show_features & 4) {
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
        screen_draw_image_clipped(box->x,box->y,*(long *)(DAT_00210668 + 0x168));
        Object *obj = (Object *)object_find(box->special);
        if (obj == 0)
          sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
        screen_save_text_state();
        screen_select_font(0);
        screen_set_text_colors(0x8e,0x80);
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
  if ((int)g_astro_screen.show_features & 1)
    astro_draw_cursor_cube();
  astro_draw_distance_line();
  }
}

extern char * PTR_s_NO_PLANETS_00159db4;
#ifndef HAVE_BLK_24
#define HAVE_BLK_24 1
struct BLK_24 { unsigned long d[9]; };
#endif
/** @brief Redraws the sector cells of the space screen. */
void astro_redraw_sector_grid(void)
{
  AstroSector shown;
  char text[200];

  cpputils_fill_rect(10,0x13,0x183,0x155,0x80);
  screen_mark_dirty(10,0x13,0x183,0x155);
  screen_save_text_state();
  screen_select_font(4);
  shown = (*(AstroSector **)&DAT_00210694)[*(int *)&g_astro_sector_index];
  cpputils_fill_rect(0x61,0,0x183,0x12,0x80);
  screen_mark_dirty(0x61,0,0x183,0x12);
  strcpy(text,astro_sector_name(((short *)&g_static_astromap_pos_a)[0]));
  crt_sprintf(text,"%s %d-%d-%d",astro_sector_name(((short *)&g_static_astromap_pos_a)[0]),g_astro_coord_a,g_astro_coord_b,g_astro_coord_c);
  string_to_upper((Menu *)text);
  screen_draw_text(0x65,1,(Menu *)text);
  screen_select_font(2);
  if (((short *)&g_static_astromap_pos_a)[0] != -1 && ((char *)&DAT_00210255)[3] != (char)ASTRO_VIEW_SYSTEM) {
    astro_location_name(&g_selected.loc,text);
  cpputils_fill_rect(10,0x1e,0x183,0x27,0x80);
  screen_mark_dirty(10,0x1e,0x183,0x27);
    screen_draw_text(199 - (strlen(text) >> 1) * 4,0x1e,(Menu *)text);
  }
  screen_select_font(4);
  cpputils_fill_rect(0x29,0x158,0x43,0x16b,0x80);
  screen_mark_dirty(0x29,0x158,0x43,0x16b);
  crt_sprintf(text,"@E: %03d",((short *)&g_astro_energy)[1]);
  screen_draw_text(0x10,0x158,(Menu *)text);
  cpputils_fill_rect(0x165,0x158,0x17f,0x16b,0x80);
  screen_mark_dirty(0x165,0x158,0x17f,0x16b);
  crt_sprintf(text,"@A: %03d",((short *)&g_astro_energy)[0]);
  screen_draw_text(0x145,0x158,(Menu *)text);
  screen_restore_text_state();
  switch (((char *)&DAT_00210255)[3]) {
  case ASTRO_VIEW_SPACE:
    astro_draw_space_map();
    break;
  case ASTRO_VIEW_SECTOR:
    astro_draw_sector_view();
    break;
  case ASTRO_VIEW_SYSTEM:
    screen_save_text_state();
    screen_select_font(4);
    if (((short *)&g_static_astromap_pos_a)[1] != -1) {
      AstroSector *sector = &(*(AstroSector **)&DAT_00210694)[((short *)&g_static_astromap_pos_a)[0]];
      AstroSystem *system = &sector->systems[((short *)&g_static_astromap_pos_a)[1]];
      astro_draw_system_view();
      return;
    }
    else if (*(int *)((char *)&g_ast_stat_sector_x + 2) >> 0x10 != -1) {
      astro_draw_station_panel();
      return;
    }
    else {
      astgrid_draw_centered_text(0xc3,0xb9,(char *)PTR_s_NO_PLANETS_00159db4);
      screen_mark_dirty(100,0xb9,300,0xcd);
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
      kind = 0x22;
    }
    else if (loc->station != -1) {
      kind = system->station_kind;
    }
    else if (loc->body != -1) {
      kind = 0x47;
    }
    else {
      kind = 0x21;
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
          size = moon->size;
        }
        else {
          size = planet->size;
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
          picture = moon->picture;
        }
        else {
          picture = planet->picture;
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

  cpputils_fill_rect(0xc1,0x19d,0x119,0x1b2,0x80);
  screen_mark_dirty(0xc1,0x19d,0x119,0x1b2);
  screen_save_text_state();
  screen_select_font(2);
  if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
    crt_sprintf(text,"%02d",g_astro_screen.space_cell.x);
    screen_draw_text(0xc5,0x1a1,(Menu *)text);
    crt_sprintf(text,"%02d",g_astro_screen.space_cell.y);
    screen_draw_text(0xe5,0x1a1,(Menu *)text);
    crt_sprintf(text,"%02d",g_astro_screen.space_cell.z);
    screen_draw_text(0x105,0x1a1,(Menu *)text);
  }
  else {
    crt_sprintf(text,"%02d",g_astro_screen.sector_cell.x);
    screen_draw_text(0xc5,0x1a1,(Menu *)text);
    crt_sprintf(text,"%02d",g_astro_screen.sector_cell.y);
    screen_draw_text(0xe5,0x1a1,(Menu *)text);
    crt_sprintf(text,"%02d",g_astro_screen.sector_cell.z);
    screen_draw_text(0x105,0x1a1,(Menu *)text);
  }
  screen_restore_text_state();
}

/** @brief Redraws the ship-cell readout (x 0x13b..0x193): on the space view the ship's sector (current_space / 20),
 *  else its cell inside the sector (current_space % 20), each axis "%02d".
 *  @note [asm] DOS 0x4e115. */
void astro_draw_ship_cell(void)
{
  char text[4];

  cpputils_fill_rect(0x13b,0x19d,0x193,0x1b2,0x80);
  screen_save_text_state();
  screen_select_font(2);
  if (g_astro_screen.which_screen == ASTRO_VIEW_SPACE) {
    long x;
    long y;
    long z;
    x = g_ast->current_space.x / 0x14;
    y = g_ast->current_space.y / 0x14;
    z = g_ast->current_space.z / 0x14;
    crt_sprintf(text,"%02d",x);
    screen_draw_text(0x13e,0x1a1,(Menu *)text);
    crt_sprintf(text,"%02d",y);
    screen_draw_text(0x15e,0x1a1,(Menu *)text);
    crt_sprintf(text,"%02d",z);
    screen_draw_text(0x17e,0x1a1,(Menu *)text);
  }
  else {
    long x;
    long y;
    long z;
    x = g_ast->current_space.x % 0x14;
    y = g_ast->current_space.y % 0x14;
    z = g_ast->current_space.z % 0x14;
    crt_sprintf(text,"%02d",x);
    screen_draw_text(0x13e,0x1a1,(Menu *)text);
    crt_sprintf(text,"%02d",y);
    screen_draw_text(0x15e,0x1a1,(Menu *)text);
    crt_sprintf(text,"%02d",z);
    screen_draw_text(0x17e,0x1a1,(Menu *)text);
  }
  screen_restore_text_state();
  screen_mark_dirty(0x13b,0x19d,0x194,0x1b3);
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
          strcpy(name,(char *)universe_moon_name(moon));
        }
        else if (loc->station != -1) {
          station = system->station;
          strcpy(name,station->name);
        }
        else if (loc->body != -1) {
          strcpy(name,"Asteroid belt");
        }
        else {
          strcpy(name,(char *)universe_planet_name(planet));
        }
        universe_free_planets(system);
      }
      else {
        strcpy(name,(char *)universe_system_name(system));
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

  if (g_astro_screen.boxes) {
    delete[] g_astro_screen.boxes;
    g_astro_screen.boxes = 0;
  }
  g_box_count = 0;
  sector = g_sectors;
  for (n = 0; n < 0x200; n++) {
    g_box_count += sector->system_count + sector->body_count + sector->station_count;
    sector++;
  }
  if (g_box_count != 0) {
    g_astro_screen.boxes = new (ASTRO_FILE, 0x175c) AstroBox[g_box_count];
    g_box_count = 0;
  }
  sector = g_sectors;
  box = g_astro_screen.boxes;
  for (n = 0; n < 0x200; n++) {
    count = sector->system_count;
    allegiance = sector->allegiance;
    colour = g_allegiance_colours[allegiance];
    system = sector->systems;
    for (j = 0; j < count; j++) {
      if (((short)(g_body_states[system->id] & 1) == (short)1) ? 1 : 0) {
        filter = 0;
        if ((bool)(system->flags & 0x10) && ((bool)(g_body_states[system->id] & 4) ? 1 : 0)) {
          filter |= 1;
        }
        if ((bool)(g_body_states[system->id] & 2) ? 1 : 0) {
          filter |= 2;
        }
        if ((bool)(system->flags & 8)) {
          filter |= 4;
        }
        if (astro_allegiance_shown(filter, allegiance)) {
          if (universe_system_uninhabited(system) || (bool)(system->flags & 0x10)) {
            box->loc.sector = sector->index;
            box->loc.system = j;
            box->w = 2;
            box->h = 2;
            box->colour = colour;
            box->filter = filter;
            box++;
            g_box_count++;
          }
          else if ((bool)(system->flags & 4)) {
            box->loc.sector = sector->index;
            box->loc.system = j;
            box->loc.planet = system->station_planet;
            box->loc.station = 0;
            box->w = 4;
            box->h = 4;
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
      if ((bool)(g_body_states[station->id] & 2) ? 1 : 0) {
        filter |= 2;
      }
      if (astro_allegiance_shown(filter, allegiance)) {
        box->loc.sector = sector->index;
        box->loc.station = j;
        box->w = 4;
        box->h = 4;
        box->colour = colour;
        box++;
        g_box_count++;
      }
      station++;
    }
    sector++;
  }
  if (g_space_ships) {
    for (n = 0; ; ++n) {
      node = (ListNode *)lists_nth(g_space_ships, n);
      if (node == 0) {
        break;
      }
      entry = (int *)node->data;
      object = (Object *)object_find(*entry);
      if (object == 0) {
        sttng_fatal_error(1, "Internal Error\n", config_error_exit_code());
      }
      box->loc.sector = (object->universeY / 20) * 8 + object->universeX / 20 + (object->universeZ / 20) * 64;
      box->special = *entry;
      box->w = 9;
      box->h = 5;
      box++;
      g_box_count++;
    }
  }
  sector = &g_sectors[g_selected.loc.sector];
  if (g_selected.loc.system != -1) {
    system = &sector->systems[g_selected.loc.system];
    filter = 0;
    if ((bool)(system->flags & 0x10) && ((bool)(g_body_states[system->id] & 4) ? 1 : 0)) {
      filter |= 1;
    }
    if ((bool)(g_body_states[system->id] & 2) ? 1 : 0) {
      filter |= 2;
    }
    if ((filter & g_astro_screen.show_filter) != g_astro_screen.show_filter) {
      astromap_pos_clear_at2((char *)&g_selected);
      ASTRO_REFRESH_SELECTION();
    }
  }
  else if (g_selected.loc.station != -1) {
    station = &sector->stations[g_selected.loc.station];
    filter = 0;
    if ((g_astro_screen.show_filter & filter) != 2) {
      astromap_pos_clear_at2((char *)&g_selected);
      ASTRO_REFRESH_SELECTION();
    }
  }
  else if (g_selected.loc.body != -1) {
    body = &sector->bodies[g_selected.loc.body];
    filter = 0;
    astro_selection_to_cursor();
    astro_selection_position();
    astro_update_distance();
    if (g_astro_screen.which_panel == 1) {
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
  if (g_astro_screen.boxes) {
    delete[] g_astro_screen.boxes;
    g_astro_screen.boxes = 0;
  }
  g_box_count = sector->system_count + sector->body_count + sector->station_count;
  if (g_box_count != 0) {
    g_astro_screen.boxes = new (ASTRO_FILE, 0x183c) AstroBox[g_box_count];
    g_box_count = 0;
  }
  system = sector->systems;
  box = g_astro_screen.boxes;
  for (i = 0; i < sector->system_count; i++) {
    if (((short)(g_body_states[system->id] & 1) == (short)1) ? 1 : 0) {
      filter = 0;
      if ((bool)(system->flags & 0x10) && ((bool)(g_body_states[system->id] & 4) ? 1 : 0))
        filter |= 1;
      if ((bool)(g_body_states[system->id] & 2) ? 1 : 0)
        filter |= 2;
      if ((bool)(system->flags & 8))
        filter |= 4;
      box->loc.system = i;
      box->loc.sector = sector->index;
      star = (short)(system->star_class / 10 + 0x20);
      switch (star) {
      case 0x20:
        box->w = 0x16;
        box->h = 0x16;
        break;
      case 0x21:
        box->w = 0x12;
        box->h = 0x12;
        break;
      case 0x22:
        box->w = 8;
        box->h = 8;
        break;
      case 0x23:
        box->w = 0x10;
        box->h = 0x10;
        break;
      case 0x24:
        box->w = 0xe;
        box->h = 0xe;
        break;
      case 0x25:
        box->w = 0x18;
        box->h = 0x18;
        break;
      case 0x26:
        box->w = 0x1c;
        box->h = 0x1c;
        break;
      }
      box++;
      g_box_count++;
    }
    system++;
  }
  body = sector->bodies;
  for (i = 0; i < sector->body_count; i++) {
    if (((short)(g_body_states[body->id] & 1) == (short)1) ? 1 : 0) {
      box->loc.sector = sector->index;
      box->loc.body = i;
      box->w = 0x12;
      box->h = 0x12;
      box++;
      g_box_count++;
    }
    body++;
  }
  station = sector->stations;
  for (i = 0; i < sector->station_count; i++) {
    box->loc.sector = sector->index;
    box->loc.station = i;
    box->w = 0x12;
    box->h = 0x12;
    box++;
    g_box_count++;
    station++;
  }
  if (g_box_count != 0) {
    if (g_selected.loc.sector != sector->index) {
      astromap_pos_copy(&g_selected, g_astro_screen.boxes);
      ASTRO_REFRESH_SELECTION();
      i = 0;
    }
    else {
      i = (short)astro_box_of((AstroLocation *)&g_selected, (short)g_astro_screen.which_screen);
    }
    if (i == -1) {
      if (g_ship_place.kind != 0x48)
        astromap_pos_clear_at2((char *)&g_selected);
      ASTRO_REFRESH_SELECTION();
    }
  }
  else {
    if (g_ship_place.kind != 0x48 &&
        !((unsigned char)g_ship_place.kind != 0xff && (bool)(g_ship_place.kind & 0x40)))
      astromap_pos_clear_at2((char *)&g_selected);
    ASTRO_REFRESH_SELECTION();
  }
}

/** @brief Builds the system view's click boxes (g_astro_screen.boxes, g_box_count of them): one per planet, one per
 *  moon (a column above it), one for the system's station beside its planet and one for a planet's ring.  Planets that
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

  if (g_astro_screen.boxes) {
    delete[] g_astro_screen.boxes;
    g_astro_screen.boxes = 0;
  }
  if (g_selected.loc.system == -1)
    return;
  sector = &g_sectors[g_selected.loc.sector];
  system = &sector->systems[g_selected.loc.system];
  if (((bool)(g_body_states[system->id] & 8) ? 1 : 0) == 0) {
    g_box_count = 0;
    return;
  }
  universe_gen_planets(system, g_selected.loc.sector);
  g_box_count = system->planet_count;
  if (g_box_count != 0) {
    if ((bool)(system->flags & 4))
      g_box_count++;
    planet = system->planets;
    for (i = 0; i < system->planet_count; i++) {
      g_box_count += planet->moon_count;
      if ((bool)(planet->flags & 1))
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
      size = planet->size;
      orbit = planet->orbit;
      gap = orbit - prev_orbit - 1;
      prev_orbit = orbit;
      position = position + half + gap * g_planet_sizes[size].spacing + g_planet_sizes[size].spacing / 2;
      half = g_planet_sizes[size].spacing / 2;
      centre = position * 10 + 0x2f;
      filter = 0;
      if ((bool)(g_body_states[planet->id] & 2) ? 1 : 0)
        filter |= 2;
      if ((bool)(planet->flags & 0x10))
        filter |= 1;
      if ((bool)(system->flags & 8))
        filter |= 4;
      if ((filter & g_astro_screen.show_filter) == g_astro_screen.show_filter) {
        box->x = centre;
        box->y = 0x4c;
        box->w = g_planet_sizes[size].radius * 2;
        box->h = g_planet_sizes[size].radius * 2;
        box->loc.sector = sector->index;
        box->loc.system = system->index;
        box->loc.planet = i;
        box++;
        g_box_count++;
        moon_count = planet->moon_count;
        x = centre - 3;
        y = 0x4c - g_planet_sizes[size].radius - 9;
        for (moon = 0; moon < moon_count; moon++) {
          box->x = x;
          box->y = y;
          box->w = 6;
          box->h = 6;
          box->loc.sector = sector->index;
          box->loc.system = system->index;
          box->loc.planet = i;
          box->loc.moon = moon;
          box++;
          g_box_count++;
          x += -3;
          y += -9;
        }
        if ((bool)(system->flags & 4) && system->station_planet == (signed char)i) {
          switch (system->station->kind) {
          case 0x83:
          case 0x84:
            x = centre + 0xd;
            y = 0x4c - g_planet_sizes[size].radius - 0x12;
            w = 0xd;
            h = 0x12;
            break;
          }
          box->x = x;
          box->y = y;
          box->w = w;
          box->h = h;
          box->loc.sector = sector->index;
          box->loc.system = system->index;
          box->loc.planet = i;
          box->loc.station = 0;
          box++;
          g_box_count++;
        }
        if ((bool)(planet->flags & 1)) {
          x = centre + g_planet_sizes[size].radius + 4;
          y = 0x4c;
          box->x = x;
          box->y = y;
          box->w = 4;
          box->h = 100;
          box->loc.sector = sector->index;
          box->loc.system = system->index;
          box->loc.planet = i;
          box->loc.body = 0;
          box++;
          g_box_count++;
        }
      }
      planet++;
    }
    if (g_box_count != 0) {
      i = astro_box_of((AstroLocation *)&g_selected, (short)g_astro_screen.which_screen);
      if (i == -1)
        astromap_pos_clear_at4((char *)&g_selected);
    }
    else {
      astromap_pos_clear_at4((char *)&g_selected);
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

/** @brief Sets the ship's place (g_ship_place) from the known place with space cell `cell`, if there is one.
 *  @note [asm] DOS 0x4f7ec. */
void astro_set_ship_place(long cell)
{
  unsigned int i;

  for (i = 0; i < 0x17; i++) {
    if (cell == g_known_places[i].cell) {
      g_ship_place.sector = g_known_places[i].sector;
      g_ship_place.system = g_known_places[i].system;
      g_ship_place.planet = g_known_places[i].planet;
      g_ship_place.kind = g_known_places[i].kind;
      g_ship_place.index = g_known_places[i].index;
      break;
    }
  }
}

/** An entry of the open-space ship list (g_space_ships): the ship's object id and where it is heading. */
struct SpaceShipEntry {
    long object;                   /**< +0x00 object id */
    byte unknown_04[0x14];
    AstroPoint destination;        /**< +0x18 galaxy position it is heading for */
};
/** @brief The sensor text of a ship in open space: its name, its position (cell and sector), and its destination (a star
 *  system, body or station at that exact point, else the position), formatted into the text window by univrtns_cvt_string.
 *  @note [asm] DOS 0x4f88f. */
int astro_ship_text(Object *ship,short x,short y,short width)
{
  signed char found;
  SpaceShipEntry *entry;

  entry = 0;
  {
  AstroPoint pos;
  pos.x = ship->universeX;
  pos.y = ship->universeY;
  pos.z = ship->universeZ;
  long sector = universe_sector_of(pos);
  int i;
  ListNode *node;
  for (i = 0; (node = (ListNode *)lists_nth(g_space_ships,i)) != 0; ++i) {
    entry = (SpaceShipEntry *)node->data;
    if ((Object *)object_find(entry->object) == ship)
      break;
  }
  if (entry == 0)
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  memset(g_universe_text_buf,0,3000);
  strcpy(g_universe_text_buf,"This is the ship ");
  strcat(g_universe_text_buf,ship->name);
  strcat(g_universe_text_buf,".  ");
  char text[128];
  crt_sprintf(text,"Its current position is %d-%d-%d in Sector %s.  ",pos.x % 0x14,pos.y % 0x14,pos.z % 0x14,
                astro_sector_name(sector));
  strcat(g_universe_text_buf,text);
  pos.x = entry->destination.x;
  pos.y = entry->destination.y;
  pos.z = entry->destination.z;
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
      crt_sprintf(text,"Its current destination is the %s star system.",system->name);
    else if (body)
      crt_sprintf(text,"Its current destination is %s.",body->name);
    else
      crt_sprintf(text,"Its current destination is %s.",station->name);
  }
  else
    crt_sprintf(text,"Its current destination is position is %d-%d-%d in Sector %s.  ",pos.x % 0x14,pos.y % 0x14,
                  pos.z % 0x14,astro_sector_name(sector));
  strcat(g_universe_text_buf,text);
  return univrtns_cvt_string((char *)g_universe_text_buf,x,y);
  }
}

extern char * PTR_s_cm_258_vac_00159e64;
extern char * PTR_s_fe090090_vac_00159e44;
/** @brief Keeps a journey within the maximum warp: when the ship's speed exceeds the (re-read) maximum warp, the speed is
 *  lowered to it (less 25 hundredths above warp 1.25 unless 0x21066d), the voice fe090090.vac is played and the course is
 *  re-engaged; at warp with a maximum of exactly 1 (100) it plays cm_258.vac and stops the ship instead.  0x210238 guards
 *  against re-entry.
 *  @return 0 when the ship was stopped, else 1.
 *  @note [asm] DOS 0x4fd19. */
char astro_limit_speed(void)
{
  char warp_ok;

  if (g_astro_speed_limited) {
    return 1;
  }
  g_astro_speed_limited = 1;
  astro_update_max_warp();
  if (g_max_warp >= g_ast->speed) {
    g_astro_speed_limited = 0;
    return 1;
  }
  astro_update_max_warp();
  if (!g_astro_journey_flag && g_max_warp > 0x7d) {
    g_max_warp -= 0x19;
  }
  g_astro_screen.warp = g_ast->speed;
  g_astro_screen.speed_mode = g_ast->impulse;
  if (g_max_warp == 100) {
    warp_ok = 0;
  }
  else {
    warp_ok = 1;
  }
  if (g_astro_screen.speed_mode == 0) {
    g_astro_screen.warp = g_max_warp;
    if (warp_ok) {
      voice_play(PTR_s_fe090090_vac_00159e44,1);
    }
    else {
      voice_play(PTR_s_cm_258_vac_00159e64,1);
      astro_set_moving(0);
      g_astro_speed_limited = 0;
      return 0;
    }
  }
  astro_engage(0);
  g_astro_speed_limited = 0;
  return 1;
}

#define g_ast_stat (*(int **)&g_ast_stat)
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
        if (g_ast->origin_kind == 0x83) {
          Trigger *trigger;
          trigger = trigger_find_by_id(8);
          if (trigger == NULL) {
            sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
          }
          trigger->enabled = 1;
          trigger->changed = 1;
          g_viewscr_trigger_arg = 0x50;
        }
        else if (g_ast->origin.planet != -1 && !g_astro_journey_flag) {
          Trigger *trigger2;
          trigger2 = trigger_find_by_id(10);
          if (trigger2 == NULL) {
            sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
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
      ship = (Object *)object_find(0x5f0100);
      if (ship != NULL) {
        ship->universeX = g_ast->current_space.x;
        ship->universeY = g_ast->current_space.y;
        ship->universeZ = g_ast->current_space.z;
        ship->field66_0x104 |= 2;
      }
    }
  }
}
#undef g_ast_stat

/** @brief (not yet identified)
 *  @note Mac TrekGame.ppc: 0x10f454.
 *  @note DOS VA 0x5013f, 165 bytes. */
void astro_set_moving(signed char param_1)

{
  *(signed char *)(g_ast_stat + 0xc) = (signed char)param_1;
  if (param_1) {
    *(undefined4 *)(g_ast_stat + 8) = 0;
    *(undefined2 *)(g_ast_stat + 0x5e) = 0xffff;
    *(undefined2 *)(g_ast_stat + 0x60) = 0xffff;
    *(undefined2 *)(g_ast_stat + 0x62) = 0xffff;
    *(undefined2 *)(g_ast_stat + 100) = 0xffff;
    *(undefined2 *)(g_ast_stat + 0x66) = 0xffff;
    *(undefined2 *)(g_ast_stat + 0x6a) = 0xffff;
    *(undefined1 *)(g_ast_stat + 0x23e) = g_astro_moving;
  }
  else {
    *(undefined4 *)(g_ast_stat + 8) = 0;
    *(undefined4 *)(g_ast_stat + 0x10) = 0;
    *(undefined1 *)(g_ast_stat + 0x7c) = 0;
  }
  return;
}

/** @brief Puts the astrogation state in its starting position: cell (90,90,90), sector 0x124, no system or planet, warp factor 1.
 *  @note DOS VA 0x501e4, 171 bytes. */
void astro_reset_status(void)

{
  *(undefined4 *)(g_ast_stat + 0x14) = 0x5a;
  *(undefined4 *)(g_ast_stat + 0x18) = 0x5a;
  *(undefined4 *)(g_ast_stat + 0x1c) = 0x5a;
  *(undefined2 *)(g_ast_stat + 0x5c) = 0x124;
  *(undefined2 *)(g_ast_stat + 0x5e) = 0xffff;
  *(undefined2 *)(g_ast_stat + 0x60) = 0xffff;
  *(undefined2 *)(g_ast_stat + 0x62) = 0xffff;
  *(undefined2 *)(g_ast_stat + 100) = 0xffff;
  *(undefined2 *)(g_ast_stat + 0x66) = 0xffff;
  *(undefined2 *)(g_ast_stat + 0x6a) = 0xffff;
  *(undefined1 *)(g_ast_stat + 0xc) = 0;
  *(undefined4 *)(g_ast_stat + 4) = 0x3f800000;
  universe_mark_sector(*(int *)(g_ast_stat + 0x5a) >> 0x10);
  return;
}

/** @note DOS VA 0x5028f. */
void astro_origin_kind(undefined4 *param_1,int *param_2)
{
  if (g_ast->origin.system != -1) {
    if (g_ast->origin.planet != -1) {
      if (g_ast->origin.moon != -1)
        *param_1 = ASTRO_KIND_MOON;
      else
        *param_1 = ASTRO_KIND_PLANET;
    }
    else {
      *param_1 = ASTRO_KIND_SYSTEM;
    }
    *param_2 = astro_get_embedded_record(&g_globe_gen_params);
  }
  else {
    *param_1 = 0xffffffff;
    *param_2 = 0;
  }
}

/** @brief Sets the fixed star map position: sector, system, planet, moon, station and body.
 *  @note DOS VA 0x50318, 85 bytes. */
void astro_set_static_position(undefined2 param_1,undefined2 param_2,undefined2 param_3,undefined2 param_4,
                 undefined2 param_5,undefined2 param_6)

{
  astromap_pos_clear(&g_static_astromap_pos_a);
  (*(undefined2 *)((char *)&g_static_astromap_pos_a + 0)) = param_1;
  (*(undefined2 *)((char *)&g_static_astromap_pos_a + 2)) = param_2;
  (*(undefined2 *)((char *)&g_ast_stat_sector_x + 0)) = param_3;
  (*(undefined2 *)((char *)&g_ast_stat_sector_x + 2)) = param_4;
  (*(undefined2 *)((char *)&g_ast_stat_sector_y + 0)) = param_5;
  (*(undefined2 *)((char *)&g_ast_stat_sector_y + 2)) = param_6;
  return;
}

/** @brief Crew remark on an astrogation event. Disables the remark trigger (0xd0 + i) of every entry of
 *  g_remark_places equal to place, then enables one random trigger from the event's table: event 1 needs the state
 *  of object 0x5f0605; event 2 always fires away from place 1 and one time in four at it, choosing the table by
 *  0x5f0605's state; event 3 needs 0x5f0606; event 0 needs 0x5f0605. The trigger's timer restarts (last = 0).
 *  @note [asm] DOS 0x5036d; called from bridge.cpp. */
void astro_pick_remark(int event,int place)
{
  unsigned char flag1;
  unsigned char flag2;
  char chance;
  Object *obj;
  int i;
  int r;
  Trigger *trig;

  for (i = 0; i < 0x10; i++) {
    if (g_remark_places[i] == place) {
      trig = trigger_find_by_id(i + 0xd0);
      if (trig == NULL)
        sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
      trig->enabled = 0;
      trig->changed = 1;
    }
  }
  obj = (Object *)object_find(0x5f0605);
  if (obj == NULL)
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  flag1 = obj->state;
  obj = (Object *)object_find(0x5f0606);
  if (obj == NULL)
    sttng_fatal_error(1,"Internal Error\n",config_error_exit_code());
  flag2 = obj->state;
  chance = 0;
  trig = NULL;
  switch (event) {
  case 1:
    if (flag1) {
      r = crt_rand();
      r %= 5;
      trig = trigger_find_by_id(g_remark_engage[r]);
    }
    break;
  case 2:
    if (place != 1)
      chance = 1;
    else {
      int roll = crt_rand() & 3;
      if (roll == 3)
        chance = 1;
    }
    if (chance) {
      r = crt_rand() % 4;
      if (!flag1)
        trig = trigger_find_by_id(g_remark_arrive[r]);
      else
        trig = trigger_find_by_id(g_remark_arrive2[r]);
    }
    break;
  case 3:
    if (flag2) {
      r = crt_rand();
      r %= 6;
      trig = trigger_find_by_id(g_remark_event3[r]);
    }
    break;
  case 0:
    if (flag1) {
      r = crt_rand();
      r %= 2;
      trig = trigger_find_by_id(g_remark_event0[r]);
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
  g_body_states[((long *)&g_astro_marked_bodies)[i]] |= 0x10;
}

/** @brief Whether the ship may stop at the space cell (x, y, z): 1 unless the cell is one of the known places (DOS 0x159f38)
 *  with a planet, in which case 1 only when the ship's origin planet is that planet.
 *  @note [asm] DOS 0x5060d. */
char astro_at_location(int x,int y,int z)
{
  unsigned int i;
  long cell;

  cell = x * 1000000 + y * 1000 + z;
  for (i = 0; i < 0x17; i++) {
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

int ScreenPoint_array_construct(...);
extern char ScreenPoint_typesig;
undefined4 astro_coord_pair_destructor(undefined4 self,undefined4 delete_flag);

/** @brief Array-destructor thunk for ScreenPoint[8] (passes count=8 and ScreenPoint type record).
 *  @note [asm] DOS VA 0x50900, 45 bytes. */
undefined4 astro_destroy_points8(undefined4 array_ptr)
{
  return ScreenPoint_array_construct(array_ptr,8,&astro_sector_screen_points_cb);
}

/** @brief Array-destructor thunk for ScreenPoint[3] (passes count=3 and ScreenPoint type record).
 *  @note [asm] DOS VA 0x50930, 45 bytes. */
undefined4 astro_destroy_points3(undefined4 array_ptr)
{
  return ScreenPoint_array_construct(array_ptr,3,&astro_sector_screen_points_cb);
}

/** @brief Copies the screen coordinates into a new point.
 *  @note [asm] DOS VA 0x50960, 54 bytes. */
ScreenPoint::ScreenPoint(const ScreenPoint &source)
{
  x = source.x;
  y = source.y;
}

/** @brief Destroys an AstroCoordPair in place without releasing its storage.
 *  @note [asm] DOS VA 0x50998, 45 bytes. */
undefined4 astro_coord_pair_destroy_in_place(undefined4 pair_ptr)
{
  pair_ptr = astro_coord_pair_destructor(pair_ptr, 0);
  return pair_ptr;
}

/** @brief Initializes an AstroCoordPair with the default astromap coordinates.
 *  @note [asm] DOS VA 0x509c8, 49 bytes. */
int astro_coord_pair_init_defaults(undefined4 pair_ptr)
{
  pair_ptr = astromap_pos_from_defaults(pair_ptr);
  undefined4 *pair_slot = &pair_ptr;  // Watcom retains the constructor's temporary reference.
  return pair_ptr;
}

/** @brief Sets the course/panel pointer field at offset +0x14.
 *  @note [asm] DOS VA 0x509fc, 26 bytes. */
void astro_set_record_text(int obj,undefined4 value)
{
  *(undefined4 *)(obj + 0x14) = value;
}

/** @brief Returns the course/panel pointer field at offset +0x14.
 *  @note [asm] DOS VA 0x50a18, 31 bytes. */
undefined4 astro_get_record_text(int obj)
{
  return *(undefined4 *)(obj + 0x14);
}

/** @brief Returns the default space-view projection scale (0x780).
 *  @note [asm] DOS VA 0x50a38, 29 bytes. */
undefined4 astro_default_view_scale(void)
{
  return 0x780;
}

/** @brief Returns pointer to the embedded sub-struct at offset +0x184.
 *  @note [asm] DOS VA 0x50a58, 33 bytes. */
int astro_get_embedded_record(int obj)
{
  return obj + 0x184;
}

/** @brief Sets the short field at offset +0x08 (e.g. planet index).
 *  @note [asm] DOS VA 0x50a7c, 27 bytes. */
void astro_set_globe_picture(int obj,undefined4 value)
{
  *(undefined2 *)(obj + 8) = (undefined2)value;
}

/** @brief Sets the short field at offset +0x06 (e.g. system index).
 *  @note [asm] DOS VA 0x50a98, 27 bytes. */
void astro_set_globe_system(int obj,undefined4 value)
{
  *(undefined2 *)(obj + 6) = (undefined2)value;
}

/** @brief Sets the signed short field at offset +0x04 from a signed char argument (e.g. sector index).
 *  @note [asm] DOS VA 0x50ab4, 29 bytes. */
void astro_set_globe_kind(int obj,undefined4 value)
{
  *(short *)(obj + 4) = (short)(signed char)value;
}

/** @brief Default stub returning 0.
 *  @note [asm] DOS VA 0x50ad4, 26 bytes. */
undefined1 astro_course_default_flag(void)
{
  return 0;
}

/** @brief Empty inline destructor stub for AstroBox; returns @p self.
 *  @note [asm] DOS VA 0x50af0, 28 bytes. */
undefined4 astro_box_destructor(undefined4 self,undefined4 delete_flag)
{
  return self;
}

/** @brief Empty inline destructor stub for AstroCoordPair; returns @p self.
 *  @note [asm] DOS VA 0x50b0c, 28 bytes. */
undefined4 astro_coord_pair_destructor(undefined4 self,undefined4 delete_flag)
{
  return self;
}
