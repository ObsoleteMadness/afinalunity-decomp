/** @file viewscr.h
 *  @brief Functions of bridge/viewscr.cpp. */
#ifndef TREK_VIEWSCR_H
#define TREK_VIEWSCR_H
#include "types.h"

int bridge_viewscreen_session(int is_scripted, int target_id);
void viewscr_hail(int target_id);
char *viewscr_pick_sprite(int obj_id);
void viewscr_refresh(void);
void viewscr_run_transmission(int unused_target);
void viewscr_static_init(void);

#endif
