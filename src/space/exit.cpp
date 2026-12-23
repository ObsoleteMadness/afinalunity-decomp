/** @file exit.cpp
 *  @brief space\exit.cpp: the engage commands of the space-combat UI and the Esc "exit the game?" box.
 *
 *  DOS STTNG.OVL 0x97545-0x97e00.  `exit_engage_command` switches the player's ship between its two engage states (0 = hold fire,
 *  1 = engage) and pauses/resumes (2, 3).  `exit_esc_menu` draws EXIT.MRG's confirmation box with Yes/No buttons and, on Yes, ends the
 *  program through sttng_fatal_error.  Compiled with Watcom 10.0a `-3s -od -d2 -s`, compared by tools/src/verify_trek.py.
 *  Logic identical on DOS and Mac; no platform code. */

#include "platform.h"
#include "lists.h"
#include "types.h"
#include "trace.h"
struct MousePollState;
struct MrgArchive;
class SCRIPT;

extern "C" {
void *mem_alloc(unsigned n, const char *tag, const char *file, int line);
}
void screen_draw_image_clipped(int x, int y, void *image);                 /* blit a sprite */
void screen_mark_dirty(int left, int top, int right, int bottom);
void  blit_set_transparent_color(char mode);
void  screen_grab_rect(short x, short y, short w, short h, void *buf, int flag); /* save screen rectangle */
void  screen_draw_image(int x, int y, void *buf); /* restore screen rectangle */
void tactics_reset(SCRIPT *tactics);
void tactics_delegate(SCRIPT *tactics);
void mouse_wait_release(void *mouse);
void audio_update(void);
short mrg_entry_count(int archive);
void cpputils_fill_rect(int left,int top,int right,int bottom,int colour);
void screen_update_frame(void);
void mem_free(void *data, const char *file, int line);

void *operator new(size_t size, const char *file, int line);
void  operator delete(void *p);

struct ExitMrg {
  char data[0x10];
  ExitMrg(const char *name); /**< DOS 0x21aa9 resmgr_mrg_open */
  ~ExitMrg();                /**< DOS 0x21b24 resmgr_mrg_close */
};

int   util_free(void *p);
void *util_alloc_zeroed(int size, const char *file, int line);
MrgArchive *resmgr_mrg_open(MrgArchive *mrg, int res_name);
int resmgr_entry_ptr(void *archive, int entry_index);
MrgArchive *resmgr_mrg_close(MrgArchive *mrg, int dtor_flags);
void *key_read_struct(void);
void mouse_poll(MousePollState *state);
int config_error_exit_code(void);
void  sttng_fatal_error(int code, char *message, int unused);
void  exit_load_art(void);


extern char  g_tactic_unlocked;
extern int   g_exit_mrg;            /**< DOS 0x2113d8: the open EXIT.MRG */
extern int  *g_exit_art;            /**< DOS 0x2113dc: sprite table of EXIT.MRG */
extern int   g_game_clock;               /**< DOS 0x159554 */
extern char  g_mono_modal_flag;

struct MouseState { char visible; char button; char reserved_02[10]; int x; int y; char reserved_14[0x1c]; };   /**< 0x30 bytes [inf] */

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
  int *key;

  escape = 0;
  yes = 0;
  if (g_tactic_unlocked == '\0') {
    return 0;
  }
  saved = 0;
  blit_set_transparent_color(0);
  exit_load_art();
  saved = (short *)mem_alloc(0x1d884, "WinBuffer", "..\\space\\exit.cpp", 0x66);
  screen_grab_rect(0x6e, 0x38, 0x1a4, 0x120, saved + 2, 0);
  saved2 = saved;
  *saved2 = 0x1a4;
  saved2[1] = 0x120;
  cpputils_fill_rect(0x71, 0x3b, 0x20f, 0x155, 0);
  screen_draw_image_clipped(0x140, 200, (void *)(*g_exit_art));
  screen_mark_dirty(0x6e, 0x38, 0x212, 0x158);
  screen_draw_image_clipped(0xce, 0x137, (void *)g_exit_art[1]);
  screen_mark_dirty(0x6a, 0x123, 0x133, 0x14b);
  screen_draw_image_clipped(0x1b3, 0x137, (void *)g_exit_art[3]);
  screen_mark_dirty(0x178, 0x123, 0x1ee, 0x14b);
  screen_update_frame();
  do {
    key = (int *)key_read_struct();
  } while (*key != 0);
  mouse_wait_release(&mouse);
  do {
    mouse_poll((MousePollState *)&mouse);
    key = (int *)key_read_struct();
    if (*key == 0x1b) {
      escape = 1;
    }
    if (mouse.button != '\0') {
      if (mouse.x < 0x6e || 0x212 < mouse.x || mouse.y < 0x38 || 0x158 < mouse.y) {
        screen_draw_image_clipped(0x1b3, 0x137, (void *)g_exit_art[4]);
        screen_mark_dirty(0x178, 0x123, 0x1ee, 0x14b);
        screen_update_frame();
        escape = 1;
        yes = 0;
      }
      if (mouse.x >= 0x6a && mouse.x <= 0x133 && mouse.y >= 0x123 && mouse.y <= 0x14b) {
        screen_draw_image_clipped(0xce, 0x137, (void *)g_exit_art[2]);
        screen_mark_dirty(0x6a, 0x123, 0x133, 0x14b);
        screen_update_frame();
        escape = 1;
        yes = 1;
      }
      if (mouse.x >= 0x178 && mouse.x <= 0x1ee && mouse.y >= 0x123 && mouse.y <= 0x14b) {
        screen_draw_image_clipped(0x1b3, 0x137, (void *)g_exit_art[4]);
        screen_mark_dirty(0x178, 0x123, 0x1ee, 0x14b);
        screen_update_frame();
        escape = 1;
        yes = 0;
      }
      tick = g_game_clock + 0x91;
      do {
      } while (g_game_clock < tick);
    }
    audio_update();
  } while (escape == 0);
  screen_draw_image(0x6e, 0x38, saved);
  screen_mark_dirty(0x6e, 0x38, 0x212, 0x158);
  mem_free(saved, "..\\space\\exit.cpp", 0xc9);
  delete (ExitMrg *)g_exit_mrg;
  g_exit_mrg = 0;
  blit_set_transparent_color(0xd);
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
    delete (ExitMrg *)g_exit_mrg;
    g_exit_mrg = 0;
  }
  g_exit_mrg = (int)new("..\\space\\exit.cpp", 0xf6) ExitMrg("EXIT.MRG");
  count = mrg_entry_count(g_exit_mrg);
  g_exit_art = (int *)mem_alloc(count << 2, "BITMAPS", "..\\space\\exit.cpp", 0xfa);
  if (g_exit_art == 0) {
    trace("%s\n", "Out of Memory!");
    trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\space\\exit.cpp", 0xfd);
    sttng_fatal_error(0, "Out of Memory!", config_error_exit_code());
  }
  for (i = 0; i < count; i++) {
    g_exit_art[i] = resmgr_entry_ptr((void *)g_exit_mrg, (short)i);
  }
}
