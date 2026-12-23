/** @file tricord.h
 *  @brief Functions of objects/tricord.cpp. */
#ifndef TREK_TRICORD_H
#define TREK_TRICORD_H
#include "types.h"

/** tricord_run: open the list, not one entry. */
#define TRICORD_NO_ENTRY 0x8000

class NewwinsWindow;
class Object;
class ScreenPoint;
class Sprite;
struct WinHandler;

void tricord_create_controls(NewwinsWindow *parent);
int tricord_draw_page(void);
int tricord_draw_phaser_beam(void);
int tricord_log_next(void);
int tricord_log_prev(void);
int tricord_mode_switch(NewwinsWindow *window,WinHandler *event);
int tricord_page_down(void);
int tricord_page_up(void);
void tricord_phaser_origin(Sprite *sprite,Object *object,ScreenPoint *out_point,int *out_frame,int facing);
int tricord_result_close(void);
void tricord_run(int world_id, int entry);
void tricord_show_reading(int world_id, int entry_id);
void tricord_static_init(void);

#endif
