/** @file viewscr.cpp
 *  @brief Bridge main viewscreen hailing, incoming communication, and default orbit range setup.
 *  @note [asm] DOS STTNG.OVL 0x63278..0x63929.
 */


#include "colors.h"
#include "codes.h"
#include "hail.h"
#include "platform.h"
#include "types.h"
#include <string.h>
#include "classes.h"
#include "globals.h"
#include "sprite.h"
#include "astro.h"
#include "panel.h"
#include "clip_rect.h"
#include "runtime.h"
#include "lists.h"
#include "cpputils.h"
#include "crt.h"
#include "diff.h"
#include "lowlevel.h"
#include "newwins.h"
#include "object.h"
#include "sounds.h"
#include "speeches.h"
#include "talk.h"
#include "util.h"
#include "viewscr.h"
#include "warp.h"
/* The sprites that the main viewscreen shows (their numbers in sprite.lst). */
#define VIEW_AT_WARP 0x30b
#define VIEW_OPEN_SPACE 0x30f

/** Main screen window record pumped by newwins_run_window_events (boot legal screen, energize effect, ...). [inf] (DOS 0x18aa44) */
extern NewwinsWindow g_main_window;  /**< DOS 0x18aa44 */

/** Sprite list/manager passed to sprite_update_all. [inf] (DOS 0x20fa10) */
#include "sprite_table.h"
#include "object_codes.h"
#include "screen_size.h"
#define UNUSED_PLACE 0x60, 0x189         /**< speeches_say_line does nothing with these two */

/** Script argument (0xffffffff = none) handed to the viewscreen/flight movie code. [inf] (DOS 0x167f8c) */
extern int g_viewscr_trigger_arg;  /**< DOS 0x167f8c */

/** The ship's power, fuel and course. (DOS 0x210980) */
extern WarpFuelState g_warp_state;  /**< DOS 0x210980 */


extern Point16 g_bubble_position;  /**< DOS 0x102f18 */
/** Framebuffer width in pixels (used for the clip span in result_general/result_ship). [asm] (DOS 0x105340) */
extern "C" int g_screen_width;  /**< DOS 0x105340 */
/** Framebuffer height in pixels. [asm] (DOS 0x105344) */
extern "C" int g_screen_height;  /**< DOS 0x105344 */

/** @brief Run an interactive or scripted bridge viewscreen communication session.
 *  @note [asm] DOS VA 0x63278, 630 bytes. */
int bridge_viewscreen_session(int is_scripted, int target_id)
{
  int session_rc = 0;
  sounds_set_master_volume(FULL_VOLUME);
  while (key_read() != 0) {
  }
  uint8_t saved_palette[PALETTE_BYTES];
  memcpy(saved_palette, g_palette, sizeof(saved_palette));
  cpputils_show_picture("viewscr.rm", PICTURE_PALETTE | PICTURE_128_COLOURS | PICTURE_RESET_PALETTE);
  screen_mark_dirty(0, 0, g_screen_width - 1, g_screen_height - 1);
  Point16 saved_bubble;
  Sprite *scan_sprite = new("..\\bridge\\viewscr.cpp", 0x59) Sprite("viewscan.spr", 0);
  scan_sprite->show_sprite();
  newwins_talk_set_position(0x21, 0x1bc, 0);
  cpputils_fill_rect(9, 0x18a, 0x38, 0x1bc, COLOR_BLACK);
  newwins_scroll_set_area(0x3f, 0x182, 0x209, 0x1d8, 0x23e, 0x1aa);
  saved_bubble = g_bubble_position;
  g_bubble_position.x = 0x140;
  g_bubble_position.y = 0x1b8;
  if (is_scripted != 0) {
    viewscr_run_transmission(target_id);
  } else {
    viewscr_hail(target_id);
  }
  g_bubble_position = saved_bubble;
  newwins_scroll_set_area(-1, -1, -1, -1, -1, -1);
  newwins_talk_set_position(-1, -1, 0);
  newwins_talk_set_stand_in(0, -1);
  sounds_fade(FADE_OUT, FADE_SOUND | FADE_SCREEN);
  memcpy(g_palette, saved_palette, sizeof(saved_palette));
  delete scan_sprite;
  if (g_pending_hail.conversation != -1) {
    switch (g_pending_hail.type) {
    case HAIL_SKIP:
      return 1;
    case HAIL_TO_TACTICAL:
    case HAIL_SHIPS_WARP_OUT:
      g_viewscr_trigger_arg = g_pending_hail.conversation;
      g_pending_hail.conversation = -1;
      return SCREEN_TACTICAL;
    }
  }
  return 0;
}

/** @brief Select the background/character sprite resource for a viewscreen contact.
 *  @note [asm] DOS VA 0x634ee, 269 bytes. */
char *viewscr_pick_sprite(int obj_id)
{
  Object *obj = object_find(obj_id);
  if (obj != 0 && obj->spriteId != -1 && obj->spriteId != SPRITE_FROM_ANIM) {
    obj->x = SCREEN_CENTRE_X;
    obj->y = SCREEN_CENTRE_Y;
    return g_sprite_table.file_name(obj->spriteId, 0);
  }
  obj = object_find(OBJECT_ENTERPRISE);
  if (obj->anim != -1) {
    return g_sprite_table.file_name(obj->anim, 0);
  }
  if (g_ast_stat->moving) {
    if (g_ast_stat->impulse == 0) {
      return g_sprite_table.file_name(VIEW_AT_WARP, 0);
    }
  }
  return g_sprite_table.file_name(VIEW_OPEN_SPACE, 0);
}

/** @brief Run a scripted incoming viewscreen transmission using the pending trigger parameters.
 *  @note [asm] DOS VA 0x635fb, 305 bytes. */
void viewscr_run_transmission(int unused_target)
{
  char cmd_buf[52];
  Sprite *contact_sprite;

  contact_sprite = new("..\\bridge\\viewscr.cpp", 0xb0) Sprite(viewscr_pick_sprite(g_pending_hail.object_id), 0);
  contact_sprite->set_animation(0);
  contact_sprite->set_layer(LAYER_CONTACT);
  newwins_talk_set_stand_in(contact_sprite, g_pending_hail.object_id);
  newwins_run_window_events(&g_main_window, RUN_ONCE);
  crt_sprintf(cmd_buf, "@%d,%d,%d", 0x5f, g_pending_hail.conversation, g_pending_hail.situation);
  g_pending_hail.conversation = -1;
  g_pending_hail.type = -1;
  talk_dispatch_line(WORLD_ENTERPRISE, object_find(g_pending_hail.object_id), 0, cmd_buf, -1, -1, -1);
  delete contact_sprite;
}

/** @brief Hail a target object on the bridge viewscreen or announce signal loss.
 *  @note [asm] DOS VA 0x6372c, 323 bytes. */
void viewscr_hail(int target_id)
{
  Object *contact = object_find(target_id);

  if (contact == 0) {
    speeches_say_line("We've lost their signal, sir", UNUSED_PLACE, CREW_WORF);
  } else {
    Sprite *contact_sprite = new("..\\bridge\\viewscr.cpp", 0xc9) Sprite(viewscr_pick_sprite(contact->id), 0);
    contact_sprite->set_animation(0);
    contact_sprite->set_layer(LAYER_CONTACT);
    newwins_talk_set_stand_in(contact_sprite, contact->id);
    newwins_run_window_events(&g_main_window, RUN_ONCE);
    g_vmstate->world = WORLD_ENTERPRISE;
    talk_dispatch_line(WORLD_ENTERPRISE, contact, 0, contact->talk, contact->voiceGroup,
                contact->voiceSubgroup, contact->voiceId);
    delete contact_sprite;
  }
}

/** The ship's drive: power, fuel and course.  The module's start-up code (DOS VA 0x638a8, 31 bytes) constructs it.  DOS 0x210980 */
WarpFuelState g_warp_state;

/** @brief Refresh the astrogation viewscreen state.
 *  @note [asm] DOS VA 0x638c7, 22 bytes. */
void viewscr_refresh(void)
{
  astro_journey_tick();
}

/** @brief Fills the ship's drive state with full power and fuel.
 *  @note [asm] DOS VA 0x638dd, 76 bytes. */
WarpFuelState::WarpFuelState()
{
  warp_power = FULL_WARP_POWER;
  impulse_power = FULL_IMPULSE_POWER;
  deuterium = FULL_DEUTERIUM;
  antimatter = FULL_ANTIMATTER;
  unused_flag = 1;
}
