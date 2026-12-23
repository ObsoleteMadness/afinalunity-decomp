/** @file mono_needs.h
 *  @brief What the debug screen (lib/win.cpp) needs from the rest of the game.  It has a header of its own because Watcom's
 *  choice of registers in mono_debug_init depends on how much a file declares: with the wide headers every new prototype
 *  changed it. */
#ifndef MONO_NEEDS_H
#define MONO_NEEDS_H
#include "script_context.h"
#include "mono.h"

extern "C" void *mem_alloc(size_t size, const char *tag, const char *file, int line);
void ai_run_destroyed_script(CTX *event);
void ai_run_damaged_script(CTX *event);
void ai_run_battle_script(CombatShip *ship,int number);
int config_error_exit_code(void);
void dbgmenu_break_out(void);
void dbgmenu_combat_enter_result(void);
void dbgmenu_combat_enterprise_kill(void);
void dbgmenu_combat_exit_result(void);
void dbgmenu_combat_toggle_debug(void);
void dbgmenu_objects_display_object(void);
int dbgmenu_tools_memory_avail(void);
void dbgmenu_tools_memory_dump(void);
void dbgmenu_tools_memory_sanity_check(void);
void dbgmenu_tools_memory_usage(void);
void dbgmenu_tools_start_frame_grabs(void);
uint key_read(void);
void load_screen(int screen,char reload);
void mono_mouse_reset(MouseState *mouse);
extern "C" void mono_print(const char *format, ...);
extern "C" void mouse_hide(void);
void mouse_poll(MouseState *state);
extern "C" void mouse_show(void);
Object *object_find(int id);
Object *object_load(int id);
bool mem_free(void *ptr, char *file, int line);
void sttng_fatal_error(int code, char *message, int unused);
void util_heap_check_stub(...);
void mouse_wait_release(MouseState *mouse);
char *mono_pool_alloc(unsigned size);
void stars_save_level_file(int level);

extern Combat *g_combat_state;   /**< DOS 0x211380: the battle's shared record */
extern MonoScreen *g_mono_screen;   /**< DOS 0x20fc58: the monochrome debug screen (lib/win.cpp) */
extern MonoWindow *g_mono_print_window;   /**< DOS 0x20fc5c: the debug window mono_print writes to */
extern char *g_mono_stdio_buf;   /**< DOS 0x20fc60: text buffer of mono_print */
extern char g_mono_modal_flag;   /**< DOS 0x20fc54: nonzero while a debug dialog takes the input */

#endif
