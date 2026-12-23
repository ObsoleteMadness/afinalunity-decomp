/** @file speeches.cpp
 *  @brief Bridge hailing prompts, confirmation dialogs, and transporter room UI helpers.
 */

#include "codes.h"
#include "platform.h"
#include "choice_window.h"
#include "types.h"
#include <ctype.h>
#include <math.h>
#include <string.h>
#include "classes.h"
#include "globals.h"
#define NOPROTO_awayteam_sprite_has_path
#define NOPROTO_sensor_add_entry
#define NOPROTO_speeches_announce_hail
#define NOPROTO_speeches_say_line
#define NOPROTO_speeches_confirm_dialog
#define NOPROTO_speeches_toggle_team_cursor
#define NOPROTO_speeches_transporter_mode
#define NOPROTO_speeches_transporter_open
#define NOPROTO_speeches_transporter_close
#define NOPROTO_speeches_item_take
#define NOPROTO_speeches_item_take_by_id
#define NOPROTO_speeches_item_return
#define NOPROTO_speeches_item_return_by_id
#include "protos_loose.h"
#include "draft_compat.h"

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern byte g_main_window;  /**< DOS 0x18aa44 */

int awayteam_sprite_has_path(void *obj);
int sensor_add_entry(char *title, char *body, int a, int b, int c, short d);

struct HailInfo {
  short conv_id;
  short conv_arg;
  unsigned char hail_type;
};

struct AwayTeamSlot {
  int state;
  int reserved_04;
  void *obj;
  int reserved_0c;
  int reserved_10;
  int reserved_14;
  int reserved_18;
  int reserved_1c;
};

struct TransporterItem {
  int id;
};

struct TransporterListNode {
  TransporterItem *data;
  void *sprite;
  TransporterListNode *next;
};

/** Current hail request record (who is being hailed and the response state) used by the bridge speech code. [inf] (DOS 0x211580) */
extern HailInfo g_hail_conversation;  /**< DOS 0x211580 */
/** Array of away-team member slots shown by the transporter screen. [inf] (DOS 0x160f80) */
extern AwayTeamSlot g_transp_pads[];  /**< DOS 0x160f80 */
/** Sound volume setting (read by sound_get_volume / shiploop_get_sound_volume). Lives in the INI/options data area. [asm] (DOS 0x102ac4) */
extern int g_sound_volume;  /**< DOS 0x102ac4 */

/** Frame/state counter of the transporter room animation. [inf] (DOS 0x161314) */
extern int g_transporter_anim_state;  /**< DOS 0x161314 */
/** Sound played when the transporter panel opens. [inf] (DOS 0x1612f8) */
extern int g_transporter_open_sfx;  /**< DOS 0x1612f8 */
/** Sound played when the transporter panel closes. [inf] (DOS 0x161304) */
extern int g_transporter_close_sfx;  /**< DOS 0x161304 */
/** Sprite of the transporter room backdrop. [inf] (DOS 0x210a30) */
extern int g_transporter_sprite;  /**< DOS 0x210a30 */
/** Window/panel record of the transporter control screen. [inf] (DOS 0x210a4c) */
extern int g_transporter_panel;  /**< DOS 0x210a4c */
/** Destination-list button of the transporter screen. [inf] (DOS 0x210a84) */
extern int g_transporter_crew_scroll;  /**< DOS 0x210a84 */
/** Which of the source/destination lists is currently active. [inf] (DOS 0x16131c) */
extern int g_transporter_picked_row;  /**< DOS 0x16131c */

/** Head of the 'beam from' name list (TransporterListNode chain). [inf] (DOS 0x210a90) */
extern TransporterListNode *g_transporter_src_list;  /**< DOS 0x210a90 */
/** Number of entries in the source list. [inf] (DOS 0x210a94) */
extern int g_transporter_src_count;  /**< DOS 0x210a94 */
/** Scroll offset of the source list. [inf] (DOS 0x210a98) */
extern int g_transporter_src_scroll;  /**< DOS 0x210a98 */
/** Selected row of the source list. [inf] (DOS 0x210a9c) */
extern int g_transporter_src_sel;  /**< DOS 0x210a9c */
extern int g_transporter_dst_scroll;
extern int g_transporter_dst_count;
/** Head of the 'beam to' name list. [inf] (DOS 0x210aa8) */
extern TransporterListNode *g_transporter_dst_list;  /**< DOS 0x210aa8 */
/** Transporter flag set by the trigger 0x7004. [inf] (DOS 0x210ab8) */
extern int g_transporter_medkit_taken;  /**< DOS 0x210ab8 */
/** Transporter flag set by the trigger 0x7000. [inf] (DOS 0x210abc) */
extern int g_transporter_medtricorder_taken;  /**< DOS 0x210abc */

int speeches_announce_hail(void);
void speeches_say_line(int speaker, char unused1, short unused2, int text);
short speeches_confirm_dialog(char *prompt, char *btn1, char *btn2, int x, int y, int flags);
int speeches_toggle_team_cursor(void *widget, int *event);
int speeches_transporter_mode(void);
void speeches_transporter_open(void);
void speeches_transporter_close(void);
void speeches_item_take(int index, int silent);
void speeches_item_take_by_id(int item_id);
void speeches_item_return(int index, int silent);
void speeches_item_return_by_id(int item_id);

/** @brief Prompt the captain on an incoming hail/subspace transmission and log it to sensors.
 *  @note [asm] DOS VA 0x659b0, 957 bytes. */
int speeches_announce_hail(void)
{
  char log_msg[256];
  char prompt[256];
  char accept_btn[256];
  char ignore_btn[256];
  int conv_id;
  int choice;
  unsigned char conv_out[4];

  switch (g_hail_conversation.hail_type) {
  case HAIL_FROM_SHIP:
    strcpy(prompt, "Captain, we are being hailed.");
    strcpy(accept_btn, "On Screen");
    strcpy(log_msg, "The Enterprise received a hail on stardate ");
    break;
  case HAIL_SUBSPACE:
    strcpy(prompt, "Captain, we are picking up something on a subspace frequency.");
    strcpy(accept_btn, "Open Channels");
    strcpy(log_msg, "The Enterprise picked up something on a subspace frequency on stardate ");
    break;
  case HAIL_FROM_PLANET:
    strcpy(prompt, "Captain, we are being hailed by the planet.");
    strcpy(accept_btn, "On Screen");
    strcpy(log_msg, "The Enterprise was hailed by a planet on stardate ");
    break;
  case HAIL_FROM_BEACON:
    strcpy(prompt, "Captain, we are picking up something from a beacon.");
    strcpy(accept_btn, "Open Channels");
    strcpy(log_msg, "The Enterprise detected a hail from a beacon on stardate ");
    break;
  case HAIL_NO_CONVERSATION:
    conv_id = g_hail_conversation.conv_id;
    g_hail_conversation.conv_id = -1;
    converse_run(0x5f, conv_id, g_hail_conversation.conv_arg, 0, 1, conv_out);
    return 0;
  case HAIL_SKIP:
    return 1;
  case HAIL_BRIDGE_SCREEN_OFF:
  case HAIL_BRIDGE_SCREEN_ON:
  case HAIL_ON_VIEWSCREEN:
  case HAIL_BRIDGE_LINE:
  case HAIL_TO_TACTICAL:
  case HAIL_NEXT_BATTLE:
  case HAIL_AI_OFF:
  case HAIL_END_COMBAT:
  case HAIL_NOTHING:
  case HAIL_AI_ON:
  case HAIL_SHIPS_WARP_OUT:
    return 1;
  default:
    mono_print("%s\n", "Unknown hail type");
    mono_print("*FATAL ERROR IN FILE: %s  LINE: %d\n", "..\\bridge\\speeches.cpp", 0x77);
    sttng_fatal_error(0, "Unknown hail type", config_error_exit_code());
    break;
  }
  {
    char *buttons[3];
    QuestionWindow *dlg;

    strcpy(ignore_btn, "Ignore That");
    buttons[0] = accept_btn;
    buttons[1] = ignore_btn;
    buttons[2] = 0;
    dlg = new("..\\bridge\\speeches.cpp", 0x82) QuestionWindow(0x80, 0x80, prompt, buttons, 4, 0);
    choice = newwins_run_window_events((int)dlg, (int)1);
    delete dlg;
    sensor_add_entry("Received Hail", log_msg, 1, 0, 0, -1);
    return ((short)choice == 0) ? 1 : 0;
  }
}

/** @brief Display a bridge speech string using speaker ID 0x5f (bridge voice).
 *  @note Mac TrekGame.ppc: 0x17ccf4.
 *  @note [asm] DOS VA 0x65d6d, 43 bytes. */
void speeches_say_line(int speaker, char unused1, short unused2, int text)
{
  unused1;
  unused2;
  talk_dispatch_line(0x5f, 0, (byte *)text, (char *)speaker, -1, -1, -1);
}

/** @brief Show a modal two-button confirmation dialog and return non-zero if button 0 was chosen.
 *  @note [asm] DOS VA 0x65d98, 223 bytes. */
short speeches_confirm_dialog(char *prompt, char *btn1, char *btn2, int x, int y, int flags)
{
  char *buttons[3];
  QuestionWindow *dlg;
  short choice;

  buttons[0] = btn1;
  buttons[1] = btn2;
  buttons[2] = 0;
  dlg = new("..\\bridge\\speeches.cpp", 0xcb) QuestionWindow(x, y, prompt, buttons, flags, 0);
  choice = newwins_run_window_events((int)dlg, (int)1);
  delete dlg;
  return (choice == 0) ? (short)1 : (short)0;
}

/** @brief Widget event handler that toggles the away-team cursor mode based on event state.
 *  @note [asm] DOS VA 0x66058, 64 bytes. */
int speeches_toggle_team_cursor(void *widget, int *event)
{
  widget;
  if (event[3] != 0) {
    awaycurs_select_cursor(3, 1);
  } else {
    awaycurs_select_cursor(-1, 0);
  }
  return -2;
}

/** @brief Determine the transporter room animation mode based on away-team member positions.
 *  @note [asm] DOS VA 0x66098, 188 bytes. */
int speeches_transporter_mode(void)
{
  int slot;
  int mode;

  mode = 3;
  for (slot = 0; slot < 4; ++slot) {
    if (g_transp_pads[slot].state == -1) {
      if (g_transp_pads[slot].obj != 0) {
        if (awayteam_sprite_has_path(g_transp_pads[slot].obj) &&
            sprite_get_x((int)(g_transp_pads[slot].obj)) < 0xc6) {
          mode = 1;
        }
      }
    } else {
      if (sprite_get_x((int)(g_transp_pads[slot].obj)) < 0x94) {
        mode = 1;
      }
    }
  }
  return mode;
}

/** @brief Play the transporter open/activate animation and wait until completion.
 *  @note [asm] DOS VA 0x66154, 158 bytes. */
void speeches_transporter_open(void)
{
  if (g_transporter_anim_state != 1) {
    sprite_set_animation((Sprite *)g_transporter_sprite, 1);
    if (g_transporter_open_sfx != 0) {
      sound_play((DosSample *)g_transporter_open_sfx, g_sound_volume / 2);
    }
    while ((sprite_get_flags(g_transporter_sprite) & 4) == 0) {
      newwins_run_window_events((int)&g_main_window, (int)0);
      screen_update_frame();
      transprm_map_tick(0, 0, 0);
      sounds_service();
    }
    g_transporter_anim_state = 1;
  }
}

/** @brief Play the transporter close/deactivate animation and wait until animation and SFX finish.
 *  @note [asm] DOS VA 0x661f2, 176 bytes. */
void speeches_transporter_close(void)
{
  if (g_transporter_anim_state == 3) {
    return;
  }
  sprite_set_animation((Sprite *)g_transporter_sprite, 3);
  if (g_transporter_close_sfx != 0) {
    sound_play((DosSample *)g_transporter_close_sfx, g_sound_volume / 2);
  }
  while ((sprite_get_flags(g_transporter_sprite) & 4) == 0 || sound_is_playing((DosSample *)g_transporter_close_sfx)) {
    newwins_run_window_events((int)&g_main_window, (int)0);
    screen_update_frame();
    transprm_map_tick(0, 0, 0);
    sounds_service();
  }
  g_transporter_anim_state = 3;
}

/** @brief Move an item by index from the transporter source list to the destination list.
 *  @note [asm] DOS VA 0x662a2, 323 bytes. */
void speeches_item_take(int index, int silent)
{
  TransporterListNode *node;
  TransporterItem *item;
  TransporterListNode *moved_node;

  g_transporter_src_count--;
  g_transporter_dst_count++;
  g_transporter_dst_scroll = g_transporter_dst_count - 9;
  if (g_transporter_dst_scroll < 0) {
    g_transporter_dst_scroll = 0;
  }
  node = (TransporterListNode *)lists_nth(g_transporter_src_list, index);
  item = node->data;
  if (silent == 0) {
    if (item->id == OBJECT_MEDICAL_KIT) {
      g_transporter_medkit_taken = 1;
    } else if (item->id == OBJECT_MEDICAL_TRICORDER) {
      g_transporter_medtricorder_taken = 1;
    }
  }
  moved_node = (TransporterListNode *)lists_copy_node((const ListNode *)(lists_find_node(g_transporter_src_list, item)));
  g_transporter_dst_list = (TransporterListNode *)lists_concat(g_transporter_dst_list, moved_node);
  g_transporter_src_list = (TransporterListNode *)lists_remove(g_transporter_src_list, item);
  if (g_transporter_src_scroll + 4 >= g_transporter_src_count) {
    g_transporter_src_scroll = g_transporter_src_count - 5;
    if (g_transporter_src_scroll < 0) {
      g_transporter_src_scroll = 0;
    }
  }
  if (g_transporter_src_sel >= g_transporter_src_count) {
    g_transporter_src_sel = g_transporter_src_count - 1;
  }
  if (g_transporter_src_count == 0) {
    g_transporter_picked_row = g_transporter_crew_scroll;
  }
  *(unsigned char *)(g_transporter_panel + 0x14) |= 2;
  transprm_redraw_destination_slots();
}

/** @brief Find an item by object ID in the transporter source list and move it to destination.
 *  @note Mac TrekGame.ppc: 0x17d184.
 *  @note [asm] DOS VA 0x663e5, 93 bytes. */
void speeches_item_take_by_id(int item_id)
{
  TransporterListNode *node;
  TransporterItem *item;
  int index;

  index = 0;
  for (node = g_transporter_src_list; node != 0; node = node->next) {
    item = node->data;
    if (item->id == item_id) {
      speeches_item_take(index, 1);
      break;
    }
    index++;
  }
}

/** @brief Move an item by index from the transporter destination list back to the source list.
 *  @note [asm] DOS VA 0x66442, 255 bytes. */
void speeches_item_return(int index, int silent)
{
  TransporterListNode *node;
  TransporterItem *item;
  TransporterListNode *moved_node;

  g_transporter_src_count++;
  g_transporter_dst_count--;
  g_transporter_dst_scroll = g_transporter_dst_count - 9;
  if (g_transporter_dst_scroll < 0) {
    g_transporter_dst_scroll = 0;
  }
  node = (TransporterListNode *)lists_nth(g_transporter_dst_list, index);
  item = node->data;
  if (silent == 0) {
    if (item->id == OBJECT_MEDICAL_KIT) {
      g_transporter_medkit_taken = 1;
    } else if (item->id == OBJECT_MEDICAL_TRICORDER) {
      g_transporter_medtricorder_taken = 1;
    }
  }
  if (node->sprite != 0) {
    sprite_hide((Sprite *)node->sprite);
  }
  moved_node = (TransporterListNode *)lists_copy_node((const ListNode *)(lists_find_node(g_transporter_dst_list, item)));
  g_transporter_src_list = (TransporterListNode *)lists_concat(g_transporter_src_list, moved_node);
  g_transporter_dst_list = (TransporterListNode *)lists_remove(g_transporter_dst_list, item);
  *(unsigned char *)(g_transporter_panel + 0x14) |= 2;
  transprm_redraw_destination_slots();
}

/** @brief Find an item by object ID in the transporter destination list and move it back to source.
 *  @note [asm] DOS VA 0x66541, 93 bytes. */
void speeches_item_return_by_id(int item_id)
{
  int index;
  TransporterListNode *node;
  TransporterItem *item;

  index = 0;
  for (node = g_transporter_dst_list; node != 0; node = node->next) {
    item = node->data;
    if (item->id == item_id) {
      speeches_item_return(index, 1);
      break;
    }
    index++;
  }
}
