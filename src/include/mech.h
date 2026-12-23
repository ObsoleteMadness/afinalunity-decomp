/** @file mech.h
 *  @brief Functions of engineer/mech.cpp. */
#ifndef TREK_MECH_H
#define TREK_MECH_H
#include "types.h"

class EngEnv;
struct EngineeringUnit;
struct PanelToggle;

void mech_autopower_button(PanelToggle *item);
bool mech_build_controls(void);
int mech_check_game_over(int code);
void mech_draw_unit_info(EngineeringUnit *unit,char force);
bool mech_engineering_close(void);
EngEnv *mech_engineering_create(void);
bool mech_engineering_destroy(void);
int mech_engineering_frame(void);
void mech_engineering_free(void);
bool mech_engineering_open(void);
void *mech_load_bitmaps(char *file_name);
void mech_panels_hide(void);
void mech_panels_show(void);
uint mech_run_engineering_panels(void);
void mech_space_toggle_button(PanelToggle *item);
void mech_toggle_engineering_delegate(PanelToggle *button);
void mech_toggle_tactical_delegate(PanelToggle *button);

#endif
