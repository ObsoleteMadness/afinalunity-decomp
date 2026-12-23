/** @file transprm.h
 *  @brief Functions of bridge/transprm.cpp. */
#ifndef TREK_TRANSPRM_H
#define TREK_TRANSPRM_H
#include "types.h"

/** What transporter_room_loop returns, in place of a Screen, when the team beams down. */
#define TRANSPORTER_BEAM_DOWN 0xb

/** Which list of the transporter room the dragged thing came from (g_transporter_click_pending). */
enum TransporterPick { PICK_CREW = 0, PICK_SOURCE_ITEM = 1, PICK_PAD = 2, PICK_DESTINATION_ITEM = 3 };

struct ListNode;
class NewwinsWindow;
struct WinHandler;
struct WinInput;

int transporter_room_loop(void);
void transprm_animate_sliders(void);
int transprm_apply_mission_team(int difficulty);
void transprm_beam_out(void);
void transprm_build_room_controls(NewwinsWindow *screen_window);
int transprm_crew_clicked(NewwinsWindow *window, WinHandler *control, WinInput *event);
byte *transprm_crew_name(int index);
int transprm_destination_clicked(NewwinsWindow *window, WinHandler *control, WinInput *event);
int transprm_draw_panels(void);
int transprm_energize_bar_mouse(NewwinsWindow *window, WinHandler *control, WinInput *event);
int transprm_equipment_clicked(NewwinsWindow *window, WinHandler *control, WinInput *event);
byte *transprm_equipment_name(int index);
int transprm_exit_menu(void);
void transprm_free_previews(ListNode *node);
int transprm_map_swallow_click(void);
int transprm_map_tick(NewwinsWindow *tick_speech, WinHandler *unused_a, WinInput *unused_b);
void transprm_pad_assign_crew(int list_index, int pad_slot);
void transprm_pad_clear(int pad_slot);
int transprm_pad_clicked(NewwinsWindow *window, WinHandler *control, WinInput *event);
void transprm_pads_update(void);
void transprm_redraw_destination_slots(void);
int transprm_scroll_callback(NewwinsWindow *window, WinHandler *event_unused, WinInput *user_data);
int transprm_scroll_destinations_down(void);
int transprm_scroll_destinations_up(void);
int transprm_selection_down(void);
int transprm_selection_up(void);
void transprm_sprite_obj(void);
void transprm_take_equipment(void);
int transprm_toggle_map(NewwinsWindow *play_click, WinHandler *control, WinInput *unused_event);
byte *transprm_truncate_name(char *name);
void transprm_walk_crew(int slot, char entering);
int transprm_window_mouse(NewwinsWindow *window,WinHandler *handler,WinInput *mouse);

#endif
