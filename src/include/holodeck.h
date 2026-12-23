/** @file holodeck.h
 *  @brief Functions of bridge/holodeck.cpp. */
#ifndef TREK_HOLODECK_H
#define TREK_HOLODECK_H
#include "types.h"

class NewwinsWindow;

void holodeck_create_exit_button(NewwinsWindow *parent);
int holodeck_menu_cancel(void);
int holodeck_run(void);

#endif
