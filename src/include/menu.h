/** @file menu.h
 *  @brief Functions of space/menu.cpp. */
#ifndef TREK_MENU_H
#define TREK_MENU_H
#include "types.h"

struct CombatShip;
struct MenuHeading;
struct Object3D;
struct TacticMenu;

void exit_engage_command(int cmd);
void exit_reset(void);
void menu_add_button(TacticMenu *operands);
void menu_add_heading(TacticMenu *operands);
void menu_draw_list(void);
void menu_draw_target_arrow(void);
MenuHeading *menu_find_button(TacticMenu *operands);
MenuHeading *menu_find_heading(TacticMenu *operands);
MenuHeading *menu_find_heading_by_id(int target_id);
void menu_heading_close(MenuHeading *button);
void menu_heading_open(MenuHeading *button);
void menu_rebuild_list(void);
void menu_remove_button(TacticMenu *operands);
void menu_remove_heading(int target_id);
void menu_scale_model(Object3D *object,float scale);
void menu_update_pickup(CombatShip *obj);

#endif
