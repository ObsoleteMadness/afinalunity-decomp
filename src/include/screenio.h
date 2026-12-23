/** @file screenio.h
 *  @brief Functions of platform/dos/screenio.cpp. */
#ifndef TREK_SCREENIO_H
#define TREK_SCREENIO_H
#include "types.h"

struct Panel;
struct PanelItem;

void screenio_add_animations(Panel *panel, unsigned int lo, unsigned int hi, int *count);
void screenio_add_button(Panel *panel, int index, int *count);
void screenio_add_buttons(Panel *panel, unsigned int lo, unsigned int hi, int *count);
void screenio_add_checkboxes(Panel *panel, unsigned int lo, unsigned int hi, int *count);
void screenio_add_gauges(Panel *panel, unsigned int lo, unsigned int hi, int *count);
void screenio_add_live_texts(Panel *panel, unsigned int lo, unsigned int hi, int *count);
void screenio_add_picture(Panel *panel, int index, int *count);
void screenio_add_sensor(Panel *panel, int index, int *count);
void screenio_add_tabs(Panel *panel, unsigned int lo, unsigned int hi, int *count);
void screenio_add_text(Panel *panel, int index, int *count);
void screenio_add_text_buttons(Panel *panel, unsigned int lo, unsigned int hi, int *count);
void screenio_add_texts(Panel *panel, unsigned int lo, unsigned int hi, int *count);
void screenio_add_toggle(Panel *panel, int index, int *count);
void screenio_link_ring(Panel *panel, unsigned int lo, unsigned int hi);
void screenio_release_other_items(PanelItem *self);

#endif
