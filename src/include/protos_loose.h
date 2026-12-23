/** @file protos_loose.h
 *  @brief Prototypes of the game's functions.  Two keep `(...)` because their callers pass different arguments. */
#ifndef TREK_PROTOS_LOOSE_H
#define TREK_PROTOS_LOOSE_H
#include "panel.h"
#include "clip_rect.h"
#include "types.h"
/** @file protos.h
 *  @brief Prototypes of the game's functions (DOS-side signatures), generated from the definitions in src/. */
#ifndef STTNG_PROTOS_H
#define STTNG_PROTOS_H


#include "runtime.h"
#include "lists.h"
/* Types that the prototypes below only point to. */
struct KeyState;
struct AnimTexture;
struct WarpFuelState;
class AstroCourse;
struct TriggerHandler;
struct MemAllocBlock;
struct FlightControlState;
struct CursorImage;
struct CombatShip;
class Damage;
struct EngineeringUnit;
struct MonoTemplate;
struct MouseState;
class NewwinsButton;
struct Object3D;
class SCRIPT;
struct ShipBeam;
struct ShipBillboard;
struct ShipPower;
struct SpriteWaypoint;
struct Model;
struct Image;
struct ZipDir;
struct ZipEntry;
struct PanelItem;
struct Panel;
struct PanelLabel;
struct PanelImage;
struct PanelCheckbox;
struct PanelLamp;
struct PanelToggle;
struct PanelAnimation;
struct PanelSensor;
struct PanelTextButton;
struct AlterR;
struct AlterRecord;
struct AstroPlanet;
struct AstroPoint;
struct AstroSector;
struct AstroSystem;
struct BeamR;
struct BeamdownRecord;
struct CTX;
struct ChoiceR;
struct ChoiceRecord;
struct CommR;
struct CommandR;
struct CommandRecord;
struct CommunicateRecord;
class Computer;
struct ComputerDbEntry;
struct ComputerHeadingStyle;
struct ComputerPageLines;
struct ComputerTextSource;
struct Cond;
struct ConditionRecord;
struct ConvR;
struct Conversation;
struct ConversationRecord;
struct CoreDiff;
struct CounterDiff;
struct Desc;
struct Diff;
struct DosSample;
class EngEnv;
struct FrameHeader;
class FramedWindow;
struct FvfMovie;
struct FvfVideoParams;
struct Gauge;
struct GeneralR;
struct GeneralRecord;
struct ListNode;
class MajorOrd;
struct ListNode;
struct MonoField;
struct MonoMenu;
struct MonoPool;
struct MonoRect;
struct MonoWindow;
struct MovieChunk;
class NewwinsWindow;
struct Object;
struct ObjectRecord;
struct PanelButton;
struct PathPoint;
struct PathR;
struct PathRecord;
struct PhaserBeam;
struct PhaserData;
struct PlanetR;
struct PlanetRecord;
struct PopupMenu;
struct PopupMenuRow;
class PopupMenuWindow;
class QuestionFrame;
struct ReactR;
struct ReactionRecord;
struct Result;
class SHIPUNIT;
struct SavedListNode;
class ScreenPoint;
class AstroCourse;
struct AstroLocation;
struct ScreenR;
struct ScreenRecord;
struct ScreenRegion;
struct ScreenStartup;
class ScrollTextWindow;
struct ShipR;
struct ShortRect;
class SpcEnv;
struct AstroMoon;
struct PlanetGlobe;
struct AstroStation;
struct AstroBody;
struct AstroStat;
class Sprite;
struct Star;
class T3DANIM;
struct TacticAcquireAction;
struct TacticDeltaCondition;
struct TacticEngageAction;
struct TacticFireAction;
struct TacticOrientationAction;
struct TacticPositionAction;
struct TacticPositionCondition;
struct TacticProximityCondition;
struct TacticSpeedAction;
struct TacticSpeedCondition;
struct TacticSystemAction;
struct TacticSystemCondition;
struct TacticWayCondition;
class TalkWindow;
struct Trigger;
struct TriggerR;
struct TriggerRecord;
struct RegionShape;
struct ScreenRegion;
struct ShipMotion;
struct WinHandler;
struct WinInput;
struct MonoWindow;
struct WindowBackingStore;
struct WindowBorderTheme;
struct WindowRect;
struct WorldScreen;
struct ListNode;
struct cdir_file_hdr;
struct ecdir_rec;
struct huft;


#ifndef NOPROTO_mem_alloc
void *mem_alloc(size_t size, const char *tag, const char *file, int line);
#endif
#ifndef NOPROTO_adminmnu_toggle_text
int adminmnu_toggle_text(NewwinsButton *button);
#endif
#ifndef NOPROTO_adminmnu_cycle_difficulty
int adminmnu_cycle_difficulty(NewwinsButton *button);
#endif
#ifndef NOPROTO_adminmnu_resume
int adminmnu_resume(void);
#endif
#ifndef NOPROTO_adminmnu_show_answer
void adminmnu_show_answer(int image,int left,int top,int right,int bottom);
#endif
#ifndef NOPROTO_adminmnu_draw_title
int adminmnu_draw_title(NewwinsWindow *window);
#endif
#ifndef NOPROTO_adminmnu_draw_panel
int adminmnu_draw_panel(NewwinsWindow *window);
#endif
#ifndef NOPROTO_adminmnu_draw_lights
short adminmnu_draw_lights(void);
#endif
#ifndef NOPROTO_adminmnu_create_windows
void adminmnu_create_windows(Sprite *parent,int in_game);
#endif
#ifndef NOPROTO_adminmnu_tick
int adminmnu_tick(void);
#endif
#ifndef NOPROTO_adminmnu_key
int adminmnu_key(NewwinsWindow *window,WinHandler *event,WinInput *event_data);
#endif
#ifndef NOPROTO_sound_get_volume
int sound_get_volume(void);
#endif
#ifndef NOPROTO_adminmnu_handle_panel_click
int adminmnu_handle_panel_click(NewwinsWindow *window, WinHandler *event, WinInput *event_data);
#endif
#ifndef NOPROTO_adminmnu_quit_game
int adminmnu_quit_game(void);
#endif
#ifndef NOPROTO_adminmnu_select_game_load
int adminmnu_select_game_load(void);
#endif
#ifndef NOPROTO_adminmnu_select_slot_save
int adminmnu_select_slot_save(void);
#endif
#ifndef NOPROTO_adminmnu_select_sound_volume
int adminmnu_select_sound_volume(void);
#endif
#ifndef NOPROTO_adminmnu_bind_doubling_option
void adminmnu_bind_doubling_option(void);
#endif
#ifndef NOPROTO_adminmnu_start_new_game
int adminmnu_start_new_game(void);
#endif
#ifndef NOPROTO_adminmnu_run
int adminmnu_run(int in_game);
#endif
#ifndef NOPROTO_ai_power_readiness_0
void ai_power_readiness_0(EngineeringUnit *self);
#endif
#ifndef NOPROTO_ai_power_readiness_10
void ai_power_readiness_10(EngineeringUnit *self);
#endif
#ifndef NOPROTO_ai_power_readiness_20
void ai_power_readiness_20(EngineeringUnit *self);
#endif
#ifndef NOPROTO_ai_power_readiness_30
void ai_power_readiness_30(EngineeringUnit *self);
#endif
#ifndef NOPROTO_ai_power_readiness_40
void ai_power_readiness_40(EngineeringUnit *self);
#endif
#ifndef NOPROTO_ai_power_readiness_50
void ai_power_readiness_50(EngineeringUnit *self);
#endif
#ifndef NOPROTO_ai_power_readiness_60
void ai_power_readiness_60(EngineeringUnit *self);
#endif
#ifndef NOPROTO_ai_power_readiness_70
void ai_power_readiness_70(EngineeringUnit *self);
#endif
#ifndef NOPROTO_ai_power_readiness_80
void ai_power_readiness_80(EngineeringUnit *self);
#endif
#ifndef NOPROTO_ai_power_readiness_90
void ai_power_readiness_90(EngineeringUnit *self);
#endif
#ifndef NOPROTO_ai_power_readiness_100
void ai_power_readiness_100(EngineeringUnit *self);
#endif
#ifndef NOPROTO_ai_units_reduce_power
void ai_units_reduce_power(EngineeringUnit *base, int *list, float f);
#endif
#ifndef NOPROTO_ai_units_raise_power
void ai_units_raise_power(EngineeringUnit *base, int *list, float f);
#endif
#ifndef NOPROTO_ai_units_hold_power
void ai_units_hold_power(EngineeringUnit *base, int *list);
#endif
#ifndef NOPROTO_ai_battle_report_number
int ai_battle_report_number(CombatShip *ship);
#endif
#ifndef NOPROTO_ai_use_object
void ai_use_object(Object *object);
#endif
#ifndef NOPROTO_ai_run_ship_script
char ai_run_ship_script(CombatShip *ship,int number);
#endif
#ifndef NOPROTO_ai_restore_ship_units
void ai_restore_ship_units(CombatShip *ship);
#endif
#ifndef NOPROTO_ai_ship_reports
void ai_ship_reports(CombatShip *ship);
#endif
#ifndef NOPROTO_ai_clear_hail
void ai_clear_hail(void);
#endif
#ifndef NOPROTO_ai_handle_pending_screen
byte ai_handle_pending_screen(void);
#endif
#ifndef NOPROTO_ai_run_destroyed_script
void ai_run_destroyed_script(CTX *event);
#endif
#ifndef NOPROTO_ai_run_damaged_script
void ai_run_damaged_script(CTX *event);
#endif
#ifndef NOPROTO_ai_run_battle_script
void ai_run_battle_script(CombatShip *ship,int number);
#endif
#ifndef NOPROTO_ai_restore_combat_screen
void ai_restore_combat_screen(void);
#endif
#ifndef NOPROTO_ai_update_combat_tactics
void ai_update_combat_tactics(CombatShip *ship_address);
#endif
#ifndef NOPROTO_ai_warp_out_if_target_alive
void ai_warp_out_if_target_alive(CombatShip *ship);
#endif
#ifndef NOPROTO_ai_aim_beside_target
void ai_aim_beside_target(CombatShip *ship, int amount);
#endif
#ifndef NOPROTO_ai_set_delegate
void ai_set_delegate(uint screen,char enabled);
#endif
#ifndef NOPROTO_anim_face_strongest_shield
void anim_face_strongest_shield(CombatShip *ship);
#endif
#ifndef NOPROTO_anim_sudden_impact
void anim_sudden_impact(CombatShip *ship);
#endif
#ifndef NOPROTO_anim_select_target
void anim_select_target(CombatShip *ship);
#endif
#ifndef NOPROTO_anim_tactical_ai_enable
void anim_tactical_ai_enable(void);
#endif
#ifndef NOPROTO_anim_tactical_ai_disable
void anim_tactical_ai_disable(void);
#endif
#ifndef NOPROTO_anim_register_callbacks
void anim_register_callbacks(void);
#endif
#ifndef NOPROTO_anim_sliders_full
void anim_sliders_full(void);
#endif
#ifndef NOPROTO_anim_toggle_self_destruct
void anim_toggle_self_destruct(PanelTextButton *button);
#endif
#ifndef NOPROTO_anim_sliders_zero
void anim_sliders_zero(void);
#endif
#ifndef NOPROTO_anim_toggle_shields
void anim_toggle_shields(void);
#endif
#ifndef NOPROTO_anim_set_shields
void anim_set_shields(char raise);
#endif
#ifndef NOPROTO_anim_toggle_weapons
void anim_toggle_weapons(void);
#endif
#ifndef NOPROTO_anim_set_weapons
void anim_set_weapons(char arm);
#endif
#ifndef NOPROTO_anim_fire_phasers
void anim_fire_phasers(void);
#endif
#ifndef NOPROTO_anim_fire_torpedo
void anim_fire_torpedo(void);
#endif
#ifndef NOPROTO_anim_fire_all
void anim_fire_all(void);
#endif
#ifndef NOPROTO_anim_speed_button
void anim_speed_button(PanelTextButton *button);
#endif
#ifndef NOPROTO_anim_next_camera
void anim_next_camera(void);
#endif
#ifndef NOPROTO_anim_engage_menu_item
void anim_engage_menu_item(PanelTextButton *button);
#endif
#ifndef NOPROTO_anim_menu_scroll_up
void anim_menu_scroll_up(void);
#endif
#ifndef NOPROTO_anim_menu_scroll_down
void anim_menu_scroll_down(void);
#endif
#ifndef NOPROTO_anim_menu_row_clicked
void anim_menu_row_clicked(PanelTextButton *clicked_widget);
#endif
#ifndef NOPROTO_anim_toggle_full_view
void anim_toggle_full_view(int unused_arg);
#endif
#ifndef NOPROTO_anim_alert_box_clicked
void anim_alert_box_clicked(void);
#endif
#ifndef NOPROTO_anim_load
T3DANIM *anim_load(char *file_name);
#endif
#ifndef NOPROTO_anim_hail_target
void anim_hail_target(void);
#endif
#ifndef NOPROTO_astgrid_draw_projected_outline
void astgrid_draw_projected_outline(int point_count, AstroPoint *grid_points, ScreenPoint *screen_points, ClipRect *clip_rect, int outline_color, int unused_color);
#endif
#ifndef NOPROTO_astgrid_set_view
void astgrid_set_view(short azimuth_degrees,short elevation_degrees,AstroPoint *world_origin,ScreenPoint screen_center, int view_distance);
#endif
#ifndef NOPROTO_astgrid_project
void astgrid_project(int world_x, int world_y, int world_z, ScreenPoint *screen_point);
#endif
#ifndef NOPROTO_astgrid_project_with_depth
void astgrid_project_with_depth(int world_x, int world_y, int world_z, ScreenPoint *screen_point, float *depth);
#endif
#ifndef NOPROTO_astgrid_project_rotated_points
void astgrid_project_rotated_points(int point_count, Vec3f *rotated_points, ScreenPoint *screen_points);
#endif
#ifndef NOPROTO_astgrid_draw_centered_text
void astgrid_draw_centered_text(short center_x,int y,char *label);
#endif
#ifndef NOPROTO_astgrid_renderpoints_transformed_buffer
void astgrid_renderpoints_transformed_buffer(int count, AstroPoint *world_pts, ScreenPoint *screen_pts);
#endif
#ifndef NOPROTO_astro_open
void astro_open(void);
#endif
#ifndef NOPROTO_astro_set_impulse_only
void astro_set_impulse_only(char on);
#endif
#ifndef NOPROTO_astro_idle_tick
int astro_idle_tick(void);
#endif
#ifndef NOPROTO_astro_draw_screen_tabs
int astro_draw_screen_tabs(int window,int item,int event);
#endif
#ifndef NOPROTO_astro_draw_tab_image
int astro_draw_tab_image(NewwinsWindow *window,WinHandler *item);
#endif
#ifndef NOPROTO_astro_redraw_space_cells
int astro_redraw_space_cells(void);
#endif
#ifndef NOPROTO_astro_result_space
int astro_result_space(void);
#endif
#ifndef NOPROTO_astro_open_computer
int astro_open_computer(void);
#endif
#ifndef NOPROTO_astro_open_engineering
int astro_open_engineering(void);
#endif
#ifndef NOPROTO_astro_toggle_warp_impulse
int astro_toggle_warp_impulse(NewwinsWindow *window,WinHandler *item,WinInput *event);
#endif
#ifndef NOPROTO_astro_speed_window_draw
int astro_speed_window_draw(void);
#endif
#ifndef NOPROTO_astro_can_engage
bool astro_can_engage(void);
#endif
#ifndef NOPROTO_astro_stop_pressed
int astro_stop_pressed(void);
#endif
#ifndef NOPROTO_astro_sector_name
char *astro_sector_name(int n);
#endif
#ifndef NOPROTO_astro_draw_sector_cursor
void astro_draw_sector_cursor(void);
#endif
#ifndef NOPROTO_astro_draw_sector_view
void astro_draw_sector_view(void);
#endif
#ifndef NOPROTO_astro_redraw_sector_grid
void astro_redraw_sector_grid(void);
#endif
#ifndef NOPROTO_astro_build_system_boxes
void astro_build_system_boxes(void);
#endif
#ifndef NOPROTO_astro_set_ship_place
void astro_set_ship_place(long cell);
#endif
#ifndef NOPROTO_astro_journey_tick
void astro_journey_tick(void);
#endif
#ifndef NOPROTO_astro_reset_status
void astro_reset_status(void);
#endif
#ifndef NOPROTO_astro_origin_kind
void astro_origin_kind(int *kind,int *record);
#endif
#ifndef NOPROTO_astro_pick_remark
void astro_pick_remark(int event,int place);
#endif
#ifndef NOPROTO_astro_mark_body
void astro_mark_body(int i);
#endif
#ifndef NOPROTO_astro_default_view_scale
int astro_default_view_scale(void);
#endif
#ifndef NOPROTO_astro_course_default_flag
bool astro_course_default_flag(void);
#endif
#ifndef NOPROTO_astro_at_location
bool astro_at_location(int x,int y,int z);
#endif
#ifndef NOPROTO_astro_engage_pressed
int astro_engage_pressed(NewwinsButton *button,int item,int event);
#endif
#ifndef NOPROTO_astro_load_state
void astro_load_state(void);
#endif
#ifndef NOPROTO_astro_run
int astro_run(short sector,short system,short planet,short moon,short station,short body);
#endif
#ifndef NOPROTO_audio_cue_schedule
void audio_cue_schedule(int cue_id,int delay_ticks,char flags);
#endif
#ifndef NOPROTO_audio_cue_stop_speaker
void audio_cue_stop_speaker(int cue_id);
#endif
#ifndef NOPROTO_audio_speaker_stop
void audio_speaker_stop(int speaker_id);
#endif
#ifndef NOPROTO_audio_delayed_cues_poll
void audio_delayed_cues_poll(void);
#endif
#ifndef NOPROTO_audio_channels_advance
void audio_channels_advance(void);
#endif
#ifndef NOPROTO_audio_init_stub
void audio_init_stub(void);
#endif
#ifndef NOPROTO_audio_shutdown_stub
void audio_shutdown_stub(void);
#endif
#ifndef NOPROTO_audio_update
void audio_update(void);
#endif
#ifndef NOPROTO_audio_channel_find_free
int audio_channel_find_free(unsigned char force);
#endif
#ifndef NOPROTO_audio_speaker_is_busy
bool audio_speaker_is_busy(int speaker_id);
#endif
#ifndef NOPROTO_away_mission_loop
int away_mission_loop(int beam_in);
#endif
#ifndef NOPROTO_away_ui_build
void away_ui_build(void);
#endif
#ifndef NOPROTO_awaycurs_find_char_in_line
char *awaycurs_find_char_in_line(char *text,int wanted);
#endif
#ifndef NOPROTO_awaycurs_skip_line
uint awaycurs_skip_line(char **cursor,char *end);
#endif
#ifndef NOPROTO_awaycurs_find_section
int awaycurs_find_section(int text,int section,char *end);
#endif
#ifndef NOPROTO_awaycurs_find_hint
char *awaycurs_find_hint(int speaker,int level,int *length,int *seconds);
#endif
#ifndef NOPROTO_awaycurs_idle_chatter
void awaycurs_idle_chatter(void);
#endif
#ifndef NOPROTO_awaycurs_set_cursor
void awaycurs_set_cursor(CursorImage *record);
#endif
#ifndef NOPROTO_awaycurs_save_cursor
void awaycurs_save_cursor(CursorImage *record);
#endif
#ifndef NOPROTO_awaycurs_load_cursors
void awaycurs_load_cursors(void);
#endif
#ifndef NOPROTO_awaycurs_free_cursors
void awaycurs_free_cursors(void);
#endif
#ifndef NOPROTO_awaycurs_select_cursor
void awaycurs_select_cursor(int kind,int highlighted);
#endif
#ifndef NOPROTO_awaycurs_cursor_stack
int awaycurs_cursor_stack(int push);
#endif
#ifndef NOPROTO_awaycurs_install_cursor
void awaycurs_install_cursor(Sprite *sprite,int locked_item);
#endif
#ifndef NOPROTO_awaycurs_idle_cursor_timer
void awaycurs_idle_cursor_timer(unsigned char mode);
#endif
#ifndef NOPROTO_awaycurs_dist_to_segment
int awaycurs_dist_to_segment(int x1,int y1,int x2,int y2,int px,int py, int *near_x,int *near_y);
#endif
#ifndef NOPROTO_awaycurs_segment_intersect
void awaycurs_segment_intersect(int ax1,int ay1,int ax2,int ay2,int bx1,int by1, int bx2,int by2,int *hit_x,int *hit_y);
#endif
#ifndef NOPROTO_awaycurs_distance
int awaycurs_distance(int x1,int y1,int x2,int y2);
#endif
#ifndef NOPROTO_awaycurs_snap_to_region_cell
int awaycurs_snap_to_region_cell(int *x, int *y, ScreenRegion *region);
#endif
#ifndef NOPROTO_awaycurs_nearest_region_edge
ScreenRegion *awaycurs_nearest_region_edge(int *x_ptr,int *y_ptr);
#endif
#ifndef NOPROTO_awaycurs_avoid_walkers
int awaycurs_avoid_walkers(SpriteWaypoint *path,int *count,int to_x,int to_y,int *depth,int walker_id);
#endif
#ifndef NOPROTO_awaycurs_path_append
int awaycurs_path_append(SpriteWaypoint *path,int *length,int x,int y,int region, int person);
#endif
int awaycurs_search_regions(ScreenRegion *region, ScreenRegion *target, int depth, int *count, SpriteWaypoint *path, int to_x, int to_y, int person);
#ifndef NOPROTO_awaycurs_point_in_region
bool awaycurs_point_in_region(int *x_ptr,int *y_ptr,int region);
#endif
#ifndef NOPROTO_awaycurs_plan_path
void awaycurs_plan_path(int from_x,int from_y,int to_x,int to_y, int *length,void *path,Object *walker);
#endif
#ifndef NOPROTO_awaycurs_point_in_polygon
int awaycurs_point_in_polygon(RegionShape *polygon,int x,int y);
#endif
#ifndef NOPROTO_awaycurs_find_region_at
ScreenRegion *awaycurs_find_region_at(int x, int y, signed char mode);
#endif
#ifndef NOPROTO_awaycurs_region_depth
int awaycurs_region_depth(void *coordinates, int count, int x, int y);
#endif
#ifndef NOPROTO_awaycurs_depth_scale_at
signed char awaycurs_depth_scale_at(int kind, int x, int y, int *region_id, int *scale);
#endif
#ifndef NOPROTO_awaycurs_set_hint_timer
void awaycurs_set_hint_timer(int section,int seconds);
#endif
#ifndef NOPROTO_awaycurs_entrance_position
void awaycurs_entrance_position(int screen,int entrance,int slot,int *out_x,int *out_y);
#endif
#ifndef NOPROTO_awaycurs_get_hint_section
int awaycurs_get_hint_section(void);
#endif
#ifndef NOPROTO_awayteam_draw_image_item
void awayteam_draw_image_item(PanelImage *item);
#endif
#ifndef NOPROTO_awayteam_draw_lamp
void awayteam_draw_lamp(PanelLamp *lamp);
#endif
#ifndef NOPROTO_awayteam_draw_image_pair
void awayteam_draw_image_pair(PanelSensor *pair);
#endif
#ifndef NOPROTO_awayteam_draw_animated_image
void awayteam_draw_animated_image(PanelAnimation *image);
#endif
#ifndef NOPROTO_panel_button_draw
void panel_button_draw(PanelButton *button);
#endif
#ifndef NOPROTO_panel_button_draw_text
void panel_button_draw_text(PanelTextButton *button);
#endif
#ifndef NOPROTO_panel_slider_reset
void panel_slider_reset(PanelToggle *slider);
#endif
#ifndef NOPROTO_awayteam_draw_frame
void awayteam_draw_frame(ShortRect *rect);
#endif
#ifndef NOPROTO_label_draw
void label_draw(PanelLabel *label);
#endif
#ifndef NOPROTO_label_draw_highlighted
void label_draw_highlighted(PanelLabel *label);
#endif
#ifndef NOPROTO_color_box_draw
void color_box_draw(PanelCheckbox *box);
#endif
#ifndef NOPROTO_engineering_clear_diagram
void engineering_clear_diagram(void);
#endif
#ifndef NOPROTO_awayteam_draw_panel_text
void awayteam_draw_panel_text(int x, int y, char *text);
#endif
#ifndef NOPROTO_screen_draw_image_clipped
void screen_draw_image_clipped(int x, int y, void *image);
#endif
#ifndef NOPROTO_screen_draw_image
void screen_draw_image(int x, int y, void *image);
#endif
#ifndef NOPROTO_screen_draw_scaled
void screen_draw_scaled(int x, int y, void *image, int size, int scale, int flip, int mode);
#endif
#ifndef NOPROTO_screen_grab_rect
void screen_grab_rect(int x, int y, int width, int height, void *pixels, int flags);
#endif
#ifndef NOPROTO_image_unpack
void image_unpack(int width, int height, void *packed, void *image);
#endif
#ifndef NOPROTO_screen_draw_packed
void screen_draw_packed(int x, int y, int width, int height, void *packed);
#endif
#ifndef NOPROTO_palette_write_queue
void palette_write_queue(char *queue);
#endif
#ifndef NOPROTO_palette_write
void palette_write(void *colors, int count, int first);
#endif
#ifndef NOPROTO_image_to_masked_words
void image_to_masked_words(void *image, void *masked);
#endif
#ifndef NOPROTO_text_pixel_width
uint text_pixel_width(const char *text, int length);
#endif
#ifndef NOPROTO_screen_draw_string
void screen_draw_string(int x, int y, const char *text);
#endif
#ifndef NOPROTO_screen_draw_text
void screen_draw_text(int x, int y, const char *text);
#endif
#ifndef NOPROTO_screen_xor_frame
void screen_xor_frame(int left, int top, int right, int bottom);
#endif
#ifndef NOPROTO_vesa_invert_hline
void vesa_invert_hline(byte first_byte);
#endif
#ifndef NOPROTO_display_init
int display_init(void);
#endif
#ifndef NOPROTO_display_shutdown
int display_shutdown(void);
#endif
#ifndef NOPROTO_display_set_movie_mode
int display_set_movie_mode(int mode);
#endif
#ifndef NOPROTO_display_restore_mode
void display_restore_mode(void);
#endif
#ifndef NOPROTO_display_update
void display_update(void);
#endif
#ifndef NOPROTO_vesa_draw_cursor_row
void vesa_draw_cursor_row(byte *row,byte color);
#endif
#ifndef NOPROTO_vesa_copy_row
void vesa_copy_row(byte first_byte);
#endif
#ifndef NOPROTO_vesa_copy_row_dwords
void vesa_copy_row_dwords(byte first_byte);
#endif
#ifndef NOPROTO_screen_set_clip
void screen_set_clip(ClipRect *rect);
#endif
#ifndef NOPROTO_screen_put_pixel
void screen_put_pixel(int x, int y, int color);
#endif
#ifndef NOPROTO_screen_draw_vline
void screen_draw_vline(int x, int top, int bottom, int color);
#endif
#ifndef NOPROTO_screen_draw_hline
void screen_draw_hline(int y, int left, int right, int color);
#endif
#ifndef NOPROTO_mouse_reset
void mouse_reset(void);
#endif
#ifndef NOPROTO_mouse_set_range_x
void mouse_set_range_x(int left, int right);
#endif
#ifndef NOPROTO_mouse_set_range_y
void mouse_set_range_y(int top, int bottom);
#endif
#ifndef NOPROTO_mouse_set_position
void mouse_set_position(int x, int y);
#endif
#ifndef NOPROTO_mouse_is_visible
bool mouse_is_visible(void);
#endif
#ifndef NOPROTO_timer_install
int timer_install(void);
#endif
#ifndef NOPROTO_timer_remove
void timer_remove(void);
#endif
#ifndef NOPROTO_timer_set_rate
void timer_set_rate(int divisor);
#endif
#ifndef NOPROTO_lock_code_region
int lock_code_region(void *start, int bytes);
#endif
#ifndef NOPROTO_unlock_code_region
int unlock_code_region(void *start, int bytes);
#endif
#ifndef NOPROTO_lock_data_region
int lock_data_region(void *start, int bytes);
#endif
#ifndef NOPROTO_adpcm_decode_mono
void adpcm_decode_mono(void *from, void *to, int bytes, void *state);
#endif
#ifndef NOPROTO_adpcm_decode_stereo
void adpcm_decode_stereo(void *from, void *to, int bytes, void *state);
#endif
#ifndef NOPROTO_screen_draw_transparent
void screen_draw_transparent(int x, int y, void *image);
#endif
#ifndef NOPROTO_critical_error_install
void critical_error_install(void);
#endif
#ifndef NOPROTO_critical_error_remove
void critical_error_remove(void);
#endif
#ifndef NOPROTO_movie_double_present
int movie_double_present(void);
#endif
#ifndef NOPROTO_diff_record_phaser
void diff_record_phaser(Object *object);
#endif
#ifndef NOPROTO_movie_double_page_address
void movie_double_page_address(void);
#endif
#ifndef NOPROTO_movie_double_init
int movie_double_init(int bits_per_pixel, int top, int banks_per_window, void *frame);
#endif
#ifndef NOPROTO_movie_double_close
int movie_double_close(void);
#endif
#ifndef NOPROTO_keyboard_install
void keyboard_install(void);
#endif
#ifndef NOPROTO_keyboard_remove
void keyboard_remove(void);
#endif
#ifndef NOPROTO_keypad_capture_start
void keypad_capture_start(void);
#endif
#ifndef NOPROTO_awayteam_draw_health_bar
void awayteam_draw_health_bar(int x, int y, int health, int stunned);
#endif
#ifndef NOPROTO_awayteam_update_crew
void awayteam_update_crew(void);
#endif
#ifndef NOPROTO_awayteam_object_at
Object *awayteam_object_at(WinInput *click, ListNode *list);
#endif
#ifndef NOPROTO_awayteam_pick_object
Object *awayteam_pick_object(WinInput *click);
#endif
#ifndef NOPROTO_awayteam_inventory_hover
int awayteam_inventory_hover(NewwinsWindow *window, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_awayteam_screen_hover
int awayteam_screen_hover(NewwinsWindow *window, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_awayteam_screen_drag
int awayteam_screen_drag(NewwinsWindow *window, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_awayteam_handle_action_event
int awayteam_handle_action_event(NewwinsWindow *window, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_awayteam_next_person
int awayteam_next_person(void);
#endif
#ifndef NOPROTO_awayteam_draw_phaser_slider
int awayteam_draw_phaser_slider(NewwinsWindow *window);
#endif
#ifndef NOPROTO_awayteam_phaser_slide
int awayteam_phaser_slide(NewwinsWindow *window, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_awayteam_open_admin_menu
int awayteam_open_admin_menu(NewwinsWindow *window, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_awayteam_contact_ship
int awayteam_contact_ship(void);
#endif
#ifndef NOPROTO_awayteam_draw_verbs
int awayteam_draw_verbs(NewwinsWindow *window, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_awayteam_verb_click
int awayteam_verb_click(NewwinsWindow *window, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_awayteam_draw_status_line
int awayteam_draw_status_line(NewwinsWindow *window);
#endif
#ifndef NOPROTO_awayteam_phaser_hover
int awayteam_phaser_hover(NewwinsWindow *window, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_awayteam_key
int awayteam_key(NewwinsWindow *window, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_awayteam_redraw_inventory
void awayteam_redraw_inventory(void);
#endif
#ifndef NOPROTO_awayteam_inventory_click
int awayteam_inventory_click(NewwinsWindow *window, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_awayteam_inventory_scroll_up
int awayteam_inventory_scroll_up(void);
#endif
#ifndef NOPROTO_awayteam_inventory_scroll_down
int awayteam_inventory_scroll_down(void);
#endif
#ifndef NOPROTO_awayteam_draw_inventory_slot
int awayteam_draw_inventory_slot(NewwinsWindow *window, WinHandler *handler);
#endif
#ifndef NOPROTO_awayteam_inventory_add
void awayteam_inventory_add(int id);
#endif
#ifndef NOPROTO_awayteam_unlock_cursor
void awayteam_unlock_cursor(int id);
#endif
#ifndef NOPROTO_awayteam_inventory_remove
void awayteam_inventory_remove(int id);
#endif
#ifndef NOPROTO_awayteam_world_tick
int awayteam_world_tick(NewwinsWindow *window, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_awayteam_set_combadge_state
void awayteam_set_combadge_state(int hidden, int can_call_ship);
#endif
#ifndef NOPROTO_awayteam_start_arrival_track
void awayteam_start_arrival_track(void);
#endif
#ifndef NOPROTO_awayteam_load_room_ambience
void awayteam_load_room_ambience(void);
#endif
#ifndef NOPROTO_awayteam_ambience_tick
void awayteam_ambience_tick(void);
#endif
#ifndef NOPROTO_awayteam_start_room_ambience
void awayteam_start_room_ambience(void);
#endif
#ifndef NOPROTO_awayteam_pump
void awayteam_pump(unsigned what);
#endif
#ifndef NOPROTO_awayteam_screen_tick
int awayteam_screen_tick(NewwinsWindow *window, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_awayteam_facing_for_step
int awayteam_facing_for_step(int x0, int y0, int x1, int y1);
#endif
#ifndef NOPROTO_awayteam_draw_debug_label
void awayteam_draw_debug_label(char *text, int x, int y);
#endif
#ifndef NOPROTO_awayteam_label_region
void awayteam_label_region(ScreenRegion *region);
#endif
#ifndef NOPROTO_awayteam_draw_path
void awayteam_draw_path(int count, PathPoint *path);
#endif
#ifndef NOPROTO_awayteam_draw_regions
void awayteam_draw_regions(void);
#endif
#ifndef NOPROTO_awayteam_draw_object_boxes
void awayteam_draw_object_boxes(void);
#endif
#ifndef NOPROTO_awayteam_draw_object_origins
void awayteam_draw_object_origins(void);
#endif
#ifndef NOPROTO_awayteam_walk_speed
int awayteam_walk_speed(void);
#endif
#ifndef NOPROTO_awayteam_current_person_set
void awayteam_current_person_set(int next);
#endif
#ifndef NOPROTO_unlock_data_region
int unlock_data_region(void *start, int bytes);
#endif
#ifndef NOPROTO_screen_restore_text_state
void screen_restore_text_state(void);
#endif
#ifndef NOPROTO_screen_save_text_state
void screen_save_text_state(void);
#endif
#ifndef NOPROTO_awayteam_say_fail_line
void awayteam_say_fail_line(int result, int action);
#endif
#ifndef NOPROTO_screen_select_font
void screen_select_font(int font);
#endif
#ifndef NOPROTO_blit_set_transparent_color
void blit_set_transparent_color(char color);
#endif
#ifndef NOPROTO_timer_set_callback
void timer_set_callback(void (*tick)(void));
#endif
#ifndef NOPROTO_keypad_capture_stop
void keypad_capture_stop(void);
#endif
#ifndef NOPROTO_screen_set_text_colors
void screen_set_text_colors(int color, int background);
#endif
#ifndef NOPROTO_awayteam_toggle_bitmaps_on
void awayteam_toggle_bitmaps_on(void);
#endif
#ifndef NOPROTO_awayteam_toggle_objs_on
void awayteam_toggle_objs_on(void);
#endif
#ifndef NOPROTO_awayteam_toggle_polys_on
void awayteam_toggle_polys_on(void);
#endif
#ifndef NOPROTO_panel_draw
void panel_draw(Panel *panel);
#endif
#ifndef NOPROTO_screen_mark_dirty
void screen_mark_dirty(int left, int top, int right, int bottom);
#endif
#ifndef NOPROTO_bios_kbd_access
uint bios_kbd_access(uint function);
#endif
#ifndef NOPROTO_boot_legal_pump
void boot_legal_pump(int unused);
#endif
#ifndef NOPROTO_boot_main
void boot_main(int argc, int argv);
#endif
#ifndef NOPROTO_boot_sequence
void boot_sequence(void);
#endif
#ifndef NOPROTO_bridge_load_sounds
void bridge_load_sounds(void);
#endif
#ifndef NOPROTO_bridge_free_sounds
void bridge_free_sounds(void);
#endif
#ifndef NOPROTO_bridge_update_hover_label
int bridge_update_hover_label(NewwinsWindow *unusedWindow,WinHandler *event);
#endif
#ifndef NOPROTO_bridge_enable_hotspots
void bridge_enable_hotspots(int disabled);
#endif
#ifndef NOPROTO_bridge_toggle_viewscreen
int bridge_toggle_viewscreen(NewwinsButton *button,WinHandler *event,int transition);
#endif
#ifndef NOPROTO_bridge_refresh_viewscreen_ship
void bridge_refresh_viewscreen_ship(void);
#endif
int bridge_choose_occupant(int world, int room, int action, char *emptyMessage, int x, int y, int filter, int voice, int speaker, int flags);
#ifndef NOPROTO_bridge_admin_pressed
uint bridge_admin_pressed(void);
#endif
#ifndef NOPROTO_bridge_course_scroll_up
int bridge_course_scroll_up(void);
#endif
#ifndef NOPROTO_bridge_course_scroll_down
int bridge_course_scroll_down(void);
#endif
#ifndef NOPROTO_bridge_course_select
int bridge_course_select(NewwinsWindow *unusedWindow,WinHandler *event);
#endif
#ifndef NOPROTO_bridge_draw_course_row
int bridge_draw_course_row(NewwinsWindow *rowWindow,WinHandler *event);
#endif
#ifndef NOPROTO_bridge_draw_navigation
int bridge_draw_navigation(NewwinsWindow *statusWindow);
#endif
#ifndef NOPROTO_bridge_key_pressed
uint bridge_key_pressed(NewwinsWindow *unusedWindow,WinHandler *event,WinInput *eventKey);
#endif
#ifndef NOPROTO_bridge_create_controls
void bridge_create_controls(NewwinsWindow *bridgeWindow);
#endif
#ifndef NOPROTO_bridge_dispatch_pending
int bridge_dispatch_pending(void);
#endif
#ifndef NOPROTO_bridge_tick
uint bridge_tick(NewwinsWindow *unusedWindow,WinHandler *unusedEvent,WinInput *idleMode);
#endif
#ifndef NOPROTO_bridge_cleanup_sprites
void bridge_cleanup_sprites(short cleanupMode);
#endif
#ifndef NOPROTO_bridge_on_arrival
void bridge_on_arrival(int *result);
#endif
#ifndef NOPROTO_bridge_wait_ticks
void bridge_wait_ticks(int seconds);
#endif
#ifndef NOPROTO_bridge_create_crew_sprites
void bridge_create_crew_sprites(void);
#endif
#ifndef NOPROTO_bridge_loop
uint bridge_loop(int toggleViewOnEntry, Object *initialObject);
#endif
#ifndef NOPROTO_bridge_previous_conversation
void bridge_previous_conversation(void);
#endif
#ifndef NOPROTO_bridge_room_empty
int bridge_room_empty(NewwinsWindow *unusedWindow, WinHandler *event);
#endif
#ifndef NOPROTO_bridge_viewscreen_session
int bridge_viewscreen_session(int is_scripted, int target_id);
#endif
#ifndef NOPROTO_camera_try_warp_out
void camera_try_warp_out(CombatShip *ship);
#endif
#ifndef NOPROTO_camera_within_distance
int camera_within_distance(float *pos_a,float *pos_b,float max_dist);
#endif
#ifndef NOPROTO_camera_free
void camera_free(void);
#endif
#ifndef NOPROTO_camera_cut_to
void camera_cut_to(CombatShip *ship, int mode);
#endif
#ifndef NOPROTO_camera_stack_clear
void camera_stack_clear(void);
#endif
#ifndef NOPROTO_camera_remove_ship
void camera_remove_ship(CombatShip *ship);
#endif
#ifndef NOPROTO_camera_pick_from_stack
void camera_pick_from_stack(void);
#endif
#ifndef NOPROTO_camera_update
void camera_update(void);
#endif
#ifndef NOPROTO_camera_reset_view
void camera_reset_view(void);
#endif
#ifndef NOPROTO_camera_auto_cycle
void camera_auto_cycle(void);
#endif
#ifndef NOPROTO_camera_ship_in_range
CombatShip *camera_ship_in_range(void);
#endif
#ifndef NOPROTO_camera_push_out_of_ship
void camera_push_out_of_ship(void);
#endif
#ifndef NOPROTO_camera_step_orbit
void camera_step_orbit(int delta_angle);
#endif
#ifndef NOPROTO_camera_aim_at_target
void camera_aim_at_target(void);
#endif
#ifndef NOPROTO_camera_mode_rear_chase
bool camera_mode_rear_chase(void);
#endif
#ifndef NOPROTO_camera_mode_turret
bool camera_mode_turret(void);
#endif
#ifndef NOPROTO_camera_mode_front
bool camera_mode_front(void);
#endif
#ifndef NOPROTO_camera_mode_port
bool camera_mode_port(void);
#endif
#ifndef NOPROTO_camera_mode_starboard
bool camera_mode_starboard(void);
#endif
#ifndef NOPROTO_camera_mode_top
bool camera_mode_top(void);
#endif
#ifndef NOPROTO_camera_mode_bottom
bool camera_mode_bottom(void);
#endif
#ifndef NOPROTO_camera_place_vertical
void camera_place_vertical(CombatShip *ship, uint angle, float dist, char flip_up);
#endif
#ifndef NOPROTO_camera_place_behind_turret
bool camera_place_behind_turret(void);
#endif
#ifndef NOPROTO_camera_mode_torpedo
bool camera_mode_torpedo(void);
#endif
#ifndef NOPROTO_camera_mode_all_ships
bool camera_mode_all_ships(void);
#endif
#ifndef NOPROTO_camera_mode_fly_in
char camera_mode_fly_in(void);
#endif
#ifndef NOPROTO_camera_mode_roll_orbit
char camera_mode_roll_orbit(void);
#endif
#ifndef NOPROTO_camera_mode_yaw_orbit
char camera_mode_yaw_orbit(void);
#endif
#ifndef NOPROTO_camera_mode_user_orbit
bool camera_mode_user_orbit(void);
#endif
#ifndef NOPROTO_camera_place_horizontal
void camera_place_horizontal(CombatShip *ship, uint angle, float dist);
#endif
#ifndef NOPROTO_camera_mode_hold
bool camera_mode_hold(void);
#endif
#ifndef NOPROTO_camera_mode_over_shoulder
bool camera_mode_over_shoulder(void);
#endif
#ifndef NOPROTO_camera_mode_static_first
bool camera_mode_static_first(void);
#endif
#ifndef NOPROTO_camera_mode_static_second
bool camera_mode_static_second(void);
#endif
#ifndef NOPROTO_camera_frame_all_ships
void camera_frame_all_ships(void);
#endif
#ifndef NOPROTO_camera_bind_scanner_ship
void camera_bind_scanner_ship(CombatShip *ship);
#endif
#ifndef NOPROTO_camera_clear_scanner_ships
void camera_clear_scanner_ships(void);
#endif
#ifndef NOPROTO_camera_create
void camera_create(void);
#endif
#ifndef NOPROTO_camera_request
void camera_request(CombatShip *ship, int mode, int priority);
#endif
#ifndef NOPROTO_cheat_word_matcher
void cheat_word_matcher(int key);
#endif
#ifndef NOPROTO_computer_entry_of_reading
int computer_entry_of_reading(int reading_id);
#endif
#ifndef NOPROTO_computer_folder_of_reading
int computer_folder_of_reading(int reading_id);
#endif
#ifndef NOPROTO_computer_reading_of_entry
int computer_reading_of_entry(int entry_id);
#endif
#ifndef NOPROTO_computer_on_exit
int computer_on_exit(void);
#endif
#ifndef NOPROTO_computer_on_set_course
int computer_on_set_course(void);
#endif
#ifndef NOPROTO_computer_on_tactical
int computer_on_tactical(void);
#endif
#ifndef NOPROTO_computer_on_list_up
int computer_on_list_up(void);
#endif
#ifndef NOPROTO_computer_on_list_down
int computer_on_list_down(void);
#endif
#ifndef NOPROTO_computer_on_text_up
int computer_on_text_up(void);
#endif
#ifndef NOPROTO_computer_on_text_down
int computer_on_text_down(void);
#endif
#ifndef NOPROTO_computer_select_database_entry
int computer_select_database_entry(int button,int selection);
#endif
#ifndef NOPROTO_computer_create_buttons
void computer_create_buttons(NewwinsWindow *window);
#endif
#ifndef NOPROTO_computer_paint
int computer_paint(void);
#endif
#ifndef NOPROTO_computer_on_first_idle
int computer_on_first_idle(void);
#endif
#ifndef NOPROTO_computer_draw_database_heading
struct ComputerHeadingStyle;
#endif
#ifndef NOPROTO_computer_index_page_lines
struct ComputerPageLines;
struct ComputerTextSource;
#endif
#ifndef NOPROTO_computer_wrap_tricorder_text
struct ComputerTextSource;
#endif
#ifndef NOPROTO_config_error_exit_code
int config_error_exit_code(void);
#endif
#ifndef NOPROTO_converse_copy_response_text
void converse_copy_response_text(char *text, char **buffer, int *used, int *capacity);
#endif
#ifndef NOPROTO_converse_free_situation
void converse_free_situation(Conversation *conv);
#endif
#ifndef NOPROTO_converse_load_situation
void converse_load_situation(Conversation *conv, int first);
#endif
int converse_open_situation(Conversation *conv, int situation, int speaker, char run, int *first);
#ifndef NOPROTO_converse_replay_add_line
void converse_replay_add_line(Object *speaker, char *text);
#endif
#ifndef NOPROTO_converse_replay_begin
void converse_replay_begin(int);
#endif
#ifndef NOPROTO_converse_replay_close
void converse_replay_close(void);
#endif
#ifndef NOPROTO_converse_replay_free_all
void converse_replay_free_all(void);
#endif
#ifndef NOPROTO_converse_replay_last_voices
void converse_replay_last_voices(void);
#endif
#ifndef NOPROTO_converse_run
int converse_run(int world,int conversation,int situation,int speaker,char record,byte *ran);
#endif
#ifndef NOPROTO_cpputils_show_credits
void cpputils_show_credits(char *text_res, char *audio_res);
#endif
#ifndef NOPROTO_cpputils_end_game
uint cpputils_end_game(char *speech_tag);
#endif
#ifndef NOPROTO_cpputils_run_ending
uint cpputils_run_ending(uint ending_code);
#endif
#ifndef NOPROTO_cpputils_delay
void cpputils_delay(char units);
#endif
#ifndef NOPROTO_cpputils_update_rect
void cpputils_update_rect(int left,int top,int right,int bottom);
#endif
#ifndef NOPROTO_cpputils_set_palette
void cpputils_set_palette(void *colours, int count, int first, int temporary);
#endif
#ifndef NOPROTO_cpputils_show_palette
void cpputils_show_palette(void);
#endif
#ifndef NOPROTO_cpputils_load_standard_palette
void cpputils_load_standard_palette(void);
#endif
#ifndef NOPROTO_cpputils_clear_screen
void cpputils_clear_screen(int color);
#endif
#ifndef NOPROTO_cpputils_show_picture
void cpputils_show_picture(char *name,int flags);
#endif
#ifndef NOPROTO_cpputils_wait_ticks
void cpputils_wait_ticks(int ticks);
#endif
#ifndef NOPROTO_cpputils_grow_array
int cpputils_grow_array(void **array,int *capacity,int index,int item_size,const char *tag);
#endif
#ifndef NOPROTO_cpputils_read_u16
unsigned short cpputils_read_u16(unsigned char *bytes);
#endif
#ifndef NOPROTO_cpputils_read_u32
unsigned long cpputils_read_u32(unsigned char *bytes);
#endif
#ifndef NOPROTO_cpputils_open_data_file
void cpputils_open_data_file(void);
#endif
#ifndef NOPROTO_cpputils_close_data_file
void cpputils_close_data_file(void);
#endif
#ifndef NOPROTO_cpputils_fill_rect
void cpputils_fill_rect(int left,int top,int right,int bottom,int colour);
#endif
#ifndef NOPROTO_damage_leak_chance
int damage_leak_chance(unsigned int mode, int value);
#endif
#ifndef NOPROTO_damage_unit_power_percent
int damage_unit_power_percent(EngineeringUnit *unit);
#endif
#ifndef NOPROTO_damage_propulsion_rating
int damage_propulsion_rating(SHIPUNIT *ship_ptr);
#endif
#ifndef NOPROTO_damage_shield_rating
int damage_shield_rating(SHIPUNIT *ship_ptr);
#endif
#ifndef NOPROTO_damage_best_computer_core
int damage_best_computer_core(SHIPUNIT *ship_ptr);
#endif
#ifndef NOPROTO_damage_play_unit_alert
void damage_play_unit_alert(EngineeringUnit *unit_ptr);
#endif
#ifndef NOPROTO_damage_get_system_average
int damage_get_system_average(SHIPUNIT *ship_ptr, int system_type);
#endif
#ifndef NOPROTO_damage_unit_concussion
EngineeringUnit *damage_unit_concussion(ListNode *slot);
#endif
#ifndef NOPROTO_damage_modify_system
void damage_modify_system(SHIPUNIT *ship_ptr, int system_type, int cmd);
#endif
#ifndef NOPROTO_dbgmenu_break_out
void dbgmenu_break_out(void);
#endif
#ifndef NOPROTO_dbgmenu_combat_enter_result
void dbgmenu_combat_enter_result(void);
#endif
#ifndef NOPROTO_dbgmenu_combat_enterprise_kill
void dbgmenu_combat_enterprise_kill(void);
#endif
#ifndef NOPROTO_dbgmenu_combat_enterprise_stun
void dbgmenu_combat_enterprise_stun(void);
#endif
#ifndef NOPROTO_dbgmenu_combat_enterprise_table
void dbgmenu_combat_enterprise_table(void);
#endif
#ifndef NOPROTO_dbgmenu_combat_exit_result
void dbgmenu_combat_exit_result(void);
#endif
#ifndef NOPROTO_dbgmenu_combat_target_kill
void dbgmenu_combat_target_kill(void);
#endif
#ifndef NOPROTO_dbgmenu_combat_target_stun
void dbgmenu_combat_target_stun(void);
#endif
#ifndef NOPROTO_dbgmenu_combat_target_table
void dbgmenu_combat_target_table(void);
#endif
#ifndef NOPROTO_dbgmenu_combat_toggle_debug
void dbgmenu_combat_toggle_debug(void);
#endif
#ifndef NOPROTO_dbgmenu_file_quit_startrek
void dbgmenu_file_quit_startrek(void);
#endif
#ifndef NOPROTO_dbgmenu_file_save_to_file
void dbgmenu_file_save_to_file(void);
#endif
#ifndef NOPROTO_dbgmenu_file_view_file
void dbgmenu_file_view_file(void);
#endif
#ifndef NOPROTO_dbgmenu_objects_display_object
void dbgmenu_objects_display_object(void);
#endif
#ifndef NOPROTO_dbgmenu_objects_display_object_name
void dbgmenu_objects_display_object_name(void);
#endif
#ifndef NOPROTO_dbgmenu_tools_memory_avail
int dbgmenu_tools_memory_avail(void);
#endif
#ifndef NOPROTO_dbgmenu_tools_memory_dump
void dbgmenu_tools_memory_dump(void);
#endif
#ifndef NOPROTO_dbgmenu_tools_memory_find_max
void dbgmenu_tools_memory_find_max(void);
#endif
#ifndef NOPROTO_dbgmenu_tools_memory_find_min
void dbgmenu_tools_memory_find_min(void);
#endif
#ifndef NOPROTO_dbgmenu_tools_memory_find_name
void dbgmenu_tools_memory_find_name(void);
#endif
#ifndef NOPROTO_dbgmenu_tools_memory_sanity_check
void dbgmenu_tools_memory_sanity_check(void);
#endif
#ifndef NOPROTO_dbgmenu_tools_memory_usage
void dbgmenu_tools_memory_usage(void);
#endif
#ifndef NOPROTO_dbgmenu_tools_start_frame_grabs
void dbgmenu_tools_start_frame_grabs(void);
#endif
#ifndef NOPROTO_dbgmenu_windows_refresh_data
void dbgmenu_windows_refresh_data(void);
#endif
#ifndef NOPROTO_dbgmenu_windows_update_changes
void dbgmenu_windows_update_changes(void);
#endif
#ifndef NOPROTO_debug_load_object
void debug_load_object(void);
#endif
#ifndef NOPROTO_debug_load_screen
void debug_load_screen(void);
#endif
#ifndef NOPROTO_debug_load_world
void debug_load_world(void);
#endif
#ifndef NOPROTO_debug_save_alert_level
void debug_save_alert_level(void);
#endif
#ifndef NOPROTO_diff_add_object_to_screen
dword diff_add_object_to_screen(int screen, int world);
#endif
#ifndef NOPROTO_diff_apply_startup
void diff_apply_startup(ScreenStartup *startup);
#endif
#ifndef NOPROTO_diff_find
Diff *diff_find(int object_id, int kind);
#endif
#ifndef NOPROTO_diff_find_screen
int diff_find_screen(int object_id);
#endif
#ifndef NOPROTO_diff_find_startup
byte diff_find_startup(int screen);
#endif
#ifndef NOPROTO_diff_fix_list_pointers
void diff_fix_list_pointers(FILE *file);
#endif
#ifndef NOPROTO_diff_load
void diff_load(FILE *file);
#endif
#ifndef NOPROTO_diff_object_has_any
bool diff_object_has_any(int object_id);
#endif
#ifndef NOPROTO_diff_random
unsigned short diff_random(unsigned short range);
#endif
#ifndef NOPROTO_diff_record_startup
void diff_record_startup(ScreenStartup *startup);
#endif
#ifndef NOPROTO_diff_remove_screen
void diff_remove_screen(int object_id);
#endif
#ifndef NOPROTO_diff_save
void diff_save(FILE *file);
#endif
#ifndef NOPROTO_diff_unload_before_load
void diff_unload_before_load(void);
#endif
#ifndef NOPROTO_diff_write_list_member
void diff_write_list_member(FILE *file, SavedListNode *node, int list_kind);
#endif
#ifndef NOPROTO_diff_write_lists
void diff_write_lists(FILE *file);
#endif
#ifndef NOPROTO_readbyte
int readbyte(void);
#endif
#ifndef NOPROTO_encountr_schedule_route_triggers
struct AstroPoint;
struct AstroSector;
void encountr_schedule_route_triggers(const AstroPoint *origin, AstroCourse *course, AstroSector *sectors, int warp);
#endif
#ifndef NOPROTO_encountr_dot_product
double encountr_dot_product(double *left,double *right);
#endif
#ifndef NOPROTO_encountr_subtract_vectors
void encountr_subtract_vectors(double *left,double *right,double *difference);
#endif
#ifndef NOPROTO_encountr_copy_description
int *encountr_copy_description(int *destination,int *source);
#endif
#ifndef NOPROTO_encountr_fractal_midpoint
int encountr_fractal_midpoint(int x0,int y0,int x,int y,int x1,int y1);
#endif
#ifndef NOPROTO_encountr_fractal_subdivide
void encountr_fractal_subdivide(int x0,int y0,int x1,int y1);
#endif
#ifndef NOPROTO_encountr_globe_params_init
/* the constructor of PlanetGlobe, called by address */
PlanetGlobe *encountr_globe_params_init(PlanetGlobe *globe);
#endif
#ifndef NOPROTO_energize_run_sprite_effect
void energize_run_sprite_effect(Sprite **sprites,int count,char beamOut,code *callback,signed char effect);
#endif
#ifndef NOPROTO_exit_esc_menu
bool exit_esc_menu(void);
#endif
#ifndef NOPROTO_exit_engage_command
void exit_engage_command(int cmd);
#endif
#ifndef NOPROTO_f1_help_screen
void f1_help_screen(void);
#endif
#ifndef NOPROTO_flight_smooth_value
int flight_smooth_value(float *history,float maxSpeed,float target);
#endif
#ifndef NOPROTO_flight_update_engine_draw
void flight_update_engine_draw(CombatShip *ship);
#endif
#ifndef NOPROTO_flight_update_max_speed
void flight_update_max_speed(CombatShip *ship);
#endif
#ifndef NOPROTO_flight_smooth_controls
void flight_smooth_controls(float *history,float *ch0,float *ch1,float *ch2,float *ch3);
#endif
#ifndef NOPROTO_flight_apply_rotation
void flight_apply_rotation(ShipMotion *ship);
#endif
#ifndef NOPROTO_flight_ships_too_close
bool flight_ships_too_close(CombatShip *ship1, CombatShip *ship2);
#endif
#ifndef NOPROTO_flight_combined_reactor_output
void flight_combined_reactor_output(CombatShip *ship);
#endif
#ifndef NOPROTO_fractal_no_fade
bool fractal_no_fade(void);
#endif
#ifndef NOPROTO_fvf_pump_frame
int fvf_pump_frame(void);
#endif
#ifndef NOPROTO_fonts_load
void fonts_load(void);
#endif
#ifndef NOPROTO_fonts_free
void fonts_free(void);
#endif
#ifndef NOPROTO_string_to_upper
void string_to_upper(char *text);
#endif
#ifndef NOPROTO_string_fit_width
void string_fit_width(char *text, int max_width);
#endif
#ifndef NOPROTO_resource_size_unused
int *resource_size_unused(void);
#endif
#ifndef NOPROTO_fvf_open_file
int fvf_open_file(FvfMovie *movie, char *name);
#endif
#ifndef NOPROTO_fvf_close_file
void fvf_close_file(ListNode *state);
#endif
#ifndef NOPROTO_fvf_read_ahead
void fvf_read_ahead(ListNode *state);
#endif
#ifndef NOPROTO_fvf_set_video_mode
int fvf_set_video_mode(FvfVideoParams *params);
#endif
#ifndef NOPROTO_fvf_audio_retry
void fvf_audio_retry(void);
#endif
#ifndef NOPROTO_fvf_audio_create_ring
int fvf_audio_create_ring(void);
#endif
#ifndef NOPROTO_fvf_audio_open
void fvf_audio_open(void);
#endif
#ifndef NOPROTO_fvf_audio_start
void fvf_audio_start(void);
#endif
#ifndef NOPROTO_fvf_audio_stop
void fvf_audio_stop(void);
#endif
#ifndef NOPROTO_fvf_audio_free_ring
void fvf_audio_free_ring(void);
#endif
#ifndef NOPROTO_fvf_start
void fvf_start(void);
#endif
#ifndef NOPROTO_fvf_stop
void fvf_stop(void);
#endif
#ifndef NOPROTO_fvf_next_frame
FrameHeader *fvf_next_frame(MovieChunk **cursor);
#endif
#ifndef NOPROTO_fvf_take_frame
void fvf_take_frame(void);
#endif
#ifndef NOPROTO_fvf_audio_callback
void __far __pascal fvf_audio_callback(void);
#endif
#ifndef NOPROTO_fvf_locked_alloc
void *fvf_locked_alloc(int bytes);
#endif
#ifndef NOPROTO_fvf_locked_free
void fvf_locked_free(void *data);
#endif
#ifndef NOPROTO_fvf_show_frame
void fvf_show_frame(word skip);
#endif
#ifndef NOPROTO_fvf_sync_frames
void fvf_sync_frames(void);
#endif
#ifndef NOPROTO_fx_set_alert_level
void fx_set_alert_level(int level);
#endif
#ifndef NOPROTO_fx_set_alert_level_quiet
void fx_set_alert_level_quiet(int level);
#endif
#ifndef NOPROTO_fx_free_alert_levels
void fx_free_alert_levels(void);
#endif
#ifndef NOPROTO_fx_load_space_background
void fx_load_space_background(const char *picture_name);
#endif
#ifndef NOPROTO_fx_raise_shields_full
void fx_raise_shields_full(void);
#endif
#ifndef NOPROTO_fx_free_explosions
void fx_free_explosions(void);
#endif
#ifndef NOPROTO_fx_restore_textures
void fx_restore_textures(CombatShip *ship);
#endif
#ifndef NOPROTO_fx_apply_damage_textures
void fx_apply_damage_textures(CombatShip *ship);
#endif
#ifndef NOPROTO_fx_update_ship_explosions
void fx_update_ship_explosions(void);
#endif
#ifndef NOPROTO_fx_free_ship_explosions
void fx_free_ship_explosions(void);
#endif
#ifndef NOPROTO_fx_cloak_begin
void fx_cloak_begin(CombatShip *ship);
#endif
#ifndef NOPROTO_fx_decloak_begin
void fx_decloak_begin(CombatShip *ship);
#endif
#ifndef NOPROTO_fx_update_cloak
void fx_update_cloak(CombatShip *ship);
#endif
#ifndef NOPROTO_fx_set_cloak_level
void fx_set_cloak_level(CombatShip *ship, int cloak_level);
#endif
#ifndef NOPROTO_fx_cloak_expire
void fx_cloak_expire(CombatShip *ship);
#endif
#ifndef NOPROTO_fx_update_self_destruct
void fx_update_self_destruct(void);
#endif
#ifndef NOPROTO_fx_morph_step
void fx_morph_step(CombatShip *ship,char reverse);
#endif
#ifndef NOPROTO_fx_morph_reset
void fx_morph_reset(CombatShip *ship);
#endif
#ifndef NOPROTO_fx_free_tactics
void fx_free_tactics(void);
#endif
#ifndef NOPROTO_fx_explosion_start
void fx_explosion_start(CombatShip *ship);
#endif
#ifndef NOPROTO_fx_explosion_step
void fx_explosion_step(CombatShip *ship);
#endif
#ifndef NOPROTO_fx_apply_damage_texture
void fx_apply_damage_texture(CombatShip *ship, int tex_idx);
#endif
#ifndef NOPROTO_fx_load_explosions
void fx_load_explosions(void);
#endif
#ifndef NOPROTO_fx_detonation_countdown
void fx_detonation_countdown(CombatShip *ship);
#endif
#ifndef NOPROTO_fx_ship_destroyed
void fx_ship_destroyed(CombatShip *ship);
#endif
#ifndef NOPROTO_fx_load_damage_textures
Damage *fx_load_damage_textures(char *file_name);
#endif
#ifndef NOPROTO_geoload_load_shield_animation
void geoload_load_shield_animation(CombatShip *ship,char *file_name);
#endif
#ifndef NOPROTO_geoload_free_ship_animation
void geoload_free_ship_animation(CombatShip *ship);
#endif
#ifndef NOPROTO_geoload_place_ship
void geoload_place_ship(CombatShip *ship,float *position);
#endif
#ifndef NOPROTO_geoload_set_ship_angles
void geoload_set_ship_angles(CombatShip *ship,int angle_x,int angle_y,int angle_z);
#endif
#ifndef NOPROTO_geoload_update_ship
void geoload_update_ship(CombatShip *ship);
#endif
#ifndef NOPROTO_geoload_select_target
CombatShip *geoload_select_target(int slot);
#endif
#ifndef NOPROTO_geoload_cycle_target
CombatShip *geoload_cycle_target(int direction);
#endif
#ifndef NOPROTO_geoload_free_billboard
void geoload_free_billboard(ShipBillboard *billboard,int keep_geometry);
#endif
#ifndef NOPROTO_geoload_free_combat
void geoload_free_combat(void);
#endif
#ifndef NOPROTO_geoload_set_battle_scripts
void geoload_set_battle_scripts(CombatShip *ship,ListNode *scripts);
#endif
#ifndef NOPROTO_geoload_update_ship_map_cells
void geoload_update_ship_map_cells(void);
#endif
#ifndef NOPROTO_geoload_classify_combat_model
int geoload_classify_combat_model(char *resource_name,uint *object_flags);
#endif
#ifndef NOPROTO_geoload_type_has_several
bool geoload_type_has_several(int);
#endif
#ifndef NOPROTO_geoload_base_name
ShipBillboard *geoload_base_name(char *name);
#endif
#ifndef NOPROTO_geoload_create_combat
void geoload_create_combat(void);
#endif
#ifndef NOPROTO_geoload_remove_ship
void geoload_remove_ship(CombatShip *ship);
#endif
#ifndef NOPROTO_geoload_create_combat_ship
CombatShip *geoload_create_combat_ship(int ship_type, uint load_flags, char *tactics_filename, int shield_variant);
#endif
#ifndef NOPROTO_geoload_load_combat_screen
void geoload_load_combat_screen(int room_id);
#endif
#ifndef NOPROTO_geoload_print_settings
void geoload_print_settings(void);
#endif
#ifndef NOPROTO_geoload_tactics_file
const char * geoload_tactics_file(Object *);
#endif
#ifndef NOPROTO_gl_reset_timers
void gl_reset_timers(SHIPUNIT *self);
#endif
#ifndef NOPROTO_gl_palette_queue
void gl_palette_queue(int first, int count, char *rgb);
#endif
#ifndef NOPROTO_gl_palette_flush
void gl_palette_flush(void);
#endif
#ifndef NOPROTO_gl_palette_queue_init
void gl_palette_queue_init(void);
#endif
#ifndef NOPROTO_gl_palette_rotate
void gl_palette_rotate(int from, int to);
#endif
#ifndef NOPROTO_gl_update_diagram_colors
void gl_update_diagram_colors(Panel *page);
#endif
#ifndef NOPROTO_gl_diagram_slot_store
void gl_diagram_slot_store(int *slot,EngineeringUnit *unit);
#endif
#ifndef NOPROTO_gl_panel_light
void gl_panel_light(int light, int on);
#endif
#ifndef NOPROTO_gl_debug_stub_c
void gl_debug_stub_c(void);
#endif
#ifndef NOPROTO_gl_init_power_block
void gl_init_power_block(SHIPUNIT *self,ShipPower *power);
#endif
#ifndef NOPROTO_gl_draw_power_columns
void gl_draw_power_columns(ShipPower *self);
#endif
#ifndef NOPROTO_gl_draw_changed_gauges
void gl_draw_changed_gauges(Panel *page);
#endif
#ifndef NOPROTO_gl_ship_create
SHIPUNIT *gl_ship_create(CombatShip *ship);
#endif
#ifndef NOPROTO_gl_reset_all_damage
void gl_reset_all_damage(void);
#endif
#ifndef NOPROTO_help_reset_bindings
void help_reset_bindings(void);
#endif
#ifndef NOPROTO_help_key_label
char *help_key_label(int key);
#endif
#ifndef NOPROTO_help_draw_screen
void help_draw_screen(void);
#endif
#ifndef NOPROTO_help_draw_bindings
void help_draw_bindings(void);
#endif
#ifndef NOPROTO_help_draw_binding_row
void help_draw_binding_row(int row,char *key_text,char *action_text,char highlighted);
#endif
#ifndef NOPROTO_help_restore_combat_view
void help_restore_combat_view(void);
#endif
#ifndef NOPROTO_help_bottom_buttons
bool help_bottom_buttons(MouseState *mouse);
#endif
#ifndef NOPROTO_help_mark_duplicate
void help_mark_duplicate(int row);
#endif
#ifndef NOPROTO_help_option_switches
void help_option_switches(MouseState *mouse);
#endif
#ifndef NOPROTO_help_draw_switch
void help_draw_switch(int top,int bottom,int right_chosen,char *left_text,char *right_text);
#endif
#ifndef NOPROTO_help_play_sound
void help_play_sound(int sound);
#endif
#ifndef NOPROTO_help_load_options
void help_load_options(void);
#endif
#ifndef NOPROTO_help_format_string
void help_format_string(int out,int format,int text);
#endif
#ifndef NOPROTO_help_format_float
void help_format_float(int out,int format,float value);
#endif
#ifndef NOPROTO_help_format_int
void help_format_int(int out,int format,int value);
#endif
#ifndef NOPROTO_bios_key_wait
extern "C" int bios_key_wait(void);
#endif
#ifndef NOPROTO_help_fatal_exit
extern "C" void help_fatal_exit(void);
#endif
#ifndef NOPROTO_help_setup_viewport
void help_setup_viewport(void);
#endif
#ifndef NOPROTO_help_save_options
void help_save_options(void);
#endif
#ifndef NOPROTO_help_find_duplicates
bool help_find_duplicates(void);
#endif
#ifndef NOPROTO_help_draw_detail_status
void help_draw_detail_status(void);
#endif
#ifndef NOPROTO_holodeck_menu_cancel
int holodeck_menu_cancel(void);
#endif
#ifndef NOPROTO_holodeck_create_exit_button
void holodeck_create_exit_button(NewwinsWindow *parent);
#endif
#ifndef NOPROTO_holodeck_run
int holodeck_run(void);
#endif
#ifndef NOPROTO_huft_free
int huft_free(struct huft *t);
#endif
#ifndef NOPROTO_inflate_codes
int inflate_codes(struct huft *tl, struct huft *td, int bl, int bd);
#endif
#ifndef NOPROTO_inflate_stored
int inflate_stored(void);
#endif
#ifndef NOPROTO_inflate_fixed
int inflate_fixed(void);
#endif
#ifndef NOPROTO_inflate_dynamic
int inflate_dynamic(void);
#endif
#ifndef NOPROTO_inflate_block
int inflate_block(int *e);
#endif
#ifndef NOPROTO_inflate
int inflate(void);
#endif
#ifndef NOPROTO_inflate_free
int inflate_free(void);
#endif
#ifndef NOPROTO_key_poll_raw
int key_poll_raw(void);
#endif
#ifndef NOPROTO_key_read
uint key_read(void);
#endif
#ifndef NOPROTO_key_read_last
short key_read_last(void);
#endif
#ifndef NOPROTO_key_read_one
short key_read_one(void);
#endif
#ifndef NOPROTO_key_read_scancode
int key_read_scancode(void);
#endif
#ifndef NOPROTO_key_read_struct
struct KeyState;
KeyState *key_read_struct(void);
#endif
#ifndef NOPROTO_key_to_binding_slot
int key_to_binding_slot(int key);
#endif
#ifndef NOPROTO_key_to_command_code
byte *key_to_command_code(KeyState *key);
#endif
#ifndef NOPROTO_keypad_held_list
byte *keypad_held_list(void);
#endif
#ifndef NOPROTO_lib3d_stock_fail_line
byte *lib3d_stock_fail_line(int action, int obj_id, uint flags);
#endif
#ifndef NOPROTO_load_savegame
int load_savegame(int slot);
#endif
#ifndef NOPROTO_load_screen
void load_screen(int screen,char reload);
#endif
#ifndef NOPROTO_load_world
bool load_world(int world, char reload);
#endif
#ifndef NOPROTO_loader_alloc_entry
MajorOrd *loader_alloc_entry(char **cursor);
#endif
#ifndef NOPROTO_loader_command_record
CommandR *loader_command_record(CommandRecord *record);
#endif
#ifndef NOPROTO_loader_load_object_file
Object *loader_load_object_file(const char *filename);
#endif
#ifndef NOPROTO_loader_load_phaser_file
PhaserData *loader_load_phaser_file(int id);
#endif
#ifndef NOPROTO_loader_load_phaser_map
int *loader_load_phaser_map(int world);
#endif
#ifndef NOPROTO_loader_read_alter
AlterR *loader_read_alter(AlterRecord *record);
#endif
#ifndef NOPROTO_loader_read_beamdown
BeamR *loader_read_beamdown(BeamdownRecord *record);
#endif
#ifndef NOPROTO_loader_read_choice
ChoiceR *loader_read_choice(ChoiceRecord *record);
#endif
#ifndef NOPROTO_loader_read_communicate
CommR *loader_read_communicate(CommunicateRecord *record);
#endif
#ifndef NOPROTO_loader_read_condition
Cond *loader_read_condition(ConditionRecord *record);
#endif
#ifndef NOPROTO_loader_read_conversation
ConvR *loader_read_conversation(ConversationRecord *record);
#endif
#ifndef NOPROTO_loader_read_descriptions
Desc *loader_read_descriptions(char *record);
#endif
#ifndef NOPROTO_loader_read_entry_list
ListNode *loader_read_entry_list(char **cursor);
#endif
#ifndef NOPROTO_loader_read_general
GeneralR *loader_read_general(GeneralRecord *record);
#endif
#ifndef NOPROTO_loader_read_object_header
Object *loader_read_object_header(ObjectRecord *record);
#endif
#ifndef NOPROTO_loader_read_path
PathR *loader_read_path(PathRecord *record);
#endif
#ifndef NOPROTO_loader_read_planet
PlanetR *loader_read_planet(PlanetRecord *record);
#endif
#ifndef NOPROTO_loader_read_reaction
ReactR *loader_read_reaction(ReactionRecord *record);
#endif
#ifndef NOPROTO_loader_read_screen
ScreenR *loader_read_screen(ScreenRecord *record);
#endif
#ifndef NOPROTO_loader_read_trigger
TriggerR *loader_read_trigger(TriggerRecord *record);
#endif
#ifndef NOPROTO_loader_skip_result_1119
Result *loader_skip_result_1119(void *record);
#endif
#ifndef NOPROTO_loader_skip_result_1121
Result *loader_skip_result_1121(void *record);
#endif
#ifndef NOPROTO_main_loop
void main_loop(void);
#endif
#ifndef NOPROTO_mech_engineering_frame
int mech_engineering_frame(void);
#endif
#ifndef NOPROTO_mech_run_engineering_panels
uint mech_run_engineering_panels(void);
#endif
#ifndef NOPROTO_mech_space_toggle_button
void mech_space_toggle_button(PanelToggle *item);
#endif
#ifndef NOPROTO_mech_autopower_button
void mech_autopower_button(PanelToggle *item);
#endif
#ifndef NOPROTO_mech_toggle_tactical_delegate
void mech_toggle_tactical_delegate(PanelToggle *button);
#endif
#ifndef NOPROTO_mech_toggle_engineering_delegate
void mech_toggle_engineering_delegate(PanelToggle *button);
#endif
#ifndef NOPROTO_mech_engineering_free
void mech_engineering_free(void);
#endif
#ifndef NOPROTO_mech_panels_hide
void mech_panels_hide(void);
#endif
#ifndef NOPROTO_mech_panels_show
void mech_panels_show(void);
#endif
#ifndef NOPROTO_mech_draw_unit_info
void mech_draw_unit_info(EngineeringUnit *unit,char force);
#endif
#ifndef NOPROTO_mech_check_game_over
int mech_check_game_over(int code);
#endif
#ifndef NOPROTO_mech_build_controls
bool mech_build_controls(void);
#endif
#ifndef NOPROTO_mech_engineering_create
EngEnv *mech_engineering_create(void);
#endif
#ifndef NOPROTO_mech_engineering_destroy
bool mech_engineering_destroy(void);
#endif
#ifndef NOPROTO_mech_engineering_close
bool mech_engineering_close(void);
#endif
#ifndef NOPROTO_mech_engineering_open
bool mech_engineering_open(void);
#endif
#ifndef NOPROTO_mech_load_bitmaps
void *mech_load_bitmaps(char *file_name);
#endif
#ifndef NOPROTO_menu_update_pickup
void menu_update_pickup(CombatShip *obj);
#endif
#ifndef NOPROTO_menu_draw_target_arrow
void menu_draw_target_arrow(void);
#endif
#ifndef NOPROTO_menu_scale_model
void menu_scale_model(Object3D *object,float scale);
#endif
#ifndef NOPROTO_menu_find_heading
MenuHeading *menu_find_heading(TacticMenu *operands);
#endif
#ifndef NOPROTO_menu_find_heading_by_id
int menu_find_heading_by_id(int target_id);
#endif
#ifndef NOPROTO_menu_find_button
int menu_find_button(TacticMenu *operands);
#endif
#ifndef NOPROTO_menu_heading_open
void menu_heading_open(MenuHeading *button);
#endif
#ifndef NOPROTO_menu_heading_close
void menu_heading_close(MenuHeading *button);
#endif
#ifndef NOPROTO_menu_add_button
void menu_add_button(TacticMenu *operands);
#endif
#ifndef NOPROTO_menu_remove_button
void menu_remove_button(TacticMenu *operands);
#endif
#ifndef NOPROTO_menu_add_heading
void menu_add_heading(TacticMenu *operands);
#endif
#ifndef NOPROTO_menu_remove_heading
void menu_remove_heading(int target_id);
#endif
#ifndef NOPROTO_menu_rebuild_list
void menu_rebuild_list(void);
#endif
#ifndef NOPROTO_menu_draw_list
void menu_draw_list(void);
#endif
#ifndef NOPROTO_mono_debug_enabled
char mono_debug_enabled(void);
#endif
#ifndef NOPROTO_mono_debug_init
void mono_debug_init(void);
#endif
#ifndef NOPROTO_mono_debug_shutdown
void mono_debug_shutdown(void);
#endif
#ifndef NOPROTO_mono_draw_background
void mono_draw_background(void);
#endif
#ifndef NOPROTO_mono_dropdown
void mono_dropdown(MonoMenu *menu,int x);
#endif
#ifndef NOPROTO_mono_menu_add
MonoMenu *mono_menu_add(char *label,void *action,MonoMenu *parent);
#endif
#ifndef NOPROTO_mono_menu_modal_loop
byte mono_menu_modal_loop(void);
#endif
#ifndef NOPROTO_mono_menubar_click
void mono_menubar_click(int column);
#endif
#ifndef NOPROTO_mono_mouse_reset
void mono_mouse_reset(MouseState *mouse);
#endif
#ifndef NOPROTO_mono_poll_ui
void mono_poll_ui(void);
#endif
#ifndef NOPROTO_mono_print
void mono_print(char *format,...);
#endif
#ifndef NOPROTO_mono_prompt
int mono_prompt(char *message,char *initial,char *result,int length);
#endif
#ifndef NOPROTO_mono_redraw_all
void mono_redraw_all(void);
#endif
#ifndef NOPROTO_mono_text_entry
bool mono_text_entry(int x,char y,char *initial,char *result,int length);
#endif
#ifndef NOPROTO_mono_window_at_pointer
MonoWindow *mono_window_at_pointer(void);
#endif
#ifndef NOPROTO_mouse_hide
void mouse_hide(void);
#endif
#ifndef NOPROTO_mouse_init
int mouse_init(void);
#endif
#ifndef NOPROTO_mouse_poll
void mouse_poll(MouseState *state);
#endif
#ifndef NOPROTO_mouse_press_info
ushort mouse_press_info(char buttons,ushort *out_x,ushort *out_y,int *out_time);
#endif
#ifndef NOPROTO_mouse_release_info
ushort mouse_release_info(char buttons,ushort *out_x,ushort *out_y,int *out_time);
#endif
#ifndef NOPROTO_mouse_show
void mouse_show(void);
#endif
#ifndef NOPROTO_movie_table_free
void movie_table_free(void);
#endif
#ifndef NOPROTO_movie_filename_by_id
void movie_filename_by_id(int movie_id, char *out_filename);
#endif
#ifndef NOPROTO_movie_list_seen
void movie_list_seen(int *out_count, int *out_items, int max_count);
#endif
#ifndef NOPROTO_movie_play_by_id
void movie_play_by_id(int movie_id);
#endif
#ifndef NOPROTO_movie_static_init
void movie_static_init(void);
#endif
#ifndef NOPROTO_movie_mark_seen
void movie_mark_seen(char *filename);
#endif
#ifndef NOPROTO_movie_table_load
void movie_table_load(void);
#endif
#ifndef NOPROTO_movie_play
void movie_play(char *filename);
#endif
#ifndef NOPROTO_movie_play_cinematic_sequence
bool movie_play_cinematic_sequence(char *filename);
#endif
#ifndef NOPROTO_newwins_free_images
void newwins_free_images(void);
#endif
#ifndef NOPROTO_newwins_restore_saved
void newwins_restore_saved(const WindowBackingStore *backing, const WindowRect *rect);
#endif
#ifndef NOPROTO_newwins_compare_order
int newwins_compare_order(int *first,int *second);
#endif
#ifndef NOPROTO_newwins_sort
void newwins_sort(int *table, unsigned count, int size, code *compare);
#endif
#ifndef NOPROTO_newwins_refresh_and_paint
void newwins_refresh_and_paint(int *result);
#endif
#ifndef NOPROTO_newwins_discard_backgrounds
void newwins_discard_backgrounds(int);
#endif
#ifndef NOPROTO_newwins_run_window_events
int newwins_run_window_events(NewwinsWindow *context, int mode);
#endif
#ifndef NOPROTO_newwins_button_draw
int newwins_button_draw(NewwinsButton *button,WinHandler *item,int pressed);
#endif
#ifndef NOPROTO_newwins_button_press
int newwins_button_press(NewwinsButton *button,WinHandler *item,WinInput *event);
#endif
#ifndef NOPROTO_newwins_button_hover
int newwins_button_hover(NewwinsButton *button,WinHandler *item,WinInput *event);
#endif
#ifndef NOPROTO_newwins_icon_file
char *newwins_icon_file(int id);
#endif
#ifndef NOPROTO_newwins_frame_drag
int newwins_frame_drag(NewwinsWindow *window,WinHandler *item,WinInput *event);
#endif
#ifndef NOPROTO_newwins_frame_drop
int newwins_frame_drop(NewwinsWindow *, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_newwins_frame_grab
int newwins_frame_grab(NewwinsWindow *, WinHandler *handler, WinInput *input);
#endif
#ifndef NOPROTO_newwins_return_arg
int newwins_return_arg(NewwinsWindow *window,WinHandler *item,WinInput *event);
#endif
#ifndef NOPROTO_newwins_popup_draw_row
int newwins_popup_draw_row(NewwinsWindow *window, WinHandler *handler);
#endif
#ifndef NOPROTO_newwins_key_is_escape
int newwins_key_is_escape(NewwinsWindow *window,WinHandler *item,WinInput *event);
#endif
#ifndef NOPROTO_newwins_build_popup_menu
struct PopupMenu;
struct PopupMenuRow;
PopupMenuWindow *newwins_build_popup_menu(PopupMenu *menu, int left, int top, PopupMenuRow *rows, int row_count);
#endif
#ifndef NOPROTO_newwins_talk_set_position
void newwins_talk_set_position(int x, int y, Sprite *hidden_sprite);
#endif
#ifndef NOPROTO_newwins_talk_set_stand_in
void newwins_talk_set_stand_in(Sprite *sprite, int speaker);
#endif
#ifndef NOPROTO_newwins_draw_lines
int newwins_draw_lines(NewwinsWindow *window, WinHandler *handler);
#endif
#ifndef NOPROTO_newwins_draw_portrait
int newwins_draw_portrait(NewwinsWindow *window, WinHandler *handler);
#endif
#ifndef NOPROTO_newwins_dialog_event
int newwins_dialog_event(NewwinsWindow *window,WinHandler *item,WinInput *event);
#endif
#ifndef NOPROTO_newwins_talk_tick
int newwins_talk_tick(TalkWindow *window);
#endif
#ifndef NOPROTO_newwins_scroll_enter
int newwins_scroll_enter(NewwinsWindow *window,WinHandler *handler);
#endif
#ifndef NOPROTO_newwins_scroll_leave
int newwins_scroll_leave(NewwinsWindow *window,WinHandler *handler);
#endif
#ifndef NOPROTO_newwins_scroll_set_area
void newwins_scroll_set_area(int left,int top,int right,int bottom, int buttons_x,int buttons_y);
#endif
#ifndef NOPROTO_newwins_scroll_up
int newwins_scroll_up(NewwinsButton *button);
#endif
#ifndef NOPROTO_newwins_scroll_down
int newwins_scroll_down(NewwinsButton *button);
#endif
#ifndef NOPROTO_newwins_scroll_clear
int newwins_scroll_clear(NewwinsWindow *window);
#endif
#ifndef NOPROTO_newwins_scroll_draw
int newwins_scroll_draw(NewwinsWindow *window, WinHandler *, WinInput *hover);
#endif
#ifndef NOPROTO_newwins_scroll_key
int newwins_scroll_key(NewwinsWindow *window,WinHandler *item,WinInput *event);
#endif
#ifndef NOPROTO_newwins_draw_answer
int newwins_draw_answer(NewwinsWindow *window, WinHandler *handler);
#endif
#ifndef NOPROTO_newwins_set_resource_path
void newwins_set_resource_path(char *path);
#endif
#ifndef NOPROTO_newwins_register_directory
void newwins_register_directory(char *directory_path, int directory_code);
#endif
#ifndef NOPROTO_newwins_register_resource
void newwins_register_resource(char *name);
#endif
#ifndef NOPROTO_newwins_icon_map
void newwins_icon_map(void);
#endif
#ifndef NOPROTO_object_crew_hit_effect
void object_crew_hit_effect(Sprite *sprite, int crew, int effect);
#endif
#ifndef NOPROTO_object_diff_alloc
void *object_diff_alloc(int bytes, const char *);
#endif
#ifndef NOPROTO_object_find
Object *object_find(int id);
#endif
#ifndef NOPROTO_object_find_action_square
Object *object_find_action_square(int region);
#endif
#ifndef NOPROTO_object_find_counter
CounterDiff *object_find_counter(Diff *diff, int order, int slot);
#endif
#ifndef NOPROTO_object_find_loaded
Object *object_find_loaded(int id);
#endif
#ifndef NOPROTO_object_first_crew
int object_first_crew(ListNode *team);
#endif
#ifndef NOPROTO_object_free_diffs
void object_free_diffs(void);
#endif
#ifndef NOPROTO_object_has_counter_diff
bool object_has_counter_diff(int id);
#endif
#ifndef NOPROTO_object_is_required
bool object_is_required(int id);
#endif
#ifndef NOPROTO_object_load
Object *object_load(int id);
#endif
#ifndef NOPROTO_object_move_in_galaxy
void object_move_in_galaxy(void);
#endif
#ifndef NOPROTO_object_queue_delayed
void object_queue_delayed(CTX *ctx, int queue);
#endif
#ifndef NOPROTO_object_queue_nonempty
char object_queue_nonempty(void);
#endif
#ifndef NOPROTO_object_read_diff_chunks
void object_read_diff_chunks(FILE *file);
#endif
#ifndef NOPROTO_object_save_all_diffs
void object_save_all_diffs(void);
#endif
#ifndef NOPROTO_object_talk_fallback
void object_talk_fallback(int speaker, Object *object);
#endif
#ifndef NOPROTO_object_timer_tick
void object_timer_tick(void);
#endif
#ifndef NOPROTO_object_unload_all
void object_unload_all(void);
#endif
#ifndef NOPROTO_object_walk_done
void object_walk_done(void *walker);
#endif
#ifndef NOPROTO_object_who_can
ListNode *object_who_can(dword ability);
#endif
#ifndef NOPROTO_object_write_diff
void object_write_diff(FILE *file);
#endif
#ifndef NOPROTO_phasanim_open_beam_window
NewwinsWindow *phasanim_open_beam_window(ScreenPoint *from,ScreenPoint *to);
#endif
#ifndef NOPROTO_phasanim_beam_ctor
PhaserBeam *phasanim_beam_ctor(PhaserBeam *self);
#endif
#ifndef NOPROTO_phasanim_draw_beam
struct PhaserBeam;
#endif
#ifndef NOPROTO_screen_point_destructor
int screen_point_destructor(void *self,int flags);
#endif
#ifndef NOPROTO_phasanim_static_init
void phasanim_static_init(void);
#endif
#ifndef NOPROTO_reactor_warning
void reactor_warning(int side, int countdown, unsigned int stage);
#endif
#ifndef NOPROTO_regions_count_replay_pages
void regions_count_replay_pages(void);
#endif
#ifndef NOPROTO_regions_load_screen
void regions_load_screen(int world, int screen);
#endif
#ifndef NOPROTO_resmgr_close_archive
void resmgr_close_archive(void);
#endif
#ifndef NOPROTO_resmgr_exists
bool resmgr_exists(char *res_name);
#endif
#ifndef NOPROTO_resmgr_load
void *resmgr_load(const char *res_name, int *out_size);
#endif
#ifndef NOPROTO_resmgr_stream_open
int resmgr_stream_open(char *res_name, int *out_size);
#endif
#ifndef NOPROTO_resmgr_stream_read
uint resmgr_stream_read(int handle, void *dst_buf, int byte_count);
#endif
#ifndef NOPROTO_resmgr_stream_seek
void resmgr_stream_seek(int handle, int offset, int origin);
#endif
#ifndef NOPROTO_resmgr_stream_close
void resmgr_stream_close(int handle);
#endif
#ifndef NOPROTO_resmgr_background_start
void *resmgr_background_start(char *res_name);
#endif
#ifndef NOPROTO_resmgr_background_finish
void resmgr_background_finish(void);
#endif
#ifndef NOPROTO_resmgr_background_read
int resmgr_background_read(int target_ticks, int *bytes_loaded_out);
#endif
#ifndef NOPROTO_resmgr_init
void resmgr_init(void (*pump)(int));
#endif
#ifndef NOPROTO_resmgr_free
void resmgr_free(void *res_buf);
#endif
#ifndef NOPROTO_result_alter
int result_alter(CTX *ctx, AlterR *result);
#endif
#ifndef NOPROTO_result_beamdown
int result_beamdown(CTX *ctx, BeamR *result);
#endif
#ifndef NOPROTO_result_check_condition
unsigned result_check_condition(CTX *ctx, Cond *condition);
#endif
#ifndef NOPROTO_result_choice
int result_choice(CTX *ctx, ChoiceR *result);
#endif
#ifndef NOPROTO_result_command
int result_command(CTX *ctx, CommandR *result);
#endif
#ifndef NOPROTO_result_communicate
int result_communicate(CTX *ctx, CommR *result);
#endif
#ifndef NOPROTO_result_conversation
int result_conversation(CTX *ctx, ConvR *result);
#endif
#ifndef NOPROTO_result_encounter
int result_encounter(CTX *ctx, Result *result);
#endif
#ifndef NOPROTO_result_free_entry_list
void result_free_entry_list(ListNode *entries);
#endif
#ifndef NOPROTO_result_general
int result_general(CTX *ctx, GeneralR *result);
#endif
#ifndef NOPROTO_result_path
int result_path(CTX *ctx, PathR *result);
#endif
#ifndef NOPROTO_result_planet
int result_planet(CTX *ctx, PlanetR *result);
#endif
#ifndef NOPROTO_result_reaction
int result_reaction(CTX *ctx, ReactR *result);
#endif
#ifndef NOPROTO_result_screen
int result_screen(CTX *ctx, ScreenR *result);
#endif
#ifndef NOPROTO_result_trigger
int result_trigger(CTX *ctx, TriggerR *result);
#endif
#ifndef NOPROTO_result_within_distance
char result_within_distance(int distance, int x1, int y1, int x2, int y2);
#endif
#ifndef NOPROTO_saveio_aststat
int saveio_aststat(FILE *stream,int size);
#endif
#ifndef NOPROTO_saveio_compstat
int saveio_compstat(FILE *stream,int size);
#endif
#ifndef NOPROTO_saveio_conversations
int saveio_conversations(FILE *file, int mode);
#endif
#ifndef NOPROTO_saveio_enterprise
int saveio_enterprise(FILE *file,int loading);
#endif
#ifndef NOPROTO_saveio_globals
int saveio_globals(FILE *file, int mode);
#endif
#ifndef NOPROTO_saveio_objects
dword saveio_objects(FILE *file, int mode);
#endif
#ifndef NOPROTO_saveio_screen_regions
int saveio_screen_regions(FILE *f, int size);
#endif
#ifndef NOPROTO_saveio_travel_history
int saveio_travel_history(FILE *f, int size);
#endif
#ifndef NOPROTO_saveio_videos
int saveio_videos(FILE *fp, int count);
#endif
#ifndef NOPROTO_scanner_messages_create
void scanner_messages_create(void);
#endif
#ifndef NOPROTO_scanner_messages_free
void scanner_messages_free(void);
#endif
#ifndef NOPROTO_scanner_add_message
void scanner_add_message(int ship,char *text);
#endif
#ifndef NOPROTO_scanner_set_flag
void scanner_set_flag(int bit);
#endif
#ifndef NOPROTO_scanner_clear_flag
void scanner_clear_flag(int bit);
#endif
#ifndef NOPROTO_scanner_draw_messages
void scanner_draw_messages(int ship_index);
#endif
#ifndef NOPROTO_scanner_draw_number_cell
void scanner_draw_number_cell(PanelLabel *cell,int value,int color);
#endif
#ifndef NOPROTO_scanner_draw_text_cell
void scanner_draw_text_cell(PanelLabel *cell,char *text,int color);
#endif
#ifndef NOPROTO_scanner_show_target_side
uint scanner_show_target_side(void);
#endif
#ifndef NOPROTO_scanner_queue_ship_texts
void scanner_queue_ship_texts(void);
#endif
#ifndef NOPROTO_scanner_bearing_to_ship
void scanner_bearing_to_ship(CombatShip *from_ship,CombatShip *to_ship,int *out_heading,int *out_pitch);
#endif
#ifndef NOPROTO_scanner_grid_cell_class
uint scanner_grid_cell_class(CombatShip *ship,CombatShip *other_ship);
#endif
#ifndef NOPROTO_scanner_draw_readout
void scanner_draw_readout(int view);
#endif
#ifndef NOPROTO_scanner_draw_shields
void scanner_draw_shields(void);
#endif
#ifndef NOPROTO_screen_build_object_list
WorldScreen *screen_build_object_list(int screen, ListNode *screens);
#endif
#ifndef NOPROTO_screen_free_sprites
void screen_free_sprites(ListNode *list);
#endif
#ifndef NOPROTO_screen_load_crew_and_inventory
void screen_load_crew_and_inventory(void);
#endif
#ifndef NOPROTO_screen_load_world_tables
ListNode *screen_load_world_tables(int world);
#endif
#ifndef NOPROTO_screen_place_away_team
void screen_place_away_team(ListNode *team, char keep, char place, int position);
#endif
#ifndef NOPROTO_screenio_add_buttons
void screenio_add_buttons(Panel *panel, unsigned int lo, unsigned int hi, int *count);
#endif
#ifndef NOPROTO_screenio_add_texts
void screenio_add_texts(Panel *panel, unsigned int lo, unsigned int hi, int *count);
#endif
#ifndef NOPROTO_screenio_add_text
void screenio_add_text(Panel *panel, int index, int *count);
#endif
#ifndef NOPROTO_screenio_add_live_texts
void screenio_add_live_texts(Panel *panel, unsigned int lo, unsigned int hi, int *count);
#endif
#ifndef NOPROTO_screenio_add_button
void screenio_add_button(Panel *panel, int index, int *count);
#endif
#ifndef NOPROTO_screenio_link_ring
void screenio_link_ring(Panel *panel, unsigned int lo, unsigned int hi);
#endif
#ifndef NOPROTO_screenio_add_gauges
void screenio_add_gauges(Panel *panel, unsigned int lo, unsigned int hi, int *count);
#endif
#ifndef NOPROTO_screenio_add_checkboxes
void screenio_add_checkboxes(Panel *panel, unsigned int lo, unsigned int hi, int *count);
#endif
#ifndef NOPROTO_screenio_add_picture
void screenio_add_picture(Panel *panel, int index, int *count);
#endif
#ifndef NOPROTO_screenio_add_sensor
void screenio_add_sensor(Panel *panel, int index, int *count);
#endif
#ifndef NOPROTO_screenio_add_toggle
void screenio_add_toggle(Panel *panel, int index, int *count);
#endif
#ifndef NOPROTO_screenio_add_animations
void screenio_add_animations(Panel *panel, unsigned int lo, unsigned int hi, int *count);
#endif
#ifndef NOPROTO_screenio_add_text_buttons
void screenio_add_text_buttons(Panel *panel, unsigned int lo, unsigned int hi, int *count);
#endif
#ifndef NOPROTO_screenio_add_tabs
void screenio_add_tabs(Panel *panel, unsigned int lo, unsigned int hi, int *count);
#endif
#ifndef NOPROTO_screenio_release_other_items
void screenio_release_other_items(PanelItem *self);
#endif
#ifndef NOPROTO_shields_start
void shields_start(CombatShip *ship, void *pos, int side);
#endif
#ifndef NOPROTO_ship_power_percent
int ship_power_percent(SHIPUNIT *ship);
#endif
#ifndef NOPROTO_ship_shield_percent
int ship_shield_percent(SHIPUNIT *ship);
#endif
#ifndef NOPROTO_shiploop_default_body
int shiploop_default_body(void);
#endif
#ifndef NOPROTO_shiploop_default_station
int shiploop_default_station(void);
#endif
#ifndef NOPROTO_shiploop_default_moon
int shiploop_default_moon(void);
#endif
#ifndef NOPROTO_shiploop_default_planet
int shiploop_default_planet(void);
#endif
#ifndef NOPROTO_shiploop_default_system
int shiploop_default_system(void);
#endif
#ifndef NOPROTO_shiploop_default_sector
int shiploop_default_sector(void);
#endif
#ifndef NOPROTO_shiploop_default_subtopic
int shiploop_default_subtopic(void);
#endif
#ifndef NOPROTO_shiploop_default_topic
int shiploop_default_topic(void);
#endif
#ifndef NOPROTO_shiploop_get_sound_volume
int shiploop_get_sound_volume(void);
#endif
#ifndef NOPROTO_sound_cue_play
void sound_cue_play(int cue, unsigned char flags);
#endif
#ifndef NOPROTO_sound_cue_queue
void sound_cue_queue(uint cue_id,char flags);
#endif
#ifndef NOPROTO_sound_free_sample
void sound_free_sample(DosSample *handle);
#endif
#ifndef NOPROTO_sound_is_playing
char sound_is_playing(DosSample *handle);
#endif
#ifndef NOPROTO_sound_load_sample
DosSample *sound_load_sample(char *filename, char decode, signed char loop);
#endif
DosSample *sound_open_stream(int cue, char *name, signed char loop, int loop_offset, int volume);
#ifndef NOPROTO_sounds_savegame_exists
bool sounds_savegame_exists(int filename);
#endif
#ifndef NOPROTO_sounds_lock_streamer
void sounds_lock_streamer(void);
#endif
#ifndef NOPROTO_sounds_unlock_streamer
void sounds_unlock_streamer(void);
#endif
#ifndef NOPROTO_sounds_format_of_name
byte sounds_format_of_name(char *name);
#endif
#ifndef NOPROTO_sounds_init
int sounds_init(void);
#endif
#ifndef NOPROTO_sounds_shutdown
void sounds_shutdown(void);
#endif
#ifndef NOPROTO_sound_name
int sound_name(ListNode *sample);
#endif
#ifndef NOPROTO_sound_set_pan
void sound_set_pan(DosSample *handle, uint pan);
#endif
#ifndef NOPROTO_sounds_load_ambient_track
void sounds_load_ambient_track(char *filename, char repeat, int file_offset, int volume);
#endif
#ifndef NOPROTO_sounds_enable_ambient
void sounds_enable_ambient(char enable);
#endif
#ifndef NOPROTO_sounds_ambient_playing
char sounds_ambient_playing(void);
#endif
#ifndef NOPROTO_sounds_fill_playback_buffer
int sounds_fill_playback_buffer(DosSample *sample);
#endif
#ifndef NOPROTO_sounds_start_stream
void sounds_start_stream(DosSample *sample, char state);
#endif
#ifndef NOPROTO_sounds_lock_timer
void sounds_lock_timer(void);
#endif
#ifndef NOPROTO_sounds_unlock_timer
void sounds_unlock_timer(void);
#endif
#ifndef NOPROTO_sounds_timer_tick
void sounds_timer_tick(void);
#endif
#ifndef NOPROTO_sounds_timer_tick_end
void sounds_timer_tick_end(void);
#endif
#ifndef NOPROTO_sounds_set_master_volume
void sounds_set_master_volume(int volume);
#endif
#ifndef NOPROTO_sounds_fade_volume_step
void sounds_fade_volume_step(void);
#endif
#ifndef NOPROTO_sounds_fade_palette_step
int sounds_fade_palette_step(void);
#endif
#ifndef NOPROTO_sounds_play_sprite_sound
SpriteSound * sounds_play_sprite_sound(char chunk,char size,char *name);
#endif
#ifndef NOPROTO_sounds_play_cue_blocking
void sounds_play_cue_blocking(int cue);
#endif
#ifndef NOPROTO_sound_play
void sound_play(DosSample *handle, int volume);
#endif
#ifndef NOPROTO_sounds_fade
void sounds_fade(int direction, uint what);
#endif
#ifndef NOPROTO_sounds_service
void sounds_service(void);
#endif
#ifndef NOPROTO_sound_stop
void sound_stop(DosSample *handle);
#endif
#ifndef NOPROTO_tactics_when_orientation_stub
bool tactics_when_orientation_stub(void);
#endif
#ifndef NOPROTO_tactics_when_random
bool tactics_when_random(int *args);
#endif
#ifndef NOPROTO_space_run_combat
int space_run_combat(void);
#endif
#ifndef NOPROTO_space_save_block
void space_save_block(FILE *file);
#endif
#ifndef NOPROTO_space_panels_hide
void space_panels_hide(void);
#endif
#ifndef NOPROTO_space_panels_show
void space_panels_show(void);
#endif
#ifndef NOPROTO_space_load_block
void space_load_block(FILE *file);
#endif
#ifndef NOPROTO_space_environment_create
SpcEnv *space_environment_create(void);
#endif
#ifndef NOPROTO_space_combat_open
bool space_combat_open(void);
#endif
#ifndef NOPROTO_space_combat_close
bool space_combat_close(void);
#endif
#ifndef NOPROTO_space_environment_destroy
bool space_environment_destroy(void);
#endif
#ifndef NOPROTO_tactics_when_proximity
bool tactics_when_proximity(TacticProximityCondition *condition);
#endif
#ifndef NOPROTO_tactics_when_delay
bool tactics_when_delay(TacticDeltaCondition *condition);
#endif
#ifndef NOPROTO_tactics_when_position
struct TacticPositionCondition;
unsigned char tactics_when_position(const TacticPositionCondition *condition);
#endif
#ifndef NOPROTO_tactics_when_speed
bool tactics_when_speed(TacticSpeedCondition *condition);
#endif
#ifndef NOPROTO_tactics_when_waypoint
bool tactics_when_waypoint(TacticWayCondition *condition);
#endif
#ifndef NOPROTO_spcutil_combat_loop
int spcutil_combat_loop(void);
#endif
#ifndef NOPROTO_spcutil_combat_step
void spcutil_combat_step(void);
#endif
#ifndef NOPROTO_spcutil_handle_input
unsigned char spcutil_handle_input(Panel *list);
#endif
#ifndef NOPROTO_spcutil_clear_panel
void spcutil_clear_panel(void);
#endif
#ifndef NOPROTO_spcutil_init_panels
bool spcutil_init_panels(void);
#endif
#ifndef NOPROTO_spcutil_load_bitmaps
void spcutil_load_bitmaps(void);
#endif
#ifndef NOPROTO_spcutil_free_bitmaps
void spcutil_free_bitmaps(void);
#endif
#ifndef NOPROTO_spcutil_setup_screen
void spcutil_setup_screen(void);
#endif
#ifndef NOPROTO_spcutil_ship_at_mouse
int spcutil_ship_at_mouse(MouseState *mouse);
#endif
#ifndef NOPROTO_speeches_toggle_team_cursor
int speeches_toggle_team_cursor(NewwinsWindow *widget, WinHandler *event);
#endif
#ifndef NOPROTO_speeches_transporter_mode
int speeches_transporter_mode(void);
#endif
#ifndef NOPROTO_speeches_transporter_open
void speeches_transporter_open(void);
#endif
#ifndef NOPROTO_speeches_transporter_close
void speeches_transporter_close(void);
#endif
#ifndef NOPROTO_speeches_item_take
void speeches_item_take(int index, int silent);
#endif
#ifndef NOPROTO_speeches_item_take_by_id
void speeches_item_take_by_id(int item_id);
#endif
#ifndef NOPROTO_speeches_item_return
void speeches_item_return(int index, int silent);
#endif
#ifndef NOPROTO_speeches_item_return_by_id
void speeches_item_return_by_id(int item_id);
#endif
#ifndef NOPROTO_speeches_announce_hail
int speeches_announce_hail(void);
#endif
#ifndef NOPROTO_speeches_say_line
void speeches_say_line(char *speaker,char unused1,short unused2,int text);
#endif
#ifndef NOPROTO_sprite_free_names
void sprite_free_names(void);
#endif
#ifndef NOPROTO_sprite_draw
int sprite_draw(NewwinsWindow *,WinHandler *handler);
#endif
#ifndef NOPROTO_sprite_update_all
struct SpriteTable;
#endif
#ifndef NOPROTO_screen_update_frame
void screen_update_frame(void);
#endif
#ifndef NOPROTO_mem_free
bool mem_free(void *ptr, char *file, int line);
#endif
#ifndef NOPROTO_sprite_load_names
void sprite_load_names(void);
#endif
#ifndef NOPROTO_stars_enough_memory_star
void stars_enough_memory_star(void);
#endif
#ifndef NOPROTO_startup_init
void startup_init(void);
#endif
#ifndef NOPROTO_sttng3d_debug_enter_stub
extern "C" void sttng3d_debug_enter_stub(void);
#endif
#ifndef NOPROTO_sttng3d_debug_leave_stub
extern "C" void sttng3d_debug_leave_stub(void);
#endif
#ifndef NOPROTO_sttng3d_compare_names
int sttng3d_compare_names(int a, int b);
#endif
#ifndef NOPROTO_sttng3d_alloc
extern "C" void *sttng3d_alloc(unsigned size);
#endif
#ifndef NOPROTO_sttng3d_open
extern "C" int sttng3d_open(char *path, char *mode);
#endif
#ifndef NOPROTO_sttng3d_mono_print_wrapper
void sttng3d_mono_print_wrapper(int message);
#endif
#ifndef NOPROTO_sttng3d_strcat_wrapper
extern "C" void sttng3d_strcat_wrapper(char *dst, char *src);
#endif
#ifndef NOPROTO_sttng3d_strcpy_wrapper
extern "C" void sttng3d_strcpy_wrapper(char *dst, char *src);
#endif
#ifndef NOPROTO_sttng_fatal_error
void sttng_fatal_error(int code, char *message, int unused);
#endif
#ifndef NOPROTO_tactics_do_retreat
void tactics_do_retreat(int *action);
#endif
#ifndef NOPROTO_tactics_do_cloak
void tactics_do_cloak(int *args);
#endif
#ifndef NOPROTO_tactics_attach
void tactics_attach(CombatShip *entity, char *name);
#endif
#ifndef NOPROTO_tactics_detach
void tactics_detach(CombatShip *ship);
#endif
#ifndef NOPROTO_tactics_do_unknown
void tactics_do_unknown(void);
#endif
#ifndef NOPROTO_tactics_do_debug_print
void tactics_do_debug_print(int args);
#endif
#ifndef NOPROTO_tactics_do_enable
void tactics_do_enable(int *args);
#endif
#ifndef NOPROTO_tactics_do_acquire
void tactics_do_acquire(TacticAcquireAction *action);
#endif
#ifndef NOPROTO_tactics_do_engage
void tactics_do_engage(TacticEngageAction *action);
#endif
#ifndef NOPROTO_tactics_do_fire
void tactics_do_fire(TacticFireAction *action);
#endif
#ifndef NOPROTO_tactics_do_menu
void tactics_do_menu(struct TacticMenu *menu);
#endif
#ifndef NOPROTO_tactics_do_message
void tactics_do_message(int args);
#endif
#ifndef NOPROTO_tactics_do_oppose
void tactics_do_oppose(void *args);
#endif
#ifndef NOPROTO_tactics_do_bearing
void tactics_do_bearing(void);
#endif
#ifndef NOPROTO_tactics_do_orientation
void tactics_do_orientation(TacticOrientationAction *action);
#endif
#ifndef NOPROTO_tactics_do_position
void tactics_do_position(TacticPositionAction *action);
#endif
#ifndef NOPROTO_tactics_do_speed
void tactics_do_speed(TacticSpeedAction *action);
#endif
#ifndef NOPROTO_tactics_do_story
void tactics_do_story(void);
#endif
#ifndef NOPROTO_tactics_do_system
void tactics_do_system(TacticSystemAction *action);
#endif
#ifndef NOPROTO_tactics_do_waypoint
void tactics_do_waypoint(TacticPositionAction *action);
#endif
#ifndef NOPROTO_tactics_do_clear_waypoint
void tactics_do_clear_waypoint(void);
#endif
#ifndef NOPROTO_tactics_when_fired_upon
bool tactics_when_fired_upon(void);
#endif
#ifndef NOPROTO_tactics_when_story
bool tactics_when_story(void);
#endif
#ifndef NOPROTO_tactics_when_system
bool tactics_when_system(TacticSystemCondition *condition);
#endif
#ifndef NOPROTO_talk_format_voice_name
char *talk_format_voice_name(int prefix_char, uint speaker_id, int group, int subgroup, int line_id);
#endif
#ifndef NOPROTO_talk_parse_reference
void talk_parse_reference(char *str, int *out_conv, int *out_resp);
#endif
#ifndef NOPROTO_talk_show_text_overlay
void talk_show_text_overlay(int world, int screen, int text_id);
#endif
#ifndef NOPROTO_talk_dispatch_line
void talk_dispatch_line(int world, Object *actor, int speaker_id, char *str, int voice_group, int voice_subgroup, int voice_id);
#endif
#ifndef NOPROTO_texture_hit_chance
int texture_hit_chance(CombatShip *ship);
#endif
#ifndef NOPROTO_texture_load_file
int *texture_load_file(char *file);
#endif
#ifndef NOPROTO_texture_free
void texture_free(Bitmap *texture);
#endif
#ifndef NOPROTO_texture_find_slot
Material *texture_find_slot(Model *mesh, int name);
#endif
#ifndef NOPROTO_texture_bind_animation
bool texture_bind_animation(Object3D *obj_wrapper, AnimTexture *anim_tex, char *name);
#endif
#ifndef NOPROTO_texture_grid_init
void texture_grid_init(void);
#endif
#ifndef NOPROTO_texture_grid_init_ship
void texture_grid_init_ship(CombatShip *ship,int color,int second_color);
#endif
#ifndef NOPROTO_texture_grid_draw
void texture_grid_draw(void);
#endif
#ifndef NOPROTO_texture_draw_tactical_grid
void texture_draw_tactical_grid(CombatShip **ships, int count);
#endif
#ifndef NOPROTO_texture_grid_place_ships
void texture_grid_place_ships(CombatShip **ships, unsigned int count);
#endif
#ifndef NOPROTO_texture_grid_plot_ships
void texture_grid_plot_ships(CombatShip **ships, uint count);
#endif
#ifndef NOPROTO_texture_grid_erase_ships
void texture_grid_erase_ships(CombatShip **ships, uint count);
#endif
#ifndef NOPROTO_texture_grid_zoom_out
void texture_grid_zoom_out(void);
#endif
#ifndef NOPROTO_texture_grid_zoom_in
void texture_grid_zoom_in(void);
#endif
#ifndef NOPROTO_texture_grid_erase_ship
void texture_grid_erase_ship(CombatShip *ship);
#endif
#ifndef NOPROTO_texture_ship_side_of_point
uint texture_ship_side_of_point(CombatShip *ship, float *point);
#endif
#ifndef NOPROTO_texture_ship_is_cloaked
bool texture_ship_is_cloaked(CombatShip *ship);
#endif
#ifndef NOPROTO_texture_draw_tactical_track
void texture_draw_tactical_track(CombatShip *ship, void *points, unsigned char color);
#endif
#ifndef NOPROTO_texture_grid_plot_torpedoes
void texture_grid_plot_torpedoes(void);
#endif
#ifndef NOPROTO_texture_move_billboard
void texture_move_billboard(ShipBillboard *board);
#endif
#ifndef NOPROTO_texture_angles_to_point
void texture_angles_to_point(uint *angles, Vec3f from, Vec3f to);
#endif
#ifndef NOPROTO_texture_turn_towards
void texture_turn_towards(CombatShip *ship, Vec3f *target, float *angles);
#endif
#ifndef NOPROTO_texture_anim_step
int texture_anim_step(AnimTexture *anim);
#endif
#ifndef NOPROTO_texture_avoid_collision
void texture_avoid_collision(CombatShip *ship);
#endif
#ifndef NOPROTO_texture_anim_create
AnimTexture *texture_anim_create(T3DANIM *sprt, size_t tag);
#endif
#ifndef NOPROTO_texture_anim_free
void texture_anim_free(AnimTexture *texture);
#endif
#ifndef NOPROTO_transporter_room_loop
int transporter_room_loop(void);
#endif
#ifndef NOPROTO_transprm_pad_clear
void transprm_pad_clear(int pad_slot);
#endif
#ifndef NOPROTO_transprm_pads_update
void transprm_pads_update(void);
#endif
#ifndef NOPROTO_transprm_walk_crew
void transprm_walk_crew(int slot,char entering);
#endif
#ifndef NOPROTO_transprm_draw_panels
int transprm_draw_panels(void);
#endif
#ifndef NOPROTO_transprm_selection_up
int transprm_selection_up(void);
#endif
#ifndef NOPROTO_transprm_selection_down
int transprm_selection_down(void);
#endif
#ifndef NOPROTO_transprm_redraw_destination_slots
void transprm_redraw_destination_slots(void);
#endif
#ifndef NOPROTO_transprm_scroll_destinations_up
int transprm_scroll_destinations_up(void);
#endif
#ifndef NOPROTO_transprm_scroll_destinations_down
int transprm_scroll_destinations_down(void);
#endif
#ifndef NOPROTO_transprm_equipment_clicked
int transprm_equipment_clicked(NewwinsWindow *window, WinHandler *control, WinInput *event);
#endif
#ifndef NOPROTO_transprm_crew_clicked
int transprm_crew_clicked(NewwinsWindow *window, WinHandler *control, WinInput *event);
#endif
#ifndef NOPROTO_transprm_scroll_callback
int transprm_scroll_callback(NewwinsWindow *window, WinHandler *event_unused, WinInput *user_data);
#endif
#ifndef NOPROTO_transprm_pad_clicked
int transprm_pad_clicked(NewwinsWindow *window, WinHandler *control, WinInput *event);
#endif
#ifndef NOPROTO_transprm_destination_clicked
int transprm_destination_clicked(NewwinsWindow *window, WinHandler *control, WinInput *event);
#endif
#ifndef NOPROTO_transprm_window_mouse
int transprm_window_mouse(NewwinsWindow *window,WinHandler *handler,WinInput *mouse);
#endif
#ifndef NOPROTO_transprm_energize_bar_mouse
int transprm_energize_bar_mouse(NewwinsWindow *window, WinHandler *control, WinInput *event);
#endif
#ifndef NOPROTO_transprm_exit_menu
int transprm_exit_menu(void);
#endif
#ifndef NOPROTO_transprm_map_tick
int transprm_map_tick(NewwinsWindow *tick_speech, WinHandler *unused_a, WinInput *unused_b);
#endif
#ifndef NOPROTO_transprm_map_swallow_click
int transprm_map_swallow_click(void);
#endif
#ifndef NOPROTO_transprm_toggle_map
int transprm_toggle_map(NewwinsWindow *play_click, WinHandler *control, WinInput *unused_event);
#endif
#ifndef NOPROTO_transprm_build_room_controls
void transprm_build_room_controls(NewwinsWindow *screen_window);
#endif
#ifndef NOPROTO_transprm_beam_out
void transprm_beam_out(void);
#endif
#ifndef NOPROTO_transprm_animate_sliders
void transprm_animate_sliders(void);
#endif
#ifndef NOPROTO_transprm_free_previews
void transprm_free_previews(ListNode *node);
#endif
#ifndef NOPROTO_transprm_truncate_name
byte *transprm_truncate_name(char *name);
#endif
#ifndef NOPROTO_transprm_equipment_name
byte *transprm_equipment_name(int index);
#endif
#ifndef NOPROTO_transprm_crew_name
byte *transprm_crew_name(int index);
#endif
#ifndef NOPROTO_transprm_apply_mission_team
int transprm_apply_mission_team(int difficulty);
#endif
#ifndef NOPROTO_transprm_take_equipment
void transprm_take_equipment(void);
#endif
#ifndef NOPROTO_transprm_pad_assign_crew
void transprm_pad_assign_crew(int list_index, int pad_slot);
#endif
#ifndef NOPROTO_transprm_sprite_obj
void transprm_sprite_obj(void);
#endif
#ifndef NOPROTO_tricord_mode_switch
int tricord_mode_switch(NewwinsWindow *window,WinHandler *event);
#endif
#ifndef NOPROTO_tricord_page_up
int tricord_page_up(void);
#endif
#ifndef NOPROTO_tricord_page_down
int tricord_page_down(void);
#endif
#ifndef NOPROTO_tricord_log_prev
int tricord_log_prev(void);
#endif
#ifndef NOPROTO_tricord_log_next
int tricord_log_next(void);
#endif
#ifndef NOPROTO_tricord_result_close
int tricord_result_close(void);
#endif
#ifndef NOPROTO_tricord_draw_page
int tricord_draw_page(void);
#endif
#ifndef NOPROTO_tricord_create_controls
void tricord_create_controls(NewwinsWindow *parent);
#endif
#ifndef NOPROTO_tricord_show_reading
void tricord_show_reading(int world_id, int entry_id);
#endif
#ifndef NOPROTO_tricord_run
void tricord_run(int world_id, int entry);
#endif
#ifndef NOPROTO_tricord_static_init
void tricord_static_init(void);
#endif
#ifndef NOPROTO_tricord_draw_phaser_beam
int tricord_draw_phaser_beam(void);
#endif
#ifndef NOPROTO_tricord_phaser_origin
void tricord_phaser_origin(Sprite *sprite,Object *object,ScreenPoint *out_point,int *out_frame,int facing);
#endif
#ifndef NOPROTO_trigger_create_dynamic
Trigger *trigger_create_dynamic(int kind, int payload);
#endif
#ifndef NOPROTO_trigger_find_by_id
Trigger *trigger_find_by_id(int id);
#endif
#ifndef NOPROTO_trigger_free_all
void trigger_free_all(void);
#endif
#ifndef NOPROTO_trigger_load_dat
void trigger_load_dat(void);
#endif
#ifndef NOPROTO_trigger_load_saved
void trigger_load_saved(FILE *file);
#endif
#ifndef NOPROTO_trigger_remove_all_dynamic
void trigger_remove_all_dynamic(void);
#endif
#ifndef NOPROTO_trigger_remove_dynamic
void trigger_remove_dynamic(Trigger *trigger);
#endif
#ifndef NOPROTO_trigger_restart_timers
void trigger_restart_timers(void);
#endif
#ifndef NOPROTO_trigger_resume_after_pause
void trigger_resume_after_pause(char paused);
#endif
#ifndef NOPROTO_trigger_save
void trigger_save(FILE *file);
#endif
#ifndef NOPROTO_trigger_test_never
bool trigger_test_never(Trigger *trigger);
#endif
#ifndef NOPROTO_trigger_test_normal
bool trigger_test_normal(Trigger *trigger);
#endif
#ifndef NOPROTO_trigger_test_proximity
char trigger_test_proximity(Trigger *trigger);
#endif
#ifndef NOPROTO_trigger_test_timer
bool trigger_test_timer(Trigger *trigger);
#endif
#ifndef NOPROTO_trigger_tick
void trigger_tick(char on_mission);
#endif
#ifndef NOPROTO_trigger_write_dynamic
void trigger_write_dynamic(Trigger *trigger, int op, FILE *file);
#endif
#ifndef NOPROTO_trigger_write_static
void trigger_write_static(Trigger *trigger, int op, FILE *file);
#endif
#ifndef NOPROTO_units_update_power_gauge
void units_update_power_gauge(EngineeringUnit *unit, Gauge *gauge);
#endif
#ifndef NOPROTO_units_update_request_gauge
void units_update_request_gauge(EngineeringUnit *unit, Gauge *gauge);
#endif
#ifndef NOPROTO_units_pick_random_target
EngineeringUnit *units_pick_random_target(ListNode *self);
#endif
#ifndef NOPROTO_units_filter_by_zone
ListNode *units_filter_by_zone(ListNode *units,int zone);
#endif
#ifndef NOPROTO_units_control_audio
char *units_control_audio(char *resource, int mode, int speaker, unsigned char priority, unsigned long volume);
#endif
#ifndef NOPROTO_universe_unpack_sector
void universe_unpack_sector(int packed,uint *low,uint *middle,uint *high);
#endif
#ifndef NOPROTO_universe_free_planets
struct AstroSystem;
void universe_free_planets(AstroSystem *system);
#endif
#ifndef NOPROTO_universe_system_uninhabited
bool universe_system_uninhabited(AstroSystem *system);
#endif
#ifndef NOPROTO_universe_describe_moon
void universe_describe_moon(AstroMoon *moon,char width,char font,int text_arg);
#endif
#ifndef NOPROTO_universe_moon_name
int universe_moon_name(AstroMoon *moon);
#endif
#ifndef NOPROTO_universe_planet_name
int universe_planet_name(AstroPlanet *planet);
#endif
#ifndef NOPROTO_universe_system_name
int universe_system_name(AstroSystem *system);
#endif
#ifndef NOPROTO_universe_count_inhabited
int universe_count_inhabited(AstroSystem *system);
#endif
#ifndef NOPROTO_universe_start_system
void universe_start_system(AstroSystem *system);
#endif
#ifndef NOPROTO_universe_hazard_first
void universe_hazard_first(TriggerHandler *hazard);
#endif
#ifndef NOPROTO_universe_hazard_second
void universe_hazard_second(TriggerHandler *hazard);
#endif
#ifndef NOPROTO_universe_hazard_damage
void universe_hazard_damage(uint hazard_kind);
#endif
#ifndef NOPROTO_universe_hazard_is_active
byte universe_hazard_is_active(TriggerHandler *hazard);
#endif
#ifndef NOPROTO_universe_hazard_is_done
byte universe_hazard_is_done(TriggerHandler *hazard);
#endif
#ifndef NOPROTO_universe_binary_star
void universe_binary_star(AstroSystem *system,short *sister_class,ushort *sister_magnitude);
#endif
#ifndef NOPROTO_universe_class_budget
int universe_class_budget(AstroSystem *sys, AstroPlanet *planet, int class_a, int class_b);
#endif
#ifndef NOPROTO_universe_combine_coords
long universe_combine_coords(AstroPoint pos);
#endif
#ifndef NOPROTO_universe_describe_station
void universe_describe_station(AstroStation *station,char width,char font,int text_arg,AstroSystem *planet);
#endif
#ifndef NOPROTO_universe_describe_planet
void universe_describe_planet(int unused_a,AstroSystem *system,AstroPlanet *body,int unused_b,char width,char font,int text_arg);
#endif
#ifndef NOPROTO_universe_gen_planets
void universe_gen_planets(AstroSystem *sys, int sector);
#endif
int universe_moon_class(AstroSystem *sys, AstroPoint pos, int planet_class);
#ifndef NOPROTO_universe_moon_orbit
void universe_moon_orbit(AstroPoint pos, short planet, short scale, short moon, AstroPoint *out);
#endif
#ifndef NOPROTO_universe_nplanets
void universe_nplanets(AstroSystem *sys);
#endif
#ifndef NOPROTO_universe_planet_class
int universe_planet_class(AstroSystem *sys, AstroPlanet *planet);
#endif
#ifndef NOPROTO_universe_planet_init
void universe_planet_init(AstroSystem *sys, AstroPlanet *planet);
#endif
#ifndef NOPROTO_universe_set_inhabited
int universe_set_inhabited(AstroPlanet *planet, int roll, int unused);
#endif
#ifndef NOPROTO_universe_star_class_str
char *universe_star_class_str(int star_class);
#endif
#ifndef NOPROTO_universe_star_value
short universe_star_value(short star_class, unsigned long seed);
#endif
#ifndef NOPROTO_universe_describe_phenomenon
void universe_describe_phenomenon(AstroBody *body,char width,char font,int text_arg);
#endif
#ifndef NOPROTO_universe_play_uncalled_line_1
void universe_play_uncalled_line_1(void);
#endif
#ifndef NOPROTO_universe_play_uncalled_line_2
void universe_play_uncalled_line_2(void);
#endif
#ifndef NOPROTO_univrtns_free_lines
void univrtns_free_lines(char **lines);
#endif
#ifndef NOPROTO_univrtns_wrap_text
char **univrtns_wrap_text(char *text,int x,short y);
#endif
#ifndef NOPROTO_univrtns_station_type_text
char *univrtns_station_type_text(unsigned char type);
#endif
#ifndef NOPROTO_util_heap_check_stub
void util_heap_check_stub(...);   /* empty: the debug menu calls it with an argument, the game without */
#endif
#ifndef NOPROTO_util_strdup
char *util_strdup(char *str);
#endif
#ifndef NOPROTO_mouse_wait_release
void mouse_wait_release(void *mouse);
#endif
#ifndef NOPROTO_mouse_clear_buttons
void mouse_clear_buttons(MouseState *mouse);
#endif
#ifndef NOPROTO_mouse_restore_state
void mouse_restore_state(MouseState *state);
#endif
#ifndef NOPROTO_mouse_state_show
void mouse_state_show(MouseState *state);
#endif
#ifndef NOPROTO_mouse_state_hide
void mouse_state_hide(MouseState *state);
#endif
#ifndef NOPROTO_mono_newline
unsigned char *mono_newline(void);
#endif
#ifndef NOPROTO_mono_scroll
void mono_scroll(void);
#endif
#ifndef NOPROTO_mono_clear
void mono_clear(void);
#endif
#ifndef NOPROTO_key_enable_held
void key_enable_held(void);
#endif
#ifndef NOPROTO_key_disable_held
void key_disable_held(void);
#endif
#ifndef NOPROTO_util_control_get_value
int util_control_get_value(PanelLamp *control);
#endif
#ifndef NOPROTO_util_tabs_clear
void util_tabs_clear(PanelLamp *tabs,uint count);
#endif
#ifndef NOPROTO_checkbox_switch_off
void checkbox_switch_off(PanelCheckbox *box);
#endif
#ifndef NOPROTO_checkbox_switch_on
void checkbox_switch_on(PanelCheckbox *box);
#endif
#ifndef NOPROTO_util_gauge_drag_percent
void util_gauge_drag_percent(Gauge *gauge);
#endif
#ifndef NOPROTO_util_gauge_drag_speed
void util_gauge_drag_speed(Gauge *gauge);
#endif
#ifndef NOPROTO_button_release_if_due
bool button_release_if_due(PanelButton *button);
#endif
#ifndef NOPROTO_button_draw_released
void button_draw_released(PanelButton *button);
#endif
#ifndef NOPROTO_button_press
void button_press(PanelButton *button);
#endif
#ifndef NOPROTO_menu_button_press
void menu_button_press(PanelTextButton *button);
#endif
#ifndef NOPROTO_toggle_release_if_due
bool toggle_release_if_due(PanelToggle *button);
#endif
#ifndef NOPROTO_toggle_draw_released
void toggle_draw_released(PanelToggle *button);
#endif
#ifndef NOPROTO_toggle_draw_pressed
void toggle_draw_pressed(PanelToggle *button);
#endif
#ifndef NOPROTO_util_alloc_zeroed
void *util_alloc_zeroed(size_t bytes, int file, int line);
#endif
#ifndef NOPROTO_util_alloc_zeroed_array
void *util_alloc_zeroed_array(size_t bytes, char *file, int line);
#endif
#ifndef NOPROTO_util_free
void util_free(void *ptr);
#endif
#ifndef NOPROTO_util_random_below
unsigned util_random_below(unsigned limit);
#endif
#ifndef NOPROTO_viewscr_run_transmission
void viewscr_run_transmission(int unused_target);
#endif
#ifndef NOPROTO_warp_state_reset
void warp_state_reset(void);
#endif
#ifndef NOPROTO_viewscr_refresh
void viewscr_refresh(void);
#endif
#ifndef NOPROTO_warp_state_init
/* the constructor of WarpFuelState, called by address */
WarpFuelState *warp_state_init(WarpFuelState *state);
#endif
#ifndef NOPROTO_viewscr_hail
void viewscr_hail(int target_id);
#endif
#ifndef NOPROTO_viewscr_pick_sprite
char *viewscr_pick_sprite(int obj_id);
#endif
#ifndef NOPROTO_vmstate_create
void vmstate_create(void);
#endif
#ifndef NOPROTO_vmstate_free
void vmstate_free(void);
#endif
#ifndef NOPROTO_voice_play
void voice_play(char *name,int wait);
#endif
#ifndef NOPROTO_weapons_draw_starfield
void weapons_draw_starfield(Star *stars);
#endif
#ifndef NOPROTO_weapons_draw_star
void weapons_draw_star(int x,int y,int kind);
#endif
#ifndef NOPROTO_weapons_camera_rotate
void weapons_camera_rotate(Camera *rot);
#endif
#ifndef NOPROTO_weapons_matrix_to_angles
void weapons_matrix_to_angles(unsigned *heading, unsigned *pitch, unsigned *roll, float *m);
#endif
#ifndef NOPROTO_weapons_free_torpedoes
void weapons_free_torpedoes(void);
#endif
#ifndef NOPROTO_weapons_free_torpedo_model
void weapons_free_torpedo_model(CombatShip *ship,int keep_model);
#endif
#ifndef NOPROTO_weapons_torpedoes_update
void weapons_torpedoes_update(void);
#endif
#ifndef NOPROTO_weapons_turn_step
int weapons_turn_step(int angle);
#endif
#ifndef NOPROTO_weapons_ship_hardpoint
void weapons_ship_hardpoint(CombatShip *ship, float *out, int index);
#endif
#ifndef NOPROTO_weapons_torpedo_gauges_update
void weapons_torpedo_gauges_update(int init);
#endif
#ifndef NOPROTO_weapons_torpedo_find_target
CombatShip *weapons_torpedo_find_target(TorpedoFlight *torpedo);
#endif
#ifndef NOPROTO_weapons_torpedo_launcher_for
int weapons_torpedo_launcher_for(CombatShip *ship, CombatShip *target);
#endif
#ifndef NOPROTO_weapons_torpedoes_cancel_for
void weapons_torpedoes_cancel_for(CombatShip *ship);
#endif
#ifndef NOPROTO_weapons_launcher_can_fire
bool weapons_launcher_can_fire(CombatShip *ship, int launcher);
#endif
#ifndef NOPROTO_weapons_beams_update
void weapons_beams_update(CombatShip *ship);
#endif
#ifndef NOPROTO_weapons_mount_offset
void weapons_mount_offset(CombatShip *ship,void *out,ShipBeam *mount);
#endif
#ifndef NOPROTO_weapons_free_phasers
void weapons_free_phasers(CombatShip *ship,int keep_model);
#endif
#ifndef NOPROTO_weapons_shield_gauges_update
void weapons_shield_gauges_update(int init);
#endif
#ifndef NOPROTO_weapons_load_phasers
bool weapons_load_phasers(CombatShip *ship,char *anim_name);
#endif
#ifndef NOPROTO_weapons_fire_phasers
void weapons_fire_phasers(CombatShip *ship);
#endif
#ifndef NOPROTO_weapons_fire_torpedo
void weapons_fire_torpedo(CombatShip *ship,char target_lock,int spread);
#endif
#ifndef NOPROTO_weapons_load_torpedo
void weapons_load_torpedo(CombatShip *ship, char *anim_file);
#endif
#ifndef NOPROTO_weapons_create_torpedoes
void weapons_create_torpedoes(void);
#endif
#ifndef NOPROTO_mono_pool_free
void mono_pool_free(MonoPool *pool);
#endif
#ifndef NOPROTO_mono_pool_alloc
char *mono_pool_alloc(unsigned size);
#endif
#ifndef NOPROTO_mono_create_window
struct MonoWindow;
MonoWindow *mono_create_window(int x, int y, int width, int height, char *title);
#endif
#ifndef NOPROTO_mono_window_alloc
MonoWindow *mono_window_alloc(int left,int top,int width,int height,char *title);
#endif
#ifndef NOPROTO_mono_window_from_template
MonoWindow *mono_window_from_template(MonoTemplate *entries,char *data);
#endif
#ifndef NOPROTO_mono_confirm
void mono_confirm(char *message,char *answer);
#endif
#ifndef NOPROTO_mono_message
void mono_message(char *message);
#endif
#ifndef NOPROTO_mono_menu_remove
void mono_menu_remove(MonoMenu *menu,MonoMenu *parent);
#endif
#ifndef NOPROTO_mono_menu_free
void mono_menu_free(MonoMenu *menu);
#endif
#ifndef NOPROTO_mono_menubar_draw
void mono_menubar_draw(void);
#endif
#ifndef NOPROTO_mono_menu_draw
void mono_menu_draw(MonoMenu *menu,int x,int *width,int *height);
#endif
#ifndef NOPROTO_mono_draw_text
void mono_draw_text(int x,int y,char *text);
#endif
#ifndef NOPROTO_mono_draw_char
void mono_draw_char(int x,int y,int character);
#endif
#ifndef NOPROTO_mono_draw_line
void mono_draw_line(int x,int y,signed char character,int count);
#endif
#ifndef NOPROTO_mono_dialog_wait
int mono_dialog_wait(void);
#endif
#ifndef NOPROTO_mono_show_frame_rate
void mono_show_frame_rate(int ticks);
#endif
#ifndef NOPROTO_mono_field_alloc
MonoField *mono_field_alloc(int x,int y,int width,char *label);
#endif
#ifndef NOPROTO_mono_field_free
void mono_field_free(void *field);
#endif
#ifndef NOPROTO_write_savegame
void write_savegame(int slot);
#endif
#ifndef NOPROTO_adminmnu_load_slot_names
void adminmnu_load_slot_names(void);
#endif
#endif /* STTNG_PROTOS_H */

/* runtime-library functions: any arguments, int result */


/* renamed functions (tools/re/labels.txt) */
/* tools/re/labels.txt name of None */
/* tools/re/labels.txt name of awaycurs_idle_cursor_timer */
/* tools/re/labels.txt name of line_draw_solid */
#ifndef NOPROTO_screen_draw_line
void screen_draw_line(int x1, int y1, int x2, int y2, int color);
#endif
/* tools/re/labels.txt name of converse_invalid_escape_code */
#ifndef NOPROTO_converse_run_situation
int converse_run_situation(Conversation **conv_ref, int situation, int speaker, int *first);
#endif
/* tools/re/labels.txt name of converse_replay_text */
#ifndef NOPROTO_converse_replay_text
char *converse_replay_text(int index);
#endif
/* tools/re/labels.txt name of cpputils_read_u16 */
/* tools/re/labels.txt name of cpputils_read_u32 */
/* tools/re/labels.txt name of debug_load_object */
/* tools/re/labels.txt name of debug_load_screen */
/* tools/re/labels.txt name of debug_load_world */
/* tools/re/labels.txt name of debug_save_alert_level */
/* tools/re/labels.txt name of zip_open */
#ifndef NOPROTO_zip_open
int zip_open(ZipDir *z, char *zipname, void (*progress)(int));
#endif
/* tools/re/labels.txt name of zip_close */
#ifndef NOPROTO_zip_close
int zip_close(ZipDir *z);
#endif
/* tools/re/labels.txt name of zip_entry_path */
#ifndef NOPROTO_zip_entry_path
void zip_entry_path(char *base, char *out, char *name, long offset);
#endif
/* tools/re/labels.txt name of zip_load */
#ifndef NOPROTO_zip_load
int zip_load(ZipDir *zip, char *name, void *data, unsigned long *size);
#endif
/* tools/re/labels.txt name of process_cdir_file_hdr */
#ifndef NOPROTO_process_cdir_file_hdr
int process_cdir_file_hdr(cdir_file_hdr *crec);
#endif
/* tools/re/labels.txt name of zip_extract */
#ifndef NOPROTO_zip_extract
int zip_extract(unsigned method, long ucsize);
#endif
/* tools/re/labels.txt name of readbuf */
#ifndef NOPROTO_readbuf
int readbuf(char *buf, unsigned size);
#endif
/* tools/re/labels.txt name of readbyte */
/* tools/re/labels.txt name of flush */
/* tools/re/labels.txt name of get_cdir_file_hdr */
#ifndef NOPROTO_get_cdir_file_hdr
int get_cdir_file_hdr(cdir_file_hdr *crec);
#endif
/* tools/re/labels.txt name of do_string */
#ifndef NOPROTO_do_string
int do_string(unsigned len, unsigned option, char *buf);
#endif
/* tools/re/labels.txt name of zip_hash */
#ifndef NOPROTO_zip_hash
int zip_hash(char *name);
#endif
/* tools/re/labels.txt name of zip_find */
#ifndef NOPROTO_zip_find
ZipEntry *zip_find(ZipDir *z, char *name);
#endif
/* tools/re/labels.txt name of zip_set_path */
#ifndef NOPROTO_zip_set_path
void zip_set_path(ZipDir *z, char *path);
#endif
/* tools/re/labels.txt name of zip_add_entry */
/* tools/re/labels.txt name of zip_add_file */
#ifndef NOPROTO_zip_add_file
void zip_add_file(ZipDir *zip, void *name, unsigned long size);
#endif
/* tools/re/labels.txt name of zip_fopen */
#ifndef NOPROTO_zip_fopen
int zip_fopen(ZipDir *zip, char *name, unsigned long *size);
#endif
/* tools/re/labels.txt name of zip_fclose */
#ifndef NOPROTO_zip_fclose
void zip_fclose(ZipDir *z, int slot);
#endif
/* tools/re/labels.txt name of zip_fseek */
#ifndef NOPROTO_zip_fseek
void zip_fseek(ZipDir *z, int slot, long offset, unsigned whence);
#endif
/* tools/re/labels.txt name of zip_fread */
#ifndef NOPROTO_zip_fread
uint zip_fread(ZipDir *zip, int slot, void *buffer, unsigned long bytes);
#endif
/* tools/re/labels.txt name of bios_key_wait */
/* tools/re/labels.txt name of huft_free */
/* tools/re/labels.txt name of inflate_codes */
/* tools/re/labels.txt name of inflate_stored */
/* tools/re/labels.txt name of inflate_fixed */
/* tools/re/labels.txt name of inflate_dynamic */
/* tools/re/labels.txt name of inflate_block */
/* tools/re/labels.txt name of inflate */
/* tools/re/labels.txt name of inflate_free */
/* tools/re/labels.txt name of memset */
/* tools/re/labels.txt name of memset */
#ifndef NOPROTO_universe_system_text
void universe_system_text(AstroSystem *system,int unused_arg,int width,int font, int text_arg);
#endif
/* tools/re/labels.txt name of mono_poll_ui */
/* tools/re/labels.txt name of mono_print */
#ifndef NOPROTO_converse_apply_change_act
void converse_apply_change_act(int world, int conversation, int situation, int response, int state);
#endif
/* tools/re/labels.txt name of mono_print */
#ifndef NOPROTO_object_perform_action
unsigned object_perform_action(Object *object, char action, int who, unsigned other, unsigned x, int y);
#endif
/* tools/re/labels.txt name of screen_point_init */
/* tools/re/labels.txt name of screen_load_expected_objects */
#ifndef NOPROTO_screen_unload_objects
void screen_unload_objects(WorldScreen *entry, int screen);
#endif
/* tools/re/labels.txt name of result_run_entries */
#ifndef NOPROTO_result_run_entries
unsigned result_run_entries(CTX *ctx, ListNode *entries);
#endif
/* tools/re/labels.txt name of result_run_list */
#ifndef NOPROTO_result_run_list
int result_run_list(CTX *ctx, ListNode *results);
#endif
/* tools/re/labels.txt name of ship_reactor_tick */
/* trek/MERGED.tsv name of astromap_pos_clear */
/* trek/MERGED.tsv name of config_return_to_ship */
#ifndef NOPROTO_config_return_to_ship
void config_return_to_ship(int world);
#endif
/* trek/MERGED.tsv name of loader_compare_results */
#ifndef NOPROTO_loader_compare_results
int loader_compare_results(Result **first, Result **second);
#endif
/* trek/MERGED.tsv name of diff_screen_move_direction */
#ifndef NOPROTO_diff_screen_move_direction
int diff_screen_move_direction(int object_id, int screen);
#endif
/* trek/MERGED.tsv name of diff_run_triggers */
#ifndef NOPROTO_diff_run_triggers
int diff_run_triggers(void);
#endif
/* trek/MERGED.tsv name of find_end_central_dir */
#ifndef NOPROTO_find_end_central_dir
int find_end_central_dir(long searchlen, ecdir_rec *ecrec);
#endif
/* trek/MERGED.tsv name of exit_reset */
#ifndef NOPROTO_exit_reset
void exit_reset(void);
#endif
/* trek/MERGED.tsv name of bios_key_poll */
#ifndef NOPROTO_bios_key_poll
int bios_key_poll(void);
#endif
/* trek/MERGED.tsv name of holodeck_run */
/* trek/MERGED.tsv name of object_alert_add */
#ifndef NOPROTO_object_alert_add
char *object_alert_add(int owner, int value);
#endif
/* trek/MERGED.tsv name of object_alert_free */
#ifndef NOPROTO_object_alert_free
void object_alert_free(int owner);
#endif
/* trek/MERGED.tsv name of object_test_flags */
#ifndef NOPROTO_object_test_flags
int object_test_flags(int id, dword mask);
#endif
/* trek/MERGED.tsv name of object_empty_stub */
#ifndef NOPROTO_object_empty_stub
void object_empty_stub(void);
#endif
/* trek/MERGED.tsv name of object_create */
#ifndef NOPROTO_object_create
Object *object_create(int id);
#endif
/* trek/MERGED.tsv name of object_any_has_flags */
#ifndef NOPROTO_object_any_has_flags
bool object_any_has_flags(dword mask);
#endif
/* trek/MERGED.tsv name of object_debug_message */
#ifndef NOPROTO_object_debug_message
void object_debug_message(char *text, char wait);
#endif
/* trek/MERGED.tsv name of object_has_flags */
#ifndef NOPROTO_object_has_flags
char object_has_flags(int id, dword mask);
#endif
/* trek/MERGED.tsv name of regions_find_index */
#ifndef NOPROTO_regions_find_index
int regions_find_index(int id);
#endif
/* trek/MERGED.tsv name of regions_flag_ptr */
#ifndef NOPROTO_regions_flag_ptr
signed char *regions_flag_ptr(int id);
#endif
/* trek/MERGED.tsv name of regions_enable */
#ifndef NOPROTO_regions_enable
void regions_enable(int id);
#endif
/* trek/MERGED.tsv name of regions_disable */
#ifndef NOPROTO_regions_disable
void regions_disable(int id);
#endif
/* trek/MERGED.tsv name of result_ship */
#ifndef NOPROTO_result_ship
int result_ship(CTX *ctx, ShipR *result);
#endif
/* trek/MERGED.tsv name of result_game */
#ifndef NOPROTO_result_game
int result_game(CTX *ctx, Result *result);
#endif
/* trek/MERGED.tsv name of sensor_add_entry */
#ifndef NOPROTO_sensor_add_entry
void sensor_add_entry(char *name, char *text, int mode, AstroCourse *course, AstroLocation *place, signed char flags);
#endif
/* trek/MERGED.tsv name of shields_update */
#ifndef NOPROTO_shields_update
void shields_update(CombatShip *ship);
#endif
/* trek/MERGED.tsv name of stars_save_level_file */
#ifndef NOPROTO_stars_save_level_file
void stars_save_level_file(int level);
#endif
/* trek/MERGED.tsv name of stars_class_cue */
#ifndef NOPROTO_stars_class_cue
void stars_class_cue(void);
#endif
/* trek/MERGED.tsv name of stars_free */
#ifndef NOPROTO_stars_free
void stars_free(void);
#endif
/* trek/MERGED.tsv name of stars_randomize */
#ifndef NOPROTO_stars_randomize
void stars_randomize(void);
#endif
/* trek/MERGED.tsv name of stars_update */
#ifndef NOPROTO_stars_update
void stars_update(void);
#endif
/* trek/MERGED.tsv name of sttng3d_free */
#ifndef NOPROTO_sttng3d_free
void sttng3d_free(void *p);
#endif
/* trek/MERGED.tsv name of sttng3d_close */
#ifndef NOPROTO_sttng3d_close
void sttng3d_close(void);
#endif
/* trek/MERGED.tsv name of sttng3d_getc */
#ifndef NOPROTO_sttng3d_getc
extern "C" unsigned sttng3d_getc(void);
#endif
/* trek/MERGED.tsv name of sttng3d_read */
#ifndef NOPROTO_sttng3d_read
unsigned sttng3d_read(void *dest, int count);
#endif
/* trek/MERGED.tsv name of sttng3d_seek */
#ifndef NOPROTO_sttng3d_seek
int sttng3d_seek(int offset, int whence);
#endif
/* trek/MERGED.tsv name of sttng_shutdown */
#ifndef NOPROTO_sttng_shutdown
void sttng_shutdown(void);
#endif
/* trek/MERGED.tsv name of univrtns_format_fixed */
#ifndef NOPROTO_univrtns_format_fixed
char *univrtns_format_fixed(int hundredths);
#endif
/* trek/MERGED.tsv name of univrtns_append_number */
#ifndef NOPROTO_univrtns_append_number
void univrtns_append_number(int value, char *text);
#endif
/* trek/MERGED.tsv name of univrtns_class_letter */
#ifndef NOPROTO_univrtns_class_letter
char *univrtns_class_letter(int letter);
#endif
/* trek/MERGED.tsv name of univrtns_call_handler */
#ifndef NOPROTO_univrtns_call_handler
void univrtns_call_handler(TriggerHandler *handler);
#endif

#ifndef NOPROTO_camera_target_system_gauges
void camera_target_system_gauges(EngineeringUnit *ship,float *gauges);
#endif
#ifndef NOPROTO_camera_own_system_gauges
void camera_own_system_gauges(EngineeringUnit *ship,float *gauges);
#endif
#ifndef NOPROTO_camera_unit_group_gauge
void camera_unit_group_gauge(EngineeringUnit *units, int *ids, float *out);
#endif
#ifndef NOPROTO_fractal_sin_cos
void fractal_sin_cos(float *sine, float *cosine, short angle);
#endif
#ifndef NOPROTO_fractal_vec_mul_matrix
void fractal_vec_mul_matrix(float *out, float *v, float *m);
#endif
#ifndef NOPROTO_fractal_fill_row
void fractal_fill_row(short row, short count, short value);
#endif
#ifndef NOPROTO_ship_weapons_percent
int ship_weapons_percent(SHIPUNIT *ship);
#endif
#ifndef NOPROTO_ship_engines_percent
int ship_engines_percent(SHIPUNIT *ship);
#endif
#ifndef NOPROTO_ship_sensors_percent
int ship_sensors_percent(SHIPUNIT *ship);
#endif
#ifndef NOPROTO_ship_total_power_percent
int ship_total_power_percent(SHIPUNIT *ship);
#endif
#ifndef NOPROTO_universe_load
void universe_load(AstroSector **out);
#endif
#ifndef NOPROTO_universe_free_text
void universe_free_text(void *place);
#endif
#ifndef NOPROTO_universe_has_flagged_planet
bool universe_has_flagged_planet(AstroSystem *sys);
#endif
#ifndef NOPROTO_universe_class_cost
int universe_class_cost(int planet_class);
#endif
#ifndef NOPROTO_universe_orbit_position
void universe_orbit_position(AstroPoint *out, short scale, short orbit);
#endif
#ifndef NOPROTO_universe_mark_sector
void universe_mark_sector(int sector);
#endif
#ifndef NOPROTO_universe_mark_system
void universe_mark_system(int id);
#endif
#ifndef NOPROTO_universe_sector_music
int universe_sector_music(short sector);
#endif
#ifndef NOPROTO_universe_sector_of
int universe_sector_of(int x, int y, int z);
#endif
#ifndef NOPROTO_universe_sector_index
int universe_sector_index(int x, int y, int z);
#endif
#ifndef NOPROTO_weapons_fire_beams
void weapons_fire_beams(CombatShip *ship);
#endif
#ifndef NOPROTO_weapons_beam_hit_roll
/* left open: the definition returns a short, the call tests all of eax */
int weapons_beam_hit_roll(...);
#endif
#ifndef NOPROTO_weapons_beam_damage
int weapons_beam_damage(int range, int power);
#endif
#ifndef NOPROTO_fractal_euler_matrix
void fractal_euler_matrix(short yaw, short pitch, short roll, float *m);
#endif
#endif
