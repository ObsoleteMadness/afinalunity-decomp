/** @file util.h
 *  @brief Functions of lib/util.cpp, lib/util_opt.cpp, platform/dos/util.cpp. */
#ifndef TREK_UTIL_H
#define TREK_UTIL_H
#include "types.h"

struct Gauge;
struct KeyState;
struct MouseState;
struct PanelButton;
struct PanelCheckbox;
struct PanelLamp;
struct PanelTextButton;
struct PanelToggle;

void button_draw_released(PanelButton *button);
void button_press(PanelButton *button);
bool button_release_if_due(PanelButton *button);
void cheat_word_matcher(int key);
void checkbox_switch_off(PanelCheckbox *box);
void checkbox_switch_on(PanelCheckbox *box);
int dbgmenu_tools_memory_avail(void);
void dbgmenu_tools_memory_dump(void);
void dbgmenu_tools_memory_sanity_check(void);
void dbgmenu_tools_memory_usage(void);
void key_disable_held(void);
void key_enable_held(void);
int key_poll_raw(void);
uint key_read(void);
short key_read_last(void);
short key_read_one(void);
int key_read_scancode(void);
KeyState *key_read_struct(void);
int key_to_command_code(KeyState *key);
bool mem_free(void *ptr, char *file, int line);
/** mem_free as saveio_conversations saw it, returning nothing: a discarded one-byte result would move that function's stack slots. */
#define MEM_FREE_NO_RESULT ((void (*)(void *, char *, int))mem_free)
void menu_button_press(PanelTextButton *button);
void mono_clear(void);
void mono_mouse_reset(MouseState *mouse);
unsigned char *mono_newline(void);
void mono_scroll(void);
void mono_set_attribute(byte attribute);
void mouse_clear_buttons(MouseState *mouse);
void mouse_poll(MouseState *state);
void mouse_restore_state(MouseState *state);
void mouse_state_hide(MouseState *state);
void mouse_state_show(MouseState *state);
void mouse_wait_release(MouseState *mouse);
void toggle_draw_pressed(PanelToggle *button);
void toggle_draw_released(PanelToggle *button);
bool toggle_release_if_due(PanelToggle *button);
void *util_alloc_zeroed_array(size_t bytes, char *file, int line);
int util_control_get_value(PanelLamp *control);
void util_gauge_drag_percent(Gauge *gauge);
void util_gauge_drag_speed(Gauge *gauge);
void util_heap_check_stub(...);   /* called with nothing, a name or a size, and ignores it: one parameter list would change the callers' code */
unsigned util_random_below(unsigned limit);
char *util_strdup(char *str);
void util_tabs_clear(PanelLamp *tabs,uint count);
extern "C" {
void *mem_alloc(size_t size, const char *tag, const char *file, int line);
}

#endif
