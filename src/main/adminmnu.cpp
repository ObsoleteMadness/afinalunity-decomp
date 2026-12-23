/** @file adminmnu.cpp */

#define NOPROTO_adminmnu_load_slot_names
#define NOPROTO_adminmnu_resume
#define NOPROTO_adminmnu_start_new_game
#define NOPROTO_adminmnu_quit_game
#define NOPROTO_adminmnu_select_game_load
#define NOPROTO_adminmnu_select_slot_save
#define NOPROTO_sound_get_volume
#define NOPROTO_adminmnu_toggle_text
#define NOPROTO_adminmnu_cycle_difficulty
#define NOPROTO_adminmnu_select_sound_volume
#define NOPROTO_adminmnu_handle_panel_click
#define NOPROTO_adminmnu_draw_title
#define NOPROTO_adminmnu_draw_panel
#define NOPROTO_adminmnu_draw_lights
#define NOPROTO_adminmnu_tick
#define NOPROTO_adminmnu_key
#define NOPROTO_adminmnu_bind_doubling_option

#define NOPROTO_load_savegame
#define NOPROTO_resmgr_entry_ptr
#define NOPROTO_awaycurs_idle_cursor_timer
#define NOPROTO_write_savegame
#define NOPROTO_adminmnu_run
#define NOPROTO_adminmnu_create_windows
#define NOPROTO_adminmnu_show_answer
#include "codes.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
#include "newwins.h"
#include "resmgr.h"
#include "sprite.h"

/** Sound volume setting (read by sound_get_volume / shiploop_get_sound_volume). Lives in the INI/options data area. [asm] (DOS 0x102ac4) */
extern int g_sound_volume;  /**< DOS 0x102ac4 */

/** Flag byte inside the main window record (+0x15); energize ORs 0x40 into it. [inf] (DOS 0x18aa59) */
extern byte g_main_window_flags;  /**< DOS 0x18aa59 */

/** Sprite list/manager passed to sprite_update_all. [inf] (DOS 0x20fa10) */
extern byte g_sprite_list;  /**< DOS 0x20fa10 */

/** Playback volume used for the streamed audio resource at start-up (sibling of g_sound_volume 0x102ac4). [inf] (DOS 0x102ac0) */
extern int g_music_volume;  /**< DOS 0x102ac0 */

/** Selected save-game slot. [inf] (DOS 0x18952c) */
extern int g_admin_slot;  /**< DOS 0x18952c */

/** Voices= of STTNG.INI: speech is played. Raising the sound volume in the admin menu switches it on. [data] INI table 0x102b6c; DOS 0x18955a. */
extern byte g_voices_on;  /**< DOS 0x18955a */

/** Word whose high byte (at +2) selects the title screen variant. [inf] (DOS 0x189554) */
extern int g_sound_driver_id;  /**< DOS 0x189554 */

/** Title screen flag set to 1. [inf] (DOS 0x20fd85) */
extern byte g_ambience_arrival_playing;  /**< DOS 0x20fd85 */

/** Title screen flag cleared to 0. [inf] (DOS 0x20fd86) */
extern byte g_ambience_room_loaded;  /**< DOS 0x20fd86 */

/** Title screen flag set to 1. [inf] (DOS 0x20fd87) */
extern byte g_ambience_arrival_started;  /**< DOS 0x20fd87 */

struct AdminClick { char reserved_00[12]; int x; int y; };
/** Width and height at the start of a bitmap. */
struct ImageSize { short width; short height; };
/** One section of a saved game: its tag and the function that reads (size > 0) or writes (0) it. */
struct SaveSection { int tag; int (*io)(int file,int size); };

/** The nine sections of a saved game (DOS 0x102a60). */
extern SaveSection g_save_sections[];  /**< DOS 0x102a60 */
/** Names of the nine save slots (DOS 0x189508). */
/** The names of the nine saved games, 31 bytes each, in SAVEGAME.IDX. */
#define SAVE_NAMES_BYTES (9 * 31)
#define g_save_names ((char **)&g_savegame_index)
/** The menu's background sprite (DOS 0x189538). */
extern Sprite *g_admin_sprite;  /**< DOS 0x189538 */
/** The image archive adminmnu.mrg (DOS 0x189548). */
extern MrgFile *g_admin_images;  /**< DOS 0x189548 */
/** What the panel shows: 1 load, 2 load the highlighted slot, 3 save, 4 volume, 5 new game, 6 quit (DOS 0x189534). */
extern char g_admin_mode;  /**< DOS 0x189534 */
/** Text of the title bar (DOS 0x189530). */
extern char *g_admin_title;  /**< DOS 0x189530 */
/** An option was changed: write the settings file on leaving (DOS 0x189535). */
extern char g_options_changed;  /**< DOS 0x189535 */
/** On/off option of the menu's third button (DOS 0x102abc) [inf: speech text]. */
extern char g_speech_text_enabled;  /**< DOS 0x102abc */
/** The panel with the save names or the volume sliders (DOS 0x18954c). */
extern NewwinsWindow *g_admin_panel;  /**< DOS 0x18954c */
/** The window that draws the running lights (DOS 0x189550). */
extern NewwinsWindow *g_admin_lights;  /**< DOS 0x189550 */
/** Text, difficulty and resume buttons (DOS 0x18953c). */
extern NewwinsButton *g_admin_buttons[];  /**< DOS 0x18953c */
/** Brightness (0-2) of the 11 upper and 14 lower lights (DOS 0x1894ec, 0x1894f8). */
extern signed char g_lights_top[11];  /**< DOS 0x1894ec */
extern signed char g_lights_bottom[14];  /**< DOS 0x1894f8 */
/** 0 lets all lights shine instead of running (DOS 0x102a5c). */
extern int g_lights_running;  /**< DOS 0x102a5c */
/** Clock time of the next step of the lights (DOS 0x1894e8). */
extern int g_lights_next_tick;  /**< DOS 0x1894e8 */
/** The C library's classes of a character. */
struct CharClass {
  unsigned char other_classes : 3;
  unsigned char printable : 1;
};
extern CharClass g_ctype_table[];  /**< DOS 0x102880 */
/** Ambient sound switch (DOS 0x189559). */
extern signed char g_ambient_enabled;  /**< DOS 0x189559 */
/** Menu sounds: click in the panel, choice of an entry, option button (DOS 0x210924, 0x210930, 0x21092c). */
extern int g_sound_click;  /**< DOS 0x210924 */
extern int g_sound_select;  /**< DOS 0x210930 */
extern int g_sound_button;  /**< DOS 0x21092c */

/** Name of the title screen music track. [inf] (DOS 0xf0390) */
extern byte g_title_music_name;  /**< DOS 0xf0390 */
int crt_sprintf(char *text, const char *format, ...);
int crt_fopen(const char *path, const char *mode);
int crt_fread(void *data, int size, int count, void *file);
int crt_fclose(void *file);
void adminmnu_load_slot_names(void);
int adminmnu_resume(void);
int adminmnu_start_new_game(void);
int adminmnu_quit_game(void);
int adminmnu_select_game_load(void);
int adminmnu_select_slot_save(void);
int sound_get_volume(void);

void config_write_defaults(void);
int crt_memcmp(const void *a, const void *b, int bytes);
int resmgr_entry_ptr(MrgFile *file,short index);
void awaycurs_idle_cursor_timer(char show);
int crt_fwrite(const void *data, int size, int count, void *file);
int crt_fseek(void *file, int offset, int origin);
int load_savegame(int slot);
void write_savegame(int slot);
int adminmnu_toggle_text(NewwinsButton *button);
int adminmnu_cycle_difficulty(NewwinsButton *button);
int adminmnu_select_sound_volume(void);
void adminmnu_show_answer(int image,int left,int top,int right,int bottom);
int adminmnu_handle_panel_click(NewwinsWindow *window,WinHandler *event,WinInput *event_data);
int adminmnu_draw_title(NewwinsWindow *window);
int adminmnu_draw_panel(NewwinsWindow *window);
short adminmnu_draw_lights(void);
void adminmnu_create_windows(Sprite *parent,int in_game);
int adminmnu_tick(void);
int adminmnu_key(NewwinsWindow *window,WinHandler *event,WinInput *event_data);
int adminmnu_run(int in_game);
void adminmnu_bind_doubling_option(void);

/** @brief Reads the slot names from savegame\\savegame.idx when there is one.
 *  @note [asm] DOS VA 0x10003. */
void adminmnu_load_slot_names(void)

{
  byte file_name [256];
  int file;
  
  crt_sprintf((char *)file_name,"%ssavegame\\savegame.idx",&g_install_path);
  file = crt_fopen((const char *)file_name,"rb");
  if (file != 0) {
    crt_fread(g_save_names[0],SAVE_NAMES_BYTES,1,(void *)file);
    crt_fclose((void *)file);
  }
  return;
}

/** @brief Loads savegame\savegame.<slot+1>: the STTNG_GAME header, then each section through its handler.
 *  @param slot slot number; -1 loads savegame.0, the restart game.
 *  @return the loaded world with screen 0xff (a main-loop result code), or -1 on failure.
 *  @note [asm] DOS VA 0x10081, 484 bytes. */
int load_savegame(int slot)
{
  char header[256];
  char path[256];
  int file;
  int tag;
  int size;
  unsigned section;
  int loaded;

  loaded = 0;
  awaycurs_idle_cursor_timer(1);
  crt_sprintf(path,"%ssavegame\\savegame.%d",&g_install_path,slot + 1);
  file = crt_fopen(path,"rb");
  if (file != 0) {
    bridge_cleanup_sprites(1);
    sounds_fade(2,3);
    if (crt_fread(header,sizeof("STTNG_GAME"),1,(void *)file) == 1) {
      if (crt_memcmp(header,"STTNG_GAME",0xb) == 0) {
        for (section = 0; section < 9; ++section) {
          if (crt_fread(&tag,sizeof(tag),1,(void *)file) != 1) {
            mono_print("Failed to read iotype!\n");
            break;
          }
          if (tag != g_save_sections[section].tag) {
            mono_print("Not cookie we expect!\n");
            break;
          }
          if (crt_fread(&size,sizeof(size),1,(void *)file) != 1) {
            mono_print("Read size of block in error!\n");
            break;
          }
          if (g_save_sections[section].io(file,size - 4) < 0) {
            mono_print("FuncPtr(%d) returned errorcode!\n",section);
            break;
          }
          dbgmenu_tools_memory_sanity_check();
        }
        if (section >= 9) {
          loaded = 1;
        }
      }
    }
    crt_fclose((void *)file);
  }
  awaycurs_idle_cursor_timer(0);
  if (loaded == 0) {
    mono_print("Load game error in ADMINMNU.CPP\n");
    g_admin_mode = 1;
    return -1;
  }
  return g_vmstate->world | 0xff00;
}

/** @brief Writes savegame\savegame.<slot+1>: the header, then each section as tag, size and data; then the slot names (savegame.idx) unless the slot is -1.
 *  @note [asm] DOS VA 0x10265, 600 bytes. */
void write_savegame(int slot)
{
  int file;
  char path[256];
  int saved;
  int start;
  int end;
  int size;

  saved = 0;
  crt_sprintf(path,"%ssavegame\\savegame.%d",&g_install_path,slot + 1);
  {
  unsigned section;

  file = crt_fopen(path,"wb");
  if (file != 0) {
    if (crt_fwrite("STTNG_GAME",sizeof("STTNG_GAME"),1,(void *)file) == 1) {
      for (section = 0; section < 9; ++section) {
        if (crt_fwrite(&g_save_sections[section].tag,sizeof(g_save_sections[section].tag),1,(void *)file) != 1) {
          mono_print("Failed to write IO type\n");
          break;
        }
        start = ftell((FILE *)file);
        if (crt_fwrite(&start,sizeof(start),1,(void *)file) != 1) {
          mono_print("Failed to write filler\n");
          break;
        }
        if (g_save_sections[section].io(file,0) < 0) {
          mono_print("FuncPtr return error code\n");
          break;
        }
        end = ftell((FILE *)file);
        size = end - start;
        crt_fseek((void *)file,start,0);
        if (crt_fwrite(&size,sizeof(size),1,(void *)file) != 1) {
          mono_print("Block size incorrect\n");
          break;
        }
        crt_fseek((void *)file,end,0);
      }
      if (section >= 9) {
        saved = 1;
      }
    }
    crt_fclose((void *)file);
  }
  }
  if (saved == 0) {
    mono_print("Save game failed in somewhere in ADMINMNU.CPP!\n");
  }
  else if (slot != -1) {
    char index_path[256];
    int index_file;

    crt_sprintf(index_path,"%ssavegame\\savegame.idx",&g_install_path);
    index_file = crt_fopen(index_path,"wb");
    if (index_file != 0) {
      crt_fwrite(g_save_names[0],SAVE_NAMES_BYTES,1,(void *)index_file);
      crt_fclose((void *)index_file);
    }
  }
}

/** @brief Button callback: toggles the option at 0x102abc [inf: speech text] and shows the matching button images.
 *  @return -2: event handled.
 *  @note [asm] DOS VA 0x104bd, 214 bytes. */
int adminmnu_toggle_text(NewwinsButton *button)
{
  NewwinsButton *self;
  long up;
  long down;

  self = button;
  sound_play((DosSample *)g_sound_button,sound_get_volume());
  g_speech_text_enabled = !g_speech_text_enabled;
  if (g_speech_text_enabled) {
    up = resmgr_entry_ptr(g_admin_images,0xe);
    down = resmgr_entry_ptr(g_admin_images,0xf);
  }
  else {
    up = resmgr_entry_ptr(g_admin_images,0xc);
    down = resmgr_entry_ptr(g_admin_images,0xd);
  }
  self->swap_images((void **)&up,(void **)&down,0);
  g_options_changed = 1;
  return EVENT_DONE;
}

/** @brief Button callback: steps the difficulty (0-2) and shows its button images.
 *  @return -2: event handled.
 *  @note [asm] DOS VA 0x10593, 299 bytes. */
int adminmnu_cycle_difficulty(NewwinsButton *button)
{
  NewwinsButton *self;
  long up;
  long down;

  self = button;
  sound_play((DosSample *)g_sound_button,sound_get_volume());
  g_difficulty = (*&g_difficulty + 1) % 3;
  switch (g_difficulty) {
  case DIFFICULTY_EASY:
    up = resmgr_entry_ptr(g_admin_images,6);
    down = resmgr_entry_ptr(g_admin_images,7);
    break;
  case DIFFICULTY_NORMAL:
    up = resmgr_entry_ptr(g_admin_images,8);
    down = resmgr_entry_ptr(g_admin_images,9);
    break;
  case DIFFICULTY_HARD:
  default:
    up = resmgr_entry_ptr(g_admin_images,10);
    down = resmgr_entry_ptr(g_admin_images,0xb);
    break;
  }
  self->swap_images((void **)&up,(void **)&down,0);
  g_options_changed = 1;
  return EVENT_DONE;
}

/** @brief Click callback of the resume button: plays the button sound and returns 0 (leave the menu).
 *  @note [asm] DOS VA 0x106be, 49 bytes. */
int adminmnu_resume(void)

{
  
  sound_play((DosSample *)g_sound_button,sound_get_volume());
  return 0;
}

int adminmnu_start_new_game(void)

{
  
  sound_play((DosSample *)g_sound_select,sound_get_volume());
  g_admin_title = "Start new game";
  g_admin_sprite->set_animation(3);
  g_admin_mode = 5;
  return EVENT_PASS_ON;
}

int adminmnu_quit_game(void)

{
  
  sound_play((DosSample *)g_sound_select,sound_get_volume());
  g_admin_title = "Quit game";
  g_admin_sprite->set_animation(4);
  g_admin_mode = 6;
  return EVENT_PASS_ON;
}

/** @brief Button callback: opens or closes the two volume sliders.
 *  @return -1: redraw.
 *  @note [asm] DOS VA 0x10793, 126 bytes. */
int adminmnu_select_sound_volume(void)
{
  sound_play((DosSample *)g_sound_select,sound_get_volume());
  g_admin_title = "Select sound volume";
  if (g_admin_mode == (char)4) {
    g_admin_sprite->set_animation(0);
    g_admin_mode = 0;
    g_admin_title = "Game paused";
  }
  else {
    g_admin_sprite->set_animation(5);
    g_admin_mode = 4;
  }
  return EVENT_PASS_ON;
}

int adminmnu_select_game_load(void)

{
  
  sound_play((DosSample *)g_sound_select,sound_get_volume());
  g_admin_title = "Select game to load";
  g_admin_sprite->set_animation(1);
  g_admin_mode = 1;
  return EVENT_PASS_ON;
}

int adminmnu_select_slot_save(void)

{
  
  sound_play((DosSample *)g_sound_select,sound_get_volume());
  g_admin_title = "Select slot to save";
  g_admin_sprite->set_animation(2);
  g_admin_mode = 3;
  g_admin_panel->flags |= 4;
  return EVENT_DONE;
}

/** @brief Shows a pressed yes/no box, reloads the slot names and returns the menu to its idle picture.
 *  @param image picture of the pressed box, drawn at left, top.
 *  @note [asm] DOS VA 0x108be, 129 bytes. */
void adminmnu_show_answer(int image,int left,int top,int right,int bottom)
{
  screen_draw_image((short)left,(short)top,(void *)(resmgr_entry_ptr(g_admin_images,image)));
  screen_mark_dirty(left,top,right,bottom);
  screen_update_frame();
  cpputils_delay(1);
  adminmnu_load_slot_names();
  g_admin_sprite->set_animation(0);
  g_admin_title = "Game paused";
}

/** @brief Handles clicks in the administration menu's panel: picking a save slot, the yes/no boxes of new game and quit, and the volume sliders.
 *  @param window the panel. @param event event type (3: button released). @param event_data mouse position.
 *  @return -2 when handled, else the main-loop code of the loaded game (or 0x20fe to quit).
 *  @note [asm] DOS VA 0x1093f, 1351 bytes. */
int adminmnu_handle_panel_click(NewwinsWindow *window, WinHandler *event, WinInput *event_data)
{
  AdminClick *mouse;
  int slot;
  int top;
  int bottom;

  mouse = (AdminClick *)event_data;
  switch (g_admin_mode) {
  case ADMIN_SAVE:
    g_admin_title = "Press Enter to save";
    g_admin_panel->flags |= 4;
  case ADMIN_CHOOSE_LOAD: {
    int picked;

    sound_play((DosSample *)g_sound_click,sound_get_volume());
    if (event->event == WIN_PRESS) {
      picked = 0;
      for (slot = 0; slot < 9; ++slot) {
        top = window->rect.top + 0x12 + slot * 0x15;
        bottom = window->rect.top + 0x12 + (slot + 1) * 0x15;
        if (top < mouse->y && bottom > mouse->y) {
          g_admin_slot = slot;
          g_admin_sprite->flags |= 4;
          ((NewwinsWindow *)g_admin_sprite)->mark_overlapped(4,&g_admin_sprite->rect,1);
          picked = 1;
          if (g_admin_mode == (char)1)
            g_admin_mode = 2;
        }
      }
      if (picked == 0) {
        if (mouse->x > 0x112 && mouse->x < 0x16c && mouse->y > 0x10d && mouse->y < 0x180) {
          g_admin_mode = 0;
          adminmnu_show_answer(0x19,0x112,0x10d,0x16c,0x180);
        }
      }
    }
    break;
  }
  case ADMIN_NEW_GAME:
    sound_play((DosSample *)g_sound_click,sound_get_volume());
    if (event->event == WIN_PRESS) {
      if (mouse->x > 0xbc && mouse->x < 0x11a && mouse->y > 0xa8 && mouse->y < 0xb9) {
        screen_draw_image(0xbc,0xa8,(void *)(resmgr_entry_ptr(g_admin_images,0x1b)));
        screen_mark_dirty(0xbc,0xa8,0x11a,0xb9);
        return load_savegame(-1);
      }
      if (mouse->x > 0x165 && mouse->x < 0x1c7 && mouse->y > 0xa8 && mouse->y < 0xb9) {
        g_admin_mode = 0;
        adminmnu_show_answer(0x1a,0x165,0xa8,0x1c7,0xb9);
      }
    }
    break;
  case ADMIN_QUIT:
    sound_play((DosSample *)g_sound_click,sound_get_volume());
    if (event->event == WIN_PRESS) {
      if (mouse->x > 0xbc && mouse->x < 0x11a && mouse->y > 0xa8 && mouse->y < 0xb9) {
        screen_draw_image(0xbc,0xa8,(void *)(resmgr_entry_ptr(g_admin_images,0x1b)));
        screen_mark_dirty(0xbc,0xa8,0x11a,0xb9);
        screen_update_frame();
        cpputils_delay(1);
        g_vmstate->world = 0;
        g_vmstate->screen = SCREEN_ENDING;
        g_vmstate->nextEntrance = 0x20;
        return SCREEN_WITH_ARG(SCREEN_ENDING, 0x20);
      }
      if (mouse->x > 0x165 && mouse->x < 0x1c7 && mouse->y > 0xa8 && mouse->y < 0xb9) {
        g_admin_mode = 0;
        adminmnu_show_answer(0x1a,0x165,0xa8,0x1c7,0xb9);
      }
    }
    break;
  case ADMIN_SETTINGS:
    if (mouse->x > 0x14e && mouse->x < 0x1cd && mouse->y > 0x51 && mouse->y < 0xf3) {
      int saved_volume;

      g_music_volume = (0xf3 - mouse->y + 1) * 0x7fff / 0xa2;
      if (g_music_volume < 800)
        g_music_volume = 0;
      saved_volume = g_sound_volume;
      g_sound_volume = g_music_volume;
      sound_play((DosSample *)g_sound_click,sound_get_volume());
      g_sound_volume = saved_volume;
    }
    else if (mouse->x > 0xb0 && mouse->x < 0x12e && mouse->y > 0x51 && mouse->y < 0xf3) {
      g_sound_volume = (0xf3 - mouse->y + 1) * 0x7fff / 0xa2;
      if (g_sound_volume < 800)
        g_sound_volume = 0;
      else
        g_voices_on = 1;
      sound_play((DosSample *)g_sound_click,sound_get_volume());
      mono_print("%d\n",g_sound_volume);
    }
    g_admin_panel->flags |= 4;
    g_options_changed = 1;
    break;
  }
  return EVENT_DONE;
}

/** @brief Draw callback of the title bar: centres g_admin_title in it.
 *  @return -1.
 *  @note [asm] DOS VA 0x10e86, 217 bytes. */
int adminmnu_draw_title(NewwinsWindow *window)
{
  int width;

  screen_save_text_state();
  screen_select_font(3);
  if (g_admin_title != 0) {
    width = text_pixel_width(g_admin_title,strlen(g_admin_title));
    screen_draw_text((window->rect.right - window->rect.left - width) / 2 + window->rect.left,window->rect.top + 5,g_admin_title);
    screen_mark_dirty(window->rect.left,window->rect.top,window->rect.right,window->rect.bottom);
  }
  screen_restore_text_state();
  return EVENT_PASS_ON;
}

/** @brief Draw callback of the menu panel: the nine save names with the selected one highlighted, or the volume sliders. A slot picked for loading is loaded here, once highlighted.
 *  @return -1, or the main-loop code of the loaded game.
 *  @note [asm] DOS VA 0x10f5f, 1083 bytes. */
int adminmnu_draw_panel(NewwinsWindow *window)
{
  int slot;
  char name[36];
  ImageSize *marker;
  int top;
  int bottom;
  int load;

  load = 0;
  switch (g_admin_mode) {
    case ADMIN_CHOOSE_LOAD:
    case ADMIN_LOAD:
    case ADMIN_SAVE:
      for (slot = 0; slot < 9; ++slot) {
        strcpy(name,g_save_names[slot]);
        if (slot == g_admin_slot && g_admin_mode != (char)1) {
          screen_select_font(3);
          if (g_admin_mode == (char)2) {
            if (slot == 8) {
              marker = (ImageSize *)resmgr_entry_ptr(g_admin_images,5);
            }
            else {
              marker = (ImageSize *)resmgr_entry_ptr(g_admin_images,3);
            }
          }
          else if (g_admin_mode == (char)3) {
            if (slot == 8) {
              marker = (ImageSize *)resmgr_entry_ptr(g_admin_images,4);
            }
            else {
              marker = (ImageSize *)resmgr_entry_ptr(g_admin_images,2);
            }
            strcat(name,"_  ");
          }
          top = g_admin_panel->rect.top + 0xf + slot * 0x15;
          bottom = g_admin_panel->rect.top + 0xf + (slot + 1) * 0x15;
          ImageSize *size = marker;
          screen_draw_image_clipped(g_admin_panel->rect.left + size->width / 2 - 9,size->height / 2 + top - 6,marker);
          screen_mark_dirty(g_admin_panel->rect.left - 10,top - 4,g_admin_panel->rect.right + 10,bottom + 10);
          if (g_admin_mode == (char)2) {
            screen_draw_text(window->rect.left + 2,window->rect.top + (slot + 1) * 0x15,name);
            g_admin_mode = 0;
            load = 1;
          }
        }
        screen_draw_text(window->rect.left + 2,window->rect.top + (slot + 1) * 0x15,name);
        screen_select_font(2);
      }
      if (load != 0) {
        screen_update_frame();
        cpputils_delay(1);
        return load_savegame(g_admin_slot);
      }
      break;
    case ADMIN_SETTINGS:
      {
        int y;
        int music_y;
        int sound_y;

        screen_draw_image(g_admin_sprite->rect.left + 0x22,g_admin_sprite->rect.top + 0x141,(void *)(resmgr_entry_ptr(g_admin_images,0x16)));
        screen_mark_dirty(g_admin_sprite->rect.left + 0x22,g_admin_sprite->rect.top + 0x141,g_admin_sprite->rect.left + 0xb0,g_admin_sprite->rect.top + 0x16b);
        sound_y = 0xf3 - g_sound_volume * 0xa2 / 0x7fff - 3;
        music_y = 0xf3 - g_music_volume * 0xa2 / 0x7fff - 3;
        for (y = 0xed; y >= 0x51; y += -6) {
          screen_draw_image(0xb0,y,(void *)(y >= sound_y ? resmgr_entry_ptr(g_admin_images,0x18) : resmgr_entry_ptr(g_admin_images,0x17)));
          screen_draw_image(0x14e,y,(void *)(y >= music_y ? resmgr_entry_ptr(g_admin_images,0x18) : resmgr_entry_ptr(g_admin_images,0x17)));
        }
        screen_mark_dirty(0xb0,0x51,0x1cd,0xf3);
        break;
      }
    default:
      break;
  }
  return EVENT_PASS_ON;
}

/** @brief Draw callback of the two rows of running lights (11 above, 14 below): a light at 2 fades to 0 and lights the next.
 *  @return -1.
 *  @note [asm] DOS VA 0x1139a, 612 bytes. */
short adminmnu_draw_lights(void)
{
  long images[3];
  int any;
  int light;
  int x;
  int y;

  images[0] = resmgr_entry_ptr(g_admin_images,0x12);
  images[1] = resmgr_entry_ptr(g_admin_images,0x13);
  images[2] = resmgr_entry_ptr(g_admin_images,0x14);
  any = 0;
  for (light = 10; light >= 0; light += -1) {
    x = g_admin_sprite->rect.left + 0x2d + light * 0xd;
    y = g_admin_sprite->rect.top + 0xe;
    screen_draw_image(x,y,(void *)(images[g_lights_top[light]]));
    screen_mark_dirty(x - 0x1a,y,x + 0xd,y + 0x1a);
    if (g_lights_top[light] != (signed char)0) {
      --g_lights_top[light];
      if (g_lights_top[light]) {
        if (g_lights_running != 0 && (light + 1 < 0xb || light == 0)) {
          g_lights_top[light + 1] = 2;
        }
      }
      any = 1;
    }
    else if (g_lights_running == 0) {
      g_lights_top[light] = 2;
    }
  }
  if (any == 0) {
    g_lights_top[0] = 2;
  }
  any = 0;
  for (light = 0xd; light >= 0; light += -1) {
    x = g_admin_sprite->rect.left + 0xc1 + light * 0xd;
    y = g_admin_sprite->rect.top + 0x183;
    screen_draw_image(x,y,(void *)(images[g_lights_bottom[light]]));
    screen_mark_dirty(x - 0x1a,y,x + 0xd,y + 0x1a);
    if (g_lights_bottom[light] != (signed char)0) {
      --g_lights_bottom[light];
      if (g_lights_bottom[light]) {
        if (g_lights_running != 0 && (light + 1 < 0xe || light == 0)) {
          g_lights_bottom[light + 1] = 2;
        }
      }
      any = 1;
    }
    else if (g_lights_running == 0) {
      g_lights_bottom[light] = 2;
    }
  }
  if (any == 0) {
    g_lights_bottom[0] = 2;
  }
  return EVENT_PASS_ON;
}

/** @brief Creates the administration menu's click areas, buttons, panel, lights and title bar over its background sprite.
 *  @param parent the background sprite. @param in_game 0 at the title screen: no save slot selection and no resume button.
 *  @note [asm] DOS VA 0x115fe, 2056 bytes. */
void adminmnu_create_windows(Sprite *parent,int in_game)
{
  WinHandler item;
  long up;
  long down;
  NewwinsWindow *area;

  area = new("..\\main\\adminmnu.cpp",0x33a) NewwinsWindow(parent,0x2d,0xfd,0x93,0x10f,0);
  item.event = WIN_PRESS;
  item.arg = 0;
  item.callback = adminmnu_select_game_load;
  area->add_item(&item);
  if (in_game != 0) {
    area = new("..\\main\\adminmnu.cpp",0x33e) NewwinsWindow(parent,0x10f,0xfe,0x174,0x10f,0);
    item.event = WIN_PRESS;
    item.arg = 0;
    item.callback = adminmnu_select_slot_save;
    area->add_item(&item);
  }
  area = new("..\\main\\adminmnu.cpp",0x342) NewwinsWindow(parent,0x2d,0x11c,0x92,0x12d,0);
  item.event = WIN_PRESS;
  item.arg = 0;
  item.callback = adminmnu_start_new_game;
  area->add_item(&item);
  area = new("..\\main\\adminmnu.cpp",0x345) NewwinsWindow(parent,0x111,0x11c,0x176,0x12d,0);
  item.event = WIN_PRESS;
  item.arg = 0;
  item.callback = adminmnu_quit_game;
  area->add_item(&item);
  area = new("..\\main\\adminmnu.cpp",0x348) NewwinsWindow(parent,0x22,0x141,0xb0,0x16b,0);
  item.event = WIN_PRESS;
  item.arg = 0;
  item.callback = adminmnu_select_sound_volume;
  area->add_item(&item);
  if (g_speech_text_enabled) {
    up = resmgr_entry_ptr(g_admin_images,0xe);
    down = resmgr_entry_ptr(g_admin_images,0xf);
  }
  else {
    up = resmgr_entry_ptr(g_admin_images,0xc);
    down = resmgr_entry_ptr(g_admin_images,0xd);
  }
  g_admin_buttons[0] = new("..\\main\\adminmnu.cpp",0x355) NewwinsButton(parent,0x22,0x171,0xb0,0x19b,up,down,0,adminmnu_toggle_text);
  switch (g_difficulty) {
  case DIFFICULTY_EASY:
    up = resmgr_entry_ptr(g_admin_images,6);
    down = resmgr_entry_ptr(g_admin_images,7);
    break;
  case DIFFICULTY_NORMAL:
    up = resmgr_entry_ptr(g_admin_images,8);
    down = resmgr_entry_ptr(g_admin_images,9);
    break;
  case DIFFICULTY_HARD:
  default:
    up = resmgr_entry_ptr(g_admin_images,10);
    down = resmgr_entry_ptr(g_admin_images,0xb);
    break;
  }
  g_admin_buttons[1] = new("..\\main\\adminmnu.cpp",0x367) NewwinsButton(parent,0xb8,0x142,0x180,0x16d,up,down,resmgr_entry_ptr(g_admin_images,0x1c),adminmnu_cycle_difficulty);
  if (g_vmstate->awayTeam != 0 || g_vmstate->stunnedCrew != 0)
    g_admin_buttons[1]->flags |= 0x1000;
  if (in_game != 0)
    g_admin_buttons[2] = new("..\\main\\adminmnu.cpp",0x36e) NewwinsButton(parent,0x108,0x1ae,0x180,0x1d7,resmgr_entry_ptr(g_admin_images,0x10),resmgr_entry_ptr(g_admin_images,0x11),0,adminmnu_resume);
  else
    g_admin_buttons[2] = 0;
  g_admin_panel = new("..\\main\\adminmnu.cpp",0x377) NewwinsWindow(parent,0x3e,0x28,0x166,0xf5,0);
  item.event = WIN_DRAW;
  item.arg = 0;
  item.callback = adminmnu_draw_panel;
  g_admin_panel->add_item(&item);
  item.event = WIN_PRESS;
  item.arg = 0;
  item.callback = adminmnu_handle_panel_click;
  g_admin_panel->add_item(&item);
  item.event = WIN_DRAG;
  item.arg = 0;
  item.callback = adminmnu_handle_panel_click;
  g_admin_panel->add_item(&item);
  g_admin_panel->flags |= 0x404;
  area = new("..\\main\\adminmnu.cpp",0x37d) NewwinsWindow(parent,0xa6,0x10c,0x101,0x11d,0);
  item.event = WIN_PRESS;
  item.arg = 0;
  item.callback = adminmnu_handle_panel_click;
  area->add_item(&item);
  g_admin_lights = new("..\\main\\adminmnu.cpp",0x380) NewwinsWindow(parent,5,5,10,10,0);
  g_admin_lights->flags |= 0x400;
  item.event = WIN_DRAW;
  item.arg = 0;
  item.callback = adminmnu_draw_lights;
  g_admin_lights->add_item(&item);
  area = new("..\\main\\adminmnu.cpp",0x384) NewwinsWindow(parent,0xd8,0x15,0x178,0x25,0);
  area->flags |= 0x400;
  item.event = WIN_DRAW;
  item.arg = 0;
  item.callback = adminmnu_draw_title;
  area->add_item(&item);
}

/** @brief Idle callback: redraws the running lights every 0x14 clock units.
 *  @return -2.
 *  @note [asm] DOS VA 0x11e06, 64 bytes. */
int adminmnu_tick(void)
{
  if (g_lights_next_tick < (int)g_game_clock) {
    g_lights_next_tick = g_game_clock + 0x14;
    g_admin_lights->flags |= 4;
  }
  return EVENT_DONE;
}

/** @brief Key callback: Escape leaves the menu; while naming a save slot, edits the name, and Enter saves.
 *  @return 0 to close the menu, else -2.
 *  @note [asm] DOS VA 0x11e46, 455 bytes. */
int adminmnu_key(NewwinsWindow *window,WinHandler *event,WinInput *event_data)
{
  WinInput *key;
  char typed[2];

  key = event_data;
  typed[0] = *(char *)key;
  typed[1] = 0;
  if ((signed char)typed[0] == 0x1b) {
    return 0;
  }
  if (g_admin_mode == (char)3) {
    if ((signed char)typed[0] == 8) {
      if (*g_save_names[g_admin_slot]) {
        g_save_names[g_admin_slot][strlen(g_save_names[g_admin_slot]) - 1] = 0;
      }
    }
    else if ((signed char)typed[0] == 0xd) {
      write_savegame(g_admin_slot);
      return 0;
    }
    else if (strlen(g_save_names[g_admin_slot]) < 0x1e && (int)text_pixel_width(g_save_names[g_admin_slot],strlen(g_save_names[g_admin_slot])) <= 0x100) {
      if (g_ctype_table[(unsigned char)(typed[0] + 1)].printable) {
        switch (typed[0]) {
          case '[':
          case '`':
          case '{':
          case '@':
          case '~':
          case '^':
          case '|':
          case '\\':
          case '}':
          case ']':
            break;
          default:
            strcat(g_save_names[g_admin_slot],typed);
            break;
        }
      }
    }
    g_admin_panel->flags |= 4;
  }
  return EVENT_DONE;
}

/** @brief Runs the administration menu (load, save, new game, quit, volume, difficulty). The game clock stands still meanwhile.
 *  @param in_game 0 when it is opened from the title screen.
 *  @return a main-loop code: 0xfe screens and the like, or the loaded world.
 *  @note [asm] DOS VA 0x1200d, 1148 bytes. */
int adminmnu_run(int in_game)
{
  if (0) return 0;


  g_options_changed = 0;
  WinHandler item;
  char names[9 * 0x1f];
  int i;
  uint *hum;
  int ambient;
  int clock;
  g_lights_next_tick = 0;
  hum = (uint *)sound_load_sample("rgcd.mac",0,0);
  if (hum != 0) {
    sound_play((DosSample *)hum,sound_get_volume());
  }
  for (i = 0; i < 9; ++i) {
    crt_sprintf(names + i * 0x1f,"Save Game %d",i + 1);
  }
  for (i = 0; i < 9; ++i) {
    g_save_names[i] = names + i * 0x1f;
  }
  adminmnu_load_slot_names();
  g_admin_title = "Game paused";
  g_admin_sprite = new("..\\main\\adminmnu.cpp",0x3f0) Sprite("adminmnu.spr",1);
  g_admin_images = new("..\\main\\adminmnu.cpp",0x3f1) MrgFile("adminmnu.mrg");
  g_admin_sprite->set_layer(-2000);
  g_admin_sprite->flags |= 0x2800;
  screen_save_text_state();
  screen_select_font(2);
  screen_set_text_colors(0x92,0);
  adminmnu_create_windows(g_admin_sprite,in_game);
  item.event = WIN_POLL;
  item.arg = 0;
  item.callback = adminmnu_tick;
  g_admin_sprite->add_item(&item);
  item.event = WIN_KEY;
  item.arg = 0;
  item.callback = adminmnu_key;
  g_admin_sprite->add_item(&item);
  memset(g_lights_top,0,sizeof(g_lights_top));
  g_lights_top[0] = 2;
  memset(g_lights_bottom,0,sizeof(g_lights_bottom));
  g_lights_bottom[0] = 2;
  g_admin_mode = 0;
  g_admin_slot = 0;
  awaycurs_cursor_stack(1);
  sounds_enable_ambient(0);
  ambient = g_ambient_enabled;
  g_ambient_enabled = 0;
  clock = g_game_clock;
  int result = newwins_run_window_events(g_admin_sprite,RUN_LOOP_RESTING);
  if ((result & 0xff00) == 0) {
    int elapsed;

    elapsed = g_game_clock - clock;
    g_game_clock = clock;
    sprite_shift_clock(&g_sprite_list,elapsed);
    g_ambient_enabled = ambient;
    if ((result & 0xff) != 0xfe) {
      sounds_enable_ambient(1);
    }
  }
  else {
    g_ambience_arrival_playing = 1;
    g_ambience_room_loaded = 0;
    g_ambience_arrival_started = 1;
    g_ambient_enabled = ambient;
    sounds_load_ambient_track((char *)&g_title_music_name,0,0,0x3fff);
    sounds_enable_ambient(1);
  }
  awaycurs_cursor_stack(0);
  screen_restore_text_state();
  if (hum != 0) {
    sound_free_sample((DosSample *)hum);
  }
  g_admin_sprite->flags &= ~0x2000;
  g_admin_sprite->mark_overlapped(4,&g_admin_sprite->rect,1);
  for (i = 0; i < 3; ++i) {
    if (g_admin_buttons[i] != 0) {
      delete g_admin_buttons[i];
    }
  }
  delete g_admin_images;
  delete g_admin_sprite;
  g_admin_sprite = 0;
  if (g_options_changed) {
    config_write_defaults();
  }
  while (key_read_scancode() != 0) {
    ;
  }
  return result;
}

/** @brief Sets a window's or sprite's drawing layer (+0x10) and asks for the window list to be sorted again.
 *  @note Mac TrekGame.ppc: 0x193484.
 *  @note DOS VA 0x124b8, 33 bytes.
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
void NewwinsWindow::set_layer(int layer)

{
  this->layer = layer;
  g_main_window_flags = g_main_window_flags | 0x40;
  return;
}

/** @brief Returns the sound effect volume.
 *  @note DOS VA 0x124dc, 30 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
int sound_get_volume(void)

{
  return g_sound_volume;
}
