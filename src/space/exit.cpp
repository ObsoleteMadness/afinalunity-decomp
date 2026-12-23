/** @file exit.cpp
 *  @brief space\exit.cpp: the engage commands of the space-combat UI and the Esc "exit the game?" box.
 *
 *  DOS STTNG.OVL 0x97545-0x97e00.  `exit_engage_command` switches the player's ship between its two engage states (0 = hold fire,
 *  1 = engage) and pauses/resumes (2, 3).  `exit_esc_menu` draws EXIT.MRG's confirmation box with Yes/No buttons and, on Yes, ends the
 *  program through sttng_fatal_error.  Compiled with Watcom 10.0a `-3s -od -d2 -s`, compared by tools/src/verify_trek.py.
 *  Logic identical on DOS and Mac; no platform code. */

#include "fatal.h"
#include "colors.h"
#include "codes.h"
#include "clock.h"
#include "keys.h"
#include "platform.h"
#include "lists.h"
#include "types.h"
#include "trace.h"
#include "resmgr.h"
#include "mouse_state.h"
#include "audio.h"
#include "config.h"
#include "cpputils.h"
#include "exit.h"
#include "lowlevel.h"
#include "sprite.h"
#include "sttng.h"
#include "util.h"
#define SAVED_WIDTH 420                  /**< size of SAVED_AREA */
#define SAVED_HEIGHT 288

/* Places on the screen: left, top, right, bottom (or left, top). */
#define SAVED_AREA 0x6e, 0x38, 0x1a4, 0x120
#define QUESTION_AREA 0x71, 0x3b, 0x20f, 0x155
#define QUESTION_CENTRE 0x140, 200
#define YES_CENTRE 0xce, 0x137
#define NO_CENTRE 0x1b3, 0x137
#define SAVED_PLACE 0x6e, 0x38

/** Indexes of g_exit_art. */
enum ExitArt { EXIT_ART_QUESTION, EXIT_ART_YES, EXIT_ART_YES_PRESSED, EXIT_ART_NO, EXIT_ART_NO_PRESSED };

/* Rectangles of the screen: left, top, right, bottom. */
#define QUESTION_BOX 0x6e, 0x38, 0x212, 0x158   /**< the box with the question */
#define YES_BUTTON 0x6a, 0x123, 0x133, 0x14b
#define NO_BUTTON 0x178, 0x123, 0x1ee, 0x14b
#define MOUSE_OUTSIDE_BOX(mouse) ((mouse).x < 0x6e || 0x212 < (mouse).x || (mouse).y < 0x38 || 0x158 < (mouse).y)
#define MOUSE_ON_YES(mouse) ((mouse).x >= 0x6a && (mouse).x <= 0x133 && (mouse).y >= 0x123 && (mouse).y <= 0x14b)
#define MOUSE_ON_NO(mouse) ((mouse).x >= 0x178 && (mouse).x <= 0x1ee && (mouse).y >= 0x123 && (mouse).y <= 0x14b)
class SCRIPT;


void *operator new(size_t size, const char *file, int line);
void  operator delete(void *p);


struct KeyState;
void  exit_load_art(void);


extern char g_tactic_unlocked;
extern MrgFile *g_exit_mrg;            /**< DOS 0x2113d8: the open EXIT.MRG */
extern void **g_exit_art;            /**< DOS 0x2113dc: sprite table of EXIT.MRG */
extern "C" int   g_game_clock;               /**< DOS 0x159554 */
extern char g_mono_modal_flag;


/** @brief Esc in space combat: draws the "exit the game?" box (EXIT.MRG) and waits for Yes/No/Esc.  [dec] 0x978e4
 *  @return true if the player confirmed (the program is terminated through sttng_fatal_error in that case).
 *  @note NEAR (986 against 990 bytes): frame layout of the locals differs by one slot. */
bool exit_esc_menu(void)
{
  int escape;
  MouseState mouse;
  int tick;
  short *saved2;
  short *saved;
  int yes;
  KeyState *key;

  escape = 0;
  yes = 0;
  if (g_tactic_unlocked == '\0') {
    return 0;
  }
  saved = 0;
  blit_set_transparent_color(0);
  exit_load_art();
  saved = (short *)mem_alloc(2 * sizeof(short) + SAVED_WIDTH * SAVED_HEIGHT, "WinBuffer", "..\\space\\exit.cpp", 0x66);
  screen_grab_rect(SAVED_AREA, saved + 2, 0);
  saved2 = saved;
  *saved2 = SAVED_WIDTH;
  saved2[1] = SAVED_HEIGHT;
  cpputils_fill_rect(QUESTION_AREA, 0);
  screen_draw_image_clipped(QUESTION_CENTRE, g_exit_art[EXIT_ART_QUESTION]);
  screen_mark_dirty(QUESTION_BOX);
  screen_draw_image_clipped(YES_CENTRE, g_exit_art[EXIT_ART_YES]);
  screen_mark_dirty(YES_BUTTON);
  screen_draw_image_clipped(NO_CENTRE, g_exit_art[EXIT_ART_NO]);
  screen_mark_dirty(NO_BUTTON);
  screen_update_frame();
  do {
    key = key_read_struct();
  } while (key->shift != 0);
  mouse_wait_release(&mouse);
  do {
    mouse_poll(&mouse);
    key = key_read_struct();
    if (key->shift == CHAR_ESC) {
      escape = 1;
    }
    if (mouse.active != '\0') {
      if (MOUSE_OUTSIDE_BOX(mouse)) {
        screen_draw_image_clipped(NO_CENTRE, g_exit_art[EXIT_ART_NO_PRESSED]);
        screen_mark_dirty(NO_BUTTON);
        screen_update_frame();
        escape = 1;
        yes = 0;
      }
      if (MOUSE_ON_YES(mouse)) {
        screen_draw_image_clipped(YES_CENTRE, g_exit_art[EXIT_ART_YES_PRESSED]);
        screen_mark_dirty(YES_BUTTON);
        screen_update_frame();
        escape = 1;
        yes = 1;
      }
      if (MOUSE_ON_NO(mouse)) {
        screen_draw_image_clipped(NO_CENTRE, g_exit_art[EXIT_ART_NO_PRESSED]);
        screen_mark_dirty(NO_BUTTON);
        screen_update_frame();
        escape = 1;
        yes = 0;
      }
      tick = g_game_clock + SECOND_PART(2);
      do {
      } while (g_game_clock < tick);
    }
    audio_update();
  } while (escape == 0);
  screen_draw_image(SAVED_PLACE, saved);
  screen_mark_dirty(QUESTION_BOX);
  mem_free(saved, "..\\space\\exit.cpp", 0xc9);
  delete (MrgFile *)g_exit_mrg;
  g_exit_mrg = 0;
  blit_set_transparent_color(TRANSPARENT_COLOR);
  if (yes != 0) {
    g_mono_modal_flag = 1;
    sttng_fatal_error(EXIT_MESSAGE, "Program terminated.\n", config_error_exit_code());
  }
  return yes == 0 ? 0 : 1;
}

/** @brief Loads EXIT.MRG and builds its sprite table.  [dec] 0x97cc2 */
void exit_load_art(void)
{
  unsigned i;
  int count;

  if (g_exit_mrg != 0) {
    delete (MrgFile *)g_exit_mrg;
    g_exit_mrg = 0;
  }
  g_exit_mrg = new("..\\space\\exit.cpp", 0xf6) MrgFile("EXIT.MRG");
  count = g_exit_mrg->count();
  g_exit_art = (void **)mem_alloc(count * sizeof(void *), "BITMAPS", "..\\space\\exit.cpp", 0xfa);
  if (g_exit_art == 0) {
    FATAL_ERROR("Out of Memory!", "..\\space\\exit.cpp", 0xfd);
  }
  for (i = 0; i < count; i++) {
    g_exit_art[i] = g_exit_mrg->entry(i);
  }
}

/* ---- the globals that this module owns ---- */
MrgFile *g_exit_mrg;
void **g_exit_art;
