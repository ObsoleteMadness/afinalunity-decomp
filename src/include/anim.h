/** @file anim.h
 *  @brief Prototypes of the tactical screen's buttons */
#ifndef TREK_ANIM_H
#define TREK_ANIM_H
#include "types.h"

struct CombatShip;
struct PanelTextButton;
class T3DANIM;

void anim_alert_box_clicked(void);
void anim_engage_menu_item(PanelTextButton *button);
void anim_face_strongest_shield(CombatShip *ship);
void anim_fire_all(void);
void anim_fire_phasers(void);
void anim_fire_torpedo(void);
void anim_hail_target(void);
T3DANIM *anim_load(char *file_name);
void anim_menu_row_clicked(PanelTextButton *clicked_widget);
void anim_menu_scroll_down(void);
void anim_menu_scroll_up(void);
void anim_next_camera(void);
void anim_register_callbacks(void);
void anim_select_target(CombatShip *ship);
void anim_set_shields(char raise);
void anim_set_weapons(char arm);
void anim_phasers_full(void);
void anim_phasers_zero(void);
void anim_spread_button(PanelTextButton *button);
void anim_sudden_impact(CombatShip *ship);
void anim_tactical_battle_off(void);
void anim_tactical_battle_on(void);
void anim_toggle_full_view(int unused_arg);
void anim_toggle_self_destruct(PanelTextButton *button);
void anim_toggle_shields(void);
void anim_toggle_weapons(void);

#endif
