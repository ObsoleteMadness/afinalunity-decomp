/** @file win.h
 *  @brief Prototypes of the debug screen on a monochrome monitor */
#ifndef TREK_WIN_H
#define TREK_WIN_H
#include "types.h"

struct MonoMenu;
struct MonoTemplate;
struct MonoWindow;

void mono_debug_init(void);
void mono_debug_shutdown(void);
MonoMenu *mono_menu_add(char *label,void *action,MonoMenu *parent);
byte mono_menu_modal_loop(void);
void mono_menubar_draw(void);
void mono_message(char *message);
int mono_prompt(char *message,char *initial,char *result,int length);
void mono_show_frame_rate(int ticks);
MonoWindow *mono_window_from_template(MonoTemplate *entries,char *data);

#endif
