/** @file cpputils.cpp
 *  @brief Rolling credits display and endgame sequence handlers.
 *  @note [asm] DOS STTNG.OVL 0x142e8..0x147d6.
 */

#include "platform.h"
#include "types.h"
#include <string.h>
#include "classes.h"
#include "globals.h"
#define NOPROTO_univrtns_cvt_string
#define NOPROTO_sound_open_stream
#include "protos_loose.h"
#include "draft_compat.h"

/** Name of the ambient music track passed to sounds_load_ambient_track at start-up. [inf] Was Ghidra DAT_000f0bb4 (DOS 0xf0bb4). */
#define g_ambient_track_name (DAT_000f0bb4)

/** Live 0x18-byte audio settings block, initialised from g_audio_settings_default. [inf] Was Ghidra DAT_0020f850 (DOS 0x20f850). */
#define g_audio_settings (DAT_0020f850)

/** Default 0x18-byte audio settings block (memcpy source). [inf] Was Ghidra DAT_00102c8c (DOS 0x102c8c). */
#define g_audio_settings_default (DAT_00102c8c)

/** Playback volume used for the streamed audio resource at start-up (sibling of g_sound_volume 0x102ac4). [inf] Was Ghidra DAT_00102ac0 (DOS 0x102ac0). */
#define g_music_volume (DAT_00102ac0)

extern "C" {
int runtime_b2860(const char *a, const char *b);
char *runtime_b290c(const char *s, int c);
}

char **univrtns_cvt_string(char *text, short font, short width);
Menu *sound_open_stream(int id, char *name, unsigned char loop, int flags, undefined4 volume);

struct BubbleBounds {
  short top;
  short bottom;
};

#define g_bubble_bounds (*(BubbleBounds *)((char *)&DAT_00102f16 + 2))
/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_w_int  (*(int *)&DAT_00105340)
/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_h_int  (*(int *)&DAT_00105344)

/** @brief Display paginated credits text from a resource file while playing a theme audio track.
 *  @note [asm] DOS VA 0x142e8, 824 bytes. */
void cpputils_142e8(char *text_res, char *audio_res)
{
  char **lines;
  int idx;
  char **line_ptr;
  int line_count;
  int res_size;
  char *raw_text;
  char *tab_pos;
  Menu *sample;
  int page_deadline;
  int unused_flag;
  char *cur_line;
  int indent_x;
  int draw_y;
  int skipped;

  raw_text = (char *)resmgr_2160c(text_res, (SCRIPT *)&res_size);
  sample = 0;
  unused_flag = 0;
  sounds_load_ambient_track((char *)&g_ambient_track_name, 0, 0, 0);
  sounds_237a0(0x7fff);
  mouse_hide();
  cpputils_clear_screen(0x80);
  memcpy(&g_audio_settings, &g_audio_settings_default, 0x18);
  cpputils_show_palette();
  sounds_set_channel_mode(2, 2);
  awayteam_save_draw_state();
  awayteam_select_font(8);
  raw_text[res_size - 1] = '\0';
  lines = univrtns_cvt_string(raw_text, 8, 0x2c6);
  line_count = 0;
  for (line_ptr = lines; *line_ptr != 0; line_ptr++, line_count++) {
  }
  sample = sound_open_stream(0, audio_res, 0, 0, g_music_volume);
  page_deadline = g_game_clock + 0x451;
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
      if (runtime_b2860(cur_line, "NL1.5") == 0) {
        draw_y += 0x1f;
      }
      else if (runtime_b2860(cur_line, "NL") == 0) {
        draw_y += 0x15;
      }
      else if (runtime_b2860(cur_line, "NEWPAGE") == 0) {
        awayteam_update_span_bounds(10, 0x19, 0x26c, 0x1c7);
        sprite_2769f();
        sounds_set_channel_mode(1, 2);
        skipped = 0;
        while ((int)g_game_clock < page_deadline) {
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
        sounds_set_channel_mode(2, 2);
        cpputils_clear_screen(0x80);
        page_deadline = g_game_clock + 0x451;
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
        tab_pos = runtime_b290c(cur_line, '\t');
        if (tab_pos != 0) {
          *tab_pos = '\0';
          awayteam_33e06(indent_x + 10, draw_y, (Menu *)cur_line);
          awayteam_33e06(300, draw_y, (Menu *)(tab_pos + 1));
        }
        else {
          awayteam_33e06(indent_x + 10, draw_y, (Menu *)cur_line);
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
  univrtns_5f262((Doab *)lines);
  awayteam_restore_draw_state();
  mouse_show();
}

/** @brief Play an endgame narration speech and open the main title/admin menu.
 *  @note [asm] DOS VA 0x14620, 152 bytes. */
uint cpputils_14620(undefined4 speech_tag)
{
  uint menu_result;
  int *endgame_obj;
  BubbleBounds saved_bounds;

  g_vmstate->flag0 = 0;
  saved_bounds = g_bubble_bounds;
  g_bubble_bounds.top = 0x32;
  g_bubble_bounds.bottom = 0x1c7;
  endgame_obj = object_find(0x5f0106);
  *(byte *)(endgame_obj + 1) |= 0x20;
  talk_string(0x5f, (Object *)0, 0, speech_tag, 0xffffffff, 0xffffffff, 0xffffffff);
  g_bubble_bounds = saved_bounds;
  do {
    menu_result = adminmnu_run(0);
  } while (menu_result != 0xff && (menu_result & 0xff00) == 0);
  return menu_result;
}

/** @brief Run the game ending sequence or credits based on the ending code.
 *  @note [asm] DOS VA 0x146b8, 287 bytes. */
uint cpputils_146b8(uint ending_code)
{
  uint result;

  while (key_read() != 0) {
  }
  switch (ending_code) {
  case 3:
    cpputils_142e8("credit1.txt", "theme.rac");
    result = 0xff;
    break;
  case 0x20:
    cpputils_142e8("credit1.txt", "theme.rac");
    result = 0xff;
    break;
  case 4:
    ending_code = 1;
  default:
    cpputils_show_picture("endgame.rm", 0x23);
    awayteam_update_span_bounds(0, 0, g_screen_w_int - 1, g_screen_h_int - 1);
    {
      int i;
      for (i = 0; i < 0xe; ++i) {
        converse_apply_change_act(0x5f, 0x22, 0x2b, i, 3);
      }
      converse_apply_change_act(0x5f, 0x22, 0x2b, ending_code - 1, 2);
      result = cpputils_14620((undefined4)"@95,34,43");
    }
    break;
  }
  return result;
}
