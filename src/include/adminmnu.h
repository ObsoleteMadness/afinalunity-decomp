/** @file adminmnu.h
 *  @brief Prototypes of the administration menu: load, save, settings, quit */
#ifndef TREK_ADMINMNU_H
#define TREK_ADMINMNU_H
#include "types.h"

/** adminmnu_run: the menu was closed with nothing chosen. */
#define ADMIN_CLOSED 0xff

/** What the administration menu's panel shows (g_admin_mode). */
enum AdminMode {
    ADMIN_CHOOSE_LOAD = 1,         /**< the saved games, none picked */
    ADMIN_LOAD = 2,                /**< one is picked: load it */
    ADMIN_SAVE = 3,                /**< name the slot, Enter saves */
    ADMIN_SETTINGS = 4, ADMIN_NEW_GAME = 5, ADMIN_QUIT = 6
};

class NewwinsButton;
class NewwinsWindow;
class Sprite;
struct WinHandler;
struct WinInput;

void adminmnu_create_windows(Sprite *parent,int in_game);
int adminmnu_cycle_difficulty(NewwinsButton *button);
short adminmnu_draw_lights(void);
int adminmnu_draw_panel(NewwinsWindow *window);
int adminmnu_draw_title(NewwinsWindow *window);
int adminmnu_handle_panel_click(NewwinsWindow *window, WinHandler *event, WinInput *event_data);
int adminmnu_key(NewwinsWindow *window,WinHandler *event,WinInput *event_data);
void adminmnu_load_slot_names(void);
int adminmnu_quit_game(void);
int adminmnu_resume(void);
int adminmnu_run(int in_game);
int adminmnu_select_game_load(void);
int adminmnu_select_slot_save(void);
int adminmnu_select_sound_volume(void);
void adminmnu_show_answer(int image,int left,int top,int right,int bottom);
int adminmnu_start_new_game(void);
int adminmnu_tick(void);
int adminmnu_toggle_text(NewwinsButton *button);
int load_savegame(int slot);
int sound_get_volume(void);
void write_savegame(int slot);

#endif
