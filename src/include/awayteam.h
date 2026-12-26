/** @file awayteam.h
 *  @brief Functions of objects/awayteam.cpp. */
#ifndef TREK_AWAYTEAM_H
#define TREK_AWAYTEAM_H
#include "types.h"

struct ListNode;
class NewwinsWindow;
class Object;
struct Panel;
struct PanelAnimation;
struct PanelButton;
struct PanelCheckbox;
struct PanelImage;
struct PanelLabel;
struct PanelLamp;
struct PanelSensor;
struct PanelTextButton;
struct PanelToggle;
struct PathPoint;
struct ScreenRegion;
struct ShortRect;
struct WinHandler;
struct WinInput;

int away_mission_loop(int beam_in);
void away_ui_build(void);
void awayteam_ambience_tick(void);
int awayteam_contact_ship(void);
void awayteam_current_person_set(int next);
void awayteam_draw_animated_image(PanelAnimation *image);
void awayteam_draw_debug_label(char *text, int x, int y);
void awayteam_draw_frame(ShortRect *rect);
void awayteam_draw_health_bar(int x, int y, int health, int stunned);
void awayteam_draw_image_item(PanelImage *item);
void awayteam_draw_image_pair(PanelSensor *pair);
int awayteam_draw_inventory_slot(NewwinsWindow *window, WinHandler *handler);
void awayteam_draw_lamp(PanelLamp *lamp);
void awayteam_draw_object_boxes(void);
void awayteam_draw_object_origins(void);
void awayteam_draw_panel_text(int x, int y, char *text);
void awayteam_draw_path(int count, PathPoint *path);
int awayteam_draw_phaser_slider(NewwinsWindow *window);
void awayteam_draw_regions(void);
int awayteam_draw_status_line(NewwinsWindow *window);
int awayteam_draw_verbs(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_facing_for_step(int x0, int y0, int x1, int y1);
int awayteam_handle_action_event(NewwinsWindow *window, WinHandler *handler, WinInput *input);
void awayteam_inventory_add(int id);
int awayteam_inventory_click(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_inventory_hover(NewwinsWindow *window, WinHandler *handler, WinInput *input);
void awayteam_inventory_remove(int id);
int awayteam_inventory_scroll_down(void);
int awayteam_inventory_scroll_up(void);
int awayteam_key(NewwinsWindow *window, WinHandler *handler, WinInput *input);
void awayteam_label_region(ScreenRegion *region);
void awayteam_load_room_ambience(void);
int awayteam_next_person(void);
Object *awayteam_object_at(WinInput *click, ListNode *list);
int awayteam_open_admin_menu(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_phaser_hover(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_phaser_slide(NewwinsWindow *window, WinHandler *handler, WinInput *input);
Object *awayteam_pick_object(WinInput *click);
void awayteam_pump(unsigned what);
void awayteam_redraw_inventory(void);
void awayteam_say_fail_line(int result, int action);
int awayteam_screen_drag(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_screen_hover(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_screen_tick(NewwinsWindow *window, WinHandler *handler, WinInput *input);
void awayteam_set_combadge_state(int hidden, int can_call_ship);
extern int g_away_from_saved_game;      /**< only with FIX_1995_BUGS (platform.h) */
void awayteam_start_arrival_track(void);
void awayteam_start_room_ambience(void);
void awayteam_toggle_bitmaps_on(void);
void awayteam_toggle_objs_on(void);
void awayteam_toggle_polys_on(void);
void awayteam_unlock_cursor(int id);
void awayteam_update_crew(void);
int awayteam_verb_click(NewwinsWindow *window, WinHandler *handler, WinInput *input);
int awayteam_walk_speed(void);
int awayteam_world_tick(NewwinsWindow *window, WinHandler *handler, WinInput *input);
void color_box_draw(PanelCheckbox *box);
void dbgmenu_break_out(void);
void dbgmenu_combat_enter_result(void);
void dbgmenu_combat_enterprise_kill(void);
void dbgmenu_combat_exit_result(void);
void dbgmenu_combat_toggle_debug(void);
void dbgmenu_objects_display_object(void);
void engineering_clear_diagram(void);
void label_draw(PanelLabel *label);
void label_draw_highlighted(PanelLabel *label);
void panel_button_draw(PanelButton *button);
void panel_button_draw_text(PanelTextButton *button);
void panel_draw(Panel *panel);
void panel_slider_reset(PanelToggle *slider);

#endif
