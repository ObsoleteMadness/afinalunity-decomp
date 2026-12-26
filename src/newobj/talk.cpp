/** @file talk.cpp
 *  @brief Speech bubbles, dialogue/advice string dispatch, voice filenames, attext rendering, and stock fail lines.
 */

#include "colors.h"
#include "result_status.h"
#include "platform.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "classes.h"
#include "globals.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "awaycurs.h"
#include "converse.h"
#include "cpputils.h"
#include "diff.h"
#include "lowlevel.h"
#include "object.h"
#include "resmgr.h"
#include "sounds.h"
#include "talk.h"
#include "trace.h"
#include "tricord.h"
#include "util.h"
#include "string_casts.h"
#include "newwins.h"
#include "codes.h"
#include "object_codes.h"
#include "screen_size.h"
#define LAST_CREW_VOICE 9                /**< the crew have voice files of their own, */
#define VOICE_OTHERS 0xff                /**< everyone else shares one number */
#define ADVICE_LEVEL_NONE 3             /**< the text after it is no advice */
#define OTHER_SPEAKER 15                /**< anybody who is not of the crew */
/* How well a remark of the failure table fits what was tried: the highest sum is spoken. */
#define SAME_ACTION 0x200
#define SAME_TOOL 0x20
#define ANY_TOOL 0x10
#define SAME_OBJECT 2
extern char *g_last_voices[3];  /**< DOS 0x1683b4: the last three voice files, replayed by Backspace */

/** Object currently speaking in talk_dispatch_line (saved and restored around a line). [dec] (DOS 0x2115c0) */
extern Object *g_action_object;  /**< DOS 0x2115c0 */

/** Set to 1 while a talk line is being shown, cleared afterwards. [inf] (DOS 0x1683c0) */
extern int g_replay_recording;  /**< DOS 0x1683c0 */

#define TALK_FILE "..\\newobj\\talk.cpp"

/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern "C" int g_screen_width;  /**< DOS 0x105340 */
/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern "C" int g_screen_height;  /**< DOS 0x105344 */
/** Buffer for the voice (.vac) file name of the current talk line. [inf] (DOS 0x2115e0) */
extern char g_vac_filename[];  /**< DOS 0x2115e0 */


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
 *  @note Looks out of place in this file, but its address is among this module's functions, so the original compiled it here. [asm] */
void Object::show_line(char *text, char *voice)
{
  if (IS_CLEAR(this->flags.packed, OBJ_ACTIVE)) {
    return;
  }
  if (text != 0) {
    sound_set_pan(0, PAN_AT(this->x));
    TalkWindow *bubble = new (TALK_FILE, 0x4b) TalkWindow(
      g_screen_width >> 1, g_screen_height >> 1, text, this->id, voice, -1, -1);
    newwins_run_window_events(bubble, RUN_LOOP_RESTING);
    delete bubble;
  }
}

/**
 * @brief Dispatch a tagged dialogue/action string ('!', '@', '^', '~', '|', or plain speech).
 * @note [asm] DOS VA 0xafd5f
 */
void talk_dispatch_line(int world, Object *actor, int speaker_id, char *str,
                 int voice_group, int voice_subgroup, int voice_id)
{
  Object *speaker_obj;
  int idx;
  int next_ch;
  int token;
  char *p;
  char talked;
#if defined(FIX_1995_BUGS)
  char advice_buf[512];     /* the text is read after the block that fills it; the original has it in that block */
#endif

  if (str == 0) {
    return;
  }
  if (g_vmstate->leaving_screen) {
    return;
  }
  speaker_obj = object_find(speaker_id);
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
#if !defined(FIX_1995_BUGS)
      char advice_buf[512];
#endif
      if (actor != 0) {
        topic = awaycurs_get_hint_section();
        level = ((bool)isdigit(p[1])) ? ((signed char)p[1] - '0') : 2;
        can_advise = (level == ADVICE_LEVEL_NONE || topic == -1) ? (signed char)0 : (signed char)1;
        speaker_id = (actor->id < OTHER_SPEAKER) ? actor->id : OTHER_SPEAKER;
        mono_print("Fire Advice %d, Level %d by %05x\n", topic, level, speaker_id);
        advice = 0;
        if (can_advise != 0) {
          advice = awaycurs_find_hint(speaker_id, level, &advice_len, (int *)advice_flag);
        }
        if (advice != 0) {
          memcpy(advice_buf, advice, advice_len);
          advice_buf[advice_len] = '\0';
          if (advice_buf[0] != '@') {
            actor->show_line(advice_buf, talk_format_voice_name('h', speaker_id, g_vmstate->world, level, topic));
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
      Object *saved_speaker;

      idx = 0;
#if !defined(FIX_1995_BUGS)
      while (*(++p) != ',') {
#else                       /* Butler's advice in the first room of the Unity Device (w006a000.dat) is "@0.0": the original reads and writes on until it meets a comma */
      while (*(++p) != ',' && *p != '.' && *p != '\0' && idx < (int)sizeof(buf1) - 1) {
#endif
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
        g_action_object = speaker_obj;
      }
      converse_run(conv_world, conv_id, resp_id, speaker_id, 1, (char *)&talked);
      if (token == '!' && !talked) {
        if (lists_find_node(g_vmstate->awayTeam, actor)) {
          if (next_ch != '0') {
            talk_dispatch_line(world, actor, actor->id, "@95,34,42", -1, -1, -1);
          }
        }
        else {
          g_replay_recording = 0;
          char *fail_line = talk_stock_fail_line(ACTION_TALK, speaker_obj->id, FAIL_NOTHING_TO_SAY);
          if (fail_line != 0) {
            talk_dispatch_line(world, 0, speaker_obj->id, fail_line, -1, -1, -1);
          }
          g_replay_recording = 1;
        }
      }
      g_action_object = saved_speaker;
    }
    break;
  case '^':
    talk_show_text_overlay(g_vmstate->world, g_vmstate->screen, atoi(p + 1));
    g_vmstate->textLog = lists_append(g_vmstate->textLog, util_strdup(p));
    break;
  case '~':
    tricord_run(g_vmstate->world, atoi(str + 1));
    break;
  case '|':
    sound_set_pan(0, PAN_AT(speaker_obj->x));
    {
      TalkWindow *bubble = new (TALK_FILE, 0xf6) TalkWindow(
        g_screen_width >> 1, g_screen_height >> 1, str + 1, speaker_id,
        talk_format_voice_name('l', speaker_id, voice_group, voice_subgroup, voice_id), ANIM_TALK, ANIM_TALK_IDLE);
      newwins_run_window_events(bubble, RUN_LOOP_RESTING);
      converse_replay_add_line(speaker_obj, str + 1);
      delete bubble;
    }
    break;
  default:
    sound_set_pan(0, PAN_AT(speaker_obj->x));
    {
      TalkWindow *bubble = new (TALK_FILE, 0x101) TalkWindow(
        g_screen_width >> 1, g_screen_height >> 1, str, speaker_id,
        talk_format_voice_name('t', speaker_id, voice_group, voice_subgroup, voice_id), -1, -1);
      newwins_run_window_events(bubble, RUN_LOOP_RESTING);
      converse_replay_add_line(speaker_obj, str);
      delete bubble;
    }
    break;
  }
}

/**
 * @brief Format a voice (.vac) filename into the static buffer and rotate the 3-slot history ring.
 * @note [asm] DOS VA 0xb04fb
 */
char *talk_format_voice_name(int prefix_char, uint speaker_id, int group, int subgroup, int line_id)
{
  if (line_id == -1 || subgroup == -1 || line_id == -1) {
    return 0;
  }
  {
    char *dst;
    if (group == VOICE_CONVERSATION) {
      sprintf(g_vac_filename, "%02x%02x%02x%02x.vac", group, (speaker_id <= LAST_CREW_VOICE) ? speaker_id : VOICE_OTHERS, subgroup, line_id);
    }
    else if (prefix_char != 0) {
      sprintf(g_vac_filename, "%02x%c%1x%02x%02x.vac", group, prefix_char, subgroup, (speaker_id <= LAST_CREW_VOICE) ? speaker_id : VOICE_OTHERS, line_id);
    }
    else {
      sprintf(g_vac_filename, "%02x%02x%02x%02x.vac", group, subgroup, (speaker_id <= LAST_CREW_VOICE) ? speaker_id : VOICE_OTHERS, line_id);
    }
    dst = g_last_voices[2];
    g_last_voices[2] = g_last_voices[1];
    g_last_voices[1] = g_last_voices[0];
    g_last_voices[0] = dst;
    strcpy(dst, g_vac_filename);
    return g_vac_filename;
  }
}

/**
 * @brief Load and render an away-team text overlay (t_XXYY00.bst) matching the requested entry ID.
 * @note [asm] DOS VA 0xb0644
 */
void talk_show_text_overlay(int world, int screen, int text_id)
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
  buf = (char *)resmgr_load(filename, &size);
  if (buf == 0) {
    mono_print("Cannot find attext file");
  }
  else {
    p = buf;
    while (p < buf + size) {
      while (*p == '\r' || *p == '\n') {
        p++;
      }
      if (*(signed char *)p == END_OF_TEXT_FILE) {
        break;
      }
      if (*p == '#') {
        p = (char *)strchr(p, '\n');
        if (p == 0) {
          break;
        }
        p++;
      }
      else {
        sscanf(p, "%d %d %d %d %d %d", &id, &x, &y, &w, &h, &font);
        p = (char *)strchr(p, '@');
        if (p == 0) {
          break;
        }
        p++;
        if (text_id != id) {
          p = (char *)strchr(p, '@');
          if (p == 0) {
            break;
          }
          p++;
        }
        else {
          screen_select_font(font);
          cpputils_fill_rect(x, y, x + w, y + h, COLOR_BLACK);
          screen_mark_dirty(x, y, x + w, y + h);
          while (*p != '@') {
            char line[132];
            char *dst;
            dst = line;
            while (*p != '\r' && *p != '@') {
              *dst++ = *p++;
            }
            *dst = '\0';
            screen_draw_text(x, y, line);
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

extern StockFailEntry g_stock_fail_table[];

/**
 * @brief Look up the best-matching stock failure dialogue line for an action, object ID, and flags.
 * @note [asm] DOS VA 0xb0874
 */
char *talk_stock_fail_line(int action, int obj_id, uint flags)
{
  int idx;
  int found_exact;
  int best_score;
  int score;

  idx = 0;
  found_exact = 0;
  if (flags & RESULT_RAN) {
    return 0;
  }
  if (flags & FAIL_PHASER) {
    flags = FAIL_PHASER;
  }
  {
    StockFailEntry best;
    StockFailEntry *table;
    table = g_stock_fail_table;
    best.action = -1;
    best.obj_id = -1;
    best.flags = -1;
    best.text = 0;
    best_score = 0;
    do {
      score = 0;
      if (table[idx].action == action) {
        score += SAME_ACTION;
      }
      if (table[idx].flags == flags) {
        score += SAME_TOOL;
      }
      if (table[idx].flags == -1) {
        score += ANY_TOOL;
      }
      if (table[idx].obj_id == obj_id) {
        score += SAME_OBJECT;
      }
      if (table[idx].obj_id == -1) {
        ++score;
      }
      if (best_score < score && score >= SAME_ACTION) {
        best.action = table[idx].action;
        best.flags = table[idx].flags;
        best.obj_id = table[idx].obj_id;
        best.text = table[idx].text;
        best_score = score;
        if (score == SAME_ACTION + SAME_TOOL + SAME_OBJECT) {
          found_exact = 1;
        }
      }
      idx++;
    } while (table[idx].action != -1 && !found_exact);
    return best.text;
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

/* ---- the globals that this module owns ---- */
#define ANY_FAILURE 0xffffffff
/** What is said when an action fails: "@world,conversation,reply".  All nine of the crew have the same six rows. (DOS 0x168484) */
StockFailEntry g_stock_fail_table[55] = {
    /* action, who tries it, why it failed, what they say */
    {ENT_LOOK,    CREW_PICARD,    ANY_FAILURE,       "@95,34,1"},
    {ACTION_TALK, CREW_PICARD,    ANY_FAILURE,       "@95,34,2"},
    {ENT_USE,     CREW_PICARD,    ANY_FAILURE,       "@95,34,3"},
    {ENT_USE,     CREW_PICARD,    FAIL_OTHER_OBJECT, "@95,34,4"},
    {ENT_USE,     CREW_PICARD,    FAIL_PHASER,       "@95,34,5"},
    {ENT_USE,     CREW_PICARD,    FAIL_TRICORDER,    "@5,15,23"},
    {ENT_LOOK,    CREW_RIKER,     ANY_FAILURE,       "@95,34,1"},
    {ACTION_TALK, CREW_RIKER,     ANY_FAILURE,       "@95,34,2"},
    {ENT_USE,     CREW_RIKER,     ANY_FAILURE,       "@95,34,3"},
    {ENT_USE,     CREW_RIKER,     FAIL_OTHER_OBJECT, "@95,34,4"},
    {ENT_USE,     CREW_RIKER,     FAIL_PHASER,       "@95,34,5"},
    {ENT_USE,     CREW_RIKER,     FAIL_TRICORDER,    "@5,15,23"},
    {ENT_LOOK,    CREW_DATA,      ANY_FAILURE,       "@95,34,1"},
    {ACTION_TALK, CREW_DATA,      ANY_FAILURE,       "@95,34,2"},
    {ENT_USE,     CREW_DATA,      ANY_FAILURE,       "@95,34,3"},
    {ENT_USE,     CREW_DATA,      FAIL_OTHER_OBJECT, "@95,34,4"},
    {ENT_USE,     CREW_DATA,      FAIL_PHASER,       "@95,34,5"},
    {ENT_USE,     CREW_DATA,      FAIL_TRICORDER,    "@5,15,23"},
    {ENT_LOOK,    CREW_TROI,      ANY_FAILURE,       "@95,34,1"},
    {ACTION_TALK, CREW_TROI,      ANY_FAILURE,       "@95,34,2"},
    {ENT_USE,     CREW_TROI,      ANY_FAILURE,       "@95,34,3"},
    {ENT_USE,     CREW_TROI,      FAIL_OTHER_OBJECT, "@95,34,4"},
    {ENT_USE,     CREW_TROI,      FAIL_PHASER,       "@95,34,5"},
    {ENT_USE,     CREW_TROI,      FAIL_TRICORDER,    "@5,15,23"},
    {ENT_LOOK,    CREW_WORF,      ANY_FAILURE,       "@95,34,1"},
    {ACTION_TALK, CREW_WORF,      ANY_FAILURE,       "@95,34,2"},
    {ENT_USE,     CREW_WORF,      ANY_FAILURE,       "@95,34,3"},
    {ENT_USE,     CREW_WORF,      FAIL_OTHER_OBJECT, "@95,34,4"},
    {ENT_USE,     CREW_WORF,      FAIL_PHASER,       "@95,34,5"},
    {ENT_USE,     CREW_WORF,      FAIL_TRICORDER,    "@5,15,23"},
    {ENT_LOOK,    CREW_CRUSHER,   ANY_FAILURE,       "@95,34,1"},
    {ACTION_TALK, CREW_CRUSHER,   ANY_FAILURE,       "@95,34,2"},
    {ENT_USE,     CREW_CRUSHER,   ANY_FAILURE,       "@95,34,3"},
    {ENT_USE,     CREW_CRUSHER,   FAIL_OTHER_OBJECT, "@95,34,4"},
    {ENT_USE,     CREW_CRUSHER,   FAIL_PHASER,       "@95,34,5"},
    {ENT_USE,     CREW_CRUSHER,   FAIL_TRICORDER,    "@5,15,23"},
    {ENT_LOOK,    CREW_LA_FORGE,  ANY_FAILURE,       "@95,34,1"},
    {ACTION_TALK, CREW_LA_FORGE,  ANY_FAILURE,       "@95,34,2"},
    {ENT_USE,     CREW_LA_FORGE,  ANY_FAILURE,       "@95,34,3"},
    {ENT_USE,     CREW_LA_FORGE,  FAIL_OTHER_OBJECT, "@95,34,4"},
    {ENT_USE,     CREW_LA_FORGE,  FAIL_PHASER,       "@95,34,5"},
    {ENT_USE,     CREW_LA_FORGE,  FAIL_TRICORDER,    "@5,15,23"},
    {ENT_LOOK,    CREW_CARLSTROM, ANY_FAILURE,       "@95,34,1"},
    {ACTION_TALK, CREW_CARLSTROM, ANY_FAILURE,       "@95,34,2"},
    {ENT_USE,     CREW_CARLSTROM, ANY_FAILURE,       "@95,34,3"},
    {ENT_USE,     CREW_CARLSTROM, FAIL_OTHER_OBJECT, "@95,34,4"},
    {ENT_USE,     CREW_CARLSTROM, FAIL_PHASER,       "@95,34,5"},
    {ENT_USE,     CREW_CARLSTROM, FAIL_TRICORDER,    "@5,15,23"},
    {ENT_LOOK,    CREW_BUTLER,    ANY_FAILURE,       "@95,34,1"},
    {ACTION_TALK, CREW_BUTLER,    ANY_FAILURE,       "@95,34,2"},
    {ENT_USE,     CREW_BUTLER,    ANY_FAILURE,       "@95,34,3"},
    {ENT_USE,     CREW_BUTLER,    FAIL_OTHER_OBJECT, "@95,34,4"},
    {ENT_USE,     CREW_BUTLER,    FAIL_PHASER,       "@95,34,5"},
    {ENT_USE,     CREW_BUTLER,    FAIL_TRICORDER,    "@5,15,23"},
    {-1,          -1,             ANY_FAILURE,       ""}          /* the end */
};
char g_vac_filename[596];
