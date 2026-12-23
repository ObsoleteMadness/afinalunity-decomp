/** @file scanner.h
 *  @brief Functions of space/scanner.cpp. */
#ifndef TREK_SCANNER_H
#define TREK_SCANNER_H
#include "types.h"

#define SCANNER_NO_TARGET 0x10          /**< scanner_draw_readout: forget the last target */

struct CombatShip;
struct PanelLabel;

void scanner_add_message(int ship,char *text);
void scanner_bearing_to_ship(CombatShip *from_ship,CombatShip *to_ship,int *out_heading,int *out_pitch);
void scanner_clear_flag(int bit);
void scanner_draw_messages(int ship_index);
void scanner_draw_number_cell(PanelLabel *cell,int value,int color);
void scanner_draw_readout(int view);
void scanner_draw_shields(void);
void scanner_draw_text_cell(PanelLabel *cell,char *text,int color);
uint scanner_grid_cell_class(CombatShip *ship,CombatShip *other_ship);
void scanner_messages_create(void);
void scanner_messages_free(void);
void scanner_queue_ship_texts(void);
void scanner_set_flag(int bit);
uint scanner_show_target_side(void);

#endif
