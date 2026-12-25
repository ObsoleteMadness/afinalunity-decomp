/** @file speeches.h
 *  @brief Functions of bridge/speeches.cpp. */
#ifndef TREK_SPEECHES_H
#define TREK_SPEECHES_H
#include "types.h"

class NewwinsWindow;
struct WinHandler;

int speeches_announce_hail(void);
void speeches_item_return(int index, int silent);
void speeches_item_return_by_id(int item_id);
void speeches_item_take(int index, int silent);
void speeches_item_take_by_id(int item_id);
void speeches_say_line(char *text, char unused_x, short unused_y, int speaker);
int speeches_toggle_team_cursor(NewwinsWindow *widget, WinHandler *event);
void speeches_transporter_close(void);
int speeches_transporter_mode(void);
void speeches_transporter_open(void);

#endif
