/** @file spcutil.h
 *  @brief Functions of space/spcutil.cpp. */
#ifndef TREK_SPCUTIL_H
#define TREK_SPCUTIL_H
#include "types.h"

struct MouseState;
struct Panel;

void spcutil_clear_panel(void);
int spcutil_combat_loop(void);
void spcutil_combat_step(void);
void spcutil_free_bitmaps(void);
unsigned char spcutil_handle_input(Panel *list);
bool spcutil_init_panels(void);
void spcutil_load_bitmaps(void);
void spcutil_setup_screen(void);
int spcutil_ship_at_mouse(MouseState *mouse);

#endif
