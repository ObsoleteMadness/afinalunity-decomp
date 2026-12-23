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
#include "platform.h"
#include "lists.h"
#include "types.h"
#include "trace.h"
#include "resmgr.h"
#include "mouse_state.h"

/* Rectangles of the screen: left, top, right, bottom. */
#define QUESTION_BOX 0x6e, 0x38, 0x212, 0x158   /**< the box with the question */
#define YES_BUTTON 0x6a, 0x123, 0x133, 0x14b
#define NO_BUTTON 0x178, 0x123, 0x1ee, 0x14b
#define MOUSE_OUTSIDE_BOX(mouse) ((mouse).x < 0x6e || 0x212 < (mouse).x || (mouse).y < 0x38 || 0x158 < (mouse).y)
#define MOUSE_ON_YES(mouse) ((mouse).x >= 0x6a && (mouse).x <= 0x133 && (mouse).y >= 0x123 && (mouse).y <= 0x14b)
#define MOUSE_ON_NO(mouse) ((mouse).x >= 0x178 && (mouse).x <= 0x1ee && (mouse).y >= 0x123 && (mouse).y <= 0x14b)
class SCRIPT;

extern "C" {
void *mem_alloc(unsigned n, const char *tag, const char *file, int line);
}
void screen_draw_image_clipped(int x, int y, void *image);                 /* blit a sprite */
void screen_mark_dirty(int left, int top, int right, int bottom);
void  blit_set_transparent_color(char mode);
void  screen_grab_rect(short x, short y, short w, short h, void *buf, int flag); /* save screen rectangle */
void  screen_draw_image(int x, int y, void *buf); /* restore screen rectangle */
void mouse_wait_release(void *mouse);
void audio_update(void);
void cpputils_fill_rect(int left,int top,int right,int bottom,int colour);
void screen_update_frame(void);
bool mem_free(void *ptr, char *file, int line);

void *operator new(size_t size, const char *file, int line);
void  operator delete(void *p);


struct KeyState;
KeyState *key_read_struct(void);
void mouse_poll(MouseState *state);
int config_error_exit_code(void);
void  sttng_fatal_error(int code, char *message, int unused);
void  exit_load_art(void);


extern char  g_tactic_unlocked;
extern MrgFile *g_exit_mrg;            /**< DOS 0x2113d8: the open EXIT.MRG */
extern void **g_exit_art;            /**< DOS 0x2113dc: sprite table of EXIT.MRG */
extern int   g_game_clock;               /**< DOS 0x159554 */
extern char  g_mono_modal_flag;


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
  saved = (short *)mem_alloc(2 * sizeof(short) + 0x1a4 * 0x120, "WinBuffer", "..\\space\\exit.cpp", 0x66);
  screen_grab_rect(0x6e, 0x38, 0x1a4, 0x120, saved + 2, 0);
  saved2 = saved;
  *saved2 = 0x1a4;
  saved2[1] = 0x120;
  cpputils_fill_rect(0x71, 0x3b, 0x20f, 0x155, 0);
  screen_draw_image_clipped(0x140, 200, g_exit_art[0]);
  screen_mark_dirty(QUESTION_BOX);
  screen_draw_image_clipped(0xce, 0x137, g_exit_art[1]);
  screen_mark_dirty(YES_BUTTON);
  screen_draw_image_clipped(0x1b3, 0x137, g_exit_art[3]);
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
        screen_draw_image_clipped(0x1b3, 0x137, g_exit_art[4]);
        screen_mark_dirty(NO_BUTTON);
        screen_update_frame();
        escape = 1;
        yes = 0;
      }
      if (MOUSE_ON_YES(mouse)) {
        screen_draw_image_clipped(0xce, 0x137, g_exit_art[2]);
        screen_mark_dirty(YES_BUTTON);
        screen_update_frame();
        escape = 1;
        yes = 1;
      }
      if (MOUSE_ON_NO(mouse)) {
        screen_draw_image_clipped(0x1b3, 0x137, g_exit_art[4]);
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
  screen_draw_image(0x6e, 0x38, saved);
  screen_mark_dirty(QUESTION_BOX);
  mem_free(saved, "..\\space\\exit.cpp", 0xc9);
  delete (MrgFile *)g_exit_mrg;
  g_exit_mrg = 0;
  blit_set_transparent_color(TRANSPARENT_COLOR);
  if (yes != 0) {
    g_mono_modal_flag = 1;
    sttng_fatal_error(0, "Program terminated.\n", config_error_exit_code());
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
  g_exit_art = (void **)mem_alloc(count << 2, "BITMAPS", "..\\space\\exit.cpp", 0xfa);
  if (g_exit_art == 0) {
    FATAL_ERROR("Out of Memory!", "..\\space\\exit.cpp", 0xfd);
  }
  for (i = 0; i < count; i++) {
    g_exit_art[i] = g_exit_mrg->entry(i);
  }
}
