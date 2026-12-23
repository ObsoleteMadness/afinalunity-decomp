/** @file bridge.h
 *  @brief Functions of bridge/bridge.cpp. */
#ifndef TREK_BRIDGE_H
#define TREK_BRIDGE_H
#include "types.h"

class NewwinsButton;
class NewwinsWindow;
class Object;
struct WinHandler;
struct WinInput;

uint bridge_admin_pressed(void);
int bridge_choose_occupant(int world, int room, int action, char *emptyMessage, int x, int y, int filter, int voiceGroup, int voiceSubgroup, int voiceLine);
void bridge_cleanup_sprites(short cleanupMode);
int bridge_course_scroll_down(void);
int bridge_course_scroll_up(void);
int bridge_course_select(NewwinsWindow *unusedWindow,WinHandler *event);
void bridge_create_controls(NewwinsWindow *bridgeWindow);
void bridge_create_crew_sprites(void);
int bridge_dispatch_pending(void);
int bridge_draw_course_row(NewwinsWindow *rowWindow,WinHandler *event);
int bridge_draw_navigation(NewwinsWindow *statusWindow);
void bridge_enable_hotspots(int disabled);
void bridge_free_sounds(void);
uint bridge_key_pressed(NewwinsWindow *unusedWindow,WinHandler *event,WinInput *eventKey);
void bridge_load_sounds(void);
uint bridge_loop(int toggleViewOnEntry, Object *initialObject);
void bridge_on_arrival(int *nextEvent);
void bridge_previous_conversation(void);
void bridge_refresh_viewscreen_ship(void);
int bridge_room_empty(NewwinsWindow *unusedWindow, WinHandler *event);
uint bridge_tick(NewwinsWindow *unusedWindow,WinHandler *unusedEvent,WinInput *idleMode);
int bridge_toggle_viewscreen(NewwinsButton *button,WinHandler *event,int transition);
int bridge_update_hover_label(NewwinsWindow *unusedWindow,WinHandler *event);
void bridge_wait_ticks(int seconds);

#endif
