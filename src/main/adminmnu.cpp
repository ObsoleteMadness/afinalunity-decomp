/** @file adminmnu.cpp */


#include <stdio.h>
#include "colors.h"
#include "codes.h"
#include "keys.h"
#include "platform.h"
#include "types.h"
#include "char_class.h"
#include <math.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "adminmnu.h"
#include "awaycurs.h"
#include "bridge.h"
#include "config.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "lowlevel.h"
#include "sounds.h"
#include "trace.h"
#include "util.h"
#include "string_casts.h"
#include "newwins.h"
#include "resmgr.h"
#include "sprite.h"
/* The two volume sliders of the settings page. */
#define SLIDER_TOP 0x51
#define SLIDER_BOTTOM 0xf3
#define SLIDER_HEIGHT 0xa2
#define MOUSE_ON_MUSIC_SLIDER(mouse) (mouse)->x > 0x14e && (mouse)->x < 0x1cd && (mouse)->y > SLIDER_TOP && (mouse)->y < SLIDER_BOTTOM
#define MOUSE_ON_SOUND_SLIDER(mouse) (mouse)->x > 0xb0 && (mouse)->x < 0x12e && (mouse)->y > SLIDER_TOP && (mouse)->y < SLIDER_BOTTOM
#define QUIETEST_VOLUME 800             /**< anything lower is silence */
#define SAVE_SLOTS 9
#define TOP_LIGHTS 11                   /**< the running lights above and below the menu */
#define BOTTOM_LIGHTS 14

/* Rectangles of the screen: left, top, right, bottom. */
#define YES_BUTTON 0xbc, 0xa8, 0x11a, 0xb9   /**< the YES button of the question */
#define MOUSE_ON_YES(mouse) ((mouse)->x > 0xbc && (mouse)->x < 0x11a && (mouse)->y > 0xa8 && (mouse)->y < 0xb9)
#define MOUSE_ON_NO(mouse) ((mouse)->x > 0x165 && (mouse)->x < 0x1c7 && (mouse)->y > 0xa8 && (mouse)->y < 0xb9)

/** Sound volume setting (read by sound_get_volume / shiploop_get_sound_volume). Lives in the INI/options data area. [asm] (DOS 0x102ac4) */
extern int g_sound_volume;  /**< DOS 0x102ac4 */

/** Flag byte inside the main window record (+0x15); energize ORs 0x40 into it. [inf] (DOS 0x18aa59) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */

/** Sprite list/manager passed to sprite_update_all. [inf] (DOS 0x20fa10) */
#include "sprite_table.h"

/** Playback volume used for the streamed audio resource at start-up (sibling of g_sound_volume 0x102ac4). [inf] (DOS 0x102ac0) */
extern int g_music_volume;  /**< DOS 0x102ac0 */

/** Selected save-game slot. [inf] (DOS 0x18952c) */
extern int g_admin_slot;  /**< DOS 0x18952c */

/** Voices= of STTNG.INI: speech is played. Raising the sound volume in the admin menu switches it on. [data] INI table 0x102b6c; DOS 0x18955a. */
extern char g_voices_on;  /**< DOS 0x18955a */

/** Word whose high byte (at +2) selects the title screen variant. [inf] (DOS 0x189554) */

/** Title screen flag set to 1. [inf] (DOS 0x20fd85) */
extern byte g_ambience_arrival_playing;  /**< DOS 0x20fd85 */

/** Title screen flag cleared to 0. [inf] (DOS 0x20fd86) */
extern byte g_ambience_room_loaded;  /**< DOS 0x20fd86 */

/** Title screen flag set to 1. [inf] (DOS 0x20fd87) */
extern byte g_ambience_arrival_started;  /**< DOS 0x20fd87 */

/** Width and height at the start of a bitmap. */
struct ImageSize { short width; short height; };
/** One section of a saved game: its tag and the function that reads (size > 0) or writes (0) it. */
struct SaveSection { int tag; int (*io)(FILE *file,int size); };

/** The nine sections of a saved game (DOS 0x102a60). */
extern SaveSection g_save_sections[];  /**< DOS 0x102a60 */
/** Names of the nine save slots (DOS 0x189508). */
/** The names of the nine saved games, 31 bytes each, in SAVEGAME.IDX. */
#define SAVE_NAMES_BYTES (9 * 31)
extern char *g_save_names[SAVE_SLOTS];   /**< DOS 0x189508 */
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
extern signed char g_lights_top[TOP_LIGHTS];  /**< DOS 0x1894ec */
extern signed char g_lights_bottom[BOTTOM_LIGHTS];  /**< DOS 0x1894f8 */
/** 0 lets all lights shine instead of running (DOS 0x102a5c). */
extern int g_lights_running;  /**< DOS 0x102a5c */
/** Clock time of the next step of the lights (DOS 0x1894e8). */
extern int g_lights_next_tick;  /**< DOS 0x1894e8 */
/** Ambient sound switch (DOS 0x189559). */
extern char g_ambient_enabled;  /**< DOS 0x189559 */
#include "bridge_sounds.h"
#define ANIM_NEW_GAME 3                  /**< the menu's sprite with the button lit */
#define ANIM_QUIT 4
#define ANIM_SETTINGS 5
#define SAVE_NAME_BYTES 31               /**< a saved game's name with its end */
#define SLOT_HEIGHT 21                   /**< a line of the list of saved games */
#define SOUND_LEVELS_LEFT 0x22           /**< of SOUND_LEVELS_BUTTON */
#define SOUND_LEVELS_TOP 0x141
#define SOUND_LEVEL_LEFT 0xb0            /**< the two columns of level lights */
#define MUSIC_LEVEL_LEFT 0x14e

/* Places on the screen: left, top, right, bottom (or left, top). */
#define LOAD_BUTTON 0x2d, 0xfd, 0x93, 0x10f
#define SAVE_BUTTON 0x10f, 0xfe, 0x174, 0x10f
#define NEW_BUTTON 0x2d, 0x11c, 0x92, 0x12d
#define QUIT_BUTTON 0x111, 0x11c, 0x176, 0x12d
#define SOUND_LEVELS_BUTTON 0x22, 0x141, 0xb0, 0x16b
#define TEXT_BUTTON 0x22, 0x171, 0xb0, 0x19b
#define DIFFICULTY_BUTTON 0xb8, 0x142, 0x180, 0x16d
#define RESUME_BUTTON 0x108, 0x1ae, 0x180, 0x1d7
#define SCREEN_PANEL 0x3e, 0x28, 0x166, 0xf5     /**< the slots, the volumes or the logo */
#define CANCEL_BUTTON 0xa6, 0x10c, 0x101, 0x11d
#define LIGHTS_WINDOW 5, 5, 10, 10               /**< only there for its draw event */
#define TITLE_LINE 0xd8, 0x15, 0x178, 0x25
#define YES_PICTURE 0xbc, 0xa8

/** Pictures of the admin menu's archive. */
enum AdminPicture {
  PIC_SAVE_FIELD = 2, PIC_LOAD_FIELD, PIC_SAVE_LAST_FIELD, PIC_LOAD_LAST_FIELD, PIC_EASY, PIC_EASY_PRESSED,
  PIC_NORMAL, PIC_NORMAL_PRESSED, PIC_HARD, PIC_HARD_PRESSED, PIC_TEXT_OFF, PIC_TEXT_OFF_PRESSED,
  PIC_TEXT_ON, PIC_TEXT_ON_PRESSED, PIC_RESUME, PIC_RESUME_PRESSED, PIC_LIGHT_DARK, PIC_LIGHT_HALF, PIC_LIGHT_BRIGHT,
  PIC_SOUND_LEVELS = 22, PIC_LEVEL_OFF, PIC_LEVEL_ON, PIC_CANCEL_PRESSED, PIC_NO_PRESSED, PIC_YES_PRESSED,
  PIC_DIFFICULTY_DISABLED
};
#define LIGHTS_UNITS 0x14              /**< clock units between two redraws of the running lights */


/** @brief Reads the slot names from savegame\\savegame.idx when there is one.
 *  @note [asm] DOS VA 0x10003. */
void adminmnu_load_slot_names(void)

{
  char file_name [256];
  FILE *file;
  
  sprintf(file_name,"%ssavegame\\savegame.idx",&g_install_path);
  file = fopen(file_name,"rb");
  if (file != 0) {
    record_read(g_save_names[0],SAVE_NAMES_BYTES,1,file);
    fclose(file);
  }
  return;
}

#if defined(FIX_1995_BUGS)
#include "object_codes.h"
#include "awayteam.h"
#endif
/** @brief Loads savegame\savegame.<slot+1>: the STTNG_GAME header, then each section through its handler.
 *  @param slot slot number; -1 loads savegame.0, the restart game.
 *  @return the loaded world with screen 0xff (a main-loop result code), or -1 on failure.
 *  @note [asm] DOS VA 0x10081, 484 bytes. */
int load_savegame(int slot)
{
  char header[256];
  char path[256];
  FILE *file;
  int tag;
  int size;
  unsigned section;
  int loaded;

  loaded = 0;
  awaycurs_idle_cursor_timer(1);
  sprintf(path,"%ssavegame\\savegame.%d",&g_install_path,slot + 1);
  file = fopen(path,"rb");
  if (file != 0) {
    bridge_cleanup_sprites(1);
    sounds_fade(FADE_OUT, FADE_SOUND | FADE_SCREEN);
    if (record_read(header,sizeof("STTNG_GAME"),1,file) == 1) {
      if (memcmp(header,"STTNG_GAME",sizeof("STTNG_GAME")) == 0) {
        for (section = 0; section < SAVE_SLOTS; ++section) {
          if (record_read(&tag,sizeof(tag),1,file) != 1) {
            mono_print("Failed to read iotype!\n");
            break;
          }
          if (tag != g_save_sections[section].tag) {
            mono_print("Not cookie we expect!\n");
            break;
          }
          if (record_read(&size,sizeof(size),1,file) != 1) {
            mono_print("Read size of block in error!\n");
            break;
          }
          if (g_save_sections[section].io(file,size - sizeof(size)) < 0) {
            mono_print("FuncPtr(%d) returned errorcode!\n",section);
            break;
          }
          dbgmenu_tools_memory_sanity_check();
        }
        if (section >= SAVE_SLOTS) {
          loaded = 1;
        }
      }
    }
    fclose(file);
  }
  awaycurs_idle_cursor_timer(0);
  if (loaded == 0) {
    mono_print("Load game error in ADMINMNU.CPP\n");
    g_admin_mode = ADMIN_CHOOSE_LOAD;
    return -1;
  }
#if defined(FIX_1995_BUGS)
  g_away_from_saved_game = g_vmstate->world != 0 && g_vmstate->world != WORLD_ENTERPRISE;
#endif
  return g_vmstate->world | 0xff00;
}

/** @brief Writes savegame\savegame.<slot+1>: the header, then each section as tag, size and data; then the slot names (savegame.idx) unless the slot is -1.
 *  @note [asm] DOS VA 0x10265, 600 bytes. */
void write_savegame(int slot)
{
  FILE *file;
  char path[256];
  int saved;
  int start;
  int end;
  int size;

  saved = 0;
  sprintf(path,"%ssavegame\\savegame.%d",&g_install_path,slot + 1);
  {
  unsigned section;

  file = fopen(path,"wb");
  if (file != 0) {
    if (record_write("STTNG_GAME",sizeof("STTNG_GAME"),1,file) == 1) {
      for (section = 0; section < SAVE_SLOTS; ++section) {
        if (record_write(&g_save_sections[section].tag,sizeof(g_save_sections[section].tag),1,file) != 1) {
          mono_print("Failed to write IO type\n");
          break;
        }
        start = ftell(file);
        if (record_write(&start,sizeof(start),1,file) != 1) {
          mono_print("Failed to write filler\n");
          break;
        }
        if (g_save_sections[section].io(file,0) < 0) {
          mono_print("FuncPtr return error code\n");
          break;
        }
        end = ftell(file);
        size = end - start;
        fseek(file,start,0);
        if (record_write(&size,sizeof(size),1,file) != 1) {
          mono_print("Block size incorrect\n");
          break;
        }
        fseek(file,end,0);
      }
      if (section >= SAVE_SLOTS) {
        saved = 1;
      }
    }
    fclose(file);
  }
  }
  if (saved == 0) {
    mono_print("Save game failed in somewhere in ADMINMNU.CPP!\n");
  }
  else if (slot != -1) {
    char index_path[256];
    FILE *index_file;

    sprintf(index_path,"%ssavegame\\savegame.idx",&g_install_path);
    index_file = fopen(index_path,"wb");
    if (index_file != 0) {
      record_write(g_save_names[0],SAVE_NAMES_BYTES,1,index_file);
      fclose(index_file);
    }
  }
}

/** @brief Button callback: toggles the option at 0x102abc [inf: speech text] and shows the matching button images.
 *  @return -2: event handled.
 *  @note [asm] DOS VA 0x104bd, 214 bytes. */
int adminmnu_toggle_text(NewwinsButton *button)
{
  NewwinsButton *self;
  void *up;
  void *down;

  self = button;
  sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
  g_speech_text_enabled = !g_speech_text_enabled;
  if (g_speech_text_enabled) {
    up = g_admin_images->entry(PIC_TEXT_ON);
    down = g_admin_images->entry(PIC_TEXT_ON_PRESSED);
  }
  else {
    up = g_admin_images->entry(PIC_TEXT_OFF);
    down = g_admin_images->entry(PIC_TEXT_OFF_PRESSED);
  }
  self->swap_images(&up,&down,0);
  g_options_changed = 1;
  return EVENT_DONE;
}

/** Picks the two pictures of the difficulty button. */
#define DIFFICULTY_IMAGES(up, down) \
  switch (g_difficulty) { \
  case DIFFICULTY_EASY: \
    up = g_admin_images->entry(PIC_EASY); \
    down = g_admin_images->entry(PIC_EASY_PRESSED); \
    break; \
  case DIFFICULTY_NORMAL: \
    up = g_admin_images->entry(PIC_NORMAL); \
    down = g_admin_images->entry(PIC_NORMAL_PRESSED); \
    break; \
  case DIFFICULTY_HARD: \
  default: \
    up = g_admin_images->entry(PIC_HARD); \
    down = g_admin_images->entry(PIC_HARD_PRESSED); \
    break; \
  }

/** @brief Button callback: steps the difficulty (0-2) and shows its button images.
 *  @return -2: event handled.
 *  @note [asm] DOS VA 0x10593, 299 bytes. */
int adminmnu_cycle_difficulty(NewwinsButton *button)
{
  NewwinsButton *self;
  void *up;
  void *down;

  self = button;
  sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
  g_difficulty = (*&g_difficulty + 1) % 3;
  DIFFICULTY_IMAGES(up, down);
  self->swap_images(&up,&down,0);
  g_options_changed = 1;
  return EVENT_DONE;
}

/** @brief Click callback of the resume button: plays the button sound and returns 0 (leave the menu).
 *  @note [asm] DOS VA 0x106be, 49 bytes. */
int adminmnu_resume(void)

{
  
  sound_play(g_bridge_sounds[SOUND_BUTTON],sound_get_volume());
  return 0;
}

int adminmnu_start_new_game(void)

{
  
  sound_play(g_bridge_sounds[SOUND_SELECT],sound_get_volume());
  g_admin_title = "Start new game";
  g_admin_sprite->set_animation(ANIM_NEW_GAME);
  g_admin_mode = ADMIN_NEW_GAME;
  return EVENT_PASS_ON;
}

int adminmnu_quit_game(void)

{
  
  sound_play(g_bridge_sounds[SOUND_SELECT],sound_get_volume());
  g_admin_title = "Quit game";
  g_admin_sprite->set_animation(ANIM_QUIT);
  g_admin_mode = ADMIN_QUIT;
  return EVENT_PASS_ON;
}

/** @brief Button callback: opens or closes the two volume sliders.
 *  @return -1: redraw.
 *  @note [asm] DOS VA 0x10793, 126 bytes. */
int adminmnu_select_sound_volume(void)
{
  sound_play(g_bridge_sounds[SOUND_SELECT],sound_get_volume());
  g_admin_title = "Select sound volume";
  if (g_admin_mode == (char)ADMIN_SETTINGS) {
    g_admin_sprite->set_animation(0);
    g_admin_mode = 0;
    g_admin_title = "Game paused";
  }
  else {
    g_admin_sprite->set_animation(ANIM_SETTINGS);
    g_admin_mode = ADMIN_SETTINGS;
  }
  return EVENT_PASS_ON;
}

int adminmnu_select_game_load(void)

{
  
  sound_play(g_bridge_sounds[SOUND_SELECT],sound_get_volume());
  g_admin_title = "Select game to load";
  g_admin_sprite->set_animation(1);
  g_admin_mode = ADMIN_CHOOSE_LOAD;
  return EVENT_PASS_ON;
}

int adminmnu_select_slot_save(void)

{
  
  sound_play(g_bridge_sounds[SOUND_SELECT],sound_get_volume());
  g_admin_title = "Select slot to save";
  g_admin_sprite->set_animation(2);
  g_admin_mode = ADMIN_SAVE;
  g_admin_panel->flags |= WIN_REDRAW;
  return EVENT_DONE;
}

/** @brief Shows a pressed yes/no box, reloads the slot names and returns the menu to its idle picture.
 *  @param image picture of the pressed box, drawn at left, top.
 *  @note [asm] DOS VA 0x108be, 129 bytes. */
void adminmnu_show_answer(int image,int left,int top,int right,int bottom)
{
  screen_draw_image((short)left,(short)top,g_admin_images->entry(image));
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
  WinInput *mouse;
  int slot;
  int top;
  int bottom;

  mouse = event_data;
  switch (g_admin_mode) {
  case ADMIN_SAVE:
    g_admin_title = "Press Enter to save";
    g_admin_panel->flags |= WIN_REDRAW;
  case ADMIN_CHOOSE_LOAD: {
    int picked;

    sound_play(g_bridge_sounds[SOUND_CLICK],sound_get_volume());
    if (event->event == WIN_PRESS) {
      picked = 0;
      for (slot = 0; slot < SAVE_SLOTS; ++slot) {
        top = window->rect.top + 0x12 + slot * SLOT_HEIGHT;
        bottom = window->rect.top + 0x12 + (slot + 1) * SLOT_HEIGHT;
        if (top < mouse->y && bottom > mouse->y) {
          g_admin_slot = slot;
          g_admin_sprite->flags |= WIN_REDRAW;
          ((NewwinsWindow *)g_admin_sprite)->mark_overlapped(WIN_REDRAW,&g_admin_sprite->rect,1);
          picked = 1;
          if (g_admin_mode == (char)1)
            g_admin_mode = ADMIN_LOAD;
        }
      }
      if (picked == 0) {
        if (mouse->x > 0x112 && mouse->x < 0x16c && mouse->y > 0x10d && mouse->y < 0x180) {
          g_admin_mode = 0;
          adminmnu_show_answer(PIC_CANCEL_PRESSED,0x112,0x10d,0x16c,0x180);
        }
      }
    }
    break;
  }
  case ADMIN_NEW_GAME:
    sound_play(g_bridge_sounds[SOUND_CLICK],sound_get_volume());
    if (event->event == WIN_PRESS) {
      if (MOUSE_ON_YES(mouse)) {
        screen_draw_image(YES_PICTURE,g_admin_images->entry(PIC_YES_PRESSED));
        screen_mark_dirty(YES_BUTTON);
        return load_savegame(-1);
      }
      if (MOUSE_ON_NO(mouse)) {
        g_admin_mode = 0;
        adminmnu_show_answer(PIC_NO_PRESSED,0x165,0xa8,0x1c7,0xb9);
      }
    }
    break;
  case ADMIN_QUIT:
    sound_play(g_bridge_sounds[SOUND_CLICK],sound_get_volume());
    if (event->event == WIN_PRESS) {
      if (MOUSE_ON_YES(mouse)) {
        screen_draw_image(YES_PICTURE,g_admin_images->entry(PIC_YES_PRESSED));
        screen_mark_dirty(YES_BUTTON);
        screen_update_frame();
        cpputils_delay(1);
        g_vmstate->world = 0;
        g_vmstate->screen = SCREEN_ENDING;
        g_vmstate->nextEntrance = ENDING_CREDITS_B;
        return SCREEN_WITH_ARG(SCREEN_ENDING, ENDING_CREDITS_B);
      }
      if (MOUSE_ON_NO(mouse)) {
        g_admin_mode = 0;
        adminmnu_show_answer(PIC_NO_PRESSED,0x165,0xa8,0x1c7,0xb9);
      }
    }
    break;
  case ADMIN_SETTINGS:
    if (MOUSE_ON_MUSIC_SLIDER(mouse)) {
      int saved_volume;

      g_music_volume = (SLIDER_BOTTOM - mouse->y + 1) * FULL_VOLUME / SLIDER_HEIGHT;
      if (g_music_volume < QUIETEST_VOLUME)
        g_music_volume = 0;
      saved_volume = g_sound_volume;
      g_sound_volume = g_music_volume;
      sound_play(g_bridge_sounds[SOUND_CLICK],sound_get_volume());
      g_sound_volume = saved_volume;
    }
    else if (MOUSE_ON_SOUND_SLIDER(mouse)) {
      g_sound_volume = (SLIDER_BOTTOM - mouse->y + 1) * FULL_VOLUME / SLIDER_HEIGHT;
      if (g_sound_volume < QUIETEST_VOLUME)
        g_sound_volume = 0;
      else
        g_voices_on = 1;
      sound_play(g_bridge_sounds[SOUND_CLICK],sound_get_volume());
      mono_print("%d\n",g_sound_volume);
    }
    g_admin_panel->flags |= WIN_REDRAW;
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
  screen_select_font(FONT_GREY);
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
      for (slot = 0; slot < SAVE_SLOTS; ++slot) {
        strcpy(name,g_save_names[slot]);
        if (slot == g_admin_slot && g_admin_mode != (char)1) {
          screen_select_font(FONT_GREY);
          if (g_admin_mode == (char)2) {
            if (slot == SAVE_SLOTS - 1) {
              marker = (ImageSize *)g_admin_images->entry(PIC_LOAD_LAST_FIELD);
            }
            else {
              marker = (ImageSize *)g_admin_images->entry(PIC_LOAD_FIELD);
            }
          }
          else if (g_admin_mode == (char)ADMIN_SAVE) {
            if (slot == SAVE_SLOTS - 1) {
              marker = (ImageSize *)g_admin_images->entry(PIC_SAVE_LAST_FIELD);
            }
            else {
              marker = (ImageSize *)g_admin_images->entry(PIC_SAVE_FIELD);
            }
            strcat(name,"_  ");
          }
          top = g_admin_panel->rect.top + 0xf + slot * SLOT_HEIGHT;
          bottom = g_admin_panel->rect.top + 0xf + (slot + 1) * SLOT_HEIGHT;
          ImageSize *size = marker;
          screen_draw_image_clipped(g_admin_panel->rect.left + size->width / 2 - 9,size->height / 2 + top - 6,marker);
          screen_mark_dirty(g_admin_panel->rect.left - 10,top - 4,g_admin_panel->rect.right + 10,bottom + 10);
          if (g_admin_mode == (char)2) {
            screen_draw_text(window->rect.left + 2,window->rect.top + (slot + 1) * SLOT_HEIGHT,name);
            g_admin_mode = 0;
            load = 1;
          }
        }
        screen_draw_text(window->rect.left + 2,window->rect.top + (slot + 1) * SLOT_HEIGHT,name);
        screen_select_font(FONT_BLUE);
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

        screen_draw_image(g_admin_sprite->rect.left + SOUND_LEVELS_LEFT,g_admin_sprite->rect.top + SOUND_LEVELS_TOP,g_admin_images->entry(PIC_SOUND_LEVELS));
        screen_mark_dirty(g_admin_sprite->rect.left + SOUND_LEVELS_LEFT,g_admin_sprite->rect.top + SOUND_LEVELS_TOP,g_admin_sprite->rect.left + 0xb0,g_admin_sprite->rect.top + 0x16b);
        sound_y = SLIDER_BOTTOM - g_sound_volume * SLIDER_HEIGHT / FULL_VOLUME - 3;
        music_y = SLIDER_BOTTOM - g_music_volume * SLIDER_HEIGHT / FULL_VOLUME - 3;
        for (y = 0xed; y >= SLIDER_TOP; y += -6) {
          screen_draw_image(SOUND_LEVEL_LEFT,y,y >= sound_y ? g_admin_images->entry(PIC_LEVEL_ON) : g_admin_images->entry(PIC_LEVEL_OFF));
          screen_draw_image(MUSIC_LEVEL_LEFT,y,y >= music_y ? g_admin_images->entry(PIC_LEVEL_ON) : g_admin_images->entry(PIC_LEVEL_OFF));
        }
        screen_mark_dirty(SOUND_LEVEL_LEFT,SLIDER_TOP,0x1cd,SLIDER_BOTTOM);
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
  void *images[3];
  int any;
  int light;
  int x;
  int y;

  images[0] = g_admin_images->entry(PIC_LIGHT_DARK);
  images[1] = g_admin_images->entry(PIC_LIGHT_HALF);
  images[2] = g_admin_images->entry(PIC_LIGHT_BRIGHT);
  any = 0;
  for (light = TOP_LIGHTS - 1; light >= 0; light += -1) {
    x = g_admin_sprite->rect.left + 0x2d + light * 0xd;
    y = g_admin_sprite->rect.top + 0xe;
    screen_draw_image(x,y,images[g_lights_top[light]]);
    screen_mark_dirty(x - 0x1a,y,x + 0xd,y + 0x1a);
    if (g_lights_top[light] != (signed char)0) {
      --g_lights_top[light];
      if (g_lights_top[light]) {
        if (g_lights_running != 0 && (light + 1 < TOP_LIGHTS || light == 0)) {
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
  for (light = BOTTOM_LIGHTS - 1; light >= 0; light += -1) {
    x = g_admin_sprite->rect.left + 0xc1 + light * 0xd;
    y = g_admin_sprite->rect.top + 0x183;
    screen_draw_image(x,y,images[g_lights_bottom[light]]);
    screen_mark_dirty(x - 0x1a,y,x + 0xd,y + 0x1a);
    if (g_lights_bottom[light] != (signed char)0) {
      --g_lights_bottom[light];
      if (g_lights_bottom[light]) {
        if (g_lights_running != 0 && (light + 1 < BOTTOM_LIGHTS || light == 0)) {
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
  void *up;
  void *down;
  NewwinsWindow *area;

  area = new("..\\main\\adminmnu.cpp",0x33a) NewwinsWindow(parent,LOAD_BUTTON,0);
  ADD_HANDLER(area, item, WIN_PRESS, 0, adminmnu_select_game_load);
  if (in_game != 0) {
    area = new("..\\main\\adminmnu.cpp",0x33e) NewwinsWindow(parent,SAVE_BUTTON,0);
    ADD_HANDLER(area, item, WIN_PRESS, 0, adminmnu_select_slot_save);
  }
  area = new("..\\main\\adminmnu.cpp",0x342) NewwinsWindow(parent,NEW_BUTTON,0);
  ADD_HANDLER(area, item, WIN_PRESS, 0, adminmnu_start_new_game);
  area = new("..\\main\\adminmnu.cpp",0x345) NewwinsWindow(parent,QUIT_BUTTON,0);
  ADD_HANDLER(area, item, WIN_PRESS, 0, adminmnu_quit_game);
  area = new("..\\main\\adminmnu.cpp",0x348) NewwinsWindow(parent,SOUND_LEVELS_BUTTON,0);
  ADD_HANDLER(area, item, WIN_PRESS, 0, adminmnu_select_sound_volume);
  if (g_speech_text_enabled) {
    up = g_admin_images->entry(PIC_TEXT_ON);
    down = g_admin_images->entry(PIC_TEXT_ON_PRESSED);
  }
  else {
    up = g_admin_images->entry(PIC_TEXT_OFF);
    down = g_admin_images->entry(PIC_TEXT_OFF_PRESSED);
  }
  g_admin_buttons[0] = new("..\\main\\adminmnu.cpp",0x355) NewwinsButton(parent,TEXT_BUTTON,up,down,0,(void *)adminmnu_toggle_text);
  DIFFICULTY_IMAGES(up, down);
  g_admin_buttons[1] = new("..\\main\\adminmnu.cpp",0x367) NewwinsButton(parent,DIFFICULTY_BUTTON,up,down,g_admin_images->entry(PIC_DIFFICULTY_DISABLED),(void *)adminmnu_cycle_difficulty);
  if (g_vmstate->awayTeam != 0 || g_vmstate->stunnedCrew != 0)
    g_admin_buttons[1]->flags |= WIN_DISABLED;
  if (in_game != 0)
    g_admin_buttons[2] = new("..\\main\\adminmnu.cpp",0x36e) NewwinsButton(parent,RESUME_BUTTON,g_admin_images->entry(PIC_RESUME),g_admin_images->entry(PIC_RESUME_PRESSED),0,(void *)adminmnu_resume);
  else
    g_admin_buttons[2] = 0;
  g_admin_panel = new("..\\main\\adminmnu.cpp",0x377) NewwinsWindow(parent,SCREEN_PANEL,0);
  ADD_HANDLER(g_admin_panel, item, WIN_DRAW, 0, adminmnu_draw_panel);
  ADD_HANDLER(g_admin_panel, item, WIN_PRESS, 0, adminmnu_handle_panel_click);
  ADD_HANDLER(g_admin_panel, item, WIN_DRAG, 0, adminmnu_handle_panel_click);
  g_admin_panel->flags |= WIN_REDRAW | WIN_MASKED;
  area = new("..\\main\\adminmnu.cpp",0x37d) NewwinsWindow(parent,CANCEL_BUTTON,0);
  ADD_HANDLER(area, item, WIN_PRESS, 0, adminmnu_handle_panel_click);
  g_admin_lights = new("..\\main\\adminmnu.cpp",0x380) NewwinsWindow(parent,LIGHTS_WINDOW,0);
  g_admin_lights->flags |= WIN_MASKED;
  ADD_HANDLER(g_admin_lights, item, WIN_DRAW, 0, adminmnu_draw_lights);
  area = new("..\\main\\adminmnu.cpp",0x384) NewwinsWindow(parent,TITLE_LINE,0);
  area->flags |= WIN_MASKED;
  ADD_HANDLER(area, item, WIN_DRAW, 0, adminmnu_draw_title);
}

/** @brief Idle callback: redraws the running lights every 0x14 clock units.
 *  @return -2.
 *  @note [asm] DOS VA 0x11e06, 64 bytes. */
int adminmnu_tick(void)
{
  if (g_lights_next_tick < g_game_clock) {
    g_lights_next_tick = g_game_clock + LIGHTS_UNITS;
    g_admin_lights->flags |= WIN_REDRAW;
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
  if ((signed char)typed[0] == CHAR_ESC) {
    return 0;
  }
  if (g_admin_mode == (char)ADMIN_SAVE) {
    if ((signed char)typed[0] == CHAR_BACKSPACE) {
      if (*g_save_names[g_admin_slot]) {
        g_save_names[g_admin_slot][strlen(g_save_names[g_admin_slot]) - 1] = 0;
      }
    }
    else if ((signed char)typed[0] == CHAR_ENTER) {
      write_savegame(g_admin_slot);
      return 0;
    }
    else if (strlen(g_save_names[g_admin_slot]) < SAVE_NAME_BYTES - 1 && (int)text_pixel_width(g_save_names[g_admin_slot],strlen(g_save_names[g_admin_slot])) <= 0x100) {
      if (IS_PRINTABLE(typed[0])) {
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
    g_admin_panel->flags |= WIN_REDRAW;
  }
  return EVENT_DONE;
}

/** @brief Runs the administration menu (load, save, new game, quit, volume, difficulty). The game clock stands still meanwhile.
 *  @param in_game 0 when it is opened from the title screen.
 *  @return a main-loop code: 0xfe screens and the like, or the loaded world.
 *  @note [asm] DOS VA 0x1200d, 1148 bytes. */
int adminmnu_run(int in_game)
{


  g_options_changed = 0;
  WinHandler item;
  char names[SAVE_SLOTS * SAVE_NAME_BYTES];
  int i;
  AudioSample *hum;
  int ambient;
  int clock;
  g_lights_next_tick = 0;
  hum = sound_load_sample("rgcd.mac",0,0);
  if (hum != 0) {
    sound_play(hum,sound_get_volume());
  }
  for (i = 0; i < SAVE_SLOTS; ++i) {
    sprintf(names + i * SAVE_NAME_BYTES,"Save Game %d",i + 1);
  }
  for (i = 0; i < SAVE_SLOTS; ++i) {
    g_save_names[i] = names + i * SAVE_NAME_BYTES;
  }
  adminmnu_load_slot_names();
  g_admin_title = "Game paused";
  g_admin_sprite = new("..\\main\\adminmnu.cpp",0x3f0) Sprite("adminmnu.spr",1);
  g_admin_images = new("..\\main\\adminmnu.cpp",0x3f1) MrgFile("adminmnu.mrg");
  g_admin_sprite->set_layer(LAYER_CURSOR);
  g_admin_sprite->flags |= WIN_MODAL | WIN_OPAQUE;
  screen_save_text_state();
  screen_select_font(FONT_BLUE);
  screen_set_text_colors(COLOR_MINT,0);
  adminmnu_create_windows(g_admin_sprite,in_game);
  ADD_HANDLER(g_admin_sprite, item, WIN_POLL, 0, adminmnu_tick);
  ADD_HANDLER(g_admin_sprite, item, WIN_KEY, 0, adminmnu_key);
  memset(g_lights_top,0,sizeof(g_lights_top));
  g_lights_top[0] = 2;
  memset(g_lights_bottom,0,sizeof(g_lights_bottom));
  g_lights_bottom[0] = 2;
  g_admin_mode = 0;
  g_admin_slot = 0;
  awaycurs_cursor_stack(1);
  sounds_enable_ambient(0);
  ambient = (signed char)g_ambient_enabled;
  g_ambient_enabled = 0;
  clock = g_game_clock;
  int result = newwins_run_window_events(g_admin_sprite,RUN_LOOP_RESTING);
  if (SCREEN_ARG_BITS(result) == 0) {
    int elapsed;

    elapsed = g_game_clock - clock;
    g_game_clock = clock;
    g_sprite_table.shift_clock(elapsed);
    g_ambient_enabled = ambient;
    if (SCREEN_CODE(result) != SCREEN_ENDING) {
      sounds_enable_ambient(1);
    }
  }
  else {
    g_ambience_arrival_playing = 1;
    g_ambience_room_loaded = 0;
    g_ambience_arrival_started = 1;
    g_ambient_enabled = ambient;
    sounds_load_ambient_track("",0,0,AMBIENT_VOLUME);
    sounds_enable_ambient(1);
  }
  awaycurs_cursor_stack(0);
  screen_restore_text_state();
  if (hum != 0) {
    sound_free_sample(hum);
  }
  g_admin_sprite->flags &= ~WIN_OPAQUE;
  g_admin_sprite->mark_overlapped(WIN_REDRAW,&g_admin_sprite->rect,1);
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
  (&g_main_window)->flags = (&g_main_window)->flags | WIN_SORT;
  return;
}

/** @brief Returns the sound effect volume.
 *  @note DOS VA 0x124dc, 30 bytes.
 *  @note Looks out of place in this file: probably an inline function of a header, of which the compiler left one copy in the first module that used it. [inf] */
int sound_get_volume(void)

{
  return g_sound_volume;
}

/* ---- the globals that this module owns ---- */
#include "astro.h"
#include "computer.h"
#include "converse.h"
#include "movie.h"
#include "regions.h"
#include "sensor.h"
#include "space.h"
int g_lights_running = 1;
SaveSection g_save_sections[9] = {{0x544e47, saveio_compstat}, {0x544e47, saveio_aststat}, {0x544e47, saveio_videos}, {0x544e47,
    saveio_screen_regions}, {0x544e47, saveio_conversations}, {0x544e47, saveio_travel_history}, {0x544e47, (int (*)(FILE *, int))saveio_objects}, {0x544e4f,
    saveio_enterprise}, {0x544e4f, saveio_globals}};
char g_speech_text_enabled = 1;
int g_music_volume = 0x7fff;
int g_sound_volume = 0x7fff;
int g_lights_next_tick;
signed char g_lights_top[TOP_LIGHTS];
signed char g_lights_bottom[BOTTOM_LIGHTS];
char *g_save_names[SAVE_SLOTS];
int g_admin_slot;
char *g_admin_title;
char g_admin_mode;
char g_options_changed;
Sprite *g_admin_sprite;
NewwinsButton *g_admin_buttons[3];
MrgFile *g_admin_images;
NewwinsWindow *g_admin_panel;
NewwinsWindow *g_admin_lights;
int g_difficulty;
char g_install_path[144];
