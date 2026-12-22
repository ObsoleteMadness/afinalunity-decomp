/** @file talk.cpp
 *  @brief Speech bubbles, dialogue/advice string dispatch, voice filenames, attext rendering, and stock fail lines.
 */

#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "classes.h"
#include "globals.h"
#include "protos_loose.h"
#include "draft_compat.h"
extern void *g_recent_voice_file_a;  /**< DOS 0x1683b4 */
extern void *g_recent_voice_file_b;  /**< DOS 0x1683b8 */
extern void *g_recent_voice_file_c;  /**< DOS 0x1683bc */

/** Object currently speaking in talk_dispatch_line (saved and restored around a line). [dec] (DOS 0x2115c0) */
extern undefined4 g_action_object;  /**< DOS 0x2115c0 */

/** Set to 1 while a talk line is being shown, cleared afterwards. [inf] (DOS 0x1683c0) */
extern undefined4 g_replay_recording;  /**< DOS 0x1683c0 */

#define TALK_FILE "..\\newobj\\talk.cpp"

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern int g_screen_width;  /**< DOS 0x105340 */
/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern int g_screen_height;  /**< DOS 0x105344 */
/** Buffer for the voice (.vac) file name of the current talk line. [inf] (DOS 0x2115e0) */
extern char g_vac_filename[];  /**< DOS 0x2115e0 */

/** The speech bubble window (0x158 bytes). */
class SpeechWindow {
public:
  ~SpeechWindow();                                                              /**< DOS 0x1ebda */
  void operator delete(void *p) { util_free(p); }
  SpeechWindow(int x, int y, char *text, int speaker, void *voice, int talk_anim, int idle_anim); /**< DOS 0x1e3d0 */
  void *operator new(unsigned size, const char *file, int line) { return util_alloc_zeroed(size, file, line); }
  byte reserved_00[0x158];
};

/** Entry in the stock failure dialogue table (g_stock_fail_table). */
struct StockFailEntry {
  int action;
  int obj_id;
  uint flags;
  char *text;
};

#define IS_CLEAR(value, bits) (!((value) & (bits)) ? 1 : 0)

/**
 * @brief Display a speech bubble for an object if it is visible (flag 0x20) and text is non-null.
 * @note [asm] DOS VA 0xafc64
 */
void talk_show_line(Object *self, int text, undefined4 voice)
{
  if (IS_CLEAR(*(dword *)&self->flags, 0x20)) {
    return;
  }
  if (text != 0) {
    sound_set_pan(0, (self->x - 0x140) * 0x4c + 0x8000);
    SpeechWindow *bubble = new (TALK_FILE, 0x4b) SpeechWindow(
      g_screen_width >> 1, g_screen_height >> 1, (char *)text, (int)self->id, (void *)voice, -1, -1);
    newwins_run_window_events(bubble, 1);
    delete bubble;
  }
}

/**
 * @brief Dispatch a tagged dialogue/action string ('!', '@', '^', '~', '|', or plain speech).
 * @note [asm] DOS VA 0xafd5f
 */
void talk_dispatch_line(int world, Object *actor, undefined *speaker_id, char *str,
                 undefined4 voice_group, undefined4 voice_subgroup, undefined4 voice_id)
{
  Object *speaker_obj;
  int idx;
  int next_ch;
  int token;
  char *p;
  char talked;

  if (str == (char *)0) {
    return;
  }
  if (g_vmstate->flag0) {
    return;
  }
  speaker_obj = (Object *)object_find(speaker_id);
  p = str;
  if (*p == '1') {
    mono_print("Wasn\'t expecting an immediate token (1)\n");
    p++;
  }
  next_ch = (signed char)p[1];
  token = (signed char)*p;
  switch (token) {
  case '!':
    {
      int topic;
      int level;
      int can_advise;
      char *advice;
      char advice_flag[4];
      int advice_len;
      char advice_buf[512];
      if (actor != (Object *)0) {
        topic = awaycurs_get_hint_section();
        level = ((bool)isdigit(p[1])) ? ((signed char)p[1] - '0') : 2;
        can_advise = (level == 3 || topic == -1) ? (signed char)0 : (signed char)1;
        speaker_id = ((int)actor->id < 15) ? actor->id : (undefined *)15;
        mono_print("Fire Advice %d, Level %d by %05x\n", topic, level, speaker_id);
        advice = (char *)0;
        if (can_advise != 0) {
          advice = awaycurs_find_hint(speaker_id, level, &advice_len, advice_flag);
        }
        if (advice != (char *)0) {
          memcpy(advice_buf, advice, advice_len);
          advice_buf[advice_len] = '\0';
          if (advice_buf[0] != '@') {
            talk_show_line(actor, (int)advice_buf, talk_format_voice_name('h', (uint)speaker_id, g_vmstate->world, level, topic));
            return;
          }
          p = advice_buf;
        }
        else {
          if (lists_find_node(g_vmstate->awayTeam, actor)) {
            p = "@95,34,42";
          }
          else {
            return;
          }
        }
        world = g_vmstate->world;
      }
      else {
        return;
      }
    }
    /* fall through */
  case '@':
    {
      char buf1[16];
      char buf2[16];
      char buf3[16];
      int conv_world;
      int conv_id;
      int resp_id;
      undefined4 saved_speaker;

      idx = 0;
      while (*(++p) != ',') {
        buf1[idx++] = *p;
      }
      buf1[idx] = '\0';
      p++;
      idx = 0;
      while (*p != ',' && *p != ' ' && *p != '\0') {
        buf2[idx++] = *p++;
      }
      buf2[idx] = '\0';
      if (*p == ',') {
        p++;
        idx = 0;
        while (*p != ' ' && *p != '\0') {
          buf3[idx++] = *p++;
        }
        buf3[idx] = '\0';
        conv_world = atoi(buf1);
        conv_id = atoi(buf2);
        if (buf3[0] != '?') {
          resp_id = atoi(buf3);
        }
        else {
          resp_id = (rand() >> 2) % (atoi(buf3 + 1) + 1);
        }
      }
      else {
        conv_world = world;
        conv_id = atoi(buf1);
        if (buf2[0] != '?') {
          resp_id = atoi(buf2);
        }
        else {
          resp_id = (rand() >> 2) % (atoi(buf2 + 1) + 1);
        }
      }
      saved_speaker = g_action_object;
      if (g_action_object == 0) {
        g_action_object = (undefined4)speaker_obj;
      }
      converse_run(conv_world, conv_id, resp_id, (undefined4)speaker_id, 1, (undefined1 *)&talked);
      if (token == '!' && !talked) {
        if (lists_find_node(g_vmstate->awayTeam, actor)) {
          if (next_ch != '0') {
            talk_dispatch_line(world, actor, actor->id, "@95,34,42", -1, -1, -1);
          }
        }
        else {
          g_replay_recording = 0;
          char *fail_line = (char *)lib3d_stock_fail_line(5, (int)speaker_obj->id, 0x4000);
          if (fail_line != (char *)0) {
            talk_dispatch_line(world, (Object *)0, speaker_obj->id, fail_line, -1, -1, -1);
          }
          g_replay_recording = 1;
        }
      }
      g_action_object = saved_speaker;
    }
    break;
  case '^':
    talk_show_text_overlay(g_vmstate->world, g_vmstate->screen, atoi((char *)(p + 1)));
    g_vmstate->textLog = lists_append(g_vmstate->textLog, util_strdup((char *)p));
    break;
  case '~':
    tricord_run(g_vmstate->world, atoi(str + 1));
    break;
  case '|':
    sound_set_pan(0, (speaker_obj->x - 0x140) * 0x4c + 0x8000);
    {
      SpeechWindow *bubble = new (TALK_FILE, 0xf6) SpeechWindow(
        g_screen_width >> 1, g_screen_height >> 1, str + 1, (int)speaker_id,
        talk_format_voice_name('l', (uint)speaker_id, voice_group, voice_subgroup, voice_id), 0x1e, 0x20);
      newwins_run_window_events(bubble, 1);
      converse_replay_add_line((int *)speaker_obj, str + 1);
      delete bubble;
    }
    break;
  default:
    sound_set_pan(0, (speaker_obj->x - 0x140) * 0x4c + 0x8000);
    {
      SpeechWindow *bubble = new (TALK_FILE, 0x101) SpeechWindow(
        g_screen_width >> 1, g_screen_height >> 1, str, (int)speaker_id,
        talk_format_voice_name('t', (uint)speaker_id, voice_group, voice_subgroup, voice_id), -1, -1);
      newwins_run_window_events(bubble, 1);
      converse_replay_add_line((int *)speaker_obj, str);
      delete bubble;
    }
    break;
  }
}

/**
 * @brief Format a voice (.vac) filename into the static buffer and rotate the 3-slot history ring.
 * @note [asm] DOS VA 0xb04fb
 */
undefined * talk_format_voice_name(int prefix_char, uint speaker_id, int group, int subgroup, int line_id)
{
  if (line_id == -1 || subgroup == -1 || line_id == -1) {
    return (undefined *)0;
  }
  {
    char *dst;
    if (group == 0xfe) {
      sprintf(g_vac_filename, "%02x%02x%02x%02x.vac", group, (speaker_id <= 9) ? speaker_id : 0xff, subgroup, line_id);
    }
    else if (prefix_char != 0) {
      sprintf(g_vac_filename, "%02x%c%1x%02x%02x.vac", group, prefix_char, subgroup, (speaker_id <= 9) ? speaker_id : 0xff, line_id);
    }
    else {
      sprintf(g_vac_filename, "%02x%02x%02x%02x.vac", group, subgroup, (speaker_id <= 9) ? speaker_id : 0xff, line_id);
    }
    dst = (char *)g_recent_voice_file_c;
    g_recent_voice_file_c = g_recent_voice_file_b;
    g_recent_voice_file_b = g_recent_voice_file_a;
    g_recent_voice_file_a = (undefined *)dst;
    strcpy(dst, g_vac_filename);
    return (undefined *)g_vac_filename;
  }
}

/**
 * @brief Load and render an away-team text overlay (t_XXYY00.bst) matching the requested entry ID.
 * @note [asm] DOS VA 0xb0644
 */
void talk_show_text_overlay(undefined4 world, undefined4 screen, int text_id)
{
  char filename[80];
  int id;
  int x;
  int y;
  int w;
  int h;
  int font;
  char *buf;
  char *p;
  int size;

  sprintf(filename, "t_%02x%02x00.bst", world, screen);
  buf = (char *)resmgr_load(filename, (SCRIPT *)&size);
  if (buf == (char *)0) {
    mono_print("Cannot find attext file");
  }
  else {
    p = buf;
    while (p < buf + size) {
      while (*p == '\r' || *p == '\n') {
        p++;
      }
      if (*(signed char *)p == 0x1a) {
        break;
      }
      if (*p == '#') {
        p = strchr(p, '\n');
        if (p == (char *)0) {
          break;
        }
        p++;
      }
      else {
        sscanf(p, "%d %d %d %d %d %d", &id, &x, &y, &w, &h, &font);
        p = strchr(p, '@');
        if (p == (char *)0) {
          break;
        }
        p++;
        if (text_id != id) {
          p = strchr(p, '@');
          if (p == (char *)0) {
            break;
          }
          p++;
        }
        else {
          screen_select_font(font);
          cpputils_fill_rect(x, y, x + w, y + h, 0x80);
          screen_mark_dirty(x, y, x + w, y + h);
          while (*p != '@') {
            char line[132];
            char *dst;
            dst = line;
            while (*p != '\r' && *p != '@') {
              *dst++ = *p++;
            }
            *dst = '\0';
            screen_draw_text(x, y, (Menu *)line);
            y += 16;
            if (*p == '\r') {
              p++;
              if (*p == '\n') {
                p++;
              }
            }
          }
          p++;
        }
        while (*p == '\r' || *p == '\n') {
          p++;
        }
      }
    }
    resmgr_free(buf);
  }
}

extern undefined1 g_stock_fail_table;

/**
 * @brief Look up the best-matching stock failure dialogue line for an action, object ID, and flags.
 * @note [asm] DOS VA 0xb0874
 */
undefined * lib3d_stock_fail_line(int action, int obj_id, uint flags)
{
  int idx;
  int found_exact;
  int best_score;
  int score;

  idx = 0;
  found_exact = 0;
  if (flags & 0x8000) {
    return (undefined *)0;
  }
  if (flags & 0x80000) {
    flags = 0x80000;
  }
  {
    StockFailEntry best;
    StockFailEntry *table;
    table = (StockFailEntry *)&g_stock_fail_table;
    best.action = -1;
    best.obj_id = -1;
    best.flags = (uint)-1;
    best.text = (char *)0;
    best_score = 0;
    do {
      score = 0;
      if (table[idx].action == action) {
        score += 0x200;
      }
      if (table[idx].flags == flags) {
        score += 0x20;
      }
      if (table[idx].flags == (uint)-1) {
        score += 0x10;
      }
      if (table[idx].obj_id == obj_id) {
        score += 2;
      }
      if (table[idx].obj_id == -1) {
        ++score;
      }
      if (best_score < score && score >= 0x200) {
        best.action = table[idx].action;
        best.flags = table[idx].flags;
        best.obj_id = table[idx].obj_id;
        best.text = table[idx].text;
        best_score = score;
        if (score == 0x222) {
          found_exact = 1;
        }
      }
      idx++;
    } while (table[idx].action != -1 && !found_exact);
    return (undefined *)best.text;
  }
}

/**
 * @brief Parse an "@conv,resp" dialogue reference string into two integer IDs.
 * @note [asm] DOS VA 0xb09df
 */
void talk_parse_reference(char *str, int *out_conv, int *out_resp)
{
  char buf2[16];
  char buf1[16];
  int idx;
  char *p;

  p = str;
  if (*p == '1') {
    mono_print("Wasn\'t expecting an immediate token (1)\n");
    p++;
  }
  switch (*p) {
  case '@':
    idx = 0;
    while (*(++p) != ',') {
      buf1[idx++] = *p;
    }
    buf1[idx] = '\0';
    idx = 0;
    p++;
    while (*p != ' ' && *p != '\0') {
      buf2[idx++] = *p;
      p++;
    }
    buf2[idx] = '\0';
  }
  *out_conv = atoi(buf1);
  *out_resp = atoi(buf2);
}
