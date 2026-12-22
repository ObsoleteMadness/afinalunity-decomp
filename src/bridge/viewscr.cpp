/** @file viewscr.cpp
 *  @brief Bridge main viewscreen hailing, incoming communication, and default orbit range setup.
 *  @note [asm] DOS STTNG.OVL 0x63278..0x63929.
 */

#define NOPROTO_viewscr_reset_range
#define NOPROTO_viewscr_refresh
#define NOPROTO_viewscr_pick_sprite

#include "platform.h"
#include "types.h"
#include <string.h>
#include "classes.h"
#include "globals.h"
#include "sprite.h"
#include "protos_loose.h"

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] Was Ghidra DAT_0018aa44 (DOS 0x18aa44). */
#define g_main_window (DAT_0018aa44)

/** Sprite list/manager passed to sprite_update_all. [inf] Was Ghidra DAT_0020fa10 (DOS 0x20fa10). */
#define g_sprite_list (DAT_0020fa10)

/** Shadow VGA palette, 256 x 3 bytes (0x300). [asm] Was Ghidra DAT_0020f6e8 (DOS 0x20f6e8). */
#define g_palette (DAT_0020f6e8)

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] Was Ghidra DAT_00167f8c (DOS 0x167f8c). */
#define g_viewscr_trigger_arg (DAT_00167f8c)

/** Record passed to viewscr_range_init. [inf] Was Ghidra DAT_00210980 (DOS 0x210980). */
#define g_viewscr_record (DAT_00210980)

extern "C" int crt_sprintf(char *dst, const char *fmt, ...);

void viewscr_reset_range(void);
void viewscr_refresh(void);
char *viewscr_pick_sprite(undefined4 obj_id);

struct BubbleBounds {
  short x;
  short y;
};

struct ViewscreenTrigger {
  uint32_t object_id;
  short script_arg0;
  short script_arg1;
  uint8_t action;
};

#define g_speech_bubble_pos (*(BubbleBounds *)((char *)&DAT_00102f16 + 2))
#define g_viewscr_trigger   (*(ViewscreenTrigger *)&DAT_0021157c)
/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] Was Ghidra DAT_00105340 (DOS 0x105340). */
#define g_screen_w_int      (*(int *)&DAT_00105340)
/** Framebuffer height in pixels. [asm] Was Ghidra DAT_00105344 (DOS 0x105344). */
#define g_screen_h_int      (*(int *)&DAT_00105344)

/** @brief Run an interactive or scripted bridge viewscreen communication session.
 *  @note [asm] DOS VA 0x63278, 630 bytes. */
undefined4 bridge_viewscreen_session(int is_scripted, undefined4 target_id)
{
  int session_rc = 0;
  sounds_set_master_volume(0x7fff);
  while (key_read() != 0) {
  }
  uint8_t saved_palette[768];
  memcpy(saved_palette, &g_palette, 0x300);
  cpputils_show_picture("viewscr.rm", 0x23);
  screen_mark_dirty(0, 0, g_screen_w_int - 1, g_screen_h_int - 1);
  BubbleBounds saved_bubble;
  Sprite *scan_sprite = new("..\\bridge\\viewscr.cpp", 0x59) Sprite((void *)"viewscan.spr", 0);
  newwins_sprite_show(scan_sprite);
  newwins_talk_set_position(0x21, 0x1bc, 0);
  cpputils_fill_rect(9, 0x18a, 0x38, 0x1bc, 0x80);
  newwins_scroll_set_area(0x3f, 0x182, 0x209, 0x1d8, 0x23e, 0x1aa);
  saved_bubble = g_speech_bubble_pos;
  g_speech_bubble_pos.x = 0x140;
  g_speech_bubble_pos.y = 0x1b8;
  if (is_scripted != 0) {
    viewscr_run_transmission(target_id);
  } else {
    viewscr_hail(target_id);
  }
  g_speech_bubble_pos = saved_bubble;
  newwins_scroll_set_area(0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff);
  newwins_talk_set_position(0xffffffff, 0xffffffff, 0);
  newwins_talk_set_stand_in(0, 0xffffffff);
  sounds_fade(2, 3);
  memcpy(&g_palette, saved_palette, 0x300);
  delete scan_sprite;
  if (g_viewscr_trigger.script_arg0 != -1) {
    switch (g_viewscr_trigger.action) {
    case 9:
      return 1;
    case 10:
    case 16:
      g_viewscr_trigger_arg = g_viewscr_trigger.script_arg0;
      g_viewscr_trigger.script_arg0 = -1;
      return 7;
    }
  }
  return 0;
}

/** @brief Select the background/character sprite resource for a viewscreen contact.
 *  @note [asm] DOS VA 0x634ee, 269 bytes. */
char *viewscr_pick_sprite(undefined4 obj_id)
{
  int *obj = object_find(obj_id);
  if (obj != 0 && *(short *)((char *)obj + 0xe) != -1 && *(short *)((char *)obj + 0xe) != -2) {
    obj[4] = 0x140;
    obj[5] = 0xf0;
    return (char *)sprite_file_name(&g_sprite_list, *(short *)((char *)obj + 0xe), 0);
  }
  obj = object_find(0x5f0100);
  if (*(short *)((char *)obj + 0xc) != -1) {
    return (char *)sprite_file_name(&g_sprite_list, *(short *)((char *)obj + 0xc), 0);
  }
  if (*(signed char *)(g_ast_stat + 0xc)) {
    if ((*(int *)(g_ast_stat + 0x23b) >> 0x18) == 0) {
      return (char *)sprite_file_name(&g_sprite_list, 0x30b, 0);
    }
  }
  return (char *)sprite_file_name(&g_sprite_list, 0x30f, 0);
}

/** @brief Run a scripted incoming viewscreen transmission using the pending trigger parameters.
 *  @note [asm] DOS VA 0x635fb, 305 bytes. */
void viewscr_run_transmission(undefined4 unused_target)
{
  char cmd_buf[52];
  Sprite *contact_sprite;

  contact_sprite = new("..\\bridge\\viewscr.cpp", 0xb0) Sprite(viewscr_pick_sprite(g_viewscr_trigger.object_id), 0);
  sprite_set_animation(contact_sprite, 0);
  adminmnu_set_layer(contact_sprite, 1000);
  newwins_talk_set_stand_in(contact_sprite, g_viewscr_trigger.object_id);
  newwins_run_window_events(&g_main_window, 0);
  crt_sprintf(cmd_buf, "@%d,%d,%d", 0x5f, (int)g_viewscr_trigger.script_arg0, (int)g_viewscr_trigger.script_arg1);
  g_viewscr_trigger.script_arg0 = -1;
  g_viewscr_trigger.action = 0xff;
  talk_dispatch_line(0x5f, (Object *)object_find(g_viewscr_trigger.object_id), 0, cmd_buf, 0xffffffff, 0xffffffff, 0xffffffff);
  delete contact_sprite;
}

/** @brief Hail a target object on the bridge viewscreen or announce signal loss.
 *  @note [asm] DOS VA 0x6372c, 323 bytes. */
void viewscr_hail(undefined4 target_id)
{
  Object *contact = (Object *)object_find(target_id);

  if (contact == 0) {
    speeches_say_line((undefined4)"We've lost their signal, sir", 0x60, 0x189, 4);
  } else {
    Sprite *contact_sprite = new("..\\bridge\\viewscr.cpp", 0xc9) Sprite(viewscr_pick_sprite((undefined4)contact->id), 0);
    sprite_set_animation(contact_sprite, 0);
    adminmnu_set_layer(contact_sprite, 1000);
    newwins_talk_set_stand_in(contact_sprite, contact->id);
    newwins_run_window_events(&g_main_window, 0);
    g_vmstate->world = 0x5f;
    talk_dispatch_line(0x5f, contact, 0, contact->talk, contact->field22_0x38,
                *(short *)((char *)&contact->field22_0x38 + 4), contact->field21_0x34);
    delete contact_sprite;
  }
}

/** @brief Initialize the global viewscreen range state with default limits.
 *  @note [asm] DOS VA 0x638a8, 31 bytes. */
void viewscr_reset_range(void)
{
  viewscr_range_init(&g_viewscr_record);
}

/** @brief Refresh the astrogation viewscreen state.
 *  @note [asm] DOS VA 0x638c7, 22 bytes. */
void viewscr_refresh(void)
{
  astro_journey_tick();
}

/** @brief Populate a viewscreen range configuration block with default distances and active flag.
 *  @note [asm] DOS VA 0x638dd, 76 bytes. */
undefined4 *viewscr_range_init(undefined4 *range_cfg)
{
  range_cfg[0] = 200000000;
  range_cfg[1] = 2000000000;
  range_cfg[2] = 0x124f80;
  range_cfg[3] = 0x1e8480;
  *(uint16_t *)(range_cfg + 4) = 1;
  return range_cfg;
}
