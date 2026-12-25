/** @file cpputils.cpp
 *  @brief Rolling credits display and endgame sequence handlers.
 *  @note [asm] DOS STTNG.OVL 0x142e8..0x147d6.
 */

#include "colors.h"
#include "codes.h"
#include "platform.h"
#include "types.h"
#include <string.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "adminmnu.h"
#include "converse.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "lowlevel.h"
#include "object.h"
#include "resmgr.h"
#include "sounds.h"
#include "sprite.h"
#include "talk.h"
#include "univrtns.h"
#include "util.h"
#include "string_casts.h"
#include "object_codes.h"
#define CREDITS_SHOWN 0xff
#define ENDING_CONVERSATION 0x22        /**< the last speech */
#define ENDING_SITUATION 0x2b
#define ENDING_COUNT 14                /**< the last speech has a line for every ending */
#define CREDITS_PAGE_UNITS 0x451       /**< clock units a page of the credits stays: 3.8 seconds */


/** The blue ramp the credits are drawn with, for the palette colours from PALETTE_CREDITS_RAMP. [data] (DOS 0x102c8c) */
extern PaletteRgb g_credits_ramp_colours[8];  /**< DOS 0x102c8c */

/** Playback volume used for the streamed audio resource at start-up (sibling of g_sound_volume 0x102ac4). [inf] (DOS 0x102ac0) */
extern int g_music_volume;  /**< DOS 0x102ac0 */


extern Point16 g_bubble_position;  /**< DOS 0x102f18 */
/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern "C" int g_screen_width;  /**< DOS 0x105340 */
/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern "C" int g_screen_height;  /**< DOS 0x105344 */

/** @brief Display paginated credits text from a resource file while playing a theme audio track.
 *  @note [asm] DOS VA 0x142e8, 824 bytes. */
void cpputils_show_credits(char *text_res, char *audio_res)
{
  char **lines;
  int idx;
  char **line_ptr;
  int line_count;
  int res_size;
  char *raw_text;
  char *tab_pos;
  AudioSample *sample;
  int page_deadline;
  int unused_flag;
  char *cur_line;
  int indent_x;
  int draw_y;
  int skipped;

  raw_text = (char *)resmgr_load(text_res, &res_size);
  sample = 0;
  unused_flag = 0;
  sounds_load_ambient_track("", 0, 0, 0);
  sounds_set_master_volume(FULL_VOLUME);
  mouse_hide();
  cpputils_clear_screen(COLOR_BLACK);
  memcpy(&g_palette[PALETTE_CREDITS_RAMP], g_credits_ramp_colours, sizeof(g_credits_ramp_colours));
  cpputils_show_palette();
  sounds_fade(FADE_OUT, FADE_SCREEN);
  screen_save_text_state();
  screen_select_font(FONT_CREDITS);
  raw_text[res_size - 1] = '\0';
  lines = univrtns_wrap_text(raw_text, 8, 0x2c6);
  line_count = 0;
  for (line_ptr = lines; *line_ptr != 0; line_ptr++, line_count++) {
  }
  sample = sound_open_stream(0, audio_res, 0, 0, g_music_volume);
  page_deadline = g_game_clock + CREDITS_PAGE_UNITS;
  draw_y = 0x19;
  for (idx = 0; idx < line_count; ++idx) {
    cur_line = lines[idx];
    if ((int)key_read() > 0) {
      if (sample != 0) {
        sound_free_sample(sample);
        sample = 0;
      }
      break;
    }
    if (*cur_line) {
      if (strcmp(cur_line, "NL1.5") == 0) {
        draw_y += 0x1f;
      }
      else if (strcmp(cur_line, "NL") == 0) {
        draw_y += 0x15;
      }
      else if (strcmp(cur_line, "NEWPAGE") == 0) {
        screen_mark_dirty(10, 0x19, 0x26c, 0x1c7);
        screen_update_frame();
        sounds_fade(FADE_IN, FADE_SCREEN);
        skipped = 0;
        while (g_game_clock < page_deadline) {
          sounds_service();
          if ((int)key_read() > 0) {
            skipped = 1;
            break;
          }
        }
        if (skipped != 0) {
          if (sample != 0) {
            sound_free_sample(sample);
          }
          sample = 0;
          break;
        }
        sounds_fade(FADE_OUT, FADE_SCREEN);
        cpputils_clear_screen(COLOR_BLACK);
        page_deadline = g_game_clock + CREDITS_PAGE_UNITS;
        draw_y = 0x19;
      }
      else {
        if (*cur_line == '>') {
          cur_line++;
          indent_x = 0x1e;
        }
        else {
          indent_x = 0;
        }
        tab_pos = (char *)strchr(cur_line, '\t');
        if (tab_pos != 0) {
          *tab_pos = '\0';
          screen_draw_text(indent_x + 10, draw_y, cur_line);
          screen_draw_text(300, draw_y, tab_pos + 1);
        }
        else {
          screen_draw_text(indent_x + 10, draw_y, cur_line);
        }
        draw_y += 0x15;
      }
    }
  }
  if (sample != 0) {
    while (sound_is_playing(sample)) {
      sounds_service();
    }
    sound_free_sample(sample);
  }
  univrtns_free_lines(lines);
  screen_restore_text_state();
  mouse_show();
}

/** @brief Play an endgame narration speech and open the main title/admin menu.
 *  @note [asm] DOS VA 0x14620, 152 bytes. */
uint cpputils_end_game(char *speech_tag)
{
  uint menu_result;
  Object *endgame_obj;
  Point16 saved_bounds;

  g_vmstate->leaving_screen = 0;
  saved_bounds = g_bubble_position;
  g_bubble_position.x = 0x32;
  g_bubble_position.y = 0x1c7;
  endgame_obj = object_find(OBJECT_STARFLEET);
  endgame_obj->flags.packed |= OBJ_ACTIVE;
  talk_dispatch_line(WORLD_ENTERPRISE, 0, 0, speech_tag, -1, -1, -1);
  g_bubble_position = saved_bounds;
  do {
    menu_result = adminmnu_run(0);
  } while (menu_result != ADMIN_CLOSED && SCREEN_ARG_BITS(menu_result) == 0);
  return menu_result;
}

/** @brief Run the game ending sequence or credits based on the ending code.
 *  @note [asm] DOS VA 0x146b8, 287 bytes. */
uint cpputils_run_ending(uint ending_code)
{
  uint result;

  while (key_read() != 0) {
  }
  switch (ending_code) {
  case ENDING_CREDITS:
    cpputils_show_credits("credit1.txt", "theme.rac");
    result = CREDITS_SHOWN;
    break;
  case ENDING_CREDITS_B:
    cpputils_show_credits("credit1.txt", "theme.rac");
    result = CREDITS_SHOWN;
    break;
  case ENDING_SHIP_LOST:
    ending_code = 1;
  default:
    cpputils_show_picture("endgame.rm", PICTURE_PALETTE | PICTURE_128_COLOURS | PICTURE_RESET_PALETTE);
    screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
    {
      int i;
      for (i = 0; i < ENDING_COUNT; ++i) {
        converse_apply_change_act(WORLD_ENTERPRISE, ENDING_CONVERSATION, ENDING_SITUATION, i, RESPONSE_DISABLED);
      }
      converse_apply_change_act(WORLD_ENTERPRISE, ENDING_CONVERSATION, ENDING_SITUATION, ending_code - 1, RESPONSE_ENABLED);
      result = cpputils_end_game("@95,34,43");
    }
    break;
  }
  return result;
}

/* ---- the globals that this module owns ---- */
PaletteRgb g_credits_ramp_colours[8] = {{24, 26, 58}, {21, 22, 50}, {17, 19, 43}, {14, 16, 36}, {11, 12, 28}, {8, 9, 21}, {5, 6, 14},
    {2, 2, 6}};
